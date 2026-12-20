#include "app.h"
#include <glib/gstdio.h>

static gboolean autosave_cb(gpointer data) {
    AppState *state = data;
    database_save_note(state);
    state->autosave_source = 0;
    gtk_label_set_text(GTK_LABEL(state->status_label), "All changes saved");
    return G_SOURCE_REMOVE;
}

static void schedule_autosave(AppState *state) {
    if (state->autosave_source) g_source_remove(state->autosave_source);
    state->autosave_source = g_timeout_add(700, autosave_cb, state);
    gtk_label_set_text(GTK_LABEL(state->status_label), "Saving…");
}

static void on_text_changed(GtkTextBuffer *buffer, gpointer data) {
    (void)buffer;
    schedule_autosave(data);
    gtk_widget_queue_draw(((AppState *)data)->connector_area);
}

static void on_title_changed(GtkEditable *editable, gpointer data) {
    AppState *state = data;
    g_free(state->current_title);
    state->current_title = g_strdup(gtk_editable_get_text(editable));
    schedule_autosave(state);
}

static void on_selection_changed(GObject *object, GParamSpec *pspec, gpointer data) {
    (void)object; (void)pspec;
    AppState *state = data;
    GtkTextIter start, end;
    state->has_selection = gtk_text_buffer_get_selection_bounds(state->buffer, &start, &end);
    if (state->has_selection) {
        state->selected_start = gtk_text_iter_get_offset(&start);
        state->selected_end = gtk_text_iter_get_offset(&end);
        gtk_label_set_text(GTK_LABEL(state->status_label), "Text selected · choose Highlight or Add callout");
    }
}

static void on_highlight_yellow(GtkButton *button, gpointer data) {
    (void)button; editor_apply_highlight(data, "#fff1a8");
}
static void on_highlight_orange(GtkButton *button, gpointer data) {
    (void)button; editor_apply_highlight(data, "#ffd6ad");
}
static void on_highlight_green(GtkButton *button, gpointer data) {
    (void)button; editor_apply_highlight(data, "#ccebd5");
}
static void on_add_callout(GtkButton *button, gpointer data) {
    (void)button;
    AppState *state = data;
    const char *body = gtk_editable_get_text(GTK_EDITABLE(state->callout_entry));
    annotations_add(state, body);
    gtk_editable_set_text(GTK_EDITABLE(state->callout_entry), "");
}
static void on_export(GtkButton *button, gpointer data) {
    (void)button; export_pdf(data);
}
static void on_save(GtkButton *button, gpointer data) {
    (void)button;
    AppState *state = data;
    database_save_note(state);
    app_set_status(state, "Document saved.");
}
static void on_new_note(GtkButton *button, gpointer data) {
    (void)button;
    AppState *state = data;
    gtk_text_buffer_set_text(state->buffer, "", -1);
    g_ptr_array_set_size(state->annotations, 0);
    gtk_editable_set_text(GTK_EDITABLE(state->title_entry), "Untitled Note");
    annotations_refresh(state);
    database_save_note(state);
    app_set_status(state, "New note created.");
}

static void draw_connectors(GtkDrawingArea *area, cairo_t *cr,
                            int width, int height, gpointer data) {
    (void)area; (void)width; (void)height;
    AppState *state = data;
    if (!state->text_view || !state->annotations) return;

    GtkTextIter iter;
    for (guint i = 0; i < state->annotations->len; i++) {
        Annotation *a = g_ptr_array_index(state->annotations, i);
        gtk_text_buffer_get_iter_at_offset(state->buffer, &iter, a->start_offset);
        GdkRectangle rect;
        gtk_text_view_get_iter_location(GTK_TEXT_VIEW(state->text_view), &iter, &rect);
        int wx = 0, wy = 0;
        gtk_text_view_buffer_to_window_coords(GTK_TEXT_VIEW(state->text_view),
            GTK_TEXT_WINDOW_WIDGET, rect.x, rect.y, &wx, &wy);

        cairo_set_source_rgb(cr, 0.72, 0.40, 0.18);
        cairo_set_line_width(cr, 1.5);
        cairo_move_to(cr, wx + rect.width, wy + rect.height / 2.0);
        cairo_line_to(cr, width - 18, wy + rect.height / 2.0);
        cairo_line_to(cr, width - 18, 28 + (i * 64));
        cairo_stroke(cr);
        cairo_arc(cr, wx + rect.width, wy + rect.height / 2.0, 3, 0, 6.283);
        cairo_fill(cr);
    }
}

void app_set_status(AppState *state, const char *message) {
    if (state->status_label) gtk_label_set_text(GTK_LABEL(state->status_label), message);
}

