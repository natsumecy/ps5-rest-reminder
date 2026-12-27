// SPDX-License-Identifier: GPL-3.0-or-later
#include "toast.h"

#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "app_dir.h"

// Signatures from the SDK's samples/notify and samples/notify_debug. The JSON fields are explained in
// ShadowMountPlus (TOASTS.md) and abhi245y/dcord:
//   - the ServiceFeedback channel is also shown during games
//   - nothing is shown when is_logged (keep it in the notification list) is false
int sceNotificationSend(int user_id, bool is_logged, const char *payload);

typedef struct {
  char useless1[45];
  char message[3075];
} notify_request_t;
int sceKernelSendNotificationRequest(int, notify_request_t *, size_t, int);

#define EVERYONE 0xFE

#define ICON_PATH APP_DIR "/round-cup.png"   // new artwork needs a new name: the system may cache the old one
// The system UI draws the notification, and it sees /data as /user/data.
#define ICON_OURS "{\"type\":\"Url\",\"parameters\":{\"url\":\"/user" ICON_PATH "\"}}"
#define ICON_SYSTEM "{\"type\":\"Predefined\",\"parameters\":{\"icon\":\"community\"}}"

static const unsigned char icon_png[] = {
#include "icon.inc"
};
static const char *icon_json = ICON_SYSTEM;

int toast_install_icon(void) {
  int fd = open(ICON_PATH ".tmp", O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (fd < 0) return -1;
  bool ok = write(fd, icon_png, sizeof icon_png) == (ssize_t)sizeof icon_png;
  if (close(fd)) ok = false;
  if (!ok || rename(ICON_PATH ".tmp", ICON_PATH)) return -1;
  icon_json = ICON_OURS;
  return 0;
}

int toast_show(const char *title, const char *body) {
  static char json[2048];
  static notify_request_t plain;
  static unsigned count;
  char created[40];
  time_t now = time(NULL);
  struct tm tm;
  int rc = -1;

  if (gmtime_r(&now, &tm) &&
      strftime(created, sizeof created, "%Y-%m-%dT%H:%M:%S.000Z", &tm)) {
    int n = snprintf(json, sizeof json,
        "{\"rawData\":{"
          "\"viewTemplateType\":\"InteractiveToastTemplateB\","
          "\"channelType\":\"ServiceFeedback\","
          "\"bundleName\":\"RestReminder\","
          "\"useCaseId\":\"IDC\","
          "\"toastOverwriteType\":\"No\","
          "\"isImmediate\":true,"
          "\"priority\":100,"
          "\"viewData\":{"
            "\"icon\":%s,"
            "\"message\":{\"body\":\"%s\"},"
            "\"subMessage\":{\"body\":\"%s\"}}},"
        "\"createdDateTime\":\"%s\","
        "\"localNotificationId\":\"%u\"}",
        icon_json, title, body, created,
        (unsigned)(now % 1000000) * 1000u + count++ % 1000u);
    if (n > 0 && (size_t)n < sizeof json) rc = sceNotificationSend(EVERYONE, true, json);
  }
  if (rc == 0) return 0;

  memset(&plain, 0, sizeof plain);
  snprintf(plain.message, sizeof plain.message, "%s\n%s", title, body);
  sceKernelSendNotificationRequest(0, &plain, sizeof plain, 0);
  return rc;
}
