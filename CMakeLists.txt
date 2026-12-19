# CMakeList.txt : Top-level CMake project file, do global configuration
# and include sub-projects here.
#
cmake_minimum_required (VERSION 3.8)

# Enable Hot Reload for MSVC compilers if supported.


project ("HDA")


add_executable (HDA "HDA/HDA.cpp" "HDA/HDA.h" "HDA/ARM7TDMI.cpp" "HDA/ARM7TDMI.h" "HDA/Bus.cpp" "HDA/Bus.h" "HDA/json.hpp" "HDA/encoder.h" "HDA/encoder.cpp" "HDA/ppu.h" "HDA/ppu.cpp")


