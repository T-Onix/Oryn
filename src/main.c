#include <gtk/gtk.h>
#include <gtk4-layer-shell.h>
#include <gio/gio.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/prctl.h>
#include <glib-unix.h>
#include "layout.h"
#include "paths.h"
#include "notification.h"
#include "art.h"
#include "volume.h"
#include "visualizer.h"
#include "vertical_display.h"
#include "morph-animation-system.h" 

#define AUTO_HIDE_DELAY_SECONDS 10

typedef struct {
    GtkApplication *app;
    GtkWidget *window;
    GtkWidget *window_revealer;
    GtkWidget *window_overlay;
    GtkWidget *view_backdrop;
    gboolean capture_active;
    GtkWidget *auto_hide_sensor;
    gint64 auto_hide_sensor_shown_at;
    guint auto_hide_timer;
    gboolean auto_hidden;
    GtkWidget *revealer;
    GtkWidget *play_icon;
    GtkWidget *expand_icon;
    GtkWidget *album_cover;
    GtkWidget *source_label;
    GtkWidget *track_title;
    GtkWidget *artist_label;
    GtkWidget *time_remaining;
    GtkWidget *progress_bar;
    GtkWidget *expanded_with_volume;
    gboolean is_playing;
    gboolean is_expanded;
    gboolean is_visible;
    gboolean is_seeking;
    GDBusProxy *mpris_proxy;
    gchar *current_player;
    guint update_timer;
    LayoutConfig *layout;
    NotificationState *notification;
    VolumeState *volume;
    gchar *last_track_id;
    guint notification_timer;
    gchar *pending_title;
    gchar *pending_artist;
    gchar *pending_art_url;
    GtkWidget *control_bar_container;
    GtkWidget *control_widget;
    GtkWidget *main_container;
    GtkWidget *expanded_section;
    GtkWidget *prev_btn;
    GtkWidget *play_btn;
    GtkWidget *next_btn;
    GtkWidget *expand_btn;
    
    // Ghost button overlay - purely visual fade effect during morph
    GtkWidget *ghost_overlay;      // Container for ghost buttons
    GtkWidget *ghost_prev_btn;
    GtkWidget *ghost_play_btn;
    GtkWidget *ghost_next_btn;
    GtkWidget *ghost_expand_btn;
    
    VisualizerState *visualizer;       // For horizontal layouts
    VerticalDisplayState *vertical_display;  // NEW - For vertical layouts
    MorphAnimation morph_anim;
    EasingCurve morph_easing;
    guint idle_timer;
    gboolean is_idle_mode;
    guint morph_tick_id;      // Tick callback ID for morph animation (horizontal)
    guint morph_timer;        // Timer for button fade animation (vertical)
    gdouble button_fade_opacity;
    
    // Control bar natural size (with buttons visible) - used as exit animation target
    gint control_bar_width;
    gint control_bar_height;
    
    // Player monitoring - NEW
    guint dbus_watch_id;               // D-Bus name watcher
    guint reconnect_timer;             // Timer for reconnection attempts

    GtkWidget *title_marquee;

    // Immersive view
    gboolean is_immersive_view;
    GtkWidget *immersive_revealer;
    GtkWidget *immersive_panel;
    GtkWidget *immersive_cover;
    GtkWidget *immersive_title;
    GtkWidget *immersive_marquee;
    GtkWidget *immersive_artist;
    GtkWidget *immersive_source;
    GtkWidget *immersive_time;
    GtkWidget *immersive_progress;
    GtkWidget *immersive_search;
    GtkWidget *immersive_only_results;
    GtkWidget *immersive_only_results_btn;
    GtkWidget *immersive_list;
    GtkWidget *immersive_list_scroll;
    VisualizerState *immersive_visualizer;
    GtkWidget *immersive_view_btn;
    GPtrArray *queue_tracks;
    gint queue_current_pos;
    gboolean play_results_only;
    GArray *filtered_positions;
    GArray *shuffle_positions;
    guint results_filter_timer;
    gboolean mpd_filter_flags_saved;
    gboolean mpd_filter_orig_single;
    gboolean mpd_filter_orig_repeat;
    gboolean mpd_filter_orig_random;
    gboolean mpd_filter_was_playing;
    gint mpd_filter_playing_song;
    gint64 mpd_filter_hold_until;
    gchar *immersive_art_url;
    gdouble immersive_opacity;
    guint immersive_fade_timer;
    gdouble immersive_scroll_restore;
    gboolean immersive_scroll_to_current;
    guint immersive_scroll_timer;

    // Local music playback (fallback when no MPRIS player is available)
    gboolean local_active;
    GPtrArray *local_files;
    gint local_index;
    GSubprocess *local_proc;
    GDataInputStream *local_reader;
    GOutputStream *local_in;
    GCancellable *local_cancellable;
    gdouble local_position;
    gdouble local_length;
    gint local_frame_count;

    // Settings panel
    gboolean is_settings_open;
    GtkWidget *settings_btn;
    GtkWidget *settings_revealer;
    GtkWidget *settings_panel;
    GtkWidget *settings_theme_flow;
    GtkWidget *settings_status_label;
    gdouble settings_opacity;
    guint settings_fade_timer;
} AppState;

typedef struct {
    gint pos;
    gchar *title;
    gchar *artist;
    gchar *file;
} QueueTrack;

typedef struct {
    gdouble offset;
    gint64 last_us;
} MarqueeState;

static void update_position(AppState *state);
static void update_metadata(AppState *state);
static void update_playback_status(AppState *state);
static void on_expand_clicked(GtkButton *button, gpointer user_data);
static void on_properties_changed(GDBusProxy *proxy, GVariant *changed_properties,
                                  GStrv invalidated_properties, gpointer user_data);
                                  
static void exit_idle_mode(AppState *state);
static void reset_idle_timer(AppState *state);
static gboolean enter_idle_mode(gpointer user_data);
static gboolean delayed_control_bar_resize(gpointer user_data);
static gboolean enter_vertical_idle_mode(gpointer user_data);
static void exit_vertical_idle_mode(AppState *state);
static void find_active_player(AppState *state);
static void on_shutdown(GtkApplication *app, gpointer user_data);
static void immersive_view_set_open(AppState *state, gboolean open);
static void settings_view_set_open(AppState *state, gboolean open);
static void immersive_view_refresh_queue(AppState *state);
static void immersive_view_update_metadata(AppState *state, const gchar *title, const gchar *artist, const gchar *art_url, const gchar *source);
static void marquee_start(GtkWidget *widget);
static void marquee_stop(GtkWidget *widget);
static void marquee_reset(GtkWidget *widget);
static void set_capture_mode(AppState *state, gboolean enabled);
static void set_expanded_state(AppState *state, gboolean expanded);
static void sync_ghost_button_icons(AppState *state);
static void reset_auto_hide_timer(AppState *state);
static void set_playing_ui(AppState *state, gboolean playing);
static void on_change_value(GtkRange *range, GtkScrollType scroll, gdouble value, gpointer user_data);
static void local_player_start(AppState *state);
static void local_player_deactivate(AppState *state);
static void local_player_play_index(AppState *state, gint index);
static void local_player_toggle(AppState *state);
static void local_player_next(AppState *state);
static void local_player_prev(AppState *state);
static void local_player_fill_queue(AppState *state);
static void local_player_update_position_ui(AppState *state);

// Helper to re-enable CSS transitions after animation
static gboolean re_enable_transitions(gpointer user_data) {
    GtkWidget *widget = GTK_WIDGET(user_data);
    gtk_widget_remove_css_class(widget, "no-transition");
    return G_SOURCE_REMOVE;
}

static AppState *global_state = NULL;

// POSIX signal handlers only write to this pipe; GTK/D-Bus work runs on the main loop.
static gint signal_pipe[2] = {-1, -1};

static void signal_pipe_write(guchar id) {
    ssize_t written = write(signal_pipe[1], &id, 1);
    (void)written;
}

static void sigusr1_handler(int sig) { (void)sig; signal_pipe_write(1); }
static void sigusr2_handler(int sig) { (void)sig; signal_pipe_write(2); }
static void sigrtmin_handler(int sig) { (void)sig; signal_pipe_write(3); }
static void sigrtmin1_handler(int sig) { (void)sig; signal_pipe_write(4); }
static void sigrtmin2_handler(int sig) { (void)sig; signal_pipe_write(5); }
static gboolean start_hidden = FALSE;  // For --start-hidden flag
static gboolean silent_mode = FALSE;   // For -s / --silent flag
static gboolean startup_failed = FALSE;

// Delayed reveal for smooth position changes
static gboolean delayed_reveal_window(gpointer user_data) {
    AppState *state = (AppState *)user_data;
    if (state && state->window_revealer) {
        gtk_revealer_set_reveal_child(GTK_REVEALER(state->window_revealer), TRUE);
    }
    return G_SOURCE_REMOVE;
}

static gboolean morph_animation_tick_callback(GtkWidget *widget,
                                               GdkFrameClock *frame_clock,
                                               gpointer user_data) {
    AppState *state = (AppState *)user_data;
    MorphAnimation *anim = &state->morph_anim;
    
    // Get frame time from GTK's frame clock.
    // CRITICAL: start_time MUST come from this same clock.  It is set to -1
    // as a sentinel by enter/exit_idle_mode; we capture the actual start on
    // the first tick.  Using g_get_monotonic_time() here would be wrong —
    // that's a different clock source and when enter_idle_mode is called from
    // a g_timeout the timeout can fire mid-frame, making the first
    // frame_time land BEFORE start_time → negative progress → snap.
    gint64 now = gdk_frame_clock_get_frame_time(frame_clock);
    if (anim->start_time < 0) {
        anim->start_time = now;   // first tick — anchor here
    }
    gint64 elapsed_us = now - anim->start_time;
    gdouble raw_progress = (gdouble)elapsed_us / (anim->duration_ms * 1000.0);
    
    // Clamp both ends
    if (raw_progress < 0.0) raw_progress = 0.0;
    if (raw_progress > 1.0) raw_progress = 1.0;
    
    // Apply easing curve for smooth motion
    gdouble eased_progress = apply_easing(raw_progress, state->morph_easing);
    
    // Interpolate ALL properties simultaneously
    gint current_width = anim->start_width + 
                        (gint)((anim->end_width - anim->start_width) * eased_progress);
    gint current_height = anim->start_height + 
                         (gint)((anim->end_height - anim->start_height) * eased_progress);
    
    gdouble current_viz_opacity = anim->start_viz_opacity + 
                                 (anim->end_viz_opacity - anim->start_viz_opacity) * eased_progress;
    
    // Apply to control bar (size change)
    gtk_widget_set_size_request(state->control_bar_container, current_width, current_height);
    gtk_widget_queue_resize(state->control_bar_container);

    // DEBUG: print requested vs ACTUAL allocated size every frame
    {
        GtkAllocation alloc;
        gtk_widget_get_allocation(state->control_bar_container, &alloc);
        g_print("  TICK t=%.3f eased=%.3f req=%dx%d ALLOC=%dx%d\n",
                raw_progress, eased_progress,
                current_width, current_height,
                alloc.width, alloc.height);
    }
    
    // Buttons are NOT in layout during the morph.  They were hidden at the
    // start of enter_idle_mode and are only restored in the completion block.
    
    // GHOST BUTTON FADE: Animate the visual overlay
    if (state->ghost_overlay) {
        gdouble ghost_opacity;
        if (anim->is_morphing_to_idle) {
            // ENTER: Fading OUT: 1.0 → 0.0
            ghost_opacity = 1.0 - eased_progress;
            
            gtk_widget_set_opacity(state->ghost_prev_btn,   ghost_opacity);
            gtk_widget_set_opacity(state->ghost_play_btn,   ghost_opacity);
            gtk_widget_set_opacity(state->ghost_next_btn,   ghost_opacity);
            gtk_widget_set_opacity(state->ghost_expand_btn, ghost_opacity);
        } else {
            // EXIT: Skip ghost fade - just restore real buttons at 98%
            // (Ghost repositioning during container growth is too noticeable)
            if (eased_progress >= 0.98 && !gtk_widget_get_visible(state->prev_btn)) {
                gtk_widget_set_size_request(state->prev_btn,   44, 44);
                gtk_widget_set_size_request(state->play_btn,   44, 44);
                gtk_widget_set_size_request(state->next_btn,   44, 44);
                gtk_widget_set_size_request(state->expand_btn, 44, 44);
                gtk_widget_set_opacity(state->prev_btn,   1.0);
                gtk_widget_set_opacity(state->play_btn,   1.0);
                gtk_widget_set_opacity(state->next_btn,   1.0);
                gtk_widget_set_opacity(state->expand_btn, 1.0);
                gtk_widget_set_visible(state->prev_btn,   TRUE);
                gtk_widget_set_visible(state->play_btn,   TRUE);
                gtk_widget_set_visible(state->next_btn,   TRUE);
                gtk_widget_set_visible(state->expand_btn, TRUE);
            }
        }
    }
    
    // Apply to visualizer (horizontal) or vertical_display (vertical)
    if (state->visualizer) {
        gtk_widget_set_opacity(state->visualizer->container, current_viz_opacity);
        state->visualizer->fade_opacity = current_viz_opacity;
    } else if (state->vertical_display) {
        gtk_widget_set_opacity(state->vertical_display->container, current_viz_opacity);
    }
    
    // Check if animation is complete
    if (raw_progress >= 1.0) {
        // Animation complete - LOCK IN the final state
        gtk_widget_set_size_request(state->control_bar_container, 
                                     anim->end_width, anim->end_height);
        
        // Final button state.  Buttons have been hidden for the entire
        // animation.  If we morphed back to control, restore them now that
        // the container is at its final size.
        if (anim->is_morphing_to_idle) {
            // Idle — buttons stay hidden, already done
            gtk_widget_set_visible(state->prev_btn,   FALSE);
            gtk_widget_set_visible(state->play_btn,   FALSE);
            gtk_widget_set_visible(state->next_btn,   FALSE);
            gtk_widget_set_visible(state->expand_btn, FALSE);
            
            // Hide ghost overlay (faded to 0)
            if (state->ghost_overlay) {
                gtk_widget_set_visible(state->ghost_overlay, FALSE);
            }
        } else {
            // Control — restore buttons if not already done
            if (!gtk_widget_get_visible(state->prev_btn)) {
                gtk_widget_set_size_request(state->prev_btn,   44, 44);
                gtk_widget_set_size_request(state->play_btn,   44, 44);
                gtk_widget_set_size_request(state->next_btn,   44, 44);
                gtk_widget_set_size_request(state->expand_btn, 44, 44);
                gtk_widget_set_opacity(state->prev_btn,   1.0);
                gtk_widget_set_opacity(state->play_btn,   1.0);
                gtk_widget_set_opacity(state->next_btn,   1.0);
                gtk_widget_set_opacity(state->expand_btn, 1.0);
                gtk_widget_set_visible(state->prev_btn,   TRUE);
                gtk_widget_set_visible(state->play_btn,   TRUE);
                gtk_widget_set_visible(state->next_btn,   TRUE);
                gtk_widget_set_visible(state->expand_btn, TRUE);
            }
            
            // Hide ghost overlay (real buttons now visible)
            if (state->ghost_overlay) {
                gtk_widget_set_visible(state->ghost_overlay, FALSE);
            }
        }
        
        // Set final display opacity (visualizer or vertical_display)
        if (state->visualizer) {
            gtk_widget_set_opacity(state->visualizer->container, anim->end_viz_opacity);
            state->visualizer->fade_opacity = anim->end_viz_opacity;
            
            if (anim->end_viz_opacity < 0.01) {
                gtk_widget_set_visible(state->visualizer->container, FALSE);
            } else if (anim->is_morphing_to_idle) {
                // NOW start audio capture (after animation is done)
                if (!state->visualizer->is_running) {
                    visualizer_start(state->visualizer);
                    g_print("  ✓ Visualizer audio started (post-animation)\n");
                }
            }
        } else if (state->vertical_display) {
            gtk_widget_set_opacity(state->vertical_display->container, anim->end_viz_opacity);
            
            if (anim->end_viz_opacity < 0.01) {
                gtk_widget_set_visible(state->vertical_display->container, FALSE);
            }
        }
        
        // Force immediate layout update
        gtk_widget_queue_resize(state->control_bar_container);
        
        // Re-enable CSS transitions after animation completes
        g_timeout_add(16, re_enable_transitions, state->control_bar_container);
        
        g_print("✓ Animation complete - locked at %dx%d\n", anim->end_width, anim->end_height);
        
        // Remove tick callback
        gtk_widget_remove_tick_callback(widget, state->morph_tick_id);
        state->morph_tick_id = 0;
        return G_SOURCE_REMOVE;
    }
    
    return G_SOURCE_CONTINUE;
}
// Button fade animation (for VERTICAL mode only)
static gboolean animate_button_fade(gpointer user_data) {
    AppState *state = (AppState *)user_data;
    
    if (state->is_idle_mode) {
        // Fade out buttons
        state->button_fade_opacity -= 0.05;
        if (state->button_fade_opacity <= 0.0) {
            state->button_fade_opacity = 0.0;
            
            // Actually HIDE the buttons
            gtk_widget_set_visible(state->prev_btn, FALSE);
            gtk_widget_set_visible(state->play_btn, FALSE);
            gtk_widget_set_visible(state->next_btn, FALSE);
            gtk_widget_set_visible(state->expand_btn, FALSE);
            
            g_print("  Buttons hidden - bar can now shrink\n");
            
            state->morph_timer = 0;
            return G_SOURCE_REMOVE;
        }
    } else {
        // Make buttons visible first if they were hidden
        if (state->button_fade_opacity == 0.0) {
            gtk_widget_set_visible(state->prev_btn, TRUE);
            gtk_widget_set_visible(state->play_btn, TRUE);
            gtk_widget_set_visible(state->next_btn, TRUE);
            gtk_widget_set_visible(state->expand_btn, TRUE);
            g_print("  Buttons visible again\n");
        }
        
        // Fade in buttons
        state->button_fade_opacity += 0.05;
        if (state->button_fade_opacity >= 1.0) {
            state->button_fade_opacity = 1.0;
            state->morph_timer = 0;
            return G_SOURCE_REMOVE;
        }
    }
    
    // Apply opacity to all buttons
    gtk_widget_set_opacity(state->prev_btn, state->button_fade_opacity);
    gtk_widget_set_opacity(state->play_btn, state->button_fade_opacity);
    gtk_widget_set_opacity(state->next_btn, state->button_fade_opacity);
    gtk_widget_set_opacity(state->expand_btn, state->button_fade_opacity);
    
    return G_SOURCE_CONTINUE;
}

// Delayed resize for vertical mode
static gboolean delayed_control_bar_resize_vertical(gpointer user_data) {
    AppState *state = (AppState *)user_data;
    gtk_widget_set_size_request(state->control_bar_container, 32, 280);
    gtk_widget_queue_resize(state->control_bar_container);
    g_print("  Vertical bar resized to: 32x280 (slim mode)\n");
    return G_SOURCE_REMOVE;
}

static void set_capture_mode(AppState *state, gboolean enabled) {
    if (!state || !state->window || !state->window_revealer) return;
    if (state->capture_active == enabled) return;
    state->capture_active = enabled;

    GtkWindow *window = GTK_WINDOW(state->window);
    GtkWidget *content = state->window_revealer;
    LayoutConfig *cfg = state->layout;

    if (enabled) {
        GdkDisplay *display = gtk_widget_get_display(state->window);
        GdkSurface *surface = gtk_native_get_surface(GTK_NATIVE(state->window));
        GdkMonitor *monitor = surface ? gdk_display_get_monitor_at_surface(display, surface) : NULL;
        GdkMonitor *fallback_monitor = NULL;
        if (!monitor) {
            GListModel *monitors = gdk_display_get_monitors(display);
            if (monitors && g_list_model_get_n_items(monitors) > 0) {
                fallback_monitor = g_list_model_get_item(monitors, 0);
                monitor = fallback_monitor;
            }
        }
        GdkRectangle geom = {0};
        if (monitor) gdk_monitor_get_geometry(monitor, &geom);
        if (fallback_monitor) g_object_unref(fallback_monitor);
        gtk_window_set_resizable(window, TRUE);
        if (geom.width > 0 && geom.height > 0) {
            gtk_window_set_default_size(window, geom.width, geom.height);
        }
        gtk_layer_set_exclusive_zone(window, -1);
        gtk_layer_set_anchor(window, GTK_LAYER_SHELL_EDGE_LEFT, TRUE);
        gtk_layer_set_anchor(window, GTK_LAYER_SHELL_EDGE_RIGHT, TRUE);
        gtk_layer_set_anchor(window, GTK_LAYER_SHELL_EDGE_TOP, TRUE);
        gtk_layer_set_anchor(window, GTK_LAYER_SHELL_EDGE_BOTTOM, TRUE);
        gtk_layer_set_margin(window, GTK_LAYER_SHELL_EDGE_LEFT, 0);
        gtk_layer_set_margin(window, GTK_LAYER_SHELL_EDGE_RIGHT, 0);
        gtk_layer_set_margin(window, GTK_LAYER_SHELL_EDGE_TOP, 0);
        gtk_layer_set_margin(window, GTK_LAYER_SHELL_EDGE_BOTTOM, 0);

        gtk_widget_set_margin_start(content, cfg->edge == EDGE_LEFT ? cfg->margin : 0);
        gtk_widget_set_margin_end(content, cfg->edge == EDGE_RIGHT ? cfg->margin : 0);
        gtk_widget_set_margin_top(content, cfg->edge == EDGE_TOP ? cfg->margin : 0);
        gtk_widget_set_margin_bottom(content, cfg->edge == EDGE_BOTTOM ? cfg->margin : 0);

        if (state->view_backdrop) {
            gtk_widget_set_can_target(state->view_backdrop, TRUE);
            gtk_widget_add_css_class(state->view_backdrop, "active");
        }
    } else {
        gtk_window_set_resizable(window, FALSE);
        gtk_layer_set_exclusive_zone(window, cfg->exclusive_zone);
        gtk_layer_set_margin(window, GTK_LAYER_SHELL_EDGE_LEFT, 0);
        gtk_layer_set_margin(window, GTK_LAYER_SHELL_EDGE_RIGHT, 0);
        gtk_layer_set_margin(window, GTK_LAYER_SHELL_EDGE_TOP, 0);
        gtk_layer_set_margin(window, GTK_LAYER_SHELL_EDGE_BOTTOM, 0);
        layout_setup_window_anchors(window, cfg);

        gtk_widget_set_margin_start(content, 0);
        gtk_widget_set_margin_end(content, 0);
        gtk_widget_set_margin_top(content, 0);
        gtk_widget_set_margin_bottom(content, 0);

        if (state->view_backdrop) {
            gtk_widget_remove_css_class(state->view_backdrop, "active");
            gtk_widget_set_can_target(state->view_backdrop, FALSE);
        }
    }
    gtk_widget_queue_resize(state->window);
}

static void hide_auto_hide_sensor(AppState *state) {
    if (state && state->auto_hide_sensor) {
        gtk_widget_set_visible(state->auto_hide_sensor, FALSE);
    }
}

static void show_auto_hide_sensor(AppState *state) {
    if (!state || !state->auto_hide_sensor) return;
    state->auto_hide_sensor_shown_at = g_get_monotonic_time();
    gtk_widget_set_visible(state->auto_hide_sensor, TRUE);
    gtk_window_present(GTK_WINDOW(state->auto_hide_sensor));
    g_print("Auto-hide hover sensor shown\n");
}

static void auto_hide_reveal_dock(AppState *state) {
    if (!state || !state->auto_hidden) return;
    state->auto_hidden = FALSE;
    hide_auto_hide_sensor(state);
    if (!state->is_visible) return;

    gtk_widget_set_visible(state->window, TRUE);
    gtk_revealer_set_reveal_child(GTK_REVEALER(state->window_revealer), TRUE);
    reset_idle_timer(state);
    reset_auto_hide_timer(state);
    g_print("Auto-hide dock revealed\n");
}

static gboolean auto_hide_timeout_cb(gpointer user_data) {
    AppState *state = (AppState *)user_data;
    state->auto_hide_timer = 0;
    if (!state->layout->auto_hide || !state->is_visible || state->auto_hidden ||
        state->is_expanded || state->is_immersive_view || state->is_settings_open || state->capture_active) {
        return G_SOURCE_REMOVE;
    }

    state->auto_hidden = TRUE;
    if (state->idle_timer > 0) {
        g_source_remove(state->idle_timer);
        state->idle_timer = 0;
    }
    if (state->volume && state->volume->is_showing) {
        volume_hide(state->volume);
    }
    gtk_revealer_set_reveal_child(GTK_REVEALER(state->window_revealer), FALSE);
    g_print("Auto-hiding dock\n");
    return G_SOURCE_REMOVE;
}

static void reset_auto_hide_timer(AppState *state) {
    if (!state) return;
    if (state->auto_hide_timer > 0) {
        g_source_remove(state->auto_hide_timer);
        state->auto_hide_timer = 0;
    }
    if (!state->layout || !state->layout->auto_hide || !state->is_visible || state->auto_hidden ||
        state->is_expanded || state->is_immersive_view || state->is_settings_open || state->capture_active) {
        return;
    }
    state->auto_hide_timer = g_timeout_add_seconds(AUTO_HIDE_DELAY_SECONDS,
                                                    auto_hide_timeout_cb, state);
}

static void on_auto_hide_sensor_enter(GtkEventControllerMotion *controller, gdouble x, gdouble y,
                                      gpointer user_data) {
    (void)controller; (void)x; (void)y;
    AppState *state = (AppState *)user_data;
    // Ignore the enter emitted when the sensor maps under a resting cursor.
    if (g_get_monotonic_time() - state->auto_hide_sensor_shown_at < 200000) return;
    auto_hide_reveal_dock(state);
}

static void on_auto_hide_sensor_motion(GtkEventControllerMotion *controller, gdouble x, gdouble y,
                                       gpointer user_data) {
    (void)controller; (void)x; (void)y;
    auto_hide_reveal_dock((AppState *)user_data);
}

static void create_auto_hide_sensor(GtkApplication *app, AppState *state) {
    GtkWidget *sensor = gtk_application_window_new(app);
    state->auto_hide_sensor = sensor;
    gtk_window_set_decorated(GTK_WINDOW(sensor), FALSE);
    gtk_window_set_resizable(GTK_WINDOW(sensor), FALSE);
    gtk_window_set_title(GTK_WINDOW(sensor), "Oryn Auto Hide");
    gtk_widget_add_css_class(sensor, "auto-hide-sensor");

    gtk_layer_init_for_window(GTK_WINDOW(sensor));
    gtk_layer_set_layer(GTK_WINDOW(sensor), state->layout->layer);
    gtk_layer_set_namespace(GTK_WINDOW(sensor), "oryn-autohide");
    layout_setup_window_anchors(GTK_WINDOW(sensor), state->layout);
    gtk_layer_set_margin(GTK_WINDOW(sensor), GTK_LAYER_SHELL_EDGE_LEFT, 0);
    gtk_layer_set_margin(GTK_WINDOW(sensor), GTK_LAYER_SHELL_EDGE_RIGHT, 0);
    gtk_layer_set_margin(GTK_WINDOW(sensor), GTK_LAYER_SHELL_EDGE_TOP, 0);
    gtk_layer_set_margin(GTK_WINDOW(sensor), GTK_LAYER_SHELL_EDGE_BOTTOM, 0);
    gtk_layer_set_exclusive_zone(GTK_WINDOW(sensor), -1);
    gtk_layer_set_keyboard_mode(GTK_WINDOW(sensor), GTK_LAYER_SHELL_KEYBOARD_MODE_NONE);

    if (state->layout->is_vertical) {
        gtk_window_set_default_size(GTK_WINDOW(sensor), 80, 280);
    } else {
        gtk_window_set_default_size(GTK_WINDOW(sensor), 320, 80);
    }

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_hexpand(box, TRUE);
    gtk_widget_set_vexpand(box, TRUE);
    gtk_widget_add_css_class(box, "auto-hide-sensor");
    GtkEventController *motion = gtk_event_controller_motion_new();
    g_signal_connect(motion, "enter", G_CALLBACK(on_auto_hide_sensor_enter), state);
    g_signal_connect(motion, "motion", G_CALLBACK(on_auto_hide_sensor_motion), state);
    gtk_widget_add_controller(box, GTK_EVENT_CONTROLLER(motion));
    gtk_window_set_child(GTK_WINDOW(sensor), box);

    gtk_widget_realize(sensor);
    gtk_widget_set_visible(sensor, FALSE);
}

