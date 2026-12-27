#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
bfcs_test_dir=$(mktemp -d /tmp/bfcs-tests.XXXXXX)
trap 'rm -rf "$bfcs_test_dir"' EXIT
bfcs_json_include=${BFCS_ARDUINOJSON_INCLUDE:-$HOME/Arduino/libraries/ArduinoJson/src}
g++ -std=c++17 -Wall -Wextra -Wno-unused-variable -Itests/ota_fakes tests/firmware_update_test.cpp -o "$bfcs_test_dir/ota"
"$bfcs_test_dir/ota"
node --check web/ota.js
node tests/ota_ui_test.cjs
g++ -std=c++17 -Wall -Wextra -Werror -pthread tests/fleet_core_test.cpp -o "$bfcs_test_dir/core"
"$bfcs_test_dir/core"
g++ -std=c++17 -Wall -Wextra -Werror tests/demo_test.cpp -o "$bfcs_test_dir/demo"
g++ -std=c++17 -Wall -Wextra -Werror tests/demo_measurements_test.cpp -o "$bfcs_test_dir/demo-measurements"
"$bfcs_test_dir/demo-measurements"
"$bfcs_test_dir/demo"
g++ -std=c++17 -Wall -Wextra -Werror tests/demo_trial_test.cpp -o "$bfcs_test_dir/demo-trial"
"$bfcs_test_dir/demo-trial"
g++ -std=c++17 -Wall -Wextra -Werror -I"$bfcs_json_include" tests/demo_test_protocol_test.cpp -o "$bfcs_test_dir/demo-test-protocol"
"$bfcs_test_dir/demo-test-protocol"
g++ -std=c++17 -Wall -Wextra -Werror -Itests/fakes -I"$bfcs_json_include" tests/wire_protocol_test.cpp -lmbedcrypto -o "$bfcs_test_dir/wire"
"$bfcs_test_dir/wire" > "$bfcs_test_dir/wire.log"
python3 - "$bfcs_test_dir/wire.log" <<'PY'
import sys,hmac,hashlib
text=open(sys.argv[1]).read()
expected=hmac.new(bytes(range(32)),b'test',hashlib.sha256).hexdigest()
assert 'HMAC_VECTOR='+expected in text
print(text.splitlines()[-1])
PY
g++ -std=c++17 -Wall -Wextra -Werror -Itests/fakes -I"$bfcs_json_include" tests/motion_console_test.cpp -lmbedcrypto -o "$bfcs_test_dir/motion-console"
"$bfcs_test_dir/motion-console"
node --check web/app.js
for bfcs_robot_id in 1 2 3 4; do
    g++ -std=c++17 -Wall -Wextra -Werror -Itests/fakes -I"$bfcs_json_include" \
        -DROBOT_ID="$bfcs_robot_id" tests/robot_network_test.cpp -lmbedcrypto -o "$bfcs_test_dir/robot"
    "$bfcs_test_dir/robot"
done
for bfcs_robot_id in 1 2 3 4; do
    for bfcs_autonomy_test in robot_functions_test autonomy_regression_test; do
        g++ -std=c++17 -Wall -Wextra -Werror -Itests/fakes -DROBOT_ID="$bfcs_robot_id" \
            "tests/$bfcs_autonomy_test.cpp" -o "$bfcs_test_dir/functions"
        "$bfcs_test_dir/functions"
    done
done
g++ -std=c++17 -Wall -Wextra -Werror -Itests/fakes tests/product_effects_test.cpp -o "$bfcs_test_dir/product"
"$bfcs_test_dir/product"
g++ -std=c++17 -Wall -Wextra -Werror -Itests/fakes tests/midi_player_test.cpp -o "$bfcs_test_dir/midi"
"$bfcs_test_dir/midi"
node tests/midi_test.cjs
node tests/dashboard_auth_test.cjs
node tests/ownership_ui_test.cjs
node tests/product_ui_test.cjs
python3 tests/provisioning_test.py
node tests/i18n_test.cjs
node tests/joystick_test.cjs
