#!/bin/sh
set -eu
CC=${CC:-cc}
CFLAGS="-std=c89 -pedantic-errors -Wall -Wextra -Werror"
P2D=third_party/primitive2d_database89
P2D_SOURCES=$(tr '\n' ' ' < sources_primitive2d89.txt)
$CC $CFLAGS -I$P2D/include -I$P2D/src/core $P2D_SOURCES $P2D/tests/test_modular.c -o build/test_p2d89
./build/test_p2d89
$CC $CFLAGS -I$P2D/include -I$P2D/src/core -Ithird_party/Primitive2DBridge89/include $P2D_SOURCES third_party/Primitive2DBridge89/src/primitive2d_bridge89.c third_party/Primitive2DBridge89/tests/test_primitive2d_bridge89.c -o build/test_p2db89
./build/test_p2db89
$CC $CFLAGS -I$P2D/include -I$P2D/src/core -Ithird_party/PrimitiveVerbs89/include $P2D_SOURCES third_party/PrimitiveVerbs89/src/primitiveverbs89.c third_party/PrimitiveVerbs89/tests/test_primitiveverbs89.c -o build/test_pv89
./build/test_pv89
$CC $CFLAGS -Ithird_party/DroVerb89/include third_party/DroVerb89/src/droverb89.c third_party/DroVerb89/tests/test_droverb89.c -o build/test_dro89
./build/test_dro89
printf '%s\n' 'primitive/droverb stack PASS'
