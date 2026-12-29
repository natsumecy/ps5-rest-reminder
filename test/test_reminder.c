// SPDX-License-Identifier: GPL-3.0-or-later
// Tests of the state machine and the notification text. The payload itself: test_payload.py.
#include <stdio.h>
#include <string.h>

#include "../src/messages.h"
#include "../src/reminder.h"

#define SEC 1000LL
#define MIN (60 * SEC)
#define STEP (2 * SEC)

static reminder_t r;
static int64_t now;
static char events[64];   // 1 first, 2 second, A again, s short break, W welcome back
static int failures;

static void tick(bool in_game) {
  reminder_event_t e = reminder_tick(&r, now, in_game);
  if (e == REMINDER_NONE) return;
  size_t n = strlen(events);
  if (n + 1 < sizeof events) events[n] = " 12AsW"[e];
}

static void start(void) {
  reminder_init(&r, &REMINDER_DEFAULT_CONFIG);
  now = 1000 * MIN;
  memset(events, 0, sizeof events);
}

// Switches to a state and stays there for the given time.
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

// Display width: Latin letters count as 1, CJK characters and full-width punctuation as 2.
static int width(const char *s) {
  int w = 0;
  for (; *s; s++) {
    unsigned char c = (unsigned char)*s;
    if ((c & 0xC0) == 0x80) continue;   // UTF-8 continuation byte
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
    [LANGUAGE_ENGLISH] = "home screen", [LANGUAGE_CHINESE_SIMPLIFIED] = "主画面",
    [LANGUAGE_CHINESE_TRADITIONAL] = "主頁畫面", [LANGUAGE_JAPANESE] = "ホーム画面",
    [LANGUAGE_KOREAN] = "홈 화면", [LANGUAGE_FRENCH] = "écran d'accueil",
    [LANGUAGE_GERMAN] = "Home-Bildschirm",
  };
  const reminder_config_t *c = &REMINDER_DEFAULT_CONFIG;
  char first[8], second[8], again[8], rest[8];
  bool clean = true, fits = true, minutes = true, says_home = true;
  snprintf(first, sizeof first, "%d", (int)(c->first_ms / MIN));
  snprintf(second, sizeof second, "%d", (int)(c->second_ms / MIN));
  snprintf(again, sizeof again, "%d", (int)(c->again_ms / MIN));
  snprintf(rest, sizeof rest, "%d", (int)(c->rest_ms / MIN));

  for (int i = 0; i < LANGUAGE_COUNT; i++) {
    language_t l = (language_t)i;
    // The REMINDER_NONE slot stands for the launch message.
    for (int e = REMINDER_NONE; e <= REMINDER_WELCOME_BACK; e++) {
      message_t m = e == REMINDER_NONE ? message_started(l) : message_for((reminder_event_t)e, l);
      for (size_t j = 0; j < sizeof banned / sizeof *banned; j++)
        if (strstr(m.title, banned[j]) || strstr(m.body, banned[j])) clean = false;
      if (width(m.title) > 22 || width(m.body) > 40) {
        printf("     too long: %s (%d) / %s (%d)\n", m.title, width(m.title), m.body, width(m.body));
        fits = false;
      }
    }
    if (!strstr(message_for(REMINDER_FIRST, l).title, first) ||
        !strstr(message_for(REMINDER_SECOND, l).title, second) ||
        !strstr(message_for(REMINDER_AGAIN, l).title, again) ||
        !strstr(message_for(REMINDER_AGAIN, l).body, rest) ||
        !strstr(message_for(REMINDER_SHORT_BREAK, l).body, rest) ||
        !strstr(message_started(l).body, first)) minutes = false;
    if (!strstr(message_for(REMINDER_FIRST, l).body, home[i])) says_home = false;
  }
  check("text: no banned words, nothing that breaks the JSON", clean);
  check("text: fits in every language", fits);
  check("text: minutes match the configuration", minutes);
  check("text: first reminder mentions the home screen", says_home);

  static const struct { int system; language_t want; } map[] = {
    { 0, LANGUAGE_JAPANESE }, { 1, LANGUAGE_ENGLISH }, { 18, LANGUAGE_ENGLISH },
    { 2, LANGUAGE_FRENCH }, { 22, LANGUAGE_FRENCH }, { 4, LANGUAGE_GERMAN },
    { 9, LANGUAGE_KOREAN }, { 10, LANGUAGE_CHINESE_TRADITIONAL },
    { 11, LANGUAGE_CHINESE_SIMPLIFIED }, { 3, LANGUAGE_ENGLISH }, { -1, LANGUAGE_ENGLISH },
  };
  bool mapped = true;
  for (size_t i = 0; i < sizeof map / sizeof *map; i++)
    if (language_from_system(map[i].system) != map[i].want) mapped = false;
  check("text: follows the system language, English for all others", mapped);
}

