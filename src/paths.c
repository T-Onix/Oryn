#include "paths.h"
#include <string.h>

static gchar* get_executable_dir(void) {
    gchar *exe = g_file_read_link("/proc/self/exe", NULL);
    if (!exe) return NULL;
    gchar *dir = g_path_get_dirname(exe);
    g_free(exe);
    return dir;
}

static GPtrArray* get_resource_roots(void) {
    GPtrArray *roots = g_ptr_array_new_with_free_func(g_free);

    // User data first so custom themes and icons override packaged assets.
    g_ptr_array_add(roots, g_build_filename(g_get_user_data_dir(), "oryn", NULL));

    gchar *exe_dir = get_executable_dir();
    if (exe_dir) {
        // Checkout build: <repo>/oryn with <repo>/assets.
        gchar *exe_assets = g_build_filename(exe_dir, "assets", NULL);
        if (g_file_test(exe_assets, G_FILE_TEST_IS_DIR))
            g_ptr_array_add(roots, exe_assets);
        else
            g_free(exe_assets);
        // Installed build: <prefix>/bin/oryn with <prefix>/share/oryn.
        g_ptr_array_add(roots, g_build_filename(exe_dir, "..", "share", "oryn", NULL));
        g_free(exe_dir);
    }

    if (g_file_test("assets", G_FILE_TEST_IS_DIR))
        g_ptr_array_add(roots, g_strdup("assets"));

    g_ptr_array_add(roots, g_strdup("/usr/local/share/oryn"));
    g_ptr_array_add(roots, g_strdup("/usr/share/oryn"));
    return roots;
}

static gchar* find_in_roots(const gchar *primary_rel, const gchar *fallback_rel) {
    GPtrArray *roots = get_resource_roots();
    gchar *found = NULL;
    const gchar *rels[2] = { primary_rel, fallback_rel };

    for (guint i = 0; i < roots->len && !found; i++) {
        const gchar *root = g_ptr_array_index(roots, i);
        for (int j = 0; j < 2 && !found; j++) {
            if (!rels[j]) continue;
            gchar *path = g_build_filename(root, rels[j], NULL);
            if (g_file_test(path, G_FILE_TEST_EXISTS))
                found = path;
            else
                g_free(path);
        }
    }

    g_ptr_array_free(roots, TRUE);
    return found;
}

GPtrArray* get_theme_dirs(void) {
    GPtrArray *roots = get_resource_roots();
    GPtrArray *dirs = g_ptr_array_new_with_free_func(g_free);

    for (guint i = 0; i < roots->len; i++) {
        gchar *dir = g_build_filename(g_ptr_array_index(roots, i), "themes", NULL);
        if (g_file_test(dir, G_FILE_TEST_IS_DIR))
            g_ptr_array_add(dirs, dir);
        else
            g_free(dir);
    }

    g_ptr_array_free(roots, TRUE);
    return dirs;
}

gchar* get_icon_path(const gchar *icon_name) {
    if (!icon_name) return NULL;
    gchar *rel = g_build_filename("icons", icon_name, NULL);
    gchar *found = find_in_roots(rel, NULL);
    g_free(rel);
    if (found) return found;

    g_printerr("Warning: icon not found: %s\n", icon_name);
    return g_build_filename(g_get_user_data_dir(), "oryn", "icons", icon_name, NULL);
}

gchar* get_style_path(void) {
    gchar *found = find_in_roots("style.css", "css/style.css");
    if (found) return found;

    g_printerr("Warning: style.css not found in any resource directory\n");
    return g_build_filename(g_get_user_data_dir(), "oryn", "style.css", NULL);
}

gchar* get_layout_css_path(void) {
    return find_in_roots("style-layout.css", "css/style-layout.css");
}

gchar* get_theme_path(const gchar *name) {
    if (!name || !name[0] || strchr(name, '/')) return NULL;
    gchar *filename = g_strdup_printf("%s.css", name);
    gchar *rel = g_build_filename("themes", filename, NULL);
    gchar *found = find_in_roots(rel, NULL);
    g_free(rel);
    g_free(filename);
    return found;
}

void free_path(gchar *path) {
    g_free(path);
}
