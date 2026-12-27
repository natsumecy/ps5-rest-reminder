/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "reminder.h"

/* 主机测试版把“1 分钟”缩成 1 秒。 */
#ifndef MINUTE_MS
#define MINUTE_MS (60 * 1000)
#endif

const reminder_config_t REMINDER_DEFAULT_CONFIG = {
  .first_ms = 50 * MINUTE_MS,
  .second_ms = 75 * MINUTE_MS,
  .rest_ms = 5 * MINUTE_MS,
  .gap_ms = 30 * 1000,
};

void reminder_init(reminder_t *r, const reminder_config_t *config) {
  *r = (reminder_t){ .config = *config };
}

reminder_event_t reminder_tick(reminder_t *r, int64_t now_ms, bool in_game) {
  int64_t elapsed = r->started ? now_ms - r->last_ms : 0;
  if (elapsed < 0) elapsed = 0;

  /* 这段时间算在上一次看到的状态头上；隔得异常久则是休眠，算离开。 */
  if (r->was_in_game && elapsed <= r->config.gap_ms) r->play_ms += elapsed;
  else r->away_ms += elapsed;

  r->started = true;
  r->last_ms = now_ms;
  r->was_in_game = in_game;

  if (r->away_ms >= r->config.rest_ms) {
    if (r->reminders > 0) r->welcome_pending = true;
    r->reminders = 0;
    r->play_ms = 0;
  }

  if (!in_game) return REMINDER_NONE;
  r->away_ms = 0;

  if (r->welcome_pending) {
    r->welcome_pending = false;
    return REMINDER_WELCOME_BACK;
  }
  if (r->reminders == 0 && r->play_ms >= r->config.first_ms) {
    r->reminders = 1;
    return REMINDER_FIRST;
  }
  if (r->reminders == 1 && r->play_ms >= r->config.second_ms) {
    r->reminders = 2;
    return REMINDER_SECOND;
  }
  return REMINDER_NONE;
}
