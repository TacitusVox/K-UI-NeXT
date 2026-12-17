#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Build the two private decoder archives. No FFmpeg command line tools,
# protocols, containers or other decoders are built or shipped.
set -eo pipefail
export LC_ALL=C
root=$(cd "$(dirname "$0")/.." && pwd)
target=${1:-sh4}
if [[ $# -gt 2 || ( "$target" != sh4 && "$target" != host ) ]]; then
    echo "Usage: $0 [sh4|host] [dependency-directory]" >&2
    exit 2
fi
out=${2:-"$root/.deps/avcodec6"}
mkdir -p "$out"
out=$(cd "$out" && pwd)
name=ffmpeg-7.1.4
digest=71f4aac3573ed9060489cb62526a6c7dda815ae10993789611acd7be9fa9fbf4
archive="$out/$name.tar.xz"
tmp=$(mktemp -d "$out/.build.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT

# Offline builds can put the original source archive in the cache first.
if [[ ! -f "$archive" ]]; then
    curl -fsSL --proto '=https' --retry 2 "https://ffmpeg.org/releases/$name.tar.xz" -o "$tmp/source.tar.xz"
    echo "$digest  $tmp/source.tar.xz" | sha256sum -c -
    mv "$tmp/source.tar.xz" "$archive"
fi
echo "$digest  $archive" | sha256sum -c -
tar -C "$tmp" -xJf "$archive"
patch --batch --fuzz=0 -s -p1 -d "$tmp/$name" < "$root/config/media-avc/$name.patch"

flags=(
    --disable-all --enable-avcodec --enable-avutil --enable-decoder=h264,aac,mp3float
    --disable-autodetect --disable-network --disable-programs --disable-doc
    --disable-debug --disable-shared --enable-static --disable-asm
    --disable-pthreads --disable-w32threads --disable-os2threads
    --disable-runtime-cpudetect --disable-error-resilience --disable-iconv
    --disable-hwaccels --disable-symver --enable-small --disable-pic
)
cf="-g0 -fstack-usage -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables"
if [[ "$target" == sh4 ]]; then
    if [[ -z "$KOS_CC" ]]; then
        source "${KOS_BASE:-$root/.deps/kos}/environ.sh"
    fi
    # FFmpeg has no assembly backend for SH-4. Its generic C path uses
    # checked unaligned loads and KOS supplies the little-endian SH-4 ABI.
    flags+=(--cross-prefix=sh-elf- --enable-cross-compile --arch=sh4
            --target-os=none --cc="$KOS_CC" --extra-ldflags="$KOS_LDFLAGS"
            --extra-libs="$KOS_LIBS" --disable-avdevice)
    cf="$KOS_CFLAGS $cf"
fi
mkdir "$tmp/build"
cd "$tmp/build"
"$tmp/$name/configure" "${flags[@]}" --extra-cflags="$cf"
grep -q '^#define HAVE_THREADS 0$' config.h
grep -q '^#define CONFIG_AAC_DECODER 1$' config_components.h
grep -q '^#define CONFIG_MP3FLOAT_DECODER 1$' config_components.h
grep -q '^#define CONFIG_H264_DECODER 1$' config_components.h
if [[ "$target" == sh4 ]]; then
    grep -q '^#define AV_HAVE_BIGENDIAN 0$' libavutil/avconfig.h
    grep -q '^#define AV_HAVE_FAST_UNALIGNED 0$' libavutil/avconfig.h
fi
make -j"${JOBS:-3}" libavcodec/libavcodec.a libavutil/libavutil.a

# Use a clean build each time. Only export the libraries, headers and a
# compiler frame report. Each target uses the same patched source headers.
dst="$out/$target"
mkdir -p "$dst"/{libavcodec,libavutil}
for lib in libavcodec libavutil; do
    cp "$lib/$lib.a" "$dst/$lib/"
done
cp libavutil/avconfig.h libavutil/ffversion.h "$dst/libavutil/"
find libavcodec libavutil -name '*.su' -exec cat {} + | sort -k2,2nr > "$dst/stack.su"
cd "$tmp/$name"
mkdir -p "$out/$name"/{libavcodec,libavutil}
cp libavcodec/*.h "$out/$name/libavcodec/"
cp libavutil/*.h "$out/$name/libavutil/"
echo "Built $target preview libraries in $dst"
