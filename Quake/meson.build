ogg = subproject('ogg')
vorbis = subproject('vorbis')
flac = subproject('flac')
xmp = subproject('xmp')
mad = subproject('mad')

sdl = subproject(
  'sdl2',

  default_options : {
    'test':                       false,
    'use_atomic':                 'enabled',
    'use_audio':                  'enabled',
    'use_cpuinfo':                'disabled',
    'use_events':                 'enabled',
    'use_file':                   'disabled',
    'use_filesystem':             'disabled',
    'use_haptic':                 'enabled',
    'use_hidapi':                 'enabled',
    'use_joystick':               'enabled',
    'use_loadso':                 'enabled',
    'use_locale':                 'enabled',
    'use_power':                  'auto',
    'use_render':                 'enabled',
    'use_sensor':                 'enabled',
    'system_iconv':               'auto',
    'use_threads':                'enabled',
    'use_timers':                 'enabled',
    'use_video':                  'enabled',

    'use_video_x11':              is_unix ? 'enabled' :  'disabled',
    # 'use_video_wayland':          'disabled',
    'use_video_wayland':          is_linux ? 'enabled' : 'disabled',
    'use_video_wayland_libdecor': use_libdecor ? 'enabled' : 'disabled',
    'use_video_opengl':           'enabled',
    'use_video_openglesv2':       'disabled',
    'use_video_vulkan':           'disabled',
    'use_video_offscreen':        'disabled',
  },
)

luau_options = cmake.subproject_options()
luau_options.add_cmake_defines({
  'LUAU_BUILD_CLI' : 'OFF',
  'LUAU_BUILD_TESTS' : 'OFF',
  'LUAU_BUILD_SHARE' : 'OFF',
  'LUAU_EXTERN_C' : 'OFF',
})
luau = cmake.subproject('luau', options : luau_options)

dependencies += [
  dependency('ogg', required : true),
  dependency('vorbis', required : true),
  dependency('vorbisfile', required : true),
  dependency('flac', required : true),
  dependency('sdl2', required : true),
  dependency('xmp', fallback : ['xmp', 'libxmp_dep'], required : true),
  dependency('mad', required : true),
  luau.dependency('Luau.VM'),
  luau.dependency('Luau.Compiler'),
]

zlib_dep = dependency('zlib', fallback : 'zlib-ng', default_options: { 'zlib-compat': true })
if zlib_dep.found()
  dependencies += zlib_dep
  c_args += '-DUSE_ZLIB=1'
endif

if is_unix
  dependencies += compiler.find_library('m', required : true)
endif

sources += files(
  # Music
  'bgmusic.cc',
  'snd_codec.cc',
  'snd_flac.cc',
  'snd_wave.cc',
  'snd_vorbis.cc',
  'snd_opus.cc',
  'snd_mp3.cc',
  'snd_mp3tag.cc',
  'snd_mikmod.cc',
  'snd_modplug.cc',
  'snd_xmp.cc',
  'snd_umx.cc',

  # Sound
  'snd_voip.cc',
  'snd_dma.cc',
  'snd_mix.cc',
  'snd_mem.cc',
  'snd_sdl.cc',

  # Input
  'in_sdl.cc',

  # Graphics
  'gl_refrag.cc',
  'gl_rlight.cc',
  'gl_rmain.cc',
  'gl_fog.cc',
  'gl_rmisc.cc',
  'r_part.cc',
  'r_part_fte.cc',
  'r_world.cc',
  'gl_screen.cc',
  'gl_sky.cc',
  'gl_warp.cc',
  'gl_vidsdl.cc',
  'gl_draw.cc',
  'image.cc',
  'gl_texmgr.cc',
  'gl_mesh.cc',
  'r_sprite.cc',
  'r_alias.cc',
  'r_brush.cc',
  'gl_model.cc',

  # Network
  'net_bsd.cc',
  'net_udp.cc',
  # Quake
  'strlcat.cc',
  'strlcpy.cc',
  'net_dgrm.cc',
  'net_loop.cc',
  'net_main.cc',
  'chase.cc',
  'cl_demo.cc',
  'cl_input.cc',
  'cl_main.cc',
  'cl_parse.cc',
  'cl_tent.cc',
  'console.cc',
  'keys.cc',
  'menu.cc',
  'sbar.cc',
  'view.cc',
  'wad.cc',
  'cmd.cc',
  'common.cc',
  'mdfour.cc',
  'fs_zip.cc',
  'crc.cc',
  'cvar.cc',
  'cfgfile.cc',
  'host.cc',
  'host_cmd.cc',
  'mathlib.cc',
  'pr_cmds.cc',
  'pr_ext.cc',
  'pr_edict.cc',
  'pr_exec.cc',
  'pr_lua.cc',
  'pr_lua_builtins.cc',
  'pmove.cc',
  'pmovetst.cc',
  'sv_main.cc',
  'sv_move.cc',
  'sv_phys.cc',
  'sv_user.cc',
  'world.cc',
  'zone.cc',
  # Main
  'main_sdl.cc',
)

if is_darwin
  sources += files(
    'pl_osx.mm',
    'sys_sdl_unix.cc',
  )
elif is_linux
  sources += files(
    'pl_linux.cc',
    'sys_sdl_unix.cc',
  )
endif

c_args += [
  '-Wno-pedantic',
  '-Wno-unused-parameter',
  '-DDO_USERDIRS=1',
  '-D_FILE_OFFSET_BITS=64',
  '-DGL_SILENCE_DEPRECATION=1',
  '-DUSE_SDL2=1',
  '-DUSE_CODEC_WAVE=1',
  '-DUSE_CODEC_VORBIS=1',
  '-DUSE_CODEC_FLAC=1',
  '-DUSE_CODEC_XMP=1',
  '-DNO_SDL_CONFIG=1',
  '-DLUA_API=extern',
  '-DLUACODE_API=extern',
]

subdir('ice')

version_parts = meson.project_version().split('.')
version_suffix = get_option('version_suffix')
if version_suffix != ''
  c_args += ['-DQUAKESPASM_VER_SUFFIX=' + version_suffix]
endif

configure_file(
  # build_subdir : 'Quake',
  configuration : {
    'QUAKESPASM_VERSION_MAJOR' : version_parts[0],
    'QUAKESPASM_VERSION_MINOR' : version_parts[1],
    'QUAKESPASM_VERSION_PATCH' : version_parts[2],
    'QUAKESPASM_VERSION_SUFFIX' : version_suffix,
    'MAX_PATH_LEN' : get_option('max_path_len'),
    'GAME_NAME'     : get_option('game_dir'),
  },
  input : 'quakebuild.h.in',
  output : 'quakebuild.h',
)

exe = executable(
  get_option('exe_name'),
  sources,
  dependencies : dependencies,
  include_directories : include_dirs,
  link_args : link_args,
  cpp_args : c_args,
  objcpp_args : c_args,
  install : true,
)

install_data(
  files(
    'quakespasm.pak',
    'progs.lua',
    'csprogs.lua',
    'menu.lua',
  ),
  install_dir : pak_dir,
)
custom_target(
  'pak1',
  command : ['pop.py', '@OUTPUT@'],
  output : 'pak1.zip',
  install : true,
  install_dir : pak_dir,
)
