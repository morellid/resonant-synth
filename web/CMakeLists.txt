# Web build: the core compiled to a standalone WebAssembly module (no
# Emscripten JS glue) plus the JS API, the AudioWorklet and the demo, gathered
# in ${CMAKE_CURRENT_BINARY_DIR}/dist. Configure with emcmake.

add_executable(resonant_web src/bindings.cpp)
target_link_libraries(resonant_web PRIVATE resonant_core)
set_target_properties(resonant_web PROPERTIES
  OUTPUT_NAME resonant
  SUFFIX ".wasm"
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/dist)
target_compile_options(resonant_web PRIVATE -fno-exceptions)
target_link_options(resonant_web PRIVATE
  --no-entry
  -sSTANDALONE_WASM=1
  -sFILESYSTEM=0
  -sALLOW_MEMORY_GROWTH=0
  -sINITIAL_MEMORY=4MB
  -sSTACK_SIZE=256KB
  -sERROR_ON_UNDEFINED_SYMBOLS=1)

# The JS, the worklet and the demo are copied next to the wasm, again whenever they change.
set(RESONANT_WEB_COPIED)
foreach(f js/resonant-synth.js js/resonant-processor.js demo/index.html demo/demo.js)
  get_filename_component(name ${f} NAME)
  set(out ${CMAKE_CURRENT_BINARY_DIR}/dist/${name})
  add_custom_command(OUTPUT ${out}
    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/${f} ${out}
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${f}
    VERBATIM)
  list(APPEND RESONANT_WEB_COPIED ${out})
endforeach()
add_custom_target(resonant_web_files ALL DEPENDS ${RESONANT_WEB_COPIED})
