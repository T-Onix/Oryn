#include "layout.h"
#include <stdio.h>
#include <string.h>

// ========================================
// CONFIG LOADING
// ========================================

LayoutConfig* layout_load_config(void) {
    LayoutConfig *config = g_new0(LayoutConfig, 1);
    
    gchar *config_dir = g_build_filename(g_get_user_config_dir(), "oryn", NULL);
    gchar *config_file = g_build_filename(config_dir, "config.conf", NULL);
    
    // Create config directory if it doesn't exist
    g_mkdir_with_parents(config_dir, 0755);
    
    // Check if config file exists, create default if not
    if (!g_file_test(config_file, G_FILE_TEST_EXISTS)) {
// Around line 22, add to the default config string:
gchar *default_config = 
    "# Oryn Configuration File\n"
    "\n"
    "[General]\n"
    "# Edge to anchor Oryn to\n"
    "# Options: right, left, top, bottom\n"
    "edge = right\n"
    "\n"
    "# Margin from the screen edge (in pixels)\n"
    "margin = 10\n"
    "\n"
    "# Layer to render on\n"
    "# Options: background, bottom, top, overlay\n"
    "layer = top\n"
    "\n"
    "# Exclusive zone: 0 = respect other surfaces, -1 = overlap everything\n"
    "exclusive_zone = 0\n"
    "\n"
    "# Auto-hide the dock after 10 seconds of inactivity\n"
    "# Options: on, off\n"
    "auto_hide = on\n"
    "\n"
    "[MusicPlayer]\n"
    "# Comma-separated list of preferred music players (first = highest priority)\n"
    "# Oryn will search for these in order and latch onto the first one found\n"
    "# Leave empty to connect to any available player\n"
    "# Common names: spotify, vlc, firefox, chromium, mpd, rhythmbox, strawberry\n"
    "preference = spotify,vlc\n"
    "\n"
    "[LocalMusic]\n"
    "# Command used to play local music files when no MPRIS player is active\n"
    "# Uses mpg123 remote-control mode (-R)\n"
    "command = mpg123\n"
    "\n"
    "# Directory scanned recursively for audio files\n"
    "# Leave empty to disable local playback\n"
    "music_dir = ~/Music\n"
    "\n"
    "[Keybinds]\n"
    "# Toggle Oryn visibility (hide/show entire window)\n"
    "toggle_visibility = Super+Shift+M\n"
    "\n"
    "# Toggle expanded section (show/hide album details)\n"
    "toggle_expand = Super+M\n"
    "\n"
    "[Notifications]\n"
    "# Enable/disable notifications\n"
    "enabled = true\n"
    "\n"
    "# Show notification when song changes\n"
    "now_playing = true\n"
    "\n"
    "[Visualizer]\n"                          // NEW SECTION
    "# Enable/disable visualizer (horizontal layout only)\n"
    "enabled = true\n"
    "\n"
    "# Idle timeout in seconds before visualizer appears\n"
    "# Set to 0 to disable auto-activation (visualizer only shows on demand)\n"
    "idle_timeout = 30\n"
    "[VerticalDisplay]\n"                    // ADD THIS ENTIRE SECTION
    "# Enable/disable vertical display (vertical layout only)\n"
    "enabled = true\n"
    "\n"
    "# Idle timeout in seconds before vertical display appears\n"
    "# Set to 0 to disable auto-activation (display only shows on demand)\n"
    "idle_timeout = 5\n";
        
        g_file_set_contents(config_file, default_config, -1, NULL);
        g_print("Created default config at: %s\n", config_file);
    }
    
    // Load config
    GKeyFile *keyfile = g_key_file_new();
    
// Set defaults
config->edge = EDGE_RIGHT;
config->margin = 10;
config->layer = GTK_LAYER_SHELL_LAYER_OVERLAY;
config->exclusive_zone = 0;
config->auto_hide = TRUE;
config->toggle_visibility_bind = g_strdup("Super+Shift+M");
config->toggle_expand_bind = g_strdup("Super+M");
config->notifications_enabled = TRUE;
config->now_playing_enabled = TRUE;
config->visualizer_enabled = TRUE;          // NEW
config->visualizer_idle_timeout = 30;
config->vertical_display_enabled = TRUE;        // ADD THIS
config->vertical_display_scroll_interval = 5;  // 5 second idle timeout (was 60)
config->player_preference = NULL;               // NEW - No preference by default
config->player_preference_count = 0;            // NEW
config->local_music_command = g_strdup("mpg123");
config->local_music_dir = NULL;

    
    if (g_key_file_load_from_file(keyfile, config_file, G_KEY_FILE_NONE, NULL)) {
        // Load General section
        gchar *edge_str = g_key_file_get_string(keyfile, "General", "edge", NULL);
        
        if (edge_str) {
            if (g_strcmp0(edge_str, "left") == 0) {
                config->edge = EDGE_LEFT;
            } else if (g_strcmp0(edge_str, "top") == 0) {
                config->edge = EDGE_TOP;
            } else if (g_strcmp0(edge_str, "bottom") == 0) {
                config->edge = EDGE_BOTTOM;
            } else {
                config->edge = EDGE_RIGHT;
            }
            g_free(edge_str);
        }
        
        config->margin = g_key_file_get_integer(keyfile, "General", "margin", NULL);
        if (config->margin == 0) config->margin = 10;

        gchar *layer_str = g_key_file_get_string(keyfile, "General", "layer", NULL);
        if (layer_str) {
            if (g_strcmp0(layer_str, "background") == 0) {
                config->layer = GTK_LAYER_SHELL_LAYER_BACKGROUND;
            } else if (g_strcmp0(layer_str, "bottom") == 0) {
                config->layer = GTK_LAYER_SHELL_LAYER_BOTTOM;
            } else if (g_strcmp0(layer_str, "top") == 0) {
                config->layer = GTK_LAYER_SHELL_LAYER_TOP;
            } else {
                config->layer = GTK_LAYER_SHELL_LAYER_OVERLAY;
            }
            g_free(layer_str);
        }

        GError *ez_err = NULL;
        gint ez_val = g_key_file_get_integer(keyfile, "General", "exclusive_zone", &ez_err);
        if (!ez_err) {
            config->exclusive_zone = ez_val;
        }
        g_clear_error(&ez_err);

        gchar *auto_hide_str = g_key_file_get_string(keyfile, "General", "auto_hide", NULL);
        if (auto_hide_str) {
            gchar *value = g_ascii_strdown(g_strstrip(auto_hide_str), -1);
            if (g_strcmp0(value, "off") == 0 || g_strcmp0(value, "false") == 0 ||
                g_strcmp0(value, "0") == 0 || g_strcmp0(value, "no") == 0) {
                config->auto_hide = FALSE;
            } else if (g_strcmp0(value, "on") == 0 || g_strcmp0(value, "true") == 0 ||
                       g_strcmp0(value, "1") == 0 || g_strcmp0(value, "yes") == 0) {
                config->auto_hide = TRUE;
            }
            g_free(value);
            g_free(auto_hide_str);
        }

        // Load Keybinds section (optional)
        gchar *vis_bind = g_key_file_get_string(keyfile, "Keybinds", "toggle_visibility", NULL);
        if (vis_bind) {
            g_free(config->toggle_visibility_bind);
            config->toggle_visibility_bind = vis_bind;
        }
        
        gchar *exp_bind = g_key_file_get_string(keyfile, "Keybinds", "toggle_expand", NULL);
        if (exp_bind) {
            g_free(config->toggle_expand_bind);
            config->toggle_expand_bind = exp_bind;
        }
        
        // Load Notifications section (optional)
        GError *error = NULL;
        gboolean notif_enabled = g_key_file_get_boolean(keyfile, "Notifications", "enabled", &error);
        if (!error) {
            config->notifications_enabled = notif_enabled;
        } else {
            g_error_free(error);
            error = NULL;
        }
        
gboolean now_playing = g_key_file_get_boolean(keyfile, "Notifications", "now_playing", &error);
        if (!error) {
            config->now_playing_enabled = now_playing;
        } else {
            g_error_free(error);
            error = NULL;
        }
        
        // Load Visualizer section (optional) - NEW
        gboolean viz_enabled = g_key_file_get_boolean(keyfile, "Visualizer", "enabled", &error);
        if (!error) {
            config->visualizer_enabled = viz_enabled;
        } else {
            g_error_free(error);
            error = NULL;
        }
        
        gint viz_timeout = g_key_file_get_integer(keyfile, "Visualizer", "idle_timeout", &error);
        if (!error) {
            config->visualizer_idle_timeout = viz_timeout;
            if (config->visualizer_idle_timeout < 0) config->visualizer_idle_timeout = 0;
        } else {
            g_error_free(error);
            error = NULL;
        }
    
    
        gboolean vert_enabled = g_key_file_get_boolean(keyfile, "VerticalDisplay", "enabled", &error);
        if (!error) {
            config->vertical_display_enabled = vert_enabled;
        } else {
            g_error_free(error);
            error = NULL;
        }
        
        gint vert_timeout = g_key_file_get_integer(keyfile, "VerticalDisplay", "idle_timeout", &error);
        if (!error) {
            config->vertical_display_scroll_interval = vert_timeout;
            if (config->vertical_display_scroll_interval < 0) config->vertical_display_scroll_interval = 0;
        } else {
            g_error_free(error);
            error = NULL;
        }
        
        // Load MusicPlayer section - NEW
        error = NULL;
        gchar *player_pref_str = g_key_file_get_string(keyfile, "MusicPlayer", "preference", &error);
        if (!error && player_pref_str && strlen(player_pref_str) > 0) {
            // Split by comma and trim whitespace
            gchar **raw_list = g_strsplit(player_pref_str, ",", -1);
            gint raw_count = g_strv_length(raw_list);
            
            // Count non-empty entries
            gint valid_count = 0;
            for (gint i = 0; i < raw_count; i++) {
                gchar *trimmed = g_strstrip(g_strdup(raw_list[i]));
                if (strlen(trimmed) > 0) {
                    valid_count++;
                }
                g_free(trimmed);
            }
            
            // Allocate array for valid entries
            if (valid_count > 0) {
                config->player_preference = g_new0(gchar*, valid_count + 1);  // NULL-terminated
                config->player_preference_count = valid_count;
                
                gint idx = 0;
                for (gint i = 0; i < raw_count; i++) {
                    gchar *trimmed = g_strstrip(g_strdup(raw_list[i]));
                    if (strlen(trimmed) > 0) {
                        config->player_preference[idx++] = trimmed;  // Transfer ownership
                    } else {
                        g_free(trimmed);
                    }
                }
                
                g_print("Player preference: ");
                for (gint i = 0; i < config->player_preference_count; i++) {
                    g_print("%s%s", config->player_preference[i], 
                           i < config->player_preference_count - 1 ? ", " : "");
                }
                g_print("\n");
            }
            
            g_strfreev(raw_list);
            g_free(player_pref_str);
        } else if (error) {
            g_error_free(error);
        }

        // Load LocalMusic section
        error = NULL;
        gchar *local_cmd = g_key_file_get_string(keyfile, "LocalMusic", "command", &error);
        if (!error && local_cmd) {
            gchar *trimmed = g_strstrip(g_strdup(local_cmd));
            if (strlen(trimmed) > 0) {
                config->local_music_command = g_strdup(trimmed);
            }
            g_free(trimmed);
            g_free(local_cmd);
        } else if (error) {
            g_error_free(error);
            error = NULL;
        }

        error = NULL;
        gchar *local_dir = g_key_file_get_string(keyfile, "LocalMusic", "music_dir", &error);
        if (!error && local_dir) {
            gchar *trimmed = g_strstrip(g_strdup(local_dir));
            if (strlen(trimmed) > 0) {
                if (g_str_has_prefix(trimmed, "~/")) {
                    config->local_music_dir = g_build_filename(g_get_home_dir(), trimmed + 2, NULL);
                } else {
                    config->local_music_dir = g_strdup(trimmed);
                }
            }
            g_free(trimmed);
            g_free(local_dir);
        } else if (error) {
            g_error_free(error);
            error = NULL;
        }
    }
    config->is_vertical = (config->edge == EDGE_RIGHT || config->edge == EDGE_LEFT);
    
    g_key_file_free(keyfile);
    g_free(config_file);
    g_free(config_dir);
    
    g_print("Layout: %s edge (%s)\n",
            config->edge == EDGE_RIGHT ? "right" :
            config->edge == EDGE_LEFT ? "left" :
            config->edge == EDGE_TOP ? "top" : "bottom",
            config->is_vertical ? "vertical" : "horizontal");
    g_print("Auto-hide: %s\n", config->auto_hide ? "on" : "off");
    
    return config;
}

