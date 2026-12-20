#pragma once
#include <gtk/gtk.h>
#include <sqlite3.h>

typedef struct {
    int id;
    int start_offset;
    int end_offset;
    char *body;
    char *color;
} Annotation;

typedef struct {
    GtkApplication *application;
    GtkWidget *window;
    GtkWidget *text_view;
    GtkTextBuffer *buffer;
    GtkWidget *annotation_list;
    GtkWidget *status_label;
    GtkWidget *title_entry;
    GtkWidget *connector_area;
    GtkWidget *callout_entry;
    sqlite3 *db;
    GPtrArray *annotations;
    int selected_start;
    int selected_end;
    gboolean has_selection;
    guint autosave_source;
    char *current_title;
} AppState;

void app_activate(GtkApplication *application, gpointer user_data);
gboolean database_open(AppState *state, GError **error);
void database_close(AppState *state);
void database_save_note(AppState *state);
void database_load_annotations(AppState *state);
void editor_apply_highlight(AppState *state, const char *color);
void annotations_add(AppState *state, const char *body);
void annotation_free(gpointer data);
void annotations_refresh(AppState *state);
void export_pdf(AppState *state);
void app_set_status(AppState *state, const char *message);
