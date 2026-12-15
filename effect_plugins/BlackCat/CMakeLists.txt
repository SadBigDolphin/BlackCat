juce_add_plugin(BlackCat
    VERSION 0.1.1
    COMPANY_NAME "Melancholy Dolphin"
    BUNDLE_ID com.melancholydolphin.blackcat
    PLUGIN_MANUFACTURER_CODE Mdph
    PLUGIN_CODE BcDt
    PRODUCT_NAME "Black Cat"
    FORMATS VST3 Standalone
    VST3_CATEGORIES Fx Distortion
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(BlackCat PRIVATE Source/Processor.cpp Source/Processor.h
    Source/Drive.h Source/Editor.cpp Source/Cat.h)
target_compile_features(BlackCat PRIVATE cxx_std_20)
target_compile_definitions(BlackCat PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(BlackCat PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags)

option(BLACK_CAT_TESTS "Build Black Cat VST3 and editor checks" OFF)
if(BLACK_CAT_TESTS)
    add_executable(BlackCatChecks Tests/Checks.cpp)
    target_compile_features(BlackCatChecks PRIVATE cxx_std_20)
    target_link_libraries(BlackCatChecks PRIVATE BlackCat)
    target_include_directories(BlackCatChecks PRIVATE $<TARGET_PROPERTY:BlackCat,INCLUDE_DIRECTORIES>)
    target_compile_definitions(BlackCatChecks PRIVATE $<TARGET_PROPERTY:BlackCat,COMPILE_DEFINITIONS>)

    juce_add_console_app(BlackCatHost VERSION 0.1.0 PRODUCT_NAME "BlackCatHost")
    target_sources(BlackCatHost PRIVATE Tests/Host.cpp)
    target_compile_features(BlackCatHost PRIVATE cxx_std_20)
    target_compile_definitions(BlackCatHost PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(BlackCatHost PRIVATE juce::juce_audio_processors juce::juce_audio_formats
        juce::juce_recommended_config_flags)
endif()

if(MSVC)
    foreach(t BlackCat BlackCatChecks BlackCatHost)
        if(TARGET ${t})
            target_compile_options(${t} PRIVATE /MP5 /utf-8)
        endif()
    endforeach()
endif()
