#!/bin/sh
set -e
cd "$(dirname "$0")/.."
make clean
make
./cplvm examples/shoulder.dsl input.aim input.aim.off cover.block_right >/tmp/cpl_shoulder.out
./cplvm --dump-tokens --dump-ast --dump-ir --dump-bc examples/robot_arm.dsl vision.target_seen task.pick >/tmp/cpl_robot.out
echo "tests passed"
