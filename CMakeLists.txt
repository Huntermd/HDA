# CMakeList.txt : Top-level CMake project file, do global configuration
# and include sub-projects here.
#
cmake_minimum_required (VERSION 3.8)

# Enable Hot Reload for MSVC compilers if supported.


project ("HDA")

set(HDX_BUILD_DEV OFF CACHE BOOL "" FORCE)

add_subdirectory(external/hdx)


add_executable (HDA "HDA/PPUTest.cpp" "HDA/HDA.cpp" "HDA/HDA.h" "HDA/ARM7TDMI.cpp" "HDA/ARM7TDMI.h" "HDA/Bus.cpp" "HDA/Bus.h" "HDA/json.hpp" "HDA/encoder.h" "HDA/encoder.cpp" "HDA/ppu.h" "HDA/ppu.cpp" "NRTB/NoRomBinary.cpp" "NRTB/NoRomBinary.h")

target_link_libraries(HDA PRIVATE HDX::HDX)

 target_compile_definitions(HDA PRIVATE
        HDA_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    )

option(HDA_BUILD_TESTS "Build HDA rendering tests" OFF)
if(HDA_BUILD_TESTS)
    enable_testing()
    get_target_property(HDA_SOURCES HDA SOURCES)
    add_executable(HDAWindowTest tests/WindowTest.cpp ${HDA_SOURCES})
    target_include_directories(HDAWindowTest PRIVATE HDA)
    target_link_libraries(HDAWindowTest PRIVATE HDX::HDX)
    target_compile_definitions(HDAWindowTest PRIVATE HDA_TEST_BUILD HDA_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME PPUWindows COMMAND HDAWindowTest)
    add_test(NAME PPURegression COMMAND HDA)
    set_tests_properties(PPURegression PROPERTIES ENVIRONMENT "HDA_PPU_SEED=12345")
endif()
