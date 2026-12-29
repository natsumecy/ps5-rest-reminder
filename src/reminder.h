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
  REMINDER_AGAIN,        // still playing some time after a short break
  REMINDER_SHORT_BREAK,  // back from a break that was too short to reset the timer
  REMINDER_WELCOME_BACK, // back from a full break
} reminder_event_t;

typedef struct {
  int64_t first_ms;  // play time before the first reminder
  int64_t second_ms; // play time before the second reminder
  int64_t again_ms;  // play time between a short break and the next reminder
  int64_t short_ms;  // time away that counts as a short break
  int64_t rest_ms;   // time away that counts as a full break
  int64_t gap_ms;    // a longer gap between checks means the console was in rest mode
} reminder_config_t;

typedef struct {
  reminder_config_t config;
  bool started;
  bool was_in_game;
  bool welcome_pending;
  bool break_due;    // reminded, and no break of any length since
  reminder_event_t next; // the reminder that comes next; REMINDER_NONE: quiet until a break
  int64_t next_ms;   // the play time at which it comes
  int64_t last_ms;
  int64_t play_ms;   // play time since the last full break
  int64_t away_ms;   // length of the current time away
} reminder_t;

extern const reminder_config_t REMINDER_DEFAULT_CONFIG;

void reminder_init(reminder_t *r, const reminder_config_t *config);

// Call every few seconds. now_ms must come from the monotonic clock: changing the system time does not
// affect it, and it keeps running in rest mode (checked on firmware 13.60).
reminder_event_t reminder_tick(reminder_t *r, int64_t now_ms, bool in_game);

#endif
