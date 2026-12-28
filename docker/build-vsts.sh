#!/bin/sh
set -eu

cmake -S /src -B /src/build/host -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=gcc-10 \
  -DCMAKE_CXX_COMPILER=g++-10 \
  -DFETCHCONTENT_SOURCE_DIR_VST3SDK=/opt/vst3sdk \
  "$@"
cmake --build /src/build/host
ctest --test-dir /src/build/host --output-on-failure
