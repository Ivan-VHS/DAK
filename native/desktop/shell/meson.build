project('duckos-shell', 'c',
  version: '0.1.0',
  default_options: ['c_std=c11', 'warning_level=2'])

wayland_client = dependency('wayland-client')
wayland_egl = dependency('wayland-egl')
egl = dependency('egl')
gles = dependency('glesv2')
wayland_protocols = dependency('wayland-protocols')
wayland_scanner = find_program('wayland-scanner')

protocol_dir = wayland_protocols.get_variable(pkgconfig: 'pkgdatadir')
xdg_shell_xml = join_paths(protocol_dir, 'stable', 'xdg-shell', 'xdg-shell.xml')

xdg_shell_header = custom_target('xdg-shell-client-header',
  input: xdg_shell_xml,
  output: 'xdg-shell-client-protocol.h',
  command: [wayland_scanner, 'client-header', '@INPUT@', '@OUTPUT@'])

xdg_shell_code = custom_target('xdg-shell-client-code',
  input: xdg_shell_xml,
  output: 'xdg-shell-protocol.c',
  command: [wayland_scanner, 'private-code', '@INPUT@', '@OUTPUT@'])

shell_layout = static_library('dak-shell-layout', 'shell_layout.c')
mora_theme_include = include_directories('../../../foundation')
shell_layout_dep = declare_dependency(
  link_with: shell_layout,
  include_directories: include_directories('.'))

executable('duckos-shell',
  ['main.c', '../../../foundation/mora_visual_profile.c', xdg_shell_header, xdg_shell_code],
  dependencies: [wayland_client, wayland_egl, egl, gles, shell_layout_dep],
  include_directories: mora_theme_include,
  install: true,
  install_dir: get_option('bindir'))

shell_layout_tests = executable('shell-layout-tests',
  'test_shell_layout.c',
  dependencies: [shell_layout_dep])
test('native shell layout contract', shell_layout_tests)
