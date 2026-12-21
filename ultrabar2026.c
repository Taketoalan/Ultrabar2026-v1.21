#include <gtk/gtk.h>
#include <gdk/gdkkeysyms.h>
#include <gst/gst.h>
#include <gst/pbutils/pbutils.h>
#include <curl/curl.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

#define APP_NAME "Ultrabar2026"
#define APP_VERSION "v1.21"
#define VIS_BARS 48
#define MATRIX_MAX_COLS 128

enum {
    COL_ARTIST = 0,
    COL_ALBUM,
    COL_TITLE,
    COL_DURATION,
    COL_URI,
    NUM_COLS
};

enum {
    VIS_MODE_AIMP_SPECTRUM = 0,
    VIS_MODE_WAVE = 1,
    VIS_MODE_WINAMP_LED = 2,
    VIS_MODE_AUDACIOUS_SCOPE = 3,
    VIS_MODE_GOM_RING = 4,
    VIS_MODE_MILKDROP = 5,
    VIS_MODE_SONIQUE = 6,
    VIS_MODE_CORS_SPECNHOP = 7,
    VIS_MODE_AIMP_AMBIENCE = 8,
    VIS_MODE_RABBIT_HOLE = 9,
    VIS_MODE_PLENOPTIC = 10,
    VIS_MODE_INFINITE_RABBIT_HOLE = 11,
    VIS_MODE_ALCHEMY = 12,
    VIS_MODE_GREENSHIFT = 13,
    VIS_MODE_MANDELBROT_INFERENCE = 14,
    VIS_MODE_SPACE_CORE_TUNNEL = 15,
    VIS_MODE_TORUS_SPACE = 16,
    VIS_MODE_MATRIX_AUDIO = 17,
    VIS_MODE_NOIZ2SA = 18,
    VIS_MODE_PARSEC47 = 19,
    VIS_MODE_RROOTAGE = 20,
    VIS_MODE_GUNROAR = 21,
    VIS_MODE_TITANION = 22,
    VIS_MODE_TORUS_ULTRA = 23
};

typedef struct {
    gint64 time_ms;
    gchar *text;
} LyricLine;

typedef struct {
    const gchar *name;
    gdouble bands[10];
} EqPreset;

static const EqPreset EQ_PRESETS[] = {
    { "Flat (Plano)",         {  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0 } },
    { "Classical",            {  0.0,  0.0,  0.0,  0.0,  0.0,  0.0, -4.5, -4.5, -4.5, -6.0 } },
    { "Club",                 {  0.0,  0.0,  2.5,  3.5,  3.5,  3.5,  2.0,  0.0,  0.0,  0.0 } },
    { "Dance",                {  6.0,  4.5,  1.5,  0.0,  0.0, -3.5, -4.5, -4.5,  0.0,  0.0 } },
    { "Full Bass",            { -5.0,  6.0,  6.0,  3.5,  1.0, -2.5, -5.0, -6.5, -7.0, -7.0 } },
    { "Full Bass & Treble",   {  4.5,  3.5,  0.0, -4.5, -3.0,  1.0,  5.0,  6.5,  7.5,  7.5 } },
    { "Full Treble",          { -6.0, -6.0, -6.0, -2.5,  1.5,  6.5, 10.0, 10.0, 10.0, 10.5 } },
    { "Headphones",           {  3.0,  7.0,  3.5, -2.0, -1.5,  1.0,  3.0,  6.0,  8.0,  9.0 } },
    { "Large Hall",           {  6.5,  6.5,  3.5,  3.5,  0.0, -3.0, -3.0, -3.0,  0.0,  0.0 } },
    { "Live",                 { -3.0,  0.0,  2.5,  3.5,  3.5,  3.5,  2.5,  1.5,  1.5,  1.5 } },
    { "Party",                {  4.5,  4.5,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  4.5,  4.5 } },
    { "Pop",                  { -1.0,  3.0,  4.5,  5.0,  3.5, -0.5, -1.5, -1.5, -1.0, -1.0 } },
    { "Reggae",               {  0.0,  0.0, -0.5, -3.5,  0.0,  4.0,  4.0,  0.0,  0.0,  0.0 } },
    { "Rock",                 {  5.0,  3.0, -3.5, -5.0, -2.0,  2.5,  5.5,  7.0,  7.0,  7.0 } },
    { "Ska",                  { -1.5, -3.0, -2.5, -0.5,  2.5,  3.5,  5.5,  6.0,  7.0,  6.0 } },
    { "Soft",                 {  3.0,  1.0, -0.5, -1.5, -0.5,  2.5,  5.0,  6.0,  7.0,  7.5 } },
    { "Soft Rock",            {  2.5,  2.5,  1.5, -0.5, -2.5, -3.5, -2.0, -0.5,  1.5,  5.5 } },
    { "Techno",               {  5.0,  3.5,  0.0, -3.5, -3.0,  0.0,  5.0,  6.0,  6.0,  5.5 } },
    { "Bass Boost",           {  7.0,  5.5,  3.5,  1.5,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0 } }
};

/* Bandas ISO de 10 frecuencias exactas de VLC Media Player */
static const gchar *EQ_BAND_LABELS[10] = {
    "60 Hz", "170 Hz", "310 Hz", "600 Hz", "1 kHz",
    "3 kHz", "6 kHz", "12 kHz", "14 kHz", "16 kHz"
};

static const gchar *EQ_BAND_PROPS[10] = {
    "band0", "band1", "band2", "band3", "band4",
    "band5", "band6", "band7", "band8", "band9"
};

typedef struct {
    GtkListStore *store;
    GtkWidget *tree_view;
    GtkWidget *tab_label;
    GtkWidget *page_container;
} PlaylistTab;

typedef struct {
    GtkWidget *window;
    GtkWidget *mini_window;
    GtkWidget *mini_play_pause_btn;
    GtkWidget *mini_track_label;
    GtkWidget *mini_progress_bar;
    GtkWidget *main_progress_bar;
    gboolean restoring_from_mini;

    GtkWidget *notebook;
    GtkWidget *side_notebook;
    GtkWidget *play_pause_btn;
    GtkWidget *theme_btn;
    GtkWidget *volume_btn;
    GtkWidget *status_label;

    /* Album, Letras Karaoke y Visualizaciones */
    GtkWidget *cover_image;
    GtkWidget *cover_info_label;
    GtkWidget *lyrics_view;
    GtkWidget *karaoke_stack;
    GtkWidget *karaoke_scroll;
    GtkWidget *karaoke_list_box;
    GtkWidget *karaoke_now_label;
    GtkWidget *karaoke_next_label;
    GtkWidget *karaoke_mode_btn;
    GtkWidget *lyrics_fs_window;
    GtkWidget *lyrics_fs_header;
    GtkWidget *lyrics_fs_now;
    GtkWidget *lyrics_fs_next;
    GtkWidget *lyrics_fs_scroll;
    GtkWidget *lyrics_fs_list_box;
    gboolean karaoke_mode;
    gboolean lyrics_fullscreen;
    GArray *lyric_lines;          /* LyricLine */
    GPtrArray *karaoke_rows;      /* GtkWidget* */
    GPtrArray *karaoke_fs_rows;   /* GtkWidget* */
    gint active_lyric_idx;

    GtkWidget *vis_parent_box;
    GtkWidget *vis_area;
    GtkWidget *vis_fs_window;
    gboolean vis_fullscreen;
    GtkWidget *vis_mode_combo;
    gint vis_mode;
    gdouble vis_bars[VIS_BARS];
    gdouble vis_peaks[VIS_BARS];
    gdouble vis_phase;

    /* Estado de Matrix Audio */
    gboolean matrix_inited;
    gint matrix_cols;
    gdouble matrix_y[MATRIX_MAX_COLS];
    gdouble matrix_speed[MATRIX_MAX_COLS];
    gint matrix_trail[MATRIX_MAX_COLS];
    gunichar matrix_glyphs[MATRIX_MAX_COLS][36];

    GtkCssProvider *theme_provider;
    gboolean dark_theme;
    GdkRGBA active_track_color;
    GdkRGBA active_track_bg;

    GstElement *playbin;
    GstElement *eq;
    GstElement *preamp_vol;
    GstElement *panorama;
    GstElement *pitch_filter;
    GstElement *compressor;
    gboolean is_playing;
    gboolean eq_enabled;
    gdouble eq_values[10];
    gdouble preamp_db;
    gdouble spatial_balance;
    gdouble pitch_rate;
    gboolean comp_enabled;
    gdouble comp_threshold;
    gdouble comp_ratio;
    gdouble comp_attack;
    gdouble comp_release;

    GPtrArray *tabs;          /* PlaylistTab* */
    gint active_play_tab;
    GtkTreePath *current_track_path;
    gchar *current_audio_path;
    gchar *current_artist;
    gchar *current_album;
    gchar *current_title;
} AppData;

typedef struct {
    AppData *app;
    GtkWidget *enable_chk;
    GtkWidget *preamp_scale;
    GtkWidget *scales[10];
    GtkWidget *combo;
    GtkWidget *balance_scale;
    GtkWidget *pitch_scale;
    GtkWidget *comp_chk;
    GtkWidget *comp_thresh_scale;
    GtkWidget *comp_ratio_scale;
    GtkWidget *comp_attack_scale;
    GtkWidget *comp_release_scale;
    gboolean syncing;
} EqDialogData;

typedef struct {
    gchar *data;
    gsize size;
} CurlBuffer;

typedef struct {
    AppData *app;
    PlaylistTab *tab;
    gint col_idx;
} CellColorCtx;

/* --- Declaraciones adelantadas --- */
static void add_playlist_tab(AppData *app, const gchar *name);
static void on_stop_clicked(GtkWidget *button, gpointer user_data);
static void toggle_vis_fullscreen(AppData *app);
static void toggle_lyrics_fullscreen(AppData *app);
static void play_track_in_tab(AppData *app, gint tab_idx, GtkTreePath *path);
static void discover_and_append(AppData *app, PlaylistTab *tab, const gchar *uri);
static PlaylistTab *get_current_ui_tab(AppData *app);
static gint find_tab_index_by_page(AppData *app, GtkWidget *page_container);
static void rename_tab_dialog(AppData *app, gint tab_idx);
static void sync_mini_player_ui(AppData *app);
static void show_mini_player(AppData *app);
static void restore_main_window(AppData *app);
static void clear_lyric_lines(AppData *app);
static void parse_and_set_lyrics(AppData *app, const gchar *raw_lyrics);
static void update_karaoke_sync(AppData *app, gint64 position_ms);

static void set_shared_progress_fraction(AppData *app, gdouble frac, const gchar *text) {
    if (!app) return;
    gdouble clamped = CLAMP(frac, 0.0, 1.0);

    if (app->mini_progress_bar && GTK_IS_PROGRESS_BAR(app->mini_progress_bar)) {
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(app->mini_progress_bar), clamped);
    }
    if (app->main_progress_bar && GTK_IS_PROGRESS_BAR(app->main_progress_bar)) {
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(app->main_progress_bar), clamped);
        if (text) {
            gtk_progress_bar_set_text(GTK_PROGRESS_BAR(app->main_progress_bar), text);
        }
    }
}

/* --- Helpers de botones y menú con ícono --- */
static GtkWidget *make_icon_button(const gchar *icon_name, const gchar *label_text) {
    GtkWidget *btn = gtk_button_new();
    GtkIconTheme *theme = gtk_icon_theme_get_default();
    gboolean has_icon = (icon_name && theme &&
                         gtk_icon_theme_has_icon(theme, icon_name));

    if (!has_icon && label_text) {
        gtk_button_set_label(GTK_BUTTON(btn), label_text);
        return btn;
    }

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    GtkWidget *img = gtk_image_new_from_icon_name(icon_name, GTK_ICON_SIZE_SMALL_TOOLBAR);
    g_object_set_data(G_OBJECT(btn), "icon-widget", img);
    gtk_box_pack_start(GTK_BOX(box), img, FALSE, FALSE, 0);

    if (label_text && *label_text) {
        GtkWidget *lbl = gtk_label_new(label_text);
        g_object_set_data(G_OBJECT(btn), "label-widget", lbl);
        gtk_box_pack_start(GTK_BOX(box), lbl, FALSE, FALSE, 0);
    }

    gtk_container_add(GTK_CONTAINER(btn), box);
    gtk_widget_show_all(box);
    return btn;
}

static GtkWidget *make_menu_item_with_icon(const gchar *icon_name, const gchar *label_text) {
    GtkWidget *item = gtk_menu_item_new();
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);

    GtkIconTheme *theme = gtk_icon_theme_get_default();
    if (icon_name && theme && gtk_icon_theme_has_icon(theme, icon_name)) {
        GtkWidget *img = gtk_image_new_from_icon_name(icon_name, GTK_ICON_SIZE_MENU);
        gtk_box_pack_start(GTK_BOX(box), img, FALSE, FALSE, 0);
    }

    GtkWidget *lbl = gtk_label_new(label_text);
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0);
    gtk_box_pack_start(GTK_BOX(box), lbl, TRUE, TRUE, 0);

    gtk_container_add(GTK_CONTAINER(item), box);
    return item;
}

static void set_button_icon_label(GtkWidget *btn, const gchar *icon_name, const gchar *label_text) {
    if (!btn) return;
    GtkWidget *img = g_object_get_data(G_OBJECT(btn), "icon-widget");
    GtkWidget *lbl = g_object_get_data(G_OBJECT(btn), "label-widget");

    if (img && GTK_IS_IMAGE(img) && icon_name) {
        gtk_image_set_from_icon_name(GTK_IMAGE(img), icon_name, GTK_ICON_SIZE_SMALL_TOOLBAR);
    }
    if (lbl && GTK_IS_LABEL(lbl) && label_text) {
        gtk_label_set_text(GTK_LABEL(lbl), label_text);
    } else if (label_text) {
        gtk_button_set_label(GTK_BUTTON(btn), label_text);
    }
}

/* --- Minireproductor al minimizar --- */
static void sync_mini_player_ui(AppData *app) {
    if (!app) return;

    const gchar *icon = app->is_playing ? "media-playback-pause" : "media-playback-start";
    const gchar *label = app->is_playing ? "Pause" : "Play";

    if (app->play_pause_btn) {
        set_button_icon_label(app->play_pause_btn, icon, label);
    }
    if (app->mini_play_pause_btn) {
        set_button_icon_label(app->mini_play_pause_btn, icon, label);
    }

    if (app->mini_track_label) {
        gchar *txt = NULL;
        if (app->current_title && *app->current_title) {
            if (app->current_artist && *app->current_artist) {
                txt = g_strdup_printf("%s - %s", app->current_artist, app->current_title);
            } else {
                txt = g_strdup(app->current_title);
            }
        } else {
            txt = g_strdup(app->is_playing ? "Reproduciendo..." : "Sin pista activa");
        }
        gtk_label_set_text(GTK_LABEL(app->mini_track_label), txt);
        gtk_widget_set_tooltip_text(GTK_WIDGET(app->mini_track_label), txt);
        g_free(txt);
    }

    if (!app->is_playing && (!app->current_title || !*app->current_title)) {
        set_shared_progress_fraction(app, 0.0, "0%");
    }
}

static void on_mini_restore_clicked(GtkWidget *btn, gpointer user_data) {
    (void)btn;
    restore_main_window((AppData *)user_data);
}

static gboolean on_mini_delete_event(GtkWidget *widget, GdkEvent *event, gpointer user_data) {
    (void)widget; (void)event;
    restore_main_window((AppData *)user_data);
    return TRUE;
}

static void build_mini_player_window(AppData *app) {
    if (app->mini_window) return;

    GtkWidget *mw = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(mw), APP_NAME " - Mini");
    gtk_window_set_default_size(GTK_WINDOW(mw), 410, 72);
    gtk_window_set_resizable(GTK_WINDOW(mw), FALSE);
    gtk_window_set_skip_taskbar_hint(GTK_WINDOW(mw), TRUE);
    gtk_window_set_keep_above(GTK_WINDOW(mw), TRUE);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_set_border_width(GTK_CONTAINER(root), 6);
    gtk_container_add(GTK_CONTAINER(mw), root);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_box_pack_start(GTK_BOX(root), box, FALSE, FALSE, 0);

    GtkWidget *stop_btn = make_icon_button("media-playback-stop", NULL);
    GtkWidget *prev_btn = make_icon_button("media-skip-backward", NULL);
    app->mini_play_pause_btn = make_icon_button("media-playback-start", NULL);
    GtkWidget *next_btn = make_icon_button("media-skip-forward", NULL);

    app->mini_track_label = gtk_label_new("Sin pista activa");
    gtk_label_set_ellipsize(GTK_LABEL(app->mini_track_label), PANGO_ELLIPSIZE_END);
    gtk_label_set_xalign(GTK_LABEL(app->mini_track_label), 0.0);

    GtkWidget *restore_btn = make_icon_button("view-restore", "Restaurar");

    gtk_box_pack_start(GTK_BOX(box), stop_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), prev_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), app->mini_play_pause_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), next_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), app->mini_track_label, TRUE, TRUE, 6);
    gtk_box_pack_end(GTK_BOX(box), restore_btn, FALSE, FALSE, 0);

    app->mini_progress_bar = gtk_progress_bar_new();
    gtk_widget_set_size_request(app->mini_progress_bar, -1, 8);
    gtk_style_context_add_class(gtk_widget_get_style_context(app->mini_progress_bar), "neon-progress");
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(app->mini_progress_bar), 0.0);
    gtk_box_pack_start(GTK_BOX(root), app->mini_progress_bar, FALSE, FALSE, 0);

    extern void on_prev_clicked(GtkWidget *button, gpointer user_data);
    extern void on_next_clicked(GtkWidget *button, gpointer user_data);
    extern void on_play_pause_clicked(GtkWidget *button, gpointer user_data);

    g_signal_connect(stop_btn, "clicked", G_CALLBACK(on_stop_clicked), app);
    g_signal_connect(prev_btn, "clicked", G_CALLBACK(on_prev_clicked), app);
    g_signal_connect(app->mini_play_pause_btn, "clicked", G_CALLBACK(on_play_pause_clicked), app);
    g_signal_connect(next_btn, "clicked", G_CALLBACK(on_next_clicked), app);
    g_signal_connect(restore_btn, "clicked", G_CALLBACK(on_mini_restore_clicked), app);
    g_signal_connect(mw, "delete-event", G_CALLBACK(on_mini_delete_event), app);

    app->mini_window = mw;
}

static void show_mini_player(AppData *app) {
    if (!app->mini_window) build_mini_player_window(app);
    sync_mini_player_ui(app);

    GdkDisplay *display = gdk_display_get_default();
    GdkMonitor *monitor = display ? gdk_display_get_primary_monitor(display) : NULL;
    if (monitor) {
        GdkRectangle geom;
        gdk_monitor_get_geometry(monitor, &geom);
        gtk_window_move(GTK_WINDOW(app->mini_window), geom.x + geom.width - 435, geom.y + geom.height - 125);
    }

    gtk_widget_show_all(app->mini_window);
    gtk_window_present(GTK_WINDOW(app->mini_window));
}

static void restore_main_window(AppData *app) {
    if (app->mini_window) {
        gtk_widget_hide(app->mini_window);
    }
    if (app->window) {
        app->restoring_from_mini = TRUE;
        gtk_window_deiconify(GTK_WINDOW(app->window));
        gtk_widget_show(app->window);
        gtk_window_present(GTK_WINDOW(app->window));
        app->restoring_from_mini = FALSE;
    }
}

static gboolean on_window_state_event(GtkWidget *widget, GdkEventWindowState *event, gpointer user_data) {
    (void)widget;
    AppData *app = (AppData *)user_data;
    if (app->restoring_from_mini) return FALSE;

    if (event->changed_mask & GDK_WINDOW_STATE_ICONIFIED) {
        if (event->new_window_state & GDK_WINDOW_STATE_ICONIFIED) {
            show_mini_player(app);
        } else if (app->mini_window) {
            gtk_widget_hide(app->mini_window);
        }
    }
    return FALSE;
}

/* --- Marquesina azul de canción activa en playlists --- */
static void redraw_all_playlists(AppData *app) {
    if (!app || !app->tabs) return;
    for (guint i = 0; i < app->tabs->len; i++) {
        PlaylistTab *tab = g_ptr_array_index(app->tabs, i);
        if (tab && tab->tree_view) {
            gtk_widget_queue_draw(tab->tree_view);
        }
    }
}

static void active_track_cell_data_func(GtkTreeViewColumn *column,
                                        GtkCellRenderer *renderer,
                                        GtkTreeModel *model,
                                        GtkTreeIter *iter,
                                        gpointer user_data) {
    (void)column;
    CellColorCtx *ctx = (CellColorCtx *)user_data;
    AppData *app = ctx->app;

    gchar *text = NULL;
    gtk_tree_model_get(model, iter, ctx->col_idx, &text, -1);
    g_object_set(renderer, "text", text ? text : "", NULL);
    g_free(text);

    gboolean is_active = FALSE;
    if (app && app->current_track_path && app->tabs &&
        app->active_play_tab >= 0 && (guint)app->active_play_tab < app->tabs->len) {
        PlaylistTab *playing_tab = g_ptr_array_index(app->tabs, (guint)app->active_play_tab);
        if (playing_tab == ctx->tab) {
            GtkTreePath *row_path = gtk_tree_model_get_path(model, iter);
            if (row_path) {
                is_active = (gtk_tree_path_compare(row_path, app->current_track_path) == 0);
                gtk_tree_path_free(row_path);
            }
        }
    }

    if (is_active) {
        g_object_set(renderer,
                     "cell-background-rgba", &app->active_track_bg,
                     "foreground-rgba", &app->active_track_color,
                     "weight", 700,
                     NULL);
    } else {
        g_object_set(renderer,
                     "cell-background-set", FALSE,
                     "foreground-set", FALSE,
                     "weight", 400,
                     NULL);
    }
}

/* --- Temas claro / oscuro --- */
static void apply_theme(AppData *app, gboolean dark) {
    app->dark_theme = dark;

    const gchar *css_progress_common =
        "progressbar.neon-progress trough {"
        "  min-height: 12px; border-radius: 5px;"
        "  background-color: #101512; border: 1px solid #1f3325;"
        "}"
        "progressbar.neon-progress progress {"
        "  min-height: 12px; border-radius: 5px;"
        "  background-color: #39ff14;"
        "  box-shadow: 0 0 8px rgba(57, 255, 20, 0.85);"
        "}"
        ".karaoke-stage {"
        "  background-color: #090c12;"
        "  border-radius: 8px;"
        "  border: 1px solid #1e293b;"
        "}"
        ".karaoke-now { color: #39ff14; font-weight: 800; }"
        ".karaoke-next { color: #94a3b8; font-weight: 600; }"
        ".karaoke-line { color: #64748b; padding: 3px 6px; }"
        ".karaoke-line-active { color: #ffffff; background-color: rgba(57, 255, 20, 0.16); border-radius: 6px; font-weight: 700; }"
        ".karaoke-fs-bg { background-color: #06080d; }"
        ".karaoke-fs-header { color: #cbd5e1; }"
        ".karaoke-fs-now { color: #39ff14; font-weight: 800; }"
        ".karaoke-fs-next { color: #94a3b8; font-weight: 600; }"
        ".karaoke-fs-line { color: #475569; padding: 6px 14px; }"
        ".karaoke-fs-line-active { color: #ffffff; background-color: rgba(57, 255, 20, 0.18); border-radius: 10px; font-weight: 800; }";

    const gchar *css_progress_light =
        "progressbar.neon-progress text {"
        "  font-size: 10px; font-weight: 700; color: #0c140d;"
        "}";

    const gchar *css_progress_dark =
        "progressbar.neon-progress text {"
        "  font-size: 10px; font-weight: 700; color: #ffffff;"
        "}";

    const gchar *css_light =
        "window, dialog { background-color: #f4f5f7; color: #1b1f24; }"
        "menubar, menu, menuitem { background-color: #ebedf0; color: #1b1f24; }"
        "menubar > menuitem:hover, menu > menuitem:hover { background-color: #0b57d0; color: #ffffff; }"
        "toolbar, box, notebook > header { background-color: #ebedf0; color: #1b1f24; }"
        "notebook > header > tab { background-color: #dfe3e8; color: #2b3036; padding: 4px 10px; }"
        "notebook > header > tab:checked { background-color: #ffffff; color: #0b57d0; font-weight: 600; }"
        "treeview, textview, textview text { background-color: #ffffff; color: #1b1f24; }"
        "treeview.view row { border-bottom: 1px solid rgba(27, 31, 36, 0.14); }"
        "treeview header button { background-color: #e6e9ee; color: #1b1f24; }"
        "button { background-color: #ffffff; color: #1b1f24; border-color: #c8ced6; }"
        "label { color: #1b1f24; }";

    const gchar *css_dark =
        "window, dialog { background-color: #181a1f; color: #e6e8ec; }"
        "menubar, menu, menuitem { background-color: #20232a; color: #e6e8ec; }"
        "menubar > menuitem:hover, menu > menuitem:hover { background-color: #3b69b8; color: #ffffff; }"
        "toolbar, box, notebook > header { background-color: #20232a; color: #e6e8ec; }"
        "notebook > header > tab { background-color: #252932; color: #b5bac4; padding: 4px 10px; }"
        "notebook > header > tab:checked { background-color: #181a1f; color: #7cacf8; font-weight: 600; }"
        "treeview, textview, textview text { background-color: #121418; color: #e6e8ec; }"
        "treeview.view row { border-bottom: 1px solid rgba(230, 232, 236, 0.16); }"
        "treeview header button { background-color: #242832; color: #e6e8ec; }"
        "button { background-color: #282c36; color: #e6e8ec; border-color: #3d4352; }"
        "label { color: #e6e8ec; }";

    gchar *full_css = g_strconcat(
        dark ? css_dark : css_light, "\n",
        css_progress_common, "\n",
        dark ? css_progress_dark : css_progress_light,
        NULL
    );
    gtk_css_provider_load_from_data(app->theme_provider, full_css, -1, NULL);
    g_free(full_css);

    GtkSettings *settings = gtk_settings_get_default();
    if (settings) {
        g_object_set(settings, "gtk-application-prefer-dark-theme", dark, NULL);
    }

    gdk_rgba_parse(&app->active_track_bg, dark ? "#2b5ca8" : "#1a73e8");
    gdk_rgba_parse(&app->active_track_color, "#ffffff");
    redraw_all_playlists(app);

    if (app->theme_btn) {
        set_button_icon_label(app->theme_btn,
                              dark ? "weather-clear" : "weather-clear-night",
                              dark ? "Light" : "Dark");
    }
}