void layout_free_config(LayoutConfig *config) {
    if (config) {
        g_free(config->toggle_visibility_bind);
        g_free(config->toggle_expand_bind);
        if (config->player_preference) {
            g_strfreev(config->player_preference);
        }
        g_free(config->local_music_command);
        g_free(config->local_music_dir);
        g_free(config);
    }
}

void layout_set_config_value(const gchar *section, const gchar *key, const gchar *value) {
    if (!section || !key || !value) return;

    gchar *config_dir = g_build_filename(g_get_user_config_dir(), "oryn", NULL);
    gchar *config_file = g_build_filename(config_dir, "config.conf", NULL);
    gchar *contents = NULL;
    if (!g_file_get_contents(config_file, &contents, NULL, NULL)) {
        g_free(config_file);
        g_free(config_dir);
        return;
    }

    gchar **lines = g_strsplit(contents, "\n", -1);
    gsize n_lines = g_strv_length(lines);
    gchar *wanted_section = g_strdup_printf("[%s]", section);

    gint sec_start = -1;
    gint sec_end = (gint)n_lines;
    for (gsize i = 0; i < n_lines; i++) {
        gchar *trimmed = g_strstrip(g_strdup(lines[i]));
        if (sec_start < 0) {
            if (g_strcmp0(trimmed, wanted_section) == 0) sec_start = (gint)i;
        } else if (trimmed[0] == '[' && trimmed[strlen(trimmed) - 1] == ']') {
            sec_end = (gint)i;
            g_free(trimmed);
            break;
        }
        g_free(trimmed);
    }

    gint replace_idx = -1;
    gint insert_idx = -1;
    if (sec_start >= 0) {
        for (gint i = sec_start + 1; i < sec_end; i++) {
            gchar *eq = strchr(lines[i], '=');
            if (!eq) continue;
            gchar *line_key = g_strndup(lines[i], (gsize)(eq - lines[i]));
            gchar *trimmed_key = g_strstrip(line_key);
            if (g_strcmp0(trimmed_key, key) == 0) {
                replace_idx = i;
                g_free(trimmed_key);
                break;
            }
            g_free(trimmed_key);
        }
        if (replace_idx < 0) {
            insert_idx = sec_start + 1;
            for (gint i = sec_start + 1; i < sec_end; i++) {
                gchar *trimmed = g_strstrip(g_strdup(lines[i]));
                if (trimmed[0] != '\0') insert_idx = i + 1;
                g_free(trimmed);
            }
        }
    }

    GPtrArray *out_lines = g_ptr_array_new_with_free_func(g_free);
    for (gsize i = 0; i <= n_lines; i++) {
        if (insert_idx >= 0 && (gsize)insert_idx == i)
            g_ptr_array_add(out_lines, g_strdup_printf("%s = %s", key, value));
        if (i == n_lines) break;
        if (replace_idx >= 0 && (gsize)replace_idx == i)
            g_ptr_array_add(out_lines, g_strdup_printf("%s = %s", key, value));
        else
            g_ptr_array_add(out_lines, g_strdup(lines[i]));
    }

    if (sec_start < 0) {
        gboolean trailing_newline = n_lines > 0 && lines[n_lines - 1][0] == '\0';
        guint end = trailing_newline ? (guint)(n_lines - 1) : (guint)n_lines;
        while (end > 0 && lines[end - 1][0] == '\0') end--;
        g_ptr_array_set_size(out_lines, end);
        if (end > 0 && lines[end - 1][0] != '\0') g_ptr_array_add(out_lines, g_strdup(""));
        g_ptr_array_add(out_lines, g_strdup(wanted_section));
        g_ptr_array_add(out_lines, g_strdup_printf("%s = %s", key, value));
        if (trailing_newline) g_ptr_array_add(out_lines, g_strdup(""));
    }

    g_ptr_array_add(out_lines, NULL);
    gchar *new_contents = g_strjoinv("\n", (gchar **)out_lines->pdata);
    g_file_set_contents(config_file, new_contents, -1, NULL);

    g_free(new_contents);
    g_ptr_array_free(out_lines, TRUE);
    g_free(wanted_section);
    g_strfreev(lines);
    g_free(contents);
    g_free(config_file);
    g_free(config_dir);
}

