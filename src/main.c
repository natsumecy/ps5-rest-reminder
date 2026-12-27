/* SPDX-License-Identifier: GPL-3.0-or-later */
/* PS5 常驻 payload：每 2 秒看一眼游戏是否在前台，交给状态机决定要不要弹通知。
 * 只写自己的目录，不联网，不碰其他进程（唯一例外：结束自己的旧实例）。 */
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#ifdef __PROSPERO__
#include <sys/syscall.h>
#endif

#include "app_dir.h"
#include "messages.h"
#include "reminder.h"
#include "toast.h"

/* 版本号来自 VERSION 文件，由 Makefile 传入。 */
#ifndef VERSION
#error "build with make"
#endif
#ifndef TICK_MS
#define TICK_MS 2000
#endif
#define LOG_PATH APP_DIR "/reminder.log"
#define LOCK_PATH APP_DIR "/reminder.lock"
#define LOG_MAX (256 * 1024)
#define SYSTEM_PARAM_LANGUAGE 1
#define PROCESS_NAME "rest-reminder.elf"

/* 签名来源和实测结果见 probe/main.c 与 docs/SPEC.md 第 4 章。 */
int sceSystemServiceGetAppIdOfRunningBigApp(void);
int sceSystemServiceGetAppTitleId(int app_id, char *title_id);
int sceSystemServiceGetAppFocusedAppStatus(void *status, void *spare);
int sceSystemServiceParamGetInt(int param_id, int *value);

static int log_fd = -1;

/* 日志写不了就算了，不影响提醒。 */
static void log_event(const char *fmt, ...) {
  char line[512];
  time_t now = time(NULL);
  struct tm tm;
  struct stat st;
  size_t n = 0;
  va_list ap;

  if (log_fd < 0) return;
  if (localtime_r(&now, &tm)) n = strftime(line, sizeof line, "%Y-%m-%d %H:%M:%S ", &tm);
  va_start(ap, fmt);
  int m = vsnprintf(line + n, sizeof line - n - 1, fmt, ap);
  va_end(ap);
  if (m < 0) return;
  n += (size_t)m;
  if (n > sizeof line - 2) n = sizeof line - 2;
  line[n++] = '\n';

  if (!fstat(log_fd, &st) && st.st_size > LOG_MAX) (void)!ftruncate(log_fd, 0);
  (void)!write(log_fd, line, n);
}

/* 保证只有一个实例：后启动的接替先启动的。
 * 锁被占着，就说明锁文件里的 pid 是活着的旧实例，不会误杀别的进程。 */
static int become_only_instance(bool *first_install) {
  /* 锁文件从没有过，就是第一次安装。 */
  int fd = open(LOCK_PATH, O_RDWR | O_CREAT | O_EXCL, 0644);
  *first_install = fd >= 0;
  if (fd < 0) fd = open(LOCK_PATH, O_RDWR | O_CREAT, 0644);
  if (fd < 0) return -1;

  for (int i = 0; i < 25; i++) {
    if (!flock(fd, LOCK_EX | LOCK_NB)) {
      char pid[16];
      int n = snprintf(pid, sizeof pid, "%d\n", (int)getpid());
      if (ftruncate(fd, 0) || pwrite(fd, pid, (size_t)n, 0) != n) break;
      return 0;   /* fd 一直开着，进程结束时锁自动释放 */
    }
    if (errno != EWOULDBLOCK) break;
    usleep(200 * 1000);   /* 对方可能刚拿到锁，等它写好 pid */
    if (i > 0) {
      char buf[16] = {0};
      if (pread(fd, buf, sizeof buf - 1, 0) > 0) {
        int old = atoi(buf);
        /* 再确认一次锁仍被占着，缩小 pid 过期的可能。 */
        if (old > 1 && old != getpid() && flock(fd, LOCK_EX | LOCK_NB)) kill(old, SIGTERM);
        else flock(fd, LOCK_UN);
      }
    }
  }
  close(fd);
  return -1;
}

static void detach_stdio(void) {
  int fd = open("/dev/null", O_RDWR);
  if (fd < 0) return;
  dup2(fd, 0);
  dup2(fd, 1);
  dup2(fd, 2);
  if (fd > 2) close(fd);
}

/* 读不到前台时当作不在游戏里：宁可少提醒，也不乱提醒。 */
static bool game_in_front(void) {
  static unsigned char status[4096] __attribute__((aligned(16)));
  static unsigned char spare[4096] __attribute__((aligned(16)));
  static int last_rc;
  char title[256] = {0};
  int32_t focused;

  int game = sceSystemServiceGetAppIdOfRunningBigApp();
  if (game <= 0) return false;

  memset(status, 0, sizeof status);
  memset(spare, 0, sizeof spare);
  int rc = sceSystemServiceGetAppFocusedAppStatus(status, spare);
  if (rc != last_rc) log_event("focus rc=0x%x", (unsigned)rc);
  last_rc = rc;
  if (rc) return false;

  memcpy(&focused, status, sizeof focused);
  if (focused != game) return false;

  /* 系统自带的应用不是游戏。 */
  return sceSystemServiceGetAppTitleId(game, title) || strncmp(title, "NPXS", 4);
}

/* 每次弹通知前现查，玩家改了系统语言也能跟上。读不到就用英文。 */
static language_t current_language(void) {
  int language = -1;
  if (sceSystemServiceParamGetInt(SYSTEM_PARAM_LANGUAGE, &language)) language = -1;
  return language_from_system(language);
}

int main(void) {
  static const char *const names[] = { "none", "first", "second", "welcome-back" };
  reminder_t reminder;
  bool was_in_game = false, first_install;

  signal(SIGPIPE, SIG_IGN);
#ifdef __PROSPERO__
  /* 让人在 Payload Manager 的进程列表里认得出来，也能从那里关掉。 */
  syscall(SYS_thr_set_name, -1, PROCESS_NAME);
#endif
  if (mkdir(APP_DIR, 0755) && errno != EEXIST) {
    printf("rest-reminder: mkdir failed, errno=%d\n", errno);
    return 1;
  }
  log_fd = open(LOG_PATH, O_WRONLY | O_CREAT | O_APPEND, 0644);
  if (become_only_instance(&first_install)) {
    log_event("exit: another instance is running");
    printf("rest-reminder: another instance is running\n");
    return 1;
  }
  log_event("start version=%s pid=%d first=%llds", VERSION, (int)getpid(),
            (long long)(REMINDER_DEFAULT_CONFIG.first_ms / 1000));
  printf("rest-reminder %s: running\n", VERSION);
  fflush(stdout);
  detach_stdio();

  if (toast_install_icon()) log_event("icon install failed, errno=%d", errno);
  if (first_install) {
    message_t m = message_installed(current_language());
    log_event("notify installed rc=0x%x", (unsigned)toast_show(m.title, m.body));
  }
  reminder_init(&reminder, &REMINDER_DEFAULT_CONFIG);

  for (;; usleep(TICK_MS * 1000)) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts)) {
      log_event("exit: clock errno=%d", errno);
      return 1;
    }
    bool in_game = game_in_front();
    if (in_game != was_in_game) log_event(in_game ? "PLAYING" : "AWAY");
    was_in_game = in_game;

    int64_t now_ms = (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
    reminder_event_t event = reminder_tick(&reminder, now_ms, in_game);
    if (event == REMINDER_NONE) continue;
    message_t m = message_for(event, current_language());
    int rc = toast_show(m.title, m.body);
    log_event("notify %s rc=0x%x", names[event], (unsigned)rc);
  }
}
