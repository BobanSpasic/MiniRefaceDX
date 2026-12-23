cmake_minimum_required(VERSION 3.10)
project(MiniRefaceDX LANGUAGES CXX)

enable_testing()

add_executable(sysex_stream_parser_test
    tests/sysex_stream_parser_test.cpp
)
target_compile_features(sysex_stream_parser_test PRIVATE cxx_std_11)

if(MSVC)
    target_compile_options(sysex_stream_parser_test PRIVATE /W4)
else()
    target_compile_options(sysex_stream_parser_test PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME sysex_stream_parser COMMAND sysex_stream_parser_test)

add_executable(reface_dx_sysex_test
    tests/reface_dx_sysex_test.cpp
)
target_compile_features(reface_dx_sysex_test PRIVATE cxx_std_11)

if(MSVC)
    target_compile_options(reface_dx_sysex_test PRIVATE /W4)
else()
    target_compile_options(reface_dx_sysex_test PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME reface_dx_sysex COMMAND reface_dx_sysex_test)

add_executable(reface_dx_voice_test
    tests/reface_dx_voice_test.cpp
)
target_compile_features(reface_dx_voice_test PRIVATE cxx_std_11)

if(MSVC)
    target_compile_options(reface_dx_voice_test PRIVATE /W4)
else()
    target_compile_options(reface_dx_voice_test PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME reface_dx_voice COMMAND reface_dx_voice_test)

add_executable(reface_dx_voice_assembler_test
    tests/reface_dx_voice_assembler_test.cpp
)
target_compile_features(reface_dx_voice_assembler_test PRIVATE cxx_std_11)

if(MSVC)
    target_compile_options(reface_dx_voice_assembler_test PRIVATE /W4)
else()
    target_compile_options(reface_dx_voice_assembler_test PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME reface_dx_voice_assembler COMMAND reface_dx_voice_assembler_test)

add_executable(rdx_engine_smoke_test
    tests/rdx_engine_smoke_test.cpp
)
target_compile_features(rdx_engine_smoke_test PRIVATE cxx_std_11)

if(MSVC)
    target_compile_options(rdx_engine_smoke_test PRIVATE /W4)
else()
    target_compile_options(rdx_engine_smoke_test PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME rdx_engine_smoke COMMAND rdx_engine_smoke_test)