// ========================================
// WINDOW SETUP
// ========================================

void layout_setup_window_anchors(GtkWindow *window, LayoutConfig *config) {
    // Set anchors based on edge
    gtk_layer_set_anchor(window, GTK_LAYER_SHELL_EDGE_RIGHT, config->edge == EDGE_RIGHT);
    gtk_layer_set_anchor(window, GTK_LAYER_SHELL_EDGE_LEFT, config->edge == EDGE_LEFT);
    gtk_layer_set_anchor(window, GTK_LAYER_SHELL_EDGE_TOP, config->edge == EDGE_TOP);
    gtk_layer_set_anchor(window, GTK_LAYER_SHELL_EDGE_BOTTOM, config->edge == EDGE_BOTTOM);

    gtk_layer_set_margin(window, GTK_LAYER_SHELL_EDGE_LEFT, 0);
    gtk_layer_set_margin(window, GTK_LAYER_SHELL_EDGE_RIGHT, 0);
    gtk_layer_set_margin(window, GTK_LAYER_SHELL_EDGE_TOP, 0);
    gtk_layer_set_margin(window, GTK_LAYER_SHELL_EDGE_BOTTOM, 0);

    // Set margin
    if (config->edge == EDGE_RIGHT) {
        gtk_layer_set_margin(window, GTK_LAYER_SHELL_EDGE_RIGHT, config->margin);
    } else if (config->edge == EDGE_LEFT) {
        gtk_layer_set_margin(window, GTK_LAYER_SHELL_EDGE_LEFT, config->margin);
    } else if (config->edge == EDGE_TOP) {
        gtk_layer_set_margin(window, GTK_LAYER_SHELL_EDGE_TOP, config->margin);
    } else {
        gtk_layer_set_margin(window, GTK_LAYER_SHELL_EDGE_BOTTOM, config->margin);
    }
}

