project('asm-txa', 'c',
  version : '0.1.0',
  license : 'GPL-3.0-or-later',
  default_options : [
    'c_std=c11',
    'warning_level=2',
  ])

inc = include_directories('src')

conf = configuration_data()
conf.set_quoted('ASM_TXA_VERSION', meson.project_version())

configure_file(
  input  : 'src/version.h.in',
  output : 'version.h',
  configuration : conf)

version_inc = include_directories('.')

# Library sources (everything except main.c)
lib_sources = [
  'src/error.c',
  'src/lexer.c',
  'src/parser.c',
  'src/symbol.c',
  'src/codegen.c',
  'src/output.c',
  'src/isa/isa.c',
  'src/isa/txa16_1.c',
]

asm_lib = static_library('asm-txa-core', lib_sources,
  include_directories : inc)

executable('asm-txa', ['src/main.c'],
  link_with : asm_lib,
  include_directories : [inc, version_inc],
  install : true)

# Shell completions
datadir = get_option('datadir')

install_data('completions/asm-txa.bash',
  rename : 'asm-txa',
  install_dir : join_paths(datadir, 'bash-completion', 'completions'))

install_data('completions/_asm-txa',
  install_dir : join_paths(datadir, 'zsh', 'site-functions'))

install_data('completions/asm-txa.fish',
  install_dir : join_paths(datadir, 'fish', 'vendor_completions.d'))

# Tests
testlib_src = ['tests/testlib.c']

foreach t : ['test_encode', 'test_pseudo', 'test_directives', 'test_errors']
  exe = executable(t,
    [testlib_src, 'tests/' + t + '.c'],
    link_with : asm_lib,
    include_directories : inc)
  test(t, exe)
endforeach
