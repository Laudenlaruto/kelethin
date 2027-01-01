#!/bin/sh
# The math test for a Mac: port/mathtest/build.sh FAYDARK, the folder of the decompilation project after a build there (its list of functions says what to test).
# It makes build/port/mathtest (the Mac's own sinf, atan2...) and build/port/mathtest-newlib (the game's C library, from src/lib/newlib-*).
FAYDARK=$(cd "$1" 2> /dev/null && pwd) && [ -f "$FAYDARK/build/symbol_map.json" ] || { echo "port/mathtest/build.sh FAYDARK, with build/symbol_map.json in it (tools/symbol_map.py)"; exit 1; }
cd "$(dirname "$0")/../.." || exit 1
O=build/port; mkdir -p $O/own $O/newlib
F="-O2 -ffp-contract=off -fno-builtin -DFAYDARK_PC -Isrc/engine -w"      # one rounding per operation, as on the PS2: no fused multiply-add
c++ -std=c++20 -O2 -c port/ee/ee.cpp -o $O/ee.o || exit 1
c++ -std=c++20 -O2 -c port/platform/numbers.cpp -o $O/numbers.o || exit 1
# every function of the library under a name of its own
NAMES=$(grep -hoE '\b(__ieee754_|__kernel_)?(acos|atan2|atan|sin|cos|sqrt|floor|fabs|scalbn|copysign|rem_pio2)f?\b' src/lib/newlib-1.10.0/libm/math/*.c src/lib/newlib-1.9.0/libm/*/*.c | sort -u)
R=""; for n in $NAMES; do R="$R -D$n=ps2_$n"; done
N9=src/lib/newlib-1.9.0; N10=src/lib/newlib-1.10.0
L="-std=gnu89 -O2 -ffp-contract=off -fno-builtin -fno-strict-aliasing -D_IEEE_LIBM -D__IEEE_LITTLE_ENDIAN -D_FLT_LARGEST_EXPONENT_IS_NORMAL -D_FLT_NO_DENORMALS -nostdinc -I$N9/libc/include -I$N9/gccinc -w"
for f in $N9/libm/math/e_acos.c $N9/libm/math/e_atan2.c $N9/libm/math/e_rem_pio2.c $N9/libm/math/e_sqrt.c $N9/libm/math/k_cos.c $N9/libm/math/k_rem_pio2.c $N9/libm/math/k_sin.c \
         $N9/libm/math/s_atan.c $N9/libm/math/s_cos.c $N9/libm/math/s_fabs.c $N9/libm/math/s_floor.c $N9/libm/math/s_sin.c $N9/libm/math/sf_fabs.c $N9/libm/math/w_acos.c $N9/libm/math/w_atan2.c \
         $N9/libm/math/w_sqrt.c $N9/libm/math/wf_acos.c $N9/libm/math/wf_atan2.c $N9/libm/common/s_copysign.c $N9/libm/common/s_scalbn.c $N9/libm/common/sf_copysign.c; do
    python3 port/cc.py cc $L -I$N9/libm/common $R -c $f -o $O/newlib/lib_$(basename $f .c).o || exit 1
done
for f in ef_acos ef_atan2 ef_rem_pio2 ef_sqrt kf_cos kf_rem_pio2 kf_sin sf_atan sf_cos sf_floor sf_sin; do python3 port/cc.py cc $L -I$N10/libm/common $R -c $N10/libm/math/$f.c -o $O/newlib/lib_$f.o || exit 1; done
[ -f $N10/libm/common/sf_scalbn.c ] && python3 port/cc.py cc $L -I$N10/libm/common $R -c $N10/libm/common/sf_scalbn.c -o $O/newlib/lib_sf_scalbn.o
rm -f $O/newlib/lib_sqrtf.o
for v in own newlib; do
    [ $v = own ] && D="" || D="$R"
    for f in $(ls src/engine | grep -E '^(vimatrix[0-9a-z_]*|viquat[0-9a-z_]*|vivect[0-9][0-9a-z_]*|vibbox[0-9a-z_]*|viplane[0-9a-z_]*)\.cpp$'); do python3 port/cc.py c++ -std=gnu++98 $F $D -c src/engine/$f -o $O/$v/m_${f%.cpp}.o & done
    python3 port/cc.py c++ -std=gnu++98 $F $D -c port/engine/vu0.cpp -o $O/$v/m_vu0.o & wait
done
python3 port/mathtest/gen.py "$FAYDARK" $O/own $O/decl.inc > $O/calls.inc || exit 1
c++ -std=c++20 -O1 -ffp-contract=off -fno-builtin -DFAYDARK_PC -Isrc/engine -I$O -w -c port/mathtest/main.cpp -o $O/main.o || exit 1
c++ $O/main.o $O/ee.o $O/numbers.o $O/own/*.o -o $O/mathtest && c++ $O/main.o $O/ee.o $O/numbers.o $O/newlib/*.o -o $O/mathtest-newlib && echo built
