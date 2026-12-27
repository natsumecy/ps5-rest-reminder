/* SPDX-License-Identifier: GPL-3.0-or-later */
/* 第 0 步：只读探测。每 2 秒记录一次“谁在前台”和两种时钟，只写自己的日志。
 *
 * 函数签名的来源（都是公开源码里的实际调用，作者称在主机上验证过）：
 *   sceSystemServiceGetAppFocusedAppStatus
 *     - coru182/PS5-Control-Hub src/kbm_bridge.c，固件 11.60，两个缓冲区参数
 *     - codevski/ps-floppy src/platform_ps5.c，固件 13.60，一个缓冲区参数
 *     两者都把第一个缓冲区的前 32 位当作前台应用编号。这里传两个缓冲区，
 *     多出的参数在只收一个参数的版本里会被忽略。
 *   sceSystemServiceGetAppIdOfRunningBigApp / GetAppTitleId
 *     - ps5-payload-dev/websrv、etaHEN 等
 *   sceKernelSendNotificationRequest
 *     - SDK samples/notify_debug
 * 2026-12-26 在固件 13.60 上实测可用，结果见 docs/SPEC.md 第 4 章。 */
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define LOG_DIR "/data/rest-reminder"
#define LOG_PATH LOG_DIR "/probe.log"
#define LOG_MAX (1024 * 1024)
#define INTERVAL_SEC 2
#define MAX_SAMPLES 1800     /* 醒着约 60 分钟后自动退出 */
#define NOTIFY_AFTER 10      /* 有游戏在运行约 20 秒后弹通知 */

typedef struct notify_request {
  char useless1[45];
  char message[3075];
} notify_request_t;

int sceKernelSendNotificationRequest(int, notify_request_t *, size_t, int);
int sceSystemServiceGetAppIdOfRunningBigApp(void);
int sceSystemServiceGetAppTitleId(int app_id, char *title_id);
int sceSystemServiceGetAppFocusedAppStatus(void *status, void *spare);

static int64_t clock_ms(clockid_t id) {
  struct timespec ts;
  if (clock_gettime(id, &ts)) return -1;
  return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

/* 编号对应的应用代号；查不到时为 "-"。 */
static void title_of(int app_id, char out[16]) {
  char buf[256] = {0};
  strcpy(out, "-");
  if (app_id <= 0 || sceSystemServiceGetAppTitleId(app_id, buf)) return;
  size_t n = 0;
  while (n < 15 && buf[n] > ' ' && buf[n] < 127) n++;
  if (n) { memcpy(out, buf, n); out[n] = 0; }
}

static int log_line(int fd, const char *line) {
  size_t len = strlen(line);
  if (write(fd, line, len) != (ssize_t)len) return -1;
  fsync(fd);   /* 休眠或断电也不丢已写的行 */
  return 0;
}

int main(void) {
  static unsigned char status[4096] __attribute__((aligned(16)));
  static unsigned char spare[4096] __attribute__((aligned(16)));
  static notify_request_t req;
  char line[512];
  struct stat st;

  signal(SIGPIPE, SIG_IGN);

  if (mkdir(LOG_DIR, 0755) && errno != EEXIST) {
    printf("probe: mkdir failed, errno=%d\n", errno);
    return 1;
  }
  int fd = open(LOG_PATH, O_WRONLY | O_CREAT | O_APPEND, 0644);
  if (fd < 0) {
    printf("probe: open log failed, errno=%d\n", errno);
    return 1;
  }
  int lock_err = flock(fd, LOCK_EX | LOCK_NB) ? errno : 0;
  if (lock_err == EWOULDBLOCK) {
    printf("probe: already running\n");
    return 0;
  }

  snprintf(line, sizeof line, "# start pid=%d lock_err=%d interval=%ds\n",
           (int)getpid(), lock_err, INTERVAL_SEC);
  if (log_line(fd, line)) {
    printf("probe: write log failed, errno=%d\n", errno);
    return 1;
  }
  printf("probe: running, log at %s\n", LOG_PATH);
  fflush(stdout);

  /* 与启动它的网络连接脱开，之后只写日志。 */
  int null_fd = open("/dev/null", O_RDWR);
  if (null_fd >= 0) {
    dup2(null_fd, 0); dup2(null_fd, 1); dup2(null_fd, 2);
    if (null_fd > 2) close(null_fd);
  }

  const char *why = "samples";
  int64_t prev_mono = 0, prev_real = 0;
  int game_ticks = 0, notified = 0;

  for (int i = 0; i < MAX_SAMPLES; i++) {
    int64_t mono = clock_ms(CLOCK_MONOTONIC), real = clock_ms(CLOCK_REALTIME);
    int big = sceSystemServiceGetAppIdOfRunningBigApp();

    memset(status, 0, sizeof status);
    memset(spare, 0, sizeof spare);
    int rc = sceSystemServiceGetAppFocusedAppStatus(status, spare);
    int32_t w[4];
    memcpy(w, status, sizeof w);

    char big_title[16], focus_title[16];
    title_of(big, big_title);
    title_of(rc ? 0 : w[0], focus_title);

    /* same=1：前台就是正在运行的游戏；-1：读不到。 */
    int same = rc ? -1 : (big > 0 && w[0] == big);
    snprintf(line, sizeof line,
             "mono=%lld real=%lld dmono=%lld dreal=%lld big=0x%x(%s) "
             "rc=0x%x focus=0x%x(%s) same=%d w=%08x,%08x,%08x\n",
             (long long)mono, (long long)real,
             (long long)(i ? mono - prev_mono : 0),
             (long long)(i ? real - prev_real : 0),
             (unsigned)big, big_title, (unsigned)rc, (unsigned)w[0],
             focus_title, same, (unsigned)w[1], (unsigned)w[2], (unsigned)w[3]);
    prev_mono = mono;
    prev_real = real;
    if (log_line(fd, line)) return 1;
    if (!fstat(fd, &st) && st.st_size > LOG_MAX) { why = "log size"; break; }

    /* 不依赖前台判断，这样即使判断失败也能单独验证通知。 */
    game_ticks = big > 0 ? game_ticks + 1 : 0;
    if (!notified && game_ticks >= NOTIFY_AFTER) {
      notified = 1;
      memset(&req, 0, sizeof req);
      snprintf(req.message, sizeof req.message, "%s",
               "歇一会儿吧。先回桌面，再看看远处。");
      int nrc = sceKernelSendNotificationRequest(0, &req, sizeof req, 0);
      snprintf(line, sizeof line, "# notify rc=0x%x\n", (unsigned)nrc);
      if (log_line(fd, line)) return 1;
    }
    sleep(INTERVAL_SEC);
  }

  snprintf(line, sizeof line, "# exit: %s\n", why);
  log_line(fd, line);
  return 0;
}
