#include "app.h"

void editor_apply_highlight(AppState *state, const char *color) {
    GtkTextIter start, end;
    if (!gtk_text_buffer_get_selection_bounds(state->buffer, &start, &end)) {
        app_set_status(state, "Select a passage first, then choose a highlight.");
        return;
    }

    char *tag_name = g_strdup_printf("highlight-%s", color);
    GtkTextTagTable *table = gtk_text_buffer_get_tag_table(state->buffer);
    GtkTextTag *tag = gtk_text_tag_table_lookup(table, tag_name);
    if (!tag) {
        GdkRGBA rgba;
        gdk_rgba_parse(&rgba, color);
        tag = gtk_text_buffer_create_tag(state->buffer, tag_name,
                                         "background-rgba", &rgba,
                                         "foreground", "#242424", NULL);
    }
    gtk_text_buffer_apply_tag(state->buffer, tag, &start, &end);
    g_free(tag_name);
    app_set_status(state, "Highlight applied. Changes are autosaved.");
}
