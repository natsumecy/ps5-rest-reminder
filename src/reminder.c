// SPDX-License-Identifier: GPL-3.0-or-later
#include "reminder.h"

// The test build shortens a minute to a second.
#ifndef MINUTE_MS
#define MINUTE_MS (60 * 1000)
#endif
#ifndef SHORT_MS
#define SHORT_MS (1 * MINUTE_MS)
#endif
#ifndef REST_MS
#define REST_MS (5 * MINUTE_MS)
#endif

const reminder_config_t REMINDER_DEFAULT_CONFIG = {
  .first_ms = 50 * MINUTE_MS,
  .second_ms = 75 * MINUTE_MS,
  .again_ms = 25 * MINUTE_MS,
  .short_ms = SHORT_MS,
  .rest_ms = REST_MS,
  .gap_ms = 30 * 1000,
};

void reminder_init(reminder_t *r, const reminder_config_t *config) {
  *r = (reminder_t){ .config = *config, .next = REMINDER_FIRST, .next_ms = config->first_ms };
}

reminder_event_t reminder_tick(reminder_t *r, int64_t now_ms, bool in_game) {
  int64_t elapsed = r->started ? now_ms - r->last_ms : 0;
  if (elapsed < 0) elapsed = 0;

  // The time since the last check belongs to the state seen then. An unusually long gap is rest mode,
  // which counts as time away.
  if (r->was_in_game && elapsed <= r->config.gap_ms) r->play_ms += elapsed;
  else r->away_ms += elapsed;

  r->started = true;
  r->last_ms = now_ms;
  r->was_in_game = in_game;

  if (r->away_ms >= r->config.rest_ms) {
    if (r->next != REMINDER_FIRST) r->welcome_pending = true;
    r->break_due = false;
    r->next = REMINDER_FIRST;
    r->next_ms = r->config.first_ms;
    r->play_ms = 0;
  }

  if (!in_game) return REMINDER_NONE;
  int64_t away = r->away_ms;
  r->away_ms = 0;

  if (r->welcome_pending) {
    r->welcome_pending = false;
    return REMINDER_WELCOME_BACK;
  }
  // Only the first short break after a reminder counts, so going back and forth is not commented on.
  if (r->break_due && away >= r->config.short_ms) {
    r->break_due = false;
    r->next = REMINDER_AGAIN;
    r->next_ms = r->play_ms + r->config.again_ms;
    return REMINDER_SHORT_BREAK;
  }
  if (r->next == REMINDER_NONE || r->play_ms < r->next_ms) return REMINDER_NONE;

  reminder_event_t event = r->next;
  r->break_due = true;
  r->next = event == REMINDER_FIRST ? REMINDER_SECOND : REMINDER_NONE;
  r->next_ms = r->config.second_ms;
  return event;
}
