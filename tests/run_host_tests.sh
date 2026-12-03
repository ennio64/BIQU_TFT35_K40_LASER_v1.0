#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
INC=(
  -ITFT35/src/Libraries/cmsis
  -ITFT35/src/Libraries/fwlib
  -ITFT35/src/Libraries/fwlib/inc
  -ITFT35/src/User/Fatfs
  -ITFT35/src/User/Hal
  -ITFT35/src/User/Menu
  -ITFT35/src/User
  -ITFT35/src/User/API
  -ITFT35/src/User/API/UI
  -ITFT35/src/User/API/Gcode
  -ITFT35/src/User/API/Vfs
)
DEFS=(
  -DSTM32F10X_HD=1
  -DUSE_STDPERIPH_DRIVER=1
  -D__STATIC_INLINE=
  -DHARDWARE_VERSION=2
  -DSOFTWARE_VERSION=13
)
CFLAGS=(-std=gnu99 -g -ffunction-sections -fdata-sections)
LDFLAGS=(-Wl,--gc-sections)
mkdir -p tests/bin

gcc "${CFLAGS[@]}" "${DEFS[@]}" "${INC[@]}" \
  TFT35/src/User/API/GrblComm.c \
  TFT35/src/User/my_misc.c \
  tests/test_grbl_comm.c \
  "${LDFLAGS[@]}" -o tests/bin/test_grbl_comm

gcc "${CFLAGS[@]}" "${DEFS[@]}" "${INC[@]}" \
  TFT35/src/User/API/parseACK.c \
  tests/test_parse_ack.c \
  "${LDFLAGS[@]}" -lm -o tests/bin/test_parse_ack

gcc "${CFLAGS[@]}" "${DEFS[@]}" "${INC[@]}" \
  TFT35/src/User/Menu/MaterialTestJob.c \
  tests/test_material_test_job.c \
  "${LDFLAGS[@]}" -lm -o tests/bin/test_material_test_job

gcc "${CFLAGS[@]}" "${DEFS[@]}" "${INC[@]}" \
  tests/test_job_preview.c \
  "${LDFLAGS[@]}" -lm -o tests/bin/test_job_preview

gcc "${CFLAGS[@]}" "${DEFS[@]}" "${INC[@]}" \
  tests/test_job_stream.c \
  "${LDFLAGS[@]}" -lm -o tests/bin/test_job_stream

tests/bin/test_grbl_comm
tests/bin/test_parse_ack

tests/bin/test_material_test_job
tests/bin/test_job_preview
tests/bin/test_job_stream

python3 tests/test_material_test_ui_modal.py
python3 tests/test_material_popup_assets.py
python3 tests/test_material_defaults.py
python3 tests/test_material_popup_policy.py
python3 tests/test_material_test_pixel_alphabet.py
python3 tests/test_material_monitor_redraw.py
python3 tests/test_material_matrix_redraw.py
python3 tests/test_material_phase_monitor.py

python3 tests/test_spi_usage_record.py
python3 tests/test_grblhal_homing_ui.py
