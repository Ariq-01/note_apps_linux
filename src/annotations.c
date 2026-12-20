#include "app.h"

void annotation_free(gpointer data) {
    Annotation *a = data;
    if (!a) return;
    g_free(a->body);
    g_free(a->color);
    g_free(a);
}

void annotations_add(AppState *state, const char *body) {
    GtkTextIter start, end;
    if (!gtk_text_buffer_get_selection_bounds(state->buffer, &start, &end)) {
        app_set_status(state, "Select a passage before adding a callout.");
        return;
    }

    Annotation *a = g_new0(Annotation, 1);
    a->start_offset = gtk_text_iter_get_offset(&start);
    a->end_offset = gtk_text_iter_get_offset(&end);
    a->body = g_strdup((body && *body) ? body : "Add your annotation here.");
    a->color = g_strdup("#242424");
    g_ptr_array_add(state->annotations, a);
    annotations_refresh(state);
    database_save_note(state);
    gtk_widget_queue_draw(state->connector_area);
    app_set_status(state, "Callout added and saved.");
}

static void delete_annotation(GtkButton *button, gpointer user_data) {
    (void)button;
    gpointer *pair = user_data;
    AppState *state = pair[0];
    guint index = GPOINTER_TO_UINT(pair[1]);
    if (index < state->annotations->len) {
        g_ptr_array_remove_index(state->annotations, index);
        annotations_refresh(state);
        database_save_note(state);
        gtk_widget_queue_draw(state->connector_area);
        app_set_status(state, "Annotation removed.");
    }
    g_free(pair);
}

void annotations_refresh(AppState *state) {
    GtkWidget *child;
    while ((child = gtk_widget_get_first_child(state->annotation_list)) != NULL)
        gtk_box_remove(GTK_BOX(state->annotation_list), child);

    for (guint i = 0; i < state->annotations->len; i++) {
        Annotation *a = g_ptr_array_index(state->annotations, i);
        GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
        gtk_widget_add_css_class(card, "callout-card");
        GtkWidget *label = gtk_label_new(a->body);
        gtk_label_set_wrap(GTK_LABEL(label), TRUE);
        gtk_label_set_xalign(GTK_LABEL(label), 0.0f);
        gtk_box_append(GTK_BOX(card), label);

        char *range = g_strdup_printf("Text range: %d–%d",
                                      a->start_offset, a->end_offset);
        GtkWidget *meta = gtk_label_new(range);
        gtk_widget_add_css_class(meta, "dim-label");
        gtk_label_set_xalign(GTK_LABEL(meta), 0.0f);
        gtk_box_append(GTK_BOX(card), meta);
        g_free(range);

        GtkWidget *remove = gtk_button_new_with_label("Remove callout");
        gpointer *pair = g_new(gpointer, 2);
        pair[0] = state;
        pair[1] = GUINT_TO_POINTER(i);
        g_signal_connect(remove, "clicked", G_CALLBACK(delete_annotation), pair);
        gtk_box_append(GTK_BOX(card), remove);
        gtk_box_append(GTK_BOX(state->annotation_list), card);
    }
}
