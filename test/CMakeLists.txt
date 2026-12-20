add_executable(resonant_test test_engine.cpp)
target_link_libraries(resonant_test PRIVATE resonant_core doctest::doctest)
add_test(NAME core COMMAND resonant_test)
