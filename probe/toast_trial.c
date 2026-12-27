/* 新样式通知的试验：进入游戏 10 秒后，每隔 12 秒弹一条，共三条，然后退出。
 * 三条用不同的系统图标，方便挑选。10 分钟内没进游戏就直接退出。 */
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../src/toast.h"

#ifndef APP_DIR
#define APP_DIR "/data/rest-reminder"
#endif
#ifndef SECOND_US
#define SECOND_US 1000000
#endif

int sceSystemServiceGetAppIdOfRunningBigApp(void);
int sceSystemServiceGetAppFocusedAppStatus(void *status, void *spare);

static int game_in_front(void) {
  static unsigned char status[4096] __attribute__((aligned(16)));
  static unsigned char spare[4096] __attribute__((aligned(16)));
  int32_t focused;
  int game = sceSystemServiceGetAppIdOfRunningBigApp();
  memset(status, 0, sizeof status);
  if (game <= 0 || sceSystemServiceGetAppFocusedAppStatus(status, spare)) return 0;
  memcpy(&focused, status, sizeof focused);
  return focused == game;
}

int main(void) {
  static const struct { const char *title, *body, *icon; } toasts[] = {
    { "已连续游玩 50 分钟", "在感到疲劳之前，回桌面休息一下吧", "users_guide_helpful_info" },
    { "已连续游玩 75 分钟", "找个合适的时机，休息一下吧", "system" },
    { "休息完成", "已重新开始计时", "community" },
  };

  signal(SIGPIPE, SIG_IGN);
  mkdir(APP_DIR, 0755);
  printf("toast-trial: waiting for a game\n");
  fflush(stdout);
  int null_fd = open("/dev/null", O_RDWR);
  if (null_fd >= 0) { dup2(null_fd, 0); dup2(null_fd, 1); dup2(null_fd, 2); }

  int seconds = 0, playing = 0;
  while (playing < 10) {
    if (seconds++ >= 600) return 0;
    usleep(SECOND_US);
    playing = game_in_front() ? playing + 1 : 0;
  }

  FILE *log = fopen(APP_DIR "/toast-trial.log", "w");
  for (int i = 0; i < 3; i++) {
    if (i) for (int s = 0; s < 12; s++) usleep(SECOND_US);
    int rc = toast_show(toasts[i].title, toasts[i].body, toasts[i].icon);
    if (log) {
      fprintf(log, "%d icon=%s rc=0x%x in_game=%d\n", i + 1, toasts[i].icon,
              (unsigned)rc, game_in_front());
      fflush(log);
    }
  }
  if (log) fclose(log);
  return 0;
}
