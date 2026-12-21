add_library(resonant_core STATIC
  src/engine.cpp
  src/modal_voice.cpp
  src/reverb.cpp
  src/sympathetic.cpp
)
target_include_directories(resonant_core PUBLIC include)
target_compile_features(resonant_core PUBLIC cxx_std_17)
if(MSVC)
  target_compile_options(resonant_core PRIVATE /W4)
else()
  target_compile_options(resonant_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()
