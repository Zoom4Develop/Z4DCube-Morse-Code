#!/usr/bin/env bash
# Z4DCube MorseCode - auto build.   ./build.sh            -> all targets
#                                    ./build.sh sticks3    -> one target
#                                    ./build.sh upload sticks3  (flash it)
set -e
cd "$(dirname "$0")"
if ! command -v pio >/dev/null 2>&1; then
  echo "[Z4D] PlatformIO not found - installing..."
  python3 -m pip install --user -U platformio pillow numpy
  export PATH="$HOME/.local/bin:$PATH"
fi
python3 -c "import PIL, numpy" 2>/dev/null || python3 -m pip install --user pillow numpy
if [ "$1" = "upload" ]; then pio run -e "${2:?target}" -t upload; exit 0; fi
if [ -n "$1" ]; then pio run -e "$1"; else pio run; fi
echo; echo "[Z4D] Done. Firmware files are in: $(pwd)/build/  (and dist/, flasher/firmware/)"