static void on_theme_toggle_clicked(GtkWidget *widget, gpointer user_data) {
    (void)widget;
    AppData *app = (AppData *)user_data;
    apply_theme(app, !app->dark_theme);
}

/* --- Carga de icono de la aplicación (Acerca de y Ventana) --- */
static GdkPixbuf *load_app_icon(int size) {
    const char *candidates[] = {
        "ultrabar2026.png",
        "./icons/ultrabar2026.png",
        "/usr/share/pixmaps/ultrabar2026.png",
        "/usr/share/icons/hicolor/256x256/apps/ultrabar2026.png",
        "/usr/share/icons/hicolor/128x128/apps/ultrabar2026.png",
        "/usr/share/ultrabar2026/ultrabar2026.png",
        NULL
    };
    GdkPixbuf *pix = NULL;

    /* 1. Intentar cargar desde la misma carpeta del ejecutable */
    gchar *exe_path = g_file_read_link("/proc/self/exe", NULL);
    if (exe_path) {
        gchar *exe_dir = g_path_get_dirname(exe_path);
        gchar *local_icon = g_build_filename(exe_dir, "ultrabar2026.png", NULL);
        if (g_file_test(local_icon, G_FILE_TEST_EXISTS)) {
            pix = (size > 0)
                ? gdk_pixbuf_new_from_file_at_scale(local_icon, size, size, TRUE, NULL)
                : gdk_pixbuf_new_from_file(local_icon, NULL);
        }
        g_free(local_icon);
        g_free(exe_dir);
        g_free(exe_path);
    }

    if (pix) return pix;

    /* 2. Buscar en rutas de respaldo del sistema Linux */
    for (int i = 0; candidates[i] != NULL; i++) {
        if (g_file_test(candidates[i], G_FILE_TEST_EXISTS)) {
            pix = (size > 0)
                ? gdk_pixbuf_new_from_file_at_scale(candidates[i], size, size, TRUE, NULL)
                : gdk_pixbuf_new_from_file(candidates[i], NULL);
            if (pix) return pix;
        }
    }
    return NULL;
}

/* --- Acerca de --- */
static void on_about_clicked(GtkWidget *widget, gpointer user_data) {
    (void)widget;
    AppData *app = (AppData *)user_data;

    GtkWidget *dialog = gtk_about_dialog_new();
    gtk_window_set_transient_for(GTK_WINDOW(dialog), GTK_WINDOW(app->window));
    gtk_about_dialog_set_program_name(GTK_ABOUT_DIALOG(dialog), APP_NAME);
    gtk_about_dialog_set_version(GTK_ABOUT_DIALOG(dialog), APP_VERSION);
    gtk_about_dialog_set_comments(
        GTK_ABOUT_DIALOG(dialog),
        "Reproductor de audio GTK3 + GStreamer + libcurl con menú estilo Geany, "
        "pestañas editables, ecualizador de 10 bandas, karaoke sincronizado en pantalla completa "
        "y 23 modos de visualización."
    );
    gtk_about_dialog_set_copyright(
        GTK_ABOUT_DIALOG(dialog),
        "Desarrollado por Alan Rodriguez <taketoalan@gmail.com> @Gemini Ai"
    );

    const gchar *authors[] = {
        "Alan Rodriguez <taketoalan@gmail.com>",
        "@Gemini Ai",
        NULL
    };
    gtk_about_dialog_set_authors(GTK_ABOUT_DIALOG(dialog), authors);

    GdkPixbuf *logo = load_app_icon(128);
    if (logo) {
        gtk_about_dialog_set_logo(GTK_ABOUT_DIALOG(dialog), logo);
        g_object_unref(logo);
    } else {
        gtk_about_dialog_set_logo_icon_name(GTK_ABOUT_DIALOG(dialog), "audio-x-generic");
    }

    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

/* --- Red / HTTP (libcurl) --- */
static size_t on_curl_write(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t total = size * nmemb;
    CurlBuffer *buf = (CurlBuffer *)userp;
    gchar *ptr = g_realloc(buf->data, buf->size + total + 1);
    if (!ptr) return 0;
    buf->data = ptr;
    memcpy(buf->data + buf->size, contents, total);
    buf->size += total;
    buf->data[buf->size] = '\0';
    return total;
}

static gboolean http_get_bytes(const gchar *url, CurlBuffer *out_buf) {
    CURL *curl = curl_easy_init();
    if (!curl) return FALSE;

    struct curl_slist *headers = curl_slist_append(NULL, "User-Agent: Ultrabar2026/1.21 (Linux GTK3)");
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, on_curl_write);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, out_buf);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 8L);

    CURLcode res = curl_easy_perform(curl);
    long http_code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    return (res == CURLE_OK && http_code == 200 && out_buf->data && out_buf->size > 0);
}

static gchar *json_extract_string_field(const gchar *json, const gchar *key) {
    if (!json || !key) return NULL;
    gchar *pattern = g_strdup_printf("\"%s\"", key);
    const gchar *pos = strstr(json, pattern);
    g_free(pattern);
    if (!pos) return NULL;

    pos = strchr(pos, ':');
    if (!pos) return NULL;
    pos++;
    while (*pos == ' ' || *pos == '\t') pos++;

    if (g_str_has_prefix(pos, "null")) return NULL;
    if (*pos != '"') return NULL;
    pos++;

    GString *out = g_string_new(NULL);
    for (; *pos != '\0'; pos++) {
        if (*pos == '"') break;
        if (*pos == '\\' && pos[1] != '\0') {
            pos++;
            switch (*pos) {
                case 'n':  g_string_append_c(out, '\n'); break;
                case 'r':  g_string_append_c(out, '\r'); break;
                case 't':  g_string_append_c(out, '\t'); break;
                case '\\': g_string_append_c(out, '\\'); break;
                case '"':  g_string_append_c(out, '"');  break;
                default:   g_string_append_c(out, *pos); break;
            }
        } else {
            g_string_append_c(out, *pos);
        }
    }
    return g_string_free(out, FALSE);
}

/* --- Carátulas desde internet (iTunes Search API + caché local) --- */
static gchar *build_cover_cache_path(const gchar *artist, const gchar *album, const gchar *title) {
    gchar *cache_dir = g_build_filename(g_get_user_cache_dir(), "ultrabar2026", "covers", NULL);
    g_mkdir_with_parents(cache_dir, 0755);

    gchar *raw_key = g_strdup_printf("%s|%s|%s",
                                     artist ? artist : "",
                                     album ? album : "",
                                     title ? title : "");
    gchar *checksum = g_compute_checksum_for_string(G_CHECKSUM_MD5, raw_key, -1);
    gchar *path = g_build_filename(cache_dir, checksum, NULL);
    gchar *with_ext = g_strconcat(path, ".jpg", NULL);

    g_free(path);
    g_free(checksum);
    g_free(raw_key);
    g_free(cache_dir);
    return with_ext;
}

static GdkPixbuf *fetch_cover_online(const gchar *artist, const gchar *album, const gchar *title) {
    const gchar *query_text = (album && *album) ? album : title;
    if (!query_text || !*query_text) return NULL;

    gchar *cache_path = build_cover_cache_path(artist, album, title);
    if (g_file_test(cache_path, G_FILE_TEST_EXISTS)) {
        GdkPixbuf *cached = gdk_pixbuf_new_from_file_at_scale(cache_path, 260, 260, TRUE, NULL);
        g_free(cache_path);
        if (cached) return cached;
    }

    gchar *term = (artist && *artist)
        ? g_strdup_printf("%s %s", artist, query_text)
        : g_strdup(query_text);
    gchar *esc = g_uri_escape_string(term, NULL, TRUE);
    gchar *api_url = g_strdup_printf(
        "https://itunes.apple.com/search?term=%s&media=music&entity=album&limit=1",
        esc
    );
    g_free(term);
    g_free(esc);

    CurlBuffer json_buf = {0};
    GdkPixbuf *result_pix = NULL;

    if (http_get_bytes(api_url, &json_buf)) {
        gchar *art_url = json_extract_string_field(json_buf.data, "artworkUrl100");
        if (art_url) {
            GRegex *re = g_regex_new("100x100bb", 0, 0, NULL);
            gchar *hi_res = re ? g_regex_replace_literal(re, art_url, -1, 0, "600x600bb", 0, NULL)
                               : g_strdup(art_url);
            if (re) g_regex_unref(re);

            CurlBuffer img_buf = {0};
            if (http_get_bytes(hi_res, &img_buf)) {
                g_file_set_contents(cache_path, img_buf.data, (gssize)img_buf.size, NULL);
                GInputStream *stream = g_memory_input_stream_new_from_data(img_buf.data, img_buf.size, NULL);
                GdkPixbuf *raw = gdk_pixbuf_new_from_stream(stream, NULL, NULL);
                if (raw) {
                    result_pix = gdk_pixbuf_scale_simple(raw, 260, 260, GDK_INTERP_BILINEAR);
                    g_object_unref(raw);
                }
                g_object_unref(stream);
            }
            g_free(img_buf.data);
            g_free(hi_res);
            g_free(art_url);
        }
    }

    g_free(json_buf.data);
    g_free(api_url);
    g_free(cache_path);
    return result_pix;
}

/* --- Búsqueda de letras en internet (LRCLIB) --- */
static gchar *fetch_lyrics_online(const gchar *artist, const gchar *title) {
    if (!title || !*title) return NULL;

    gchar *esc_title = g_uri_escape_string(title, NULL, TRUE);
    gchar *esc_artist = g_uri_escape_string((artist && *artist) ? artist : "", NULL, TRUE);
    gchar *url = g_strdup_printf(
        "https://lrclib.net/api/get?artist_name=%s&track_name=%s",
        esc_artist, esc_title
    );
    g_free(esc_title);
    g_free(esc_artist);

    CurlBuffer buf = {0};
    if (!http_get_bytes(url, &buf)) {
        g_free(url);
        g_free(buf.data);
        return NULL;
    }
    g_free(url);

    gchar *lyrics = json_extract_string_field(buf.data, "syncedLyrics");
    if (!lyrics || !*lyrics) {
        g_free(lyrics);
        lyrics = json_extract_string_field(buf.data, "plainLyrics");
    }
    g_free(buf.data);
    return lyrics;
}

/* --- Karaoke LRC sincronizado + Pantalla completa --- */
static void clear_lyric_lines(AppData *app) {
    if (!app->lyric_lines) {
        app->lyric_lines = g_array_new(FALSE, FALSE, sizeof(LyricLine));
    }
    for (guint i = 0; i < app->lyric_lines->len; i++) {
        LyricLine *ln = &g_array_index(app->lyric_lines, LyricLine, i);
        g_free(ln->text);
    }
    g_array_set_size(app->lyric_lines, 0);
    app->active_lyric_idx = -1;
}

static gint cmp_lyric_lines(gconstpointer a, gconstpointer b) {
    const LyricLine *la = (const LyricLine *)a;
    const LyricLine *lb = (const LyricLine *)b;
    if (la->time_ms < lb->time_ms) return -1;
    if (la->time_ms > lb->time_ms) return 1;
    return 0;
}

static void clear_container_children(GtkWidget *container) {
    if (!container || !GTK_IS_CONTAINER(container)) return;
    GList *children = gtk_container_get_children(GTK_CONTAINER(container));
    for (GList *l = children; l != NULL; l = l->next) {
        gtk_widget_destroy(GTK_WIDGET(l->data));
    }
    g_list_free(children);
}

static void rebuild_karaoke_lists(AppData *app) {
    if (app->karaoke_rows) g_ptr_array_set_size(app->karaoke_rows, 0);
    if (app->karaoke_fs_rows) g_ptr_array_set_size(app->karaoke_fs_rows, 0);

    clear_container_children(app->karaoke_list_box);
    clear_container_children(app->lyrics_fs_list_box);

    if (!app->lyric_lines || app->lyric_lines->len == 0) {
        GtkWidget *empty = gtk_label_new("Sin marcas de tiempo LRC. Usa el modo editor o 'Buscar letra'.");
        gtk_label_set_line_wrap(GTK_LABEL(empty), TRUE);
        gtk_box_pack_start(GTK_BOX(app->karaoke_list_box), empty, FALSE, FALSE, 8);
        gtk_widget_show_all(app->karaoke_list_box);

        if (app->lyrics_fs_list_box) {
            GtkWidget *empty_fs = gtk_label_new("Sin letra sincronizada (.lrc) disponible para esta pista.");
            gtk_style_context_add_class(gtk_widget_get_style_context(empty_fs), "karaoke-fs-line");
            gtk_box_pack_start(GTK_BOX(app->lyrics_fs_list_box), empty_fs, FALSE, FALSE, 12);
            gtk_widget_show_all(app->lyrics_fs_list_box);
        }
        if (app->karaoke_now_label) gtk_label_set_text(GTK_LABEL(app->karaoke_now_label), "♪ Karaoke listo ♪");
        if (app->karaoke_next_label) gtk_label_set_text(GTK_LABEL(app->karaoke_next_label), "");
        if (app->lyrics_fs_now) gtk_label_set_text(GTK_LABEL(app->lyrics_fs_now), "♪ Karaoke listo ♪");
        if (app->lyrics_fs_next) gtk_label_set_text(GTK_LABEL(app->lyrics_fs_next), "");
        return;
    }

    for (guint i = 0; i < app->lyric_lines->len; i++) {
        LyricLine *ln = &g_array_index(app->lyric_lines, LyricLine, i);

        GtkWidget *lbl = gtk_label_new(ln->text);
        gtk_label_set_line_wrap(GTK_LABEL(lbl), TRUE);
        gtk_label_set_justify(GTK_LABEL(lbl), GTK_JUSTIFY_CENTER);
        gtk_style_context_add_class(gtk_widget_get_style_context(lbl), "karaoke-line");
        gtk_box_pack_start(GTK_BOX(app->karaoke_list_box), lbl, FALSE, FALSE, 2);
        if (app->karaoke_rows) g_ptr_array_add(app->karaoke_rows, lbl);

        if (app->lyrics_fs_list_box) {
            GtkWidget *fs_lbl = gtk_label_new(ln->text);
            gtk_label_set_line_wrap(GTK_LABEL(fs_lbl), TRUE);
            gtk_label_set_justify(GTK_LABEL(fs_lbl), GTK_JUSTIFY_CENTER);
            PangoAttrList *attrs = pango_attr_list_new();
            pango_attr_list_insert(attrs, pango_attr_scale_new(1.55));
            gtk_label_set_attributes(GTK_LABEL(fs_lbl), attrs);
            pango_attr_list_unref(attrs);
            gtk_style_context_add_class(gtk_widget_get_style_context(fs_lbl), "karaoke-fs-line");
            gtk_box_pack_start(GTK_BOX(app->lyrics_fs_list_box), fs_lbl, FALSE, FALSE, 4);
            if (app->karaoke_fs_rows) g_ptr_array_add(app->karaoke_fs_rows, fs_lbl);
        }
    }

    gtk_widget_show_all(app->karaoke_list_box);
    if (app->lyrics_fs_list_box) gtk_widget_show_all(app->lyrics_fs_list_box);
}

static void parse_and_set_lyrics(AppData *app, const gchar *raw_lyrics) {
    clear_lyric_lines(app);

    if (!raw_lyrics || !*raw_lyrics) {
        rebuild_karaoke_lists(app);
        return;
    }

    gchar **lines = g_strsplit(raw_lyrics, "\n", -1);
    gboolean found_synced = FALSE;

    for (gint i = 0; lines[i] != NULL; i++) {
        gchar *line = g_strstrip(lines[i]);
        if (*line == '[') {
            int mm = 0, ss = 0, cs = 0;
            const gchar *close_br = strchr(line, ']');
            if (close_br && sscanf(line, "[%d:%d.%d", &mm, &ss, &cs) >= 2) {
                gint64 ms = ((gint64)mm * 60 + ss) * 1000 + cs * 10;
                const gchar *text = g_strchug((gchar *)(close_br + 1));
                if (*text != '\0') {
                    LyricLine item = { .time_ms = ms, .text = g_strdup(text) };
                    g_array_append_val(app->lyric_lines, item);
                    found_synced = TRUE;
                }
            }
        }
    }
    g_strfreev(lines);

    if (found_synced) {
        g_array_sort(app->lyric_lines, cmp_lyric_lines);
    }

    rebuild_karaoke_lists(app);
    update_karaoke_sync(app, 0);
}

static void scroll_widget_to_row(GtkWidget *scrolled, GtkWidget *row) {
    if (!scrolled || !row || !GTK_IS_SCROLLED_WINDOW(scrolled)) return;
    GtkAllocation s_alloc, r_alloc;
    gtk_widget_get_allocation(scrolled, &s_alloc);
    gtk_widget_get_allocation(row, &r_alloc);
    if (s_alloc.height <= 0 || r_alloc.height <= 0) return;

    GtkAdjustment *vadj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(scrolled));
    if (!vadj) return;

    gdouble target = (gdouble)r_alloc.y - (gdouble)s_alloc.height * 0.42 + (gdouble)r_alloc.height * 0.5;
    target = CLAMP(target, gtk_adjustment_get_lower(vadj),
                   MAX(gtk_adjustment_get_lower(vadj), gtk_adjustment_get_upper(vadj) - gtk_adjustment_get_page_size(vadj)));
    gtk_adjustment_set_value(vadj, target);
}

static void update_karaoke_sync(AppData *app, gint64 position_ms) {
    if (!app) return;

    gchar *header_txt = g_strdup_printf(
        "%s — %s",
        (app->current_artist && *app->current_artist) ? app->current_artist : "Artista desconocido",
        (app->current_title && *app->current_title) ? app->current_title : "Sin título"
    );
    if (app->lyrics_fs_header) {
        gtk_label_set_text(GTK_LABEL(app->lyrics_fs_header), header_txt);
    }
    g_free(header_txt);

    if (!app->lyric_lines || app->lyric_lines->len == 0) return;

    gint active = -1;
    for (guint i = 0; i < app->lyric_lines->len; i++) {
        LyricLine *ln = &g_array_index(app->lyric_lines, LyricLine, i);
        if (ln->time_ms <= position_ms) {
            active = (gint)i;
        } else {
            break;
        }
    }

    if (active == app->active_lyric_idx) return;
    app->active_lyric_idx = active;

    const gchar *now_txt = (active >= 0)
        ? g_array_index(app->lyric_lines, LyricLine, (guint)active).text
        : "♪ Preparando letra... ♪";
    const gchar *next_txt = (active + 1 >= 0 && (guint)(active + 1) < app->lyric_lines->len)
        ? g_array_index(app->lyric_lines, LyricLine, (guint)(active + 1)).text
        : "";

    if (app->karaoke_now_label) gtk_label_set_text(GTK_LABEL(app->karaoke_now_label), now_txt);
    if (app->karaoke_next_label) gtk_label_set_text(GTK_LABEL(app->karaoke_next_label), next_txt);
    if (app->lyrics_fs_now) gtk_label_set_text(GTK_LABEL(app->lyrics_fs_now), now_txt);
    if (app->lyrics_fs_next) gtk_label_set_text(GTK_LABEL(app->lyrics_fs_next), next_txt);

    if (app->karaoke_rows) {
        for (guint i = 0; i < app->karaoke_rows->len; i++) {
            GtkWidget *row = g_ptr_array_index(app->karaoke_rows, i);
            GtkStyleContext *ctx = gtk_widget_get_style_context(row);
            if ((gint)i == active) {
                gtk_style_context_add_class(ctx, "karaoke-line-active");
                scroll_widget_to_row(app->karaoke_scroll, row);
            } else {
                gtk_style_context_remove_class(ctx, "karaoke-line-active");
            }
        }
    }

    if (app->karaoke_fs_rows) {
        for (guint i = 0; i < app->karaoke_fs_rows->len; i++) {
            GtkWidget *row = g_ptr_array_index(app->karaoke_fs_rows, i);
            GtkStyleContext *ctx = gtk_widget_get_style_context(row);
            if ((gint)i == active) {
                gtk_style_context_add_class(ctx, "karaoke-fs-line-active");
                scroll_widget_to_row(app->lyrics_fs_scroll, row);
            } else {
                gtk_style_context_remove_class(ctx, "karaoke-fs-line-active");
            }
        }
    }
}

static void set_karaoke_mode(AppData *app, gboolean enabled) {
    app->karaoke_mode = enabled;
    if (app->karaoke_stack) {
        gtk_stack_set_visible_child_name(GTK_STACK(app->karaoke_stack),
                                         enabled ? "karaoke" : "editor");
    }
    if (app->karaoke_mode_btn) {
        set_button_icon_label(app->karaoke_mode_btn,
                              enabled ? "document-edit" : "media-playback-start",
                              enabled ? "Editor" : "Karaoke");
    }
    if (enabled && app->playbin) {
        gint64 cur = -1;
        if (gst_element_query_position(app->playbin, GST_FORMAT_TIME, &cur) && cur >= 0) {
            app->active_lyric_idx = -2;
            update_karaoke_sync(app, cur / GST_MSECOND);
        }
    }
}

static void on_karaoke_mode_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    AppData *app = (AppData *)user_data;
    set_karaoke_mode(app, !app->karaoke_mode);
}

static gboolean on_lyrics_fs_key_press(GtkWidget *widget, GdkEventKey *event, gpointer user_data) {
    (void)widget;
    AppData *app = (AppData *)user_data;
    if (event->keyval == GDK_KEY_Escape && app->lyrics_fullscreen) {
        toggle_lyrics_fullscreen(app);
        return TRUE;
    }
    return FALSE;
}

static gboolean on_lyrics_fs_delete(GtkWidget *widget, GdkEvent *event, gpointer user_data) {
    (void)widget; (void)event;
    AppData *app = (AppData *)user_data;
    if (app->lyrics_fullscreen) {
        toggle_lyrics_fullscreen(app);
    }
    return TRUE;
}

static void on_lyrics_fs_exit_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    AppData *app = (AppData *)user_data;
    if (app->lyrics_fullscreen) {
        toggle_lyrics_fullscreen(app);
    }
}

static void toggle_lyrics_fullscreen(AppData *app) {
    if (app->lyrics_fullscreen) {
        app->lyrics_fullscreen = FALSE;
        if (app->lyrics_fs_window) {
            GtkWidget *win = app->lyrics_fs_window;
            app->lyrics_fs_window = NULL;
            app->lyrics_fs_header = NULL;
            app->lyrics_fs_now = NULL;
            app->lyrics_fs_next = NULL;
            app->lyrics_fs_scroll = NULL;
            app->lyrics_fs_list_box = NULL;
            if (app->karaoke_fs_rows) g_ptr_array_set_size(app->karaoke_fs_rows, 0);
            gtk_widget_destroy(win);
        }
        return;
    }

    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), APP_NAME " - Karaoke");
    gtk_window_set_decorated(GTK_WINDOW(win), FALSE);
    gtk_window_fullscreen(GTK_WINDOW(win));
    gtk_style_context_add_class(gtk_widget_get_style_context(win), "karaoke-fs-bg");

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_container_set_border_width(GTK_CONTAINER(root), 32);
    gtk_container_add(GTK_CONTAINER(win), root);

    GtkWidget *top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    app->lyrics_fs_header = gtk_label_new("Karaoke");
    gtk_label_set_xalign(GTK_LABEL(app->lyrics_fs_header), 0.0);
    gtk_style_context_add_class(gtk_widget_get_style_context(app->lyrics_fs_header), "karaoke-fs-header");
    GtkWidget *exit_btn = make_icon_button("view-restore", "Salir (Esc)");
    g_signal_connect(exit_btn, "clicked", G_CALLBACK(on_lyrics_fs_exit_clicked), app);
    gtk_box_pack_start(GTK_BOX(top), app->lyrics_fs_header, TRUE, TRUE, 0);
    gtk_box_pack_end(GTK_BOX(top), exit_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), top, FALSE, FALSE, 0);

    app->lyrics_fs_now = gtk_label_new("♪ Karaoke listo ♪");
    gtk_label_set_line_wrap(GTK_LABEL(app->lyrics_fs_now), TRUE);
    gtk_label_set_justify(GTK_LABEL(app->lyrics_fs_now), GTK_JUSTIFY_CENTER);
    PangoAttrList *now_attrs = pango_attr_list_new();
    pango_attr_list_insert(now_attrs, pango_attr_scale_new(2.4));
    gtk_label_set_attributes(GTK_LABEL(app->lyrics_fs_now), now_attrs);
    pango_attr_list_unref(now_attrs);
    gtk_style_context_add_class(gtk_widget_get_style_context(app->lyrics_fs_now), "karaoke-fs-now");
    gtk_box_pack_start(GTK_BOX(root), app->lyrics_fs_now, FALSE, FALSE, 6);

    app->lyrics_fs_next = gtk_label_new("");
    gtk_label_set_line_wrap(GTK_LABEL(app->lyrics_fs_next), TRUE);
    gtk_label_set_justify(GTK_LABEL(app->lyrics_fs_next), GTK_JUSTIFY_CENTER);
    PangoAttrList *next_attrs = pango_attr_list_new();
    pango_attr_list_insert(next_attrs, pango_attr_scale_new(1.5));
    gtk_label_set_attributes(GTK_LABEL(app->lyrics_fs_next), next_attrs);
    pango_attr_list_unref(next_attrs);
    gtk_style_context_add_class(gtk_widget_get_style_context(app->lyrics_fs_next), "karaoke-fs-next");
    gtk_box_pack_start(GTK_BOX(root), app->lyrics_fs_next, FALSE, FALSE, 4);

    app->lyrics_fs_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(app->lyrics_fs_scroll),
                                   GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    app->lyrics_fs_list_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_add(GTK_CONTAINER(app->lyrics_fs_scroll), app->lyrics_fs_list_box);
    gtk_box_pack_start(GTK_BOX(root), app->lyrics_fs_scroll, TRUE, TRUE, 8);

    g_signal_connect(win, "key-press-event", G_CALLBACK(on_lyrics_fs_key_press), app);
    g_signal_connect(win, "delete-event", G_CALLBACK(on_lyrics_fs_delete), app);

    app->lyrics_fs_window = win;
    app->lyrics_fullscreen = TRUE;

    rebuild_karaoke_lists(app);
    gint prev_active = app->active_lyric_idx;
    app->active_lyric_idx = -2;
    gint64 cur = 0;
    if (app->playbin && gst_element_query_position(app->playbin, GST_FORMAT_TIME, &cur) && cur >= 0) {
        update_karaoke_sync(app, cur / GST_MSECOND);
    } else {
        update_karaoke_sync(app, prev_active >= 0 ? 0 : -1);
    }

    gtk_widget_show_all(win);
    gtk_window_present(GTK_WINDOW(win));
}

