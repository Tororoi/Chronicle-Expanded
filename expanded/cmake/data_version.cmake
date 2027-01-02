# The data builders' fingerprint, expanded/data/data_version.hpp's kExpandedDataVersion: a hash of their sources (line
# endings aside), which a data directory is stamped with when they build into it (expanded/data/data.hpp). CMake
# configures again when one of them changes, is added or is removed.
include_guard(GLOBAL)
if(NOT DEFINED EXPANDED_GENERATED_DIR)
    set(EXPANDED_GENERATED_DIR ${CMAKE_BINARY_DIR}/expanded_generated)
endif()
file(GLOB_RECURSE expanded_data_builders CONFIGURE_DEPENDS
    ${EXPANDED_DIR}/src/data/*.cpp ${EXPANDED_DIR}/include/expanded/data/*.hpp)
list(SORT expanded_data_builders)
set(expanded_data_digest "")
foreach(builder IN LISTS expanded_data_builders)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${builder})
    file(READ ${builder} builder_text)
    string(REPLACE "\r\n" "\n" builder_text "${builder_text}")
    string(SHA256 builder_hash "${builder_text}")
    file(RELATIVE_PATH builder_path ${EXPANDED_DIR} ${builder})
    string(APPEND expanded_data_digest "${builder_path} ${builder_hash}\n")
endforeach()

# The models of the fish Expanded adds (expanded/data/added_fish_models.hpp), as one header; they count in the fingerprint too.
set(added_fish_packs "")
foreach(fish Manbo Opah FlapFlap Pupfish Ika Tuna MoonRay SkeletonGarayan)
    string(TOLOWER ${fish} fish_file)
    set(FISH_PACK ${EXPANDED_DIR}/resources/${fish_file}.chr)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${FISH_PACK})
    file(READ ${FISH_PACK} fish_hex HEX)
    string(REGEX REPLACE "(..)" "0x\\1," fish_bytes "${fish_hex}")
    string(APPEND added_fish_packs "inline constexpr unsigned char k${fish}Pack[] = {${fish_bytes}};\n")
    file(SHA256 ${FISH_PACK} fish_hash)
    string(APPEND expanded_data_digest "resources/${fish_file}.chr ${fish_hash}\n")
endforeach()
file(CONFIGURE OUTPUT ${EXPANDED_GENERATED_DIR}/expanded/data/added_fish_packs.hpp
    CONTENT "#pragma once\nnamespace expanded {\n${added_fish_packs}}\n")

string(SHA256 expanded_data_version "${expanded_data_digest}")
string(SUBSTRING ${expanded_data_version} 0 16 expanded_data_version)
file(CONFIGURE OUTPUT ${EXPANDED_GENERATED_DIR}/expanded/data/data_version.hpp
    CONTENT "#pragma once\n#include <string_view>\nnamespace expanded {\ninline constexpr std::string_view kExpandedDataVersion = \"${expanded_data_version}\";\n}\n")