// =============================================================================
// LIVE LAYOUT CHANGES
// =============================================================================

static GtkWidget* create_ghost_overlay(AppState *state) {
    GtkOrientation orientation = state->layout->is_vertical ? GTK_ORIENTATION_VERTICAL : GTK_ORIENTATION_HORIZONTAL;
    GtkWidget *ghost_box = gtk_box_new(orientation, 8);
    state->ghost_overlay = ghost_box;
    gtk_widget_add_css_class(ghost_box, "control-bar");
    gtk_widget_set_halign(ghost_box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(ghost_box, GTK_ALIGN_CENTER);
    gtk_widget_set_can_target(ghost_box, FALSE);

    state->ghost_prev_btn = gtk_button_new();
    state->ghost_play_btn = gtk_button_new();
    state->ghost_next_btn = gtk_button_new();
    state->ghost_expand_btn = gtk_button_new();

    GtkWidget *ghost_buttons[] = {
        state->ghost_prev_btn, state->ghost_play_btn,
        state->ghost_next_btn, state->ghost_expand_btn
    };
    const gchar *ghost_icons[] = {
        "previous.svg", "play.svg", "next.svg",
        layout_get_expand_icon(state->layout, FALSE)
    };
    for (int i = 0; i < 4; i++) {
        gtk_widget_add_css_class(ghost_buttons[i], "control-button");
        gtk_widget_set_size_request(ghost_buttons[i], 44, 44);
        gtk_widget_set_can_target(ghost_buttons[i], FALSE);
        gchar *icon_path = get_icon_path(ghost_icons[i]);
        GtkWidget *icon = gtk_image_new_from_file(icon_path);
        free_path(icon_path);
        gtk_image_set_pixel_size(GTK_IMAGE(icon), 20);
        gtk_button_set_child(GTK_BUTTON(ghost_buttons[i]), icon);
        gtk_box_append(GTK_BOX(ghost_box), ghost_buttons[i]);
    }
    gtk_widget_set_visible(ghost_box, FALSE);
    return ghost_box;
}

static void build_control_widget(AppState *state, GtkWidget *control_bar) {
    LayoutConfig *cfg = state->layout;
    state->visualizer = NULL;
    state->vertical_display = NULL;

    if (cfg->is_vertical) {
        if (cfg->vertical_display_enabled) state->vertical_display = vertical_display_init();
    } else if (cfg->visualizer_enabled) {
        state->visualizer = visualizer_init();
    }

    GtkWidget *display_container = NULL;
    if (state->vertical_display) display_container = state->vertical_display->container;
    else if (state->visualizer) display_container = state->visualizer->container;

    if (!display_container) {
        state->ghost_overlay = NULL;
        state->ghost_prev_btn = NULL;
        state->ghost_play_btn = NULL;
        state->ghost_next_btn = NULL;
        state->ghost_expand_btn = NULL;
        state->control_widget = control_bar;
        return;
    }

    GtkWidget *overlay = gtk_overlay_new();
    gtk_overlay_set_child(GTK_OVERLAY(overlay), control_bar);
    gtk_widget_set_can_target(display_container, FALSE);
    gtk_overlay_add_overlay(GTK_OVERLAY(overlay), display_container);
    gtk_widget_set_visible(display_container, TRUE);
    gtk_widget_set_opacity(display_container, 0.0);
    if (state->visualizer) state->visualizer->fade_opacity = 0.0;

    GtkWidget *ghost_box = create_ghost_overlay(state);
    gtk_overlay_add_overlay(GTK_OVERLAY(overlay), ghost_box);
    state->control_widget = overlay;
}

static void apply_expanded_with_volume_layout(AppState *state) {
    GtkWidget *box = state->expanded_with_volume;
    GtkWidget *expanded_section = state->expanded_section;
    GtkWidget *volume_revealer = state->volume->revealer;
    if (!box || !expanded_section || !volume_revealer) return;

    g_object_ref(expanded_section);
    g_object_ref(volume_revealer);
    if (gtk_widget_get_parent(expanded_section))
        gtk_widget_unparent(expanded_section);
    if (gtk_widget_get_parent(volume_revealer))
        gtk_widget_unparent(volume_revealer);

    if (state->layout->is_vertical) {
        gtk_orientable_set_orientation(GTK_ORIENTABLE(box), GTK_ORIENTATION_VERTICAL);
        gtk_box_set_spacing(GTK_BOX(box), 0);
        gtk_box_append(GTK_BOX(box), volume_revealer);
        gtk_box_append(GTK_BOX(box), expanded_section);
        gtk_widget_set_size_request(box, -1, 160);
        gtk_widget_set_vexpand(expanded_section, TRUE);
        gtk_widget_set_vexpand(volume_revealer, FALSE);
    } else {
        gtk_orientable_set_orientation(GTK_ORIENTABLE(box), GTK_ORIENTATION_HORIZONTAL);
        gtk_box_set_spacing(GTK_BOX(box), 8);
        gtk_box_append(GTK_BOX(box), expanded_section);
        gtk_box_append(GTK_BOX(box), volume_revealer);
        gtk_widget_set_size_request(box, -1, -1);
        gtk_widget_set_vexpand(expanded_section, FALSE);
        gtk_widget_set_vexpand(volume_revealer, FALSE);
    }
    g_object_unref(volume_revealer);
    g_object_unref(expanded_section);
}

static void apply_layout_tree(AppState *state) {
    LayoutConfig *cfg = state->layout;
    ExpandedWidgets widgets = {
        .album_cover = state->album_cover,
        .source_label = state->source_label,
        .track_title = state->title_marquee,
        .artist_label = state->artist_label,
        .progress_bar = state->progress_bar,
        .time_remaining = state->time_remaining,
        .immersive_view_btn = state->immersive_view_btn,
        .settings_btn = state->settings_btn
    };

    layout_apply_control_bar(cfg, state->control_bar_container);
    layout_apply_expanded_section(cfg, state->expanded_section, &widgets);
    apply_expanded_with_volume_layout(state);
    volume_apply_orientation(state->volume, cfg->is_vertical);

    GtkRevealerTransitionType internal_transition = layout_get_transition_type(cfg);
    if (state->revealer) gtk_revealer_set_transition_type(GTK_REVEALER(state->revealer), internal_transition);
    if (state->immersive_revealer)
        gtk_revealer_set_transition_type(GTK_REVEALER(state->immersive_revealer), internal_transition);
    if (state->settings_revealer)
        gtk_revealer_set_transition_type(GTK_REVEALER(state->settings_revealer), internal_transition);

    layout_apply_main_container(cfg, state->main_container, state->control_widget,
                                state->revealer, state->immersive_revealer);

    if (state->expand_icon) {
        gchar *icon_path = get_icon_path(layout_get_expand_icon(cfg, state->is_expanded));
        gtk_image_set_from_file(GTK_IMAGE(state->expand_icon), icon_path);
        free_path(icon_path);
    }
    if (state->ghost_overlay) sync_ghost_button_icons(state);
}

static void rebuild_control_area(AppState *state) {
    GtkWidget *control_bar = state->control_bar_container;
    GtkWidget *old_control = state->control_widget;

    g_object_ref(control_bar);
    if (gtk_widget_get_parent(control_bar))
        gtk_widget_unparent(control_bar);
    if (old_control && old_control != control_bar && gtk_widget_get_parent(old_control))
        gtk_widget_unparent(old_control);

    if (state->visualizer) {
        visualizer_cleanup(state->visualizer);
        state->visualizer = NULL;
    }
    if (state->vertical_display) {
        vertical_display_cleanup(state->vertical_display);
        state->vertical_display = NULL;
    }
    state->ghost_overlay = NULL;
    state->ghost_prev_btn = NULL;
    state->ghost_play_btn = NULL;
    state->ghost_next_btn = NULL;
    state->ghost_expand_btn = NULL;
    state->control_widget = NULL;

    build_control_widget(state, control_bar);
    apply_layout_tree(state);
    g_object_unref(control_bar);
}

static void apply_window_layout_config(AppState *state) {
    LayoutConfig *cfg = state->layout;
    GtkWindow *window = GTK_WINDOW(state->window);
    GtkWidget *content = state->window_revealer;

    if (state->capture_active) {
        gtk_widget_set_margin_start(content, cfg->edge == EDGE_LEFT ? cfg->margin : 0);
        gtk_widget_set_margin_end(content, cfg->edge == EDGE_RIGHT ? cfg->margin : 0);
        gtk_widget_set_margin_top(content, cfg->edge == EDGE_TOP ? cfg->margin : 0);
        gtk_widget_set_margin_bottom(content, cfg->edge == EDGE_BOTTOM ? cfg->margin : 0);
    } else {
        gtk_window_set_resizable(window, FALSE);
        gtk_layer_set_exclusive_zone(window, cfg->exclusive_zone);
        layout_setup_window_anchors(window, cfg);
        gtk_widget_set_margin_start(content, 0);
        gtk_widget_set_margin_end(content, 0);
        gtk_widget_set_margin_top(content, 0);
        gtk_widget_set_margin_bottom(content, 0);
        gtk_window_set_default_size(window,
            cfg->is_vertical ? 70 : -1,
            cfg->is_vertical ? -1 : 60);
    }

    gtk_revealer_set_transition_type(GTK_REVEALER(state->window_revealer),
                                     layout_get_edge_transition_type(cfg));
    if (cfg->edge == EDGE_RIGHT) {
        gtk_widget_set_halign(state->window_revealer, GTK_ALIGN_END);
        gtk_widget_set_valign(state->window_revealer, GTK_ALIGN_CENTER);
    } else if (cfg->edge == EDGE_LEFT) {
        gtk_widget_set_halign(state->window_revealer, GTK_ALIGN_START);
        gtk_widget_set_valign(state->window_revealer, GTK_ALIGN_CENTER);
    } else if (cfg->edge == EDGE_TOP) {
        gtk_widget_set_halign(state->window_revealer, GTK_ALIGN_CENTER);
        gtk_widget_set_valign(state->window_revealer, GTK_ALIGN_START);
    } else {
        gtk_widget_set_halign(state->window_revealer, GTK_ALIGN_CENTER);
        gtk_widget_set_valign(state->window_revealer, GTK_ALIGN_END);
    }
}

static void apply_sensor_layout(AppState *state) {
    GtkWidget *sensor = state->auto_hide_sensor;
    if (!sensor) return;
    GtkWindow *sw = GTK_WINDOW(sensor);
    layout_setup_window_anchors(sw, state->layout);
    gtk_layer_set_margin(sw, GTK_LAYER_SHELL_EDGE_LEFT, 0);
    gtk_layer_set_margin(sw, GTK_LAYER_SHELL_EDGE_RIGHT, 0);
    gtk_layer_set_margin(sw, GTK_LAYER_SHELL_EDGE_TOP, 0);
    gtk_layer_set_margin(sw, GTK_LAYER_SHELL_EDGE_BOTTOM, 0);
    if (state->layout->is_vertical) {
        gtk_window_set_default_size(sw, 80, 280);
    } else {
        gtk_window_set_default_size(sw, 320, 80);
    }
    if (state->auto_hidden && state->is_visible && state->layout->auto_hide) {
        if (!gtk_widget_get_visible(sensor)) show_auto_hide_sensor(state);
    } else {
        hide_auto_hide_sensor(state);
    }
}

static void cancel_layout_motion_state(AppState *state) {
    if (state->morph_tick_id > 0 && state->control_bar_container) {
        gtk_widget_remove_tick_callback(state->control_bar_container, state->morph_tick_id);
        state->morph_tick_id = 0;
    }
    if (state->morph_timer > 0) {
        g_source_remove(state->morph_timer);
        state->morph_timer = 0;
    }
    if (state->idle_timer > 0) {
        g_source_remove(state->idle_timer);
        state->idle_timer = 0;
    }
    state->is_idle_mode = FALSE;
    state->button_fade_opacity = 1.0;
    GtkWidget *buttons[] = {state->prev_btn, state->play_btn, state->next_btn, state->expand_btn};
    for (gsize i = 0; i < G_N_ELEMENTS(buttons); i++) {
        if (!buttons[i]) continue;
        gtk_widget_set_visible(buttons[i], TRUE);
        gtk_widget_set_opacity(buttons[i], 1.0);
    }
}

static void refresh_live_layout(AppState *state, gboolean rebuild_control) {
    if (!state || !state->layout || !state->window) return;
    cancel_layout_motion_state(state);
    if (state->auto_hide_timer > 0) {
        g_source_remove(state->auto_hide_timer);
        state->auto_hide_timer = 0;
    }
    if (rebuild_control) rebuild_control_area(state);
    else apply_layout_tree(state);
    apply_window_layout_config(state);
    apply_sensor_layout(state);
    reset_idle_timer(state);
    reset_auto_hide_timer(state);
    gtk_widget_queue_resize(state->window);
}

// FIXED: Smooth contract animation callback
static void on_revealer_transition_done(GObject *revealer_obj, GParamSpec *pspec, gpointer user_data) {
    AppState *state = (AppState *)user_data;
    if (!gtk_revealer_get_child_revealed(GTK_REVEALER(revealer_obj))) {
        // Hidden revealers keep their child's cross-axis size; hide it so the
        // layer-shell window shrinks to the visible controls and stops
        // swallowing clicks around the dock.
        GtkWidget *child = gtk_revealer_get_child(GTK_REVEALER(revealer_obj));
        if (child) gtk_widget_set_visible(child, FALSE);
        if (!state->is_expanded && !state->is_immersive_view && !state->is_settings_open) {
            set_capture_mode(state, FALSE);
            reset_auto_hide_timer(state);
            gtk_window_set_default_size(GTK_WINDOW(state->window),
                state->layout->is_vertical ? 70 : -1,
                state->layout->is_vertical ? -1 : 60);
            gtk_widget_queue_resize(state->window);
        } else {
            gtk_widget_queue_resize(state->window);
        }
    }
}



static void on_window_hide_complete(GObject *revealer, GParamSpec *pspec, gpointer user_data) {
    AppState *state = (AppState *)user_data;
    if (!gtk_revealer_get_child_revealed(GTK_REVEALER(state->window_revealer))) {
        set_capture_mode(state, FALSE);
        gtk_widget_set_visible(state->window, FALSE);
        if (state->auto_hidden && state->is_visible) {
            show_auto_hide_sensor(state);
        } else {
            hide_auto_hide_sensor(state);
        }
    }
}

static gboolean handle_sigusr1(gpointer user_data) {
    if (!global_state) return G_SOURCE_CONTINUE;
    global_state->is_visible = !global_state->is_visible;
    
    if (!global_state->is_visible) {
        // HIDE
        if (global_state->auto_hide_timer > 0) {
            g_source_remove(global_state->auto_hide_timer);
            global_state->auto_hide_timer = 0;
        }
        if (global_state->auto_hidden) {
            global_state->auto_hidden = FALSE;
            hide_auto_hide_sensor(global_state);
        }
        if (global_state->is_immersive_view) {
            immersive_view_set_open(global_state, FALSE);
        }
        if (global_state->is_settings_open) settings_view_set_open(global_state, FALSE);
        if (global_state->is_idle_mode) {
            if (global_state->visualizer) {
                visualizer_hide(global_state->visualizer);
            }
            if (global_state->vertical_display) {
                vertical_display_hide(global_state->vertical_display);
            }
        }
        
        // Cancel idle timer
        if (global_state->idle_timer > 0) {
            g_source_remove(global_state->idle_timer);
            global_state->idle_timer = 0;
        }
        
        if (global_state->is_expanded) {
            set_expanded_state(global_state, FALSE);
        }
        gtk_revealer_set_reveal_child(GTK_REVEALER(global_state->window_revealer), FALSE);
    } else {
        // SHOW
        hide_auto_hide_sensor(global_state);
        gtk_widget_set_visible(global_state->window, TRUE);
        gtk_revealer_set_reveal_child(GTK_REVEALER(global_state->window_revealer), TRUE);
        
        // Restore idle mode display if we were in it
        if (global_state->is_idle_mode) {
            if (global_state->visualizer) {
                visualizer_show(global_state->visualizer);
            }
            if (global_state->vertical_display) {
                vertical_display_show(global_state->vertical_display);
            }
        }
        
        // Restart idle timer based on layout
        if (!global_state->is_expanded && !global_state->is_settings_open && !global_state->is_idle_mode) {
            if (global_state->layout->is_vertical && global_state->vertical_display &&
                global_state->layout->vertical_display_enabled &&
                global_state->layout->vertical_display_scroll_interval > 0) {
                global_state->idle_timer = g_timeout_add_seconds(
                    global_state->layout->vertical_display_scroll_interval, 
                    enter_vertical_idle_mode, global_state);
            } else if (!global_state->layout->is_vertical && global_state->visualizer &&
                       global_state->layout->visualizer_enabled && 
                       global_state->layout->visualizer_idle_timeout > 0) {
                global_state->idle_timer = g_timeout_add_seconds(
                    global_state->layout->visualizer_idle_timeout, 
                    enter_idle_mode, global_state);
            }
        }
        reset_auto_hide_timer(global_state);
    }
    return G_SOURCE_CONTINUE;
}


static gboolean handle_sigusr2(gpointer user_data) {
    if (!global_state) return G_SOURCE_CONTINUE;
    if (!global_state->is_visible) return G_SOURCE_CONTINUE;
    if (global_state->auto_hidden) auto_hide_reveal_dock(global_state);
    if (global_state->is_immersive_view) {
        immersive_view_set_open(global_state, FALSE);
        return G_SOURCE_CONTINUE;
    }
    if (global_state->is_settings_open) {
        settings_view_set_open(global_state, FALSE);
        return G_SOURCE_CONTINUE;
    }
    
    // If in idle mode, allow expansion but keep display running
    if (global_state->is_idle_mode) {
        // Toggle expansion
        global_state->is_expanded = !global_state->is_expanded;
        
        // Hide volume if collapsing
        if (!global_state->is_expanded && global_state->volume && global_state->volume->is_showing) {
            volume_hide(global_state->volume);
        }
        
        if (global_state->is_expanded) {
            if (global_state->expanded_with_volume)
                gtk_widget_set_visible(global_state->expanded_with_volume, TRUE);
            set_capture_mode(global_state, TRUE);
            // Cancel idle timer while expanded
            if (global_state->idle_timer > 0) {
                g_source_remove(global_state->idle_timer);
                global_state->idle_timer = 0;
            }
        }
        
        // Update expand icon and revealer
        const gchar *icon_name = layout_get_expand_icon(global_state->layout, global_state->is_expanded);
        gchar *icon_path = get_icon_path(icon_name);
        gtk_image_set_from_file(GTK_IMAGE(global_state->expand_icon), icon_path);
        free_path(icon_path);
        gtk_revealer_set_reveal_child(GTK_REVEALER(global_state->revealer), global_state->is_expanded);
        if (global_state->is_expanded) {
            marquee_reset(global_state->title_marquee);
            if (global_state->title_marquee) marquee_start(global_state->title_marquee);
        } else if (global_state->title_marquee) {
            marquee_stop(global_state->title_marquee);
        }
        
        return G_SOURCE_CONTINUE;
    }
    
    // Normal expand toggle (not in idle mode)
    on_expand_clicked(NULL, global_state);
    return G_SOURCE_CONTINUE;
}

// Forward declarations for signal handler callbacks
static void on_play_clicked(GtkButton *button, gpointer user_data);
static void on_next_clicked(GtkButton *button, gpointer user_data);
static void on_prev_clicked(GtkButton *button, gpointer user_data);

static gboolean handle_sigrtmin(gpointer user_data) {
    if (!global_state) return G_SOURCE_CONTINUE;
    on_play_clicked(NULL, global_state);
    return G_SOURCE_CONTINUE;
}

static gboolean handle_sigrtmin1(gpointer user_data) {
    if (!global_state) return G_SOURCE_CONTINUE;
    on_next_clicked(NULL, global_state);
    return G_SOURCE_CONTINUE;
}

static gboolean handle_sigrtmin2(gpointer user_data) {
    if (!global_state) return G_SOURCE_CONTINUE;
    on_prev_clicked(NULL, global_state);
    return G_SOURCE_CONTINUE;
}

static gboolean on_signal_pipe(gint fd, GIOCondition condition, gpointer user_data) {
    (void)condition;
    (void)user_data;
    guchar id;
    while (read(fd, &id, 1) == 1) {
        switch (id) {
            case 1: handle_sigusr1(NULL); break;
            case 2: handle_sigusr2(NULL); break;
            case 3: handle_sigrtmin(NULL); break;
            case 4: handle_sigrtmin1(NULL); break;
            case 5: handle_sigrtmin2(NULL); break;
        }
    }
    return G_SOURCE_CONTINUE;
}



// Enter idle mode - morph to visualizer
// REPLACE enter_idle_mode with this:
// REPLACE enter_idle_mode with this:
// Helper function for delayed resize

// Sync ghost button icons to match current real button state
static void sync_ghost_button_icons(AppState *state) {
    if (!state->ghost_overlay) return;
    
    // Copy play/pause icon state
    gchar *play_icon_path = NULL;
    if (state->is_playing) {
        play_icon_path = get_icon_path("pause.svg");
    } else {
        play_icon_path = get_icon_path("play.svg");
    }
    GtkWidget *ghost_play_icon = gtk_button_get_child(GTK_BUTTON(state->ghost_play_btn));
    gtk_image_set_from_file(GTK_IMAGE(ghost_play_icon), play_icon_path);
    free_path(play_icon_path);
    
    // Copy expand icon state
    const gchar *expand_icon_name = layout_get_expand_icon(state->layout, state->is_expanded);
    gchar *expand_icon_path = get_icon_path(expand_icon_name);
    GtkWidget *ghost_expand_icon = gtk_button_get_child(GTK_BUTTON(state->ghost_expand_btn));
    gtk_image_set_from_file(GTK_IMAGE(ghost_expand_icon), expand_icon_path);
    free_path(expand_icon_path);
}


static gboolean enter_idle_mode(gpointer user_data) {
    AppState *state = (AppState *)user_data;
    
    if (state->is_idle_mode || !state->visualizer || !state->layout->visualizer_enabled) {
        state->idle_timer = 0;
        return G_SOURCE_REMOVE;
    }
    
    g_print("→ Morphing to idle mode (Dynamic Island animation)\n");
    state->is_idle_mode = TRUE;
    
    // Cancel any existing animation
    if (state->morph_tick_id > 0) {
        gtk_widget_remove_tick_callback(state->control_bar_container, state->morph_tick_id);
        state->morph_tick_id = 0;
    }
    
    // DON'T start audio capture yet - wait for animation to complete
    // This prevents visualizer bars from updating during the morph animation
    
    // CRITICAL: Capture control bar size WITH buttons BEFORE hiding them.
    // This is the size we'll animate back to on exit.
    GtkAllocation allocation_with_buttons;
    gtk_widget_get_allocation(state->control_bar_container, &allocation_with_buttons);
    state->control_bar_width = allocation_with_buttons.width;
    state->control_bar_height = allocation_with_buttons.height;
    g_print("  Captured control bar size (with buttons): %dx%d\n",
            state->control_bar_width, state->control_bar_height);
    
    // Setup animation parameters
    MorphAnimation *anim = &state->morph_anim;
    anim->start_time = -1;  // sentinel: tick callback sets this from frame_clock on first tick
    anim->duration_ms = 300;  // Snappy!
    anim->is_morphing_to_idle = TRUE;
    
    // CRITICAL: Disable CSS transitions during animation
    gtk_widget_add_css_class(state->control_bar_container, "no-transition");
    
    // CRITICAL: Remove buttons from layout BEFORE capturing start size.
    // GTK enforces min-height:44 on .control-button via CSS — we cannot
    // override that mid-animation.  Buttons must be out of layout for the
    // entire morph so the container height is free to animate.
    
    // GHOST OVERLAY: Sync icons then show visual fade effect
    if (state->ghost_overlay) {
        sync_ghost_button_icons(state);
        gtk_widget_set_visible(state->ghost_overlay, TRUE);
        gtk_widget_set_opacity(state->ghost_prev_btn,   1.0);
        gtk_widget_set_opacity(state->ghost_play_btn,   1.0);
        gtk_widget_set_opacity(state->ghost_next_btn,   1.0);
        gtk_widget_set_opacity(state->ghost_expand_btn, 1.0);
    }
    
    // Hide real buttons instantly
    gtk_widget_set_visible(state->prev_btn,   FALSE);
    gtk_widget_set_visible(state->play_btn,   FALSE);
    gtk_widget_set_visible(state->next_btn,   FALSE);
    gtk_widget_set_visible(state->expand_btn, FALSE);
    gtk_widget_set_opacity(state->prev_btn,   0.0);
    gtk_widget_set_opacity(state->play_btn,   0.0);
    gtk_widget_set_opacity(state->next_btn,   0.0);
    gtk_widget_set_opacity(state->expand_btn, 0.0);
    
    // Force a layout pass so the allocation updates to the button-less size
    // BEFORE we capture start_height.
    gtk_widget_queue_resize(state->control_bar_container);
    gtk_widget_queue_draw(state->control_bar_container);
    
    // Capture CURRENT size AFTER buttons are gone
    GtkAllocation allocation;
    gtk_widget_get_allocation(state->control_bar_container, &allocation);
    anim->start_width = allocation.width;
    anim->start_height = allocation.height;
    anim->end_width = 280;
    anim->end_height = 32;
    
    g_print("  Starting animation from ACTUAL size: %dx%d → 280x32\n", 
            anim->start_width, anim->start_height);
    
    // Visualizer opacity: start from current, animate to 1.0
    anim->start_viz_opacity = state->visualizer ? gtk_widget_get_opacity(state->visualizer->container) : 0.0;
    anim->end_viz_opacity = 1.0;

    g_print("  viz_opacity start=%.3f end=%.3f\n",
            anim->start_viz_opacity, anim->end_viz_opacity);
    
    // Make visualizer visible (but transparent initially)
    gtk_widget_set_visible(state->visualizer->container, TRUE);
    gtk_widget_set_opacity(state->visualizer->container, 0.0);
    
    // Start animation loop at 60fps
state->morph_tick_id = gtk_widget_add_tick_callback(
    state->control_bar_container,
    morph_animation_tick_callback,
    state,
    NULL
);
    
    state->idle_timer = 0;
    return G_SOURCE_REMOVE;
}


// =============================================================================
// PART 4: NEW exit_idle_mode (REPLACE existing function completely)
// =============================================================================

static void exit_idle_mode(AppState *state) {
    if (!state->is_idle_mode || !state->visualizer) return;
    
    g_print("← Morphing to control mode (Dynamic Island animation)\n");
    state->is_idle_mode = FALSE;
    
    // Cancel any existing animation
    if (state->morph_tick_id > 0) {
        gtk_widget_remove_tick_callback(state->control_bar_container, state->morph_tick_id);
        state->morph_tick_id = 0;
    }
    
    // Setup animation parameters (REVERSE of enter_idle_mode)
    MorphAnimation *anim = &state->morph_anim;
    anim->start_time = -1;  // sentinel: tick callback sets this from frame_clock on first tick
    anim->duration_ms = 300;  // Snappy!
    anim->is_morphing_to_idle = FALSE;
    
    // CRITICAL: Disable CSS transitions during animation
    gtk_widget_add_css_class(state->control_bar_container, "no-transition");
    
    // GHOST OVERLAY: Sync icons but DON'T show yet - tick callback will show it
    // when container is nearly at final size (avoids repositioning during growth)
    if (state->ghost_overlay) {
        sync_ghost_button_icons(state);
        gtk_widget_set_opacity(state->ghost_prev_btn,   0.0);
        gtk_widget_set_opacity(state->ghost_play_btn,   0.0);
        gtk_widget_set_opacity(state->ghost_next_btn,   0.0);
        gtk_widget_set_opacity(state->ghost_expand_btn, 0.0);
        // Note: visibility will be set by tick callback at ~90% progress
    }
    
    // Real buttons stay hidden during entire animation
    
    // Capture CURRENT size (buttons are already hidden from enter)
    GtkAllocation allocation;
    gtk_widget_get_allocation(state->control_bar_container, &allocation);
    anim->start_width = allocation.width;
    anim->start_height = allocation.height;
    
    // Use the saved control bar size (with buttons) as target
    anim->end_width = state->control_bar_width;
    anim->end_height = state->control_bar_height;
    
    g_print("  Starting animation from ACTUAL size: %dx%d → %dx%d\n", 
            anim->start_width, anim->start_height,
            anim->end_width, anim->end_height);
    
    // Visualizer opacity: start from current, animate to 0.0
    anim->start_viz_opacity = state->visualizer ? gtk_widget_get_opacity(state->visualizer->container) : 1.0;
    anim->end_viz_opacity = 0.0;

    g_print("  viz_opacity start=%.3f end=%.3f\n",
            anim->start_viz_opacity, anim->end_viz_opacity);
    
    // Start animation loop at 60fps
state->morph_tick_id = gtk_widget_add_tick_callback(
    state->control_bar_container,
    morph_animation_tick_callback,
    state,
    NULL
);
    
    // Restart idle timer after animation completes
    if (state->is_visible && !state->is_expanded && state->layout->visualizer_enabled && 
        state->layout->visualizer_idle_timeout > 0) {
        state->idle_timer = g_timeout_add_seconds(state->layout->visualizer_idle_timeout, 
                                                   enter_idle_mode, state);
    }
}


// Vertical display idle mode functions
static gboolean enter_vertical_idle_mode(gpointer user_data) {
    AppState *state = (AppState *)user_data;
    
    // Don't enter if not visible, expanded, or in horizontal layout
    if (state->is_idle_mode || !state->is_visible || state->is_expanded || 
        !state->layout->is_vertical || !state->vertical_display) {
        return G_SOURCE_REMOVE;
    }
    
    g_print("→ Morphing to vertical idle mode (Dynamic Island animation)\n");
    state->is_idle_mode = TRUE;
    
    // Hide volume if showing
    if (state->volume && state->volume->is_showing) {
        volume_hide(state->volume);
    }
    
    // Cancel any existing animation
    if (state->morph_tick_id > 0) {
        gtk_widget_remove_tick_callback(state->control_bar_container, state->morph_tick_id);
        state->morph_tick_id = 0;
    }
    
    // Capture control bar size WITH buttons (vertical: 70x240)
    GtkAllocation allocation_with_buttons;
    gtk_widget_get_allocation(state->control_bar_container, &allocation_with_buttons);
    state->control_bar_width = allocation_with_buttons.width;
    state->control_bar_height = allocation_with_buttons.height;
    g_print("  Captured control bar size (with buttons): %dx%d\n",
            state->control_bar_width, state->control_bar_height);
    
    // Setup animation parameters
    MorphAnimation *anim = &state->morph_anim;
    anim->start_time = -1;
    anim->duration_ms = 300;
    anim->is_morphing_to_idle = TRUE;
    
    gtk_widget_add_css_class(state->control_bar_container, "no-transition");
    
    // GHOST OVERLAY: Sync icons then show visual fade effect
    if (state->ghost_overlay) {
        sync_ghost_button_icons(state);
        gtk_widget_set_visible(state->ghost_overlay, TRUE);
        gtk_widget_set_opacity(state->ghost_prev_btn,   1.0);
        gtk_widget_set_opacity(state->ghost_play_btn,   1.0);
        gtk_widget_set_opacity(state->ghost_next_btn,   1.0);
        gtk_widget_set_opacity(state->ghost_expand_btn, 1.0);
    }
    
    // Hide real buttons instantly
    gtk_widget_set_visible(state->prev_btn,   FALSE);
    gtk_widget_set_visible(state->play_btn,   FALSE);
    gtk_widget_set_visible(state->next_btn,   FALSE);
    gtk_widget_set_visible(state->expand_btn, FALSE);
    gtk_widget_set_opacity(state->prev_btn,   0.0);
    gtk_widget_set_opacity(state->play_btn,   0.0);
    gtk_widget_set_opacity(state->next_btn,   0.0);
    gtk_widget_set_opacity(state->expand_btn, 0.0);
    
    gtk_widget_queue_resize(state->control_bar_container);
    gtk_widget_queue_draw(state->control_bar_container);
    
    // Capture CURRENT size AFTER buttons are gone
    GtkAllocation allocation;
    gtk_widget_get_allocation(state->control_bar_container, &allocation);
    anim->start_width = allocation.width;
    anim->start_height = allocation.height;
    anim->end_width = 32;    // Vertical slim mode
    anim->end_height = 280;
    
    g_print("  Starting animation from ACTUAL size: %dx%d → 32x280\n", 
            anim->start_width, anim->start_height);
    
    // Vertical display opacity: start from current, animate to 1.0
    anim->start_viz_opacity = gtk_widget_get_opacity(state->vertical_display->container);
    anim->end_viz_opacity = 1.0;

    g_print("  vertical_display opacity start=%.3f end=%.3f\n",
            anim->start_viz_opacity, anim->end_viz_opacity);
    
    // Make vertical display visible (but transparent initially)
    gtk_widget_set_visible(state->vertical_display->container, TRUE);
    gtk_widget_set_opacity(state->vertical_display->container, 0.0);
    
    // Start animation loop at 60fps (same tick callback as horizontal!)
    state->morph_tick_id = gtk_widget_add_tick_callback(
        state->control_bar_container,
        morph_animation_tick_callback,
        state,
        NULL
    );
    
    state->idle_timer = 0;
    return G_SOURCE_REMOVE;
}

static void exit_vertical_idle_mode(AppState *state) {
    if (!state->is_idle_mode || !state->vertical_display) return;
    
    g_print("← Morphing to vertical control mode (Dynamic Island animation)\n");
    state->is_idle_mode = FALSE;
    
    // Cancel any existing animation
    if (state->morph_tick_id > 0) {
        gtk_widget_remove_tick_callback(state->control_bar_container, state->morph_tick_id);
        state->morph_tick_id = 0;
    }
    
    // Setup animation parameters (REVERSE of enter_vertical_idle_mode)
    MorphAnimation *anim = &state->morph_anim;
    anim->start_time = -1;
    anim->duration_ms = 300;
    anim->is_morphing_to_idle = FALSE;
    
    gtk_widget_add_css_class(state->control_bar_container, "no-transition");
    
    // GHOST OVERLAY: Sync icons but DON'T show yet - tick callback will show it
    if (state->ghost_overlay) {
        sync_ghost_button_icons(state);
        gtk_widget_set_opacity(state->ghost_prev_btn,   0.0);
        gtk_widget_set_opacity(state->ghost_play_btn,   0.0);
        gtk_widget_set_opacity(state->ghost_next_btn,   0.0);
        gtk_widget_set_opacity(state->ghost_expand_btn, 0.0);
    }
    
    // Real buttons stay hidden during entire animation
    
    // Capture CURRENT size (buttons are already hidden from enter)
    GtkAllocation allocation;
    gtk_widget_get_allocation(state->control_bar_container, &allocation);
    anim->start_width = allocation.width;
    anim->start_height = allocation.height;
    
    // Use the saved control bar size (with buttons) as target
    anim->end_width = state->control_bar_width;
    anim->end_height = state->control_bar_height;
    
    g_print("  Starting animation from ACTUAL size: %dx%d → %dx%d\n", 
            anim->start_width, anim->start_height,
            anim->end_width, anim->end_height);
    
    // Vertical display opacity: start from current, animate to 0.0
    anim->start_viz_opacity = gtk_widget_get_opacity(state->vertical_display->container);
    anim->end_viz_opacity = 0.0;

    g_print("  vertical_display opacity start=%.3f end=%.3f\n",
            anim->start_viz_opacity, anim->end_viz_opacity);
    
    // Start animation loop at 60fps (same tick callback!)
    state->morph_tick_id = gtk_widget_add_tick_callback(
        state->control_bar_container,
        morph_animation_tick_callback,
        state,
        NULL
    );
    
    // Restart idle timer after animation completes
    if (state->is_visible && !state->is_expanded && state->layout->is_vertical &&
        state->vertical_display && state->layout->vertical_display_enabled &&
        state->layout->vertical_display_scroll_interval > 0) {
        state->idle_timer = g_timeout_add_seconds(state->layout->vertical_display_scroll_interval, 
                                                   enter_vertical_idle_mode, state);
    }
}

static void reset_idle_timer(AppState *state) {
    // Cancel existing timer
    if (state->idle_timer > 0) {
        g_source_remove(state->idle_timer);
        state->idle_timer = 0;
    }
    
    if (state->is_settings_open) return;

    // Exit idle mode if currently in it (restore buttons)
    if (state->is_idle_mode) {
        if (state->layout->is_vertical && state->vertical_display) {
            exit_vertical_idle_mode(state);
        } else {
            exit_idle_mode(state);
        }
        return;
    }
    
    // Start new idle timer based on layout
    if (state->is_visible && !state->is_expanded) {
        if (state->layout->is_vertical && state->vertical_display && 
            state->layout->vertical_display_enabled && 
            state->layout->vertical_display_scroll_interval > 0) {
            // Vertical: configurable idle timeout
            state->idle_timer = g_timeout_add_seconds(state->layout->vertical_display_scroll_interval, 
                                                       enter_vertical_idle_mode, state);
        } else if (!state->layout->is_vertical && state->visualizer &&
                   state->layout->visualizer_enabled && 
                   state->layout->visualizer_idle_timeout > 0) {
            // Horizontal: configurable timeout
            state->idle_timer = g_timeout_add_seconds(state->layout->visualizer_idle_timeout, 
                                                       enter_idle_mode, state);
        }
    }
}

// Mouse motion handler (for detecting user activity)
static gboolean on_mouse_motion(GtkEventControllerMotion *controller,
                                 gdouble x, gdouble y,
                                 gpointer user_data) {
    AppState *state = (AppState *)user_data;
    reset_idle_timer(state);
    reset_auto_hide_timer(state);
    return FALSE;
}

// =============================================================================
// MARQUEE (scrolling track titles)
// =============================================================================

static gboolean marquee_tick_cb(GtkWidget *widget, GdkFrameClock *frame_clock, gpointer user_data) {
    (void)user_data;
    MarqueeState *ms = g_object_get_data(G_OBJECT(widget), "marquee-state");
    GtkWidget *child = gtk_scrolled_window_get_child(GTK_SCROLLED_WINDOW(widget));
    if (!ms || !child) return G_SOURCE_CONTINUE;

    gint64 now = gdk_frame_clock_get_frame_time(frame_clock);
    if (ms->last_us == 0) ms->last_us = now;
    gdouble dt = (now - ms->last_us) / 1000000.0;
    ms->last_us = now;
    if (dt <= 0.0 || dt > 0.1) dt = 0.016;

    GtkAdjustment *adj = gtk_scrolled_window_get_hadjustment(GTK_SCROLLED_WINDOW(widget));
    gint view_w = gtk_widget_get_width(widget);
    gint text_min = 0, text_nat = 0;
    gtk_widget_measure(child, GTK_ORIENTATION_HORIZONTAL, -1, &text_min, &text_nat, NULL, NULL);
    gint text_w = text_nat > text_min ? text_nat : text_min;

    if (view_w <= 0 || text_w <= view_w) {
        ms->offset = 0;
        gtk_adjustment_set_value(adj, 0);
        return G_SOURCE_CONTINUE;
    }

    ms->offset += 42.0 * dt;
    gdouble limit = text_w + 48.0;
    if (ms->offset > limit) ms->offset = 0;
    gtk_adjustment_configure(adj, ms->offset, 0, limit, 1, 1, view_w);
    return G_SOURCE_CONTINUE;
}

static void marquee_start(GtkWidget *widget) {
    if (!widget || g_object_get_data(G_OBJECT(widget), "marquee-tick")) return;
    guint id = gtk_widget_add_tick_callback(widget, marquee_tick_cb, NULL, NULL);
    g_object_set_data(G_OBJECT(widget), "marquee-tick", GUINT_TO_POINTER(id));
}

static void marquee_stop(GtkWidget *widget) {
    if (!widget) return;
    guint id = GPOINTER_TO_UINT(g_object_get_data(G_OBJECT(widget), "marquee-tick"));
    if (id > 0) {
        gtk_widget_remove_tick_callback(widget, id);
        g_object_set_data(G_OBJECT(widget), "marquee-tick", NULL);
    }
}

static void marquee_reset(GtkWidget *widget) {
    if (!widget) return;
    MarqueeState *ms = g_object_get_data(G_OBJECT(widget), "marquee-state");
    if (ms) {
        ms->offset = 0;
        ms->last_us = 0;
    }
    gtk_adjustment_set_value(gtk_scrolled_window_get_hadjustment(GTK_SCROLLED_WINDOW(widget)), 0);
}

static GtkWidget* marquee_wrap(GtkWidget *label, gint width, gint height) {
    GtkWidget *sw = gtk_scrolled_window_new();
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_EXTERNAL, GTK_POLICY_NEVER);
    gtk_scrolled_window_set_propagate_natural_width(GTK_SCROLLED_WINDOW(sw), FALSE);
    gtk_scrolled_window_set_propagate_natural_height(GTK_SCROLLED_WINDOW(sw), FALSE);
    gtk_widget_set_size_request(sw, width, height);
    gtk_widget_set_hexpand(sw, TRUE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(sw), label);
    g_object_set_data_full(G_OBJECT(sw), "marquee-state", g_new0(MarqueeState, 1), g_free);
    return sw;
}

