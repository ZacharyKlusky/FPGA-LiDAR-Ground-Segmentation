#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

DIR=build_u280/cosim_retry
mkdir -p "$DIR"

sed 's/extern "C" void/void/' \
    test/src/ground_classify.cpp \
    > "$DIR/ground_classify.cpp"

cp test/testbench/ground_classify_cosim.cpp \
    "$DIR/ground_classify_test.cpp"

cat > "$DIR/run.tcl" <<'TCL'
open_project -reset build_u280/cosim_retry/project
set_top ground_classify
add_files build_u280/cosim_retry/ground_classify.cpp
add_files -tb build_u280/cosim_retry/ground_classify_test.cpp
open_solution -reset solution1 -flow_target vitis
set_part {xcu280-fsvh2892-2L-e}
create_clock -period 5 -name default
csim_design
csynth_design
cosim_design -rtl verilog
exit
TCL

vitis_hls -f "$DIR/run.tcl" 2>&1 | tee "$DIR/run.log"
