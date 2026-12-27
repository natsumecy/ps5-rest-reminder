// SPDX-License-Identifier: GPL-3.0-or-later
// Notifications in the PS5 system style: icon, title and subtitle.
#ifndef TOAST_H
#define TOAST_H

// Writes the icon to our folder; call once at start. On failure returns -1 and a built-in icon is used.
int toast_install_icon(void);

// The text must not contain quotes, backslashes or line breaks. Returns 0 if the system accepted it;
// otherwise shows a plain text notification instead and returns the error code.
int toast_show(const char *title, const char *body);

#endif