static void on_lyrics_fullscreen_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    toggle_lyrics_fullscreen((AppData *)user_data);
}

/* --- Álbum y Letras --- */
static GdkPixbuf *load_cover_from_folder(const gchar *audio_path) {
    if (!audio_path) return NULL;
    gchar *dir = g_path_get_dirname(audio_path);
    const gchar *candidates[] = { "cover.jpg", "cover.png", "folder.jpg", "folder.png", "front.jpg", NULL };
    GdkPixbuf *pix = NULL;

    for (int i = 0; candidates[i] != NULL; i++) {
        gchar *candidate = g_build_filename(dir, candidates[i], NULL);
        if (g_file_test(candidate, G_FILE_TEST_EXISTS)) {
            pix = gdk_pixbuf_new_from_file_at_scale(candidate, 260, 260, TRUE, NULL);
            g_free(candidate);
            if (pix) break;
        }
        g_free(candidate);
    }
    g_free(dir);
    return pix;
}

static GdkPixbuf *extract_cover_from_tags(const GstTagList *tags) {
    if (!tags) return NULL;
    GstSample *sample = NULL;
    if (!gst_tag_list_get_sample(tags, GST_TAG_IMAGE, &sample) &&
        !gst_tag_list_get_sample(tags, GST_TAG_PREVIEW_IMAGE, &sample)) {
        return NULL;
    }

    GstBuffer *buf = gst_sample_get_buffer(sample);
    GstMapInfo map;
    GdkPixbuf *pix = NULL;

    if (buf && gst_buffer_map(buf, &map, GST_MAP_READ)) {
        GInputStream *stream = g_memory_input_stream_new_from_data(map.data, map.size, NULL);
        GdkPixbuf *raw = gdk_pixbuf_new_from_stream(stream, NULL, NULL);
        if (raw) {
            pix = gdk_pixbuf_scale_simple(raw, 260, 260, GDK_INTERP_BILINEAR);
            g_object_unref(raw);
        }
        g_object_unref(stream);
        gst_buffer_unmap(buf, &map);
    }
    gst_sample_unref(sample);
    return pix;
}

static gchar *build_lyrics_path(const gchar *audio_path) {
    if (!audio_path) return NULL;
    const gchar *dot = strrchr(audio_path, '.');
    gchar *base = dot ? g_strndup(audio_path, (gsize)(dot - audio_path)) : g_strdup(audio_path);
    gchar *lrc = g_strconcat(base, ".lrc", NULL);
    if (g_file_test(lrc, G_FILE_TEST_EXISTS)) {
        g_free(base);
        return lrc;
    }
    g_free(lrc);
    gchar *txt = g_strconcat(base, ".txt", NULL);
    g_free(base);
    return txt;
}

static void load_lyrics_for_track(AppData *app, const gchar *audio_path,
                                   const gchar *artist, const gchar *title) {
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->lyrics_view));
    gchar *lyrics_path = build_lyrics_path(audio_path);
    if (lyrics_path && g_file_test(lyrics_path, G_FILE_TEST_EXISTS)) {
        gchar *content = NULL;
        if (g_file_get_contents(lyrics_path, &content, NULL, NULL)) {
            gtk_text_buffer_set_text(buf, content, -1);
            parse_and_set_lyrics(app, content);
            g_free(content);
            g_free(lyrics_path);
            return;
        }
    }
    g_free(lyrics_path);

    gtk_text_buffer_set_text(buf, "Buscando letra en internet...", -1);
    clear_lyric_lines(app);
    rebuild_karaoke_lists(app);
    while (gtk_events_pending()) gtk_main_iteration();

    gchar *online = fetch_lyrics_online(artist, title);
    if (online && *online) {
        gtk_text_buffer_set_text(buf, online, -1);
        parse_and_set_lyrics(app, online);
    } else {
        gtk_text_buffer_set_text(buf, "No se encontró letra local ni en internet. Puedes escribirla o pulsar 'Buscar letra'.", -1);
        parse_and_set_lyrics(app, NULL);
    }
    g_free(online);
}

static void on_fetch_cover_clicked(GtkButton *button, gpointer user_data) {
    (void)button;
    AppData *app = (AppData *)user_data;
    gtk_label_set_text(GTK_LABEL(app->status_label), "Buscando carátula en internet...");
    while (gtk_events_pending()) gtk_main_iteration();

    GdkPixbuf *pix = fetch_cover_online(app->current_artist, app->current_album, app->current_title);
    if (pix) {
        gtk_image_set_from_pixbuf(GTK_IMAGE(app->cover_image), pix);
        g_object_unref(pix);
        gtk_label_set_text(GTK_LABEL(app->status_label), "Carátula descargada desde internet.");
    } else {
        gtk_label_set_text(GTK_LABEL(app->status_label), "No se encontró carátula online.");
    }
}

static void on_fetch_lyrics_clicked(GtkButton *button, gpointer user_data) {
    (void)button;
    AppData *app = (AppData *)user_data;
    if (!app->current_title || !*app->current_title) {
        gtk_label_set_text(GTK_LABEL(app->status_label), "No hay pista activa para buscar letra.");
        return;
    }

    gtk_label_set_text(GTK_LABEL(app->status_label), "Buscando letra en LRCLIB...");
    while (gtk_events_pending()) gtk_main_iteration();

    gchar *lyrics = fetch_lyrics_online(app->current_artist, app->current_title);
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->lyrics_view));
    if (lyrics && *lyrics) {
        gtk_text_buffer_set_text(buf, lyrics, -1);
        parse_and_set_lyrics(app, lyrics);
        set_karaoke_mode(app, TRUE);
        gtk_label_set_text(GTK_LABEL(app->status_label), "Letra descargada desde LRCLIB.");
    } else {
        gtk_label_set_text(GTK_LABEL(app->status_label), "No se encontró letra en internet.");
    }
    g_free(lyrics);
}

static void on_save_lyrics_clicked(GtkButton *button, gpointer user_data) {
    (void)button;
    AppData *app = (AppData *)user_data;
    if (!app->current_audio_path) {
        gtk_label_set_text(GTK_LABEL(app->status_label), "No hay pista activa para guardar letra.");
        return;
    }

    gchar *target = build_lyrics_path(app->current_audio_path);
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->lyrics_view));
    GtkTextIter start, end;
    gtk_text_buffer_get_bounds(buf, &start, &end);
    gchar *text = gtk_text_buffer_get_text(buf, &start, &end, FALSE);

    if (g_file_set_contents(target, text, -1, NULL)) {
        parse_and_set_lyrics(app, text);
        gchar *msg = g_strdup_printf("Letra guardada en %s", target);
        gtk_label_set_text(GTK_LABEL(app->status_label), msg);
        g_free(msg);
    }
    g_free(text);
    g_free(target);
}

static void update_album_and_lyrics(AppData *app, const gchar *uri, const gchar *artist,
                                    const gchar *album, const gchar *title, const GstTagList *tags) {
    g_free(app->current_audio_path);
    app->current_audio_path = g_filename_from_uri(uri, NULL, NULL);

    g_free(app->current_artist);
    app->current_artist = g_strdup(artist ? artist : "");

    g_free(app->current_album);
    app->current_album = g_strdup(album ? album : "");

    g_free(app->current_title);
    app->current_title = g_strdup(title ? title : "");

    GdkPixbuf *pix = extract_cover_from_tags(tags);
    if (!pix) pix = load_cover_from_folder(app->current_audio_path);
    if (!pix) pix = fetch_cover_online(app->current_artist, app->current_album, app->current_title);

    if (pix) {
        gtk_image_set_from_pixbuf(GTK_IMAGE(app->cover_image), pix);
        g_object_unref(pix);
    } else {
        gtk_image_set_from_icon_name(GTK_IMAGE(app->cover_image), "audio-x-generic", GTK_ICON_SIZE_DIALOG);
    }

    gchar *info = g_strdup_printf(
        "<b>%s</b>\n%s\n<i>%s</i>",
        (title && *title) ? title : "Sin título",
        (artist && *artist) ? artist : "Artista desconocido",
        (album && *album) ? album : "Álbum desconocido"
    );
    gtk_label_set_markup(GTK_LABEL(app->cover_info_label), info);
    g_free(info);

    sync_mini_player_ui(app);
    load_lyrics_for_track(app, app->current_audio_path, app->current_artist, app->current_title);
}

/* --- Visualizaciones --- */
static void hsv_to_rgb(double h, double s, double v, double *r, double *g, double *b) {
    h = fmod(h, 1.0);
    if (h < 0.0) h += 1.0;
    double i = floor(h * 6.0);
    double f = h * 6.0 - i;
    double p = v * (1.0 - s);
    double q = v * (1.0 - f * s);
    double t = v * (1.0 - (1.0 - f) * s);

    switch ((int)i % 6) {
        case 0: *r = v; *g = t; *b = p; break;
        case 1: *r = q; *g = v; *b = p; break;
        case 2: *r = p; *g = v; *b = t; break;
        case 3: *r = p; *g = q; *b = v; break;
        case 4: *r = t; *g = p; *b = v; break;
        default:*r = v; *g = p; *b = q; break;
    }
}

static void draw_noiz2sa(cairo_t *cr, double w, double h,
                          AppData *app, double bass, double mid, double treble) {
    double cx = w * 0.5, cy = h * 0.5;
    double hue = fmod(app->vis_phase * 0.045 + mid * 0.25, 1.0);

    cairo_set_source_rgba(cr, 0.01, 0.01, 0.03, 0.28);
    cairo_rectangle(cr, 0, 0, w, h);
    cairo_fill(cr);

    int rings = 6;
    for (int r = 1; r <= rings; r++) {
        int bullets = 18 + r * 4;
        double base_rad = fmod(app->vis_phase * (1.2 + bass * 3.0) + r * 38.0, MIN(w, h) * 0.55);
        double rot = app->vis_phase * (r % 2 ? 0.14 : -0.11);

        for (int i = 0; i < bullets; i++) {
            double ang = rot + (2.0 * G_PI * i) / bullets;
            int b = (i + r * 5) % VIS_BARS;
            double amp = app->vis_bars[b];
            double bx = cx + cos(ang) * (base_rad + amp * 18.0);
            double by = cy + sin(ang) * (base_rad + amp * 18.0);
            double br = 2.4 + amp * (4.5 + bass * 4.0);

            double cr_col, cg_col, cb_col;
            hsv_to_rgb(fmod(hue + (double)i / bullets + r * 0.08, 1.0), 0.9, 1.0, &cr_col, &cg_col, &cb_col);
            cairo_set_source_rgba(cr, cr_col, cg_col, cb_col, 0.85);
            cairo_arc(cr, bx, by, br, 0, 2.0 * G_PI);
            cairo_fill(cr);
        }
    }

    double core_r = 12.0 + bass * 28.0 + treble * 8.0;
    double hr, hg, hb;
    hsv_to_rgb(fmod(hue + 0.5, 1.0), 0.6, 1.0, &hr, &hg, &hb);
    cairo_set_line_width(cr, 2.5);
    cairo_set_source_rgba(cr, hr, hg, hb, 0.95);
    cairo_arc(cr, cx, cy, core_r, 0, 2.0 * G_PI);
    cairo_stroke(cr);
}

static void draw_parsec47(cairo_t *cr, double w, double h,
                           AppData *app, double bass, double mid, double treble) {
    double cx = w * 0.5;
    double hue = fmod(app->vis_phase * 0.035 + bass * 0.3, 1.0);

    cairo_set_source_rgba(cr, 0.01, 0.02, 0.05, 0.32);
    cairo_rectangle(cr, 0, 0, w, h);
    cairo_fill(cr);

    double grid_step = 36.0 + bass * 14.0;
    double offset_y = fmod(app->vis_phase * (5.0 + bass * 18.0), grid_step);
    double r_col, g_col, b_col;
    hsv_to_rgb(hue, 0.85, 0.85, &r_col, &g_col, &b_col);

    cairo_set_line_width(cr, 1.0);
    cairo_set_source_rgba(cr, r_col, g_col, b_col, 0.28);
    for (double x = fmod(cx, grid_step); x < w; x += grid_step) {
        cairo_move_to(cr, x, 0);
        cairo_line_to(cr, x, h);
    }
    for (double y = offset_y; y < h; y += grid_step) {
        cairo_move_to(cr, 0, y);
        cairo_line_to(cr, w, y);
    }
    cairo_stroke(cr);

    for (int i = 0; i < VIS_BARS; i++) {
        double t = (double)i / (VIS_BARS - 1);
        double x = t * w;
        double len = 18.0 + app->vis_bars[i] * (h * 0.45);
        double y = fmod(app->vis_phase * (12.0 + mid * 26.0) + i * 37.0, h + len) - len;

        double lr, lg, lb;
        hsv_to_rgb(fmod(hue + t * 0.6 + treble * 0.2, 1.0), 0.95, 1.0, &lr, &lg, &lb);
        cairo_set_line_width(cr, 2.2);
        cairo_set_source_rgba(cr, lr, lg, lb, 0.88);
        cairo_move_to(cr, x, y);
        cairo_line_to(cr, x, y + len * 0.45);
        cairo_stroke(cr);
    }
}

static void draw_rrootage(cairo_t *cr, double w, double h,
                           AppData *app, double bass, double mid, double treble) {
    (void)treble;
    double cx = w * 0.5, cy = h * 0.5;
    double hue = fmod(app->vis_phase * 0.05 + treble * 0.35, 1.0);

    cairo_set_source_rgba(cr, 0.02, 0.01, 0.04, 0.24);
    cairo_rectangle(cr, 0, 0, w, h);
    cairo_fill(cr);

    int arms = 6;
    int pts = 28;
    double max_r = MIN(w, h) * (0.42 + 0.12 * bass);

    for (int a = 0; a < arms; a++) {
        double base_ang = (2.0 * G_PI * a) / arms + app->vis_phase * 0.12;
        double r_col, g_col, b_col;
        hsv_to_rgb(fmod(hue + (double)a / arms, 1.0), 0.92, 1.0, &r_col, &g_col, &b_col);

        for (int p = 1; p <= pts; p++) {
            double frac = (double)p / pts;
            int b = (p * VIS_BARS) / pts;
            double spiral = base_ang + frac * (2.6 + mid * 2.2);
            double rad = frac * max_r * (0.85 + 0.35 * app->vis_bars[b]);
            double x = cx + cos(spiral) * rad;
            double y = cy + sin(spiral) * rad;

            cairo_set_source_rgba(cr, r_col, g_col, b_col, 0.3 + 0.7 * frac);
            cairo_rectangle(cr, x - 3.0, y - 3.0, 6.0, 6.0);
            cairo_fill(cr);
        }
    }
}

static void draw_gunroar(cairo_t *cr, double w, double h,
                         AppData *app, double bass, double mid, double treble) {
    double horizon = h * 0.56;
    double hue = fmod(app->vis_phase * 0.03 + mid * 0.2, 1.0);

    double sky_r, sky_g, sky_b, sea_r, sea_g, sea_b;
    hsv_to_rgb(hue, 0.65, 0.28 + 0.15 * mid, &sky_r, &sky_g, &sky_b);
    hsv_to_rgb(fmod(hue + 0.45, 1.0), 0.85, 0.22 + 0.18 * bass, &sea_r, &sea_g, &sea_b);

    cairo_set_source_rgb(cr, sky_r, sky_g, sky_b);
    cairo_rectangle(cr, 0, 0, w, horizon);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, sea_r, sea_g, sea_b);
    cairo_rectangle(cr, 0, horizon, w, h - horizon);
    cairo_fill(cr);

    for (int i = 0; i < 14; i++) {
        double t = (double)i / 13.0;
        double y = horizon + pow(t, 1.5) * (h - horizon);
        double wr, wg, wb;
        hsv_to_rgb(fmod(hue + t * 0.5 + treble * 0.2, 1.0), 0.8, 0.95, &wr, &wg, &wb);
        cairo_set_line_width(cr, 1.0 + t * 2.2);
        cairo_set_source_rgba(cr, wr, wg, wb, 0.25 + 0.55 * t);
        cairo_move_to(cr, 0, y);
        cairo_line_to(cr, w, y);
        cairo_stroke(cr);
    }

    int ships = 7;
    for (int s = 0; s < ships; s++) {
        int b = (s * 6) % VIS_BARS;
        double sx = fmod(app->vis_phase * (10.0 + s * 4.0) + s * (w / ships), w + 80.0) - 40.0;
        double sy = horizon - 12.0 - app->vis_bars[b] * 55.0;
        double sr, sg, sb;
        hsv_to_rgb(fmod(hue + (double)s / ships + bass * 0.3, 1.0), 0.95, 1.0, &sr, &sg, &sb);

        cairo_set_source_rgba(cr, sr, sg, sb, 0.92);
        cairo_move_to(cr, sx - 18.0, sy + 6.0);
        cairo_line_to(cr, sx + 18.0, sy + 6.0);
        cairo_line_to(cr, sx + 8.0, sy - 6.0);
        cairo_line_to(cr, sx - 10.0, sy - 6.0);
        cairo_close_path(cr);
        cairo_fill(cr);
    }
}

static void draw_titanion(cairo_t *cr, double w, double h,
                          AppData *app, double bass, double mid, double treble) {
    double cx = w * 0.5, cy = h * 0.5;
    double hue = fmod(app->vis_phase * 0.04 + bass * 0.25, 1.0);

    cairo_set_source_rgba(cr, 0.01, 0.01, 0.02, 0.26);
    cairo_rectangle(cr, 0, 0, w, h);
    cairo_fill(cr);

    int beams = 12;
    for (int i = 0; i < beams; i++) {
        int b = (i * 4) % VIS_BARS;
        double ang = (2.0 * G_PI * i) / beams + app->vis_phase * 0.09;
        double len = MIN(w, h) * (0.25 + 0.32 * app->vis_bars[b]);
        double br, bg, bb;
        hsv_to_rgb(fmod(hue + (double)i / beams, 1.0), 0.95, 1.0, &br, &bg, &bb);

        cairo_set_line_width(cr, 2.0 + bass * 3.5);
        cairo_set_source_rgba(cr, br, bg, bb, 0.72);
        cairo_move_to(cr, cx, cy);
        cairo_line_to(cr, cx + cos(ang) * len, cy + sin(ang) * len);
        cairo_stroke(cr);
    }

    int swarm = 90;
    for (int i = 0; i < swarm; i++) {
        double ang = (double)i * 2.3999632 + app->vis_phase * (0.25 + mid * 0.4);
        double rad = fmod(app->vis_phase * (6.0 + treble * 14.0) + i * 19.0, hypot(cx, cy));
        double px = cx + cos(ang) * rad;
        double py = cy + sin(ang) * rad;
        double pr, pg, pb;
        hsv_to_rgb(fmod(hue + i * 0.02, 1.0), 0.85, 1.0, &pr, &pg, &pb);

        cairo_set_source_rgba(cr, pr, pg, pb, 0.88);
        cairo_arc(cr, px, py, 1.8 + bass * 2.6, 0, 2.0 * G_PI);
        cairo_fill(cr);
    }
}

static gunichar random_matrix_glyph(void) {
    int pool = g_random_int_range(0, 100);
    if (pool < 55) {
        return (gunichar)(0x30A0 + g_random_int_range(0, 90));
    } else if (pool < 82) {
        return (gunichar)g_random_int_range('A', 'Z' + 1);
    }
    return (gunichar)g_random_int_range('0', '9' + 1);
}

static void ensure_matrix_state(AppData *app, int cols) {
    cols = CLAMP(cols, 12, MATRIX_MAX_COLS);
    if (!app->matrix_inited) {
        for (int c = 0; c < MATRIX_MAX_COLS; c++) {
            app->matrix_y[c] = (double)g_random_int_range(-32, 0);
            app->matrix_speed[c] = 0.45 + (double)g_random_int_range(0, 100) / 110.0;
            app->matrix_trail[c] = g_random_int_range(8, 26);
            for (int r = 0; r < 36; r++) {
                app->matrix_glyphs[c][r] = random_matrix_glyph();
            }
        }
        app->matrix_inited = TRUE;
    }
    app->matrix_cols = cols;
}

static void draw_matrix_audio(cairo_t *cr, double w, double h,
                              AppData *app, double bass, double mid, double treble) {
    double cell_w = app->vis_fullscreen ? 18.0 : 15.0;
    double cell_h = app->vis_fullscreen ? 20.0 : 17.0;
    int cols = CLAMP((int)(w / cell_w), 12, MATRIX_MAX_COLS);
    int rows = MAX(6, (int)(h / cell_h) + 2);
    ensure_matrix_state(app, cols);

    cairo_set_source_rgba(cr, 0.01, 0.02, 0.03, 0.28 + 0.14 * (1.0 - bass));
    cairo_rectangle(cr, 0, 0, w, h);
    cairo_fill(cr);

    double energy = CLAMP(bass * 0.55 + mid * 0.30 + treble * 0.15, 0.0, 1.0);
    double base_hue = fmod(0.33 + app->vis_phase * 0.018 + mid * 0.28, 1.0);

    PangoLayout *layout = pango_cairo_create_layout(cr);
    gchar font_desc[64];
    g_snprintf(font_desc, sizeof(font_desc), "Monospace Bold %d", app->vis_fullscreen ? 14 : 12);
    PangoFontDescription *desc = pango_font_description_from_string(font_desc);
    pango_layout_set_font_description(layout, desc);
    pango_font_description_free(desc);

    for (int c = 0; c < cols; c++) {
        int bar_idx = (c * VIS_BARS) / MAX(1, cols);
        double amp = app->vis_bars[bar_idx];
        double col_speed = (0.35 + app->matrix_speed[c] * (0.45 + energy * 1.45));
        if (app->is_playing) {
            app->matrix_y[c] += col_speed * (0.35 + amp * 0.95);
        } else {
            app->matrix_y[c] += col_speed * 0.12;
        }

        int trail = CLAMP(app->matrix_trail[c] + (int)(amp * 14.0 + bass * 8.0), 6, 34);
        int head_row = (int)app->matrix_y[c];

        if (head_row - trail > rows) {
            app->matrix_y[c] = (double)g_random_int_range(-14, -2);
            app->matrix_trail[c] = g_random_int_range(8, 24);
            head_row = (int)app->matrix_y[c];
        }

        int mutate_chance = app->is_playing ? (int)(18 - treble * 13.0) : 65;
        if (mutate_chance < 3) mutate_chance = 3;
        if (g_random_int_range(0, mutate_chance) == 0) {
            int slot = g_random_int_range(0, 36);
            app->matrix_glyphs[c][slot] = random_matrix_glyph();
        }

        double x = c * (w / cols) + 1.0;
        double col_hue = fmod(base_hue + ((double)c / cols) * 0.65 + treble * 0.15, 1.0);

        for (int t = 0; t <= trail; t++) {
            int r = head_row - t;
            if (r < 0 || r >= rows) continue;

            double fade = 1.0 - ((double)t / (double)(trail + 1));
            double y = r * cell_h;

            gchar utf8[8] = {0};
            gint len = g_unichar_to_utf8(app->matrix_glyphs[c][abs(r) % 36], utf8);
            if (len <= 0) continue;

            double cr_col, cg_col, cb_col;
            if (t == 0) {
                hsv_to_rgb(fmod(col_hue + 0.08, 1.0), 0.25 + 0.25 * (1.0 - bass), 1.0,
                           &cr_col, &cg_col, &cb_col);
                cairo_set_source_rgba(cr, cr_col, cg_col, cb_col, 0.98);
            } else {
                double glyph_hue = fmod(col_hue + (1.0 - fade) * 0.35 + app->vis_phase * 0.01, 1.0);
                double sat = CLAMP(0.75 + 0.25 * mid, 0.0, 1.0);
                double val = CLAMP((0.25 + 0.75 * fade) * (0.55 + 0.65 * amp), 0.12, 1.0);
                hsv_to_rgb(glyph_hue, sat, val, &cr_col, &cg_col, &cb_col);
                cairo_set_source_rgba(cr, cr_col, cg_col, cb_col, CLAMP(fade * (0.45 + 0.65 * amp), 0.08, 0.95));
            }

            pango_layout_set_text(layout, utf8, len);
            cairo_move_to(cr, x, y);
            pango_cairo_show_layout(cr, layout);
        }
    }

    g_object_unref(layout);
}

static void draw_mandelbrot_inference(cairo_t *cr, double w, double h,
                                      AppData *app, double bass, double mid, double treble) {
    int gw = app->vis_fullscreen ? 192 : 128;
    int gh = (int)(gw * (h / MAX(1.0, w)));
    if (gh < 64) gh = 64;
    if (gh > 160) gh = 160;

    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_RGB24, gw, gh);
    unsigned char *pixels = cairo_image_surface_get_data(surf);
    int stride = cairo_image_surface_get_stride(surf);

    double energy = CLAMP(bass * 0.55 + mid * 0.30 + treble * 0.15, 0.0, 1.0);
    double morph = sin(app->vis_phase * 0.09);
    double zoom_wave = 0.5 + 0.5 * sin(app->vis_phase * 0.065 + bass * 0.6);
    double zoom = pow(2.2, 1.2 + zoom_wave * 4.4 + energy * 1.1);

    double center_re = -0.743643887 + morph * 0.035 + cos(app->vis_phase * 0.04) * 0.012;
    double center_im =  0.131825904 + sin(app->vis_phase * 0.05) * 0.025 * (0.4 + mid);
    double hue_base = app->vis_phase * 0.035 + mid * 0.25;
    double aspect = (double)gw / (double)gh;
    int max_iter = 28 + (int)(energy * 26.0 + treble * 12.0);

    for (int py = 0; py < gh; py++) {
        double ny = ((double)py / (double)gh - 0.5) * 2.0;
        unsigned char *row = pixels + py * stride;
        for (int px = 0; px < gw; px++) {
            double nx = ((double)px / (double)gw - 0.5) * 2.0 * aspect;
            double c_re = center_re + nx / zoom;
            double c_im = center_im + ny / zoom;

            double z_re = 0.0;
            double z_im = 0.0;
            int iter = 0;
            double z_re2 = 0.0, z_im2 = 0.0;

            while (iter < max_iter && (z_re2 + z_im2) <= 4.0) {
                z_im = 2.0 * z_re * z_im + c_im;
                z_re = z_re2 - z_im2 + c_re;
                z_re2 = z_re * z_re;
                z_im2 = z_im * z_im;
                iter++;
            }

            double r = 0.0, g = 0.0, b = 0.0;
            if (iter == max_iter) {
                double pulse = 0.12 + 0.25 * bass;
                hsv_to_rgb(hue_base + 0.5, 0.7, pulse, &r, &g, &b);
            } else {
                double log_zn = log(z_re2 + z_im2) * 0.5;
                double nu = log(log_zn / log(2.0)) / log(2.0);
                double smooth = (double)iter + 1.0 - nu;
                double hue = hue_base + smooth * 0.032 + (0.04 * sin(morph * 3.14));
                double sat = CLAMP(0.72 + 0.25 * sin(smooth * 0.15 + app->vis_phase * 0.1), 0.0, 1.0);
                double val = CLAMP(0.28 + 0.72 * pow(smooth / max_iter, 0.55), 0.0, 1.0);
                hsv_to_rgb(hue, sat, val, &r, &g, &b);
            }

            int idx = px * 4;
            row[idx + 0] = (unsigned char)(CLAMP(b, 0.0, 1.0) * 255.0);
            row[idx + 1] = (unsigned char)(CLAMP(g, 0.0, 1.0) * 255.0);
            row[idx + 2] = (unsigned char)(CLAMP(r, 0.0, 1.0) * 255.0);
            row[idx + 3] = 255;
        }
    }

    cairo_surface_mark_dirty(surf);

    cairo_save(cr);
    cairo_scale(cr, w / (double)gw, h / (double)gh);
    cairo_set_source_surface(cr, surf, 0, 0);
    cairo_paint(cr);
    cairo_restore(cr);
    cairo_surface_destroy(surf);

    double cx = w * 0.5;
    double cy = h * 0.5;
    double rad = MIN(w, h) * (0.14 + 0.08 * bass);
    cairo_set_line_width(cr, 1.6);
    for (int i = 0; i < VIS_BARS; i++) {
        double ang = (2.0 * G_PI * i) / VIS_BARS + app->vis_phase * 0.08;
        double r1 = rad + app->vis_bars[i] * MIN(w, h) * 0.12;
        double cr_col, cg_col, cb_col;
        hsv_to_rgb(hue_base + (double)i / VIS_BARS, 0.85, 0.98, &cr_col, &cg_col, &cb_col);
        cairo_set_source_rgba(cr, cr_col, cg_col, cb_col, 0.55);
        cairo_move_to(cr, cx + cos(ang) * rad, cy + sin(ang) * rad);
        cairo_line_to(cr, cx + cos(ang) * r1, cy + sin(ang) * r1);
        cairo_stroke(cr);
    }
}