static void load_note(AppState *state) {
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(state->db, "SELECT title,content FROM notes WHERE id=1",
                           -1, &stmt, NULL) == SQLITE_OK &&
        sqlite3_step(stmt) == SQLITE_ROW) {
        const char *title = (const char *)sqlite3_column_text(stmt, 0);
        const char *content = (const char *)sqlite3_column_text(stmt, 1);
        g_free(state->current_title);
        state->current_title = g_strdup(title ? title : "Untitled Note");
        gtk_editable_set_text(GTK_EDITABLE(state->title_entry), state->current_title);
        gtk_text_buffer_set_text(state->buffer, content ? content : "", -1);
    }
    sqlite3_finalize(stmt);
    database_load_annotations(state);
    annotations_refresh(state);
}

static void load_css(void) {
    const char *css =
        "window { background: #f3f1ec; color: #25231f; }"
        ".editor-paper { background: #fffefa; color: #26231f; }"
        ".editor-paper text { background: #fffefa; color: #26231f; }"
        ".toolbar { background: #e9e5dc; padding: 8px; }"
        ".callout-card { background: #262522; color: #fffefa; padding: 12px; border-radius: 7px; }"
        ".callout-card label { color: #fffefa; }"
        ".dim-label { color: #bcb8ae; font-size: 10px; }"
        ".eyebrow { color: #8b6a42; font-size: 10px; letter-spacing: 1px; }"
        "entry { border-radius: 5px; }"
        "button { border-radius: 5px; }";
    GtkCssProvider *provider = gtk_css_provider_new();
    gtk_css_provider_load_from_data(provider, css, -1);
    gtk_style_context_add_provider_for_display(gdk_display_get_default(),
        GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(provider);
}

void app_activate(GtkApplication *application, gpointer user_data) {
    (void)user_data;
    AppState *state = g_new0(AppState, 1);
    state->application = application;
    state->annotations = g_ptr_array_new_with_free_func(annotation_free);

    GError *error = NULL;
    if (!database_open(state, &error)) {
        g_warning("%s", error->message);
        g_clear_error(&error);
        g_free(state);
        return;
    }

    load_css();
    state->window = gtk_application_window_new(application);
    gtk_window_set_title(GTK_WINDOW(state->window), "Annotate Notes");
    gtk_window_set_default_size(GTK_WINDOW(state->window), 1180, 780);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_window_set_child(GTK_WINDOW(state->window), root);

    GtkWidget *header = gtk_header_bar_new();
    gtk_header_bar_set_show_title_buttons(GTK_HEADER_BAR(header), TRUE);
    GtkWidget *brand = gtk_label_new("ANNOTATE NOTES");
    gtk_widget_add_css_class(brand, "eyebrow");
    gtk_header_bar_set_title_widget(GTK_HEADER_BAR(header), brand);
    gtk_box_append(GTK_BOX(root), header);

    GtkWidget *toolbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 7);
    gtk_widget_add_css_class(toolbar, "toolbar");
    gtk_box_append(GTK_BOX(root), toolbar);

    GtkWidget *new_btn = gtk_button_new_with_label("New");
    GtkWidget *save_btn = gtk_button_new_with_label("Save");
    GtkWidget *yellow_btn = gtk_button_new_with_label("Highlight · Yellow");
    GtkWidget *orange_btn = gtk_button_new_with_label("Orange");
    GtkWidget *green_btn = gtk_button_new_with_label("Green");
    GtkWidget *pdf_btn = gtk_button_new_with_label("Export PDF");
    gtk_box_append(GTK_BOX(toolbar), new_btn);
    gtk_box_append(GTK_BOX(toolbar), save_btn);
    gtk_box_append(GTK_BOX(toolbar), yellow_btn);
    gtk_box_append(GTK_BOX(toolbar), orange_btn);
    gtk_box_append(GTK_BOX(toolbar), green_btn);
    gtk_box_append(GTK_BOX(toolbar), pdf_btn);

    GtkWidget *body = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_vexpand(body, TRUE);
    gtk_box_append(GTK_BOX(root), body);

    GtkWidget *left = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_size_request(left, 190, -1);
    gtk_widget_set_margin_top(left, 18);
    gtk_widget_set_margin_start(left, 16);
    GtkWidget *left_title = gtk_label_new("NOTEBOOK");
    gtk_widget_add_css_class(left_title, "eyebrow");
    gtk_label_set_xalign(GTK_LABEL(left_title), 0);
    gtk_box_append(GTK_BOX(left), left_title);
    GtkWidget *new_note_btn = gtk_button_new_with_label("+ New document");
    gtk_box_append(GTK_BOX(left), new_note_btn);
    GtkWidget *left_hint = gtk_label_new("Local workspace\nYour notes are stored on this device.");
    gtk_label_set_wrap(GTK_LABEL(left_hint), TRUE);
    gtk_label_set_xalign(GTK_LABEL(left_hint), 0);
    gtk_box_append(GTK_BOX(left), left_hint);
    gtk_paned_set_start_child(GTK_PANED(body), left);

    GtkWidget *center = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_top(center, 18);
    gtk_widget_set_margin_bottom(center, 18);
    gtk_widget_set_margin_start(center, 18);
    gtk_widget_set_margin_end(center, 18);
    state->title_entry = gtk_entry_new();
    gtk_editable_set_text(GTK_EDITABLE(state->title_entry), "Untitled Note");
    gtk_entry_set_placeholder_text(GTK_ENTRY(state->title_entry), "Document title");
    gtk_box_append(GTK_BOX(center), state->title_entry);

    GtkWidget *overlay = gtk_overlay_new();
    GtkWidget *scroll = gtk_scrolled_window_new();
    gtk_widget_set_hexpand(scroll, TRUE);
    gtk_widget_set_vexpand(scroll, TRUE);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    state->text_view = gtk_text_view_new();
    state->buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(state->text_view));
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(state->text_view), GTK_WRAP_WORD_CHAR);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(state->text_view), 42);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(state->text_view), 42);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(state->text_view), 36);
    gtk_text_view_set_bottom_margin(GTK_TEXT_VIEW(state->text_view), 50);
    gtk_widget_add_css_class(state->text_view, "editor-paper");
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(state->text_view), FALSE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), state->text_view);
    gtk_overlay_set_child(GTK_OVERLAY(overlay), scroll);

    state->connector_area = gtk_drawing_area_new();
    gtk_widget_set_hexpand(state->connector_area, TRUE);
    gtk_widget_set_vexpand(state->connector_area, TRUE);
    gtk_widget_set_can_target(state->connector_area, FALSE);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(state->connector_area),
                                   draw_connectors, state, NULL);
    gtk_overlay_add_overlay(GTK_OVERLAY(overlay), state->connector_area);
    gtk_box_append(GTK_BOX(center), overlay);
    gtk_paned_set_resize_start_child(GTK_PANED(body), FALSE);
    gtk_paned_set_position(GTK_PANED(body), 205);
    gtk_paned_set_end_child(GTK_PANED(body), center);

    GtkWidget *right = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_size_request(right, 250, -1);
    gtk_widget_set_margin_top(right, 18);
    gtk_widget_set_margin_end(right, 16);
    GtkWidget *right_title = gtk_label_new("ANNOTATIONS");
    gtk_widget_add_css_class(right_title, "eyebrow");
    gtk_label_set_xalign(GTK_LABEL(right_title), 0);
    gtk_box_append(GTK_BOX(right), right_title);
    state->callout_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(state->callout_entry), "Write a callout…");
    gtk_box_append(GTK_BOX(right), state->callout_entry);
    GtkWidget *add_callout_btn = gtk_button_new_with_label("+ Add callout to selection");
    gtk_box_append(GTK_BOX(right), add_callout_btn);
    GtkWidget *list_scroll = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(list_scroll, TRUE);
    state->annotation_list = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(list_scroll), state->annotation_list);
    gtk_box_append(GTK_BOX(right), list_scroll);
    gtk_paned_set_end_child(GTK_PANED(body), right);

    state->status_label = gtk_label_new("Ready · Select text to annotate");
    gtk_label_set_xalign(GTK_LABEL(state->status_label), 0);
    gtk_widget_set_margin_start(state->status_label, 16);
    gtk_widget_set_margin_top(state->status_label, 7);
    gtk_widget_set_margin_bottom(state->status_label, 7);
    gtk_box_append(GTK_BOX(root), state->status_label);

    g_signal_connect(state->buffer, "changed", G_CALLBACK(on_text_changed), state);
    g_signal_connect(state->buffer, "notify::has-selection",
                     G_CALLBACK(on_selection_changed), state);
    g_signal_connect(state->title_entry, "changed", G_CALLBACK(on_title_changed), state);
    g_signal_connect(new_btn, "clicked", G_CALLBACK(on_new_note), state);
    g_signal_connect(new_note_btn, "clicked", G_CALLBACK(on_new_note), state);
    g_signal_connect(save_btn, "clicked", G_CALLBACK(on_save), state);
    g_signal_connect(yellow_btn, "clicked", G_CALLBACK(on_highlight_yellow), state);
    g_signal_connect(orange_btn, "clicked", G_CALLBACK(on_highlight_orange), state);
    g_signal_connect(green_btn, "clicked", G_CALLBACK(on_highlight_green), state);
    g_signal_connect(add_callout_btn, "clicked", G_CALLBACK(on_add_callout), state);
    g_signal_connect(pdf_btn, "clicked", G_CALLBACK(on_export), state);

    load_note(state);
    gtk_window_present(GTK_WINDOW(state->window));
}
