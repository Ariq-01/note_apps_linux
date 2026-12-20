#include "app.h"
#include <cairo-pdf.h>
#include <pango/pangocairo.h>

static void pdf_chooser_response(GtkNativeDialog *dialog, int response,
                                gpointer user_data) {
    AppState *state = user_data;
    if (response == GTK_RESPONSE_ACCEPT) {
        GFile *file = gtk_file_chooser_get_file(GTK_FILE_CHOOSER(dialog));
        char *path = file ? g_file_get_path(file) : NULL;

        if (path) {
            cairo_surface_t *surface = cairo_pdf_surface_create(path, 595.0, 842.0);
            cairo_t *cr = cairo_create(surface);
            PangoLayout *layout = pango_cairo_create_layout(cr);
            PangoFontDescription *font = pango_font_description_from_string("Serif 11");
            PangoFontDescription *heading = pango_font_description_from_string("Serif Bold 19");

            cairo_set_source_rgb(cr, 1, 1, 1);
            cairo_paint(cr);
            pango_layout_set_width(layout, 495 * PANGO_SCALE);
            pango_layout_set_wrap(layout, PANGO_WRAP_WORD_CHAR);

            cairo_set_source_rgb(cr, 0.12, 0.12, 0.12);
            pango_layout_set_font_description(layout, heading);
            pango_layout_set_text(layout,
                state->current_title ? state->current_title : "Untitled Note", -1);
            cairo_move_to(cr, 50, 48);
            pango_cairo_show_layout(cr, layout);

            GtkTextIter start, end;
            gtk_text_buffer_get_bounds(state->buffer, &start, &end);
            char *content = gtk_text_buffer_get_text(state->buffer, &start, &end, TRUE);

            pango_layout_set_font_description(layout, font);
            pango_layout_set_text(layout, content, -1);
            int body_height = 0;
            pango_layout_get_pixel_size(layout, NULL, &body_height);
            cairo_move_to(cr, 50, 95);
            pango_cairo_show_layout(cr, layout);

            int y = 115 + body_height;
            for (guint i = 0; i < state->annotations->len; i++) {
                Annotation *a = g_ptr_array_index(state->annotations, i);
                pango_layout_set_text(layout, a->body ? a->body : "", -1);
                int callout_height = 0;
                pango_layout_get_pixel_size(layout, NULL, &callout_height);

                if (y + callout_height + 28 > 800) {
                    cairo_show_page(cr);
                    cairo_set_source_rgb(cr, 1, 1, 1);
                    cairo_paint(cr);
                    y = 55;
                }

                cairo_set_source_rgb(cr, 0.14, 0.14, 0.14);
                cairo_rectangle(cr, 50, y, 495, 1);
                cairo_fill(cr);
                cairo_set_source_rgb(cr, 0.14, 0.14, 0.14);
                cairo_move_to(cr, 58, y + 9);
                pango_cairo_show_layout(cr, layout);
                y += callout_height + 28;
            }

            g_free(content);
            pango_font_description_free(font);
            pango_font_description_free(heading);
            g_object_unref(layout);
            cairo_destroy(cr);
            cairo_surface_finish(surface);
            cairo_surface_destroy(surface);
            g_free(path);
            app_set_status(state, "PDF exported.");
        }
        if (file) g_object_unref(file);
    }
    g_object_unref(dialog);
}

void export_pdf(AppState *state) {
    GtkFileChooserNative *chooser = gtk_file_chooser_native_new(
        "Export document as PDF", GTK_WINDOW(state->window),
        GTK_FILE_CHOOSER_ACTION_SAVE, "Export", "Cancel");
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(chooser), "annotate-notes.pdf");
    g_signal_connect(chooser, "response", G_CALLBACK(pdf_chooser_response), state);
    gtk_native_dialog_show(GTK_NATIVE_DIALOG(chooser));
}
