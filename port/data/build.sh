#!/bin/sh
# The data test for this machine: build/port/datatest iso/SLUS_205.65
cd "$(dirname "$0")/../.." || exit 1
O=build/port; mkdir -p $O
c++ -std=c++20 -O1 -Wall -c port/data/data.cpp -o $O/data.o & a=$!
c++ -std=c++20 -O1 -Wall -c port/data/test.cpp -o $O/datatest.o & b=$!
c++ -std=gnu++98 -O1 -DFAYDARK_PC -fno-builtin -w -c port/data/items.cpp -o $O/dataitems.o & c=$!
wait $a && wait $b && wait $c && c++ $O/data.o $O/datatest.o $O/dataitems.o -o $O/datatest && echo built
