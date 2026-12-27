/* README 第 6 章的验收测试（第 12 条“只有一个实例”属于 payload，不在这里）。 */
#include <stdio.h>
#include <string.h>

#include "../src/messages.h"
#include "../src/reminder.h"

#define SEC 1000LL
#define MIN (60 * SEC)
#define STEP (2 * SEC)

static reminder_t r;
static int64_t now;
static char events[64];   /* 1=第一次 2=第二次 W=回来了 */
static int failures;

static void tick(bool in_game) {
  reminder_event_t e = reminder_tick(&r, now, in_game);
  if (e == REMINDER_NONE) return;
  size_t n = strlen(events);
  if (n + 1 < sizeof events) events[n] = " 12W"[e];
}

static void start(void) {
  reminder_init(&r, &REMINDER_DEFAULT_CONFIG);
  now = 1000 * MIN;
  memset(events, 0, sizeof events);
}

/* 先切换到该状态，再停留 duration。 */
static void stay(bool in_game, int64_t duration) {
  tick(in_game);
  for (int64_t t = 0; t < duration; t += STEP) { now += STEP; tick(in_game); }
}
static void play(int64_t d) { stay(true, d); }
static void home(int64_t d) { stay(false, d); }
static void sleep_console(int64_t d) { now += d; }

static void expect(const char *name, const char *want) {
  bool ok = !strcmp(events, want);
  printf("%s %s", ok ? "ok  " : "FAIL", name);
  if (!ok) { printf("  want \"%s\" got \"%s\"", want, events); failures++; }
  printf("\n");
}

static void check(const char *name, bool ok) {
  printf("%s %s\n", ok ? "ok  " : "FAIL", name);
  if (!ok) failures++;
}

static void test_messages(void) {
  static const char *const banned[] = {
    "沉迷", "过度", "超过", "警告", "必须", "应该", "！", "!", "\"", "\\", "\n",
  };
  const reminder_config_t *c = &REMINDER_DEFAULT_CONFIG;
  char first[64], second[64];
  bool clean = true;
  for (int e = REMINDER_FIRST; e <= REMINDER_WELCOME_BACK; e++) {
    message_t m = message_for((reminder_event_t)e);
    for (size_t i = 0; i < sizeof banned / sizeof *banned; i++)
      if (strstr(m.title, banned[i]) || strstr(m.body, banned[i])) clean = false;
  }
  check("文案不含禁用词和会弄坏 JSON 的字符", clean);
  snprintf(first, sizeof first, "已连续游玩 %d 分钟", (int)(c->first_ms / MIN));
  snprintf(second, sizeof second, "已连续游玩 %d 分钟", (int)(c->second_ms / MIN));
  check("标题里的分钟数和实际一致", !strcmp(message_for(REMINDER_FIRST).title, first) &&
                                    !strcmp(message_for(REMINDER_SECOND).title, second));
  check("第一次提醒带上“回桌面”", strstr(message_for(REMINDER_FIRST).body, "回桌面"));
}

int main(void) {
  start(); play(50 * MIN - STEP);
  expect("1a 不到 50 分钟不提醒", "");
  play(STEP);
  expect("1b 满 50 分钟，第一次提醒", "1");
  play(25 * MIN - STEP);
  expect("2a 不到 75 分钟不再提醒", "1");
  play(STEP);
  expect("2b 满 75 分钟，第二次提醒", "12");
  play(105 * MIN);
  expect("3  玩到 3 小时，保持安静", "12");

  start(); play(40 * MIN); home(3 * MIN); play(10 * MIN - STEP);
  expect("4a 短暂离开不计入游玩", "");
  play(STEP);
  expect("4b 短暂离开不清零", "1");

  start(); play(50 * MIN); home(5 * MIN);
  expect("5a 在桌面上不弹欢迎", "1");
  play(0);
  expect("5b 休息满 5 分钟，回来时欢迎", "1W");
  play(50 * MIN - STEP);
  expect("5c 重新计时", "1W");
  play(STEP);
  expect("5d 新一轮照常提醒", "1W1");

  start(); play(50 * MIN); home(5 * MIN - 2 * STEP); play(1 * MIN);
  expect("5e 离开不到 5 分钟不欢迎", "1");

  start(); play(50 * MIN); sleep_console(60 * MIN); play(0);
  expect("6a 游戏中休眠 1 小时，回来时欢迎", "1W");
  play(50 * MIN - STEP);
  expect("6b 休眠不算游玩", "1W");

  start(); play(50 * MIN); home(10 * SEC); sleep_console(60 * MIN);
  home(30 * SEC); play(0);
  expect("6c 经桌面休眠、经桌面回来（实测的样子）", "1W");

  start(); play(40 * MIN); sleep_console(3 * MIN); play(10 * MIN - STEP);
  expect("6d 短休眠不算游玩", "");
  play(STEP);
  expect("6e 短休眠不清零", "1");

  start(); play(30 * MIN); home(3 * MIN); play(20 * MIN);
  expect("7  3 分钟内换游戏，算连续", "1");

  start(); play(0);
  expect("8a 启动后第一次进游戏不欢迎", "");
  start(); home(30 * MIN); play(0);
  expect("8b 启动后在桌面久待再进游戏，也不欢迎", "");

  start(); home(180 * MIN);
  expect("9  一直在桌面，什么都不弹", "");

  start(); play(40 * MIN); home(5 * MIN); play(50 * MIN - STEP);
  expect("10a 没提醒过就不欢迎，并重新计时", "");
  play(STEP);
  expect("10b 重新计满 50 分钟才提醒", "1");

  /* 系统时间不是输入，调整它碰不到状态机；这里只确认时钟倒退也不出错。 */
  start(); play(40 * MIN); now -= 60 * MIN; play(10 * MIN - STEP);
  expect("11a 时钟倒退不误弹", "");
  play(STEP);
  expect("11b 时钟倒退不算休息", "1");

  start(); play(50 * MIN - STEP); home(1 * MIN);
  expect("规则6 不在桌面上弹提醒", "");

  start(); play(20 * MIN); home(4 * MIN); play(10 * MIN); home(4 * MIN);
  play(20 * MIN);
  expect("规则3 多次短暂离开不累加成休息", "1");

  start(); play(80 * MIN); home(6 * MIN); play(80 * MIN);
  expect("规则4 休息后提醒次数清零", "12W12");

  start(); play(49 * MIN); now += 3256; tick(true); play(58 * SEC);
  expect("实测的 3.3 秒延迟不当成休眠", "1");

  test_messages();

  printf(failures ? "\n%d 项失败\n" : "\n全部通过\n", failures);
  return failures != 0;
}
