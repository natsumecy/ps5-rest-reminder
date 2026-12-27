#include "messages.h"

/* 标题里的分钟数要和 REMINDER_DEFAULT_CONFIG 一致，测试会检查。 */
static const message_t MESSAGES[] = {
  [REMINDER_FIRST] = { "已连续游玩 50 分钟", "在感到疲劳之前，回桌面休息一下吧" },
  [REMINDER_SECOND] = { "已连续游玩 75 分钟", "找个合适的时机，休息一下吧" },
  [REMINDER_WELCOME_BACK] = { "休息完成", "已重新开始计时" },
};

message_t message_for(reminder_event_t event) { return MESSAGES[event]; }
