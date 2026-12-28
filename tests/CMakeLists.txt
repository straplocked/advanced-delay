# Headless unit tests. Links the plugin's shared-code static library so tests
# exercise exactly the code that ships in the plugin formats.
add_executable(AdvancedDelayTests
    TestMain.cpp
    DelayTests.cpp
    TailTests.cpp
    ProcessorTests.cpp
    ConformanceTests.cpp
)

# The shared-code library links JUCE modules privately; borrow its include
# paths and definitions instead of re-adding the module sources here.
target_include_directories(AdvancedDelayTests PRIVATE
    "${CMAKE_SOURCE_DIR}/source"
    $<TARGET_PROPERTY:AdvancedDelay,INCLUDE_DIRECTORIES>)
target_compile_definitions(AdvancedDelayTests PRIVATE
    $<TARGET_PROPERTY:AdvancedDelay,COMPILE_DEFINITIONS>)

target_link_libraries(AdvancedDelayTests
    PRIVATE
        AdvancedDelay
        pfs_test
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

target_compile_definitions(AdvancedDelayTests PRIVATE JUCE_UNIT_TESTS=1)

add_test(NAME AdvancedDelayTests COMMAND AdvancedDelayTests)

# Documentation screenshot host: opens the real editor in a window and runs the
# processor on a synthetic loop. Not a test; used by tools/capture_screenshots.sh.
add_executable(AdvancedDelayDocShotHost DocShotHost.cpp)
target_include_directories(AdvancedDelayDocShotHost PRIVATE
    $<TARGET_PROPERTY:AdvancedDelay,INCLUDE_DIRECTORIES>)
target_compile_definitions(AdvancedDelayDocShotHost PRIVATE
    $<TARGET_PROPERTY:AdvancedDelay,COMPILE_DEFINITIONS>)
target_link_libraries(AdvancedDelayDocShotHost PRIVATE AdvancedDelay)
