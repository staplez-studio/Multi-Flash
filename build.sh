#!/bin/sh
# Builds launcher + serial adapter + USBi and joins them into prebuilt/pj26_dual.hex (needs clang, ld.lld, llvm-objcopy, python3).
# With OS_BIN=path/to/SSOS.bin (the Staplez Studio OS linked at 0x08010000) it also writes prebuilt/pj26_all.hex with the OS included.
set -e
cd "$(dirname "$0")"
(cd launcher && ./build.sh)
(cd adapter  && sh build.sh)
(cd usbi     && ./build.sh)
python3 tools/merge.py launcher/build/launcher.bin adapter/pj26_usb_adapter_app.bin usbi/build/usbi.bin prebuilt
[ -n "$OS_BIN" ] && python3 tools/merge.py launcher/build/launcher.bin adapter/pj26_usb_adapter_app.bin usbi/build/usbi.bin prebuilt "$OS_BIN"
exit 0
