// SPDX-License-Identifier: GPL-3.0-or-later
// All notification text, in every language.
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
  const char *title; // states a fact
  const char *body;  // makes one suggestion
} message_t;

// Maps the console's language number to one of ours; English for all others.
language_t language_from_system(int system_language);

// event must not be REMINDER_NONE.
message_t message_for(reminder_event_t event, language_t language);

// Shown once, at the first launch after installing, to say that it works.
message_t message_installed(language_t language);

#endif
