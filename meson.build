project(
  'quakespasm-spiked',
  'cpp',
  meson_version : '>= 1.3.0',
  version : '0.96.0',
  default_options : {
    'warning_level' : '3',
    'c_std' : 'gnu23',
    'cpp_std' : 'gnu++23'
  },
)

cmake = import('cmake')

compiler = meson.get_compiler('cpp')
machine = host_machine
is_darwin = machine.system() == 'darwin'
is_windows = machine.system() == 'windows'
is_linux = machine.system() == 'linux'
is_unix = machine.system() in ['linux', 'freebsd', 'openbsd', 'netbsd', 'dragonfly']

dependencies = []
sources = []
c_args = []
link_args = []
include_dirs = []
use_libdecor = false

pak_dir = get_option('game_dir')

if is_darwin
  subdir('MacOSX')
elif is_windows
  subdir('Windows')
elif is_unix
  subdir('Linux')
endif
subdir('Quake')