// =============================================================================
// IMMERSIVE VIEW
// =============================================================================

static void queue_track_free(gpointer data) {
    QueueTrack *track = (QueueTrack *)data;
    if (!track) return;
    g_free(track->title);
    g_free(track->artist);
    g_free(track->file);
    g_free(track);
}

static GSocketConnection* mpd_open_connection(GDataInputStream **in_out) {
    GSocketClient *client = g_socket_client_new();
    g_socket_client_set_timeout(client, 1);
    GError *error = NULL;
    GSocketConnection *conn = g_socket_client_connect_to_host(client, "127.0.0.1", 6600, NULL, &error);
    g_object_unref(client);
    if (!conn) {
        if (error) g_error_free(error);
        return NULL;
    }
    g_socket_set_timeout(g_socket_connection_get_socket(conn), 1);

    GDataInputStream *in = g_data_input_stream_new(g_io_stream_get_input_stream(G_IO_STREAM(conn)));
    g_data_input_stream_set_newline_type(in, G_DATA_STREAM_NEWLINE_TYPE_LF);
    gboolean greeting_ok = FALSE;
    gchar *line = NULL;
    while ((line = g_data_input_stream_read_line(in, NULL, NULL, NULL))) {
        if (g_str_has_prefix(line, "OK")) {
            g_free(line);
            greeting_ok = TRUE;
            break;
        }
        g_free(line);
    }
    if (!greeting_ok) {
        g_object_unref(in);
        g_io_stream_close(G_IO_STREAM(conn), NULL, NULL);
        g_object_unref(conn);
        return NULL;
    }
    *in_out = in;
    return conn;
}

static gboolean mpd_send_command(GSocketConnection *conn, const gchar *command) {
    GOutputStream *out = g_io_stream_get_output_stream(G_IO_STREAM(conn));
    gsize written = 0;
    GError *error = NULL;
    gboolean ok = g_output_stream_write_all(out, command, strlen(command), &written, NULL, &error);
    if (error) g_error_free(error);
    return ok;
}

static gboolean queue_fetch_mpd(GPtrArray *out, gint *current_pos) {
    GDataInputStream *in = NULL;
    GSocketConnection *conn = mpd_open_connection(&in);
    if (!conn) return FALSE;

    gchar *line = NULL;
    if (mpd_send_command(conn, "status\n")) {
        while ((line = g_data_input_stream_read_line(in, NULL, NULL, NULL))) {
            if (g_strcmp0(line, "OK") == 0) { g_free(line); break; }
            if (g_str_has_prefix(line, "ACK")) { g_free(line); break; }
            if (current_pos && g_str_has_prefix(line, "song: ")) {
                *current_pos = atoi(line + 6);
            }
            g_free(line);
        }
    }

    if (mpd_send_command(conn, "playlistinfo\n")) {
        QueueTrack *pending = NULL;
        while ((line = g_data_input_stream_read_line(in, NULL, NULL, NULL))) {
            if (g_strcmp0(line, "OK") == 0) { g_free(line); break; }
            if (g_str_has_prefix(line, "ACK")) { g_free(line); break; }
            if (line[0] == '\0' || g_str_has_prefix(line, "file: ")) {
                if (pending) {
                    if (pending->pos < 0) pending->pos = out->len;
                    if (!pending->title || !pending->title[0]) {
                        g_free(pending->title);
                        pending->title = g_path_get_basename(pending->file ? pending->file : "Unknown");
                    }
                    if (!pending->artist) pending->artist = g_strdup("Unknown Artist");
                    g_ptr_array_add(out, pending);
                    pending = NULL;
                }
                if (line[0] == '\0') { g_free(line); continue; }
                if (out->len >= 1000) { g_free(line); break; }
            }
            if (g_str_has_prefix(line, "file: ")) {
                if (!pending) {
                    pending = g_new0(QueueTrack, 1);
                    pending->pos = -1;
                }
                g_free(pending->file);
                pending->file = g_strdup(line + 6);
            } else if (g_str_has_prefix(line, "Title: ")) {
                if (!pending) { pending = g_new0(QueueTrack, 1); pending->pos = -1; }
                g_free(pending->title);
                pending->title = g_strdup(line + 7);
            } else if (g_str_has_prefix(line, "Artist: ")) {
                if (!pending) { pending = g_new0(QueueTrack, 1); pending->pos = -1; }
                g_free(pending->artist);
                pending->artist = g_strdup(line + 8);
            } else if (g_str_has_prefix(line, "Pos: ")) {
                if (!pending) { pending = g_new0(QueueTrack, 1); pending->pos = -1; }
                pending->pos = atoi(line + 5);
            }
            g_free(line);
        }
        if (pending) {
            if (pending->pos < 0) pending->pos = out->len;
            if (!pending->title || !pending->title[0]) {
                g_free(pending->title);
                pending->title = g_path_get_basename(pending->file ? pending->file : "Unknown");
            }
            if (!pending->artist) pending->artist = g_strdup("Unknown Artist");
            g_ptr_array_add(out, pending);
        }
    }

    g_object_unref(in);
    g_io_stream_close(G_IO_STREAM(conn), NULL, NULL);
    g_object_unref(conn);
    return TRUE;
}

static gboolean mpd_send_simple_command(const gchar *command) {
    GDataInputStream *in = NULL;
    GSocketConnection *conn = mpd_open_connection(&in);
    if (!conn) return FALSE;
    gboolean ok = FALSE;
    if (mpd_send_command(conn, command)) {
        gchar *line = NULL;
        while ((line = g_data_input_stream_read_line(in, NULL, NULL, NULL))) {
            if (g_strcmp0(line, "OK") == 0) { ok = TRUE; g_free(line); break; }
            if (g_str_has_prefix(line, "ACK")) { g_free(line); break; }
            g_free(line);
        }
    }
    g_object_unref(in);
    g_io_stream_close(G_IO_STREAM(conn), NULL, NULL);
    g_object_unref(conn);
    return ok;
}

static gboolean mpd_play_pos(gint pos) {
    gchar command[64];
    snprintf(command, sizeof(command), "play %d\n", pos);
    return mpd_send_simple_command(command);
}

static gboolean mpd_fetch_status(gint *out_state, gboolean *out_random,
                                 gboolean *out_single, gboolean *out_repeat,
                                 gint *out_song) {
    GDataInputStream *in = NULL;
    GSocketConnection *conn = mpd_open_connection(&in);
    if (!conn) return FALSE;

    gboolean ok = FALSE;
    if (mpd_send_command(conn, "status\n")) {
        gchar *line = NULL;
        while ((line = g_data_input_stream_read_line(in, NULL, NULL, NULL))) {
            if (g_strcmp0(line, "OK") == 0) {
                ok = TRUE;
                g_free(line);
                break;
            }
            if (g_str_has_prefix(line, "ACK")) {
                g_free(line);
                break;
            }
            if (out_state && g_str_has_prefix(line, "state: ")) {
                const gchar *s = line + 7;
                if (g_str_has_prefix(s, "play")) *out_state = 1;
                else if (g_str_has_prefix(s, "pause")) *out_state = 2;
                else *out_state = 0;
            } else if (out_random && g_str_has_prefix(line, "random: ")) {
                *out_random = atoi(line + 8) != 0;
            } else if (out_single && g_str_has_prefix(line, "single: ")) {
                *out_single = atoi(line + 8) != 0;
            } else if (out_repeat && g_str_has_prefix(line, "repeat: ")) {
                *out_repeat = atoi(line + 8) != 0;
            } else if (out_song && g_str_has_prefix(line, "song: ")) {
                *out_song = atoi(line + 6);
            }
            g_free(line);
        }
    }

    g_object_unref(in);
    g_io_stream_close(G_IO_STREAM(conn), NULL, NULL);
    g_object_unref(conn);
    return ok;
}

static void mpd_send_flag(const gchar *name, gboolean value) {
    gchar command[64];
    snprintf(command, sizeof(command), "%s %d\n", name, value ? 1 : 0);
    mpd_send_simple_command(command);
}

static GtkWidget *immersive_list_find_row(AppState *state, gint pos) {
    if (!state->immersive_list) return NULL;
    for (GtkWidget *child = gtk_widget_get_first_child(state->immersive_list);
         child; child = gtk_widget_get_next_sibling(child)) {
        if (!GTK_IS_BUTTON(child)) continue;
        if (GPOINTER_TO_INT(g_object_get_data(G_OBJECT(child), "mpd-pos")) == pos) return child;
    }
    return NULL;
}

static void immersive_list_scroll_to_current(AppState *state) {
    if (!state->immersive_list_scroll) return;
    GtkWidget *row = immersive_list_find_row(state, state->queue_current_pos);
    if (!row) return;
    graphene_rect_t bounds;
    if (!gtk_widget_compute_bounds(row, state->immersive_list, &bounds)) return;
    GtkAdjustment *adj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(state->immersive_list_scroll));
    gdouble value = gtk_adjustment_get_value(adj);
    gdouble page = gtk_adjustment_get_page_size(adj);
    gdouble top = bounds.origin.y;
    gdouble bottom = top + bounds.size.height;
    if (top < value) {
        gtk_adjustment_set_value(adj, top);
    } else if (bottom > value + page) {
        gtk_adjustment_set_value(adj, bottom - page);
    }
}

static void immersive_view_sync_current(AppState *state) {
    if (!state->immersive_list) return;
    for (GtkWidget *child = gtk_widget_get_first_child(state->immersive_list);
         child; child = gtk_widget_get_next_sibling(child)) {
        if (!GTK_IS_BUTTON(child)) continue;
        gboolean is_current = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(child), "mpd-pos")) == state->queue_current_pos;
        if (is_current) gtk_widget_add_css_class(child, "current");
        else gtk_widget_remove_css_class(child, "current");
    }
    immersive_list_scroll_to_current(state);
}

static gboolean immersive_scroll_restore_timeout(gpointer user_data) {
    AppState *state = (AppState *)user_data;
    state->immersive_scroll_timer = 0;
    if (!state->immersive_list_scroll) return G_SOURCE_REMOVE;
    GtkAdjustment *adj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(state->immersive_list_scroll));
    gtk_adjustment_set_value(adj, state->immersive_scroll_restore);
    if (state->immersive_scroll_to_current) immersive_list_scroll_to_current(state);
    return G_SOURCE_REMOVE;
}

static gboolean immersive_queue_refresh_timeout(gpointer user_data) {
    AppState *state = (AppState *)user_data;
    immersive_view_sync_current(state);
    return G_SOURCE_REMOVE;
}

static GArray *filtered_play_order(AppState *state) {
    if (state->shuffle_positions && state->shuffle_positions->len > 0)
        return state->shuffle_positions;
    return state->filtered_positions;
}

static gint filtered_step(AppState *state, gint current_pos, gint delta) {
    GArray *order = filtered_play_order(state);
    if (!order || order->len == 0) return -1;
    gint count = (gint)order->len;
    for (gint i = 0; i < count; i++) {
        if (g_array_index(order, gint, i) == current_pos) {
            gint next = ((i + delta) % count + count) % count;
            return g_array_index(order, gint, next);
        }
    }
    return delta > 0 ? g_array_index(order, gint, 0)
                     : g_array_index(order, gint, count - 1);
}

static gboolean filtered_contains(AppState *state, gint pos) {
    if (!state->filtered_positions) return FALSE;
    for (guint i = 0; i < state->filtered_positions->len; i++) {
        if (g_array_index(state->filtered_positions, gint, i) == pos) return TRUE;
    }
    return FALSE;
}

static void shuffle_rebuild(AppState *state) {
    if (!state->shuffle_positions)
        state->shuffle_positions = g_array_new(FALSE, FALSE, sizeof(gint));
    g_array_set_size(state->shuffle_positions, 0);
    if (!state->filtered_positions) return;

    for (guint i = 0; i < state->filtered_positions->len; i++) {
        gint pos = g_array_index(state->filtered_positions, gint, i);
        g_array_append_val(state->shuffle_positions, pos);
    }
    gint count = (gint)state->shuffle_positions->len;
    for (gint i = count - 1; i > 0; i--) {
        gint j = g_random_int_range(0, i + 1);
        gint tmp = g_array_index(state->shuffle_positions, gint, i);
        g_array_index(state->shuffle_positions, gint, i) =
            g_array_index(state->shuffle_positions, gint, j);
        g_array_index(state->shuffle_positions, gint, j) = tmp;
    }
}

static void mpd_filter_deactivate(AppState *state) {
    if (state->results_filter_timer > 0) {
        g_source_remove(state->results_filter_timer);
        state->results_filter_timer = 0;
    }
    if (state->mpd_filter_flags_saved) {
        mpd_send_flag("single", state->mpd_filter_orig_single);
        mpd_send_flag("repeat", state->mpd_filter_orig_repeat);
        mpd_send_flag("random", state->mpd_filter_orig_random);
        state->mpd_filter_flags_saved = FALSE;
    }
    state->mpd_filter_was_playing = FALSE;
    state->mpd_filter_playing_song = -1;
    state->mpd_filter_hold_until = 0;
}

static gboolean mpd_filter_play_step(AppState *state, gint from_pos, gint delta, gint64 now) {
    gint target = filtered_step(state, from_pos, delta);
    if (target < 0 || !mpd_play_pos(target)) return FALSE;
    state->queue_current_pos = target;
    state->mpd_filter_playing_song = target;
    state->mpd_filter_hold_until = now + 1200000;
    immersive_view_sync_current(state);
    return TRUE;
}

static gboolean mpd_filter_tick(gpointer user_data) {
    AppState *state = (AppState *)user_data;
    if (!state->play_results_only || !state->filtered_positions ||
        state->filtered_positions->len == 0 || !state->current_player ||
        !strstr(state->current_player, "mpd")) {
        state->results_filter_timer = 0;
        return G_SOURCE_REMOVE;
    }

    gint64 now = g_get_monotonic_time();
    if (now < state->mpd_filter_hold_until) return G_SOURCE_CONTINUE;

    gint mpd_state = -1;
    gint song = -1;
    if (!mpd_fetch_status(&mpd_state, NULL, NULL, NULL, &song))
        return G_SOURCE_CONTINUE;

    if (mpd_state == 1) {
        state->mpd_filter_was_playing = TRUE;
        if (song >= 0) {
            gint previous = state->queue_current_pos;
            if (song != previous) {
                // MPD's own next/previous (e.g. media keys via mpd-mpris) move
                // through the playlist sequentially. Re-map that jump onto the
                // filtered shuffle order instead of accepting the raw target.
                gint delta = (previous >= 0 && song < previous) ? -1 : 1;
                gint target = filtered_step(state, previous, delta);
                if (target >= 0 && target != song) {
                    mpd_filter_play_step(state, previous, delta, now);
                    return G_SOURCE_CONTINUE;
                }
                state->queue_current_pos = song;
                immersive_view_sync_current(state);
            }
            state->mpd_filter_playing_song = song;
            if (!filtered_contains(state, song))
                mpd_filter_play_step(state, song, 1, now);
        }
    } else if (mpd_state == 2) {
        // With single mode MPD pauses at the end of a track, advancing `song`
        // to the next playlist entry. A pause on the same song is user pause.
        if (state->mpd_filter_was_playing &&
            state->mpd_filter_playing_song >= 0 &&
            song >= 0 && song != state->mpd_filter_playing_song) {
            state->mpd_filter_was_playing = FALSE;
            mpd_filter_play_step(state, state->mpd_filter_playing_song, 1, now);
        } else {
            state->mpd_filter_was_playing = FALSE;
        }
    } else if (mpd_state == 0 && state->mpd_filter_was_playing) {
        // Last playlist entry ends in stop state without a `song` field.
        state->mpd_filter_was_playing = FALSE;
        gint from = state->mpd_filter_playing_song >= 0
                        ? state->mpd_filter_playing_song
                        : state->queue_current_pos;
        mpd_filter_play_step(state, from, 1, now);
    }
    return G_SOURCE_CONTINUE;
}