// ========================================
// CONTROL BAR
// ========================================

void layout_apply_control_bar(LayoutConfig *config, GtkWidget *control_bar) {
    GtkOrientation orientation = config->is_vertical ? GTK_ORIENTATION_VERTICAL : GTK_ORIENTATION_HORIZONTAL;
    gtk_orientable_set_orientation(GTK_ORIENTABLE(control_bar), orientation);
    gtk_box_set_spacing(GTK_BOX(control_bar), 8);

    gtk_widget_remove_css_class(control_bar, "control-container");
    gtk_widget_remove_css_class(control_bar, "control-container-horizontal");
    gtk_widget_add_css_class(control_bar, config->is_vertical ? "control-container" : "control-container-horizontal");
    gtk_widget_set_halign(control_bar, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(control_bar, GTK_ALIGN_CENTER);
    gtk_widget_set_hexpand(control_bar, FALSE);
    gtk_widget_set_vexpand(control_bar, FALSE);

    if (config->is_vertical) {
        gtk_widget_set_size_request(control_bar, 70, 240);
    } else {
        gtk_widget_set_size_request(control_bar, 240, 60);
    }
}

GtkWidget* layout_create_control_bar(LayoutConfig *config,
                                      GtkWidget **prev_btn,
                                      GtkWidget **play_btn,
                                      GtkWidget **next_btn,
                                      GtkWidget **expand_btn) {
    GtkWidget *control_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);

    // Create buttons (widgets created externally, we just arrange them)
    gtk_box_append(GTK_BOX(control_bar), *prev_btn);
    gtk_box_append(GTK_BOX(control_bar), *play_btn);
    gtk_box_append(GTK_BOX(control_bar), *next_btn);
    gtk_box_append(GTK_BOX(control_bar), *expand_btn);
    layout_apply_control_bar(config, control_bar);

    return control_bar;
}

