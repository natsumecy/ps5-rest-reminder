// SPDX-License-Identifier: GPL-3.0-or-later
// Read-only probe: every 2 seconds, logs which app is in front and two clocks. Writes only its own log.
//
// The signatures come from calls in public source code whose authors report testing them on a console:
//   sceSystemServiceGetAppFocusedAppStatus
//     - coru182/PS5-Control-Hub src/kbm_bridge.c, firmware 11.60, two buffers
//     - codevski/ps-floppy src/platform_ps5.c, firmware 13.60, one buffer
//     Both read the focused app's ID from the first 32 bits of the first buffer. Two buffers are passed
//     here; a version that takes one ignores the second.
//   sceSystemServiceGetAppIdOfRunningBigApp, sceSystemServiceGetAppTitleId
//     - ps5-payload-dev/websrv, etaHEN and others
//   sceKernelSendNotificationRequest
//     - SDK samples/notify_debug
//
// Results on firmware 13.60 (2026-12-26): the focused ID equals the running game's ID while the game is
// on screen, and is the home screen's (NPXS40087) otherwise, even with the game suspended behind it.
// The call fails with 0x80a10009 for a few seconds while the system UI restarts. The process survives
// rest mode, and both clocks keep running through it.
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
#define MAX_SAMPLES 1800     // exits after about 60 minutes awake
#define NOTIFY_AFTER 10      // notification after a game has run for about 20 seconds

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

// The title ID of an app, or "-" if unknown.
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
  fsync(fd);   // keep written lines through rest mode or a power cut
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

  // Let go of the connection that launched it; only the log is written from here on.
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

    // same=1: the running game is in front; -1: could not be read.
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

    // Does not depend on the focus check, so notifications are tested even if that fails.
    game_ticks = big > 0 ? game_ticks + 1 : 0;
    if (!notified && game_ticks >= NOTIFY_AFTER) {
      notified = 1;
      memset(&req, 0, sizeof req);
      snprintf(req.message, sizeof req.message, "%s",
               "歇一会儿吧。先回主画面，再看看远处。");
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
