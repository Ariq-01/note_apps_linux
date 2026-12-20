# Annotate Notes

Native Linux desktop notes application written in C with GTK4, SQLite, Cairo and Pango.

## Features in this starter release

- Editorial-style GTK4 desktop interface.
- Text editor based on `GtkTextView` / `GtkTextBuffer`.
- Yellow, orange and green text highlighting.
- Callouts attached to selected text ranges.
- Visual connector lines from the selected text region toward the annotation area.
- SQLite persistence in `$XDG_DATA_HOME/annotate-notes/notes.sqlite3`.
- Debounced autosave and manual save.
- PDF export using Cairo PDF surfaces and Pango text layout.
- Meson/Ninja build.
- GitHub Actions Linux build.
- Debian packaging metadata.

## Dependencies (Debian / Ubuntu)

```bash
sudo apt update
sudo apt install -y build-essential gcc pkg-config meson ninja-build \
  libgtk-4-dev libsqlite3-dev libcairo2-dev libpango1.0-dev
```

## Build and run

```bash
meson setup build --buildtype=release
meson compile -C build
./build/annotate-notes
```

## Use

1. Type or paste text into the document.
2. Select a passage.
3. Choose a highlight color, or enter a note in the right-hand callout field.
4. Press **Add callout to selection**.
5. Press **Save** or wait for autosave.
6. Press **Export PDF** to write a PDF file.

The app stores one working document in its local SQLite database in this starter release.
The schema is designed so multiple notes can be introduced in a later iteration.

## Build a Debian package

Install packaging tools and dependencies:

```bash
sudo apt install -y devscripts debhelper dh-meson
dpkg-buildpackage -us -uc -b
```

The `.deb` package is created in the parent directory.

## GitHub Actions

Push the project to GitHub. The workflow at `.github/workflows/build.yml` builds
on pushes and pull requests to `main`. Download the executable from the Actions
run's Artifacts section.

## Architecture notes

- GTK4 event loop and callbacks handle input.
- `GtkTextBuffer` stores text and text tags provide in-editor highlights.
- The annotation engine records selected text offsets and callout content.
- Cairo draws connector strokes over the editor view.
- SQLite stores the note and its annotations.
- Cairo PDF + Pango exports the document and annotation text.

## Current limitations / next engineering tasks

This is a compile-oriented MVP foundation, not a production-ready word processor.
Callout text is managed in the annotation sidebar; connector lines are a visual
association cue and their layout is approximate. Highlight tags are currently
displayed in the editor but are not serialized independently in the database.
The initial database model stores one working note. PDF export lays out the body
and callouts in a readable linear document rather than reproducing exact on-screen
page geometry. Next steps should add persistent highlight ranges, stable text
anchors, multiple-note CRUD, pagination, keyboard shortcuts, and integration tests.

## License

MIT. See `LICENSE`.
# note_apps_linux
# note_apps_linux
# note_apps_linux
# note_apps_linux
# note_apps_linux
