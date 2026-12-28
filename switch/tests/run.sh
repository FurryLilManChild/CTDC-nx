#!/usr/bin/env bash
# Test the Switch input profile without the disc, renderer or cross toolchain.
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf -- "$work"' EXIT
revision="$(git -C "$root" rev-parse HEAD:dream-recomp)"
git -C "$root/dream-recomp" archive "$revision" | tar -x -C "$work"
cd "$work"
for patch in "$root"/patches/dream-recomp/*.patch; do
    sed 's/\r$//' "$patch" | git apply --whitespace=nowarn -
done
flags=(-std=c++20 -I"$root/switch/src" -Iruntime/include -Irender/include -Ithird_party/doctest)
cxx="${CXX:-c++}"
"$cxx" "${flags[@]}" -c runtime/tests/test_main.cpp -o main.o
"$cxx" "${flags[@]}" -c "$root/switch/tests/easy_controls.cpp" -o controls.o
for target in desktop switch; do
    extra=()
    if [[ "$target" == switch ]]; then extra=(-D__SWITCH__); fi
    "$cxx" "${flags[@]}" "${extra[@]}" main.o controls.o \
        render/src/{port_menu,overlay,input_menu,input}.cpp \
        render/tests/{test_port_menu,test_input_menu,test_input}.cpp -o "$target-tests"
    "./$target-tests"
done
