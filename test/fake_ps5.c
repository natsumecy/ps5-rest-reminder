// SPDX-License-Identifier: GPL-3.0-or-later
// Stands in for the PS5 system calls, so that the real main.c runs on a computer. The first letter of
// APP_DIR/screen sets what is on screen: g a game, h the home screen (game suspended behind it),
// e the call fails, n a system app. Notifications go to APP_DIR/toasts. If APP_DIR/reject exists they
// are refused, and the plain fallback goes to APP_DIR/notifications.
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static char screen(void) {
  char c = 'h';
  int fd = open(APP_DIR "/screen", O_RDONLY);
  if (fd >= 0) { if (read(fd, &c, 1) != 1) c = 'h'; close(fd); }
  return c;
}

int sceSystemServiceGetAppIdOfRunningBigApp(void) { return 0x1b; }

int sceSystemServiceGetAppTitleId(int app_id, char *title) {
  (void)app_id;
  strcpy(title, screen() == 'n' ? "NPXS40000" : "PPSA01547");
  return 0;
}

int sceSystemServiceGetAppFocusedAppStatus(void *status, void *spare) {
  (void)spare;
  char c = screen();
  if (c == 'e') return (int)0x80a10009;
  int id = c == 'h' ? 0x8007 : 0x1b;
  memcpy(status, &id, sizeof id);
  return 0;
}

// APP_DIR/language holds the language number; without that file the call fails.
int sceSystemServiceParamGetInt(int param_id, int *value) {
  FILE *f = param_id == 1 ? fopen(APP_DIR "/language", "r") : NULL;
  if (!f) return -1;
  int ok = fscanf(f, "%d", value) == 1;
  fclose(f);
  return ok ? 0 : -1;
}

int sceNotificationSend(int user_id, bool is_logged, const char *json) {
  if (user_id != 0xFE || !is_logged || !access(APP_DIR "/reject", F_OK)) return -1;
  FILE *f = fopen(APP_DIR "/toasts", "a");
  if (!f) return -1;
  fprintf(f, "%d %s\n", (int)getpid(), json);
  fclose(f);
  return 0;
}

int sceKernelSendNotificationRequest(int dev, void *req, size_t size, int flags) {
  (void)dev; (void)size; (void)flags;
  FILE *f = fopen(APP_DIR "/notifications", "a");
  if (!f) return -1;
  fprintf(f, "%d %s\n", (int)getpid(), (const char *)req + 45);
  fclose(f);
  return 0;
}
