#!/bin/sh
# PC-s tesztek (Linux / Git Bash / WSL). Gyökérből: sh tests/run.sh
set -e
SRC=libraries/RobotCan/src
for t in test_mks_protocol test_axis test_cmd_parser test_json test_sequence test_kinematics test_ik test_linear_path test_gripper test_scurve test_motion; do
  g++ -std=c++17 -Wall -Werror -I$SRC tests/$t.cpp $SRC/mks_protocol.cpp $SRC/axis.cpp $SRC/cmd_parser.cpp $SRC/json_out.cpp $SRC/sequence.cpp $SRC/kinematics.cpp $SRC/linear_path.cpp $SRC/scurve.cpp $SRC/motion.cpp $SRC/gripper_protocol.cpp $SRC/gripper_ctl.cpp -o /tmp/$t
  /tmp/$t
done
