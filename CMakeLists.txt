cmake_minimum_required(VERSION 3.20)

project(UCSX
    VERSION 1.0.0
    DESCRIPTION "UCS-X: Extended Unicode implemented on the Unicodoid SDK"
    LANGUAGES C
)

option(UCSX_BUILD_TESTS "Build the UCS-X test suites" ON)
option(UCSX_BUILD_TOOLS "Build the UCS-X command-line tools" ON)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# The Unicodoid SDK is the foundation.  Build only the C library.
set(UNICODOID_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(UNICODOID_BUILD_CPP OFF CACHE BOOL "" FORCE)
add_subdirectory(sdk/unicodoid/clike unicodoid)

add_library(ucsx STATIC
    src/ucsx_alloc.c
    src/ucsx_uint.c
    src/ucsx_space.c
    src/ucsx_stability.c
    src/ucsx_reports.c
    src/ucsx_utf8.c
    src/ucsx_utf16.c
    src/ucsx_utf32.c
    src/ucsx_codec.c
    src/ucsx_convert.c
    src/ucsx_font.c
    src/ucsx_icux.c
    src/ucsx_systems.c
    src/ucsx_properties.c
    src/ucsx_uax9_bidi.c
    src/ucsx_uax14_linebreak.c
    src/ucsx_uax15_normalization.c
    src/ucsx_uax29_segmentation.c
    src/ucsx_uax31_identifiers.c
    src/ucsx_uax34_named_sequences.c
    src/ucsx_uax42_ucd_xml.c
    src/ucsx_uax50_vtl.c
    src/ucsx_utr17_encoding_model.c
    src/ucsx_utr25_mathematics.c
    src/ucsx_utr33_conformance.c
    src/ucsx_utr59_east_asian_spacing.c
    src/ucsx_uts10_collation.c
    src/ucsx_uts18_regex.c
    src/ucsx_uts35_cldr.c
    src/ucsx_uts35_cldr/cldr_core.c
    src/ucsx_uts35_cldr/cldr_numbers.c
    src/ucsx_uts35_cldr/cldr_dates.c
    src/ucsx_uts35_cldr/cldr_collation.c
    src/ucsx_uts35_cldr/cldr_general.c
    src/ucsx_uts35_cldr/cldr_keyboards.c
    src/ucsx_uts35_cldr/cldr_messageformat.c
    src/ucsx_uts35_cldr/cldr_person_names.c
    src/ucsx_uts35_cldr/cldr_supplemental.c
    src/ucsx_uts39_security.c
    src/ucsx_uts55_source_code.c
    src/ucsx_uts58_links.c
    src/ucsx_uts61_set_notation.c
)
add_library(UCSX::ucsx ALIAS ucsx)

target_include_directories(ucsx
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(ucsx PUBLIC unicodoid)

if(UCSX_BUILD_TOOLS)
    add_executable(ucsxconv tools/ucsxconv.c)
    target_link_libraries(ucsxconv PRIVATE ucsx)
endif()

if(UCSX_BUILD_TESTS)
    enable_testing()

    function(ucsx_add_test name source)
        add_executable(${name} ${source})
        target_link_libraries(${name} PRIVATE ucsx)
        target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
        add_test(NAME ${name} COMMAND ${name})
    endfunction()

    ucsx_add_test(test_ucsx_uint tests/test_ucsx_uint.c)
    ucsx_add_test(test_ucsx_space tests/test_ucsx_space.c)
    ucsx_add_test(test_ucsx_stability tests/test_ucsx_stability.c)
    ucsx_add_test(test_ucsx_utf8 tests/test_ucsx_utf8.c)
    ucsx_add_test(test_ucsx_utf16 tests/test_ucsx_utf16.c)
    ucsx_add_test(test_ucsx_utf32 tests/test_ucsx_utf32.c)
    ucsx_add_test(test_ucsx_codec tests/test_ucsx_codec.c)
    ucsx_add_test(test_ucsx_vectors tests/test_ucsx_vectors.c)
    ucsx_add_test(test_ucsx_convert tests/test_ucsx_convert.c)
    ucsx_add_test(test_ucsx_font tests/test_ucsx_font.c)
    ucsx_add_test(test_ucsx_properties tests/test_ucsx_properties.c)
    ucsx_add_test(test_ucsx_algorithms tests/test_ucsx_algorithms.c)
    ucsx_add_test(test_ucsx_sdk tests/test_ucsx_sdk.c)
endif()

include(GNUInstallDirs)
install(TARGETS ucsx
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