int main(void) {
  start(); play(50 * MIN - STEP);
  expect("1a  nothing before 50 minutes", "");
  play(STEP);
  expect("1b  first reminder at 50 minutes", "1");
  play(25 * MIN - STEP);
  expect("2a  nothing more before 75 minutes", "1");
  play(STEP);
  expect("2b  second reminder at 75 minutes", "12");
  play(105 * MIN);
  expect("3   quiet for the rest of 3 hours", "12");

  start(); play(40 * MIN); home(3 * MIN); play(10 * MIN - STEP);
  expect("4a  a short time away is not play time", "");
  play(STEP);
  expect("4b  a short time away does not reset", "1");

  start(); play(50 * MIN); home(5 * MIN);
  expect("5a  no welcome on the home screen", "1");
  play(0);
  expect("5b  welcome after a 5 minute break", "1W");
  play(50 * MIN - STEP);
  expect("5c  timer starts over", "1W");
  play(STEP);
  expect("5d  reminds again after the break", "1W1");

  start(); play(50 * MIN); home(5 * MIN - 2 * STEP); play(1 * MIN);
  expect("5e  less than 5 minutes is a short break", "1s");

  start(); play(50 * MIN); sleep_console(60 * MIN); play(0);
  expect("6a  welcome after an hour in rest mode", "1W");
  play(50 * MIN - STEP);
  expect("6b  rest mode is not play time", "1W");

  start(); play(50 * MIN); home(10 * SEC); sleep_console(60 * MIN);
  home(30 * SEC); play(0);
  expect("6c  rest mode entered and left through the home screen", "1W");

  start(); play(40 * MIN); sleep_console(3 * MIN); play(10 * MIN - STEP);
  expect("6d  short rest mode is not play time", "");
  play(STEP);
  expect("6e  short rest mode does not reset", "1");

  start(); play(30 * MIN); home(3 * MIN); play(20 * MIN);
  expect("7   switching games within 3 minutes is continuous play", "1");

  start(); play(0);
  expect("8a  no welcome in the first game", "");
  start(); home(30 * MIN); play(0);
  expect("8b  no welcome after a long time on the home screen first", "");

  start(); home(180 * MIN);
  expect("9   nothing on the home screen", "");

  start(); play(40 * MIN); home(5 * MIN); play(50 * MIN - STEP);
  expect("10a no welcome if there was no reminder", "");
  play(STEP);
  expect("10b timer starts over all the same", "1");

  // The system time is not an input, so changing it cannot matter. This only covers a clock that runs back.
  start(); play(40 * MIN); now -= 60 * MIN; play(10 * MIN - STEP);
  expect("11a no false reminder when the clock runs back", "");
  play(STEP);
  expect("11b a clock that runs back is not a break", "1");

  start(); play(50 * MIN - STEP); home(1 * MIN);
  expect("no reminder on the home screen", "");

  start(); play(20 * MIN); home(4 * MIN); play(10 * MIN); home(4 * MIN);
  play(20 * MIN);
  expect("short times away do not add up to a break", "1");

  start(); play(80 * MIN); home(6 * MIN); play(80 * MIN);
  expect("both reminders come again after a break", "12W12");

  start(); play(50 * MIN); home(1 * MIN - 2 * STEP); play(25 * MIN);
  expect("12a under a minute away is no break at all", "12");

  start(); play(60 * MIN); home(2 * MIN); play(25 * MIN - STEP);
  expect("12b short break: next reminder is not before 25 minutes", "1s");
  play(STEP);
  expect("12c short break: next reminder after 25 minutes", "1sA");
  play(105 * MIN);
  expect("12d then quiet again", "1sA");
  home(2 * MIN); play(25 * MIN);
  expect("12e another short break works the same way", "1sAsA");
  home(5 * MIN); play(50 * MIN);
  expect("12f a full break starts over", "1sAsAW1");

  start(); play(90 * MIN); home(3 * MIN); play(25 * MIN);
  expect("12g a short break after the second reminder is not the end", "12sA");

  start(); play(50 * MIN); home(2 * MIN); play(5 * MIN); home(2 * MIN); play(5 * MIN);
  expect("12h only the first short break is mentioned", "1s");
  play(15 * MIN);
  expect("12i later ones only pause the timer", "1sA");

  start(); play(50 * MIN); home(2 * MIN); play(5 * MIN); home(5 * MIN); play(0);
  expect("12j a full break after a short one is welcomed", "1sW");

  start(); play(50 * MIN); sleep_console(3 * MIN); play(0);
  expect("12k short rest mode is a short break", "1s");

  start(); play(49 * MIN); now += 3256; tick(true); play(58 * SEC);
  expect("a 3.3 second delay (seen on a console) is not rest mode", "1");

  test_messages();

  printf(failures ? "\n%d failed\n" : "\nall passed\n", failures);
  return failures != 0;
}