static void draw_space_core_tunnel(cairo_t *cr, double w, double h,
                                   AppData *app, double bass, double mid, double treble) {
    double cx = w * 0.5;
    double cy = h * 0.5;
    double energy = CLAMP(bass * 0.55 + mid * 0.30 + treble * 0.15, 0.0, 1.0);
    double color_clock = app->vis_phase * (0.05 + 0.08 * energy);
    double travel_clock = app->vis_phase * (0.16 + 0.45 * energy);
    int core_mode = ((int)floor(app->vis_phase * 0.045)) % 3;
    if (core_mode < 0) core_mode += 3;

    double bg_r, bg_g, bg_b;
    hsv_to_rgb(color_clock + 0.6, 0.7, 0.14 + 0.08 * bass, &bg_r, &bg_g, &bg_b);
    cairo_pattern_t *bg = cairo_pattern_create_radial(cx, cy, 2.0, cx, cy, hypot(cx, cy));
    cairo_pattern_add_color_stop_rgba(bg, 0.0, bg_r, bg_g, bg_b, 0.95);
    cairo_pattern_add_color_stop_rgba(bg, 0.6, 0.02, 0.02, 0.06, 0.98);
    cairo_pattern_add_color_stop_rgba(bg, 1.0, 0.01, 0.01, 0.02, 1.0);
    cairo_set_source(cr, bg);
    cairo_rectangle(cr, 0, 0, w, h);
    cairo_fill(cr);
    cairo_pattern_destroy(bg);

    int stars = 140;
    for (int i = 0; i < stars; i++) {
        double ang = (double)i * 2.3999632 + color_clock * 1.4;
        double speed = 0.3 + (i % 8) * 0.08 + bass * 0.4;
        double life = fmod((double)i * 0.179 + travel_clock * speed, 1.0);
        double dist = pow(life, 1.35) * hypot(cx, cy) * 1.08;
        double x = cx + cos(ang) * dist;
        double y = cy + sin(ang) * dist;
        double px = cx + cos(ang) * MAX(0.0, dist - (10.0 + energy * 24.0) * life);
        double py = cy + sin(ang) * MAX(0.0, dist - (10.0 + energy * 24.0) * life);

        double sr, sg, sb;
        hsv_to_rgb(color_clock + i * 0.015, 0.4, 1.0, &sr, &sg, &sb);
        cairo_set_line_width(cr, 0.8 + life * (1.8 + treble * 2.0));
        cairo_set_source_rgba(cr, sr, sg, sb, 0.25 + 0.75 * life);
        cairo_move_to(cr, px, py);
        cairo_line_to(cr, x, y);
        cairo_stroke(cr);
    }

    int rings = 22;
    int segs = 56;
    double scroll = fmod(travel_clock * 1.25, 1.0);
    double max_r = MIN(w, h) * (0.50 + 0.14 * bass);

    for (int i = 0; i < rings; i++) {
        double t = (i + scroll) / rings;
        double depth = pow(t, 1.6);
        double radius = MAX(8.0, depth * max_r);
        int b = (i * 2) % VIS_BARS;
        double pulse = app->vis_bars[b] * depth * (10.0 + 22.0 * bass);

        double r_col, g_col, b_col;
        hsv_to_rgb(color_clock + (double)i / rings * 0.9, 0.9, 0.98, &r_col, &g_col, &b_col);
        cairo_set_line_width(cr, 1.1 + depth * 2.6);
        cairo_set_source_rgba(cr, r_col, g_col, b_col, 0.16 + 0.74 * depth);

        for (int s = 0; s <= segs; s++) {
            double a = (2.0 * G_PI * s) / segs + app->vis_phase * 0.12 * (i % 2 ? 1.0 : -1.0);
            int sb = (s * VIS_BARS) / segs;
            double rr = radius + sin(a * 4.0 + app->vis_phase * 0.7) * pulse + app->vis_bars[sb] * depth * 8.0;
            double px = cx + cos(a) * rr;
            double py = cy + sin(a) * rr;
            if (s == 0) cairo_move_to(cr, px, py);
            else cairo_line_to(cr, px, py);
        }
        cairo_close_path(cr);
        cairo_stroke(cr);
    }

    double core_r = MIN(w, h) * (0.09 + 0.04 * bass);
    if (core_mode == 0) {
        cairo_save(cr);
        cairo_translate(cr, cx, cy);
        cairo_scale(cr, 1.45, 0.55);
        cairo_pattern_t *disk = cairo_pattern_create_radial(0, 0, core_r * 0.6, 0, 0, core_r * 2.8);
        double dr, dg, db;
        hsv_to_rgb(color_clock + 0.08, 0.95, 1.0, &dr, &dg, &db);
        cairo_pattern_add_color_stop_rgba(disk, 0.0, 0.0, 0.0, 0.0, 1.0);
        cairo_pattern_add_color_stop_rgba(disk, 0.45, dr, dg, db, 0.85);
        cairo_pattern_add_color_stop_rgba(disk, 0.8, 1.0, 0.85, 0.45, 0.45);
        cairo_pattern_add_color_stop_rgba(disk, 1.0, 0.0, 0.0, 0.0, 0.0);
        cairo_set_source(cr, disk);
        cairo_arc(cr, 0, 0, core_r * 2.8, 0, 2.0 * G_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(disk);
        cairo_restore(cr);

        cairo_set_source_rgb(cr, 0.0, 0.0, 0.0);
        cairo_arc(cr, cx, cy, core_r, 0, 2.0 * G_PI);
        cairo_fill(cr);

        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, 1.0, 0.92, 0.72, 0.85);
        cairo_arc(cr, cx, cy, core_r * 1.05, 0, 2.0 * G_PI);
        cairo_stroke(cr);
    } else if (core_mode == 1) {
        cairo_pattern_t *wt = cairo_pattern_create_radial(cx, cy, 1.0, cx, cy, core_r * 2.6);
        double wr, wg, wb;
        hsv_to_rgb(color_clock + 0.5, 0.25, 1.0, &wr, &wg, &wb);
        cairo_pattern_add_color_stop_rgba(wt, 0.0, 1.0, 1.0, 1.0, 1.0);
        cairo_pattern_add_color_stop_rgba(wt, 0.55, wr, wg, wb, 0.85);
        cairo_pattern_add_color_stop_rgba(wt, 1.0, wr, wg, wb, 0.0);
        cairo_set_source(cr, wt);
        cairo_arc(cr, cx, cy, core_r * 2.6, 0, 2.0 * G_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(wt);

        for (int k = 1; k <= 4; k++) {
            double rr = core_r * (0.25 * k) * (0.9 + 0.2 * bass);
            cairo_set_line_width(cr, 1.4);
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.9 / k);
            cairo_arc(cr, cx, cy, rr, 0, 2.0 * G_PI);
            cairo_stroke(cr);
        }
    } else {
        double vr, vg, vb;
        hsv_to_rgb(color_clock + 0.33, 0.85, 1.0, &vr, &vg, &vb);
        cairo_pattern_t *wp = cairo_pattern_create_radial(cx, cy, 1.0, cx, cy, core_r * 2.2);
        cairo_pattern_add_color_stop_rgba(wp, 0.0, 1.0, 0.95, 1.0, 0.95);
        cairo_pattern_add_color_stop_rgba(wp, 0.6, vr, vg, vb, 0.65);
        cairo_pattern_add_color_stop_rgba(wp, 1.0, 0.0, 0.0, 0.0, 0.0);
        cairo_set_source(cr, wp);
        cairo_arc(cr, cx, cy, core_r * 2.2, 0, 2.0 * G_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(wp);
    }
}

static void draw_torus_space(cairo_t *cr, double w, double h,
                             AppData *app, double bass, double mid, double treble) {
    double cx = w * 0.5;
    double cy = h * 0.5;
    double energy = CLAMP(bass * 0.5 + mid * 0.3 + treble * 0.2, 0.0, 1.0);
    double speed = 0.22 + energy * 0.55;
    double rot = app->vis_phase * 0.14 + (mid - 0.5) * 0.4;

    cairo_pattern_t *bg = cairo_pattern_create_linear(0, 0, 0, h);
    cairo_pattern_add_color_stop_rgb(bg, 0.0, 0.02, 0.03, 0.09);
    cairo_pattern_add_color_stop_rgb(bg, 0.5, 0.05, 0.09, 0.22);
    cairo_pattern_add_color_stop_rgb(bg, 1.0, 0.01, 0.02, 0.06);
    cairo_set_source(cr, bg);
    cairo_rectangle(cr, 0, 0, w, h);
    cairo_fill(cr);
    cairo_pattern_destroy(bg);

    int rails = 16;
    double max_r = hypot(cx, cy) * 1.15;
    double inner_r = MIN(w, h) * (0.07 + 0.03 * bass);

    for (int i = 0; i < rails; i++) {
        double ang = rot + (2.0 * G_PI * i) / rails;
        double r_col, g_col, b_col;
        hsv_to_rgb(app->vis_phase * 0.03 + (double)i / rails, 0.85, 0.95, &r_col, &g_col, &b_col);
        cairo_set_line_width(cr, (i % 4 == 0) ? 2.2 : 1.1);
        cairo_set_source_rgba(cr, r_col, g_col, b_col, (i % 4 == 0) ? 0.85 : 0.35);
        cairo_move_to(cr, cx + cos(ang) * inner_r, cy + sin(ang) * inner_r);
        cairo_line_to(cr, cx + cos(ang) * max_r, cy + sin(ang) * max_r);
        cairo_stroke(cr);
    }

    int segs_z = 18;
    double scroll = fmod(app->vis_phase * speed * 0.25, 1.0);
    for (int z = 0; z < segs_z; z++) {
        double t = (z + scroll) / segs_z;
        double depth = pow(t, 1.75);
        double rad = inner_r + depth * (MIN(w, h) * 0.58);
        int b = (z * 3) % VIS_BARS;
        double hue = app->vis_phase * 0.04 + t * 0.65;
        double r_col, g_col, b_col;
        hsv_to_rgb(hue, 0.9, 1.0, &r_col, &g_col, &b_col);

        cairo_set_line_width(cr, 1.0 + depth * (2.2 + app->vis_bars[b] * 2.5));
        cairo_set_source_rgba(cr, r_col, g_col, b_col, 0.15 + 0.75 * depth);

        for (int i = 0; i <= rails; i++) {
            double ang = rot + (2.0 * G_PI * i) / rails;
            int bi = (i * VIS_BARS) / rails;
            double wave = (app->vis_bars[bi] - 0.3) * depth * 22.0;
            double px = cx + cos(ang) * (rad + wave);
            double py = cy + sin(ang) * (rad + wave);
            if (i == 0) cairo_move_to(cr, px, py);
            else cairo_line_to(cr, px, py);
        }
        cairo_stroke(cr);
    }

    for (int i = 0; i < 64; i++) {
        double ang = (double)i * 2.3999632 + rot * 0.5;
        double life = fmod((double)i * 0.21 + app->vis_phase * speed * 0.45, 1.0);
        double r0 = inner_r + pow(life, 1.5) * MIN(w, h) * 0.62;
        double r1 = r0 + 8.0 + life * (24.0 + bass * 30.0);
        cairo_set_line_width(cr, 1.0 + life * 2.0);
        cairo_set_source_rgba(cr, 0.65, 0.95, 1.0, 0.2 + 0.8 * life);
        cairo_move_to(cr, cx + cos(ang) * r0, cy + sin(ang) * r0);
        cairo_line_to(cr, cx + cos(ang) * r1, cy + sin(ang) * r1);
        cairo_stroke(cr);
    }

    cairo_set_line_width(cr, 2.0);
    cairo_set_source_rgba(cr, 0.2, 0.95, 1.0, 0.9);
    cairo_arc(cr, cx, cy, inner_r * (0.85 + 0.35 * bass), 0, 2.0 * G_PI);
    cairo_stroke(cr);
}

static void draw_torus_ultra(cairo_t *cr, double w, double h,
                             AppData *app, double bass, double mid, double treble) {
    double cx = w * 0.5;
    double cy = h * 0.5;
    double energy = CLAMP(bass * 0.55 + mid * 0.30 + treble * 0.15, 0.0, 1.0);
    double speed = 0.24 + energy * 0.72;

    /* Fondo oscuro tipo túnel arcade con viñeta profunda */
    cairo_pattern_t *bg = cairo_pattern_create_radial(cx, cy, MIN(w, h) * 0.03, cx, cy, hypot(cx, cy));
    cairo_pattern_add_color_stop_rgb(bg, 0.0, 0.02, 0.03, 0.06);
    cairo_pattern_add_color_stop_rgb(bg, 0.55, 0.05, 0.07, 0.12);
    cairo_pattern_add_color_stop_rgb(bg, 1.0, 0.01, 0.01, 0.02);
    cairo_set_source(cr, bg);
    cairo_rectangle(cr, 0, 0, w, h);
    cairo_fill(cr);
    cairo_pattern_destroy(bg);

    /* Curvatura / inclinación dinámica del túnel reactiva al audio */
    double bank_x = sin(app->vis_phase * 0.055) * (w * 0.22) + (mid - 0.5) * (w * 0.12);
    double bank_y = -h * 0.12 + cos(app->vis_phase * 0.04) * (h * 0.05);
    double roll = sin(app->vis_phase * 0.045) * 0.24 + (treble - 0.5) * 0.08;

    int cols = 20;
    int rings = 22;
    double scroll = fmod(app->vis_phase * speed * 0.42, 1.0);
    double max_r = hypot(w, h) * 0.88;
    double min_r = MIN(w, h) * 0.045;

    /* Precalcular vértices de la malla toroidal/tubular */
    double pts_x[24][22];
    double pts_y[24][22];
    double pts_depth[24];

    for (int r = 0; r <= rings; r++) {
        double t = ((double)r + scroll) / (double)rings;
        double depth = pow(CLAMP(t, 0.02, 1.0), 2.15);
        pts_depth[r] = depth;

        double bend = pow(1.0 - depth, 1.45);
        double vanish_x = cx + bank_x * bend;
        double vanish_y = cy + bank_y * bend;
        double rad = min_r + depth * max_r;

        for (int c = 0; c <= cols; c++) {
            double frac = (double)c / (double)cols;
            double ang = (frac - 0.5) * 2.0 * G_PI + roll * (0.35 + 0.65 * bend);
            int bi = c % VIS_BARS;
            double audio_bulge = (app->vis_bars[bi] - 0.35) * depth * 18.0;

            double px = vanish_x + cos(ang) * (rad + audio_bulge) * 1.18;
            double py = vanish_y + sin(ang) * (rad + audio_bulge) * 1.05;
            pts_x[r][c] = px;
            pts_y[r][c] = py;
        }
    }

    /* Paneles metálicos/cristalinos del túnel */
    for (int r = 0; r < rings; r++) {
        double d0 = pts_depth[r];
        double d1 = pts_depth[r + 1];
        double d_mid = (d0 + d1) * 0.5;

        for (int c = 0; c < cols; c++) {
            int bi = (c * VIS_BARS) / cols;
            double amp = app->vis_bars[bi];

            cairo_move_to(cr, pts_x[r][c], pts_y[r][c]);
            cairo_line_to(cr, pts_x[r][c + 1], pts_y[r][c + 1]);
            cairo_line_to(cr, pts_x[r + 1][c + 1], pts_y[r + 1][c + 1]);
            cairo_line_to(cr, pts_x[r + 1][c], pts_y[r + 1][c]);
            cairo_close_path(cr);

            double shade = 0.08 + 0.22 * d_mid + amp * 0.16 * d_mid;
            double hue = fmod(0.56 + (double)c / cols * 0.18 + app->vis_phase * 0.008, 1.0);
            double pr, pg, pb;
            hsv_to_rgb(hue, 0.45, 0.85, &pr, &pg, &pb);
            cairo_set_source_rgba(cr, pr * shade, pg * shade, pb * shade * 1.15, 0.55 + 0.35 * d_mid);
            cairo_fill_preserve(cr);

            cairo_set_line_width(cr, 0.7 + d_mid * 1.6);
            cairo_set_source_rgba(cr, 0.65, 0.82, 0.96, 0.18 + 0.42 * d_mid + amp * 0.22);
            cairo_stroke(cr);
        }
    }

    /* Rieles dorados/ámbar laterales y marcadores tipo arcade */
    int rail_cols[2] = { 4, 15 };
    for (int k = 0; k < 2; k++) {
        int rc = rail_cols[k];
        for (int r = 0; r < rings; r++) {
            double d = pts_depth[r];
            double x = pts_x[r][rc];
            double y = pts_y[r][rc];
            double sz = 2.5 + d * (9.5 + bass * 5.0);

            if ((r + (int)(app->vis_phase * 0.6)) % 2 == 0) {
                cairo_save(cr);
                cairo_translate(cr, x, y);
                cairo_rotate(cr, G_PI * 0.25);
                cairo_set_source_rgba(cr, 1.0, 0.84, 0.25, 0.35 + 0.65 * d);
                cairo_rectangle(cr, -sz * 0.5, -sz * 0.5, sz, sz);
                cairo_fill(cr);
                cairo_restore(cr);
            }
        }
    }

    /* Estelas de velocidad y partículas en el interior del tubo */
    for (int i = 0; i < 42; i++) {
        int c = (i * 3) % cols;
        double life = fmod((double)i * 0.137 + app->vis_phase * speed * 0.12, 1.0);
        int r0 = CLAMP((int)(life * (rings - 2)), 0, rings - 2);
        int r1 = r0 + 1;
        double x0 = pts_x[r0][c];
        double y0 = pts_y[r0][c];
        double x1 = pts_x[r1][c];
        double y1 = pts_y[r1][c];

        double alpha = (0.25 + 0.75 * life) * (0.45 + 0.55 * treble);
        cairo_set_line_width(cr, 1.0 + life * 2.4);
        if (i % 7 == 0) {
            cairo_set_source_rgba(cr, 0.98, 0.38, 0.68, alpha);
        } else {
            cairo_set_source_rgba(cr, 0.82, 0.96, 1.0, alpha);
        }
        cairo_move_to(cr, x0, y0);
        cairo_line_to(cr, x1, y1);
        cairo_stroke(cr);
    }

    /* Nave / cursor central sutil con estela azul reactiva al bajo */
    double ship_x = cx + bank_x * 0.12;
    double ship_y = h * 0.82;
    double trail_h = 45.0 + bass * 110.0;

    cairo_pattern_t *trail = cairo_pattern_create_linear(ship_x, ship_y, ship_x, ship_y - trail_h);
    cairo_pattern_add_color_stop_rgba(trail, 0.0, 0.35, 0.75, 1.0, 0.85);
    cairo_pattern_add_color_stop_rgba(trail, 1.0, 0.10, 0.35, 0.95, 0.0);
    cairo_set_source(cr, trail);
    cairo_rectangle(cr, ship_x - 3.0, ship_y - trail_h, 6.0, trail_h);
    cairo_fill(cr);
    cairo_pattern_destroy(trail);

    cairo_set_source_rgba(cr, 0.95, 0.98, 1.0, 0.95);
    cairo_move_to(cr, ship_x, ship_y - 16.0);
    cairo_line_to(cr, ship_x + 12.0, ship_y + 10.0);
    cairo_line_to(cr, ship_x, ship_y + 4.0);
    cairo_line_to(cr, ship_x - 12.0, ship_y + 10.0);
    cairo_close_path(cr);
    cairo_fill(cr);
}

static gboolean on_vis_draw(GtkWidget *widget, cairo_t *cr, gpointer user_data) {
    AppData *app = (AppData *)user_data;
    GtkAllocation alloc;
    gtk_widget_get_allocation(widget, &alloc);
    double w = (double)alloc.width;
    double h = (double)alloc.height;
    double cx = w * 0.5;
    double cy = h * 0.5;
    double bass = (app->vis_bars[0] + app->vis_bars[1] + app->vis_bars[2]) / 3.0;
    double mid  = (app->vis_bars[14] + app->vis_bars[15] + app->vis_bars[16]) / 3.0;
    double treble = (app->vis_bars[VIS_BARS - 3] + app->vis_bars[VIS_BARS - 2] + app->vis_bars[VIS_BARS - 1]) / 3.0;

    switch (app->vis_mode) {
        case VIS_MODE_NOIZ2SA:
            draw_noiz2sa(cr, w, h, app, bass, mid, treble);
            return FALSE;
        case VIS_MODE_PARSEC47:
            draw_parsec47(cr, w, h, app, bass, mid, treble);
            return FALSE;
        case VIS_MODE_RROOTAGE:
            draw_rrootage(cr, w, h, app, bass, mid, treble);
            return FALSE;
        case VIS_MODE_GUNROAR:
            draw_gunroar(cr, w, h, app, bass, mid, treble);
            return FALSE;
        case VIS_MODE_TITANION:
            draw_titanion(cr, w, h, app, bass, mid, treble);
            return FALSE;
        case VIS_MODE_MATRIX_AUDIO:
            draw_matrix_audio(cr, w, h, app, bass, mid, treble);
            return FALSE;
        case VIS_MODE_MANDELBROT_INFERENCE:
            draw_mandelbrot_inference(cr, w, h, app, bass, mid, treble);
            return FALSE;
        case VIS_MODE_SPACE_CORE_TUNNEL:
            draw_space_core_tunnel(cr, w, h, app, bass, mid, treble);
            return FALSE;
        case VIS_MODE_TORUS_SPACE:
            draw_torus_space(cr, w, h, app, bass, mid, treble);
            return FALSE;
        case VIS_MODE_TORUS_ULTRA:
            draw_torus_ultra(cr, w, h, app, bass, mid, treble);
            return FALSE;
        default:
            break;
    }

    if (app->vis_mode == VIS_MODE_AIMP_AMBIENCE) {
        cairo_set_source_rgba(cr, 0.03, 0.04, 0.08, 0.22);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);

        for (int i = 0; i < 5; i++) {
            double phase = app->vis_phase * 0.14 + i * 1.25;
            double bx = cx + cos(phase * 1.1) * (w * 0.24);
            double by = cy + sin(phase * 0.85) * (h * 0.24);
            double amp = app->vis_bars[(i * 9) % VIS_BARS];
            double rad = MIN(w, h) * (0.18 + 0.22 * amp + 0.08 * bass);

            double r = 0.5 + 0.5 * sin(phase + 0.0);
            double g = 0.5 + 0.5 * sin(phase + 2.1);
            double b = 0.5 + 0.5 * sin(phase + 4.2);

            cairo_pattern_t *grad = cairo_pattern_create_radial(bx, by, 4.0, bx, by, rad);
            cairo_pattern_add_color_stop_rgba(grad, 0.0, 0.2 + 0.8 * r, 0.2 + 0.8 * g, 0.3 + 0.7 * b, 0.55);
            cairo_pattern_add_color_stop_rgba(grad, 1.0, 0.05, 0.08, 0.18, 0.0);
            cairo_set_source(cr, grad);
            cairo_arc(cr, bx, by, rad, 0, 2.0 * G_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(grad);
        }
        return FALSE;
    }

    if (app->vis_mode == VIS_MODE_RABBIT_HOLE) {
        cairo_set_source_rgb(cr, 0.02, 0.02, 0.05);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);

        int layers = 18;
        double scroll = fmod(app->vis_phase * 0.15, 1.0);
        double max_span = MAX(w, h) * 0.65;

        for (int i = 0; i < layers; i++) {
            double t = (i + scroll) / layers;
            double depth = pow(t, 1.7);
            double half_w = MAX(6.0, depth * max_span);
            double half_h = MAX(6.0, depth * max_span * (h / MAX(1.0, w)));
            int b = (i * 3) % VIS_BARS;
            double wobble = sin(app->vis_phase * 0.45 + i * 0.5) * (10.0 + bass * 26.0) * depth;

            double x = cx - half_w + wobble;
            double y = cy - half_h - wobble * 0.5;
            double rw = half_w * 2.0;
            double rh = half_h * 2.0;

            double hue = 0.5 + 0.5 * sin(i * 0.4 + app->vis_phase * 0.2);
            cairo_set_line_width(cr, 1.2 + depth * 2.4);
            cairo_set_source_rgba(cr, 0.35 + 0.6 * hue, 0.2 + 0.7 * app->vis_bars[b], 0.95, 0.2 + 0.75 * depth);
            cairo_rectangle(cr, x, y, rw, rh);
            cairo_stroke(cr);
        }
        return FALSE;
    }

    if (app->vis_mode == VIS_MODE_PLENOPTIC) {
        cairo_set_source_rgb(cr, 0.03, 0.04, 0.07);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);

        int cols = 12;
        int rows = 8;
        double cell_w = w / cols;
        double cell_h = h / rows;
        double focus = 0.4 + 0.6 * mid;

        for (int r = 0; r < rows; r++) {
            for (int c = 0; c < cols; c++) {
                int idx = (r * cols + c) % VIS_BARS;
                double amp = app->vis_bars[idx];
                double lx = (c + 0.5) * cell_w;
                double ly = (r + 0.5) * cell_h;
                double rad = MIN(cell_w, cell_h) * (0.18 + 0.30 * amp);

                double ox = cos(app->vis_phase * 0.5 + c * 0.4) * cell_w * 0.18 * focus;
                double oy = sin(app->vis_phase * 0.5 + r * 0.4) * cell_h * 0.18 * focus;

                cairo_set_line_width(cr, 1.0);
                cairo_set_source_rgba(cr, 0.25, 0.65, 0.95, 0.28);
                cairo_arc(cr, lx, ly, MIN(cell_w, cell_h) * 0.42, 0, 2.0 * G_PI);
                cairo_stroke(cr);

                cairo_pattern_t *lens = cairo_pattern_create_radial(lx + ox, ly + oy, 1.0, lx, ly, rad);
                cairo_pattern_add_color_stop_rgba(lens, 0.0, 0.95, 0.98, 1.0, 0.9);
                cairo_pattern_add_color_stop_rgba(lens, 0.6, 0.20, 0.80, 0.95, 0.45);
                cairo_pattern_add_color_stop_rgba(lens, 1.0, 0.05, 0.25, 0.55, 0.0);
                cairo_set_source(cr, lens);
                cairo_arc(cr, lx, ly, rad, 0, 2.0 * G_PI);
                cairo_fill(cr);
                cairo_pattern_destroy(lens);
            }
        }
        return FALSE;
    }

    if (app->vis_mode == VIS_MODE_INFINITE_RABBIT_HOLE) {
        double music_energy = CLAMP(bass * 0.55 + mid * 0.30 + treble * 0.15, 0.0, 1.0);
        double color_clock = app->vis_phase * (0.045 + 0.08 * music_energy);
        double travel_clock = app->vis_phase * (0.14 + 0.42 * music_energy);

        cairo_pattern_t *space_bg = cairo_pattern_create_radial(cx, cy, 4.0, cx, cy, hypot(cx, cy));
        double bg_r, bg_g, bg_b;
        hsv_to_rgb(color_clock + 0.55, 0.75, 0.16 + 0.10 * bass, &bg_r, &bg_g, &bg_b);
        cairo_pattern_add_color_stop_rgba(space_bg, 0.0, bg_r * 1.4, bg_g * 1.4, bg_b * 1.4, 0.95);
        cairo_pattern_add_color_stop_rgba(space_bg, 0.55, 0.03, 0.02, 0.07, 0.95);
        cairo_pattern_add_color_stop_rgba(space_bg, 1.0, 0.01, 0.01, 0.03, 1.0);
        cairo_set_source(cr, space_bg);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);
        cairo_pattern_destroy(space_bg);

        int stars = 120;
        for (int i = 0; i < stars; i++) {
            double ang = (double)i * 2.3999632 + color_clock * 1.8;
            double speed = 0.25 + (i % 9) * 0.07 + bass * 0.45;
            double life = fmod((double)i * 0.197 + travel_clock * speed, 1.0);
            double dist = pow(life, 1.35) * hypot(cx, cy) * 1.05;
            double sx = cx + cos(ang) * dist;
            double sy = cy + sin(ang) * dist;
            double sr = 0.6 + life * (1.8 + treble * 2.2);

            double sr_col, sg_col, sb_col;
            hsv_to_rgb(color_clock + i * 0.012, 0.35, 0.95, &sr_col, &sg_col, &sb_col);
            cairo_set_source_rgba(cr, sr_col, sg_col, sb_col, 0.25 + 0.75 * life);
            cairo_arc(cr, sx, sy, sr, 0, 2.0 * G_PI);
            cairo_fill(cr);
        }

        int rings = 24;
        int segs = 64;
        double scroll = fmod(travel_clock * 1.35, 1.0);
        double max_r = MIN(w, h) * (0.48 + 0.18 * bass + 0.08 * sin(app->vis_phase * 0.35));

        for (int i = 0; i < rings; i++) {
            double t = (i + scroll) / rings;
            double depth = pow(t, 1.65);
            double radius = MAX(5.0, depth * max_r * (0.85 + 0.35 * music_energy));
            int b = (i * 2) % VIS_BARS;
            double bar_pulse = app->vis_bars[b] * depth * (14.0 + 26.0 * bass);

            double drift_x = cos(app->vis_phase * 0.32 + i * 0.35) * (12.0 + mid * 28.0) * depth;
            double drift_y = sin(app->vis_phase * 0.28 + i * 0.42) * (12.0 + mid * 28.0) * depth;
            double rx = cx + drift_x;
            double ry = cy + drift_y;

            double hue = color_clock + (double)i / rings * 0.85;
            double cr_col, cg_col, cb_col;
            hsv_to_rgb(hue, 0.88, 0.98, &cr_col, &cg_col, &cb_col);

            cairo_set_line_width(cr, 1.0 + depth * (2.6 + 2.2 * app->vis_bars[b]));
            cairo_set_source_rgba(cr, cr_col, cg_col, cb_col, 0.18 + 0.78 * depth);

            for (int s = 0; s <= segs; s++) {
                double a = (2.0 * G_PI * s) / segs + app->vis_phase * 0.14 * (i % 2 ? 1.0 : -1.0);
                int sb = (s * VIS_BARS) / segs;
                double wave = sin(a * (4.0 + (i % 3)) + app->vis_phase * 0.9) * bar_pulse;
                double spec_r = radius + wave + app->vis_bars[sb] * depth * 12.0;
                double px = rx + cos(a) * spec_r;
                double py = ry + sin(a) * spec_r;
                if (s == 0) cairo_move_to(cr, px, py);
                else cairo_line_to(cr, px, py);
            }
            cairo_close_path(cr);
            cairo_stroke(cr);
        }

        double core_r = 10.0 + bass * 34.0 + mid * 14.0;
        double core_r_col, core_g_col, core_b_col;
        hsv_to_rgb(color_clock + 0.2, 0.5, 1.0, &core_r_col, &core_g_col, &core_b_col);
        cairo_pattern_t *core = cairo_pattern_create_radial(cx, cy, 1.0, cx, cy, core_r * 2.4);
        cairo_pattern_add_color_stop_rgba(core, 0.0, 1.0, 1.0, 1.0, 0.95);
        cairo_pattern_add_color_stop_rgba(core, 0.45, core_r_col, core_g_col, core_b_col, 0.55);
        cairo_pattern_add_color_stop_rgba(core, 1.0, core_r_col, core_g_col, core_b_col, 0.0);
        cairo_set_source(cr, core);
        cairo_arc(cr, cx, cy, core_r * 2.4, 0, 2.0 * G_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(core);
        return FALSE;
    }

    if (app->vis_mode == VIS_MODE_ALCHEMY) {
        cairo_set_source_rgba(cr, 0.03, 0.02, 0.06, 0.25);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);

        double base_r = MIN(w, h) * 0.36;
        cairo_set_line_width(cr, 1.6);
        cairo_set_source_rgba(cr, 0.95, 0.75, 0.25, 0.85);
        cairo_arc(cr, cx, cy, base_r * (0.92 + 0.12 * bass), 0, 2.0 * G_PI);
        cairo_stroke(cr);

        for (int shape = 0; shape < 2; shape++) {
            int sides = (shape == 0) ? 3 : 4;
            double rot = app->vis_phase * (shape == 0 ? 0.22 : -0.17);
            double rad = base_r * (shape == 0 ? 0.86 : 0.70);
            cairo_set_source_rgba(cr,
                                  shape == 0 ? 0.95 : 0.35,
                                  shape == 0 ? 0.45 : 0.85,
                                  shape == 0 ? 0.85 : 1.0,
                                  0.75);
            for (int s = 0; s <= sides; s++) {
                double ang = rot + (2.0 * G_PI * s) / sides;
                double x = cx + cos(ang) * rad;
                double y = cy + sin(ang) * rad;
                if (s == 0) cairo_move_to(cr, x, y);
                else cairo_line_to(cr, x, y);
            }
            cairo_stroke(cr);
        }

        for (int i = 0; i < VIS_BARS; i++) {
            double ang = (2.0 * G_PI * i) / VIS_BARS + app->vis_phase * 0.1;
            double r0 = base_r * 0.25;
            double r1 = r0 + app->vis_bars[i] * base_r * 0.55;
            cairo_move_to(cr, cx + cos(ang) * r0, cy + sin(ang) * r0);
            cairo_line_to(cr, cx + cos(ang) * r1, cy + sin(ang) * r1);
        }
        cairo_set_source_rgba(cr, 1.0, 0.92, 0.55, 0.65);
        cairo_stroke(cr);
        return FALSE;
    }

    if (app->vis_mode == VIS_MODE_GREENSHIFT) {
        cairo_set_source_rgba(cr, 0.01, 0.04, 0.02, 0.26);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);

        int lines = 16;
        for (int l = 0; l < lines; l++) {
            double frac = (double)l / MAX(1, lines - 1);
            double base_y = h * (0.12 + frac * 0.76);
            double shift = sin(app->vis_phase * 0.4 + frac * 5.0) * 18.0;

            cairo_set_line_width(cr, 1.6);
            cairo_set_source_rgba(cr, 0.10, 0.95, 0.35 + 0.45 * frac, 0.35 + 0.55 * app->vis_bars[l % VIS_BARS]);

            int pts = 96;
            for (int p = 0; p <= pts; p++) {
                double t = (double)p / pts;
                int b = (int)(t * (VIS_BARS - 1));
                double amp = app->vis_bars[b] * (h * 0.10);
                double x = t * w + shift * sin(t * 6.0);
                double y = base_y + sin(t * 10.0 + app->vis_phase * 1.3 + l) * amp;
                if (p == 0) cairo_move_to(cr, x, y);
                else cairo_line_to(cr, x, y);
            }
            cairo_stroke(cr);
        }
        return FALSE;
    }

    if (app->vis_mode == VIS_MODE_CORS_SPECNHOP) {
        cairo_pattern_t *bg = cairo_pattern_create_linear(0, 0, 0, h);
        cairo_pattern_add_color_stop_rgb(bg, 0.0, 0.02, 0.03, 0.07);
        cairo_pattern_add_color_stop_rgb(bg, 0.58, 0.07, 0.14, 0.24);
        cairo_pattern_add_color_stop_rgb(bg, 0.59, 0.03, 0.05, 0.09);
        cairo_pattern_add_color_stop_rgb(bg, 1.0, 0.01, 0.02, 0.04);
        cairo_set_source(cr, bg);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);
        cairo_pattern_destroy(bg);

        double horizon_y = h * 0.58;
        int spec_n = 36;
        double sw = w / spec_n;
        for (int i = 0; i < spec_n; i++) {
            int b = (i * VIS_BARS) / spec_n;
            double sh = app->vis_bars[b] * (horizon_y * 0.55);
            cairo_set_source_rgba(cr, 0.25, 0.72, 0.95, 0.26);
            cairo_rectangle(cr, i * sw + 1.0, horizon_y - sh, MAX(1.0, sw - 2.0), sh);
            cairo_fill(cr);
        }

        cairo_set_line_width(cr, 1.0);
        int cols = 14;
        for (int c = -cols; c <= cols; c++) {
            double top_x = cx + c * (w * 0.025);
            double bot_x = cx + c * (w * 0.11);
            cairo_set_source_rgba(cr, 0.20, 0.85, 0.65, 0.35);
            cairo_move_to(cr, top_x, horizon_y);
            cairo_line_to(cr, bot_x, h);
            cairo_stroke(cr);
        }

        int rows = 8;
        double scroll = fmod(app->vis_phase * 0.12, 1.0);
        for (int r = 0; r < rows; r++) {
            double t = (r + scroll) / rows;
            double p = pow(t, 1.85);
            double y = horizon_y + p * (h - horizon_y);
            cairo_set_source_rgba(cr, 0.20, 0.85, 0.65, 0.15 + 0.35 * p);
            cairo_move_to(cr, 0, y);
            cairo_line_to(cr, w, y);
            cairo_stroke(cr);
        }

        int hoppers = 9;
        for (int i = 0; i < hoppers; i++) {
            int b = (i * 5) % VIS_BARS;
            double depth_t = fmod((double)i / hoppers + 0.15, 1.0);
            double depth_p = pow(0.25 + 0.75 * depth_t, 1.6);
            double floor_y = horizon_y + depth_p * (h - horizon_y - 10.0);

            double spread = 0.12 + 0.36 * depth_p;
            double offset = ((double)i - (hoppers - 1) * 0.5) / ((hoppers - 1) * 0.5);
            double x = cx + offset * w * spread + sin(app->vis_phase * 0.7 + i) * 8.0;

            double bounce = fabs(sin(app->vis_phase * (1.8 + (i % 3) * 0.35) + i * 1.1));
            double hop_h = (12.0 + app->vis_bars[b] * (h * 0.30) + bass * 18.0) * bounce;
            double radius = (5.0 + app->vis_bars[b] * 9.0) * (0.45 + 0.75 * depth_p);

            cairo_save(cr);
            cairo_translate(cr, x, floor_y);
            cairo_scale(cr, 1.0, 0.32);
            cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.45);
            cairo_arc(cr, 0, 0, radius * (1.15 - 0.45 * bounce), 0, 2.0 * G_PI);
            cairo_fill(cr);
            cairo_restore(cr);

            cairo_pattern_t *ball = cairo_pattern_create_radial(
                x - radius * 0.3, floor_y - hop_h - radius * 0.3, radius * 0.1,
                x, floor_y - hop_h, radius * 1.1
            );
            cairo_pattern_add_color_stop_rgb(ball, 0.0, 1.0, 0.95, 0.75);
            cairo_pattern_add_color_stop_rgb(ball, 0.55, 0.98, 0.48, 0.16);
            cairo_pattern_add_color_stop_rgb(ball, 1.0, 0.45, 0.08, 0.25);
            cairo_set_source(cr, ball);
            cairo_arc(cr, x, floor_y - hop_h, radius, 0, 2.0 * G_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(ball);
        }
        return FALSE;
    }

    if (app->vis_mode == VIS_MODE_SONIQUE) {
        cairo_set_source_rgba(cr, 0.01, 0.02, 0.05, 0.28);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);

        double max_dist = hypot(cx, cy);
        for (int r = 1; r <= 3; r++) {
            double radius = (max_dist * 0.16 * r) * (0.85 + 0.35 * bass);
            cairo_set_line_width(cr, 1.2);
            cairo_set_source_rgba(cr, 0.15, 0.75, 1.0, 0.22 / r);
            cairo_arc(cr, cx, cy, radius, 0, 2.0 * G_PI);
            cairo_stroke(cr);
        }

        int stars = 96;
        for (int i = 0; i < stars; i++) {
            double angle = (double)i * 2.3999632 + app->vis_phase * 0.08;
            double speed = 0.25 + (i % 7) * 0.09 + bass * 0.35;
            double life = fmod((double)i * 0.173 + app->vis_phase * speed * 0.15, 1.0);
            double dist = life * max_dist * 0.72;

            double x = cx + cos(angle) * dist;
            double y = cy + sin(angle) * dist;
            double px = cx + cos(angle) * MAX(0.0, dist - (8.0 + bass * 22.0) * life);
            double py = cy + sin(angle) * MAX(0.0, dist - (8.0 + bass * 22.0) * life);

            double size = 1.0 + life * (2.2 + treble * 3.0);
            cairo_set_line_width(cr, size);
            cairo_set_source_rgba(cr, 0.25 + 0.75 * life, 0.70 + 0.30 * treble, 1.0, 0.25 + 0.70 * life);
            cairo_move_to(cr, px, py);
            cairo_line_to(cr, x, y);
            cairo_stroke(cr);
        }

        double core_r = 8.0 + bass * 28.0;
        cairo_pattern_t *glow = cairo_pattern_create_radial(cx, cy, 1.0, cx, cy, core_r * 2.2);
        cairo_pattern_add_color_stop_rgba(glow, 0.0, 0.90, 0.98, 1.0, 0.95);
        cairo_pattern_add_color_stop_rgba(glow, 0.4, 0.20, 0.75, 1.0, 0.45);
        cairo_pattern_add_color_stop_rgba(glow, 1.0, 0.05, 0.20, 0.60, 0.0);
        cairo_set_source(cr, glow);
        cairo_arc(cr, cx, cy, core_r * 2.2, 0, 2.0 * G_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(glow);
        return FALSE;
    }

    if (app->vis_mode == VIS_MODE_MILKDROP) {
        cairo_set_source_rgba(cr, 0.03, 0.02, 0.06, 0.22);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);

        double max_r = MIN(w, h) * 0.44;
        int rings = 4;
        int segs = 72;
        for (int r_idx = 1; r_idx <= rings; r_idx++) {
            double frac = (double)r_idx / rings;
            cairo_set_line_width(cr, 1.4 + frac * 1.2);
            double hue_shift = 0.5 + 0.5 * sin(app->vis_phase * 0.35 + r_idx);
            cairo_set_source_rgba(cr, 0.85 * hue_shift + 0.15, 0.25 + 0.55 * (1.0 - frac), 0.95, 0.35 + 0.45 * frac);

            for (int s = 0; s <= segs; s++) {
                double t = (2.0 * G_PI * s) / segs;
                int b = (s * VIS_BARS) / segs;
                double warp = sin(t * (3.0 + r_idx) + app->vis_phase * (r_idx % 2 ? 1.0 : -1.0));
                double radius = max_r * frac * (0.78 + 0.28 * app->vis_bars[b] + 0.12 * bass * warp);
                double rot = app->vis_phase * 0.18 * (r_idx % 2 ? 1.0 : -1.0);
                double x = cx + cos(t + rot) * radius;
                double y = cy + sin(t + rot) * radius;
                if (s == 0) cairo_move_to(cr, x, y);
                else cairo_line_to(cr, x, y);
            }
            cairo_close_path(cr);
            cairo_stroke(cr);
        }

        int rays = 24;
        for (int i = 0; i < rays; i++) {
            double ang = (2.0 * G_PI * i) / rays - app->vis_phase * 0.25;
            double amp = app->vis_bars[(i * 2) % VIS_BARS];
            double r0 = max_r * 0.18;
            double r1 = r0 + amp * max_r * (0.55 + 0.45 * mid);
            cairo_set_line_width(cr, 1.5);
            cairo_set_source_rgba(cr, 1.0, 0.55 + 0.35 * amp, 0.25, 0.75);
            cairo_move_to(cr, cx + cos(ang) * r0, cy + sin(ang) * r0);
            cairo_line_to(cr, cx + cos(ang) * r1, cy + sin(ang) * r1);
            cairo_stroke(cr);
        }
        return FALSE;
    }

    cairo_set_source_rgb(cr, 0.05, 0.06, 0.08);
    cairo_rectangle(cr, 0, 0, w, h);
    cairo_fill(cr);

    if (app->vis_mode == VIS_MODE_WAVE) {
        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, 0.12, 0.85, 0.98, 0.95);
        int points = 120;
        for (int i = 0; i < points; i++) {
            double t = (double)i / (double)(points - 1);
            double x = t * w;
            int b = (int)(t * (VIS_BARS - 1));
            double amp = app->vis_bars[b] * (h * 0.42);
            double y = cy + sin(t * 14.0 + app->vis_phase) * amp;
            if (i == 0) cairo_move_to(cr, x, y);
            else cairo_line_to(cr, x, y);
        }
        cairo_stroke(cr);
        return FALSE;
    }

    if (app->vis_mode == VIS_MODE_WINAMP_LED) {
        int cols = 24;
        int rows = 18;
        double gap = 3.0;
        double cw = (w - gap * (cols + 1)) / cols;
        double ch = (h - gap * (rows + 1)) / rows;
        if (cw < 2.0) cw = 2.0;
        if (ch < 2.0) ch = 2.0;

        for (int c = 0; c < cols; c++) {
            int idx = (c * VIS_BARS) / cols;
            int active_rows = (int)(app->vis_bars[idx] * rows);
            double x = gap + c * (cw + gap);
            for (int r = 0; r < active_rows; r++) {
                double y = h - gap - (r + 1) * (ch + gap);
                if (r < rows * 0.6) cairo_set_source_rgb(cr, 0.10, 0.85, 0.25);
                else if (r < rows * 0.85) cairo_set_source_rgb(cr, 0.95, 0.80, 0.10);
                else cairo_set_source_rgb(cr, 0.95, 0.20, 0.15);
                cairo_rectangle(cr, x, y, cw, ch);
                cairo_fill(cr);
            }
        }
        return FALSE;
    }

    if (app->vis_mode == VIS_MODE_AUDACIOUS_SCOPE) {
        cairo_set_line_width(cr, 1.8);
        cairo_set_source_rgba(cr, 0.35, 1.0, 0.55, 0.95);
        int points = 140;
        for (int i = 0; i < points; i++) {
            double t = (double)i / (double)(points - 1);
            double x = t * w;
            int b = (int)(t * (VIS_BARS - 1));
            double env = app->vis_bars[b] * (h * 0.28);
            double y = cy + cos(t * 22.0 - app->vis_phase * 1.4) * env;
            if (i == 0) cairo_move_to(cr, x, y);
            else cairo_line_to(cr, x, y);
        }
        cairo_stroke(cr);

        cairo_set_source_rgba(cr, 0.20, 0.75, 0.45, 0.45);
        for (int i = 0; i < points; i++) {
            double t = (double)i / (double)(points - 1);
            double x = t * w;
            int b = (int)(t * (VIS_BARS - 1));
            double env = app->vis_peaks[b] * (h * 0.28);
            double y = cy - sin(t * 16.0 + app->vis_phase) * env;
            if (i == 0) cairo_move_to(cr, x, y);
            else cairo_line_to(cr, x, y);
        }
        cairo_stroke(cr);
        return FALSE;
    }

    if (app->vis_mode == VIS_MODE_GOM_RING) {
        double base_r = MIN(w, h) * 0.22;
        cairo_set_line_width(cr, 2.5);
        for (int i = 0; i < VIS_BARS; i++) {
            double ang = (2.0 * G_PI * i) / VIS_BARS;
            double len = app->vis_bars[i] * (MIN(w, h) * 0.24);
            double x1 = cx + cos(ang) * base_r;
            double y1 = cy + sin(ang) * base_r;
            double x2 = cx + cos(ang) * (base_r + len);
            double y2 = cy + sin(ang) * (base_r + len);

            cairo_set_source_rgba(cr, 0.25, 0.78, 1.0, 0.9);
            cairo_move_to(cr, x1, y1);
            cairo_line_to(cr, x2, y2);
            cairo_stroke(cr);
        }

        cairo_arc(cr, cx, cy, base_r * (0.75 + app->vis_bars[0] * 0.25), 0, 2.0 * G_PI);
        cairo_set_source_rgba(cr, 0.98, 0.55, 0.18, 0.85);
        cairo_stroke(cr);
        return FALSE;
    }

    /* VIS_MODE_AIMP_SPECTRUM */
    double gap = 3.0;
    double bar_w = (w - gap * (VIS_BARS + 1)) / VIS_BARS;
    if (bar_w < 2.0) bar_w = 2.0;

    for (int i = 0; i < VIS_BARS; i++) {
        double x = gap + i * (bar_w + gap);
        double val = app->vis_bars[i];
        double bh = val * (h - 20.0);
        double y = h - 8.0 - bh;

        cairo_pattern_t *grad = cairo_pattern_create_linear(0, h - 8.0, 0, 8.0);
        cairo_pattern_add_color_stop_rgb(grad, 0.0, 0.05, 0.75, 0.45);
        cairo_pattern_add_color_stop_rgb(grad, 0.6, 0.15, 0.85, 0.95);
        cairo_pattern_add_color_stop_rgb(grad, 1.0, 1.00, 0.35, 0.25);

        cairo_set_source(cr, grad);
        cairo_rectangle(cr, x, y, bar_w, bh);
        cairo_fill(cr);
        cairo_pattern_destroy(grad);

        double py = h - 8.0 - (app->vis_peaks[i] * (h - 20.0));
        cairo_set_source_rgba(cr, 1.0, 0.92, 0.65, 0.95);
        cairo_rectangle(cr, x, py - 2.0, bar_w, 2.0);
        cairo_fill(cr);
    }
    return FALSE;
}