static void mpd_filter_activate(AppState *state) {
    if (!state->play_results_only || !state->filtered_positions ||
        state->filtered_positions->len == 0 || !state->current_player ||
        !strstr(state->current_player, "mpd")) return;

    if (!state->mpd_filter_flags_saved) {
        gboolean random = FALSE, single = FALSE, repeat = FALSE;
        if (!mpd_fetch_status(NULL, &random, &single, &repeat, NULL)) return;
        state->mpd_filter_orig_single = single;
        state->mpd_filter_orig_repeat = repeat;
        state->mpd_filter_orig_random = random;
        state->mpd_filter_flags_saved = TRUE;
        state->mpd_filter_playing_song = -1;
        state->mpd_filter_was_playing = FALSE;
        mpd_send_flag("single", TRUE);
        mpd_send_flag("repeat", FALSE);
        mpd_send_flag("random", FALSE);
    }
    if (state->results_filter_timer == 0)
        state->results_filter_timer = g_timeout_add(350, mpd_filter_tick, state);
}

static void on_only_results_toggled(GtkToggleButton *button, gpointer user_data) {
    AppState *state = (AppState *)user_data;
    state->play_results_only = gtk_toggle_button_get_active(button);
    if (state->play_results_only) {
        shuffle_rebuild(state);
        mpd_filter_activate(state);
        if (state->local_active && state->local_proc &&
            state->filtered_positions && state->filtered_positions->len > 0 &&
            !filtered_contains(state, state->local_index)) {
            gint target = filtered_step(state, state->local_index, 1);
            if (target >= 0) local_player_play_index(state, target);
        }
    } else {
        if (state->shuffle_positions) g_array_set_size(state->shuffle_positions, 0);
        mpd_filter_deactivate(state);
    }
}

static void on_immersive_track_clicked(GtkButton *button, gpointer user_data) {
    AppState *state = (AppState *)user_data;
    gint pos = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(button), "mpd-pos"));
    if (state->local_active) {
        local_player_play_index(state, pos);
        return;
    }
    if (mpd_play_pos(pos)) {
        state->queue_current_pos = pos;
        state->mpd_filter_hold_until = g_get_monotonic_time() + 1000000;
        immersive_view_sync_current(state);
        g_timeout_add(600, immersive_queue_refresh_timeout, state);
    }
}

static void immersive_view_rebuild_list(AppState *state, gboolean keep_scroll) {
    if (!state->immersive_list) return;
    gdouble old_scroll = 0.0;
    if (state->immersive_list_scroll) {
        GtkAdjustment *adj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(state->immersive_list_scroll));
        old_scroll = gtk_adjustment_get_value(adj);
    }
    if (state->immersive_scroll_timer > 0) {
        g_source_remove(state->immersive_scroll_timer);
        state->immersive_scroll_timer = 0;
    }
    GtkWidget *child;
    while ((child = gtk_widget_get_first_child(state->immersive_list))) {
        gtk_box_remove(GTK_BOX(state->immersive_list), child);
    }

    const gchar *query = state->immersive_search ? gtk_editable_get_text(GTK_EDITABLE(state->immersive_search)) : "";
    gboolean has_query = query && query[0] != '\0';
    gchar *needle = has_query ? g_utf8_strdown(query, -1) : NULL;
    gint shown = 0;
    GArray *new_positions = g_array_new(FALSE, FALSE, sizeof(gint));

    for (guint i = 0; state->queue_tracks && i < state->queue_tracks->len; i++) {
        QueueTrack *track = g_ptr_array_index(state->queue_tracks, i);
        if (needle) {
            gchar *hay = g_utf8_strdown(g_strdup_printf("%s %s", track->title ? track->title : "", track->artist ? track->artist : ""), -1);
            gboolean match = hay && strstr(hay, needle) != NULL;
            g_free(hay);
            if (!match) continue;
        }
        g_array_append_val(new_positions, track->pos);

        GtkWidget *row = gtk_button_new();
        gtk_widget_add_css_class(row, "immersive-track-row");
        if (track->pos == state->queue_current_pos) gtk_widget_add_css_class(row, "current");

        GtkWidget *inner = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
        gchar num_buf[16];
        snprintf(num_buf, sizeof(num_buf), "%02d", track->pos + 1);
        GtkWidget *num = gtk_label_new(num_buf);
        gtk_widget_add_css_class(num, "immersive-track-num");
        gtk_label_set_xalign(GTK_LABEL(num), 0.5);

        GtkWidget *text = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
        gtk_widget_set_hexpand(text, TRUE);
        GtkWidget *title = gtk_label_new(track->title ? track->title : "Unknown");
        gtk_widget_add_css_class(title, "immersive-track-title");
        gtk_label_set_xalign(GTK_LABEL(title), 0.0);
        gtk_label_set_ellipsize(GTK_LABEL(title), PANGO_ELLIPSIZE_END);
        GtkWidget *artist = gtk_label_new(track->artist ? track->artist : "");
        gtk_widget_add_css_class(artist, "immersive-track-artist");
        gtk_label_set_xalign(GTK_LABEL(artist), 0.0);
        gtk_label_set_ellipsize(GTK_LABEL(artist), PANGO_ELLIPSIZE_END);

        gtk_box_append(GTK_BOX(text), title);
        gtk_box_append(GTK_BOX(text), artist);
        gtk_box_append(GTK_BOX(inner), num);
        gtk_box_append(GTK_BOX(inner), text);
        gtk_button_set_child(GTK_BUTTON(row), inner);
        g_object_set_data(G_OBJECT(row), "mpd-pos", GINT_TO_POINTER(track->pos));
        g_signal_connect(row, "clicked", G_CALLBACK(on_immersive_track_clicked), state);
        gtk_box_append(GTK_BOX(state->immersive_list), row);
        shown++;
    }
    g_free(needle);

    gboolean same_results = state->filtered_positions &&
        state->filtered_positions->len == new_positions->len;
    if (same_results) {
        for (guint i = 0; i < new_positions->len; i++) {
            if (!filtered_contains(state, g_array_index(new_positions, gint, i))) {
                same_results = FALSE;
                break;
            }
        }
    }
    if (!state->filtered_positions)
        state->filtered_positions = g_array_new(FALSE, FALSE, sizeof(gint));
    g_array_set_size(state->filtered_positions, 0);
    for (guint i = 0; i < new_positions->len; i++) {
        gint pos = g_array_index(new_positions, gint, i);
        g_array_append_val(state->filtered_positions, pos);
    }
    g_array_free(new_positions, TRUE);

    gboolean show_filter = has_query && shown > 0;
    if (!show_filter && state->play_results_only) {
        state->play_results_only = FALSE;
        if (state->immersive_only_results_btn) {
            gtk_toggle_button_set_active(
                GTK_TOGGLE_BUTTON(state->immersive_only_results_btn), FALSE);
        }
    }
    if (state->immersive_only_results) {
        gtk_revealer_set_reveal_child(
            GTK_REVEALER(state->immersive_only_results), show_filter);
    }
    if (state->play_results_only && show_filter) {
        if (!same_results || !state->shuffle_positions ||
            state->shuffle_positions->len != state->filtered_positions->len) {
            shuffle_rebuild(state);
        }
        mpd_filter_activate(state);
    }

    if (shown == 0) {
        GtkWidget *empty = gtk_label_new(
            (state->queue_tracks && state->queue_tracks->len > 0)
                ? "No tracks match your search"
                : "Playlist queue is not available for this player");
        gtk_widget_add_css_class(empty, "immersive-empty");
        gtk_box_append(GTK_BOX(state->immersive_list), empty);
    }

    if (keep_scroll) {
        state->immersive_scroll_restore = old_scroll;
        state->immersive_scroll_to_current = immersive_list_find_row(state, state->queue_current_pos) != NULL;
        state->immersive_scroll_timer = g_timeout_add(16, immersive_scroll_restore_timeout, state);
    } else if (state->immersive_list_scroll) {
        gtk_adjustment_set_value(
            gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(state->immersive_list_scroll)), 0);
    }
}

static void immersive_view_refresh_queue(AppState *state) {
    if (!state->queue_tracks) {
        state->queue_tracks = g_ptr_array_new_with_free_func(queue_track_free);
    }
    g_ptr_array_set_size(state->queue_tracks, 0);
    state->queue_current_pos = -1;
    if (state->local_active) {
        local_player_fill_queue(state);
    } else if (state->current_player && strstr(state->current_player, "mpd")) {
        queue_fetch_mpd(state->queue_tracks, &state->queue_current_pos);
    }
    immersive_view_rebuild_list(state, TRUE);
}

static void on_immersive_search_changed(GtkSearchEntry *entry, gpointer user_data) {
    (void)entry;
    immersive_view_rebuild_list((AppState *)user_data, FALSE);
}

static gboolean immersive_fade_tick(gpointer user_data) {
    AppState *state = (AppState *)user_data;
    gdouble target = state->is_immersive_view ? 1.0 : 0.0;
    if (target > state->immersive_opacity) {
        state->immersive_opacity += 0.12;
        if (state->immersive_opacity > 1.0) state->immersive_opacity = 1.0;
    } else {
        state->immersive_opacity -= 0.15;
        if (state->immersive_opacity < 0.0) state->immersive_opacity = 0.0;
    }
    if (state->immersive_panel) gtk_widget_set_opacity(state->immersive_panel, state->immersive_opacity);
    if (state->immersive_opacity == target) {
        state->immersive_fade_timer = 0;
        return G_SOURCE_REMOVE;
    }
    return G_SOURCE_CONTINUE;
}

static void immersive_view_set_open(AppState *state, gboolean open) {
    if (!state || !state->immersive_revealer) return;
    if (open == state->is_immersive_view) return;
    state->is_immersive_view = open;

    if (open) {
        if (state->is_settings_open) settings_view_set_open(state, FALSE);
        if (state->is_idle_mode) exit_idle_mode(state);
        if (state->idle_timer > 0) {
            g_source_remove(state->idle_timer);
            state->idle_timer = 0;
        }
        set_capture_mode(state, TRUE);
        set_expanded_state(state, FALSE);
        if (state->revealer) gtk_revealer_set_reveal_child(GTK_REVEALER(state->revealer), FALSE);
        state->immersive_opacity = 0.0;
        if (state->immersive_panel) {
            gtk_widget_set_opacity(state->immersive_panel, 0.0);
            gtk_widget_set_visible(state->immersive_panel, TRUE);
        }
        gtk_revealer_set_reveal_child(GTK_REVEALER(state->immersive_revealer), TRUE);
        if (state->immersive_fade_timer > 0) g_source_remove(state->immersive_fade_timer);
        state->immersive_fade_timer = g_timeout_add(16, immersive_fade_tick, state);
        if (state->immersive_visualizer && !state->immersive_visualizer->is_running) {
            visualizer_start(state->immersive_visualizer);
        }
        marquee_reset(state->immersive_marquee);
        if (state->immersive_marquee) {
            gtk_widget_set_visible(state->immersive_marquee, TRUE);
            marquee_start(state->immersive_marquee);
        }
        if (state->title_marquee) marquee_stop(state->title_marquee);
        gtk_layer_set_keyboard_mode(GTK_WINDOW(state->window),
                                    GTK_LAYER_SHELL_KEYBOARD_MODE_ON_DEMAND);
        if (state->immersive_search) gtk_widget_grab_focus(state->immersive_search);
        immersive_view_refresh_queue(state);
    } else {
        marquee_stop(state->immersive_marquee);
        gtk_revealer_set_reveal_child(GTK_REVEALER(state->immersive_revealer), FALSE);
        if (state->immersive_fade_timer > 0) g_source_remove(state->immersive_fade_timer);
        state->immersive_fade_timer = g_timeout_add(16, immersive_fade_tick, state);
        gtk_layer_set_keyboard_mode(GTK_WINDOW(state->window),
                                    GTK_LAYER_SHELL_KEYBOARD_MODE_NONE);
        if (state->is_expanded) set_expanded_state(state, FALSE);
        if (!state->is_expanded) reset_idle_timer(state);
    }
    reset_auto_hide_timer(state);
}

static void on_immersive_view_clicked(GtkButton *button, gpointer user_data) {
    (void)button;
    AppState *state = (AppState *)user_data;
    immersive_view_set_open(state, !state->is_immersive_view);
}

static void immersive_view_update_metadata(AppState *state, const gchar *title, const gchar *artist,
                                      const gchar *art_url, const gchar *source) {
    if (!state || !state->immersive_title) return;
    gtk_label_set_text(GTK_LABEL(state->immersive_title),
                       (title && title[0]) ? title : "No Track Playing");
    gtk_label_set_text(GTK_LABEL(state->immersive_artist),
                       (artist && artist[0]) ? artist : "Unknown Artist");
    if (source) gtk_label_set_text(GTK_LABEL(state->immersive_source), source);

    const gchar *new_art = art_url ? art_url : "";
    if (g_strcmp0(state->immersive_art_url, new_art) != 0) {
        g_free(state->immersive_art_url);
        state->immersive_art_url = g_strdup(new_art);
        clear_album_art_container(state->immersive_cover);
        load_album_art_to_container(new_art, state->immersive_cover, 170);
    }
    marquee_reset(state->immersive_marquee);
    marquee_reset(state->title_marquee);
}

static gboolean on_window_key_pressed(GtkEventControllerKey *controller, guint keyval,
                                      guint keycode, GdkModifierType state_flags,
                                      gpointer user_data) {
    (void)controller; (void)keycode; (void)state_flags;
    AppState *state = (AppState *)user_data;
    if (keyval == GDK_KEY_Escape) {
        gboolean handled = FALSE;
        if (state->is_settings_open) {
            settings_view_set_open(state, FALSE);
            return TRUE;
        }
        if (state->is_immersive_view) {
            immersive_view_set_open(state, FALSE);
            handled = TRUE;
        }
        if (state->is_expanded) {
            set_expanded_state(state, FALSE);
            handled = TRUE;
        }
        return handled;
    }
    return FALSE;
}

static GtkWidget* immersive_view_create(AppState *state) {
    state->immersive_visualizer = visualizer_init_sized(430, 44);

    GtkWidget *panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    state->immersive_panel = panel;
    gtk_widget_add_css_class(panel, "immersive-panel");

    GtkWidget *hero = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 18);
    gtk_widget_add_css_class(hero, "immersive-hero");

    GtkWidget *cover = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    state->immersive_cover = cover;
    gtk_widget_add_css_class(cover, "immersive-art");
    gtk_widget_set_size_request(cover, 170, 170);
    gtk_widget_set_valign(cover, GTK_ALIGN_START);
    gtk_widget_set_overflow(cover, GTK_OVERFLOW_HIDDEN);

    GtkWidget *info = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_widget_set_hexpand(info, TRUE);

    GtkWidget *source = gtk_label_new("No Source");
    state->immersive_source = source;
    gtk_widget_add_css_class(source, "immersive-source");
    gtk_label_set_xalign(GTK_LABEL(source), 0.0);

    GtkWidget *title = gtk_label_new("No Track Playing");
    state->immersive_title = title;
    gtk_widget_add_css_class(title, "immersive-title");
    gtk_label_set_xalign(GTK_LABEL(title), 0.0);
    gtk_label_set_single_line_mode(GTK_LABEL(title), TRUE);

    GtkWidget *marquee = marquee_wrap(title, 430, 46);
    state->immersive_marquee = marquee;
    gtk_widget_add_css_class(marquee, "immersive-marquee");

    GtkWidget *artist = gtk_label_new("Unknown Artist");
    state->immersive_artist = artist;
    gtk_widget_add_css_class(artist, "immersive-artist");
    gtk_label_set_xalign(GTK_LABEL(artist), 0.0);
    gtk_label_set_ellipsize(GTK_LABEL(artist), PANGO_ELLIPSIZE_END);

    GtkWidget *progress = gtk_progress_bar_new();
    state->immersive_progress = progress;
    gtk_widget_add_css_class(progress, "immersive-progress");
    gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(progress), FALSE);

    GtkWidget *time = gtk_label_new("--:--");
    state->immersive_time = time;
    gtk_widget_add_css_class(time, "immersive-time");
    gtk_label_set_xalign(GTK_LABEL(time), 0.0);

    GtkWidget *viz_wrap = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_add_css_class(viz_wrap, "immersive-visualizer-wrap");
    gtk_widget_set_halign(viz_wrap, GTK_ALIGN_START);
    gtk_widget_add_css_class(state->immersive_visualizer->container, "immersive-visualizer");
    gtk_widget_set_can_target(state->immersive_visualizer->container, FALSE);
    gtk_box_append(GTK_BOX(viz_wrap), state->immersive_visualizer->container);

    gtk_box_append(GTK_BOX(info), source);
    gtk_box_append(GTK_BOX(info), marquee);
    gtk_box_append(GTK_BOX(info), artist);
    gtk_box_append(GTK_BOX(info), progress);
    gtk_box_append(GTK_BOX(info), time);
    gtk_box_append(GTK_BOX(info), viz_wrap);

    gtk_box_append(GTK_BOX(hero), cover);
    gtk_box_append(GTK_BOX(hero), info);

    GtkWidget *search = gtk_search_entry_new();
    state->immersive_search = search;
    gtk_widget_add_css_class(search, "immersive-search");
    gtk_search_entry_set_placeholder_text(GTK_SEARCH_ENTRY(search), "Search music, artist...");
    gtk_widget_set_hexpand(search, TRUE);
    g_signal_connect(search, "search-changed", G_CALLBACK(on_immersive_search_changed), state);

    GtkWidget *search_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);

    GtkWidget *only_revealer = gtk_revealer_new();
    state->immersive_only_results = only_revealer;
    gtk_widget_add_css_class(only_revealer, "immersive-results-revealer");
    gtk_revealer_set_transition_type(GTK_REVEALER(only_revealer),
                                     GTK_REVEALER_TRANSITION_TYPE_CROSSFADE);
    gtk_revealer_set_transition_duration(GTK_REVEALER(only_revealer), 180);
    gtk_widget_set_valign(only_revealer, GTK_ALIGN_CENTER);

    GtkWidget *only_btn = gtk_toggle_button_new();
    state->immersive_only_results_btn = only_btn;
    gtk_widget_add_css_class(only_btn, "immersive-only-results");
    gtk_widget_set_tooltip_text(only_btn, "Play only the tracks in these search results");
    GtkWidget *only_label = gtk_label_new("Results only");
    gtk_widget_add_css_class(only_label, "immersive-only-label");
    gtk_button_set_child(GTK_BUTTON(only_btn), only_label);
    g_signal_connect(only_btn, "toggled", G_CALLBACK(on_only_results_toggled), state);
    gtk_revealer_set_child(GTK_REVEALER(only_revealer), only_btn);
    gtk_revealer_set_reveal_child(GTK_REVEALER(only_revealer), FALSE);

    gtk_box_append(GTK_BOX(search_row), search);
    gtk_box_append(GTK_BOX(search_row), only_revealer);

    GtkWidget *list_scroll = gtk_scrolled_window_new();
    state->immersive_list_scroll = list_scroll;
    gtk_widget_add_css_class(list_scroll, "immersive-list-scroll");
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(list_scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(list_scroll), 190);
    gtk_widget_set_size_request(list_scroll, 650, 200);
    gtk_widget_set_hexpand(list_scroll, TRUE);
    gtk_widget_set_vexpand(list_scroll, TRUE);

    GtkWidget *list = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    state->immersive_list = list;
    gtk_widget_add_css_class(list, "immersive-list");
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(list_scroll), list);

    gtk_box_append(GTK_BOX(panel), hero);
    gtk_box_append(GTK_BOX(panel), search_row);
    gtk_box_append(GTK_BOX(panel), list_scroll);

    GtkWidget *revealer = gtk_revealer_new();
    state->immersive_revealer = revealer;
    gtk_revealer_set_transition_type(GTK_REVEALER(revealer), layout_get_transition_type(state->layout));
    gtk_revealer_set_transition_duration(GTK_REVEALER(revealer), 360);
    gtk_revealer_set_child(GTK_REVEALER(revealer), panel);
    gtk_widget_set_visible(panel, FALSE);
    gtk_revealer_set_reveal_child(GTK_REVEALER(revealer), FALSE);
    g_signal_connect(revealer, "notify::child-revealed",
                     G_CALLBACK(on_revealer_transition_done), state);
    return revealer;
}

// =============================================================================
// LOCAL MUSIC PLAYER
// =============================================================================

static gchar* id3_decode_text(const guchar *data, gsize len, guint8 encoding) {
    if (!data || len == 0) return NULL;
    const gchar *from = "UTF-8";
    if (encoding == 0) from = "ISO-8859-1";
    else if (encoding == 1) from = "UTF-16";
    else if (encoding == 2) from = "UTF-16BE";

    gsize input_len = len;
    if (encoding == 0 || encoding == 3) {
        while (input_len > 0 && data[input_len - 1] == 0) input_len--;
    }
    if (input_len == 0) return NULL;

    GError *error = NULL;
    gsize written = 0;
    gchar *text = g_convert((const gchar*)data, input_len, "UTF-8", from,
                            NULL, &written, &error);
    if (error) {
        g_error_free(error);
        if (encoding == 0 || encoding == 3) return g_strndup((const gchar*)data, input_len);
        return NULL;
    }

    gsize out_len = strlen(text);
    while (out_len > 0 && (text[out_len - 1] == '\0' ||
                           g_ascii_isspace(text[out_len - 1]))) {
        text[--out_len] = '\0';
    }
    if (out_len == 0) { g_free(text); return NULL; }
    return text;
}

static gchar* id3v2_get_text_frame(const gchar *path, const gchar *wanted) {
    GFile *file = g_file_new_for_path(path);
    GError *error = NULL;
    GFileInputStream *in = g_file_read(file, NULL, &error);
    g_object_unref(file);
    if (!in) { if (error) g_error_free(error); return NULL; }

    guchar header[10] = {0};
    gsize bytes_read = 0;
    gboolean ok = g_input_stream_read_all(G_INPUT_STREAM(in), header, 10, &bytes_read, NULL, NULL) && bytes_read == 10;
    if (!ok || memcmp(header, "ID3", 3) != 0 || header[3] < 3) {
        g_object_unref(in);
        return NULL;
    }

    gsize tag_size = ((gsize)(header[6] & 0x7f) << 21) |
                     ((gsize)(header[7] & 0x7f) << 14) |
                     ((gsize)(header[8] & 0x7f) << 7) |
                     (gsize)(header[9] & 0x7f);
    if (tag_size == 0 || tag_size > 4 * 1024 * 1024) {
        g_object_unref(in);
        return NULL;
    }

    guchar *buf = g_malloc(tag_size);
    gsize got = 0;
    gboolean read_ok = g_input_stream_read_all(G_INPUT_STREAM(in), buf, tag_size, &got, NULL, NULL);
    g_object_unref(in);
    if (!read_ok) { g_free(buf); return NULL; }

    gchar *result = NULL;
    gsize pos = 0;
    guint8 version = header[3];
    while (pos + 10 <= got && buf[pos] != 0) {
        const guchar *fh = buf + pos;
        gsize frame_size = 0;
        if (version >= 4) {
            frame_size = ((gsize)(fh[4] & 0x7f) << 21) |
                         ((gsize)(fh[5] & 0x7f) << 14) |
                         ((gsize)(fh[6] & 0x7f) << 7) |
                         (gsize)(fh[7] & 0x7f);
        } else {
            frame_size = ((gsize)fh[4] << 24) | ((gsize)fh[5] << 16) |
                         ((gsize)fh[6] << 8) | (gsize)fh[7];
        }
        if (frame_size == 0 || pos + 10 + frame_size > got) break;
        if (memcmp(fh, wanted, 4) == 0) {
            const guchar *body = fh + 10;
            result = id3_decode_text(body + 1, frame_size - 1, body[0]);
            break;
        }
        pos += 10 + frame_size;
    }
    g_free(buf);
    return result;
}

static gchar* id3v1_tag_field(const gchar *field, gsize len) {
    gsize n = len;
    while (n > 0 && (field[n - 1] == '\0' || field[n - 1] == ' ')) n--;
    if (n == 0) return NULL;
    gchar *raw = g_strndup(field, n);
    GError *error = NULL;
    gchar *text = g_convert(raw, n, "UTF-8", "ISO-8859-1", NULL, NULL, &error);
    g_free(raw);
    if (error) { g_error_free(error); return NULL; }
    return text;
}

static void local_track_metadata(const gchar *path, gchar **out_title, gchar **out_artist) {
    gchar *title = id3v2_get_text_frame(path, "TIT2");
    gchar *artist = id3v2_get_text_frame(path, "TPE1");

    if (!title || !artist) {
        GFile *file = g_file_new_for_path(path);
        GFileInputStream *in = g_file_read(file, NULL, NULL);
        g_object_unref(file);
        if (in) {
            GSeekable *seekable = G_SEEKABLE(in);
            if (g_seekable_can_seek(seekable) &&
                g_seekable_seek(seekable, -128, G_SEEK_END, NULL, NULL)) {
                guchar tag[128];
                gsize got = 0;
                if (g_input_stream_read_all(G_INPUT_STREAM(in), tag, 128, &got, NULL, NULL) &&
                    got == 128 && memcmp(tag, "TAG", 3) == 0) {
                    if (!title) title = id3v1_tag_field((const gchar*)tag + 3, 30);
                    if (!artist) artist = id3v1_tag_field((const gchar*)tag + 33, 30);
                }
            }
            g_object_unref(in);
        }
    }

    gchar *base = g_path_get_basename(path);
    gchar *dot = strrchr(base, '.');
    if (dot) *dot = '\0';

    if (!title) {
        gchar *sep = strstr(base, " - ");
        if (sep) {
            if (!artist) {
                gchar *prefix = g_strndup(base, sep - base);
                artist = prefix;
            }
            title = g_strdup(sep + 3);
        } else {
            title = g_strdup(base);
        }
    }
    if (!artist) artist = g_strdup("Unknown Artist");
    g_free(base);

    *out_title = title;
    *out_artist = artist;
}

static gboolean is_audio_file(const gchar *name) {
    const gchar *dot = strrchr(name, '.');
    if (!dot) return FALSE;
    static const gchar *exts[] = {
        "mp3", "flac", "ogg", "oga", "opus", "wav", "m4a", "aac", "wma", "aiff", "ape", NULL
    };
    for (int i = 0; exts[i]; i++) {
        if (g_ascii_strcasecmp(dot + 1, exts[i]) == 0) return TRUE;
    }
    return FALSE;
}

static void scan_music_dir(const gchar *dir, GPtrArray *files) {
    GDir *d = g_dir_open(dir, 0, NULL);
    if (!d) return;
    const gchar *name;
    while ((name = g_dir_read_name(d)) != NULL) {
        if (name[0] == '.') continue;
        gchar *full = g_build_filename(dir, name, NULL);
        if (g_file_test(full, G_FILE_TEST_IS_SYMLINK)) {
            g_free(full);
        } else if (g_file_test(full, G_FILE_TEST_IS_DIR)) {
            scan_music_dir(full, files);
            g_free(full);
        } else if (g_file_test(full, G_FILE_TEST_IS_REGULAR) && is_audio_file(name)) {
            g_ptr_array_add(files, full);
        } else {
            g_free(full);
        }
    }
    g_dir_close(d);
}