// ========================================
// EXPANDED SECTION
// ========================================

void layout_apply_expanded_section(LayoutConfig *config, GtkWidget *expanded_section,
                                    ExpandedWidgets *widgets) {
    GtkWidget *owned[] = {
        widgets->album_cover, widgets->source_label, widgets->track_title,
        widgets->artist_label, widgets->progress_bar, widgets->time_remaining,
        widgets->immersive_view_btn, widgets->settings_btn
    };
    gboolean held[G_N_ELEMENTS(owned)] = {FALSE};
    for (gsize i = 0; i < G_N_ELEMENTS(owned); i++) {
        if (owned[i] && gtk_widget_get_parent(owned[i])) {
            g_object_ref(owned[i]);
            held[i] = TRUE;
            gtk_widget_unparent(owned[i]);
        }
    }
    GtkWidget *child;
    while ((child = gtk_widget_get_first_child(expanded_section)))
        gtk_box_remove(GTK_BOX(expanded_section), child);

    gtk_widget_remove_css_class(expanded_section, "expanded-section");
    gtk_widget_remove_css_class(expanded_section, "expanded-section-horizontal");
    gtk_widget_set_hexpand(widgets->source_label, TRUE);

    if (config->is_vertical) {
        gtk_orientable_set_orientation(GTK_ORIENTABLE(expanded_section), GTK_ORIENTATION_VERTICAL);
        gtk_box_set_spacing(GTK_BOX(expanded_section), 8);
        gtk_widget_add_css_class(expanded_section, "expanded-section");
        gtk_widget_set_halign(expanded_section, GTK_ALIGN_CENTER);
        gtk_widget_set_valign(expanded_section, GTK_ALIGN_CENTER);

        gtk_box_append(GTK_BOX(expanded_section), widgets->album_cover);
        GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
        gtk_box_append(GTK_BOX(header), widgets->source_label);
        if (widgets->immersive_view_btn) gtk_box_append(GTK_BOX(header), widgets->immersive_view_btn);
        if (widgets->settings_btn) gtk_box_append(GTK_BOX(header), widgets->settings_btn);
        gtk_box_append(GTK_BOX(expanded_section), header);
        gtk_box_append(GTK_BOX(expanded_section), widgets->track_title);
        gtk_box_append(GTK_BOX(expanded_section), widgets->artist_label);
        gtk_box_append(GTK_BOX(expanded_section), widgets->progress_bar);
        gtk_box_append(GTK_BOX(expanded_section), widgets->time_remaining);

        gtk_label_set_xalign(GTK_LABEL(widgets->source_label), 0.5);
        if (GTK_IS_LABEL(widgets->track_title))
            gtk_label_set_xalign(GTK_LABEL(widgets->track_title), 0.5);
        gtk_label_set_xalign(GTK_LABEL(widgets->artist_label), 0.5);
        gtk_label_set_xalign(GTK_LABEL(widgets->time_remaining), 0.5);
        gtk_label_set_max_width_chars(GTK_LABEL(widgets->artist_label), 20);
        gtk_widget_set_size_request(widgets->progress_bar, 140, 14);
    } else {
        gtk_orientable_set_orientation(GTK_ORIENTABLE(expanded_section), GTK_ORIENTATION_HORIZONTAL);
        gtk_box_set_spacing(GTK_BOX(expanded_section), 12);
        gtk_widget_add_css_class(expanded_section, "expanded-section-horizontal");
        gtk_widget_set_halign(expanded_section, GTK_ALIGN_CENTER);
        gtk_widget_set_valign(expanded_section, GTK_ALIGN_CENTER);

        GtkWidget *info_panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
        gtk_widget_set_valign(info_panel, GTK_ALIGN_CENTER);

        gtk_label_set_xalign(GTK_LABEL(widgets->source_label), 0.0);
        if (GTK_IS_LABEL(widgets->track_title)) {
            gtk_label_set_xalign(GTK_LABEL(widgets->track_title), 0.0);
            gtk_label_set_max_width_chars(GTK_LABEL(widgets->track_title), 25);
        }
        gtk_label_set_xalign(GTK_LABEL(widgets->artist_label), 0.0);
        gtk_label_set_xalign(GTK_LABEL(widgets->time_remaining), 0.0);
        gtk_label_set_max_width_chars(GTK_LABEL(widgets->artist_label), 25);
        gtk_widget_set_size_request(widgets->progress_bar, 180, 4);

        GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
        gtk_box_append(GTK_BOX(header), widgets->source_label);
        if (widgets->immersive_view_btn) gtk_box_append(GTK_BOX(header), widgets->immersive_view_btn);
        if (widgets->settings_btn) gtk_box_append(GTK_BOX(header), widgets->settings_btn);

        gtk_box_append(GTK_BOX(info_panel), header);
        gtk_box_append(GTK_BOX(info_panel), widgets->track_title);
        gtk_box_append(GTK_BOX(info_panel), widgets->artist_label);
        gtk_box_append(GTK_BOX(info_panel), widgets->progress_bar);
        gtk_box_append(GTK_BOX(info_panel), widgets->time_remaining);

        gtk_box_append(GTK_BOX(expanded_section), widgets->album_cover);
        gtk_box_append(GTK_BOX(expanded_section), info_panel);
    }
    for (gsize i = 0; i < G_N_ELEMENTS(owned); i++) {
        if (held[i]) g_object_unref(owned[i]);
    }
}

