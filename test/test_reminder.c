/* SPDX-License-Identifier: GPL-3.0-or-later */
/* docs/SPEC.md 第 6 章的验收测试（第 12 条“只有一个实例”属于 payload，不在这里）。 */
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

/* 显示宽度：拉丁字母算 1，中日韩文字和全角标点算 2。 */
static int width(const char *s) {
  int w = 0;
  for (; *s; s++) {
    unsigned char c = (unsigned char)*s;
    if ((c & 0xC0) == 0x80) continue;   /* UTF-8 后续字节 */
    w += c >= 0xE1 ? 2 : 1;
  }
  return w;
}

static void test_messages(void) {
  static const char *const banned[] = {
    "must", "should", "too long", "warning", "addict", "沉迷", "过度", "超过", "警告",
    "必须", "应该", "！", "!", "\"", "\\", "\n",
  };
  static const char *const home[LANGUAGE_COUNT] = {
    [LANGUAGE_ENGLISH] = "home screen", [LANGUAGE_CHINESE_SIMPLIFIED] = "桌面",
    [LANGUAGE_CHINESE_TRADITIONAL] = "主畫面", [LANGUAGE_JAPANESE] = "ホーム画面",
    [LANGUAGE_KOREAN] = "홈 화면", [LANGUAGE_FRENCH] = "écran d'accueil",
    [LANGUAGE_GERMAN] = "Home-Bildschirm",
  };
  const reminder_config_t *c = &REMINDER_DEFAULT_CONFIG;
  char first[8], second[8];
  bool clean = true, fits = true, minutes = true, says_home = true;
  snprintf(first, sizeof first, "%d", (int)(c->first_ms / MIN));
  snprintf(second, sizeof second, "%d", (int)(c->second_ms / MIN));

  for (int i = 0; i < LANGUAGE_COUNT; i++) {
    language_t l = (language_t)i;
    /* 从 REMINDER_NONE 的位置开始，那一格检查“已启动”。 */
    for (int e = REMINDER_NONE; e <= REMINDER_WELCOME_BACK; e++) {
      message_t m = e == REMINDER_NONE ? message_installed(l) : message_for((reminder_event_t)e, l);
      for (size_t j = 0; j < sizeof banned / sizeof *banned; j++)
        if (strstr(m.title, banned[j]) || strstr(m.body, banned[j])) clean = false;
      if (width(m.title) > 22 || width(m.body) > 40) {
        printf("     太长：%s (%d) / %s (%d)\n", m.title, width(m.title), m.body, width(m.body));
        fits = false;
      }
    }
    if (!strstr(message_for(REMINDER_FIRST, l).title, first) ||
        !strstr(message_for(REMINDER_SECOND, l).title, second) ||
        !strstr(message_installed(l).body, first)) minutes = false;
    if (!strstr(message_for(REMINDER_FIRST, l).body, home[i])) says_home = false;
  }
  check("文案不含禁用词和会弄坏 JSON 的字符", clean);
  check("每种语言都不会被截断", fits);
  check("文案里的分钟数和实际一致", minutes);
  check("第一次提醒说明要回桌面", says_home);

  static const struct { int system; language_t want; } map[] = {
    { 0, LANGUAGE_JAPANESE }, { 1, LANGUAGE_ENGLISH }, { 18, LANGUAGE_ENGLISH },
    { 2, LANGUAGE_FRENCH }, { 22, LANGUAGE_FRENCH }, { 4, LANGUAGE_GERMAN },
    { 9, LANGUAGE_KOREAN }, { 10, LANGUAGE_CHINESE_TRADITIONAL },
    { 11, LANGUAGE_CHINESE_SIMPLIFIED }, { 3, LANGUAGE_ENGLISH }, { -1, LANGUAGE_ENGLISH },
  };
  bool mapped = true;
  for (size_t i = 0; i < sizeof map / sizeof *map; i++)
    if (language_from_system(map[i].system) != map[i].want) mapped = false;
  check("跟随系统语言，没有的语言用英文", mapped);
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
