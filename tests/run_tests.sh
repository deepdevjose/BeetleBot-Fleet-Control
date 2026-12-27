#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
test_build_dir=$(mktemp -d /tmp/beetlebot-tests.XXXXXX)
trap 'rm -rf "$test_build_dir"' EXIT
g++ -std=c++17 -Wall -Wextra -Werror tests/matrix_rotation_test.cpp -o "$test_build_dir/rotation"
"$test_build_dir/rotation"
g++ -std=c++17 -Wall -Wextra -Werror -Itests/fakes tests/showcase_frames_test.cpp -o "$test_build_dir/frames"
"$test_build_dir/frames"
for servo_id in 1 2 3 4; do
    g++ -std=c++17 -Wall -Wextra -Werror -Itests/fakes -DROBOT_ID="$servo_id" tests/radar_servo_test.cpp -o "$test_build_dir/radar"
    "$test_build_dir/radar"
done
g++ -std=c++17 -Wall -Wextra -Werror -Itests/fakes tests/motion_calibration_test.cpp -o "$test_build_dir/motion-calibration"
"$test_build_dir/motion-calibration"
g++ -std=c++17 -Wall -Wextra -Werror -Itests/fakes tests/manual_turn_test.cpp -o "$test_build_dir/turn"
"$test_build_dir/turn"
g++ -std=c++17 -Wall -Wextra -Werror -Itests/fakes -DROBOT_ID=4 \
    -DBFCS_SERVO_ENABLED=0 tests/servo_disabled_test.cpp -o "$test_build_dir/servo-disabled"
"$test_build_dir/servo-disabled"
for robot_id in 1 2 3 4; do
    g++ -std=c++17 -Wall -Wextra -Werror \
        -Itests/fakes -DROBOT_ID="$robot_id" tests/firmware_test.cpp -o "$test_build_dir/firmware"
    "$test_build_dir/firmware"
done
