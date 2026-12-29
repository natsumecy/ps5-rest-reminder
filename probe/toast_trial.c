// SPDX-License-Identifier: GPL-3.0-or-later
// Notification trial: 10 seconds into a game, shows one notification every 8 seconds, then exits. Shows
// how the icon looks and whether any language is cut off. Exits if no game is opened within 10 minutes.
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../src/app_dir.h"
#include "../src/messages.h"
#include "../src/toast.h"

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
  // The longest texts of 0.2.0, which have not been seen on a console yet.
  static const struct { reminder_event_t event; language_t language; } toasts[] = {
    { REMINDER_SHORT_BREAK, LANGUAGE_CHINESE_SIMPLIFIED },
    { REMINDER_SHORT_BREAK, LANGUAGE_CHINESE_TRADITIONAL },
    { REMINDER_SHORT_BREAK, LANGUAGE_JAPANESE },
    { REMINDER_SHORT_BREAK, LANGUAGE_KOREAN },
    { REMINDER_SHORT_BREAK, LANGUAGE_ENGLISH },
    { REMINDER_SHORT_BREAK, LANGUAGE_FRENCH },
    { REMINDER_SHORT_BREAK, LANGUAGE_GERMAN },
    { REMINDER_AGAIN, LANGUAGE_ENGLISH },
    { REMINDER_AGAIN, LANGUAGE_FRENCH },
  };
  const int total = sizeof toasts / sizeof *toasts;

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

  int icon_rc = toast_install_icon();
  FILE *log = fopen(APP_DIR "/toast-trial.log", "w");
  for (int i = 0; i < total; i++) {
    if (i) for (int s = 0; s < 8; s++) usleep(SECOND_US);
    message_t m = message_for(toasts[i].event, toasts[i].language);
    int rc = toast_show(m.title, m.body);
    if (log) {
      fprintf(log, "%d icon_rc=%d rc=0x%x in_game=%d\n", i + 1, icon_rc,
              (unsigned)rc, game_in_front());
      fflush(log);
    }
  }
  if (log) fclose(log);
  return 0;
}