GtkWidget* layout_create_expanded_section(LayoutConfig *config, ExpandedWidgets *widgets) {
    GtkWidget *expanded_section = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    layout_apply_expanded_section(config, expanded_section, widgets);
    return expanded_section;
}

// ========================================
// MAIN CONTAINER
// ========================================

void layout_apply_main_container(LayoutConfig *config, GtkWidget *main_container,
                                  GtkWidget *control_bar, GtkWidget *revealer,
                                  GtkWidget *immersive_revealer) {
    GtkWidget *children[] = {control_bar, revealer, immersive_revealer};
    gboolean held[G_N_ELEMENTS(children)] = {FALSE};
    for (gsize i = 0; i < G_N_ELEMENTS(children); i++) {
        if (children[i] && gtk_widget_get_parent(children[i])) {
            g_object_ref(children[i]);
            held[i] = TRUE;
            gtk_widget_unparent(children[i]);
        }
    }

    GtkWidget *child;
    while ((child = gtk_widget_get_first_child(main_container)))
        gtk_box_remove(GTK_BOX(main_container), child);

    GtkOrientation orientation = config->is_vertical ? GTK_ORIENTATION_HORIZONTAL : GTK_ORIENTATION_VERTICAL;
    gtk_orientable_set_orientation(GTK_ORIENTABLE(main_container), orientation);
    gtk_widget_add_css_class(main_container, "main-container");
    gtk_widget_set_hexpand(main_container, FALSE);
    gtk_widget_set_vexpand(main_container, FALSE);

    if (config->is_vertical) {
        gtk_box_append(GTK_BOX(main_container), control_bar);
        gtk_box_append(GTK_BOX(main_container), immersive_revealer);
        gtk_box_append(GTK_BOX(main_container), revealer);
    } else if (config->edge == EDGE_TOP) {
        gtk_box_append(GTK_BOX(main_container), control_bar);
        gtk_box_append(GTK_BOX(main_container), revealer);
        gtk_box_append(GTK_BOX(main_container), immersive_revealer);
    } else {
        gtk_box_append(GTK_BOX(main_container), immersive_revealer);
        gtk_box_append(GTK_BOX(main_container), revealer);
        gtk_box_append(GTK_BOX(main_container), control_bar);
    }

    for (gsize i = 0; i < G_N_ELEMENTS(children); i++) {
        if (held[i]) g_object_unref(children[i]);
    }
}