static gint compare_paths(gconstpointer a, gconstpointer b) {
    const gchar *pa = *(const gchar * const *)a;
    const gchar *pb = *(const gchar * const *)b;
    gchar *ba = g_path_get_basename(pa);
    gchar *bb = g_path_get_basename(pb);
    gint result = g_ascii_strcasecmp(ba, bb);
    if (result == 0) result = g_ascii_strcasecmp(pa, pb);
    g_free(ba);
    g_free(bb);
    return result;
}

static void local_player_send(AppState *state, const gchar *command) {
    if (!state->local_in) return;
    GError *error = NULL;
    gsize written = 0;
    if (!g_output_stream_write_all(state->local_in, command, strlen(command),
                                   &written, NULL, &error)) {
        if (error) {
            g_printerr("Local player write failed: %s\n", error->message);
            g_error_free(error);
        }
    }
}

static void local_player_on_line(GObject *source, GAsyncResult *res, gpointer user_data) {
    AppState *state = (AppState *)user_data;
    GError *error = NULL;
    gsize length = 0;
    gchar *line = g_data_input_stream_read_line_finish_utf8(
        G_DATA_INPUT_STREAM(source), res, &length, &error);

    if (!line) {
        if (error) g_error_free(error);
        return;
    }

    if (g_str_has_prefix(line, "@F ")) {
        gint frame = 0, frames_left = 0;
        gdouble elapsed = 0.0, remaining = 0.0;
        if (sscanf(line + 3, "%d %d %lf %lf", &frame, &frames_left,
                   &elapsed, &remaining) == 4) {
            state->local_position = elapsed;
            state->local_length = elapsed + remaining;
            if (frame + frames_left > 0) state->local_frame_count = frame + frames_left;
        }
    } else if (g_str_has_prefix(line, "@P ")) {
        gint status = atoi(line + 3);
        if (status == 2) {
            set_playing_ui(state, TRUE);
        } else if (status == 1) {
            set_playing_ui(state, FALSE);
        } else if (status == 3) {
            if (state->local_files && state->local_files->len > 0) {
                local_player_next(state);
            }
        }
    }

    g_free(line);
    if (state->local_reader && state->local_cancellable) {
        g_data_input_stream_read_line_async(
            state->local_reader, G_PRIORITY_DEFAULT, state->local_cancellable,
            local_player_on_line, state);
    }
}

static void local_player_child_setup(gpointer user_data) {
    (void)user_data;
    prctl(PR_SET_PDEATHSIG, SIGKILL);
}

static void local_player_ensure_process(AppState *state) {
    if (state->local_proc || !state->layout->local_music_command) return;

    gchar **argv = NULL;
    gint argc = 0;
    GError *error = NULL;
    if (!g_shell_parse_argv(state->layout->local_music_command, &argc, &argv, &error)) {
        g_printerr("Invalid local music command: %s\n", error ? error->message : "unknown");
        if (error) g_error_free(error);
        return;
    }

    gboolean has_remote_flag = FALSE;
    GPtrArray *args = g_ptr_array_new();
    for (gint i = 0; i < argc; i++) {
        if (g_strcmp0(argv[i], "-R") == 0) has_remote_flag = TRUE;
        g_ptr_array_add(args, g_strdup(argv[i]));
    }
    if (!has_remote_flag) g_ptr_array_add(args, g_strdup("-R"));
    g_ptr_array_add(args, NULL);
    g_strfreev(argv);

    GSubprocessLauncher *launcher = g_subprocess_launcher_new(
        G_SUBPROCESS_FLAGS_STDIN_PIPE | G_SUBPROCESS_FLAGS_STDOUT_PIPE |
        G_SUBPROCESS_FLAGS_STDERR_SILENCE);
    g_subprocess_launcher_set_child_setup(launcher, local_player_child_setup, NULL, NULL);
    GSubprocess *proc = g_subprocess_launcher_spawnv(
        launcher, (const gchar * const *)args->pdata, &error);
    g_object_unref(launcher);
    g_ptr_array_free(args, TRUE);

    if (!proc) {
        g_printerr("Failed to start local music player: %s\n",
                   error ? error->message : "unknown");
        if (error) g_error_free(error);
        return;
    }

    state->local_proc = proc;
    state->local_in = g_subprocess_get_stdin_pipe(proc);
    GInputStream *out = g_subprocess_get_stdout_pipe(proc);
    state->local_reader = g_data_input_stream_new(out);
    state->local_cancellable = g_cancellable_new();
    g_data_input_stream_read_line_async(
        state->local_reader, G_PRIORITY_DEFAULT, state->local_cancellable,
        local_player_on_line, state);
    g_print("Started local music player: %s\n", state->layout->local_music_command);
}

static void local_player_stop_process(AppState *state) {
    if (state->local_cancellable) {
        g_cancellable_cancel(state->local_cancellable);
        g_clear_object(&state->local_cancellable);
    }
    if (state->local_reader) {
        g_clear_object(&state->local_reader);
    }
    if (state->local_proc) {
        if (g_subprocess_get_identifier(state->local_proc)) {
            g_subprocess_force_exit(state->local_proc);
        }
        g_clear_object(&state->local_proc);
    }
    state->local_in = NULL;
}

static void local_player_show_track(AppState *state, gboolean notify) {
    if (!state->local_active || !state->local_files ||
        state->local_index < 0 || (guint)state->local_index >= state->local_files->len) {
        return;
    }
    const gchar *path = g_ptr_array_index(state->local_files, state->local_index);
    gchar *title = NULL, *artist = NULL;
    local_track_metadata(path, &title, &artist);

    gtk_label_set_text(GTK_LABEL(state->track_title), title);
    gtk_label_set_text(GTK_LABEL(state->artist_label), artist);
    gtk_label_set_text(GTK_LABEL(state->source_label), "Local Music");
    clear_album_art_container(state->album_cover);
    immersive_view_update_metadata(state, title, artist, NULL, "Local Music");
    if (state->vertical_display) {
        vertical_display_update_track(state->vertical_display, title, artist);
    }
    if (notify && state->layout->notifications_enabled &&
        state->layout->now_playing_enabled && state->notification) {
        if (state->notification->album_cover) {
            clear_album_art_container(state->notification->album_cover);
        }
        notification_show(state->notification, title, artist, NULL, "Now Playing");
    }

    state->local_position = 0.0;
    state->local_length = 0.0;
    state->local_frame_count = 0;
    local_player_update_position_ui(state);
    state->queue_current_pos = state->local_index;
    if (state->is_immersive_view) immersive_view_sync_current(state);

    g_free(title);
    g_free(artist);
}

static void local_player_play_index(AppState *state, gint index) {
    if (!state->local_active || !state->local_files || state->local_files->len == 0) return;
    gint count = (gint)state->local_files->len;
    state->local_index = ((index % count) + count) % count;

    local_player_ensure_process(state);
    if (!state->local_proc) return;

    local_player_show_track(state, TRUE);

    const gchar *path = g_ptr_array_index(state->local_files, state->local_index);
    gchar *command = g_strdup_printf("LOAD %s\n", path);
    local_player_send(state, command);
    g_free(command);
}

static void local_player_toggle(AppState *state) {
    if (!state->local_active) return;
    if (!state->local_proc) {
        gint index = state->local_index;
        if (state->play_results_only && state->filtered_positions &&
            state->filtered_positions->len > 0 &&
            !filtered_contains(state, index)) {
            GArray *order = filtered_play_order(state);
            index = g_array_index(order, gint, 0);
        }
        local_player_play_index(state, index);
        return;
    }
    local_player_send(state, "PAUSE\n");
}

static void local_player_next(AppState *state) {
    if (!state->local_active || !state->local_files || state->local_files->len == 0) return;
    if (state->play_results_only && state->filtered_positions && state->filtered_positions->len > 0) {
        gint target = filtered_step(state, state->local_index, 1);
        if (target >= 0) {
            local_player_play_index(state, target);
            return;
        }
    }
    local_player_play_index(state, state->local_index + 1);
}

static void local_player_prev(AppState *state) {
    if (!state->local_active || !state->local_files || state->local_files->len == 0) return;
    if (state->play_results_only && state->filtered_positions && state->filtered_positions->len > 0) {
        if (filtered_contains(state, state->local_index) && state->local_position > 3.0) {
            local_player_play_index(state, state->local_index);
        } else {
            gint target = filtered_step(state, state->local_index, -1);
            local_player_play_index(state, target >= 0 ? target : state->local_index - 1);
        }
        return;
    }
    if (state->local_position > 3.0) {
        local_player_play_index(state, state->local_index);
    } else {
        local_player_play_index(state, state->local_index - 1);
    }
}

static void local_player_start(AppState *state) {
    if (state->local_active) return;
    if (!state->layout->local_music_command || !state->layout->local_music_dir) return;
    if (!g_file_test(state->layout->local_music_dir, G_FILE_TEST_IS_DIR)) {
        g_printerr("Local music directory not found: %s\n", state->layout->local_music_dir);
        return;
    }

    GPtrArray *files = g_ptr_array_new_with_free_func(g_free);
    scan_music_dir(state->layout->local_music_dir, files);
    if (files->len == 0) {
        g_printerr("No audio files found in: %s\n", state->layout->local_music_dir);
        g_ptr_array_free(files, TRUE);
        return;
    }
    g_ptr_array_sort(files, compare_paths);

    state->local_files = files;
    state->local_active = TRUE;
    state->local_index = 0;
    state->local_position = 0.0;
    state->local_length = 0.0;
    state->local_frame_count = 0;
    set_playing_ui(state, FALSE);
    local_player_show_track(state, FALSE);
    if (state->is_immersive_view) immersive_view_refresh_queue(state);
    g_print("Local music ready: %u tracks from %s\n",
            files->len, state->layout->local_music_dir);
}

static void local_player_deactivate(AppState *state) {
    if (!state->local_active && !state->local_proc) return;
    local_player_stop_process(state);
    if (state->local_files) {
        g_ptr_array_free(state->local_files, TRUE);
        state->local_files = NULL;
    }
    state->local_active = FALSE;
    state->local_index = 0;
    state->local_position = 0.0;
    state->local_length = 0.0;
    state->local_frame_count = 0;
    if (state->queue_tracks) g_ptr_array_set_size(state->queue_tracks, 0);
    if (state->filtered_positions) g_array_set_size(state->filtered_positions, 0);
    if (state->shuffle_positions) g_array_set_size(state->shuffle_positions, 0);
}

static void local_player_fill_queue(AppState *state) {
    state->queue_current_pos = state->local_index;
    if (!state->local_files) return;
    for (guint i = 0; i < state->local_files->len; i++) {
        const gchar *path = g_ptr_array_index(state->local_files, i);
        QueueTrack *track = g_new0(QueueTrack, 1);
        track->pos = (gint)i;
        track->file = g_strdup(path);
        local_track_metadata(path, &track->title, &track->artist);
        g_ptr_array_add(state->queue_tracks, track);
    }
}

static void local_player_update_position_ui(AppState *state) {
    gdouble pos = state->local_position;
    gdouble length = state->local_length;
    if (pos < 0.0) pos = 0.0;

    char time_str[32];
    char immersive_time_str[64];
    double fraction = 0.0;
    gint64 pos_seconds = (gint64)pos;
    gint64 len_seconds = (gint64)length;

    if (length > 0.0) {
        gint64 rem_seconds = len_seconds - pos_seconds;
        if (rem_seconds < 0) rem_seconds = 0;
        snprintf(time_str, sizeof(time_str), "-%ld:%02ld",
                 (long)(rem_seconds / 60), (long)(rem_seconds % 60));
        snprintf(immersive_time_str, sizeof(immersive_time_str), "%ld:%02ld / %ld:%02ld",
                 (long)(pos_seconds / 60), (long)(pos_seconds % 60),
                 (long)(len_seconds / 60), (long)(len_seconds % 60));
        fraction = pos / length;
    } else {
        snprintf(time_str, sizeof(time_str), "%ld:%02ld",
                 (long)(pos_seconds / 60), (long)(pos_seconds % 60));
        snprintf(immersive_time_str, sizeof(immersive_time_str), "%ld:%02ld",
                 (long)(pos_seconds / 60), (long)(pos_seconds % 60));
    }
    if (fraction > 1.0) fraction = 1.0;

    if (state->time_remaining) gtk_label_set_text(GTK_LABEL(state->time_remaining), time_str);
    if (state->progress_bar) {
        g_signal_handlers_block_by_func(state->progress_bar, on_change_value, state);
        gtk_range_set_value(GTK_RANGE(state->progress_bar), fraction);
        g_signal_handlers_unblock_by_func(state->progress_bar, on_change_value, state);
    }
    if (state->immersive_progress) {
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(state->immersive_progress), fraction);
    }
    if (state->immersive_time) {
        gtk_label_set_text(GTK_LABEL(state->immersive_time), immersive_time_str);
    }
    if (state->vertical_display) {
        vertical_display_update_position(state->vertical_display,
                                         (gint64)(pos * 1000000.0),
                                         (gint64)(length * 1000000.0));
    }
}

static gint64 get_variant_as_int64(GVariant *value) {
    if (value == NULL) return 0;
    if (g_variant_is_of_type(value, G_VARIANT_TYPE_INT64)) return g_variant_get_int64(value);
    else if (g_variant_is_of_type(value, G_VARIANT_TYPE_UINT64)) return (gint64)g_variant_get_uint64(value);
    else if (g_variant_is_of_type(value, G_VARIANT_TYPE_INT32)) return (gint64)g_variant_get_int32(value);
    else if (g_variant_is_of_type(value, G_VARIANT_TYPE_UINT32)) return (gint64)g_variant_get_uint32(value);
    else if (g_variant_is_of_type(value, G_VARIANT_TYPE_DOUBLE)) return (gint64)g_variant_get_double(value);
    return 0;
}

static gboolean update_position_tick(gpointer user_data) {
    AppState *state = (AppState *)user_data;
    update_position(state);
    return G_SOURCE_CONTINUE;
}

static gboolean clear_seeking_flag(gpointer user_data) {
    AppState *state = (AppState *)user_data;
    state->is_seeking = FALSE;
    return G_SOURCE_REMOVE;
}

static void perform_seek(AppState *state, gdouble fraction) {
    if (state->local_active) {
        if (state->local_length > 0.0 && state->local_frame_count > 0 && state->local_in) {
            gint target_frame = (gint)(fraction * state->local_frame_count);
            if (target_frame < 0) target_frame = 0;
            gchar *command = g_strdup_printf("JUMP 1 %d\n", target_frame);
            local_player_send(state, command);
            g_free(command);
            state->local_position = fraction * state->local_length;
            local_player_update_position_ui(state);
        }
        return;
    }
    if (!state->mpris_proxy) return;
    
    GVariant *metadata = g_dbus_proxy_get_cached_property(state->mpris_proxy, "Metadata");
    if (!metadata) return;
    
    gint64 length = 0;
    const gchar *track_id = NULL;
    GVariantIter iter;
    gchar *key;
    GVariant *val;

    g_variant_iter_init(&iter, metadata);
    while (g_variant_iter_loop(&iter, "{sv}", &key, &val)) {
        if (g_strcmp0(key, "mpris:length") == 0) {
            length = get_variant_as_int64(val);
        } else if (g_strcmp0(key, "mpris:trackid") == 0) {
            track_id = g_variant_get_string(val, NULL);
        }
    }

    if (length > 0 && track_id) {
        gint64 target_position = (gint64)(fraction * length);
        g_dbus_proxy_call(state->mpris_proxy, "SetPosition",
            g_variant_new("(ox)", track_id, target_position),
            G_DBUS_CALL_FLAGS_NONE, -1, NULL, NULL, NULL);
        g_print("Seeking to %.1f%% (position: %ld µs)\n", fraction * 100, target_position);
    }
    g_variant_unref(metadata);
}

static void on_change_value(GtkRange *range, GtkScrollType scroll, gdouble value, gpointer user_data) {
    AppState *state = (AppState *)user_data;
    state->is_seeking = TRUE;
    
    if (state->local_active && state->local_length > 0.0) {
        gint64 target_pos = (gint64)(value * state->local_length);
        gint64 pos_seconds = target_pos;
        gint64 len_seconds = (gint64)state->local_length;
        gint64 rem_seconds = len_seconds - pos_seconds;
        char time_str[32];
        if (rem_seconds >= 0) {
            snprintf(time_str, sizeof(time_str), "-%ld:%02ld",
                     (long)(rem_seconds / 60), (long)(rem_seconds % 60));
        } else {
            snprintf(time_str, sizeof(time_str), "%ld:%02ld",
                     (long)(pos_seconds / 60), (long)(pos_seconds % 60));
        }
        gtk_label_set_text(GTK_LABEL(state->time_remaining), time_str);
        return;
    }

    if (state->mpris_proxy) {
        GVariant *metadata = g_dbus_proxy_get_cached_property(state->mpris_proxy, "Metadata");
        if (metadata) {
            gint64 length = 0;
            GVariantIter iter;
            gchar *key;
            GVariant *val;
            
            g_variant_iter_init(&iter, metadata);
            while (g_variant_iter_loop(&iter, "{sv}", &key, &val)) {
                if (g_strcmp0(key, "mpris:length") == 0) {
                    length = get_variant_as_int64(val);
                    break;
                }
            }
            g_variant_unref(metadata);

            if (length > 0) {
                gint64 target_pos = (gint64)(value * length);
                gint64 pos_seconds = target_pos / 1000000;
                gint64 len_seconds = length / 1000000;
                gint64 rem_seconds = len_seconds - pos_seconds;
                
                char time_str[32];
                if (rem_seconds >= 0) {
                    snprintf(time_str, sizeof(time_str), "-%ld:%02ld", 
                            rem_seconds / 60, rem_seconds % 60);
                } else {
                    snprintf(time_str, sizeof(time_str), "%ld:%02ld", 
                            pos_seconds / 60, pos_seconds % 60);
                }
                gtk_label_set_text(GTK_LABEL(state->time_remaining), time_str);
            }
        }
    }
}

static gboolean on_button_release_event(GtkWidget *widget, GdkEvent *event, gpointer user_data) {
    AppState *state = (AppState *)user_data;
    
    if (gdk_event_get_event_type(event) != GDK_BUTTON_RELEASE) {
        return FALSE;
    }
    
    gdouble value = gtk_range_get_value(GTK_RANGE(state->progress_bar));
    g_print("Button released - seeking to %.1f%%\n", value * 100);
    perform_seek(state, value);
    g_timeout_add(500, clear_seeking_flag, state);
    
    return FALSE;
}

static void on_position_received(GObject *source_object, GAsyncResult *res, gpointer user_data) {
    AppState *state = (AppState *)user_data;
    GError *error = NULL;
    
    GVariant *position_container = g_dbus_proxy_call_finish(G_DBUS_PROXY(source_object), res, &error);
    if (error) {
        g_error_free(error);
        return;
    }
    
    GVariant *position_val_wrapped;
    g_variant_get(position_container, "(v)", &position_val_wrapped);
    gint64 position = get_variant_as_int64(position_val_wrapped);
    g_variant_unref(position_val_wrapped);
    g_variant_unref(position_container);
    
    gint64 length = 0;
    GVariant *metadata_var = g_dbus_proxy_get_cached_property(state->mpris_proxy, "Metadata");
    
    if (metadata_var) {
        GVariantIter iter;
        gchar *key;
        GVariant *val;
        g_variant_iter_init(&iter, metadata_var);
        while (g_variant_iter_loop(&iter, "{sv}", &key, &val)) {
            if (g_strcmp0(key, "mpris:length") == 0) {
                length = get_variant_as_int64(val);
                break;
            }
        }
        g_variant_unref(metadata_var);
    }

    char time_str[32];
    char immersive_time_str[64];
    double fraction = 0.0;
    gint64 pos_seconds = position / 1000000;

    if (length > 0) {
        gint64 len_seconds = length / 1000000;
        gint64 rem_seconds = len_seconds - pos_seconds;
        if (rem_seconds < 0) rem_seconds = 0;
        int mins = rem_seconds / 60;
        int secs = rem_seconds % 60;
        snprintf(time_str, sizeof(time_str), "-%d:%02d", mins, secs);
        snprintf(immersive_time_str, sizeof(immersive_time_str), "%ld:%02ld / %ld:%02ld",
                 (long)(pos_seconds / 60), (long)(pos_seconds % 60),
                 (long)(len_seconds / 60), (long)(len_seconds % 60));
        fraction = (double)position / (double)length;
    } else {
        int mins = pos_seconds / 60;
        int secs = pos_seconds % 60;
        snprintf(time_str, sizeof(time_str), "%d:%02d", mins, secs);
        snprintf(immersive_time_str, sizeof(immersive_time_str), "%d:%02d", mins, secs);
        fraction = 0.0;
    }

    if (fraction > 1.0) fraction = 1.0;
    if (fraction < 0.0) fraction = 0.0;

    gtk_label_set_text(GTK_LABEL(state->time_remaining), time_str);
    g_signal_handlers_block_by_func(state->progress_bar, on_change_value, state);
    gtk_range_set_value(GTK_RANGE(state->progress_bar), fraction);
    g_signal_handlers_unblock_by_func(state->progress_bar, on_change_value, state);

    if (state->immersive_progress) {
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(state->immersive_progress), fraction);
    }
    if (state->immersive_time) {
        gtk_label_set_text(GTK_LABEL(state->immersive_time), immersive_time_str);
    }
    
            if (state->vertical_display) {
        vertical_display_update_position(state->vertical_display, position, length);
    }
}

static void update_position(AppState *state) {
    if (state->is_seeking) return;
    if (state->local_active) {
        local_player_update_position_ui(state);
        return;
    }
    if (!state->mpris_proxy) return;
    
    g_dbus_proxy_call(state->mpris_proxy,
        "org.freedesktop.DBus.Properties.Get",
        g_variant_new("(ss)", "org.mpris.MediaPlayer2.Player", "Position"),
        G_DBUS_CALL_FLAGS_NONE, -1, NULL, on_position_received, state);

}

static gint notification_retry_count = 0;
#define MAX_NOTIFICATION_RETRIES 5

static gboolean show_pending_notification(gpointer user_data) {
    AppState *state = (AppState *)user_data;
    gboolean has_title = state->pending_title && strlen(state->pending_title) > 0;
    gboolean has_artist = state->pending_artist && strlen(state->pending_artist) > 0;

    if (!has_title || !has_artist) {
        notification_retry_count++;
        if (notification_retry_count < MAX_NOTIFICATION_RETRIES) {
            state->notification_timer = g_timeout_add(200, show_pending_notification, state);
            return G_SOURCE_REMOVE;
        }
        g_print("Notification skipped - metadata incomplete\n");
    } else {
        notification_show(state->notification, state->pending_title,
                          state->pending_artist, state->pending_art_url, "Now Playing");
    }

    g_free(state->pending_title);
    g_free(state->pending_artist);
    g_free(state->pending_art_url);
    state->pending_title = NULL;
    state->pending_artist = NULL;
    state->pending_art_url = NULL;
    state->notification_timer = 0;
    notification_retry_count = 0;
    
    
    return G_SOURCE_REMOVE;
}

static void update_metadata(AppState *state) {
    if (!state->mpris_proxy) return;
    GVariant *metadata = g_dbus_proxy_get_cached_property(state->mpris_proxy, "Metadata");
    if (!metadata) return;

    GVariantIter iter;
    GVariant *value;
    gchar *key;
    gchar *title = NULL;
    gchar *artist = NULL;
    gchar *art_url = NULL;
    gchar *track_id = NULL;

    g_variant_iter_init(&iter, metadata);
    while (g_variant_iter_loop(&iter, "{sv}", &key, &value)) {
        if (g_strcmp0(key, "xesam:title") == 0) {
            g_free(title);
            title = g_strdup(g_variant_get_string(value, NULL));
        }
        else if (g_strcmp0(key, "xesam:artist") == 0) {
            if (g_variant_is_of_type(value, G_VARIANT_TYPE_STRING_ARRAY)) {
                gsize length;
                const gchar **artists = g_variant_get_strv(value, &length);
                if (length > 0) {
                    g_free(artist);
                    artist = g_strdup(artists[0]);
                }
                g_free(artists);
            }
        }
        else if (g_strcmp0(key, "mpris:artUrl") == 0) {
            g_free(art_url);
            art_url = g_strdup(g_variant_get_string(value, NULL));
        }
        else if (g_strcmp0(key, "mpris:trackid") == 0) {
            g_free(track_id);
            track_id = g_strdup(g_variant_get_string(value, NULL));
        }
    }
    
    gboolean track_changed = FALSE;
    if (track_id && state->last_track_id) {
        track_changed = (g_strcmp0(track_id, state->last_track_id) != 0);
    } else if (track_id && !state->last_track_id) {
        track_changed = TRUE;
    }
    
    if (track_id) {
        g_free(state->last_track_id);
        state->last_track_id = g_strdup(track_id);
    }
    
    if (state->layout->notifications_enabled && state->layout->now_playing_enabled && 
        state->notification && track_changed) {
        if (state->notification_timer > 0) {
            g_source_remove(state->notification_timer);
            state->notification_timer = 0;
        }
        notification_retry_count = 0;
        g_free(state->pending_title);
        g_free(state->pending_artist);
        g_free(state->pending_art_url);
        state->pending_title = g_strdup(title);
        state->pending_artist = g_strdup(artist);
        state->pending_art_url = g_strdup(art_url);
        if (state->notification->album_cover) {
            clear_album_art_container(state->notification->album_cover);
            load_album_art_to_container(art_url, state->notification->album_cover, 70);
        }
        state->notification_timer = g_timeout_add(300, show_pending_notification, state);
    }
    
    if (title && strlen(title) > 0) {
        gtk_label_set_text(GTK_LABEL(state->track_title), title);
    } else {
        gtk_label_set_text(GTK_LABEL(state->track_title), "No Track Playing");
    }
    
    if (artist && strlen(artist) > 0) {
        gtk_label_set_text(GTK_LABEL(state->artist_label), artist);
    } else {
        gtk_label_set_text(GTK_LABEL(state->artist_label), "Unknown Artist");
    }
    
    // CRITICAL: Clear old album art before loading new to prevent memory leak
    clear_album_art_container(state->album_cover);
    load_album_art_to_container(art_url, state->album_cover, 120);
    
    if (state->current_player) {
        GError *error = NULL;
        GDBusProxy *player_proxy = g_dbus_proxy_new_for_bus_sync(
            G_BUS_TYPE_SESSION, G_DBUS_PROXY_FLAGS_NONE, NULL,
            state->current_player, "/org/mpris/MediaPlayer2",
            "org.mpris.MediaPlayer2", NULL, &error);

        if (player_proxy && !error) {
            GVariant *identity = g_dbus_proxy_get_cached_property(player_proxy, "Identity");
            if (identity) {
                gtk_label_set_text(GTK_LABEL(state->source_label), 
                                   g_variant_get_string(identity, NULL));
                g_variant_unref(identity);
            }
            g_object_unref(player_proxy);
        } else if (error) {
            g_error_free(error);
        }
    }
    
        if (state->vertical_display && title && artist) {
        vertical_display_update_track(state->vertical_display, title, artist);
    }
    

    immersive_view_update_metadata(state, title, artist, art_url,
                             gtk_label_get_text(GTK_LABEL(state->source_label)));
    if (track_changed && state->is_immersive_view) {
        immersive_view_refresh_queue(state);
    }

    g_free(title);
    g_free(artist);
    g_free(art_url);
    g_free(track_id);
    g_variant_unref(metadata);
    update_position(state);
    
}

static void set_playing_ui(AppState *state, gboolean playing) {
    gboolean was_playing = state->is_playing;
    state->is_playing = playing;

    gchar *icon_path = get_icon_path(state->is_playing ? "pause.svg" : "play.svg");
    gtk_image_set_from_file(GTK_IMAGE(state->play_icon), icon_path);
    free_path(icon_path);

    if (state->vertical_display && was_playing != state->is_playing) {
        vertical_display_set_paused(state->vertical_display, !state->is_playing);
    }
}

static void update_playback_status(AppState *state) {
    if (!state->mpris_proxy) return;
    GVariant *status_var = g_dbus_proxy_get_cached_property(state->mpris_proxy, "PlaybackStatus");
    if (status_var) {
        const gchar *status = g_variant_get_string(status_var, NULL);
        set_playing_ui(state, g_strcmp0(status, "Playing") == 0);
        g_variant_unref(status_var);
    }
}

