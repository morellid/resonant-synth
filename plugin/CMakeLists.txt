# Thin JUCE wrapper around the core: VST3 and Standalone everywhere, AU on macOS.
# This directory links JUCE and is AGPLv3 (see plugin/LICENSE); the core is MIT.
set(FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND FORMATS AU)
endif()

option(RESONANT_COPY_PLUGIN "Copy the plugin into the system plug-in folder after building" OFF)

juce_add_plugin(ResonantSynth
  PRODUCT_NAME "Resonant Synth"
  COMPANY_NAME "Controtempo"
  BUNDLE_ID "it.controtempo.resonantsynth"
  PLUGIN_MANUFACTURER_CODE Ctmp
  PLUGIN_CODE Rsnt
  FORMATS ${FORMATS}
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  VST3_CATEGORIES Instrument Synth
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  COPY_PLUGIN_AFTER_BUILD ${RESONANT_COPY_PLUGIN})

target_sources(ResonantSynth PRIVATE Processor.cpp)
target_compile_definitions(ResonantSynth PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ResonantSynth
  PRIVATE resonant_core juce::juce_audio_utils juce::juce_audio_processors
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
