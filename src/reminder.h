// SPDX-License-Identifier: GPL-3.0-or-later
// The state machine: play time in, reminders out. No PS5 system calls, so it can be tested on a computer.
#ifndef REMINDER_H
#define REMINDER_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
  REMINDER_NONE,
  REMINDER_FIRST,        // first reminder
  REMINDER_SECOND,       // second reminder
  REMINDER_WELCOME_BACK, // back from a break
} reminder_event_t;

typedef struct {
  int64_t first_ms;  // play time before the first reminder
  int64_t second_ms; // play time before the second reminder
  int64_t rest_ms;   // time away that counts as a break
  int64_t gap_ms;    // a longer gap between checks means the console was in rest mode
} reminder_config_t;

typedef struct {
  reminder_config_t config;
  bool started;
  bool was_in_game;
  bool welcome_pending;
  int reminders;     // shown since the last break
  int64_t last_ms;
  int64_t play_ms;   // play time since the last break
  int64_t away_ms;   // length of the current time away
} reminder_t;

extern const reminder_config_t REMINDER_DEFAULT_CONFIG;

void reminder_init(reminder_t *r, const reminder_config_t *config);

// Call every few seconds. now_ms must come from the monotonic clock: changing the system time does not
// affect it, and it keeps running in rest mode (checked on firmware 13.60).
reminder_event_t reminder_tick(reminder_t *r, int64_t now_ms, bool in_game);

#endif
