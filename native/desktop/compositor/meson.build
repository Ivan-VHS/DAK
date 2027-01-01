project('dak-compositor', 'c',
  version: '0.2.0',
  default_options: ['c_std=c11', 'warning_level=2'])

wayland_server = dependency('wayland-server')
wayland_protocols = dependency('wayland-protocols', version: '>=1.41')
wlroots = dependency('wlroots-0.19', version: '>=0.19.2')
threads = dependency('threads')
wayland_scanner = find_program('wayland-scanner')
cc = meson.get_compiler('c')
math_lib = cc.find_library('m', required: false)

xdg_shell_protocol_h = custom_target(
  'xdg-shell-protocol-header',
  input: wayland_protocols.get_variable(pkgconfig: 'pkgdatadir') / 'stable/xdg-shell/xdg-shell.xml',
  output: 'xdg-shell-protocol.h',
  command: [wayland_scanner, 'server-header', '@INPUT@', '@OUTPUT@'])

dak_include_dir = include_directories('../../../include')

executable('dak-compositor',
  ['main.c', '../cursor_provider.c', xdg_shell_protocol_h],
  include_directories: dak_include_dir,
  dependencies: [wayland_server, wayland_protocols, wlroots, threads],
  c_args: ['-DWLR_USE_UNSTABLE'],
  install: true,
  install_dir: get_option('bindir'))

# The model is independently testable without a Wayland device or compositor.
mora_ai_tests = executable('mora-ai-core-tests',
  ['mora_ai.c', 'mora_ai_tests.c'],
  dependencies: [math_lib])
test('mora-ai-core', mora_ai_tests)