static gboolean on_vis_fs_key_press(GtkWidget *widget, GdkEventKey *event, gpointer user_data) {
    (void)widget;
    AppData *app = (AppData *)user_data;
    if (event->keyval == GDK_KEY_Escape && app->vis_fullscreen) {
        toggle_vis_fullscreen(app);
        return TRUE;
    }
    return FALSE;
}

static gboolean on_vis_fs_delete(GtkWidget *widget, GdkEvent *event, gpointer user_data) {
    (void)widget; (void)event;
    AppData *app = (AppData *)user_data;
    if (app->vis_fullscreen) {
        toggle_vis_fullscreen(app);
    }
    return TRUE;
}

static void toggle_vis_fullscreen(AppData *app) {
    if (!app->vis_area || !app->vis_parent_box) return;

    g_object_ref(app->vis_area);
    GtkWidget *cur_parent = gtk_widget_get_parent(app->vis_area);
    if (cur_parent && GTK_IS_CONTAINER(cur_parent)) {
        gtk_container_remove(GTK_CONTAINER(cur_parent), app->vis_area);
    }

    if (!app->vis_fullscreen) {
        GtkWidget *fs_win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
        gtk_window_set_title(GTK_WINDOW(fs_win), APP_NAME " - Visualización");
        gtk_window_set_decorated(GTK_WINDOW(fs_win), FALSE);
        gtk_window_fullscreen(GTK_WINDOW(fs_win));
        gtk_container_add(GTK_CONTAINER(fs_win), app->vis_area);

        if (gdk_screen_get_default() && app->theme_provider) {
            gtk_style_context_add_provider_for_screen(
                gdk_screen_get_default(), GTK_STYLE_PROVIDER(app->theme_provider),
                GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
            );
        }

        g_signal_connect(fs_win, "key-press-event", G_CALLBACK(on_vis_fs_key_press), app);
        g_signal_connect(fs_win, "delete-event", G_CALLBACK(on_vis_fs_delete), app);

        app->vis_fs_window = fs_win;
        app->vis_fullscreen = TRUE;
        gtk_widget_show_all(fs_win);
        gtk_window_present(GTK_WINDOW(fs_win));
    } else {
        gtk_box_pack_start(GTK_BOX(app->vis_parent_box), app->vis_area, TRUE, TRUE, 0);
        gtk_widget_show(app->vis_area);

        app->vis_fullscreen = FALSE;
        if (app->vis_fs_window) {
            GtkWidget *fs_win = app->vis_fs_window;
            app->vis_fs_window = NULL;
            gtk_widget_destroy(fs_win);
        }
    }

    g_object_unref(app->vis_area);
}

