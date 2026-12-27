// SPDX-License-Identifier: GPL-3.0-or-later
#include "messages.h"

// Long text is cut off with an ellipsis: about 42 Latin letters of the subtitle fit on the console.
// Counting Latin letters as 1 and CJK as 2, titles may be up to 22 wide and subtitles up to 40. The
// tests check this, and that the minutes match REMINDER_DEFAULT_CONFIG.
static const message_t MESSAGES[LANGUAGE_COUNT][4] = {
  [LANGUAGE_ENGLISH] = {
    [REMINDER_FIRST] = { "50 minutes of play", "Take a break on the home screen." },
    [REMINDER_SECOND] = { "75 minutes of play", "Take a break before you feel tired." },
    [REMINDER_WELCOME_BACK] = { "Break complete", "The timer has been reset." },
  },
  [LANGUAGE_CHINESE_SIMPLIFIED] = {
    [REMINDER_FIRST] = { "已连续游玩 50 分钟", "在感到疲劳之前，回桌面休息一下吧" },
    [REMINDER_SECOND] = { "已连续游玩 75 分钟", "找个合适的时机，休息一下吧" },
    [REMINDER_WELCOME_BACK] = { "休息完成", "已重新开始计时" },
  },
  [LANGUAGE_CHINESE_TRADITIONAL] = {
    [REMINDER_FIRST] = { "已連續遊玩 50 分鐘", "在感到疲勞之前，回主畫面休息一下吧" },
    [REMINDER_SECOND] = { "已連續遊玩 75 分鐘", "找個合適的時機，休息一下吧" },
    [REMINDER_WELCOME_BACK] = { "休息完成", "已重新開始計時" },
  },
  [LANGUAGE_JAPANESE] = {
    [REMINDER_FIRST] = { "連続プレイ時間 50分", "疲れる前に、ホーム画面で休憩しましょう" },
    [REMINDER_SECOND] = { "連続プレイ時間 75分", "区切りのよいところで休憩しましょう" },
    [REMINDER_WELCOME_BACK] = { "休憩完了", "タイマーをリセットしました" },
  },
  [LANGUAGE_KOREAN] = {
    [REMINDER_FIRST] = { "연속 플레이 50분", "피곤해지기 전에 홈 화면에서 쉬어 가세요" },
    [REMINDER_SECOND] = { "연속 플레이 75분", "적당한 때에 잠시 쉬어 가세요" },
    [REMINDER_WELCOME_BACK] = { "휴식 완료", "시간을 다시 측정합니다" },
  },
  [LANGUAGE_FRENCH] = {
    [REMINDER_FIRST] = { "50 minutes de jeu", "Faites une pause sur l'écran d'accueil." },
    [REMINDER_SECOND] = { "75 minutes de jeu", "Faites une pause avant la fatigue." },
    [REMINDER_WELCOME_BACK] = { "Pause terminée", "Le minuteur a été réinitialisé." },
  },
  [LANGUAGE_GERMAN] = {
    [REMINDER_FIRST] = { "50 Minuten gespielt", "Mach im Home-Bildschirm eine Pause." },
    [REMINDER_SECOND] = { "75 Minuten gespielt", "Mach eine Pause, bevor du müde wirst." },
    [REMINDER_WELCOME_BACK] = { "Pause beendet", "Der Timer wurde zurückgesetzt." },
  },
};

static const message_t INSTALLED[LANGUAGE_COUNT] = {
  [LANGUAGE_ENGLISH] = { "Rest Reminder is on", "Suggests a break after 50 min of play." },
  [LANGUAGE_CHINESE_SIMPLIFIED] = { "Rest Reminder 已启动", "连续游玩 50 分钟后，会提醒你休息" },
  [LANGUAGE_CHINESE_TRADITIONAL] = { "Rest Reminder 已啟動", "連續遊玩 50 分鐘後，會提醒你休息" },
  [LANGUAGE_JAPANESE] = { "Rest Reminder 起動中", "50分プレイすると、休憩をお知らせします" },
  [LANGUAGE_KOREAN] = { "Rest Reminder 시작됨", "50분 플레이하면 휴식을 알려 드립니다" },
  [LANGUAGE_FRENCH] = { "Rest Reminder activé", "Pause suggérée après 50 min de jeu." },
  [LANGUAGE_GERMAN] = { "Rest Reminder aktiv", "Pausenhinweis nach 50 Min. Spielzeit." },
};

language_t language_from_system(int system_language) {
  switch (system_language) {
  case 0: return LANGUAGE_JAPANESE;
  case 2: case 22: return LANGUAGE_FRENCH;   // France, Canada
  case 4: return LANGUAGE_GERMAN;
  case 9: return LANGUAGE_KOREAN;
  case 10: return LANGUAGE_CHINESE_TRADITIONAL;
  case 11: return LANGUAGE_CHINESE_SIMPLIFIED;
  default: return LANGUAGE_ENGLISH;
  }
}

message_t message_for(reminder_event_t event, language_t language) {
  return MESSAGES[language][event];
}

message_t message_installed(language_t language) { return INSTALLED[language]; }
