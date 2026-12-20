add_executable(resonant_test test_engine.cpp)
target_link_libraries(resonant_test PRIVATE resonant_core doctest::doctest)
add_test(NAME core COMMAND resonant_test)

# The render CLI must apply --preset: its render has to differ from the default one.
if(TARGET resonant-render)
  set(FIX ${CMAKE_SOURCE_DIR}/fixtures/phrase.json)
  add_test(NAME render_default COMMAND resonant-render --events ${FIX} --out ${CMAKE_CURRENT_BINARY_DIR}/default.wav)
  add_test(NAME render_preset COMMAND resonant-render --events ${FIX} --out ${CMAKE_CURRENT_BINARY_DIR}/preset.wav
    --preset ${CMAKE_CURRENT_SOURCE_DIR}/presets/long-dark.json)
  add_test(NAME render_preset_applies COMMAND ${CMAKE_COMMAND} -E compare_files
    ${CMAKE_CURRENT_BINARY_DIR}/default.wav ${CMAKE_CURRENT_BINARY_DIR}/preset.wav)
  set_tests_properties(render_preset_applies PROPERTIES WILL_FAIL TRUE DEPENDS "render_default;render_preset")
  set_tests_properties(render_preset PROPERTIES DEPENDS render_default)
endif()