static gboolean on_vis_button_press(GtkWidget *widget, GdkEventButton *event, gpointer user_data) {
    (void)widget;
    AppData *app = (AppData *)user_data;
    if (event->type == GDK_2BUTTON_PRESS && event->button == 1) {
        toggle_vis_fullscreen(app);
        return TRUE;
    }
    return FALSE;
}

static gboolean update_visualizer(gpointer user_data) {
    AppData *app = (AppData *)user_data;
    app->vis_phase += 0.28;

    for (int i = 0; i < VIS_BARS; i++) {
        double target = 0.02;
        if (app->is_playing) {
            double low_bias = 1.0 - ((double)i / VIS_BARS) * 0.55;
            double wave = 0.5 + 0.5 * sin(app->vis_phase * (0.6 + (i % 7) * 0.18) + i * 0.4);
            double jitter = (double)g_random_int_range(0, 100) / 100.0;
            target = CLAMP((wave * 0.65 + jitter * 0.35) * low_bias, 0.04, 1.0);
        }
        app->vis_bars[i] = app->vis_bars[i] * 0.65 + target * 0.35;
        if (app->vis_bars[i] > app->vis_peaks[i]) {
            app->vis_peaks[i] = app->vis_bars[i];
        } else {
            app->vis_peaks[i] = MAX(0.02, app->vis_peaks[i] - 0.018);
        }
    }

    if (app->vis_area) gtk_widget_queue_draw(app->vis_area);
    return TRUE;
}

static void on_vis_mode_changed(GtkComboBox *combo, gpointer user_data) {
    ((AppData *)user_data)->vis_mode = gtk_combo_box_get_active(combo);
}

/* --- Gestión de pestañas (renombrar y eliminar) --- */
static gint find_tab_index_by_page(AppData *app, GtkWidget *page_container) {
    for (guint i = 0; i < app->tabs->len; i++) {
        PlaylistTab *t = g_ptr_array_index(app->tabs, i);
        if (t->page_container == page_container) return (gint)i;
    }
    return -1;
}

static void rename_tab_dialog(AppData *app, gint tab_idx) {
    if (tab_idx < 0 || (guint)tab_idx >= app->tabs->len) return;
    PlaylistTab *tab = g_ptr_array_index(app->tabs, (guint)tab_idx);

    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        "Renombrar pestaña", GTK_WINDOW(app->window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "_Cancelar", GTK_RESPONSE_CANCEL, "_Aceptar", GTK_RESPONSE_ACCEPT, NULL
    );

    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(entry), gtk_label_get_text(GTK_LABEL(tab->tab_label)));
    gtk_container_add(GTK_CONTAINER(gtk_dialog_get_content_area(GTK_DIALOG(dialog))), entry);
    gtk_widget_show_all(dialog);

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        gchar *clean_name = g_strdup(gtk_entry_get_text(GTK_ENTRY(entry)));
        g_strstrip(clean_name);
        if (*clean_name) gtk_label_set_text(GTK_LABEL(tab->tab_label), clean_name);
        g_free(clean_name);
    }
    gtk_widget_destroy(dialog);
}

static gboolean on_tab_label_button_press(GtkWidget *event_box, GdkEventButton *event, gpointer user_data) {
    AppData *app = (AppData *)user_data;
    if (event->type == GDK_2BUTTON_PRESS && event->button == 1) {
        GtkWidget *page = g_object_get_data(G_OBJECT(event_box), "page-container");
        rename_tab_dialog(app, find_tab_index_by_page(app, page));
        return TRUE;
    }
    return FALSE;
}

static void on_close_tab_clicked(GtkWidget *btn, gpointer user_data) {
    (void)btn;
    AppData *app = (AppData *)user_data;
    if (app->tabs->len <= 1) {
        gtk_label_set_text(GTK_LABEL(app->status_label), "Debe quedar al menos una pestaña.");
        return;
    }

    gint idx = gtk_notebook_get_current_page(GTK_NOTEBOOK(app->notebook));
    if (idx < 0 || (guint)idx >= app->tabs->len) return;
    PlaylistTab *tab = g_ptr_array_index(app->tabs, (guint)idx);
    GtkWidget *page = tab->page_container;

    if (idx == app->active_play_tab) {
        on_stop_clicked(NULL, app);
        app->active_play_tab = 0;
    } else if (idx < app->active_play_tab) {
        app->active_play_tab--;
    }

    gint page_num = gtk_notebook_page_num(GTK_NOTEBOOK(app->notebook), page);
    if (page_num >= 0) gtk_notebook_remove_page(GTK_NOTEBOOK(app->notebook), page_num);
    g_ptr_array_remove_index(app->tabs, (guint)idx);
    redraw_all_playlists(app);
}

static PlaylistTab *get_current_ui_tab(AppData *app) {
    gint page = gtk_notebook_get_current_page(GTK_NOTEBOOK(app->notebook));
    if (page < 0 || (guint)page >= app->tabs->len) return NULL;
    return g_ptr_array_index(app->tabs, (guint)page);
}

/* --- Abrir / Guardar lista de reproducción (.m3u / .m3u8) --- */
static gint load_m3u_playlist(AppData *app, PlaylistTab *tab, const gchar *m3u_path) {
    gchar *content = NULL;
    if (!g_file_get_contents(m3u_path, &content, NULL, NULL) || !content) {
        return -1;
    }

    gchar *base_dir = g_path_get_dirname(m3u_path);
    gchar **lines = g_strsplit(content, "\n", -1);
    gchar *pending_artist = NULL;
    gchar *pending_title = NULL;
    gint added = 0;

    for (gint i = 0; lines[i] != NULL; i++) {
        gchar *line = g_strstrip(lines[i]);
        if (*line == '\0') continue;

        if (g_str_has_prefix(line, "#EXTINF:")) {
            const gchar *comma = strchr(line, ',');
            g_free(pending_artist);
            g_free(pending_title);
            pending_artist = NULL;
            pending_title = NULL;

            if (comma && comma[1] != '\0') {
                const gchar *info = comma + 1;
                const gchar *sep = strstr(info, " - ");
                if (sep) {
                    pending_artist = g_strstrip(g_strndup(info, (gsize)(sep - info)));
                    pending_title = g_strstrip(g_strdup(sep + 3));
                } else {
                    pending_title = g_strstrip(g_strdup(info));
                }
            }
            continue;
        }

        if (*line == '#') continue;

        gchar *uri = NULL;
        if (g_str_has_prefix(line, "file://") || strstr(line, "://") != NULL) {
            uri = g_strdup(line);
        } else if (g_path_is_absolute(line)) {
            uri = g_filename_to_uri(line, NULL, NULL);
        } else {
            gchar *resolved = g_build_filename(base_dir, line, NULL);
            uri = g_filename_to_uri(resolved, NULL, NULL);
            g_free(resolved);
        }

        if (uri) {
            if (pending_title && *pending_title) {
                GtkTreeIter iter;
                gtk_list_store_append(tab->store, &iter);
                gtk_list_store_set(tab->store, &iter,
                                   COL_ARTIST, pending_artist ? pending_artist : "",
                                   COL_ALBUM, "",
                                   COL_TITLE, pending_title,
                                   COL_DURATION, "--:--",
                                   COL_URI, uri, -1);
            } else {
                discover_and_append(app, tab, uri);
            }
            g_free(uri);
            added++;
        }

        g_free(pending_artist);
        g_free(pending_title);
        pending_artist = NULL;
        pending_title = NULL;
    }

    g_free(pending_artist);
    g_free(pending_title);
    g_strfreev(lines);
    g_free(base_dir);
    g_free(content);
    return added;
}

static void on_open_playlist_clicked(GtkWidget *widget, gpointer user_data) {
    (void)widget;
    AppData *app = (AppData *)user_data;
    PlaylistTab *tab = get_current_ui_tab(app);
    if (!tab) return;

    GtkWidget *dialog = gtk_file_chooser_dialog_new(
        "Abrir lista de reproducción", GTK_WINDOW(app->window),
        GTK_FILE_CHOOSER_ACTION_OPEN,
        "_Cancelar", GTK_RESPONSE_CANCEL, "_Abrir", GTK_RESPONSE_ACCEPT, NULL
    );

    GtkFileFilter *filter = gtk_file_filter_new();
    gtk_file_filter_set_name(filter, "Listas M3U (*.m3u, *.m3u8)");
    gtk_file_filter_add_pattern(filter, "*.m3u");
    gtk_file_filter_add_pattern(filter, "*.m3u8");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dialog), filter);

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        gchar *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        if (filename) {
            gint added = load_m3u_playlist(app, tab, filename);
            if (added >= 0) {
                gchar *base = g_path_get_basename(filename);
                gchar *msg = g_strdup_printf("Cargadas %d pista(s) desde %s", added, base);
                gtk_label_set_text(GTK_LABEL(app->status_label), msg);
                g_free(msg);
                g_free(base);
            } else {
                gtk_label_set_text(GTK_LABEL(app->status_label), "No se pudo leer la lista seleccionada.");
            }
            g_free(filename);
        }
    }
    gtk_widget_destroy(dialog);
}

static void on_save_playlist_clicked(GtkWidget *widget, gpointer user_data) {
    (void)widget;
    AppData *app = (AppData *)user_data;
    PlaylistTab *tab = get_current_ui_tab(app);
    if (!tab) return;

    GtkTreeModel *model = GTK_TREE_MODEL(tab->store);
    gint n_rows = gtk_tree_model_iter_n_children(model, NULL);
    if (n_rows <= 0) {
        gtk_label_set_text(GTK_LABEL(app->status_label), "La lista actual está vacía.");
        return;
    }

    GtkWidget *dialog = gtk_file_chooser_dialog_new(
        "Guardar lista de reproducción", GTK_WINDOW(app->window),
        GTK_FILE_CHOOSER_ACTION_SAVE,
        "_Cancelar", GTK_RESPONSE_CANCEL, "_Guardar", GTK_RESPONSE_ACCEPT, NULL
    );
    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dialog), TRUE);

    const gchar *tab_name = gtk_label_get_text(GTK_LABEL(tab->tab_label));
    gchar *suggested = g_strdup_printf("%s.m3u", (tab_name && *tab_name) ? tab_name : "playlist");
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dialog), suggested);
    g_free(suggested);

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        gchar *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        if (filename) {
            gchar *target = g_str_has_suffix(filename, ".m3u") || g_str_has_suffix(filename, ".m3u8")
                ? g_strdup(filename)
                : g_strconcat(filename, ".m3u", NULL);

            GString *m3u = g_string_new("#EXTM3U\n");
            GtkTreeIter iter;
            gboolean valid = gtk_tree_model_get_iter_first(model, &iter);
            while (valid) {
                gchar *artist = NULL, *title = NULL, *uri = NULL;
                gtk_tree_model_get(model, &iter,
                                   COL_ARTIST, &artist,
                                   COL_TITLE, &title,
                                   COL_URI, &uri, -1);

                gchar *path = uri ? g_filename_from_uri(uri, NULL, NULL) : NULL;
                const gchar *entry_line = (path && *path) ? path : (uri ? uri : "");

                if (*entry_line) {
                    if (artist && *artist) {
                        g_string_append_printf(m3u, "#EXTINF:-1,%s - %s\n",
                                               artist, (title && *title) ? title : entry_line);
                    } else if (title && *title) {
                        g_string_append_printf(m3u, "#EXTINF:-1,%s\n", title);
                    }
                    g_string_append_printf(m3u, "%s\n", entry_line);
                }

                g_free(path);
                g_free(artist);
                g_free(title);
                g_free(uri);
                valid = gtk_tree_model_iter_next(model, &iter);
            }

            if (g_file_set_contents(target, m3u->str, (gssize)m3u->len, NULL)) {
                gchar *msg = g_strdup_printf("Lista guardada en %s", target);
                gtk_label_set_text(GTK_LABEL(app->status_label), msg);
                g_free(msg);
            } else {
                gtk_label_set_text(GTK_LABEL(app->status_label), "Error al guardar la lista.");
            }

            g_string_free(m3u, TRUE);
            g_free(target);
            g_free(filename);
        }
    }
    gtk_widget_destroy(dialog);
}

/* --- Metadatos y reproducción --- */
static void format_duration_ns(GstClockTime dur, gchar *buf, gsize size) {
    if (dur == GST_CLOCK_TIME_NONE || dur == 0) {
        g_strlcpy(buf, "--:--", size);
        return;
    }
    guint64 secs = dur / GST_SECOND;
    g_snprintf(buf, size, "%02u:%02u", (guint)(secs / 60), (guint)(secs % 60));
}

static void play_track_in_tab(AppData *app, gint tab_idx, GtkTreePath *path) {
    if (tab_idx < 0 || (guint)tab_idx >= app->tabs->len) return;
    PlaylistTab *tab = g_ptr_array_index(app->tabs, (guint)tab_idx);
    GtkTreeIter iter;
    if (!gtk_tree_model_get_iter(GTK_TREE_MODEL(tab->store), &iter, path)) return;

    gchar *uri = NULL, *artist = NULL, *album = NULL, *title = NULL;
    gtk_tree_model_get(GTK_TREE_MODEL(tab->store), &iter,
                       COL_ARTIST, &artist, COL_ALBUM, &album,
                       COL_TITLE, &title, COL_URI, &uri, -1);

    gst_element_set_state(app->playbin, GST_STATE_NULL);
    g_object_set(app->playbin, "uri", uri, NULL);
    gst_element_set_state(app->playbin, GST_STATE_PLAYING);

    app->is_playing = TRUE;
    app->active_play_tab = tab_idx;
    set_shared_progress_fraction(app, 0.0, "0%");
    sync_mini_player_ui(app);

    if (app->current_track_path) gtk_tree_path_free(app->current_track_path);
    app->current_track_path = gtk_tree_path_copy(path);
    redraw_all_playlists(app);

    GstDiscoverer *disc = gst_discoverer_new(2 * GST_SECOND, NULL);
    const GstTagList *tags = NULL;
    GstDiscovererInfo *info = NULL;
    if (disc) {
        info = gst_discoverer_discover_uri(disc, uri, NULL);
        if (info) tags = gst_discoverer_info_get_tags(info);
    }
    update_album_and_lyrics(app, uri, artist, album, title, tags);
    if (info) gst_discoverer_info_unref(info);
    if (disc) g_object_unref(disc);

    gchar *status = g_strdup_printf("Playing [%s]: %s - %s",
                                    gtk_label_get_text(GTK_LABEL(tab->tab_label)),
                                    (artist && *artist) ? artist : "Unknown Artist",
                                    (title && *title) ? title : uri);
    gtk_label_set_text(GTK_LABEL(app->status_label), status);

    g_free(status);
    g_free(artist);
    g_free(album);
    g_free(title);
    g_free(uri);
}

static void play_adjacent_track(AppData *app, gint delta) {
    if (!app->tabs || app->tabs->len == 0) return;

    gint tab_idx = gtk_notebook_get_current_page(GTK_NOTEBOOK(app->notebook));
    if (tab_idx < 0 || (guint)tab_idx >= app->tabs->len) {
        tab_idx = app->active_play_tab;
    }
    if (tab_idx < 0 || (guint)tab_idx >= app->tabs->len) return;

    PlaylistTab *tab = g_ptr_array_index(app->tabs, (guint)tab_idx);
    GtkTreeModel *model = GTK_TREE_MODEL(tab->store);
    gint n_rows = gtk_tree_model_iter_n_children(model, NULL);
    if (n_rows <= 0) {
        gtk_label_set_text(GTK_LABEL(app->status_label), "La pestaña actual no tiene pistas.");
        return;
    }

    gint target_idx = 0;
    if (tab_idx == app->active_play_tab && app->current_track_path) {
        gint *indices = gtk_tree_path_get_indices(app->current_track_path);
        gint cur_idx = indices ? indices[0] : 0;
        target_idx = cur_idx + delta;
        if (target_idx < 0) target_idx = n_rows - 1;
        else if (target_idx >= n_rows) target_idx = 0;
    } else {
        target_idx = (delta < 0) ? (n_rows - 1) : 0;
    }

    GtkTreePath *target_path = gtk_tree_path_new_from_indices(target_idx, -1);
    play_track_in_tab(app, tab_idx, target_path);
    gtk_tree_path_free(target_path);
}

void on_prev_clicked(GtkWidget *button, gpointer user_data) {
    (void)button;
    play_adjacent_track((AppData *)user_data, -1);
}

void on_next_clicked(GtkWidget *button, gpointer user_data) {
    (void)button;
    play_adjacent_track((AppData *)user_data, 1);
}

static void on_row_activated(GtkTreeView *tree_view, GtkTreePath *path,
                             GtkTreeViewColumn *column, gpointer user_data) {
    (void)tree_view; (void)column;
    AppData *app = (AppData *)user_data;
    play_track_in_tab(app, gtk_notebook_get_current_page(GTK_NOTEBOOK(app->notebook)), path);
}

static void discover_and_append(AppData *app, PlaylistTab *tab, const gchar *uri) {
    (void)app;
    GError *err = NULL;
    GstDiscoverer *disc = gst_discoverer_new(5 * GST_SECOND, &err);
    gchar *artist = NULL, *album = NULL, *title = NULL;
    gchar dur_buf[32] = "--:--";

    if (disc) {
        GstDiscovererInfo *info = gst_discoverer_discover_uri(disc, uri, &err);
        if (info && gst_discoverer_info_get_result(info) == GST_DISCOVERER_OK) {
            const GstTagList *tags = gst_discoverer_info_get_tags(info);
            if (tags) {
                gst_tag_list_get_string(tags, GST_TAG_ARTIST, &artist);
                gst_tag_list_get_string(tags, GST_TAG_ALBUM, &album);
                gst_tag_list_get_string(tags, GST_TAG_TITLE, &title);
            }
            format_duration_ns(gst_discoverer_info_get_duration(info), dur_buf, sizeof(dur_buf));
        }
        if (info) gst_discoverer_info_unref(info);
        g_object_unref(disc);
    }
    if (err) g_error_free(err);

    if (!title || !*title) {
        g_free(title);
        gchar *path = g_filename_from_uri(uri, NULL, NULL);
        title = path ? g_path_get_basename(path) : g_strdup(uri);
        g_free(path);
    }

    GtkTreeIter iter;
    gtk_list_store_append(tab->store, &iter);
    gtk_list_store_set(tab->store, &iter,
                       COL_ARTIST, artist ? artist : "",
                       COL_ALBUM, album ? album : "",
                       COL_TITLE, title,
                       COL_DURATION, dur_buf,
                       COL_URI, uri, -1);

    g_free(artist);
    g_free(album);
    g_free(title);
}

static void add_playlist_tab(AppData *app, const gchar *name) {
    PlaylistTab *tab = g_new0(PlaylistTab, 1);
    tab->store = gtk_list_store_new(NUM_COLS,
                                    G_TYPE_STRING, G_TYPE_STRING,
                                    G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    tab->tree_view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(tab->store));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(tab->tree_view), TRUE);
    gtk_tree_view_set_grid_lines(GTK_TREE_VIEW(tab->tree_view), GTK_TREE_VIEW_GRID_LINES_HORIZONTAL);

    GtkCssProvider *grid_css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(
        grid_css,
        "treeview.view row { border-bottom: 1px solid rgba(128, 128, 128, 0.28); }",
        -1, NULL
    );
    gtk_style_context_add_provider(
        gtk_widget_get_style_context(tab->tree_view),
        GTK_STYLE_PROVIDER(grid_css),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
    );
    g_object_unref(grid_css);

    const gchar *headers[4] = { "Artist", "Album", "Title", "Duration" };
    gboolean expand[4] = { FALSE, FALSE, TRUE, FALSE };
    for (int i = 0; i < 4; i++) {
        GtkCellRenderer *r = gtk_cell_renderer_text_new();
        GtkTreeViewColumn *col = gtk_tree_view_column_new();
        gtk_tree_view_column_set_title(col, headers[i]);
        gtk_tree_view_column_pack_start(col, r, TRUE);

        CellColorCtx *ctx = g_new0(CellColorCtx, 1);
        ctx->app = app;
        ctx->tab = tab;
        ctx->col_idx = i;
        gtk_tree_view_column_set_cell_data_func(col, r, active_track_cell_data_func, ctx, g_free);

        gtk_tree_view_column_set_expand(col, expand[i]);
        gtk_tree_view_column_set_resizable(col, TRUE);
        gtk_tree_view_append_column(GTK_TREE_VIEW(tab->tree_view), col);
    }
    g_signal_connect(tab->tree_view, "row-activated", G_CALLBACK(on_row_activated), app);

    GtkWidget *scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(scrolled), tab->tree_view);
    tab->page_container = scrolled;

    GtkWidget *tab_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *event_box = gtk_event_box_new();
    tab->tab_label = gtk_label_new(name);
    gtk_container_add(GTK_CONTAINER(event_box), tab->tab_label);
    g_object_set_data(G_OBJECT(event_box), "page-container", tab->page_container);
    g_signal_connect(event_box, "button-press-event", G_CALLBACK(on_tab_label_button_press), app);

    GtkWidget *close_btn = gtk_button_new_with_label("×");
    gtk_button_set_relief(GTK_BUTTON(close_btn), GTK_RELIEF_NONE);
    g_object_set_data(G_OBJECT(close_btn), "page-container", tab->page_container);
    g_signal_connect(close_btn, "clicked", G_CALLBACK(on_close_tab_clicked), app);

    gtk_box_pack_start(GTK_BOX(tab_box), event_box, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(tab_box), close_btn, FALSE, FALSE, 0);
    gtk_widget_show_all(tab_box);

    gint idx = gtk_notebook_append_page(GTK_NOTEBOOK(app->notebook), scrolled, tab_box);
    g_ptr_array_add(app->tabs, tab);

    gtk_widget_show_all(app->notebook);
    gtk_notebook_set_current_page(GTK_NOTEBOOK(app->notebook), idx);
}

/* --- Carga de múltiples carpetas --- */
static gboolean has_audio_extension(const gchar *filename) {
    static const gchar *exts[] = { ".mp3", ".flac", ".ogg", ".opus", ".wav", ".m4a", ".aac", ".wma", NULL };
    gchar *lower = g_ascii_strdown(filename, -1);
    gboolean match = FALSE;
    for (int i = 0; exts[i] != NULL; i++) {
        if (g_str_has_suffix(lower, exts[i])) { match = TRUE; break; }
    }
    g_free(lower);
    return match;
}

static void scan_folder_recursive(AppData *app, PlaylistTab *tab, const gchar *dir_path, int depth) {
    if (depth > 32) return;
    GDir *dir = g_dir_open(dir_path, 0, NULL);
    if (!dir) return;

    const gchar *entry;
    while ((entry = g_dir_read_name(dir)) != NULL) {
        if (g_strcmp0(entry, ".") == 0 || g_strcmp0(entry, "..") == 0) continue;
        gchar *full_path = g_build_filename(dir_path, entry, NULL);
        if (g_file_test(full_path, G_FILE_TEST_IS_DIR) && !g_file_test(full_path, G_FILE_TEST_IS_SYMLINK)) {
            scan_folder_recursive(app, tab, full_path, depth + 1);
        } else if (g_file_test(full_path, G_FILE_TEST_IS_REGULAR) && has_audio_extension(entry)) {
            gchar *uri = g_filename_to_uri(full_path, NULL, NULL);
            if (uri) { discover_and_append(app, tab, uri); g_free(uri); }
        }
        g_free(full_path);
    }
    g_dir_close(dir);
}

static void on_browse_folder_for_queue(GtkButton *button, gpointer user_data) {
    GtkListStore *folder_store = GTK_LIST_STORE(user_data);
    GtkWindow *parent = GTK_WINDOW(gtk_widget_get_toplevel(GTK_WIDGET(button)));
    GtkWidget *chooser = gtk_file_chooser_dialog_new(
        "Select Folder", parent, GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,
        "_Cancel", GTK_RESPONSE_CANCEL, "_Add", GTK_RESPONSE_ACCEPT, NULL
    );
    if (gtk_dialog_run(GTK_DIALOG(chooser)) == GTK_RESPONSE_ACCEPT) {
        gchar *folder = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(chooser));
        if (folder) {
            GtkTreeIter iter;
            gtk_list_store_append(folder_store, &iter);
            gtk_list_store_set(folder_store, &iter, 0, folder, -1);
            g_free(folder);
        }
    }
    gtk_widget_destroy(chooser);
}

static void on_remove_selected_folder(GtkButton *button, gpointer user_data) {
    (void)button;
    GtkTreeView *list = GTK_TREE_VIEW(user_data);
    GtkTreeSelection *sel = gtk_tree_view_get_selection(list);
    GtkTreeModel *model = NULL;
    GtkTreeIter iter;
    if (gtk_tree_selection_get_selected(sel, &model, &iter)) {
        gtk_list_store_remove(GTK_LIST_STORE(model), &iter);
    }
}

static void on_add_folders_clicked(GtkWidget *button, gpointer user_data) {
    (void)button;
    AppData *app = (AppData *)user_data;
    PlaylistTab *tab = get_current_ui_tab(app);
    if (!tab) return;

    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        "Add Multiple Folders", GTK_WINDOW(app->window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "_Cancel", GTK_RESPONSE_CANCEL, "_Import", GTK_RESPONSE_ACCEPT, NULL
    );
    gtk_window_set_default_size(GTK_WINDOW(dialog), 580, 320);

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 10);
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(dialog))), vbox, TRUE, TRUE, 0);

    GtkListStore *folder_store = gtk_list_store_new(1, G_TYPE_STRING);
    GtkWidget *list = gtk_tree_view_new_with_model(GTK_TREE_MODEL(folder_store));
    GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
    gtk_tree_view_append_column(GTK_TREE_VIEW(list),
        gtk_tree_view_column_new_with_attributes("Folders to import", renderer, "text", 0, NULL));

    GtkWidget *scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(scrolled), list);
    gtk_box_pack_start(GTK_BOX(vbox), scrolled, TRUE, TRUE, 0);

    GtkWidget *btn_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *browse_btn = make_icon_button("folder-new", "+ Browse Folder");
    GtkWidget *remove_btn = make_icon_button("list-remove", "Remove Selected");
    g_signal_connect(browse_btn, "clicked", G_CALLBACK(on_browse_folder_for_queue), folder_store);
    g_signal_connect(remove_btn, "clicked", G_CALLBACK(on_remove_selected_folder), list);
    gtk_box_pack_start(GTK_BOX(btn_box), browse_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(btn_box), remove_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), btn_box, FALSE, FALSE, 0);

    gtk_widget_show_all(dialog);
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        GtkTreeIter iter;
        gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(folder_store), &iter);
        gint count = 0;
        while (valid) {
            gchar *folder_path = NULL;
            gtk_tree_model_get(GTK_TREE_MODEL(folder_store), &iter, 0, &folder_path, -1);
            if (folder_path) {
                gchar *msg = g_strdup_printf("Scanning: %s", folder_path);
                gtk_label_set_text(GTK_LABEL(app->status_label), msg);
                g_free(msg);
                while (gtk_events_pending()) gtk_main_iteration();
                scan_folder_recursive(app, tab, folder_path, 0);
                g_free(folder_path);
                count++;
            }
            valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(folder_store), &iter);
        }
        gchar *done = g_strdup_printf("Imported %d folder(s).", count);
        gtk_label_set_text(GTK_LABEL(app->status_label), done);
        g_free(done);
    }
    g_object_unref(folder_store);
    gtk_widget_destroy(dialog);
}

