#!/bin/bash
# Baut unter Linux die drei Windows-EXEs samt eingebautem SoundFont- und MT-32-Synth (Schalter DSA_KLANG).
#   bauen_windows_mit_klang.sh <Zielordner> [Ordner fuer Munt und FluidSynth]
# Voraussetzung (Ubuntu/Debian): apt-get install git cmake g++-mingw-w64-i686-posix
# Munt und FluidSynth (beide LGPL 2.1 oder neuer) werden beim ersten Mal geladen und gebaut.
set -euo pipefail
N=$(realpath "$(dirname "$0")/.."); mkdir -p "$1"; ZIEL=$(realpath "$1")
mkdir -p "${2:-/tmp/schick_klang}"; D=$(realpath "${2:-/tmp/schick_klang}")
CC=i686-w64-mingw32-gcc-posix; CXX=i686-w64-mingw32-g++-posix
P=$N/platform; T=$N/third_party; OPT="-std=gnu99 -O2"
CROSS="-DCMAKE_SYSTEM_NAME=Windows -DCMAKE_C_COMPILER=$CC -DCMAKE_CXX_COMPILER=$CXX -DCMAKE_RC_COMPILER=i686-w64-mingw32-windres -DCMAKE_BUILD_TYPE=Release"

if [ ! -f "$D/munt_inst/lib/libmt32emu.a" ]; then
  [ -d "$D/munt" ] || git clone -q https://github.com/munt/munt "$D/munt"
  git -C "$D/munt" checkout -q f5b968c
  cmake -S "$D/munt/mt32emu" -B "$D/munt_bau" $CROSS -Dlibmt32emu_SHARED=OFF -DCMAKE_INSTALL_PREFIX="$D/munt_inst"
  cmake --build "$D/munt_bau" -j"$(nproc)"
  cmake --install "$D/munt_bau"
fi
if [ ! -f "$D/fs_bau/src/libfluidsynth-3.a" ]; then
  [ -d "$D/fs" ] || git clone -q -b v2.6.4 --depth 1 --recurse-submodules --shallow-submodules https://github.com/FluidSynth/fluidsynth "$D/fs"
  AUS=""
  for o in alsa aufile coreaudio coremidi dbus dsound ipv6 jack ladspa lash libinstpatch libsndfile midishare \
           native-dls network openmp opensles oboe oss pipewire portaudio pulseaudio readline sdl2 sdl3 systemd wasapi waveout winmidi; do
    AUS="$AUS -Denable-$o=off"
  done
  cmake -S "$D/fs" -B "$D/fs_bau" $CROSS -Dosal=cpp11 -DBUILD_SHARED_LIBS=off $AUS
  cmake --build "$D/fs_bau" -j"$(nproc)" --target libfluidsynth
fi

B=$(mktemp -d); trap 'rm -rf "$B"' EXIT
$CXX -O2 -DDSA_KLANG -DMT32EMU_STATIC -DFLUIDSYNTH_STATIC -DFLUIDSYNTH_NOT_A_DLL \
  -I"$D/munt_inst/include" -I"$D/fs/include" -I"$D/fs_bau/include" \
  -I"$P" -I"$T/SDL2/include" -I"$T/dbopl" -c "$P/dsa_platform_sdl2.cpp" -o "$B/plattform.o" &
$CC $OPT -I"$N/src" -I"$P" -I"$T/SDL2/include" -c "$P/vgalib.c" -o "$B/vgalib.o" &
$CC $OPT -I"$T/SDL2/include" -c "$T/SDL2/sdl2_win32_provider.c" -o "$B/provider.o" &
$CC $OPT -w -c "$T/stb_vorbis/stb_vorbis.c" -o "$B/vorbis.o" &
$CXX -O2 -I"$T/dbopl" -c "$T/dbopl/dbopl.cpp" -o "$B/dbopl.o" &
$CXX -O2 -I"$P" -c "$P/dsa_intro.cpp" -o "$B/intro.o" &
for j in $(jobs -p); do wait "$j"; done
export CC OPT N P T B
for s in 0:ORIG 1:WICHTIG 2:ALLES; do
  export F=${s%%:*}; mkdir "$B/$F"
  printf '%s\0' "$N"/src/*.c | xargs -0 -P "$(nproc)" -I{} sh -c '
    $CC $OPT -fno-strict-overflow -fno-aggressive-loop-optimizations -fpack-struct=1 -fsigned-char -w \
      -DDSA_KLANG -DFIX_BUGS=$F -DSKIP_COPY_PROTECTION=1 -I"$N/src" -I"$N/src/AIL" -I"$P" -I"$T/SDL2/include" -I"$T/dbopl" \
      -c "$1" -o "$B/$F/$(basename "$1" .c).o"' _ {}
  $CXX -mwindows -static -static-libgcc -static-libstdc++ -s -o "$ZIEL/SCHICK_PORT_${s##*:}.EXE" "$B/$F"/*.o "$B"/*.o \
    "$D/munt_inst/lib/libmt32emu.a" "$D/fs_bau/src/libfluidsynth-3.a" -lgdi32 -luser32 -lwinmm -lole32 -lws2_32 -lksuser
done
cp "$ZIEL/SCHICK_PORT_ALLES.EXE" "$ZIEL/SCHICK_PORT.EXE"
ls -l "$ZIEL"/SCHICK_PORT*.EXE
python3 "$N/tools/kennung_lesen.py" "$ZIEL"/SCHICK_PORT*.EXE
