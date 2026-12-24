cmake_minimum_required(VERSION 3.10)
project(MiniRefaceDX LANGUAGES CXX)

enable_testing()

function(minirefacedx_test target source test_name)
    add_executable(${target} ${source})
    target_compile_features(${target} PRIVATE cxx_std_11)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -fno-exceptions -fno-rtti)
    endif()
    add_test(NAME ${test_name} COMMAND ${target})
endfunction()

minirefacedx_test(sysex_stream_parser_test
    tests/sysex_stream_parser_test.cpp sysex_stream_parser)
minirefacedx_test(reface_dx_sysex_test
    tests/reface_dx_sysex_test.cpp reface_dx_sysex)
minirefacedx_test(reface_dx_voice_test
    tests/reface_dx_voice_test.cpp reface_dx_voice)
minirefacedx_test(reface_dx_voice_file_test
    tests/reface_dx_voice_file_test.cpp reface_dx_voice_file)
minirefacedx_test(reface_dx_file_store_test
    tests/reface_dx_file_store_test.cpp reface_dx_file_store)
minirefacedx_test(reface_dx_parameters_test
    tests/reface_dx_parameters_test.cpp reface_dx_parameters)
minirefacedx_test(reface_dx_system_test
    tests/reface_dx_system_test.cpp reface_dx_system)
minirefacedx_test(reface_dx_system_file_test
    tests/reface_dx_system_file_test.cpp reface_dx_system_file)
minirefacedx_test(reface_dx_system_store_test
    tests/reface_dx_system_store_test.cpp reface_dx_system_store)
minirefacedx_test(reface_dx_sysex_handler_test
    tests/reface_dx_sysex_handler_test.cpp reface_dx_sysex_handler)
minirefacedx_test(reface_dx_midi_adapter_test
    tests/reface_dx_midi_adapter_test.cpp reface_dx_midi_adapter)
minirefacedx_test(reface_dx_voice_assembler_test
    tests/reface_dx_voice_assembler_test.cpp reface_dx_voice_assembler)
minirefacedx_test(rdx_envelope_release_test
    tests/rdx_envelope_release_test.cpp rdx_envelope_release)
minirefacedx_test(rdx_voice_steal_attack_test
    tests/rdx_voice_steal_attack_test.cpp rdx_voice_steal_attack)
minirefacedx_test(rdx_lfo_continuity_test
    tests/rdx_lfo_continuity_test.cpp rdx_lfo_continuity)
minirefacedx_test(rdx_phase_modulation_test
    tests/rdx_phase_modulation_test.cpp rdx_phase_modulation)
minirefacedx_test(rdx_dc_filter_test
    tests/rdx_dc_filter_test.cpp rdx_dc_filter)
minirefacedx_test(rdx_output_stage_test
    tests/rdx_output_stage_test.cpp rdx_output_stage)
minirefacedx_test(rdx_engine_smoke_test
    tests/rdx_engine_smoke_test.cpp rdx_engine_smoke)
minirefacedx_test(rdx_voice_adapter_test
    tests/rdx_voice_adapter_test.cpp rdx_voice_adapter)
minirefacedx_test(rdx_engine_adapter_test
    tests/rdx_engine_adapter_test.cpp rdx_engine_adapter)
minirefacedx_test(reface_dx_audio_adapter_test
    tests/reface_dx_audio_adapter_test.cpp reface_dx_audio_adapter)
minirefacedx_test(reface_dx_runtime_test
    tests/reface_dx_runtime_test.cpp reface_dx_runtime)
minirefacedx_test(reface_dx_editor_test
    tests/reface_dx_editor_test.cpp reface_dx_editor)
minirefacedx_test(reface_dx_callback_output_test
    tests/reface_dx_callback_output_test.cpp reface_dx_callback_output)
minirefacedx_test(reface_dx_circle_bridge_test
    tests/reface_dx_circle_bridge_test.cpp reface_dx_circle_bridge)
minirefacedx_test(reface_dx_sysex_tx_queue_test
    tests/reface_dx_sysex_tx_queue_test.cpp reface_dx_sysex_tx_queue)
minirefacedx_test(reface_dx_syx_file_test
    tests/reface_dx_syx_file_test.cpp reface_dx_syx_file)

minirefacedx_test(rdx_amp_modulation_clamp_test
    tests/rdx_amp_modulation_clamp_test.cpp rdx_amp_modulation_clamp)

minirefacedx_test(rdx_block_equivalence_test
    tests/rdx_block_equivalence_test.cpp rdx_block_equivalence)

minirefacedx_test(rdx_effects_regression_test
    tests/rdx_effects_regression_test.cpp rdx_effects_regression)

minirefacedx_test(rdx_synth_block_equivalence_test
    tests/rdx_synth_block_equivalence_test.cpp rdx_synth_block_equivalence)

minirefacedx_test(reface_dx_panel_test
    tests/reface_dx_panel_test.cpp reface_dx_panel)

minirefacedx_test(reface_dx_din_midi_input_test
    tests/reface_dx_din_midi_input_test.cpp reface_dx_din_midi_input)

minirefacedx_test(reface_dx_circle_input_test
    tests/reface_dx_circle_input_test.cpp reface_dx_circle_input)

add_executable(reface_dx_circle_config_test
    tests/reface_dx_circle_config_test.cpp
    platform/circle/reface_dx_circle_config.cpp)
target_compile_features(reface_dx_circle_config_test PRIVATE cxx_std_11)
if(MSVC)
    target_compile_options(reface_dx_circle_config_test PRIVATE /W4)
else()
    target_compile_options(reface_dx_circle_config_test PRIVATE -Wall -Wextra -Wpedantic -fno-exceptions -fno-rtti)
endif()
add_test(NAME reface_dx_circle_config COMMAND reface_dx_circle_config_test)
