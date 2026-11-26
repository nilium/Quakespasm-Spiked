default_app := 'Quakespasm'

[linux]
export PATH := '/usr/bin:/usr/sbin'

help:
    just --list

[linux]
setup $app=default_app:
    meson setup build --prefix={{ quote(justfile_directory() / 'tmp') }} --bindir=. --reconfigure

[macos]
setup $app=default_app:
    mkdir -p "tmp/${app}.app"
    meson setup build --prefix={{ quote(justfile_directory() / ('tmp/' + app +  '.app')) }} --bindir=Contents/MacOS --reconfigure

[positional-arguments]
compile *args:
    meson compile -C build "$@"

[positional-arguments]
install *args:
    meson install -C build "$@"

clean:
    ninja -C build clean

build app=default_app: (setup app) (compile) (install)

