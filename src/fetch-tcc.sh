#!/bin/sh
# Downloads the prebuilt Tiny C Compiler that the V project publishes (https://github.com/vlang/tccbin)
# into <root>/thirdparty/tcc. `ally --tcc` builds with it: it compiles generated C many times faster
# than cc, without optimizing, so tests build with it and benchmarks do not.
#
# Does nothing when the bundle is already there. A failed download is reported but is not an error,
# since `ally --tcc` falls back to cc without it.
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
DEST="$ROOT/thirdparty/tcc"
[ -x "$DEST/tcc.exe" ] && exit 0

case "$(uname -s)-$(uname -m)" in
	Darwin-arm64) BRANCH=thirdparty-macos-arm64 ;;
	Darwin-x86_64) BRANCH=thirdparty-macos-amd64 ;;
	Linux-x86_64) BRANCH=thirdparty-linux-amd64 ;;
	Linux-aarch64 | Linux-arm64) BRANCH=thirdparty-linux-arm64 ;;
	*)
		echo "fetch-tcc: no prebuilt tcc for $(uname -s)-$(uname -m); ally --tcc will use cc" >&2
		exit 0
		;;
esac

mkdir -p "$ROOT/thirdparty"
rm -rf "$DEST.partial"
if ! git clone --quiet --depth 1 --branch "$BRANCH" https://github.com/vlang/tccbin "$DEST.partial"; then
	echo "fetch-tcc: download failed; ally --tcc will use cc" >&2
	rm -rf "$DEST.partial"
	exit 0
fi
rm -rf "$DEST.partial/.git"

# Recent macOS keeps libSystem only in the dyld shared cache, so the bundle's libc.dylib link is
# broken; tcc reads the SDK's text stub for it instead.
if [ "$(uname -s)" = Darwin ]; then
	SDK=$(xcrun --show-sdk-path 2>/dev/null)
	if [ -n "$SDK" ] && [ -f "$SDK/usr/lib/libSystem.tbd" ]; then
		rm -f "$DEST.partial/lib/libc.dylib"
		ln -s "$SDK/usr/lib/libSystem.tbd" "$DEST.partial/lib/libc.tbd"
	fi
fi
mv "$DEST.partial" "$DEST"