/* --- Ecualizador de 10 bandas (estilo VLC) + Efectos y filtros de audio --- */
static void apply_eq_band_value(AppData *app, int band_idx, gdouble val) {
    if (band_idx < 0 || band_idx >= 10) return;
    app->eq_values[band_idx] = val;
    if (app->eq) {
        gdouble effective = app->eq_enabled ? val : 0.0;
        g_object_set(G_OBJECT(app->eq), EQ_BAND_PROPS[band_idx], effective, NULL);
    }
}

static void apply_preamp_value(AppData *app, gdouble db) {
    app->preamp_db = db;
    if (app->preamp_vol) {
        gdouble linear = app->eq_enabled ? pow(10.0, db / 20.0) : 1.0;
        g_object_set(G_OBJECT(app->preamp_vol), "volume", CLAMP(linear, 0.0, 4.0), NULL);
    }
}

static void sync_all_eq_bands(AppData *app) {
    if (!app->eq) return;
    for (int i = 0; i < 10; i++) {
        gdouble effective = app->eq_enabled ? app->eq_values[i] : 0.0;
        g_object_set(G_OBJECT(app->eq), EQ_BAND_PROPS[i], effective, NULL);
    }
    apply_preamp_value(app, app->preamp_db);
}

static void apply_audio_effects(AppData *app) {
    if (app->panorama) {
        g_object_set(G_OBJECT(app->panorama), "panorama", CLAMP(app->spatial_balance, -1.0, 1.0), NULL);
    }
    if (app->pitch_filter) {
        g_object_set(G_OBJECT(app->pitch_filter), "pitch", CLAMP(app->pitch_rate, 0.5, 2.0), NULL);
    }
    if (app->compressor) {
        if (app->comp_enabled) {
            g_object_set(G_OBJECT(app->compressor),
                         "threshold", CLAMP(app->comp_threshold, 0.01, 1.0),
                         "ratio", CLAMP(app->comp_ratio, 1.0, 20.0),
                         "attack", CLAMP(app->comp_attack, 0.1, 2000.0),
                         "release", CLAMP(app->comp_release, 1.0, 3000.0),
                         NULL);
        } else {
            g_object_set(G_OBJECT(app->compressor),
                         "threshold", 1.0,
                         "ratio", 1.0,
                         NULL);
        }
    }
}

static void apply_eq_preset(EqDialogData *eqd, int preset_idx) {
    int count = (int)(sizeof(EQ_PRESETS) / sizeof(EQ_PRESETS[0]));
    if (preset_idx < 0 || preset_idx >= count) return;
    eqd->syncing = TRUE;
    for (int i = 0; i < 10; i++) {
        gdouble val = EQ_PRESETS[preset_idx].bands[i];
        apply_eq_band_value(eqd->app, i, val);
        gtk_range_set_value(GTK_RANGE(eqd->scales[i]), val);
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(eqd->combo), preset_idx);
    eqd->syncing = FALSE;
}

static void on_eq_enable_toggled(GtkToggleButton *btn, gpointer user_data) {
    EqDialogData *eqd = (EqDialogData *)user_data;
    eqd->app->eq_enabled = gtk_toggle_button_get_active(btn);
    sync_all_eq_bands(eqd->app);
}

static void on_preamp_changed(GtkRange *range, gpointer user_data) {
    EqDialogData *eqd = (EqDialogData *)user_data;
    if (eqd->syncing) return;
    apply_preamp_value(eqd->app, gtk_range_get_value(range));
}

static void on_eq_preset_changed(GtkComboBox *combo, gpointer user_data) {
    EqDialogData *eqd = (EqDialogData *)user_data;
    if (!eqd->syncing) apply_eq_preset(eqd, gtk_combo_box_get_active(combo));
}

static void on_eq_reset_clicked(GtkButton *button, gpointer user_data) {
    (void)button;
    EqDialogData *eqd = (EqDialogData *)user_data;
    eqd->syncing = TRUE;
    apply_preamp_value(eqd->app, 0.0);
    gtk_range_set_value(GTK_RANGE(eqd->preamp_scale), 0.0);
    eqd->syncing = FALSE;
    apply_eq_preset(eqd, 0);
}

static void on_eq_band_changed(GtkRange *range, gpointer user_data) {
    EqDialogData *eqd = (EqDialogData *)user_data;
    if (eqd->syncing) return;
    int idx = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(range), "band-index"));
    apply_eq_band_value(eqd->app, idx, gtk_range_get_value(range));
}

static void on_balance_changed(GtkRange *range, gpointer user_data) {
    EqDialogData *eqd = (EqDialogData *)user_data;
    if (eqd->syncing) return;
    eqd->app->spatial_balance = gtk_range_get_value(range);
    apply_audio_effects(eqd->app);
}

static void on_pitch_changed(GtkRange *range, gpointer user_data) {
    EqDialogData *eqd = (EqDialogData *)user_data;
    if (eqd->syncing) return;
    eqd->app->pitch_rate = gtk_range_get_value(range);
    apply_audio_effects(eqd->app);
}

static void on_comp_toggled(GtkToggleButton *btn, gpointer user_data) {
    EqDialogData *eqd = (EqDialogData *)user_data;
    eqd->app->comp_enabled = gtk_toggle_button_get_active(btn);
    apply_audio_effects(eqd->app);
}

static void on_comp_param_changed(GtkRange *range, gpointer user_data) {
    EqDialogData *eqd = (EqDialogData *)user_data;
    if (eqd->syncing) return;
    const gchar *param = g_object_get_data(G_OBJECT(range), "comp-param");
    gdouble val = gtk_range_get_value(range);
    if (g_strcmp0(param, "threshold") == 0) eqd->app->comp_threshold = val;
    else if (g_strcmp0(param, "ratio") == 0) eqd->app->comp_ratio = val;
    else if (g_strcmp0(param, "attack") == 0) eqd->app->comp_attack = val;
    else if (g_strcmp0(param, "release") == 0) eqd->app->comp_release = val;
    apply_audio_effects(eqd->app);
}

static void on_effects_reset_clicked(GtkButton *button, gpointer user_data) {
    (void)button;
    EqDialogData *eqd = (EqDialogData *)user_data;
    eqd->syncing = TRUE;
    eqd->app->spatial_balance = 0.0;
    eqd->app->pitch_rate = 1.0;
    eqd->app->comp_enabled = FALSE;
    eqd->app->comp_threshold = 0.5;
    eqd->app->comp_ratio = 4.0;
    eqd->app->comp_attack = 20.0;
    eqd->app->comp_release = 250.0;
    if (eqd->balance_scale) gtk_range_set_value(GTK_RANGE(eqd->balance_scale), 0.0);
    if (eqd->pitch_scale) gtk_range_set_value(GTK_RANGE(eqd->pitch_scale), 1.0);
    if (eqd->comp_chk) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(eqd->comp_chk), FALSE);
    if (eqd->comp_thresh_scale) gtk_range_set_value(GTK_RANGE(eqd->comp_thresh_scale), 0.5);
    if (eqd->comp_ratio_scale) gtk_range_set_value(GTK_RANGE(eqd->comp_ratio_scale), 4.0);
    if (eqd->comp_attack_scale) gtk_range_set_value(GTK_RANGE(eqd->comp_attack_scale), 20.0);
    if (eqd->comp_release_scale) gtk_range_set_value(GTK_RANGE(eqd->comp_release_scale), 250.0);
    eqd->syncing = FALSE;
    apply_audio_effects(eqd->app);
}

static void on_eq_clicked(GtkWidget *button, gpointer user_data) {
    (void)button;
    AppData *app = (AppData *)user_data;
    if (!app->eq) {
        gtk_label_set_text(GTK_LABEL(app->status_label), "equalizer-10bands no disponible en GStreamer.");
        return;
    }

    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        "Efectos de audio y Ecualizador (VLC)", GTK_WINDOW(app->window),
        GTK_DIALOG_DESTROY_WITH_PARENT, "_Cerrar", GTK_RESPONSE_CLOSE, NULL
    );
    gtk_window_set_default_size(GTK_WINDOW(dialog), 740, 390);

    EqDialogData eqd = { .app = app };
    GtkWidget *nb = gtk_notebook_new();
    gtk_container_set_border_width(GTK_CONTAINER(nb), 8);
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(dialog))), nb, TRUE, TRUE, 0);

    /* --- Pestaña 1: Ecualizador de 10 bandas estilo VLC --- */
    GtkWidget *eq_page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(eq_page), 10);

    GtkWidget *top_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    eqd.enable_chk = gtk_check_button_new_with_label("Habilitar");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(eqd.enable_chk), app->eq_enabled);
    g_signal_connect(eqd.enable_chk, "toggled", G_CALLBACK(on_eq_enable_toggled), &eqd);

    eqd.combo = gtk_combo_box_text_new();
    int preset_count = (int)(sizeof(EQ_PRESETS) / sizeof(EQ_PRESETS[0]));
    for (int i = 0; i < preset_count; i++) {
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(eqd.combo), EQ_PRESETS[i].name);
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(eqd.combo), 0);
    g_signal_connect(eqd.combo, "changed", G_CALLBACK(on_eq_preset_changed), &eqd);

    GtkWidget *reset_btn = make_icon_button("edit-undo", "Restablecer (Plano)");
    g_signal_connect(reset_btn, "clicked", G_CALLBACK(on_eq_reset_clicked), &eqd);

    gtk_box_pack_start(GTK_BOX(top_bar), eqd.enable_chk, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(top_bar), gtk_label_new("Preajuste:"), FALSE, FALSE, 4);
    gtk_box_pack_start(GTK_BOX(top_bar), eqd.combo, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(top_bar), reset_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(eq_page), top_bar, FALSE, FALSE, 0);

    GtkWidget *bands_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(eq_page), bands_box, TRUE, TRUE, 0);

    /* Columna de Preamplificación (Preamp) estilo VLC */
    GtkWidget *pre_col = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    eqd.preamp_scale = gtk_scale_new_with_range(GTK_ORIENTATION_VERTICAL, -20.0, 20.0, 0.5);
    gtk_range_set_inverted(GTK_RANGE(eqd.preamp_scale), TRUE);
    gtk_range_set_value(GTK_RANGE(eqd.preamp_scale), app->preamp_db);
    gtk_widget_set_vexpand(eqd.preamp_scale, TRUE);
    g_signal_connect(eqd.preamp_scale, "value-changed", G_CALLBACK(on_preamp_changed), &eqd);
    gtk_box_pack_start(GTK_BOX(pre_col), eqd.preamp_scale, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(pre_col), gtk_label_new("Preamp"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(bands_box), pre_col, FALSE, FALSE, 4);
    gtk_box_pack_start(GTK_BOX(bands_box), gtk_separator_new(GTK_ORIENTATION_VERTICAL), FALSE, FALSE, 4);

    /* 10 bandas ISO de VLC (-12 dB a +12 dB) */
    for (int i = 0; i < 10; i++) {
        GtkWidget *col = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
        GtkWidget *scale = gtk_scale_new_with_range(GTK_ORIENTATION_VERTICAL, -12.0, 12.0, 0.5);
        gtk_range_set_inverted(GTK_RANGE(scale), TRUE);
        gtk_range_set_value(GTK_RANGE(scale), app->eq_values[i]);
        gtk_widget_set_vexpand(scale, TRUE);
        g_object_set_data(G_OBJECT(scale), "band-index", GINT_TO_POINTER(i));
        g_signal_connect(scale, "value-changed", G_CALLBACK(on_eq_band_changed), &eqd);
        eqd.scales[i] = scale;

        gtk_box_pack_start(GTK_BOX(col), scale, TRUE, TRUE, 0);
        gtk_box_pack_start(GTK_BOX(col), gtk_label_new(EQ_BAND_LABELS[i]), FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(bands_box), col, TRUE, TRUE, 0);
    }
    gtk_notebook_append_page(GTK_NOTEBOOK(nb), eq_page, gtk_label_new("Ecualizador"));

    /* --- Pestaña 2: Compresor dinámico y Filtros de audio --- */
    GtkWidget *fx_page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(fx_page), 12);

    GtkWidget *bal_frame = gtk_frame_new("Balance estéreo / Espacializador");
    GtkWidget *bal_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(bal_box), 8);
    eqd.balance_scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, -1.0, 1.0, 0.05);
    gtk_range_set_value(GTK_RANGE(eqd.balance_scale), app->spatial_balance);
    g_signal_connect(eqd.balance_scale, "value-changed", G_CALLBACK(on_balance_changed), &eqd);
    gtk_box_pack_start(GTK_BOX(bal_box), gtk_label_new("Izq (-1.0)"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(bal_box), eqd.balance_scale, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(bal_box), gtk_label_new("Der (+1.0)"), FALSE, FALSE, 0);
    gtk_container_add(GTK_CONTAINER(bal_frame), bal_box);
    gtk_box_pack_start(GTK_BOX(fx_page), bal_frame, FALSE, FALSE, 0);

    if (!app->panorama) {
        gtk_widget_set_sensitive(bal_frame, FALSE);
        gtk_widget_set_tooltip_text(bal_frame, "Plugin GStreamer 'audiopanorama' no disponible.");
    }

    GtkWidget *pitch_frame = gtk_frame_new("Tono / Pitch (filtro SoundTouch)");
    GtkWidget *pitch_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(pitch_box), 8);
    eqd.pitch_scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0.5, 2.0, 0.05);
    gtk_range_set_value(GTK_RANGE(eqd.pitch_scale), app->pitch_rate);
    g_signal_connect(eqd.pitch_scale, "value-changed", G_CALLBACK(on_pitch_changed), &eqd);
    gtk_box_pack_start(GTK_BOX(pitch_box), gtk_label_new("Grave (0.5x)"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(pitch_box), eqd.pitch_scale, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(pitch_box), gtk_label_new("Agudo (2.0x)"), FALSE, FALSE, 0);
    gtk_container_add(GTK_CONTAINER(pitch_frame), pitch_box);
    gtk_box_pack_start(GTK_BOX(fx_page), pitch_frame, FALSE, FALSE, 0);

    if (!app->pitch_filter) {
        gtk_widget_set_sensitive(pitch_frame, FALSE);
        gtk_widget_set_tooltip_text(pitch_frame, "Plugin GStreamer 'pitch' (gst-plugins-bad) no disponible.");
    }

    GtkWidget *comp_frame = gtk_frame_new("Compresor dinámico (audiodynamic)");
    GtkWidget *comp_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(comp_vbox), 8);
    eqd.comp_chk = gtk_check_button_new_with_label("Habilitar compresor");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(eqd.comp_chk), app->comp_enabled);
    g_signal_connect(eqd.comp_chk, "toggled", G_CALLBACK(on_comp_toggled), &eqd);
    gtk_box_pack_start(GTK_BOX(comp_vbox), eqd.comp_chk, FALSE, FALSE, 0);

    GtkWidget *comp_grid = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(comp_grid), 10);
    gtk_grid_set_row_spacing(GTK_GRID(comp_grid), 4);

    eqd.comp_thresh_scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0.05, 1.0, 0.05);
    gtk_range_set_value(GTK_RANGE(eqd.comp_thresh_scale), app->comp_threshold);
    g_object_set_data(G_OBJECT(eqd.comp_thresh_scale), "comp-param", "threshold");
    g_signal_connect(eqd.comp_thresh_scale, "value-changed", G_CALLBACK(on_comp_param_changed), &eqd);
    gtk_widget_set_hexpand(eqd.comp_thresh_scale, TRUE);

    eqd.comp_ratio_scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 1.0, 12.0, 0.5);
    gtk_range_set_value(GTK_RANGE(eqd.comp_ratio_scale), app->comp_ratio);
    g_object_set_data(G_OBJECT(eqd.comp_ratio_scale), "comp-param", "ratio");
    g_signal_connect(eqd.comp_ratio_scale, "value-changed", G_CALLBACK(on_comp_param_changed), &eqd);

    eqd.comp_attack_scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 1.0, 200.0, 1.0);
    gtk_range_set_value(GTK_RANGE(eqd.comp_attack_scale), app->comp_attack);
    g_object_set_data(G_OBJECT(eqd.comp_attack_scale), "comp-param", "attack");
    g_signal_connect(eqd.comp_attack_scale, "value-changed", G_CALLBACK(on_comp_param_changed), &eqd);

    eqd.comp_release_scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 10.0, 1000.0, 10.0);
    gtk_range_set_value(GTK_RANGE(eqd.comp_release_scale), app->comp_release);
    g_object_set_data(G_OBJECT(eqd.comp_release_scale), "comp-param", "release");
    g_signal_connect(eqd.comp_release_scale, "value-changed", G_CALLBACK(on_comp_param_changed), &eqd);

    gtk_grid_attach(GTK_GRID(comp_grid), gtk_label_new("Umbral (Threshold):"), 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(comp_grid), eqd.comp_thresh_scale, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(comp_grid), gtk_label_new("Relación (Ratio):"), 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(comp_grid), eqd.comp_ratio_scale, 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(comp_grid), gtk_label_new("Ataque (ms):"), 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(comp_grid), eqd.comp_attack_scale, 1, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(comp_grid), gtk_label_new("Liberación (ms):"), 0, 3, 1, 1);
    gtk_grid_attach(GTK_GRID(comp_grid), eqd.comp_release_scale, 1, 3, 1, 1);
    gtk_box_pack_start(GTK_BOX(comp_vbox), comp_grid, FALSE, FALSE, 0);
    gtk_container_add(GTK_CONTAINER(comp_frame), comp_vbox);
    gtk_box_pack_start(GTK_BOX(fx_page), comp_frame, FALSE, FALSE, 0);

    if (!app->compressor) {
        gtk_widget_set_sensitive(comp_frame, FALSE);
        gtk_widget_set_tooltip_text(comp_frame, "Plugin GStreamer 'audiodynamic' no disponible.");
    }

    GtkWidget *fx_reset_btn = make_icon_button("edit-undo", "Restablecer filtros");
    g_signal_connect(fx_reset_btn, "clicked", G_CALLBACK(on_effects_reset_clicked), &eqd);
    gtk_box_pack_end(GTK_BOX(fx_page), fx_reset_btn, FALSE, FALSE, 0);

    gtk_notebook_append_page(GTK_NOTEBOOK(nb), fx_page, gtk_label_new("Filtros y efectos"));

    gtk_widget_show_all(dialog);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

/* --- Controles principales --- */
static void on_new_tab_clicked(GtkWidget *button, gpointer user_data) {
    (void)button;
    AppData *app = (AppData *)user_data;
    gchar *title = g_strdup_printf("Playlist %u", app->tabs->len + 1);
    add_playlist_tab(app, title);
    g_free(title);
}

static void on_rename_current_tab_clicked(GtkWidget *widget, gpointer user_data) {
    (void)widget;
    AppData *app = (AppData *)user_data;
    gint idx = gtk_notebook_get_current_page(GTK_NOTEBOOK(app->notebook));
    rename_tab_dialog(app, idx);
}

static void on_add_files_clicked(GtkWidget *button, gpointer user_data) {
    (void)button;
    AppData *app = (AppData *)user_data;
    PlaylistTab *tab = get_current_ui_tab(app);
    if (!tab) return;

    GtkWidget *dialog = gtk_file_chooser_dialog_new(
        "Add Audio Files", GTK_WINDOW(app->window), GTK_FILE_CHOOSER_ACTION_OPEN,
        "_Cancel", GTK_RESPONSE_CANCEL, "_Open", GTK_RESPONSE_ACCEPT, NULL
    );
    gtk_file_chooser_set_select_multiple(GTK_FILE_CHOOSER(dialog), TRUE);
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        GSList *uris = gtk_file_chooser_get_uris(GTK_FILE_CHOOSER(dialog));
        for (GSList *l = uris; l != NULL; l = l->next) {
            discover_and_append(app, tab, (const gchar *)l->data);
            g_free(l->data);
        }
        g_slist_free(uris);
    }
    gtk_widget_destroy(dialog);
}

void on_play_pause_clicked(GtkWidget *button, gpointer user_data) {
    (void)button;
    AppData *app = (AppData *)user_data;
    if (app->is_playing) {
        gst_element_set_state(app->playbin, GST_STATE_PAUSED);
        app->is_playing = FALSE;
        sync_mini_player_ui(app);
    } else if (app->current_track_path) {
        gst_element_set_state(app->playbin, GST_STATE_PLAYING);
        app->is_playing = TRUE;
        sync_mini_player_ui(app);
    } else {
        gint page = gtk_notebook_get_current_page(GTK_NOTEBOOK(app->notebook));
        GtkTreePath *first = gtk_tree_path_new_first();
        play_track_in_tab(app, page, first);
        gtk_tree_path_free(first);
    }
}

static void on_stop_clicked(GtkWidget *button, gpointer user_data) {
    (void)button;
    AppData *app = (AppData *)user_data;
    if (app->playbin) {
        gst_element_set_state(app->playbin, GST_STATE_NULL);
    }
    app->is_playing = FALSE;
    app->active_lyric_idx = -1;
    sync_mini_player_ui(app);
    set_shared_progress_fraction(app, 0.0, "0%");
    if (app->status_label) {
        gtk_label_set_text(GTK_LABEL(app->status_label),
            app->vis_fullscreen ? "Stopped. (Visualización en pantalla completa - Esc para salir)" : "Stopped.");
    }
}

static void on_toggle_vis_fs_activate(GtkWidget *widget, gpointer user_data) {
    (void)widget;
    toggle_vis_fullscreen((AppData *)user_data);
}

static void on_toggle_lyrics_fs_activate(GtkWidget *widget, gpointer user_data) {
    (void)widget;
    toggle_lyrics_fullscreen((AppData *)user_data);
}

static void on_quit_activate(GtkWidget *widget, gpointer user_data) {
    (void)widget;
    gtk_widget_destroy(((AppData *)user_data)->window);
}

static void on_volume_changed(GtkScaleButton *button, gdouble value, gpointer user_data) {
    (void)button;
    g_object_set(((AppData *)user_data)->playbin, "volume", value, NULL);
}

static gboolean on_main_progress_button_press(GtkWidget *widget, GdkEventButton *event, gpointer user_data) {
    (void)widget;
    AppData *app = (AppData *)user_data;
    if (event->button != 1 || !app->playbin || !app->main_progress_bar) return FALSE;

    GtkAllocation alloc;
    gtk_widget_get_allocation(app->main_progress_bar, &alloc);
    if (alloc.width <= 0) return FALSE;

    gdouble frac = CLAMP(event->x / (gdouble)alloc.width, 0.0, 1.0);
    gint64 duration = -1;
    if (gst_element_query_duration(app->playbin, GST_FORMAT_TIME, &duration) && duration > 0) {
        gint64 pos = (gint64)(frac * duration);
        gst_element_seek_simple(app->playbin, GST_FORMAT_TIME,
                                GST_SEEK_FLAG_FLUSH | GST_SEEK_FLAG_KEY_UNIT, pos);
        update_karaoke_sync(app, pos / GST_MSECOND);
    }

    gchar pct[16];
    g_snprintf(pct, sizeof(pct), "%.0f%%", frac * 100.0);
    set_shared_progress_fraction(app, frac, pct);
    return TRUE;
}

static gboolean update_seek_bar(gpointer user_data) {
    AppData *app = (AppData *)user_data;
    if (!app->is_playing) return TRUE;
    gint64 cur = -1, dur = -1;
    if (gst_element_query_position(app->playbin, GST_FORMAT_TIME, &cur) && cur >= 0) {
        update_karaoke_sync(app, cur / GST_MSECOND);
        if (gst_element_query_duration(app->playbin, GST_FORMAT_TIME, &dur) && dur > 0) {
            gdouble frac = CLAMP((gdouble)cur / (gdouble)dur, 0.0, 1.0);
            gchar pct[16];
            g_snprintf(pct, sizeof(pct), "%.0f%%", frac * 100.0);
            set_shared_progress_fraction(app, frac, pct);
        }
    }
    return TRUE;
}

static gboolean on_gst_bus_message(GstBus *bus, GstMessage *msg, gpointer user_data) {
    (void)bus;
    AppData *app = (AppData *)user_data;

    if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_EOS) {
        if (app->current_track_path && app->tabs &&
            app->active_play_tab >= 0 && (guint)app->active_play_tab < app->tabs->len) {
            PlaylistTab *tab = g_ptr_array_index(app->tabs, (guint)app->active_play_tab);
            GtkTreePath *next_path = gtk_tree_path_copy(app->current_track_path);
            gtk_tree_path_next(next_path);

            GtkTreeIter iter;
            if (gtk_tree_model_get_iter(GTK_TREE_MODEL(tab->store), &iter, next_path)) {
                play_track_in_tab(app, app->active_play_tab, next_path);
            } else {
                on_stop_clicked(NULL, app);
            }
            gtk_tree_path_free(next_path);
        } else {
            on_stop_clicked(NULL, app);
        }
    } else if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR) {
        GError *err = NULL;
        gchar *debug = NULL;
        gst_message_parse_error(msg, &err, &debug);
        if (app->status_label && err) {
            gchar *emsg = g_strdup_printf("Error de audio: %s", err->message);
            gtk_label_set_text(GTK_LABEL(app->status_label), emsg);
            g_free(emsg);
        }
        if (err) g_error_free(err);
        g_free(debug);
        app->is_playing = FALSE;
        sync_mini_player_ui(app);
    }
    return TRUE;
}

