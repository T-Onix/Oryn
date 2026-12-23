#ifndef PATHS_H
#define PATHS_H

#include <glib.h>

// Get the path to an icon file
// Tries in order: ./assets/icons/, ~/.local/share/oryn/icons/, /usr/share/oryn/icons/
gchar* get_icon_path(const gchar *icon_name);

// Get the path to style.css
// Tries in order: ./assets/css/style.css, ~/.local/share/oryn/style.css, /usr/share/oryn/style.css
gchar* get_style_path(void);

// Free path string
void free_path(gchar *path);

#endif // PATHS_H
