cmake_minimum_required (VERSION 3.20)

if (POLICY CMP0141 AND NOT "$ENV{VSCMD_ARG_TGT_ARCH}" STREQUAL "arm64")
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("custom-vector")

add_executable (custom-vector "main.cpp" "vector.h")

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET custom-vector PROPERTY CXX_STANDARD 20)
endif()

add_compile_definitions(_DISABLE_VECTOR_ANNOTATION _DISABLE_STRING_ANNOTATION _DISABLE_OPTIONAL_ANNOTATION)

include(FetchContent)
FetchContent_Declare(
  Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG v3.5.2
)
FetchContent_MakeAvailable(Catch2)

add_executable (vector_tests "tests/vector_tests.cpp" "vector.h")
set_property(TARGET vector_tests PROPERTY CXX_STANDARD 20)
target_include_directories(vector_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(vector_tests PRIVATE Catch2::Catch2WithMain)

if (MSVC)
  target_compile_options(vector_tests PRIVATE /fsanitize=address)
  target_compile_options(vector_tests PRIVATE /W4)
endif()

include(CTest)
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(vector_tests DISCOVERY_MODE PRE_TEST)