project(
  'annotate-notes',
  'c',
  version: '1.0.0',
  default_options: ['c_std=c11', 'warning_level=2', 'optimization=2']
)

gtk = dependency('gtk4', version: '>=4.8')
sqlite = dependency('sqlite3')
cairo = dependency('cairo')
pangocairo = dependency('pangocairo')

sources = files(
  'src/main.c',
  'src/app.c',
  'src/database.c',
  'src/editor.c',
  'src/annotations.c',
  'src/export_pdf.c',
)

executable(
  'annotate-notes',
  sources,
  include_directories: include_directories('src'),
  dependencies: [gtk, sqlite, cairo, pangocairo],
  install: true,
)

install_data('data/annotate-notes.desktop',
  install_dir: get_option('datadir') / 'applications')
install_data('data/annotate-notes.svg',
  install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps')
