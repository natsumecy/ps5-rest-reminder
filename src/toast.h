/* PS5 系统样式的通知：图标、主标题、副标题。 */
#ifndef TOAST_H
#define TOAST_H

/* icon 是系统自带图标的名字。文字里不能有引号、反斜杠和换行。
 * 返回 0 表示系统接受了；失败时改弹只有文字的旧样式，并返回错误码。 */
int toast_show(const char *title, const char *body, const char *icon);

#endif
