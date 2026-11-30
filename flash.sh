#!/bin/sh
set -eu

usage() {
    echo "Usage: $0 [Debug|Release] [SWD speed in kHz]" >&2
    echo "Default: Debug, 100 kHz. Set CONNECT_UNDER_RESET=1 only with NRST wired." >&2
}
if [ "$#" -gt 2 ]; then
    usage
    exit 2
fi

case "${1:-Debug}" in
    Debug|debug) mode=Debug ;;
    Release|release) mode=Release ;;
    -h|--help) usage; exit 0 ;;
    *) usage; exit 2 ;;
esac
speed="${2:-100}"
case "$speed" in
    ''|*[!0-9]*|0*) usage; exit 2 ;;
esac
# Limit digit count before numeric comparison; avoid shell integer overflow.
if [ "${#speed}" -gt 4 ] || [ "$speed" -gt 4000 ]; then
    echo "SWD speed must be 1-4000 kHz." >&2
    exit 2
fi
case "${CONNECT_UNDER_RESET:-0}" in
    0) reset_cfg="" ;;
    1) reset_cfg="reset_config srst_only srst_nogate connect_assert_srst" ;;
    *) echo "CONNECT_UNDER_RESET must be 0 or 1." >&2; exit 2 ;;
esac

cd "$(dirname "$0")"
if ! command -v openocd >/dev/null 2>&1; then
    echo "Missing openocd; install it with brew install open-ocd." >&2
    exit 1
fi
elf="build/$mode/stm32-smart-soil.elf"
if [ ! -s "$elf" ]; then
    echo "Firmware missing or empty: $elf. Build $mode first." >&2
    exit 1
fi

printf 'Flashing %s at %s kHz. Disconnect pump power before flashing.\n' "$elf" "$speed"
# Fixed relative ELF path after cd; only validated preset/speed enter Tcl.
set -- -f interface/stlink.cfg -f target/stm32f4x.cfg -c "adapter speed $speed"
if [ -n "$reset_cfg" ]; then
    set -- "$@" -c "$reset_cfg"
fi

# One session; restore the chosen SWD speed after target reset scripts.
openocd "$@" \
    -c "init" \
    -c "reset halt" \
    -c "adapter speed $speed" \
    -c "flash write_image erase $elf" \
    -c "verify_image $elf" \
    -c "reset run" \
    -c "shutdown"
printf 'Flash and verification completed: %s\n' "$elf"
