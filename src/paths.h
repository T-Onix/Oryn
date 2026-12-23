#ifndef PATHS_H
#define PATHS_H

#include <glib.h>

// Resource search order: $XDG_DATA_HOME/oryn, checkout assets, the executable's
// ../share/oryn, /usr/local/share/oryn, and /usr/share/oryn.
GPtrArray* get_theme_dirs(void);
gchar* get_icon_path(const gchar *icon_name);
gchar* get_style_path(void);
gchar* get_layout_css_path(void);
gchar* get_theme_path(const gchar *name);

// Free path string
void free_path(gchar *path);

#endif // PATHS_H
