#include "app.h"
#include <glib/gstdio.h>

static char *database_path(void) {
    char *dir = g_build_filename(g_get_user_data_dir(), "annotate-notes", NULL);
    g_mkdir_with_parents(dir, 0700);
    char *path = g_build_filename(dir, "notes.sqlite3", NULL);
    g_free(dir);
    return path;
}

gboolean database_open(AppState *state, GError **error) {
    char *path = database_path();
    int rc = sqlite3_open(path, &state->db);
    g_free(path);
    if (rc != SQLITE_OK) {
        g_set_error(error, g_quark_from_static_string("annotate-db"), rc,
                    "Cannot open database: %s", sqlite3_errmsg(state->db));
        return FALSE;
    }

    const char *schema =
        "PRAGMA foreign_keys=ON;"
        "CREATE TABLE IF NOT EXISTS notes("
        " id INTEGER PRIMARY KEY CHECK(id=1),"
        " title TEXT NOT NULL DEFAULT 'Untitled Note',"
        " content TEXT NOT NULL DEFAULT '',"
        " updated_at TEXT DEFAULT CURRENT_TIMESTAMP);"
        "INSERT OR IGNORE INTO notes(id,title,content) "
        "VALUES(1,'Untitled Note','');"
        "CREATE TABLE IF NOT EXISTS annotations("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " note_id INTEGER NOT NULL DEFAULT 1,"
        " start_offset INTEGER NOT NULL,"
        " end_offset INTEGER NOT NULL,"
        " body TEXT NOT NULL,"
        " color TEXT NOT NULL DEFAULT '#242424',"
        " FOREIGN KEY(note_id) REFERENCES notes(id) ON DELETE CASCADE);";
    char *message = NULL;
    rc = sqlite3_exec(state->db, schema, NULL, NULL, &message);
    if (rc != SQLITE_OK) {
        g_set_error(error, g_quark_from_static_string("annotate-db"), rc,
                    "Database schema error: %s", message ? message : "unknown");
        sqlite3_free(message);
        return FALSE;
    }
    return TRUE;
}

void database_save_note(AppState *state) {
    if (!state->db || !state->buffer) return;
    GtkTextIter start, end;
    gtk_text_buffer_get_bounds(state->buffer, &start, &end);
    char *content = gtk_text_buffer_get_text(state->buffer, &start, &end, TRUE);
    const char *title = state->current_title ? state->current_title : "Untitled Note";
    sqlite3_stmt *stmt = NULL;
    const char *sql = "UPDATE notes SET title=?1, content=?2, "
                      "updated_at=CURRENT_TIMESTAMP WHERE id=1";
    if (sqlite3_prepare_v2(state->db, sql, -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, title, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, content, -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
    g_free(content);

    sqlite3_exec(state->db, "DELETE FROM annotations WHERE note_id=1",
                 NULL, NULL, NULL);
    for (guint i = 0; state->annotations && i < state->annotations->len; i++) {
        Annotation *a = g_ptr_array_index(state->annotations, i);
        const char *insert = "INSERT INTO annotations"
            "(note_id,start_offset,end_offset,body,color) VALUES(1,?,?,?,?)";
        if (sqlite3_prepare_v2(state->db, insert, -1, &stmt, NULL) == SQLITE_OK) {
            sqlite3_bind_int(stmt, 1, a->start_offset);
            sqlite3_bind_int(stmt, 2, a->end_offset);
            sqlite3_bind_text(stmt, 3, a->body, -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 4, a->color, -1, SQLITE_TRANSIENT);
            sqlite3_step(stmt);
        }
        sqlite3_finalize(stmt);
    }
}

void database_load_annotations(AppState *state) {
    if (!state->db) return;
    if (state->annotations) g_ptr_array_set_size(state->annotations, 0);
    sqlite3_stmt *stmt = NULL;
    const char *sql = "SELECT id,start_offset,end_offset,body,color "
                      "FROM annotations WHERE note_id=1 ORDER BY id";
    if (sqlite3_prepare_v2(state->db, sql, -1, &stmt, NULL) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            Annotation *a = g_new0(Annotation, 1);
            a->id = sqlite3_column_int(stmt, 0);
            a->start_offset = sqlite3_column_int(stmt, 1);
            a->end_offset = sqlite3_column_int(stmt, 2);
            a->body = g_strdup((const char *)sqlite3_column_text(stmt, 3));
            a->color = g_strdup((const char *)sqlite3_column_text(stmt, 4));
            g_ptr_array_add(state->annotations, a);
        }
    }
    sqlite3_finalize(stmt);
}

void database_close(AppState *state) {
    if (state->db) {
        database_save_note(state);
        sqlite3_close(state->db);
        state->db = NULL;
    }
}
