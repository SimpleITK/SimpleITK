# Patches the Elastix source tree to compile with -Wa,-mbig-obj on MinGW GCC.
#
# GNU as exceeds the COFF section limit on elxComponentLoader.cxx, and
# Elastix only enables the equivalent of MSVC's /bigobj for MSVC. Clang
# emits big-obj COFF automatically, so only the GNU compiler needs the flag.
#
# Usage: cmake -DELASTIX_SOURCE_DIR=<elastix source> -P <this file>
#
# The patch is idempotent, and is skipped when Elastix already handles
# -mbig-obj.

if(NOT ELASTIX_SOURCE_DIR)
  message(FATAL_ERROR "ELASTIX_SOURCE_DIR must be specified.")
endif()

set(_elastix_cmakelists "${ELASTIX_SOURCE_DIR}/CMakeLists.txt")
file(READ "${_elastix_cmakelists}" _content)

if(_content MATCHES "mbig-obj")
  return()
endif()

# The compile option must be added before the Elastix targets are defined.
set(_anchor "add_subdirectory(Common)")
string(FIND "${_content}" "${_anchor}" _anchor_pos)
if(_anchor_pos EQUAL -1)
  message(
    FATAL_ERROR
    "Unable to patch Elastix: '${_anchor}' not found in ${_elastix_cmakelists}."
  )
endif()

set(
  _patch
  "if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL \"GNU\")
  add_compile_options(-Wa,-mbig-obj)
endif()

"
)

string(SUBSTRING "${_content}" 0 ${_anchor_pos} _head)
string(SUBSTRING "${_content}" ${_anchor_pos} -1 _tail)
file(WRITE "${_elastix_cmakelists}" "${_head}${_patch}${_tail}")