GtkWidget* layout_create_main_container(LayoutConfig *config,
                                         GtkWidget *control_bar,
                                         GtkWidget *revealer,
                                         GtkWidget *immersive_revealer) {
    GtkWidget *main_container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    layout_apply_main_container(config, main_container, control_bar, revealer, immersive_revealer);
    return main_container;
}

// ========================================
// HELPER FUNCTIONS
// ========================================

const gchar* layout_get_expand_icon(LayoutConfig *config, gboolean is_expanded) {
    if (config->is_vertical) {
        return is_expanded ? "arrow-right.svg" : "arrow-left.svg";
    } else {
        if (config->edge == EDGE_TOP) {
            return is_expanded ? "arrow-up.svg" : "arrow-down.svg";
        } else {
            return is_expanded ? "arrow-down.svg" : "arrow-up.svg";
        }
    }
}

GtkRevealerTransitionType layout_get_transition_type(LayoutConfig *config) {
    if (config->is_vertical) {
        return GTK_REVEALER_TRANSITION_TYPE_SLIDE_RIGHT;
    } else {
        if (config->edge == EDGE_TOP) {
            return GTK_REVEALER_TRANSITION_TYPE_SLIDE_DOWN;
        } else {
            return GTK_REVEALER_TRANSITION_TYPE_SLIDE_UP;
        }
    }
}

GtkRevealerTransitionType layout_get_edge_transition_type(LayoutConfig *config) {
    if (config->edge == EDGE_RIGHT) return GTK_REVEALER_TRANSITION_TYPE_SLIDE_LEFT;
    if (config->edge == EDGE_LEFT) return GTK_REVEALER_TRANSITION_TYPE_SLIDE_RIGHT;
    if (config->edge == EDGE_TOP) return GTK_REVEALER_TRANSITION_TYPE_SLIDE_DOWN;
    return GTK_REVEALER_TRANSITION_TYPE_SLIDE_UP;
}
