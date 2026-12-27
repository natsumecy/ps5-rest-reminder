/* 全部通知文案。改文案前先看 README 第 2 章。 */
#ifndef MESSAGES_H
#define MESSAGES_H

#include "reminder.h"

typedef struct {
  const char *title; /* 只说事实 */
  const char *body;  /* 只给一个建议 */
} message_t;

/* event 不能是 REMINDER_NONE。 */
message_t message_for(reminder_event_t event);

#endif
