#! /bin/sh
# Run check_ins_wch (wins_nwstr of wide characters that make no cell
# together), against the vt100 entry compiled from terminfo.src into a
# temporary directory: nothing here depends on the host's own terminfo.
#
# Run from the progs build directory after "make", normally via "make check":
#   TIC=./tic LIBDIR=../lib TERMINFO_SRC=../misc/terminfo.src \
#       $(SHELL) check-ins-wch.sh

abspath() {
    case "$1" in
    /*) printf '%s\n' "$1" ;;
    *) printf '%s/%s\n' "$(pwd)" "$1" ;;
    esac
}
TIC="$(abspath "${TIC:-./tic}")"
LIBDIR="$(abspath "${LIBDIR:-../lib}")"
TERMINFO_SRC="$(abspath "${TERMINFO_SRC:-../misc/terminfo.src}")"

td="$(mktemp -d)" || exit 99
trap 'rm -rf "$td"' EXIT

LD_LIBRARY_PATH="$LIBDIR${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
TERMINFO="$td/terminfo"
export LD_LIBRARY_PATH TERMINFO
unset TERMINFO_DIRS

if ! "$TIC" -x -o "$TERMINFO" -e vt100 "$TERMINFO_SRC" > "$td/tic.log" 2>&1
then
    echo "FAIL: tic compiles vt100 from terminfo.src"
    sed 's/^/  /' "$td/tic.log"
    exit 1
fi
./check_ins_wch