static void on_properties_changed(GDBusProxy *proxy, GVariant *changed_properties,
                                  GStrv invalidated_properties, gpointer user_data) {
    AppState *state = (AppState *)user_data;
    update_metadata(state);
    update_playback_status(state);
}

// Callback when player name appears/disappears on D-Bus
static void on_player_name_changed(GDBusConnection *connection,
                                    const gchar *sender_name,
                                    const gchar *object_path,
                                    const gchar *interface_name,
                                    const gchar *signal_name,
                                    GVariant *parameters,
                                    gpointer user_data) {
    AppState *state = (AppState *)user_data;
    
    const gchar *name;
    const gchar *old_owner;
    const gchar *new_owner;
    g_variant_get(parameters, "(&s&s&s)", &name, &old_owner, &new_owner);
    
    // Check if this is our current player
    if (state->current_player && g_strcmp0(name, state->current_player) == 0) {
        if (strlen(new_owner) == 0) {
            // Our player disappeared!
            g_print("⚠ Player disappeared: %s\n", state->current_player);
            mpd_filter_deactivate(state);
            
            if (state->mpris_proxy) {
                g_object_unref(state->mpris_proxy);
                state->mpris_proxy = NULL;
            }
            g_free(state->current_player);
            state->current_player = NULL;
            
            // Clear UI
            gtk_label_set_text(GTK_LABEL(state->track_title), "No Player");
            gtk_label_set_text(GTK_LABEL(state->artist_label), "Waiting for music...");
            gtk_label_set_text(GTK_LABEL(state->source_label), "");
            clear_album_art_container(state->album_cover);
            immersive_view_update_metadata(state, NULL, NULL, NULL, "");
            immersive_view_refresh_queue(state);
            
            // Try to reconnect after 2 seconds
            if (state->reconnect_timer > 0) {
                g_source_remove(state->reconnect_timer);
            }
            state->reconnect_timer = g_timeout_add_seconds(2, (GSourceFunc)find_active_player, state);
        }
    } else if (!state->current_player && g_str_has_prefix(name, "org.mpris.MediaPlayer2.")) {
        // A new player appeared and we're not connected to anything
        if (strlen(new_owner) > 0) {
            g_print("✓ New player detected: %s\n", name);
            find_active_player(state);
        }
    }
}

static void connect_to_player(AppState *state, const gchar *bus_name) {
    mpd_filter_deactivate(state);
    if (state->local_active) local_player_deactivate(state);
    if (state->mpris_proxy) g_object_unref(state->mpris_proxy);
    g_free(state->current_player);
    state->current_player = g_strdup(bus_name);

    GError *error = NULL;
    state->mpris_proxy = g_dbus_proxy_new_for_bus_sync(
        G_BUS_TYPE_SESSION, G_DBUS_PROXY_FLAGS_NONE, NULL, bus_name,
        "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player", NULL, &error);

    if (error) {
        g_printerr("Failed to connect: %s\n", error->message);
        g_error_free(error);
        return;
    }

    g_signal_connect(state->mpris_proxy, "g-properties-changed",
                     G_CALLBACK(on_properties_changed), state);
    update_metadata(state);
    if (state->is_immersive_view) immersive_view_refresh_queue(state);
    
    if (state->volume) {
        state->volume->mpris_proxy = state->mpris_proxy;
    }
    
    g_print("Connected to player: %s\n", bus_name);
}

static void find_active_player(AppState *state) {
    GError *error = NULL;
    GDBusProxy *dbus_proxy = g_dbus_proxy_new_for_bus_sync(
        G_BUS_TYPE_SESSION, G_DBUS_PROXY_FLAGS_NONE, NULL,
        "org.freedesktop.DBus", "/org/freedesktop/DBus",
        "org.freedesktop.DBus", NULL, &error);

    if (error) {
        g_error_free(error);
        return;
    }

    GVariant *result = g_dbus_proxy_call_sync(dbus_proxy, "ListNames", NULL,
                                              G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);
    if (error) {
        g_error_free(error);
        g_object_unref(dbus_proxy);
        return;
    }

    // Get list of all available MPRIS players
    GVariantIter *iter;
    g_variant_get(result, "(as)", &iter);
    
    // Build array of available players
    GPtrArray *available_players = g_ptr_array_new_with_free_func(g_free);
    const gchar *name;
    while (g_variant_iter_loop(iter, "&s", &name)) {
        if (g_str_has_prefix(name, "org.mpris.MediaPlayer2.")) {
            // Extract player name (e.g., "spotify" from "org.mpris.MediaPlayer2.spotify")
            const gchar *player_name = name + strlen("org.mpris.MediaPlayer2.");
            g_ptr_array_add(available_players, g_strdup(name));  // Store full bus name
        }
    }
    g_variant_iter_free(iter);
    g_variant_unref(result);
    
    if (available_players->len == 0) {
        g_ptr_array_free(available_players, TRUE);
        g_object_unref(dbus_proxy);
        g_print("No MPRIS players found\n");
        local_player_start(state);
        return;
    }
    
    const gchar *selected_player = NULL;
    
    // If we have preferences, search in order
    if (state->layout->player_preference && state->layout->player_preference_count > 0) {
        g_print("Searching for preferred players...\n");
        
        for (gint i = 0; i < state->layout->player_preference_count; i++) {
            const gchar *pref = state->layout->player_preference[i];
            g_print("  Looking for: %s\n", pref);
            
            // Check each available player
            for (guint j = 0; j < available_players->len; j++) {
                const gchar *bus_name = g_ptr_array_index(available_players, j);
                const gchar *player_name = bus_name + strlen("org.mpris.MediaPlayer2.");
                
                // Match preference (case-insensitive, partial match)
                if (g_ascii_strcasecmp(player_name, pref) == 0 ||
                    g_str_has_prefix(player_name, pref)) {
                    selected_player = bus_name;
                    g_print("✓ Found preferred player: %s (%s)\n", pref, bus_name);
                    break;
                }
            }
            
            if (selected_player) break;  // Found a match, stop searching
        }
        
        if (!selected_player) {
            g_print("⚠ No preferred players found, skipping connection\n");
        }
    } else {
        // No preference - connect to first available player (old behavior)
        selected_player = g_ptr_array_index(available_players, 0);
        g_print("No player preference set, connecting to: %s\n", selected_player);
    }
    
    if (selected_player) {
        connect_to_player(state, selected_player);
    } else {
        local_player_start(state);
    }
    
    g_ptr_array_free(available_players, TRUE);
    g_object_unref(dbus_proxy);
}

static void on_play_clicked(GtkButton *button, gpointer user_data) {
    AppState *state = (AppState *)user_data;
    if (state->local_active) {
        local_player_toggle(state);
        return;
    }
    if (!state->mpris_proxy) {
        find_active_player(state);
        if (state->local_active) local_player_toggle(state);
        return;
    }
    g_dbus_proxy_call(state->mpris_proxy, "PlayPause", NULL,
                      G_DBUS_CALL_FLAGS_NONE, -1, NULL, NULL, NULL);
}

static void on_next_clicked(GtkButton *button, gpointer user_data) {
    AppState *state = (AppState *)user_data;
    if (state->local_active) {
        if (state->vertical_display) {
            vertical_display_notify_skip(state->vertical_display);
        }
        local_player_next(state);
        return;
    }
    if (!state->mpris_proxy) return;
    
    // Notify vertical display about skip
    if (state->vertical_display) {
        vertical_display_notify_skip(state->vertical_display);
    }
    // MPD directly; mpd-mpris Next blocks while extracting embedded cover art
    if (state->current_player && strstr(state->current_player, "mpd")) {
        if (state->play_results_only && state->filtered_positions && state->filtered_positions->len > 0) {
            gint target = filtered_step(state, state->queue_current_pos, 1);
            if (target >= 0 && mpd_play_pos(target)) {
                state->queue_current_pos = target;
                state->mpd_filter_hold_until = g_get_monotonic_time() + 1000000;
                immersive_view_sync_current(state);
                g_timeout_add(600, immersive_queue_refresh_timeout, state);
                return;
            }
        }
        if (mpd_send_simple_command("next\n")) return;
    }
    
    g_dbus_proxy_call(state->mpris_proxy, "Next", NULL,
                      G_DBUS_CALL_FLAGS_NONE, -1, NULL, NULL, NULL);
}

static void on_prev_clicked(GtkButton *button, gpointer user_data) {
    AppState *state = (AppState *)user_data;
    if (state->local_active) {
        if (state->vertical_display) {
            vertical_display_notify_skip(state->vertical_display);
        }
        local_player_prev(state);
        return;
    }
    if (!state->mpris_proxy) return;
    
    // Notify vertical display about skip
    if (state->vertical_display) {
        vertical_display_notify_skip(state->vertical_display);
    }
    // MPD directly; mpd-mpris Previous blocks while extracting embedded cover art
    if (state->current_player && strstr(state->current_player, "mpd")) {
        if (state->play_results_only && state->filtered_positions && state->filtered_positions->len > 0) {
            gint target = filtered_step(state, state->queue_current_pos, -1);
            if (target >= 0 && mpd_play_pos(target)) {
                state->queue_current_pos = target;
                state->mpd_filter_hold_until = g_get_monotonic_time() + 1000000;
                immersive_view_sync_current(state);
                g_timeout_add(600, immersive_queue_refresh_timeout, state);
                return;
            }
        }
        if (mpd_send_simple_command("previous\n")) return;
    }
    
    g_dbus_proxy_call(state->mpris_proxy, "Previous", NULL,
                      G_DBUS_CALL_FLAGS_NONE, -1, NULL, NULL, NULL);
}

static void set_expanded_state(AppState *state, gboolean expanded) {
    if (!state || state->is_expanded == expanded) return;
    state->is_expanded = expanded;

    if (!expanded && state->volume && state->volume->is_showing) {
        volume_hide(state->volume);
    }

    const gchar *icon_name = layout_get_expand_icon(state->layout, state->is_expanded);
    gchar *icon_path = get_icon_path(icon_name);
    gtk_image_set_from_file(GTK_IMAGE(state->expand_icon), icon_path);
    free_path(icon_path);
    if (state->ghost_overlay) sync_ghost_button_icons(state);

    if (expanded) {
        if (state->expanded_with_volume)
            gtk_widget_set_visible(state->expanded_with_volume, TRUE);
        set_capture_mode(state, TRUE);
    }
    gtk_revealer_set_reveal_child(GTK_REVEALER(state->revealer), expanded);
    if (expanded) {
        marquee_reset(state->title_marquee);
        if (state->title_marquee) marquee_start(state->title_marquee);
        if (state->idle_timer > 0) {
            g_source_remove(state->idle_timer);
            state->idle_timer = 0;
        }
    } else {
        if (state->title_marquee) marquee_stop(state->title_marquee);
        if (state->is_visible && !state->is_immersive_view && !state->layout->is_vertical && state->visualizer &&
            state->layout->visualizer_enabled && state->layout->visualizer_idle_timeout > 0) {
            state->idle_timer = g_timeout_add_seconds(state->layout->visualizer_idle_timeout,
                                                       enter_idle_mode, state);
        }
    }
    reset_auto_hide_timer(state);
}

static void on_backdrop_pressed(GtkGestureClick *gesture, int n_press, double x, double y, gpointer user_data) {
    (void)gesture; (void)n_press; (void)x; (void)y;
    AppState *state = (AppState *)user_data;
    if (state->is_settings_open) {
        settings_view_set_open(state, FALSE);
        return;
    }
    if (state->is_immersive_view) immersive_view_set_open(state, FALSE);
    if (state->is_expanded) set_expanded_state(state, FALSE);
}

static void on_expand_clicked(GtkButton *button, gpointer user_data) {
    AppState *state = (AppState *)user_data;

    if (state->is_settings_open) {
        settings_view_set_open(state, FALSE);
        return;
    }
    if (state->is_immersive_view) {
        immersive_view_set_open(state, FALSE);
        return;
    }
    
    // SAFETY: Don't process if already transitioning
    if (state->morph_timer > 0) {
        g_print("⸻ Expand blocked - morph animation in progress\n");
        return;
    }
    
    // Exit idle mode first if active (mouse click path)
    if (state->is_idle_mode) {
        exit_idle_mode(state);
        // Don't toggle expansion while exiting idle mode
        return;
    }
    
    set_expanded_state(state, !state->is_expanded);
}

static void on_album_double_click(GtkGestureClick *gesture,
                                   int n_press,
                                   double x, double y,
                                   gpointer user_data) {
    AppState *state = (AppState *)user_data;
    
    if (n_press == 2 && state->volume) {
        if (state->volume->is_showing) {
            volume_hide(state->volume);
            g_print("Volume control hidden via double-click\n");
        } else {
            volume_show(state->volume);
            reset_auto_hide_timer(state);
            g_print("Volume control activated via double-click\n");
        }
    }
}

static gboolean enable_smooth_transitions(gpointer user_data) {
    GtkWidget *window_revealer = GTK_WIDGET(user_data);
    gtk_revealer_set_transition_duration(GTK_REVEALER(window_revealer), 300);
    g_print("Smooth transitions enabled\n");
    return G_SOURCE_REMOVE;
}

static void on_volume_visibility_changed(GObject *revealer, GParamSpec *pspec, gpointer user_data) {
    AppState *state = (AppState *)user_data;
    
    if (!state->layout->is_vertical && state->expanded_with_volume) {
        gtk_widget_queue_resize(state->expanded_with_volume);
        gtk_widget_queue_allocate(state->expanded_with_volume);
    }
}

// =============================================================================
// THEME LOADING & SETTINGS PANEL
// =============================================================================

static GtkCssProvider *active_css_provider = NULL;
static gchar *active_theme_name = NULL;

#define SETTINGS_FOOTER_HINT "Changes save automatically · Esc or click outside to close"

static void settings_set_status(AppState *state, const gchar *text);
static void settings_update_theme_cards(AppState *state);

static gint compare_theme_names(gconstpointer a, gconstpointer b) {
    return g_ascii_strcasecmp(*(const gchar * const *)a, *(const gchar * const *)b);
}

static GPtrArray* collect_theme_names(void) {
    GPtrArray *names = g_ptr_array_new_with_free_func(g_free);
    GHashTable *seen = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    GPtrArray *dirs = get_theme_dirs();

    for (guint i = 0; i < dirs->len; i++) {
        GDir *dir = g_dir_open(g_ptr_array_index(dirs, i), 0, NULL);
        if (!dir) continue;
        const gchar *entry;
        while ((entry = g_dir_read_name(dir)) != NULL) {
            if (!g_str_has_suffix(entry, ".css")) continue;
            gchar *name = g_strndup(entry, strlen(entry) - 4);
            if (!g_hash_table_contains(seen, name)) {
                g_hash_table_add(seen, g_strdup(name));
                g_ptr_array_add(names, name);
            } else {
                g_free(name);
            }
        }
        g_dir_close(dir);
    }

    g_hash_table_destroy(seen);
    g_ptr_array_free(dirs, TRUE);
    g_ptr_array_sort(names, compare_theme_names);
    return names;
}

static gboolean compose_theme_css(const gchar *theme_name, gchar **out_css) {
    if (!theme_name || !out_css) return FALSE;
    gchar *theme_path = get_theme_path(theme_name);
    gchar *layout_path = get_layout_css_path();
    if (!theme_path || !layout_path) {
        g_free(theme_path);
        g_free(layout_path);
        return FALSE;
    }

    gchar *theme_css = NULL;
    gchar *layout_css = NULL;
    gboolean ok = g_file_get_contents(theme_path, &theme_css, NULL, NULL) &&
                  g_file_get_contents(layout_path, &layout_css, NULL, NULL);
    if (ok) {
        *out_css = g_strconcat(theme_css, "\n", layout_css, NULL);
    }
    g_free(theme_css);
    g_free(layout_css);
    g_free(theme_path);
    g_free(layout_path);
    return ok;
}

static gchar* get_configured_theme(void) {
    gchar *dir = g_build_filename(g_get_user_config_dir(), "oryn", NULL);
    gchar *path = g_build_filename(dir, "config.conf", NULL);
    GKeyFile *keyfile = g_key_file_new();
    gchar *theme = NULL;
    if (g_key_file_load_from_file(keyfile, path, G_KEY_FILE_NONE, NULL)) {
        theme = g_key_file_get_string(keyfile, "General", "theme", NULL);
        if (theme) {
            gchar *trimmed = g_strstrip(theme);
            if (trimmed != theme) memmove(theme, trimmed, strlen(trimmed) + 1);
            if (!theme[0]) { g_free(theme); theme = NULL; }
        }
    }
    g_key_file_free(keyfile);
    g_free(path);
    g_free(dir);
    return theme;
}

static gchar* detect_theme_name(const gchar *css) {
    if (!css) return NULL;
    GPtrArray *names = collect_theme_names();
    gchar *found = NULL;
    for (guint i = 0; i < names->len; i++) {
        const gchar *name = g_ptr_array_index(names, i);
        gchar *path = get_theme_path(name);
        gchar *theme_css = NULL;
        if (path && g_file_get_contents(path, &theme_css, NULL, NULL) &&
            g_str_has_prefix(css, theme_css)) {
            found = g_strdup(name);
        }
        g_free(theme_css);
        g_free(path);
        if (found) break;
    }
    g_ptr_array_free(names, TRUE);
    return found;
}

static void set_active_theme_name(const gchar *name) {
    g_free(active_theme_name);
    active_theme_name = name && name[0] ? g_strdup(name) : NULL;
}

static void css_provider_set(const gchar *css) {
    if (!css) return;
    GtkCssProvider *provider = gtk_css_provider_new();
    gtk_css_provider_load_from_string(provider, css);
    GdkDisplay *display = gdk_display_get_default();
    gtk_style_context_add_provider_for_display(display, GTK_STYLE_PROVIDER(provider),
                                               GTK_STYLE_PROVIDER_PRIORITY_USER);
    if (active_css_provider) {
        gtk_style_context_remove_provider_for_display(display,
            GTK_STYLE_PROVIDER(active_css_provider));
        g_object_unref(active_css_provider);
    }
    active_css_provider = provider;
}

static void write_user_style(const gchar *css) {
    if (!css) return;
    gchar *dir = g_build_filename(g_get_user_data_dir(), "oryn", NULL);
    g_mkdir_with_parents(dir, 0755);
    gchar *path = g_build_filename(dir, "style.css", NULL);
    g_file_set_contents(path, css, -1, NULL);
    g_free(path);
    g_free(dir);
}

static void settings_apply_theme(AppState *state, const gchar *name) {
    gchar *css = NULL;
    if (!compose_theme_css(name, &css)) {
        settings_set_status(state, "Theme file not found");
        return;
    }

    css_provider_set(css);
    write_user_style(css);
    g_free(css);
    set_active_theme_name(name);
    layout_set_config_value("General", "theme", name);
    settings_update_theme_cards(state);
    settings_set_status(state, "Theme applied");
}

static gboolean parse_css_color_var(const gchar *css, const gchar *var, GdkRGBA *out) {
    if (!css || !var || !out) return FALSE;
    const gchar *p = strstr(css, var);
    if (!p) return FALSE;
    p += strlen(var);
    while (*p == ' ' || *p == '\t') p++;
    if (*p != ':') return FALSE;
    p++;
    while (*p == ' ' || *p == '\t') p++;
    const gchar *end = p;
    while (*end && *end != ';' && *end != '\n' && *end != '\r') end++;
    gchar *value = g_strndup(p, (gsize)(end - p));
    gchar *trimmed = g_strstrip(value);
    gboolean ok = gdk_rgba_parse(out, trimmed);
    g_free(value);
    return ok;
}

static void load_css(void) {
    gchar *css = NULL;
    gchar *configured = get_configured_theme();
    if (configured && compose_theme_css(configured, &css)) {
        set_active_theme_name(configured);
    } else {
        gchar *css_path = get_style_path();
        if (g_file_get_contents(css_path, &css, NULL, NULL)) {
            gchar *detected = detect_theme_name(css);
            set_active_theme_name(detected);
            g_free(detected);
        } else {
            g_warning("Failed to load CSS from %s", css_path);
        }
        free_path(css_path);
    }
    g_free(configured);

    if (css) {
        css_provider_set(css);
        g_free(css);
    }
}

typedef struct {
    GdkRGBA bg;
    GdkRGBA play;
    GdkRGBA expand;
} ThemeSwatch;

typedef enum {
    SETTING_NONE = 0,
    SETTING_AUTO_HIDE,
    SETTING_MARGIN,
    SETTING_EXCLUSIVE_ZONE,
    SETTING_LAYER,
    SETTING_EDGE,
    SETTING_VIS_ENABLED,
    SETTING_VIS_IDLE,
    SETTING_VERT_ENABLED,
    SETTING_VERT_IDLE,
    SETTING_NOTIFY_ENABLED,
    SETTING_NOW_PLAYING,
    SETTING_PLAYER_PREF,
    SETTING_LOCAL_CMD,
    SETTING_LOCAL_DIR,
    SETTING_KEY_VIS,
    SETTING_KEY_EXPAND
} SettingKind;

typedef struct {
    AppState *state;
    SettingKind kind;
    const gchar *section;
    const gchar *key;
} SettingBinding;

static void settings_set_status(AppState *state, const gchar *text) {
    if (!state || !state->settings_status_label) return;
    gtk_label_set_text(GTK_LABEL(state->settings_status_label), text ? text : "");
    gtk_widget_add_css_class(state->settings_status_label, "saved");
}

static void settings_update_theme_cards(AppState *state) {
    if (!state || !state->settings_theme_flow) return;
    for (gint i = 0;; i++) {
        GtkFlowBoxChild *fc = gtk_flow_box_get_child_at_index(
            GTK_FLOW_BOX(state->settings_theme_flow), i);
        if (!fc) break;
        GtkWidget *btn = gtk_flow_box_child_get_child(fc);
        const gchar *name = btn ? g_object_get_data(G_OBJECT(btn), "theme-name") : NULL;
        if (name && g_strcmp0(name, active_theme_name) == 0)
            gtk_widget_add_css_class(btn, "active");
        else if (btn)
            gtk_widget_remove_css_class(btn, "active");
    }
}

static void settings_restart_local(AppState *state) {
    if (!state) return;
    if (state->mpris_proxy || state->current_player) return;
    if (state->local_active) local_player_deactivate(state);
    if (state->layout->local_music_command && state->layout->local_music_dir)
        local_player_start(state);
}

static void settings_apply_bool(AppState *state, SettingKind kind, gboolean value) {
    switch (kind) {
        case SETTING_AUTO_HIDE:
            state->layout->auto_hide = value;
            if (!value) {
                if (state->auto_hide_timer > 0) {
                    g_source_remove(state->auto_hide_timer);
                    state->auto_hide_timer = 0;
                }
                if (state->auto_hidden) auto_hide_reveal_dock(state);
                else hide_auto_hide_sensor(state);
            } else {
                reset_auto_hide_timer(state);
            }
            break;
        case SETTING_VIS_ENABLED:
            state->layout->visualizer_enabled = value;
            if (!state->layout->is_vertical) {
                if (!value && state->is_idle_mode) exit_idle_mode(state);
                if (!state->is_expanded && !state->is_settings_open) reset_idle_timer(state);
            }
            break;
        case SETTING_VERT_ENABLED:
            state->layout->vertical_display_enabled = value;
            if (state->layout->is_vertical) {
                if (!value && state->is_idle_mode) exit_vertical_idle_mode(state);
                if (!state->is_expanded && !state->is_settings_open) reset_idle_timer(state);
            }
            break;
        case SETTING_NOTIFY_ENABLED:
            state->layout->notifications_enabled = value;
            break;
        case SETTING_NOW_PLAYING:
            state->layout->now_playing_enabled = value;
            break;
        default:
            break;
    }
}

static void settings_apply_int(AppState *state, SettingKind kind, gint value) {
    if (value < 0 && kind != SETTING_EXCLUSIVE_ZONE) value = 0;
    switch (kind) {
        case SETTING_MARGIN:
            state->layout->margin = value;
            if (state->capture_active && state->window_revealer) {
                GtkWidget *content = state->window_revealer;
                gtk_widget_set_margin_start(content, state->layout->edge == EDGE_LEFT ? value : 0);
                gtk_widget_set_margin_end(content, state->layout->edge == EDGE_RIGHT ? value : 0);
                gtk_widget_set_margin_top(content, state->layout->edge == EDGE_TOP ? value : 0);
                gtk_widget_set_margin_bottom(content, state->layout->edge == EDGE_BOTTOM ? value : 0);
            } else {
                layout_setup_window_anchors(GTK_WINDOW(state->window), state->layout);
            }
            gtk_widget_queue_resize(state->window);
            break;
        case SETTING_EXCLUSIVE_ZONE:
            state->layout->exclusive_zone = value;
            if (!state->capture_active)
                gtk_layer_set_exclusive_zone(GTK_WINDOW(state->window), value);
            break;
        case SETTING_VIS_IDLE:
            state->layout->visualizer_idle_timeout = value;
            if (!state->layout->is_vertical) {
                if (state->is_idle_mode && value == 0) exit_idle_mode(state);
                if (!state->is_expanded && !state->is_settings_open) reset_idle_timer(state);
            }
            break;
        case SETTING_VERT_IDLE:
            state->layout->vertical_display_scroll_interval = value;
            if (state->layout->is_vertical) {
                if (state->is_idle_mode && value == 0) exit_vertical_idle_mode(state);
                if (!state->is_expanded && !state->is_settings_open) reset_idle_timer(state);
            }
            break;
        default:
            break;
    }
}

static void settings_apply_entry(AppState *state, SettingKind kind, const gchar *value) {
    switch (kind) {
        case SETTING_PLAYER_PREF: {
            if (state->layout->player_preference) {
                g_strfreev(state->layout->player_preference);
                state->layout->player_preference = NULL;
            }
            state->layout->player_preference_count = 0;
            if (value[0]) {
                gchar **raw = g_strsplit(value, ",", -1);
                gint valid = 0;
                for (gint i = 0; raw[i]; i++) {
                    gchar *part = g_strstrip(g_strdup(raw[i]));
                    if (part[0]) valid++;
                    g_free(part);
                }
                if (valid > 0) {
                    gchar **prefs = g_new0(gchar *, valid + 1);
                    gint idx = 0;
                    for (gint i = 0; raw[i]; i++) {
                        gchar *part = g_strstrip(g_strdup(raw[i]));
                        if (part[0]) prefs[idx++] = part;
                        else g_free(part);
                    }
                    state->layout->player_preference = prefs;
                    state->layout->player_preference_count = valid;
                }
                g_strfreev(raw);
            }
            break;
        }
        case SETTING_LOCAL_CMD:
            g_free(state->layout->local_music_command);
            state->layout->local_music_command = value[0] ? g_strdup(value) : NULL;
            settings_restart_local(state);
            break;
        case SETTING_LOCAL_DIR:
            g_free(state->layout->local_music_dir);
            if (value[0]) {
                if (g_str_has_prefix(value, "~/"))
                    state->layout->local_music_dir =
                        g_build_filename(g_get_home_dir(), value + 2, NULL);
                else
                    state->layout->local_music_dir = g_strdup(value);
            } else {
                state->layout->local_music_dir = NULL;
            }
            settings_restart_local(state);
            break;
        case SETTING_KEY_VIS:
            g_free(state->layout->toggle_visibility_bind);
            state->layout->toggle_visibility_bind = g_strdup(value);
            break;
        case SETTING_KEY_EXPAND:
            g_free(state->layout->toggle_expand_bind);
            state->layout->toggle_expand_bind = g_strdup(value);
            break;
        default:
            break;
    }
}

static void settings_bind(GtkWidget *widget, AppState *state, SettingKind kind,
                          const gchar *section, const gchar *key) {
    SettingBinding *binding = g_new0(SettingBinding, 1);
    binding->state = state;
    binding->kind = kind;
    binding->section = section;
    binding->key = key;
    g_object_set_data_full(G_OBJECT(widget), "setting-binding", binding, g_free);
}

