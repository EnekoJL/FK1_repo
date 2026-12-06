#!/usr/bin/env bash
# Host tests of the pure GUI helpers (DashboardFormat, DashboardAlerts,
# DashboardStyle themes, SplashTimeline) with the PC g++: no TouchGFX, no board.
# Usage: TouchGFX/tools/gui_host_tests.sh
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
gui="$here/../gui"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
g++ -std=c++11 -Wall -Wextra -Werror \
    -I"$gui/include" -I"$here/host_tests/stubs" \
    "$here/host_tests/test_gui_helpers.cpp" \
    "$gui/src/common/DashboardFormat.cpp" \
    "$gui/src/common/DashboardAlerts.cpp" \
    "$gui/src/common/DashboardStyle.cpp" \
    "$gui/src/common/SplashTimeline.cpp" \
    -o "$out/gui_host_tests"
"$out/gui_host_tests"