static void on_destroy(GtkWidget *widget, gpointer user_data) {
    (void)widget;
    AppData *app = (AppData *)user_data;
    if (app->lyrics_fs_window) {
        GtkWidget *lwin = app->lyrics_fs_window;
        app->lyrics_fs_window = NULL;
        app->lyrics_fullscreen = FALSE;
        gtk_widget_destroy(lwin);
    }
    if (app->mini_window) {
        GtkWidget *mw = app->mini_window;
        app->mini_window = NULL;
        gtk_widget_destroy(mw);
    }
    if (app->vis_fs_window) {
        if (app->vis_area && app->vis_parent_box) {
            g_object_ref(app->vis_area);
            GtkWidget *cur_parent = gtk_widget_get_parent(app->vis_area);
            if (cur_parent && GTK_IS_CONTAINER(cur_parent)) {
                gtk_container_remove(GTK_CONTAINER(cur_parent), app->vis_area);
            }
            gtk_box_pack_start(GTK_BOX(app->vis_parent_box), app->vis_area, TRUE, TRUE, 0);
            g_object_unref(app->vis_area);
        }
        GtkWidget *fs_win = app->vis_fs_window;
        app->vis_fs_window = NULL;
        app->vis_fullscreen = FALSE;
        gtk_widget_destroy(fs_win);
    }
    if (app->playbin) {
        gst_element_set_state(app->playbin, GST_STATE_NULL);
        gst_object_unref(app->playbin);
        app->playbin = NULL;
    }
    clear_lyric_lines(app);
    if (app->lyric_lines) g_array_free(app->lyric_lines, TRUE);
    if (app->karaoke_rows) g_ptr_array_free(app->karaoke_rows, TRUE);
    if (app->karaoke_fs_rows) g_ptr_array_free(app->karaoke_fs_rows, TRUE);
    if (app->theme_provider) g_object_unref(app->theme_provider);
    if (app->current_track_path) gtk_tree_path_free(app->current_track_path);
    g_free(app->current_audio_path);
    g_free(app->current_artist);
    g_free(app->current_album);
    g_free(app->current_title);
    if (app->tabs) g_ptr_array_free(app->tabs, TRUE);
    curl_global_cleanup();
    gtk_main_quit();
}

static GstElement *build_eq_sink(AppData *app) {
    GstElement *bin = gst_bin_new("eq_sink_bin");
    GstElement *convert = gst_element_factory_make("audioconvert", NULL);
    app->preamp_vol = gst_element_factory_make("volume", "preamp_vol");
    app->eq = gst_element_factory_make("equalizer-10bands", "eq10");
    app->panorama = gst_element_factory_make("audiopanorama", "panorama");
    app->compressor = gst_element_factory_make("audiodynamic", "compressor");
    app->pitch_filter = gst_element_factory_make("pitch", "pitch_filter");
    GstElement *resample = gst_element_factory_make("audioresample", NULL);
    GstElement *sink = gst_element_factory_make("autoaudiosink", NULL);

    if (!bin || !convert || !app->eq || !resample || !sink) {
        if (bin) gst_object_unref(bin);
        app->eq = NULL;
        app->preamp_vol = NULL;
        app->panorama = NULL;
        app->compressor = NULL;
        app->pitch_filter = NULL;
        return NULL;
    }

    GstElement *chain[8];
    int n = 0;
    chain[n++] = convert;
    if (app->preamp_vol) chain[n++] = app->preamp_vol;
    chain[n++] = app->eq;
    if (app->panorama) chain[n++] = app->panorama;
    if (app->compressor) {
        g_object_set(G_OBJECT(app->compressor),
                     "characteristics", 0, /* hard-knee */
                     "mode", 0,            /* compressor */
                     "threshold", 1.0,
                     "ratio", 1.0,
                     NULL);
        chain[n++] = app->compressor;
    }
    if (app->pitch_filter) {
        g_object_set(G_OBJECT(app->pitch_filter), "pitch", 1.0, NULL);
        chain[n++] = app->pitch_filter;
    }
    chain[n++] = resample;
    chain[n++] = sink;

    for (int i = 0; i < n; i++) {
        gst_bin_add(GST_BIN(bin), chain[i]);
    }
    for (int i = 0; i < n - 1; i++) {
        gst_element_link(chain[i], chain[i + 1]);
    }

    GstPad *pad = gst_element_get_static_pad(convert, "sink");
    gst_element_add_pad(bin, gst_ghost_pad_new("sink", pad));
    gst_object_unref(pad);
    return bin;
}

/* --- Barra de menú estilo Geany --- */
static GtkWidget *build_menubar(AppData *app, GtkAccelGroup *accel) {
    GtkWidget *menubar = gtk_menu_bar_new();

    /* Archivo */
    GtkWidget *file_item = gtk_menu_item_new_with_mnemonic("_Archivo");
    GtkWidget *file_menu = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(file_item), file_menu);

    GtkWidget *add_files_mi = make_menu_item_with_icon("document-open", "Abrir archivos...");
    gtk_widget_add_accelerator(add_files_mi, "activate", accel, GDK_KEY_o, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE);
    g_signal_connect(add_files_mi, "activate", G_CALLBACK(on_add_files_clicked), app);
    gtk_menu_shell_append(GTK_MENU_SHELL(file_menu), add_files_mi);

    GtkWidget *add_folders_mi = make_menu_item_with_icon("folder-new", "Agregar carpetas...");
    g_signal_connect(add_folders_mi, "activate", G_CALLBACK(on_add_folders_clicked), app);
    gtk_menu_shell_append(GTK_MENU_SHELL(file_menu), add_folders_mi);

    gtk_menu_shell_append(GTK_MENU_SHELL(file_menu), gtk_separator_menu_item_new());

    GtkWidget *open_pl_mi = make_menu_item_with_icon("document-open", "Abrir lista (.m3u/.m3u8)...");
    g_signal_connect(open_pl_mi, "activate", G_CALLBACK(on_open_playlist_clicked), app);
    gtk_menu_shell_append(GTK_MENU_SHELL(file_menu), open_pl_mi);

    GtkWidget *save_pl_mi = make_menu_item_with_icon("document-save-as", "Guardar lista (.m3u)...");
    gtk_widget_add_accelerator(save_pl_mi, "activate", accel, GDK_KEY_s, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE);
    g_signal_connect(save_pl_mi, "activate", G_CALLBACK(on_save_playlist_clicked), app);
    gtk_menu_shell_append(GTK_MENU_SHELL(file_menu), save_pl_mi);

    gtk_menu_shell_append(GTK_MENU_SHELL(file_menu), gtk_separator_menu_item_new());

    GtkWidget *quit_mi = make_menu_item_with_icon("application-exit", "Salir");
    gtk_widget_add_accelerator(quit_mi, "activate", accel, GDK_KEY_q, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE);
    g_signal_connect(quit_mi, "activate", G_CALLBACK(on_quit_activate), app);
    gtk_menu_shell_append(GTK_MENU_SHELL(file_menu), quit_mi);

    gtk_menu_shell_append(GTK_MENU_SHELL(menubar), file_item);

    /* Reproducción */
    GtkWidget *play_item = gtk_menu_item_new_with_mnemonic("_Reproducción");
    GtkWidget *play_menu = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(play_item), play_menu);

    GtkWidget *pp_mi = make_menu_item_with_icon("media-playback-start", "Play / Pause");
    g_signal_connect(pp_mi, "activate", G_CALLBACK(on_play_pause_clicked), app);
    gtk_menu_shell_append(GTK_MENU_SHELL(play_menu), pp_mi);

    GtkWidget *stop_mi = make_menu_item_with_icon("media-playback-stop", "Stop");
    g_signal_connect(stop_mi, "activate", G_CALLBACK(on_stop_clicked), app);
    gtk_menu_shell_append(GTK_MENU_SHELL(play_menu), stop_mi);

    GtkWidget *prev_mi = make_menu_item_with_icon("media-skip-backward", "Anterior");
    g_signal_connect(prev_mi, "activate", G_CALLBACK(on_prev_clicked), app);
    gtk_menu_shell_append(GTK_MENU_SHELL(play_menu), prev_mi);

    GtkWidget *next_mi = make_menu_item_with_icon("media-skip-forward", "Siguiente");
    g_signal_connect(next_mi, "activate", G_CALLBACK(on_next_clicked), app);
    gtk_menu_shell_append(GTK_MENU_SHELL(play_menu), next_mi);

    gtk_menu_shell_append(GTK_MENU_SHELL(menubar), play_item);

    /* Listas */
    GtkWidget *lists_item = gtk_menu_item_new_with_mnemonic("_Listas");
    GtkWidget *lists_menu = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(lists_item), lists_menu);

    GtkWidget *new_tab_mi = make_menu_item_with_icon("tab-new", "Nueva pestaña");
    g_signal_connect(new_tab_mi, "activate", G_CALLBACK(on_new_tab_clicked), app);
    gtk_menu_shell_append(GTK_MENU_SHELL(lists_menu), new_tab_mi);

    GtkWidget *rename_tab_mi = make_menu_item_with_icon("document-edit", "Renombrar pestaña actual");
    g_signal_connect(rename_tab_mi, "activate", G_CALLBACK(on_rename_current_tab_clicked), app);
    gtk_menu_shell_append(GTK_MENU_SHELL(lists_menu), rename_tab_mi);

    GtkWidget *close_tab_mi = make_menu_item_with_icon("window-close", "Cerrar pestaña actual");
    g_signal_connect(close_tab_mi, "activate", G_CALLBACK(on_close_tab_clicked), app);
    gtk_menu_shell_append(GTK_MENU_SHELL(lists_menu), close_tab_mi);

    gtk_menu_shell_append(GTK_MENU_SHELL(menubar), lists_item);

    /* Ver */
    GtkWidget *view_item = gtk_menu_item_new_with_mnemonic("_Ver");
    GtkWidget *view_menu = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(view_item), view_menu);

    GtkWidget *eq_mi = make_menu_item_with_icon("preferences-system", "Ecualizador de 10 bandas...");
    g_signal_connect(eq_mi, "activate", G_CALLBACK(on_eq_clicked), app);
    gtk_menu_shell_append(GTK_MENU_SHELL(view_menu), eq_mi);

    GtkWidget *theme_mi = make_menu_item_with_icon("weather-clear-night", "Alternar tema claro/oscuro");
    g_signal_connect(theme_mi, "activate", G_CALLBACK(on_theme_toggle_clicked), app);
    gtk_menu_shell_append(GTK_MENU_SHELL(view_menu), theme_mi);

    GtkWidget *karaoke_fs_mi = make_menu_item_with_icon("view-fullscreen", "Karaoke en pantalla completa");
    gtk_widget_add_accelerator(karaoke_fs_mi, "activate", accel, GDK_KEY_F12, 0, GTK_ACCEL_VISIBLE);
    g_signal_connect(karaoke_fs_mi, "activate", G_CALLBACK(on_toggle_lyrics_fs_activate), app);
    gtk_menu_shell_append(GTK_MENU_SHELL(view_menu), karaoke_fs_mi);

    GtkWidget *fs_mi = make_menu_item_with_icon("view-fullscreen", "Visualización en pantalla completa");
    gtk_widget_add_accelerator(fs_mi, "activate", accel, GDK_KEY_F11, 0, GTK_ACCEL_VISIBLE);
    g_signal_connect(fs_mi, "activate", G_CALLBACK(on_toggle_vis_fs_activate), app);
    gtk_menu_shell_append(GTK_MENU_SHELL(view_menu), fs_mi);

    gtk_menu_shell_append(GTK_MENU_SHELL(menubar), view_item);

    /* Ayuda */
    GtkWidget *help_item = gtk_menu_item_new_with_mnemonic("A_yuda");
    GtkWidget *help_menu = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(help_item), help_menu);

    GtkWidget *about_mi = make_menu_item_with_icon("help-about", "Acerca de");
    g_signal_connect(about_mi, "activate", G_CALLBACK(on_about_clicked), app);
    gtk_menu_shell_append(GTK_MENU_SHELL(help_menu), about_mi);

    gtk_menu_shell_append(GTK_MENU_SHELL(menubar), help_item);

    return menubar;
}

int main(int argc, char *argv[]) {
    gtk_init(&argc, &argv);
    gst_init(&argc, &argv);
    curl_global_init(CURL_GLOBAL_DEFAULT);

    AppData app = {0};
    app.tabs = g_ptr_array_new();
    app.lyric_lines = g_array_new(FALSE, FALSE, sizeof(LyricLine));
    app.karaoke_rows = g_ptr_array_new();
    app.karaoke_fs_rows = g_ptr_array_new();
    app.active_lyric_idx = -1;
    app.karaoke_mode = TRUE;
    app.eq_enabled = TRUE;
    app.preamp_db = 0.0;
    app.spatial_balance = 0.0;
    app.pitch_rate = 1.0;
    app.comp_enabled = FALSE;
    app.comp_threshold = 0.5;
    app.comp_ratio = 4.0;
    app.comp_attack = 20.0;
    app.comp_release = 250.0;

    gdk_rgba_parse(&app.active_track_bg, "#1a73e8");
    gdk_rgba_parse(&app.active_track_color, "#ffffff");
    app.playbin = gst_element_factory_make("playbin", "playbin");

    GstElement *eq_sink = build_eq_sink(&app);
    if (eq_sink) g_object_set(app.playbin, "audio-sink", eq_sink, NULL);

    GstBus *bus = gst_element_get_bus(app.playbin);
    gst_bus_add_watch(bus, on_gst_bus_message, &app);
    gst_object_unref(bus);

    app.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(app.window), APP_NAME " " APP_VERSION);
    gtk_window_set_default_size(GTK_WINDOW(app.window), 1160, 620);

    GdkPixbuf *app_icon = load_app_icon(256);
    if (app_icon) {
        gtk_window_set_icon(GTK_WINDOW(app.window), app_icon);
        gtk_window_set_default_icon(app_icon);
        g_object_unref(app_icon);
    }
    g_signal_connect(app.window, "destroy", G_CALLBACK(on_destroy), &app);
    g_signal_connect(app.window, "window-state-event", G_CALLBACK(on_window_state_event), &app);

    GtkAccelGroup *accel = gtk_accel_group_new();
    gtk_window_add_accel_group(GTK_WINDOW(app.window), accel);

    app.theme_provider = gtk_css_provider_new();
    if (gdk_screen_get_default()) {
        gtk_style_context_add_provider_for_screen(
            gdk_screen_get_default(), GTK_STYLE_PROVIDER(app.theme_provider),
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
        );
    }

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(app.window), vbox);

    /* 1. Menú estilo Geany */
    GtkWidget *menubar = build_menubar(&app, accel);
    gtk_box_pack_start(GTK_BOX(vbox), menubar, FALSE, FALSE, 0);

    /* 2. Barra compacta de reproducción y acceso rápido */
    GtkWidget *toolbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_widget_set_margin_start(toolbar, 6);
    gtk_widget_set_margin_end(toolbar, 6);
    gtk_widget_set_margin_top(toolbar, 4);
    gtk_widget_set_margin_bottom(toolbar, 4);

    GtkWidget *stop_btn = make_icon_button("media-playback-stop", "Stop");
    GtkWidget *prev_btn = make_icon_button("media-skip-backward", "Prev");
    app.play_pause_btn = make_icon_button("media-playback-start", "Play");
    GtkWidget *next_btn = make_icon_button("media-skip-forward", "Next");
    GtkWidget *open_pl_btn = make_icon_button("document-open", "Open Playlist");
    GtkWidget *save_pl_btn = make_icon_button("document-save-as", "Save Playlist");
    GtkWidget *eq_btn = make_icon_button("preferences-system", "EQ");
    app.theme_btn = make_icon_button("weather-clear-night", "Dark");

    app.volume_btn = gtk_volume_button_new();
    gtk_scale_button_set_value(GTK_SCALE_BUTTON(app.volume_btn), 1.0);

    GtkWidget *top_widgets[] = {
        stop_btn, prev_btn, app.play_pause_btn, next_btn,
        open_pl_btn, save_pl_btn, eq_btn, app.theme_btn
    };
    for (size_t i = 0; i < G_N_ELEMENTS(top_widgets); i++) {
        gtk_box_pack_start(GTK_BOX(toolbar), top_widgets[i], FALSE, FALSE, 0);
    }

    /* Barra de progreso verde interactiva */
    GtkWidget *progress_ebox = gtk_event_box_new();
    gtk_widget_set_hexpand(progress_ebox, TRUE);
    app.main_progress_bar = gtk_progress_bar_new();
    gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(app.main_progress_bar), TRUE);
    gtk_progress_bar_set_text(GTK_PROGRESS_BAR(app.main_progress_bar), "0%");
    gtk_style_context_add_class(gtk_widget_get_style_context(app.main_progress_bar), "neon-progress");
    gtk_container_add(GTK_CONTAINER(progress_ebox), app.main_progress_bar);

    gtk_widget_add_events(progress_ebox, GDK_BUTTON_PRESS_MASK);
    g_signal_connect(progress_ebox, "button-press-event",
                     G_CALLBACK(on_main_progress_button_press), &app);

    gtk_box_pack_start(GTK_BOX(toolbar), progress_ebox, TRUE, TRUE, 6);
    gtk_box_pack_start(GTK_BOX(toolbar), app.volume_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), toolbar, FALSE, FALSE, 0);

    g_signal_connect(stop_btn, "clicked", G_CALLBACK(on_stop_clicked), &app);
    g_signal_connect(prev_btn, "clicked", G_CALLBACK(on_prev_clicked), &app);
    g_signal_connect(app.play_pause_btn, "clicked", G_CALLBACK(on_play_pause_clicked), &app);
    g_signal_connect(next_btn, "clicked", G_CALLBACK(on_next_clicked), &app);
    g_signal_connect(open_pl_btn, "clicked", G_CALLBACK(on_open_playlist_clicked), &app);
    g_signal_connect(save_pl_btn, "clicked", G_CALLBACK(on_save_playlist_clicked), &app);
    g_signal_connect(eq_btn, "clicked", G_CALLBACK(on_eq_clicked), &app);
    g_signal_connect(app.theme_btn, "clicked", G_CALLBACK(on_theme_toggle_clicked), &app);
    g_signal_connect(app.volume_btn, "value-changed", G_CALLBACK(on_volume_changed), &app);

    /* Área principal dividida */
    GtkWidget *paned = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(vbox), paned, TRUE, TRUE, 0);

    app.notebook = gtk_notebook_new();
    gtk_notebook_set_scrollable(GTK_NOTEBOOK(app.notebook), TRUE);
    gtk_paned_pack1(GTK_PANED(paned), app.notebook, TRUE, FALSE);
    add_playlist_tab(&app, "Default");

    app.side_notebook = gtk_notebook_new();
    gtk_widget_set_size_request(app.side_notebook, 360, -1);
    gtk_paned_pack2(GTK_PANED(paned), app.side_notebook, FALSE, FALSE);

    /* 1. Pestaña Álbum */
    GtkWidget *album_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(album_box), 14);
    app.cover_image = gtk_image_new_from_icon_name("audio-x-generic", GTK_ICON_SIZE_DIALOG);
    app.cover_info_label = gtk_label_new("Sin pista activa");
    gtk_label_set_justify(GTK_LABEL(app.cover_info_label), GTK_JUSTIFY_CENTER);
    GtkWidget *fetch_cover_btn = make_icon_button("view-refresh", "Buscar carátula online");
    g_signal_connect(fetch_cover_btn, "clicked", G_CALLBACK(on_fetch_cover_clicked), &app);
    gtk_box_pack_start(GTK_BOX(album_box), app.cover_image, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(album_box), app.cover_info_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(album_box), fetch_cover_btn, FALSE, FALSE, 0);
    gtk_notebook_append_page(GTK_NOTEBOOK(app.side_notebook), album_box, gtk_label_new("Álbum"));

    /* 2. Pestaña Letras (Karaoke sincronizado + Editor + Fullscreen) */
    GtkWidget *lyrics_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(lyrics_box), 8);

    GtkWidget *karaoke_toolbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    app.karaoke_mode_btn = make_icon_button("document-edit", "Editor");
    GtkWidget *karaoke_fs_btn = make_icon_button("view-fullscreen", "Pantalla completa");
    g_signal_connect(app.karaoke_mode_btn, "clicked", G_CALLBACK(on_karaoke_mode_clicked), &app);
    g_signal_connect(karaoke_fs_btn, "clicked", G_CALLBACK(on_lyrics_fullscreen_clicked), &app);
    gtk_box_pack_start(GTK_BOX(karaoke_toolbar), app.karaoke_mode_btn, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(karaoke_toolbar), karaoke_fs_btn, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(lyrics_box), karaoke_toolbar, FALSE, FALSE, 0);

    app.karaoke_stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(app.karaoke_stack), GTK_STACK_TRANSITION_TYPE_CROSSFADE);

    GtkWidget *karaoke_stage = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(karaoke_stage), 8);
    gtk_style_context_add_class(gtk_widget_get_style_context(karaoke_stage), "karaoke-stage");

    app.karaoke_now_label = gtk_label_new("♪ Karaoke listo ♪");
    gtk_label_set_line_wrap(GTK_LABEL(app.karaoke_now_label), TRUE);
    gtk_label_set_justify(GTK_LABEL(app.karaoke_now_label), GTK_JUSTIFY_CENTER);
    PangoAttrList *k_now_attrs = pango_attr_list_new();
    pango_attr_list_insert(k_now_attrs, pango_attr_scale_new(1.35));
    gtk_label_set_attributes(GTK_LABEL(app.karaoke_now_label), k_now_attrs);
    pango_attr_list_unref(k_now_attrs);
    gtk_style_context_add_class(gtk_widget_get_style_context(app.karaoke_now_label), "karaoke-now");

    app.karaoke_next_label = gtk_label_new("");
    gtk_label_set_line_wrap(GTK_LABEL(app.karaoke_next_label), TRUE);
    gtk_label_set_justify(GTK_LABEL(app.karaoke_next_label), GTK_JUSTIFY_CENTER);
    gtk_style_context_add_class(gtk_widget_get_style_context(app.karaoke_next_label), "karaoke-next");

    app.karaoke_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(app.karaoke_scroll),
                                   GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    app.karaoke_list_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_container_add(GTK_CONTAINER(app.karaoke_scroll), app.karaoke_list_box);

    gtk_box_pack_start(GTK_BOX(karaoke_stage), app.karaoke_now_label, FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(karaoke_stage), app.karaoke_next_label, FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(karaoke_stage), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(karaoke_stage), app.karaoke_scroll, TRUE, TRUE, 0);

    GtkWidget *lyrics_scroll = gtk_scrolled_window_new(NULL, NULL);
    app.lyrics_view = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(app.lyrics_view), GTK_WRAP_WORD);
    gtk_container_add(GTK_CONTAINER(lyrics_scroll), app.lyrics_view);

    gtk_stack_add_named(GTK_STACK(app.karaoke_stack), karaoke_stage, "karaoke");
    gtk_stack_add_named(GTK_STACK(app.karaoke_stack), lyrics_scroll, "editor");
    gtk_stack_set_visible_child_name(GTK_STACK(app.karaoke_stack), "karaoke");

    GtkWidget *lyrics_btns = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *fetch_lyrics_btn = make_icon_button("edit-find", "Buscar letra");
    GtkWidget *save_lyrics_btn = make_icon_button("document-save", "Guardar letra (.lrc/.txt)");
    g_signal_connect(fetch_lyrics_btn, "clicked", G_CALLBACK(on_fetch_lyrics_clicked), &app);
    g_signal_connect(save_lyrics_btn, "clicked", G_CALLBACK(on_save_lyrics_clicked), &app);
    gtk_box_pack_start(GTK_BOX(lyrics_btns), fetch_lyrics_btn, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(lyrics_btns), save_lyrics_btn, TRUE, TRUE, 0);

    gtk_box_pack_start(GTK_BOX(lyrics_box), app.karaoke_stack, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(lyrics_box), lyrics_btns, FALSE, FALSE, 0);
    gtk_notebook_append_page(GTK_NOTEBOOK(app.side_notebook), lyrics_box, gtk_label_new("Letras"));

    /* 3. Pestaña Visualizaciones */
    GtkWidget *vis_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    app.vis_parent_box = vis_box;
    gtk_container_set_border_width(GTK_CONTAINER(vis_box), 8);
    GtkWidget *vis_top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    app.vis_mode_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "Espectro AIMP");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "Onda / Osciloscopio");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "Winamp Classic LED");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "Audacious Scope");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "GOM Player Ring");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "MilkDrop Warp");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "Sonique Starfield");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "CoR's Spec'n'Hopp 1.1");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "AIMP Ambience");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "Rabbit Hole");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "Plenoptic");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "Infinite Rabbit Hole");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "Alchemy");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "Greenshift");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "Mandelbrot Inference");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "Space Core Tunnel");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "Torus Space");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "Matrix Audio");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "Noiz2sa");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "PARSEC47");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "rRootage");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "Gunroar");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "Titanion");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.vis_mode_combo), "Torus Ultra");
    gtk_combo_box_set_active(GTK_COMBO_BOX(app.vis_mode_combo), 0);
    g_signal_connect(app.vis_mode_combo, "changed", G_CALLBACK(on_vis_mode_changed), &app);
    gtk_box_pack_start(GTK_BOX(vis_top), gtk_label_new("Modo:"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vis_top), app.vis_mode_combo, TRUE, TRUE, 0);

    app.vis_area = gtk_drawing_area_new();
    gtk_widget_add_events(app.vis_area, GDK_BUTTON_PRESS_MASK);
    g_signal_connect(app.vis_area, "draw", G_CALLBACK(on_vis_draw), &app);
    g_signal_connect(app.vis_area, "button-press-event", G_CALLBACK(on_vis_button_press), &app);
    gtk_box_pack_start(GTK_BOX(vis_box), vis_top, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vis_box), app.vis_area, TRUE, TRUE, 0);
    gtk_notebook_append_page(GTK_NOTEBOOK(app.side_notebook), vis_box, gtk_label_new("Visualizaciones"));

    /* Barra de estado */
    app.status_label = gtk_label_new("Stopped.");
    gtk_widget_set_halign(app.status_label, GTK_ALIGN_START);
    gtk_widget_set_margin_start(app.status_label, 6);
    gtk_widget_set_margin_bottom(app.status_label, 4);
    gtk_box_pack_start(GTK_BOX(vbox), app.status_label, FALSE, FALSE, 0);

    apply_theme(&app, FALSE);
    rebuild_karaoke_lists(&app);
    build_mini_player_window(&app);

    g_timeout_add(250, update_seek_bar, &app);
    g_timeout_add(45, update_visualizer, &app);

    gtk_widget_show_all(app.window);
    gtk_main();
    return 0;
}