static void on_settings_switch_notify(GObject *obj, GParamSpec *pspec, gpointer user_data) {
    (void)pspec;
    (void)user_data;
    SettingBinding *binding = g_object_get_data(obj, "setting-binding");
    if (!binding) return;
    gboolean value = gtk_switch_get_active(GTK_SWITCH(obj));
    AppState *state = binding->state;
    settings_apply_bool(state, binding->kind, value);
    layout_set_config_value(binding->section, binding->key,
        binding->kind == SETTING_AUTO_HIDE ? (value ? "on" : "off") : (value ? "true" : "false"));

    if ((binding->kind == SETTING_VIS_ENABLED && !state->layout->is_vertical) ||
        (binding->kind == SETTING_VERT_ENABLED && state->layout->is_vertical)) {
        refresh_live_layout(state, TRUE);
    }
    settings_set_status(state, "Saved");
}

static void on_settings_spin_changed(GtkSpinButton *spin, gpointer user_data) {
    (void)user_data;
    SettingBinding *binding = g_object_get_data(G_OBJECT(spin), "setting-binding");
    if (!binding) return;
    gint value = gtk_spin_button_get_value_as_int(spin);
    AppState *state = binding->state;
    settings_apply_int(state, binding->kind, value);
    gchar *text = g_strdup_printf("%d", value);
    layout_set_config_value(binding->section, binding->key, text);
    g_free(text);
    settings_set_status(state, "Saved");
}

static void on_settings_dropdown_notify(GObject *obj, GParamSpec *pspec, gpointer user_data) {
    (void)pspec;
    (void)user_data;
    SettingBinding *binding = g_object_get_data(obj, "setting-binding");
    if (!binding) return;
    guint selected = gtk_drop_down_get_selected(GTK_DROP_DOWN(obj));
    AppState *state = binding->state;
    static const gchar *edges[] = {"right", "left", "top", "bottom"};
    static const gchar *layers[] = {"background", "bottom", "top", "overlay"};

    if (binding->kind == SETTING_EDGE) {
        const gchar *value = selected < 4 ? edges[selected] : "right";
        ScreenEdge edge = selected == 0 ? EDGE_RIGHT :
                          selected == 1 ? EDGE_LEFT :
                          selected == 2 ? EDGE_TOP : EDGE_BOTTOM;
        layout_set_config_value(binding->section, binding->key, value);
        if (state->layout->edge != edge) {
            gboolean orientation_changed =
                ((edge == EDGE_LEFT || edge == EDGE_RIGHT) != state->layout->is_vertical);
            state->layout->edge = edge;
            state->layout->is_vertical = (edge == EDGE_LEFT || edge == EDGE_RIGHT);
            refresh_live_layout(state, orientation_changed);
        }
        settings_set_status(state, "Saved");
    } else if (binding->kind == SETTING_LAYER) {
        GtkLayerShellLayer layer = selected == 0 ? GTK_LAYER_SHELL_LAYER_BACKGROUND :
                                   selected == 1 ? GTK_LAYER_SHELL_LAYER_BOTTOM :
                                   selected == 2 ? GTK_LAYER_SHELL_LAYER_TOP :
                                                   GTK_LAYER_SHELL_LAYER_OVERLAY;
        layout_set_config_value(binding->section, binding->key,
            selected < 4 ? layers[selected] : "overlay");
        if (state->layout->layer != layer) {
            state->layout->layer = layer;
            gtk_layer_set_layer(GTK_WINDOW(state->window), layer);
            if (state->auto_hide_sensor)
                gtk_layer_set_layer(GTK_WINDOW(state->auto_hide_sensor), layer);
        }
        settings_set_status(state, "Saved");
    }
}

static gboolean settings_entry_changed(AppState *state, SettingKind kind, const gchar *value) {
    LayoutConfig *cfg = state->layout;
    switch (kind) {
        case SETTING_PLAYER_PREF: {
            gchar *current = (cfg->player_preference && cfg->player_preference_count > 0)
                                 ? g_strjoinv(",", cfg->player_preference)
                                 : g_strdup("");
            gboolean changed = g_strcmp0(current, value) != 0;
            g_free(current);
            return changed;
        }
        case SETTING_LOCAL_CMD:
            return g_strcmp0(cfg->local_music_command ? cfg->local_music_command : "", value) != 0;
        case SETTING_LOCAL_DIR:
            return g_strcmp0(cfg->local_music_dir ? cfg->local_music_dir : "", value) != 0;
        case SETTING_KEY_VIS:
            return g_strcmp0(cfg->toggle_visibility_bind ? cfg->toggle_visibility_bind : "", value) != 0;
        case SETTING_KEY_EXPAND:
            return g_strcmp0(cfg->toggle_expand_bind ? cfg->toggle_expand_bind : "", value) != 0;
        default:
            return FALSE;
    }
}

static void settings_apply_entry_now(GtkWidget *widget) {
    SettingBinding *binding = g_object_get_data(G_OBJECT(widget), "setting-binding");
    if (!binding) return;
    const gchar *raw = gtk_editable_get_text(GTK_EDITABLE(widget));
    gchar *value = g_strstrip(g_strdup(raw ? raw : ""));
    AppState *state = binding->state;
    if (!settings_entry_changed(state, binding->kind, value)) {
        g_free(value);
        return;
    }
    settings_apply_entry(state, binding->kind, value);
    layout_set_config_value(binding->section, binding->key, value);
    settings_set_status(state, "Saved");
    g_free(value);
}

static void on_settings_entry_activate(GtkEntry *entry, gpointer user_data) {
    (void)user_data;
    settings_apply_entry_now(GTK_WIDGET(entry));
}

static void on_settings_entry_leave(GtkEventControllerFocus *controller, gpointer user_data) {
    (void)user_data;
    GtkWidget *widget = gtk_event_controller_get_widget(GTK_EVENT_CONTROLLER(controller));
    if (widget) settings_apply_entry_now(widget);
}

static gchar* theme_display_name(const gchar *theme) {
    gchar **parts = g_strsplit(theme, "-", -1);
    GString *out = g_string_new(NULL);
    for (gint i = 0; parts[i]; i++) {
        if (!parts[i][0]) continue;
        if (out->len > 0) g_string_append_c(out, ' ');
        g_string_append_c(out, g_ascii_toupper(parts[i][0]));
        if (parts[i][1]) g_string_append(out, parts[i] + 1);
    }
    g_strfreev(parts);
    return g_string_free(out, FALSE);
}

static void draw_theme_swatch(GtkDrawingArea *area, cairo_t *cr,
                              int width, int height, gpointer user_data) {
    (void)area;
    ThemeSwatch *sw = (ThemeSwatch *)user_data;
    if (!sw) return;
    double r = MIN(width, height) / 2.0 - 0.5;
    if (r <= 0) return;
    double cx = width / 2.0;
    double cy = height / 2.0;

    cairo_save(cr);
    cairo_arc(cr, cx, cy, r, 0, 6.283185307179586);
    cairo_clip(cr);

    cairo_pattern_t *grad = cairo_pattern_create_linear(0, 0, width, height);
    cairo_pattern_add_color_stop_rgba(grad, 0.0, sw->bg.red, sw->bg.green, sw->bg.blue, 1.0);
    cairo_pattern_add_color_stop_rgba(grad, 0.52, sw->play.red, sw->play.green, sw->play.blue, 1.0);
    cairo_pattern_add_color_stop_rgba(grad, 1.0, sw->expand.red, sw->expand.green, sw->expand.blue, 1.0);
    cairo_set_source(cr, grad);
    cairo_paint(cr);
    cairo_pattern_destroy(grad);

    cairo_pattern_t *gloss = cairo_pattern_create_linear(0, 0, 0, height);
    cairo_pattern_add_color_stop_rgba(gloss, 0.0, 1, 1, 1, 0.3);
    cairo_pattern_add_color_stop_rgba(gloss, 0.55, 1, 1, 1, 0.0);
    cairo_set_source(cr, gloss);
    cairo_paint(cr);
    cairo_pattern_destroy(gloss);
    cairo_restore(cr);

    cairo_arc(cr, cx, cy, r, 0, 6.283185307179586);
    cairo_set_source_rgba(cr, 1, 1, 1, 0.28);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);
}

static void on_theme_card_clicked(GtkButton *button, gpointer user_data) {
    AppState *state = (AppState *)user_data;
    const gchar *name = g_object_get_data(G_OBJECT(button), "theme-name");
    if (name) settings_apply_theme(state, name);
}

static GtkWidget* settings_theme_card_new(AppState *state, const gchar *name) {
    gchar *path = get_theme_path(name);
    gchar *css = NULL;
    if (path) g_file_get_contents(path, &css, NULL, NULL);

    ThemeSwatch *swatch = g_new0(ThemeSwatch, 1);
    if (!css || !parse_css_color_var(css, "--bg-primary", &swatch->bg))
        gdk_rgba_parse(&swatch->bg, "rgba(25, 25, 35, 0.95)");
    if (!css || !parse_css_color_var(css, "--btn-play", &swatch->play))
        gdk_rgba_parse(&swatch->play, "rgba(255, 100, 180, 0.95)");
    if (!css || !parse_css_color_var(css, "--btn-expand", &swatch->expand))
        gdk_rgba_parse(&swatch->expand, "rgba(140, 100, 255, 0.95)");
    g_free(css);
    g_free(path);

    GtkWidget *button = gtk_button_new();
    gtk_widget_add_css_class(button, "theme-card");
    gtk_widget_set_hexpand(button, TRUE);
    g_object_set_data_full(G_OBJECT(button), "theme-name", g_strdup(name), g_free);

    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *sw = gtk_drawing_area_new();
    gtk_widget_set_size_request(sw, 26, 26);
    gtk_widget_set_valign(sw, GTK_ALIGN_CENTER);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(sw), draw_theme_swatch, swatch, NULL);
    g_object_set_data_full(G_OBJECT(sw), "theme-swatch", swatch, g_free);

    gchar *display = theme_display_name(name);
    GtkWidget *label = gtk_label_new(display);
    g_free(display);
    gtk_widget_add_css_class(label, "theme-card-name");
    gtk_label_set_xalign(GTK_LABEL(label), 0.0);
    gtk_label_set_ellipsize(GTK_LABEL(label), PANGO_ELLIPSIZE_END);
    gtk_widget_set_hexpand(label, TRUE);

    gtk_box_append(GTK_BOX(row), sw);
    gtk_box_append(GTK_BOX(row), label);
    gtk_button_set_child(GTK_BUTTON(button), row);
    g_signal_connect(button, "clicked", G_CALLBACK(on_theme_card_clicked), state);
    return button;
}

static GtkWidget* settings_row_new(const gchar *label_text, GtkWidget *control) {
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_add_css_class(row, "settings-row");
    gtk_widget_set_valign(row, GTK_ALIGN_CENTER);

    GtkWidget *label = gtk_label_new(label_text);
    gtk_widget_add_css_class(label, "settings-row-label");
    gtk_label_set_xalign(GTK_LABEL(label), 0.0);
    gtk_widget_set_hexpand(label, TRUE);

    gtk_widget_set_valign(control, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(row), label);
    gtk_box_append(GTK_BOX(row), control);
    return row;
}

static GtkWidget* settings_field_new(const gchar *label_text, GtkWidget *control) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_add_css_class(box, "settings-field");
    GtkWidget *label = gtk_label_new(label_text);
    gtk_widget_add_css_class(label, "settings-row-label");
    gtk_label_set_xalign(GTK_LABEL(label), 0.0);
    gtk_box_append(GTK_BOX(box), label);
    gtk_box_append(GTK_BOX(box), control);
    return box;
}

static GtkWidget* settings_card_new(GtkWidget *content, const gchar *title) {
    GtkWidget *label = gtk_label_new(title);
    gtk_widget_add_css_class(label, "settings-section-label");
    gtk_label_set_xalign(GTK_LABEL(label), 0.0);
    gtk_box_append(GTK_BOX(content), label);

    GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 7);
    gtk_widget_add_css_class(card, "settings-card");
    gtk_box_append(GTK_BOX(content), card);
    return card;
}

static GtkWidget* settings_switch_new(AppState *state, gboolean active, SettingKind kind,
                                      const gchar *section, const gchar *key) {
    GtkWidget *sw = gtk_switch_new();
    gtk_switch_set_active(GTK_SWITCH(sw), active);
    gtk_widget_set_halign(sw, GTK_ALIGN_END);
    settings_bind(sw, state, kind, section, key);
    g_signal_connect(sw, "notify::active", G_CALLBACK(on_settings_switch_notify), NULL);
    return sw;
}

static GtkWidget* settings_spin_new(AppState *state, gint value, gint min, gint max,
                                    SettingKind kind, const gchar *section, const gchar *key) {
    GtkWidget *spin = gtk_spin_button_new_with_range(min, max, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin), value);
    gtk_widget_set_size_request(spin, 88, -1);
    gtk_widget_set_halign(spin, GTK_ALIGN_END);
    settings_bind(spin, state, kind, section, key);
    g_signal_connect(spin, "value-changed", G_CALLBACK(on_settings_spin_changed), NULL);
    return spin;
}

static GtkWidget* settings_entry_new(AppState *state, const gchar *text,
                                     const gchar *placeholder, SettingKind kind,
                                     const gchar *section, const gchar *key) {
    GtkWidget *entry = gtk_entry_new();
    if (text) gtk_editable_set_text(GTK_EDITABLE(entry), text);
    if (placeholder) gtk_entry_set_placeholder_text(GTK_ENTRY(entry), placeholder);
    gtk_widget_set_hexpand(entry, TRUE);
    settings_bind(entry, state, kind, section, key);

    GtkEventController *focus = gtk_event_controller_focus_new();
    g_signal_connect(focus, "leave", G_CALLBACK(on_settings_entry_leave), NULL);
    gtk_widget_add_controller(entry, focus);
    g_signal_connect(entry, "activate", G_CALLBACK(on_settings_entry_activate), NULL);
    return entry;
}

static GtkWidget* settings_dropdown_new(AppState *state, const gchar * const *options,
                                        guint selected, SettingKind kind,
                                        const gchar *section, const gchar *key) {
    GtkWidget *dropdown = gtk_drop_down_new_from_strings(options);
    gtk_drop_down_set_selected(GTK_DROP_DOWN(dropdown), selected);
    gtk_widget_set_size_request(dropdown, 132, -1);
    gtk_widget_set_halign(dropdown, GTK_ALIGN_END);
    settings_bind(dropdown, state, kind, section, key);
    g_signal_connect(dropdown, "notify::selected", G_CALLBACK(on_settings_dropdown_notify), NULL);
    return dropdown;
}

static void on_settings_close_clicked(GtkButton *button, gpointer user_data);
static void settings_view_set_open(AppState *state, gboolean open);

static GtkWidget* settings_panel_create(AppState *state) {
    GtkWidget *panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_add_css_class(panel, "settings-panel");
    gtk_widget_set_focusable(panel, TRUE);
    state->settings_panel = panel;

    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_add_css_class(header, "settings-header");

    GtkWidget *heading_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 1);
    gtk_widget_set_hexpand(heading_box, TRUE);
    GtkWidget *heading = gtk_label_new("Settings");
    gtk_widget_add_css_class(heading, "settings-heading");
    gtk_label_set_xalign(GTK_LABEL(heading), 0.0);
    GtkWidget *subtitle = gtk_label_new("Personalize your Oryn dock");
    gtk_widget_add_css_class(subtitle, "settings-subtitle");
    gtk_label_set_xalign(GTK_LABEL(subtitle), 0.0);
    gtk_box_append(GTK_BOX(heading_box), heading);
    gtk_box_append(GTK_BOX(heading_box), subtitle);

    GtkWidget *close_btn = gtk_button_new_with_label("×");
    gtk_widget_add_css_class(close_btn, "settings-close-button");
    gtk_widget_set_valign(close_btn, GTK_ALIGN_CENTER);
    gtk_widget_set_tooltip_text(close_btn, "Close settings");
    g_object_set_data(G_OBJECT(close_btn), "settings-state", state);
    g_signal_connect(close_btn, "clicked", G_CALLBACK(on_settings_close_clicked), NULL);

    gtk_box_append(GTK_BOX(header), heading_box);
    gtk_box_append(GTK_BOX(header), close_btn);
    gtk_box_append(GTK_BOX(panel), header);

    GtkWidget *scroll = gtk_scrolled_window_new();
    gtk_widget_add_css_class(scroll, "settings-scroll");
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                   GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(scroll), 420);
    gtk_scrolled_window_set_max_content_height(GTK_SCROLLED_WINDOW(scroll), 500);
    gtk_widget_set_size_request(scroll, 440, -1);
    gtk_widget_set_hexpand(scroll, TRUE);
    gtk_widget_set_vexpand(scroll, TRUE);

    GtkWidget *content = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_add_css_class(content, "settings-content");
    gtk_widget_set_hexpand(content, TRUE);

    // Appearance / themes
    GtkWidget *theme_card = settings_card_new(content, "Appearance");
    GtkWidget *flow = gtk_flow_box_new();
    state->settings_theme_flow = flow;
    gtk_widget_add_css_class(flow, "theme-flow");
    gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(flow), GTK_SELECTION_NONE);
    gtk_flow_box_set_homogeneous(GTK_FLOW_BOX(flow), TRUE);
    gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(flow), 2);
    gtk_flow_box_set_row_spacing(GTK_FLOW_BOX(flow), 7);
    gtk_flow_box_set_column_spacing(GTK_FLOW_BOX(flow), 7);
    gtk_flow_box_set_activate_on_single_click(GTK_FLOW_BOX(flow), TRUE);
    GPtrArray *themes = collect_theme_names();
    for (guint i = 0; i < themes->len; i++) {
        const gchar *name = g_ptr_array_index(themes, i);
        gtk_flow_box_append(GTK_FLOW_BOX(flow), settings_theme_card_new(state, name));
    }
    g_ptr_array_free(themes, TRUE);
    gtk_box_append(GTK_BOX(theme_card), flow);

    // Music
    GtkWidget *music_card = settings_card_new(content, "Music");
    gchar *pref_text = NULL;
    if (state->layout->player_preference && state->layout->player_preference_count > 0)
        pref_text = g_strjoinv(",", state->layout->player_preference);
    GtkWidget *pref_entry = settings_entry_new(state, pref_text ? pref_text : "",
        "spotify, vlc, firefox", SETTING_PLAYER_PREF, "MusicPlayer", "preference");
    g_free(pref_text);
    gtk_box_append(GTK_BOX(music_card),
        settings_field_new("Player preference", pref_entry));

    GtkWidget *cmd_entry = settings_entry_new(state,
        state->layout->local_music_command ? state->layout->local_music_command : "",
        "mpg123", SETTING_LOCAL_CMD, "LocalMusic", "command");
    gtk_box_append(GTK_BOX(music_card),
        settings_field_new("Local player command", cmd_entry));

    GtkWidget *dir_entry = settings_entry_new(state,
        state->layout->local_music_dir ? state->layout->local_music_dir : "",
        "~/Music", SETTING_LOCAL_DIR, "LocalMusic", "music_dir");
    gtk_box_append(GTK_BOX(music_card),
        settings_field_new("Music folder", dir_entry));

    GtkWidget *music_hint = gtk_label_new("Leave the music folder empty to disable local playback.");
    gtk_widget_add_css_class(music_hint, "settings-hint");
    gtk_label_set_xalign(GTK_LABEL(music_hint), 0.0);
    gtk_label_set_wrap(GTK_LABEL(music_hint), TRUE);
    gtk_box_append(GTK_BOX(music_card), music_hint);

    // Dock
    GtkWidget *dock_card = settings_card_new(content, "Dock");
    static const gchar *position_options[] = {"Right", "Left", "Top", "Bottom", NULL};
    GtkWidget *position_dd = settings_dropdown_new(state, position_options,
        (guint)state->layout->edge, SETTING_EDGE, "General", "edge");
    gtk_box_append(GTK_BOX(dock_card), settings_row_new("Position", position_dd));

    GtkWidget *margin_spin = settings_spin_new(state, state->layout->margin, 0, 200,
        SETTING_MARGIN, "General", "margin");
    gtk_box_append(GTK_BOX(dock_card), settings_row_new("Edge margin", margin_spin));

    GtkWidget *autohide_switch = settings_switch_new(state, state->layout->auto_hide,
        SETTING_AUTO_HIDE, "General", "auto_hide");
    gtk_box_append(GTK_BOX(dock_card), settings_row_new("Auto-hide", autohide_switch));

    static const gchar *layer_options[] = {"Background", "Bottom", "Top", "Overlay", NULL};
    GtkWidget *layer_dd = settings_dropdown_new(state, layer_options,
        (guint)state->layout->layer, SETTING_LAYER, "General", "layer");
    gtk_box_append(GTK_BOX(dock_card), settings_row_new("Layer", layer_dd));

    GtkWidget *exclusive_spin = settings_spin_new(state, state->layout->exclusive_zone, -1, 512,
        SETTING_EXCLUSIVE_ZONE, "General", "exclusive_zone");
    gtk_widget_set_tooltip_text(exclusive_spin, "-1 overlaps other surfaces, 0 respects them");
    gtk_box_append(GTK_BOX(dock_card), settings_row_new("Exclusive zone", exclusive_spin));

    GtkWidget *vis_key_entry = settings_entry_new(state,
        state->layout->toggle_visibility_bind ? state->layout->toggle_visibility_bind : "",
        "Super+Shift+M", SETTING_KEY_VIS, "Keybinds", "toggle_visibility");
    gtk_box_append(GTK_BOX(dock_card),
        settings_field_new("Visibility shortcut", vis_key_entry));

    GtkWidget *exp_key_entry = settings_entry_new(state,
        state->layout->toggle_expand_bind ? state->layout->toggle_expand_bind : "",
        "Super+M", SETTING_KEY_EXPAND, "Keybinds", "toggle_expand");
    gtk_box_append(GTK_BOX(dock_card),
        settings_field_new("Expand shortcut", exp_key_entry));

    GtkWidget *position_hint = gtk_label_new("Position, layer, and display changes apply immediately.");
    gtk_widget_add_css_class(position_hint, "settings-hint");
    gtk_label_set_xalign(GTK_LABEL(position_hint), 0.0);
    gtk_label_set_wrap(GTK_LABEL(position_hint), TRUE);
    gtk_box_append(GTK_BOX(dock_card), position_hint);

    // Displays & alerts
    GtkWidget *display_card = settings_card_new(content, "Displays & alerts");
    GtkWidget *vis_switch = settings_switch_new(state, state->layout->visualizer_enabled,
        SETTING_VIS_ENABLED, "Visualizer", "enabled");
    gtk_box_append(GTK_BOX(display_card), settings_row_new("Visualizer", vis_switch));

    GtkWidget *vis_timeout = settings_spin_new(state, state->layout->visualizer_idle_timeout,
        0, 3600, SETTING_VIS_IDLE, "Visualizer", "idle_timeout");
    gtk_box_append(GTK_BOX(display_card), settings_row_new("Visualizer timeout (s)", vis_timeout));

    GtkWidget *vert_switch = settings_switch_new(state, state->layout->vertical_display_enabled,
        SETTING_VERT_ENABLED, "VerticalDisplay", "enabled");
    gtk_box_append(GTK_BOX(display_card), settings_row_new("Vertical display", vert_switch));

    GtkWidget *vert_timeout = settings_spin_new(state, state->layout->vertical_display_scroll_interval,
        0, 3600, SETTING_VERT_IDLE, "VerticalDisplay", "idle_timeout");
    gtk_box_append(GTK_BOX(display_card), settings_row_new("Vertical timeout (s)", vert_timeout));

    GtkWidget *notif_switch = settings_switch_new(state, state->layout->notifications_enabled,
        SETTING_NOTIFY_ENABLED, "Notifications", "enabled");
    gtk_box_append(GTK_BOX(display_card), settings_row_new("Notifications", notif_switch));

    GtkWidget *playing_switch = settings_switch_new(state, state->layout->now_playing_enabled,
        SETTING_NOW_PLAYING, "Notifications", "now_playing");
    gtk_box_append(GTK_BOX(display_card), settings_row_new("Now-playing notifications", playing_switch));

    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), content);
    gtk_box_append(GTK_BOX(panel), scroll);

    GtkWidget *footer = gtk_label_new(SETTINGS_FOOTER_HINT);
    state->settings_status_label = footer;
    gtk_widget_add_css_class(footer, "settings-footer");
    gtk_label_set_xalign(GTK_LABEL(footer), 0.0);
    gtk_box_append(GTK_BOX(panel), footer);

    settings_update_theme_cards(state);
    return panel;
}

