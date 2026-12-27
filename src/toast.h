/* SPDX-License-Identifier: GPL-3.0-or-later */
/* PS5 系统样式的通知：图标、主标题、副标题。 */
#ifndef TOAST_H
#define TOAST_H

/* 把图标写进自己的目录，启动时调用一次。失败就用系统自带的笑脸，并返回 -1。 */
int toast_install_icon(void);

/* 文字里不能有引号、反斜杠和换行。
 * 返回 0 表示系统接受了；失败时改弹只有文字的旧样式，并返回错误码。 */
int toast_show(const char *title, const char *body);

#endif
