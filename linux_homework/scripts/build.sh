#!/usr/bin/env bash
set -euo pipefail
mkdir -p build
cc -O2 -Wall -Wextra -o build/leaderboardd csrc/leaderboardd.c
cc -O2 -Wall -Wextra -o build/minesrv csrc/minesrv.c
echo "Built into ./build"


