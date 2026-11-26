# Vendor a handful of dependencies for Linux builds.

# For wayland
# expat = subproject('expat')

# For wayland
# ffi = subproject('libffi', default_options : {
#   'tests' : false,
# })

# For sdl2
# libxkbcommon = subproject('libxkbcommon', default_options : {
#   'enable-tools' : false,
#   'enable-docs' : false,
#   'enable-x11' : false,
#   'enable-bash-completion' : false,
# })

# For sdl2
# wayland = subproject('wayland', default_options : {
#   'documentation' : false,
#   'docbook_validation' : false,
#   'tests' : false,
#   'dtd_validation' : false,
# })

# For sdl2
# waylandproto = subproject('wayland-protocols', default_options : {
#   'tests' : false,
# })

libdecor_dep = dependency('libdecor', required : false)
if not libdecor_dep.found()
  libdecor_dep = dependency('libdecor-0', required : false)
endif
use_libdecor = libdecor_dep.found()
if use_libdecor
  dependencies += libdecor_dep
endif

# NOTE: leaving commented out for now with libdecor in sdl2 disabled.
# libdecor = subproject('libdecor', default_options : {
#   'demo' : false,
#   'install_demo' : false,
# })

c_args += [
  '-MMD',
]

gl_dep = dependency('gl', required : false)
if not gl_dep.found()
  gl_dep = dependenc('opengl', required : true)
endif

dependencies += [
  dependency('libffi', required : true),
  dependency('expat', required : true),
  dependency('xcb', required : true),
  dependency('xkbcommon', required : true),
  dependency('wayland-client', required : true),
  dependency('wayland-egl', required : true),
  dependency('wayland-scanner', required : true),
  dependency('wayland-protocols', required : true),
  gl_dep,
  dependency('glx', required : true),
  dependency('libglvnd', required : true),
  dependency('x11', required : true),
  dependency('x11-xcb', required : true),
  dependency('xdmcp', required : true),
  dependency('xau', required : true),
  dependency('egl', required : true),
  # compiler.find_library('GLdispatch', required : true),
]

# gnutls_dep = dependency('gnutls', required : false)
# if gnutls_dep.found()
#   dependencies += gnutls_dep
#   c_args += '-DUSE_GNUTLS=1'
# endif

include_dirs += [
  include_directories('/usr/include', is_system : true),
]

link_args += [
  '-Wl,-rpath,$ORIGIN/lib:$LIB',
]
