# SPDX-License-Identifier: MIT
# Copyright (c) 2026 inMusic NI GmbH

add_executable(common_tests
    common_tests.cpp
    ../plugins/afterglow/AfterglowEngine.cpp
    ../plugins/darkpluck/DarkPluckEngine.cpp
    ../plugins/lowend/LowEndEngine.cpp
    ../plugins/snarl/SnarlEngine.cpp
    ../plugins/snarl/SnarlWavetable.cpp
    ${vst3sdk_SOURCE_DIR}/public.sdk/source/common/memorystream.cpp)
target_include_directories(common_tests PRIVATE ../plugins/afterglow ../plugins/darkpluck ../plugins/lowend ../plugins/snarl)
target_link_libraries(common_tests PRIVATE lab_dsp lab_vst)
add_test(NAME common_tests COMMAND common_tests)
