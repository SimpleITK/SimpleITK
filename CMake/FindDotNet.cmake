#
# A CMake Module for finding and using the modern (post .NET Framework) .NET SDK.
#
# The following variables are set:
#   DOTNET_FOUND - set to ON if the dotnet SDK is found
#   DOTNET_USE_FILE - the path to the DotNet use file
#   DOTNET_EXECUTABLE - the path to the "dotnet" command line tool
#   DOTNET_VERSION - the version of the "dotnet" command line tool
#   DOTNET_SDK_VERSIONS - list of installed SDK versions (eg. "8.0.100;9.0.100")
#   DOTNET_TARGET_FRAMEWORKS - list of target framework monikers to build for
#                              (eg. "net8.0;net9.0"), user configurable
#

include(FindPackageHandleStandardArgs)

set(
  DOTNET_TARGET_FRAMEWORKS
  "net8.0;net9.0"
  CACHE STRING
  "Target framework monikers to build the .NET wrapping for."
)
mark_as_advanced(DOTNET_TARGET_FRAMEWORKS)

find_program(DOTNET_EXECUTABLE NAMES dotnet)
mark_as_advanced(DOTNET_EXECUTABLE)

set(DOTNET_SDK_VERSIONS)
if(DOTNET_EXECUTABLE)
  execute_process(
    COMMAND
      "${DOTNET_EXECUTABLE}" --version
    OUTPUT_VARIABLE DOTNET_VERSION
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
  )
  execute_process(
    COMMAND
      "${DOTNET_EXECUTABLE}" --list-sdks
    OUTPUT_VARIABLE _dotnet_list_sdks_output
    ERROR_QUIET
  )
  # each line looks like: "8.0.100 [/usr/local/share/dotnet/sdk]"
  string(REPLACE "\n" ";" _dotnet_list_sdks_lines "${_dotnet_list_sdks_output}")
  foreach(_dotnet_sdk_line ${_dotnet_list_sdks_lines})
    string(
      REGEX MATCH
      "^([0-9]+\\.[0-9]+\\.[0-9]+)"
      _dotnet_sdk_version
      "${_dotnet_sdk_line}"
    )
    if(_dotnet_sdk_version)
      list(APPEND DOTNET_SDK_VERSIONS "${_dotnet_sdk_version}")
    endif()
  endforeach()
  unset(_dotnet_list_sdks_output)
  unset(_dotnet_list_sdks_lines)
  unset(_dotnet_sdk_line)
  unset(_dotnet_sdk_version)
endif()
set(
  DOTNET_SDK_VERSIONS
  "${DOTNET_SDK_VERSIONS}"
  CACHE STRING
  "Installed dotnet SDK versions."
  FORCE
)
mark_as_advanced(DOTNET_SDK_VERSIONS)

# Verify an installed SDK satisfies each requested target framework's major version.
set(DOTNET_MISSING_SDKS)
foreach(_dotnet_tfm ${DOTNET_TARGET_FRAMEWORKS})
  string(REGEX MATCH "net([0-9]+)\\.[0-9]+" _dotnet_tfm_match "${_dotnet_tfm}")
  if(NOT _dotnet_tfm_match)
    continue()
  endif()
  set(_dotnet_tfm_major "${CMAKE_MATCH_1}")
  set(_dotnet_tfm_satisfied FALSE)
  foreach(_dotnet_sdk_version ${DOTNET_SDK_VERSIONS})
    if(_dotnet_sdk_version MATCHES "^${_dotnet_tfm_major}\\.")
      set(_dotnet_tfm_satisfied TRUE)
    endif()
  endforeach()
  if(NOT _dotnet_tfm_satisfied)
    list(APPEND DOTNET_MISSING_SDKS "${_dotnet_tfm}")
  endif()
endforeach()
unset(_dotnet_tfm_match)
unset(_dotnet_tfm_major)
unset(_dotnet_tfm_satisfied)
unset(_dotnet_sdk_version)

if(DOTNET_MISSING_SDKS)
  message(
    WARNING
    "The dotnet SDK(s) for the following target framework(s) were not found: ${DOTNET_MISSING_SDKS}. "
    "Installed SDK versions: \"${DOTNET_SDK_VERSIONS}\"."
  )
endif()

find_package_handle_standard_args(
  DotNet
  REQUIRED_VARS
    DOTNET_EXECUTABLE
  VERSION_VAR DOTNET_VERSION
)

get_filename_component(
  _dotnet_current_list_path
  "${CMAKE_CURRENT_LIST_FILE}"
  PATH
)
set(DOTNET_USE_FILE "${_dotnet_current_list_path}/UseDotNet.cmake")
unset(_dotnet_current_list_path)
