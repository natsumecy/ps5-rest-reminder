/* SPDX-License-Identifier: GPL-3.0-or-later */
/* 休息提醒的状态机。不含任何 PS5 系统调用，规则见 docs/SPEC.md 第 3 章。 */
#ifndef REMINDER_H
#define REMINDER_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
  REMINDER_NONE,
  REMINDER_FIRST,        /* 第一次提醒 */
  REMINDER_SECOND,       /* 第二次提醒 */
  REMINDER_WELCOME_BACK, /* 回来了 */
} reminder_event_t;

typedef struct {
  int64_t first_ms;  /* 连续玩多久弹第一次提醒 */
  int64_t second_ms; /* 连续玩多久弹第二次提醒 */
  int64_t rest_ms;   /* 离开多久算休息过 */
  int64_t gap_ms;    /* 两次检查隔得比这更久，就当作主机休眠过 */
} reminder_config_t;

typedef struct {
  reminder_config_t config;
  bool started;
  bool was_in_game;
  bool welcome_pending;
  int reminders;     /* 这一轮已提醒几次 */
  int64_t last_ms;
  int64_t play_ms;   /* 这一轮的连续游玩时间 */
  int64_t away_ms;   /* 这一次离开了多久 */
} reminder_t;

extern const reminder_config_t REMINDER_DEFAULT_CONFIG;

void reminder_init(reminder_t *r, const reminder_config_t *config);

/* 每隔几秒调用一次。now_ms 必须是单调时钟：它不受系统时间调整影响，
 * 而且在主机休眠期间照常走（2026-12-26 在固件 13.60 上实测）。 */
reminder_event_t reminder_tick(reminder_t *r, int64_t now_ms, bool in_game);

#endif
