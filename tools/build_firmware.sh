#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ ! -f src/fleet/ProvisionedConfig.h ]]; then
    echo 'Run python3 tools/provision.py init (or emit) before building.' >&2
    exit 1
fi
mkdir -p build
chmod 700 build
bfcs_target=${1:-all}
build_gateway() {
    python3 tools/build_assets.py
    arduino-cli compile --fqbn esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi gateway/BFCS_Gateway --warnings all --build-path "$PWD/build/gateway"
}
build_robot() {
    local bfcs_id=$1
    local bfcs_servo_enabled
    bfcs_servo_enabled=$(python3 - "$bfcs_id" <<'PY'
import json, sys
from pathlib import Path
config = Path('config/local.json')
robots = json.loads(config.read_text())['robots'] if config.exists() else []
robot = next((r for r in robots if r['id'] == f'BB-{int(sys.argv[1]):03d}'), {})
print(1 if robot.get('servo_enabled', True) else 0)
PY
)
    arduino-cli compile --fqbn esp32:esp32:esp32 --warnings all \
        --build-property "compiler.cpp.extra_flags=-DBFCS_ENABLE_WIFI=1 -DROBOT_ID=$bfcs_id -DBFCS_SERVO_ENABLED=$bfcs_servo_enabled" \
        --build-path "$PWD/build/BB-00$bfcs_id" .
}
case "$bfcs_target" in
    gateway) build_gateway ;;
    1|2|3|4) build_robot "$bfcs_target" ;;
    robots) for bfcs_id in 1 2 3 4; do build_robot "$bfcs_id"; done ;;
    all) build_gateway; for bfcs_id in 1 2 3 4; do build_robot "$bfcs_id"; done ;;
    *) echo 'Usage: bash tools/build_firmware.sh [gateway|1|2|3|4|robots|all]' >&2; exit 2 ;;
esac
