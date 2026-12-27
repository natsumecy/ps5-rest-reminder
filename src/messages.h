/* SPDX-License-Identifier: GPL-3.0-or-later */
/* 全部通知文案。改文案前先看 docs/SPEC.md 第 2 章。 */
#ifndef MESSAGES_H
#define MESSAGES_H

#include "reminder.h"

typedef enum {
  LANGUAGE_ENGLISH,
  LANGUAGE_CHINESE_SIMPLIFIED,
  LANGUAGE_CHINESE_TRADITIONAL,
  LANGUAGE_JAPANESE,
  LANGUAGE_KOREAN,
  LANGUAGE_FRENCH,
  LANGUAGE_GERMAN,
  LANGUAGE_COUNT,
} language_t;

typedef struct {
  const char *title; /* 只说事实 */
  const char *body;  /* 只给一个建议 */
} message_t;

/* 把主机的系统语言编号换成我们有的语言；没有的都用英文。 */
language_t language_from_system(int system_language);

/* event 不能是 REMINDER_NONE。 */
message_t message_for(reminder_event_t event, language_t language);

/* 第一次安装后启动时弹一次，让人知道装好了。 */
message_t message_installed(language_t language);

#endif
