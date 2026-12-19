cmake_minimum_required(VERSION 3.31)
project(TJG LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
find_package(Threads REQUIRED)

option(TJG_INSTALL "Generate TJG install rules." ON)
option(TJG_TEST "Build TJG tests." OFF)
option(TJG_WERROR "Treat TJG library and test warnings as errors." OFF)

# Keep the tag parser's RGB lookup in sync with the public constant names.
set(tjg_colors_header "${CMAKE_CURRENT_SOURCE_DIR}/include/tjg/color/colors.hpp")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${tjg_colors_header}")
file(STRINGS "${tjg_colors_header}" tjg_rgb_declarations
     REGEX "^[ \t]*static const rgb [a-z][a-z_0-9]*;")
set(tjg_rgb_names "")
foreach (declaration IN LISTS tjg_rgb_declarations)
  string(REGEX MATCH "rgb ([a-z_0-9]+)" match "${declaration}")
  list(APPEND tjg_rgb_names "${CMAKE_MATCH_1}")
endforeach ()
list(SORT tjg_rgb_names)
set(tjg_rgb_entries "")
foreach (name IN LISTS tjg_rgb_names)
  string(APPEND tjg_rgb_entries "  {\"${name}\", rgb::${name}},\n")
endforeach ()
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/TaggedColors.inc"
     CONTENT "${tjg_rgb_entries}")

add_library(tjg STATIC
  src/format.cpp
  src/grapheme.cpp
  src/ostream.cpp
  src/parse_styled_text.cpp
  src/sgr.cpp
  src/styled_text_utilities.cpp
  src/styled_text_value.cpp
  src/strutil.cpp
  src/tagged.cpp
  src/table.cpp
  src/unicode.cpp
  src/unicode_ostream.cpp
  src/unicode_tagged.cpp
  src/unicode_word_wrap.cpp
  src/word_wrap.cpp)
add_library(tjg::tjg ALIAS tjg)
set_target_properties(tjg PROPERTIES OUTPUT_NAME color)
target_compile_features(tjg PUBLIC cxx_std_23)
target_link_libraries(tjg PUBLIC Threads::Threads)
target_include_directories(
  tjg PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
                $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
      PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")

if (MSVC)
  target_compile_definitions(tjg PRIVATE _CRT_SECURE_NO_WARNINGS)
  target_compile_options(tjg PRIVATE /W4)
  if (TJG_WERROR)
    target_compile_options(tjg PRIVATE /WX)
  endif ()
else ()
  target_compile_options(tjg PRIVATE -Wall -Wextra -Wpedantic)
  if (TJG_WERROR)
    target_compile_options(tjg PRIVATE -Werror)
  endif ()
endif ()
if (CMAKE_SYSTEM_NAME STREQUAL "MSYS" AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  target_compile_definitions(tjg PRIVATE _DEFAULT_SOURCE)
endif ()

if (TJG_INSTALL)
  set(TJG_CMAKE_DIR "${CMAKE_INSTALL_LIBDIR}/cmake/tjg")
  configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/color-config.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/tjg-config.cmake"
    INSTALL_DESTINATION "${TJG_CMAKE_DIR}")
  install(
    TARGETS tjg
    EXPORT tjg-targets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    COMPONENT tjg)
  install(
    DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/tjg"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    COMPONENT tjg
    FILES_MATCHING
    PATTERN "*.hpp")
  install(
    EXPORT tjg-targets
    NAMESPACE tjg::
    DESTINATION "${TJG_CMAKE_DIR}"
    COMPONENT tjg)
  install(
    FILES "${CMAKE_CURRENT_BINARY_DIR}/tjg-config.cmake"
    DESTINATION "${TJG_CMAKE_DIR}"
    COMPONENT tjg)
  install(
    FILES "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
          "${CMAKE_CURRENT_SOURCE_DIR}/THIRD-PARTY-NOTICES"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/tjg"
    COMPONENT tjg)
endif ()

if (TJG_TEST)
  if (NOT CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 23)
  elseif (CMAKE_CXX_STANDARD LESS 23)
    message(FATAL_ERROR "TJG tests require C++23 or later")
  endif ()
  enable_testing()
  add_subdirectory(test)
endif ()

if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/support/mkdocs-pages.yml")
  find_package(Python3 QUIET COMPONENTS Interpreter)
  find_program(TJG_DOXYGEN NAMES doxygen)
  if (Python3_Interpreter_FOUND AND TJG_DOXYGEN)
    set(doc_venv "${CMAKE_CURRENT_BINARY_DIR}/doc-venv")
    set(doc_requirements "${CMAKE_CURRENT_SOURCE_DIR}/support/doc-requirements.txt")
    execute_process(
      COMMAND "${Python3_EXECUTABLE}" -c
              "import os; print('Scripts/python.exe' if os.name == 'nt' else 'bin/python')"
      OUTPUT_VARIABLE doc_python_relative
      OUTPUT_STRIP_TRAILING_WHITESPACE
      COMMAND_ERROR_IS_FATAL ANY)
    set(doc_python "${doc_venv}/${doc_python_relative}")
    add_custom_command(
      OUTPUT "${doc_venv}/requirements-installed"
      COMMAND "${Python3_EXECUTABLE}" -m venv "${doc_venv}"
      COMMAND "${doc_python}" -m pip install --require-hashes -r "${doc_requirements}"
      COMMAND "${CMAKE_COMMAND}" -E touch "${doc_venv}/requirements-installed"
      DEPENDS "${doc_requirements}" "${Python3_EXECUTABLE}"
      COMMENT "Installing the pinned guide dependencies"
      VERBATIM)
    add_custom_target(
      doc
      COMMAND
        "${CMAKE_COMMAND}" -E env "PYTHONPATH=support/python"
        "TJG_DOXYGEN=${TJG_DOXYGEN}"
        "TJG_DOXYXML=${CMAKE_CURRENT_BINARY_DIR}/doxyxml"
        "${doc_python}" -m mkdocs build --config-file support/mkdocs-pages.yml
        --site-dir "${CMAKE_CURRENT_BINARY_DIR}/doc-html" --no-directory-urls
      DEPENDS "${doc_venv}/requirements-installed"
      WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
      COMMENT "Building the color guide"
      VERBATIM)
  else ()
    message(STATUS "Target 'doc' requires Python 3 and Doxygen")
  endif ()
endif ()