static GtkWidget* settings_view_create(AppState *state) {
    GtkWidget *panel = settings_panel_create(state);
    gtk_widget_set_halign(panel, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(panel, GTK_ALIGN_CENTER);
    GtkWidget *revealer = gtk_revealer_new();
    state->settings_revealer = revealer;
    gtk_widget_add_css_class(revealer, "settings-revealer");
    gtk_widget_set_halign(revealer, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(revealer, GTK_ALIGN_CENTER);
    gtk_revealer_set_transition_type(GTK_REVEALER(revealer), layout_get_transition_type(state->layout));
    gtk_revealer_set_transition_duration(GTK_REVEALER(revealer), 360);
    gtk_revealer_set_child(GTK_REVEALER(revealer), panel);
    gtk_revealer_set_reveal_child(GTK_REVEALER(revealer), FALSE);
    g_signal_connect(revealer, "notify::child-revealed",
                     G_CALLBACK(on_revealer_transition_done), state);
    return revealer;
}

static gboolean settings_fade_tick(gpointer user_data) {
    AppState *state = (AppState *)user_data;
    gdouble target = state->is_settings_open ? 1.0 : 0.0;
    if (target > state->settings_opacity) {
        state->settings_opacity += 0.12;
        if (state->settings_opacity > 1.0) state->settings_opacity = 1.0;
    } else {
        state->settings_opacity -= 0.15;
        if (state->settings_opacity < 0.0) state->settings_opacity = 0.0;
    }
    if (state->settings_panel)
        gtk_widget_set_opacity(state->settings_panel, state->settings_opacity);
    if (state->settings_opacity == target) {
        state->settings_fade_timer = 0;
        return G_SOURCE_REMOVE;
    }
    return G_SOURCE_CONTINUE;
}

static void on_settings_clicked(GtkButton *button, gpointer user_data) {
    (void)button;
    AppState *state = (AppState *)user_data;
    settings_view_set_open(state, !state->is_settings_open);
}

static void on_settings_close_clicked(GtkButton *button, gpointer user_data) {
    (void)user_data;
    AppState *state = g_object_get_data(G_OBJECT(button), "settings-state");
    if (state) settings_view_set_open(state, FALSE);
}

static void settings_view_set_open(AppState *state, gboolean open) {
    if (!state || !state->settings_revealer) return;
    if (open == state->is_settings_open) return;
    state->is_settings_open = open;

    if (open) {
        if (state->is_immersive_view) immersive_view_set_open(state, FALSE);
        if (state->is_idle_mode) exit_idle_mode(state);
        if (state->idle_timer > 0) {
            g_source_remove(state->idle_timer);
            state->idle_timer = 0;
        }
        set_capture_mode(state, TRUE);
        if (state->view_backdrop) gtk_widget_add_css_class(state->view_backdrop, "settings");
        set_expanded_state(state, FALSE);
        if (state->revealer) gtk_revealer_set_reveal_child(GTK_REVEALER(state->revealer), FALSE);
        if (state->title_marquee) marquee_stop(state->title_marquee);

        state->settings_opacity = 0.0;
        if (state->settings_panel) {
            gtk_widget_set_opacity(state->settings_panel, 0.0);
            gtk_widget_set_visible(state->settings_panel, TRUE);
            gtk_widget_add_css_class(state->settings_panel, "open");
            settings_update_theme_cards(state);
        }
        if (state->settings_status_label) {
            gtk_label_set_text(GTK_LABEL(state->settings_status_label), SETTINGS_FOOTER_HINT);
            gtk_widget_remove_css_class(state->settings_status_label, "saved");
        }
        gtk_revealer_set_reveal_child(GTK_REVEALER(state->settings_revealer), TRUE);
        if (state->settings_fade_timer > 0) g_source_remove(state->settings_fade_timer);
        state->settings_fade_timer = g_timeout_add(16, settings_fade_tick, state);
        gtk_layer_set_keyboard_mode(GTK_WINDOW(state->window),
                                    GTK_LAYER_SHELL_KEYBOARD_MODE_ON_DEMAND);
        if (state->settings_panel) gtk_widget_grab_focus(state->settings_panel);
    } else {
        if (state->view_backdrop) gtk_widget_remove_css_class(state->view_backdrop, "settings");
        if (state->settings_panel)
            gtk_widget_remove_css_class(state->settings_panel, "open");
        gtk_revealer_set_reveal_child(GTK_REVEALER(state->settings_revealer), FALSE);
        if (state->settings_fade_timer > 0) g_source_remove(state->settings_fade_timer);
        state->settings_fade_timer = g_timeout_add(16, settings_fade_tick, state);
        gtk_layer_set_keyboard_mode(GTK_WINDOW(state->window),
                                    GTK_LAYER_SHELL_KEYBOARD_MODE_NONE);
        if (!state->is_expanded && !state->is_immersive_view) reset_idle_timer(state);
    }
    reset_auto_hide_timer(state);
}

static gboolean delayed_window_show(gpointer user_data) {
    gtk_widget_set_visible(GTK_WIDGET(user_data), TRUE);
    return G_SOURCE_REMOVE;
}

static gboolean delayed_revealer_reveal(gpointer user_data) {
    gtk_revealer_set_reveal_child(GTK_REVEALER(user_data), TRUE);
    return G_SOURCE_REMOVE;
}



static void activate(GtkApplication *app, gpointer user_data) {
    if (!gtk_layer_is_supported()) {
        g_printerr("Oryn needs a Wayland compositor with wlr-layer-shell support "
                   "(Niri, Hyprland, Sway, river, Wayfire, labwc, and similar).\n");
        startup_failed = TRUE;
        g_application_quit(G_APPLICATION(app));
        return;
    }

    AppState *state = g_new0(AppState, 1);
    state->app = app;
    state->is_playing = FALSE;
    state->is_expanded = FALSE;
    state->is_visible = TRUE;
    state->is_seeking = FALSE;
    state->mpris_proxy = NULL;
    state->current_player = NULL;
    state->last_track_id = NULL;
    state->layout = layout_load_config();
    state->notification = notification_init(app);
    state->volume = NULL;
    state->is_idle_mode = FALSE;
    state->idle_timer = 0;
    state->morph_timer = 0;
    state->button_fade_opacity = 1.0;
    
    // Create window FIRST
    GtkWidget *window = gtk_application_window_new(app);
    state->window = window;
    gtk_window_set_title(GTK_WINDOW(window), "Oryn");
    gtk_window_set_decorated(GTK_WINDOW(window), FALSE);
    
    // Set window size IMMEDIATELY to match control_bar
    if (state->layout->is_vertical) {
        gtk_window_set_default_size(GTK_WINDOW(window), 70, -1);
        gtk_window_set_resizable(GTK_WINDOW(window), FALSE);
    } else {
        gtk_window_set_default_size(GTK_WINDOW(window), -1, 60);
        gtk_window_set_resizable(GTK_WINDOW(window), FALSE);
    }
    
    // LAYER SHELL SETUP
    gtk_layer_init_for_window(GTK_WINDOW(window));
    gtk_layer_set_layer(GTK_WINDOW(window), state->layout->layer);
    gtk_layer_set_namespace(GTK_WINDOW(window), "oryn");
    layout_setup_window_anchors(GTK_WINDOW(window), state->layout);
    gtk_layer_set_keyboard_mode(GTK_WINDOW(window), GTK_LAYER_SHELL_KEYBOARD_MODE_NONE);
    gtk_layer_set_exclusive_zone(GTK_WINDOW(window), state->layout->exclusive_zone);
    gtk_widget_set_name(window, "oryn-window");
    gtk_widget_add_css_class(window, "oryn-window");
    
    // Album cover setup
    GtkWidget *album_cover = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    state->album_cover = album_cover;
    gtk_widget_add_css_class(album_cover, "album-cover");
    gtk_widget_set_size_request(album_cover, 120, 120);
    gtk_widget_set_halign(album_cover, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(album_cover, GTK_ALIGN_CENTER);
    gtk_widget_set_hexpand(album_cover, FALSE);
    gtk_widget_set_vexpand(album_cover, FALSE);
    gtk_widget_set_overflow(album_cover, GTK_OVERFLOW_HIDDEN);
    
    GtkGesture *double_click = gtk_gesture_click_new();
    gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(double_click), GDK_BUTTON_PRIMARY);
    gtk_widget_add_controller(album_cover, GTK_EVENT_CONTROLLER(double_click));
    g_signal_connect(double_click, "pressed", G_CALLBACK(on_album_double_click), state);
    
    GtkWidget *source_label = gtk_label_new("No Source");
    state->source_label = source_label;
    gtk_widget_add_css_class(source_label, "source-label");
    
    GtkWidget *track_title = gtk_label_new("No Track Playing");
    state->track_title = track_title;
    gtk_widget_add_css_class(track_title, "track-title");
    gtk_label_set_xalign(GTK_LABEL(track_title), 0.0);
    gtk_label_set_single_line_mode(GTK_LABEL(track_title), TRUE);
    GtkWidget *title_marquee = marquee_wrap(track_title, 180, 22);
    state->title_marquee = title_marquee;
    gtk_widget_add_css_class(title_marquee, "track-marquee");

    GtkWidget *artist_label = gtk_label_new("Unknown Artist");
    state->artist_label = artist_label;
    gtk_widget_add_css_class(artist_label, "artist-label");
    gtk_label_set_ellipsize(GTK_LABEL(artist_label), PANGO_ELLIPSIZE_END);
    gtk_label_set_max_width_chars(GTK_LABEL(artist_label), 20);

    GtkWidget *progress_bar = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0.0, 1.0, 0.001);
    state->progress_bar = progress_bar;
    gtk_widget_add_css_class(progress_bar, "track-progress");
    gtk_scale_set_draw_value(GTK_SCALE(progress_bar), FALSE);
    gtk_widget_set_size_request(progress_bar, 140, 14);
    g_signal_connect(progress_bar, "change-value", G_CALLBACK(on_change_value), state);
    GtkEventController *controller = gtk_event_controller_legacy_new();
    g_signal_connect(controller, "event", G_CALLBACK(on_button_release_event), state);
    gtk_widget_add_controller(progress_bar, controller);

    GtkWidget *time_remaining = gtk_label_new("--:--");
    state->time_remaining = time_remaining;
    gtk_widget_add_css_class(time_remaining, "time-remaining");

    GtkWidget *immersive_view_btn = gtk_button_new();
    state->immersive_view_btn = immersive_view_btn;
    gtk_widget_set_size_request(immersive_view_btn, 26, 26);
    gtk_widget_set_valign(immersive_view_btn, GTK_ALIGN_CENTER);
    gtk_widget_set_tooltip_text(immersive_view_btn, "Open immersive view");
    gtk_widget_add_css_class(immersive_view_btn, "immersive-view-button");
    gchar *immersive_icon_path = get_icon_path("immersive-view.svg");
    GtkWidget *immersive_icon = gtk_image_new_from_file(immersive_icon_path);
    free_path(immersive_icon_path);
    gtk_image_set_pixel_size(GTK_IMAGE(immersive_icon), 14);
    gtk_button_set_child(GTK_BUTTON(immersive_view_btn), immersive_icon);
    g_signal_connect(immersive_view_btn, "clicked", G_CALLBACK(on_immersive_view_clicked), state);

    GtkWidget *settings_btn = gtk_button_new();
    gtk_widget_set_size_request(settings_btn, 26, 26);
    gtk_widget_set_valign(settings_btn, GTK_ALIGN_CENTER);
    gtk_widget_set_tooltip_text(settings_btn, "Settings");
    gtk_widget_add_css_class(settings_btn, "settings-button");
    gchar *settings_icon_path = get_icon_path("settings.svg");
    GtkWidget *settings_icon = gtk_image_new_from_file(settings_icon_path);
    free_path(settings_icon_path);
    gtk_image_set_pixel_size(GTK_IMAGE(settings_icon), 14);
    gtk_button_set_child(GTK_BUTTON(settings_btn), settings_icon);
    g_signal_connect(settings_btn, "clicked", G_CALLBACK(on_settings_clicked), state);
    state->settings_btn = settings_btn;

    ExpandedWidgets expanded_widgets = {
        .album_cover = album_cover, .source_label = source_label,
        .track_title = title_marquee, .artist_label = artist_label,
        .progress_bar = progress_bar, .time_remaining = time_remaining,
        .immersive_view_btn = immersive_view_btn,
        .settings_btn = settings_btn
    };
    GtkWidget *expanded_section = layout_create_expanded_section(state->layout, &expanded_widgets);
    state->expanded_section = expanded_section;

    GtkWidget *immersive_revealer = immersive_view_create(state);

    // Initialize volume
    state->volume = volume_init(NULL, state->layout->is_vertical);

    GtkWidget *expanded_with_volume;
    if (state->layout->is_vertical) {
        expanded_with_volume = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
        gtk_box_append(GTK_BOX(expanded_with_volume), state->volume->revealer);
        gtk_box_append(GTK_BOX(expanded_with_volume), expanded_section);
        gtk_widget_set_size_request(expanded_with_volume, -1, 160);
        gtk_widget_set_vexpand(expanded_section, TRUE);
        gtk_widget_set_vexpand(state->volume->revealer, FALSE);
    } else {
        expanded_with_volume = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
        gtk_box_append(GTK_BOX(expanded_with_volume), expanded_section);
        gtk_box_append(GTK_BOX(expanded_with_volume), state->volume->revealer);
    }
    
    state->expanded_with_volume = expanded_with_volume;
    g_signal_connect(state->volume->revealer, "notify::child-revealed",
                     G_CALLBACK(on_volume_visibility_changed), state);

    GtkWidget *revealer = gtk_revealer_new();
    state->revealer = revealer;
    gtk_revealer_set_transition_type(GTK_REVEALER(revealer), layout_get_transition_type(state->layout));
    gtk_revealer_set_transition_duration(GTK_REVEALER(revealer), 300);
    gtk_revealer_set_child(GTK_REVEALER(revealer), expanded_with_volume);
    gtk_widget_set_visible(expanded_with_volume, FALSE);
    gtk_revealer_set_reveal_child(GTK_REVEALER(revealer), FALSE);
    g_signal_connect(revealer, "notify::child-revealed", G_CALLBACK(on_revealer_transition_done), state);

    // ========================================
    // CONTROL BUTTONS - Create all buttons
    // ========================================
    GtkWidget *prev_btn = gtk_button_new();
    gtk_widget_set_size_request(prev_btn, 44, 44);
    gchar *prev_icon_path = get_icon_path("previous.svg");
    GtkWidget *prev_icon = gtk_image_new_from_file(prev_icon_path);
    free_path(prev_icon_path);
    gtk_image_set_pixel_size(GTK_IMAGE(prev_icon), 20);
    gtk_button_set_child(GTK_BUTTON(prev_btn), prev_icon);
    gtk_widget_add_css_class(prev_btn, "control-button");
    gtk_widget_add_css_class(prev_btn, "prev-button");
    g_signal_connect(prev_btn, "clicked", G_CALLBACK(on_prev_clicked), state);

    GtkWidget *play_btn = gtk_button_new();
    gtk_widget_set_size_request(play_btn, 44, 44);
    gchar *play_icon_path = get_icon_path("play.svg");
    GtkWidget *play_icon = gtk_image_new_from_file(play_icon_path);
    free_path(play_icon_path);
    state->play_icon = play_icon;
    gtk_image_set_pixel_size(GTK_IMAGE(play_icon), 20);
    gtk_button_set_child(GTK_BUTTON(play_btn), play_icon);
    gtk_widget_add_css_class(play_btn, "control-button");
    gtk_widget_add_css_class(play_btn, "play-button");
    g_signal_connect(play_btn, "clicked", G_CALLBACK(on_play_clicked), state);

    GtkWidget *next_btn = gtk_button_new();
    gtk_widget_set_size_request(next_btn, 44, 44);
    gchar *next_icon_path = get_icon_path("next.svg");
    GtkWidget *next_icon = gtk_image_new_from_file(next_icon_path);
    free_path(next_icon_path);
    gtk_image_set_pixel_size(GTK_IMAGE(next_icon), 20);
    gtk_button_set_child(GTK_BUTTON(next_btn), next_icon);
    gtk_widget_add_css_class(next_btn, "control-button");
    gtk_widget_add_css_class(next_btn, "next-button");
    g_signal_connect(next_btn, "clicked", G_CALLBACK(on_next_clicked), state);

    GtkWidget *expand_btn = gtk_button_new();
    gtk_widget_set_size_request(expand_btn, 44, 44);
    const gchar *initial_icon_name = layout_get_expand_icon(state->layout, FALSE);
    gchar *expand_icon_path = get_icon_path(initial_icon_name);
    GtkWidget *expand_icon = gtk_image_new_from_file(expand_icon_path);
    free_path(expand_icon_path);
    state->expand_icon = expand_icon;
    gtk_image_set_pixel_size(GTK_IMAGE(expand_icon), 20);
    gtk_button_set_child(GTK_BUTTON(expand_btn), expand_icon);
    gtk_widget_add_css_class(expand_btn, "control-button");
    gtk_widget_add_css_class(expand_btn, "expand-button");
    g_signal_connect(expand_btn, "clicked", G_CALLBACK(on_expand_clicked), state);
    
    // Store button references in state
    state->prev_btn = prev_btn;
    state->play_btn = play_btn;
    state->next_btn = next_btn;
    state->expand_btn = expand_btn;

    // ========================================
    // CONTROL BAR + VISUALIZER SETUP
    // ========================================
    GtkWidget *control_bar = layout_create_control_bar(state->layout,
        &prev_btn, &play_btn, &next_btn, &expand_btn);
    state->control_bar_container = control_bar;
    build_control_widget(state, control_bar);

    // Create main container
    GtkWidget *main_container = layout_create_main_container(state->layout,
        state->control_widget, revealer, immersive_revealer);
    state->main_container = main_container;

    GtkEventController *key_controller = gtk_event_controller_key_new();
    gtk_event_controller_set_propagation_phase(key_controller, GTK_PHASE_CAPTURE);
    g_signal_connect(key_controller, "key-pressed", G_CALLBACK(on_window_key_pressed), state);
    gtk_widget_add_controller(window, key_controller);

    // ========================================
    // WINDOW REVEALER
    // ========================================
    GtkWidget *window_revealer = gtk_revealer_new();
    state->window_revealer = window_revealer;
    
    GtkRevealerTransitionType window_transition =
        layout_get_edge_transition_type(state->layout);
    gtk_revealer_set_transition_type(GTK_REVEALER(window_revealer), window_transition);
    gtk_revealer_set_transition_duration(GTK_REVEALER(window_revealer), 300);
    gtk_revealer_set_child(GTK_REVEALER(window_revealer), main_container);
    gtk_revealer_set_reveal_child(GTK_REVEALER(window_revealer), FALSE);
    g_signal_connect(window_revealer, "notify::child-revealed", 
                     G_CALLBACK(on_window_hide_complete), state);

    if (state->layout->edge == EDGE_RIGHT) {
        gtk_widget_set_halign(window_revealer, GTK_ALIGN_END);
        gtk_widget_set_valign(window_revealer, GTK_ALIGN_CENTER);
    } else if (state->layout->edge == EDGE_LEFT) {
        gtk_widget_set_halign(window_revealer, GTK_ALIGN_START);
        gtk_widget_set_valign(window_revealer, GTK_ALIGN_CENTER);
    } else if (state->layout->edge == EDGE_TOP) {
        gtk_widget_set_halign(window_revealer, GTK_ALIGN_CENTER);
        gtk_widget_set_valign(window_revealer, GTK_ALIGN_START);
    } else {
        gtk_widget_set_halign(window_revealer, GTK_ALIGN_CENTER);
        gtk_widget_set_valign(window_revealer, GTK_ALIGN_END);
    }

    GtkWidget *settings_revealer = settings_view_create(state);

    GtkWidget *window_overlay = gtk_overlay_new();
    state->window_overlay = window_overlay;
    GtkWidget *view_backdrop = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    state->view_backdrop = view_backdrop;
    gtk_widget_add_css_class(view_backdrop, "view-backdrop");
    gtk_widget_set_hexpand(view_backdrop, TRUE);
    gtk_widget_set_vexpand(view_backdrop, TRUE);
    gtk_widget_set_can_target(view_backdrop, FALSE);
    GtkGesture *backdrop_click = gtk_gesture_click_new();
    gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(backdrop_click), GDK_BUTTON_PRIMARY);
    g_signal_connect(backdrop_click, "pressed", G_CALLBACK(on_backdrop_pressed), state);
    gtk_widget_add_controller(view_backdrop, GTK_EVENT_CONTROLLER(backdrop_click));
    gtk_overlay_set_child(GTK_OVERLAY(window_overlay), view_backdrop);
    gtk_overlay_add_overlay(GTK_OVERLAY(window_overlay), window_revealer);
    gtk_overlay_set_measure_overlay(GTK_OVERLAY(window_overlay), window_revealer, TRUE);
    gtk_overlay_add_overlay(GTK_OVERLAY(window_overlay), settings_revealer);
    gtk_overlay_set_measure_overlay(GTK_OVERLAY(window_overlay), settings_revealer, FALSE);

    gtk_window_set_child(GTK_WINDOW(window), window_overlay);

    // ========================================
    // PRE-WARM REVEALERS (for smooth animations)
    // ========================================
    gtk_widget_realize(window);
    gtk_window_present(GTK_WINDOW(window));
    
    while (g_main_context_pending(NULL)) {
        g_main_context_iteration(NULL, FALSE);
    }
    
    guint window_duration = gtk_revealer_get_transition_duration(GTK_REVEALER(window_revealer));
    guint internal_duration = gtk_revealer_get_transition_duration(GTK_REVEALER(revealer));
    gtk_revealer_set_transition_duration(GTK_REVEALER(window_revealer), 0);
    gtk_revealer_set_transition_duration(GTK_REVEALER(revealer), 0);
    
    // Handle --start-hidden flag for smooth position changes
    if (start_hidden) {
        // Start hidden, restore transition, then reveal after 100ms
        gtk_revealer_set_reveal_child(GTK_REVEALER(window_revealer), FALSE);
        gtk_revealer_set_transition_duration(GTK_REVEALER(window_revealer), window_duration);
        gtk_revealer_set_transition_duration(GTK_REVEALER(revealer), internal_duration);
        g_timeout_add(100, delayed_reveal_window, state);
    } else {
        // Normal startup - show immediately
        gtk_revealer_set_reveal_child(GTK_REVEALER(window_revealer), TRUE);
    }
    gtk_widget_queue_allocate(window);
    while (g_main_context_pending(NULL)) {
        g_main_context_iteration(NULL, FALSE);
    }
    
    gtk_revealer_set_reveal_child(GTK_REVEALER(revealer), TRUE);
    gtk_widget_queue_allocate(window);
    while (g_main_context_pending(NULL)) {
        g_main_context_iteration(NULL, FALSE);
    }
    
    gtk_revealer_set_reveal_child(GTK_REVEALER(revealer), FALSE);
    gtk_widget_queue_allocate(window);
    while (g_main_context_pending(NULL)) {
        g_main_context_iteration(NULL, FALSE);
    }
    state->morph_easing = EASE_IN_OUT_CUBIC;  // Dynamic Island style: slow-fast-slow
    memset(&state->morph_anim, 0, sizeof(MorphAnimation));
    g_print("✓ Dynamic Island animation system initialized (easing: OUT_SINE)\n");
    
    gtk_revealer_set_transition_duration(GTK_REVEALER(window_revealer), window_duration);
    gtk_revealer_set_transition_duration(GTK_REVEALER(revealer), internal_duration);
    
// Around line 950, replace the motion controller setup with:

    create_auto_hide_sensor(app, state);

    GtkEventController *motion_controller = gtk_event_controller_motion_new();
    g_signal_connect(motion_controller, "motion", G_CALLBACK(on_mouse_motion), state);
    gtk_widget_add_controller(state->control_bar_container, motion_controller);


    global_state = state;
    if (signal_pipe[0] < 0 && g_unix_open_pipe(signal_pipe, O_CLOEXEC | O_NONBLOCK, NULL)) {
        g_unix_fd_add(signal_pipe[0], G_IO_IN, on_signal_pipe, state);
    }
    signal(SIGUSR1, sigusr1_handler);
    signal(SIGUSR2, sigusr2_handler);
    signal(SIGRTMIN, sigrtmin_handler);
    signal(SIGRTMIN+1, sigrtmin1_handler);
    signal(SIGRTMIN+2, sigrtmin2_handler);

    // Setup D-Bus name watcher to monitor player appearance/disappearance
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
    if (bus) {
        state->dbus_watch_id = g_dbus_connection_signal_subscribe(
            bus,
            "org.freedesktop.DBus",
            "org.freedesktop.DBus",
            "NameOwnerChanged",
            "/org/freedesktop/DBus",
            NULL,
            G_DBUS_SIGNAL_FLAGS_NONE,
            on_player_name_changed,
            state,
            NULL
        );
        g_print("✓ D-Bus name watcher enabled\n");
    }

    find_active_player(state);
    state->update_timer = g_timeout_add_seconds(1, update_position_tick, state);
    
    // Start idle timer based on layout
    if (state->layout->is_vertical && state->vertical_display && 
        state->layout->vertical_display_enabled &&
        state->layout->vertical_display_scroll_interval > 0) {
        reset_idle_timer(state);
    } else if (!state->layout->is_vertical && state->visualizer && 
               state->layout->visualizer_enabled && 
               state->layout->visualizer_idle_timeout > 0) {
        reset_idle_timer(state);
    }
    reset_auto_hide_timer(state);
    
    // Connect shutdown callback for cleanup
    g_signal_connect(app, "shutdown", G_CALLBACK(on_shutdown), state);
    g_print("✓ Shutdown callback registered\n");
}

// Cleanup callback - prevents memory leaks
static void on_shutdown(GtkApplication *app, gpointer user_data) {
    AppState *state = (AppState *)user_data;
    if (!state) return;
    
    g_print("🧹 Cleaning up Oryn...\n");
    
    // Stop all timers
    if (state->update_timer > 0) {
        g_source_remove(state->update_timer);
        state->update_timer = 0;
    }
    if (state->idle_timer > 0) {
        g_source_remove(state->idle_timer);
        state->idle_timer = 0;
    }
    if (state->auto_hide_timer > 0) {
        g_source_remove(state->auto_hide_timer);
        state->auto_hide_timer = 0;
    }
    if (state->morph_tick_id > 0) {
        gtk_widget_remove_tick_callback(state->control_bar_container, state->morph_tick_id);
        state->morph_tick_id = 0;
    }
    if (state->morph_timer > 0) {
        g_source_remove(state->morph_timer);
        state->morph_timer = 0;
    }
    if (state->notification_timer > 0) {
        g_source_remove(state->notification_timer);
        state->notification_timer = 0;
    }
    if (state->reconnect_timer > 0) {
        g_source_remove(state->reconnect_timer);
        state->reconnect_timer = 0;
    }
    if (state->immersive_fade_timer > 0) {
        g_source_remove(state->immersive_fade_timer);
        state->immersive_fade_timer = 0;
    }
    if (state->immersive_scroll_timer > 0) {
        g_source_remove(state->immersive_scroll_timer);
        state->immersive_scroll_timer = 0;
    }
    if (state->settings_fade_timer > 0) {
        g_source_remove(state->settings_fade_timer);
        state->settings_fade_timer = 0;
    }
    mpd_filter_deactivate(state);
    if (active_css_provider) {
        gtk_style_context_remove_provider_for_display(gdk_display_get_default(),
            GTK_STYLE_PROVIDER(active_css_provider));
        g_object_unref(active_css_provider);
        active_css_provider = NULL;
    }
    g_free(active_theme_name);
    active_theme_name = NULL;
    marquee_stop(state->title_marquee);
    marquee_stop(state->immersive_marquee);
    
    // Cleanup subsystems
    if (state->visualizer) {
        visualizer_cleanup(state->visualizer);
        state->visualizer = NULL;
    }
    if (state->immersive_visualizer) {
        visualizer_cleanup(state->immersive_visualizer);
        state->immersive_visualizer = NULL;
    }
    if (state->queue_tracks) {
        g_ptr_array_free(state->queue_tracks, TRUE);
        state->queue_tracks = NULL;
    }
    if (state->filtered_positions) {
        g_array_free(state->filtered_positions, TRUE);
        state->filtered_positions = NULL;
    }
    if (state->shuffle_positions) {
        g_array_free(state->shuffle_positions, TRUE);
        state->shuffle_positions = NULL;
    }
    g_free(state->immersive_art_url);
    state->immersive_art_url = NULL;
    if (state->vertical_display) {
        vertical_display_cleanup(state->vertical_display);
        state->vertical_display = NULL;
    }
    if (state->volume) {
        volume_cleanup(state->volume);
        state->volume = NULL;
    }
    if (state->notification) {
        notification_cleanup(state->notification);
        state->notification = NULL;
    }
    
    // Free D-Bus resources
    if (state->dbus_watch_id > 0) {
        GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
        if (bus) {
            g_dbus_connection_signal_unsubscribe(bus, state->dbus_watch_id);
        }
        state->dbus_watch_id = 0;
    }
    if (state->local_active) {
        local_player_deactivate(state);
    }
    if (state->mpris_proxy) {
        g_object_unref(state->mpris_proxy);
        state->mpris_proxy = NULL;
    }
    
    // Free strings
    g_free(state->current_player);
    g_free(state->last_track_id);
    g_free(state->pending_title);
    g_free(state->pending_artist);
    g_free(state->pending_art_url);
    
    state->current_player = NULL;
    state->last_track_id = NULL;
    state->pending_title = NULL;
    state->pending_artist = NULL;
    state->pending_art_url = NULL;
    
    // Free config
    if (state->layout) {
        layout_free_config(state->layout);
        state->layout = NULL;
    }
    
    g_print("✓ Cleanup complete\n");
}


static void print_available_themes(void) {
    GPtrArray *names = collect_theme_names();
    for (guint i = 0; i < names->len; i++)
        g_print("  %s\n", (const gchar *)g_ptr_array_index(names, i));
    g_ptr_array_free(names, TRUE);
}

static void print_help(const char *prog) {
    g_print(
        "Usage: %s [OPTIONS]\n"
        "\n"
        "Options:\n"
        "  --start-hidden    Start hidden (used internally by oryn-toggle)\n"
        "  -s, --silent      Run silently in the background\n"
        "  -h, --help        Show this help and exit\n"
        "\n"
        "Control commands (oryn-toggle):\n"
        "  oryn-toggle visibility\n"
        "  oryn-toggle expand\n"
        "  oryn-toggle play\n"
        "  oryn-toggle next\n"
        "  oryn-toggle prev\n"
        "  oryn-toggle set-position <left|right|top|bottom>\n"
        "  oryn-toggle set-theme <theme-name>\n"
        "\n"
        "Available themes:\n",
        prog
    );
    print_available_themes();
}

int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_help(argv[0]);
            return 0;
        }
    }

    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--start-hidden") == 0) {
            start_hidden = TRUE;
        } else if (strcmp(argv[i], "-s") == 0 || strcmp(argv[i], "--silent") == 0) {
            silent_mode = TRUE;
        }
    }

    if (silent_mode) {
        pid_t pid = fork();
        if (pid < 0) return 1;
        if (pid > 0) _exit(0);
        setsid();
        signal(SIGHUP, SIG_IGN);
        int devnull = open("/dev/null", O_RDWR);
        if (devnull >= 0) {
            dup2(devnull, STDIN_FILENO);
            dup2(devnull, STDOUT_FILENO);
            dup2(devnull, STDERR_FILENO);
            if (devnull > STDERR_FILENO) close(devnull);
        }
    }

    if (start_hidden) {
        g_print("🎬 Starting hidden for smooth transition\n");
    }
    
    GtkApplication *app = gtk_application_new("com.oryn.app", G_APPLICATION_DEFAULT_FLAGS);
    
    // Connect signals
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    g_signal_connect(app, "startup", G_CALLBACK(load_css), NULL);
    
    // Note: shutdown callback will be connected in activate() since we need AppState*
    
    // Don't pass argc/argv to GTK - it doesn't understand our custom --start-hidden flag
    int status = g_application_run(G_APPLICATION(app), 0, NULL);
    g_object_unref(app);
    return startup_failed ? 1 : status;
}
