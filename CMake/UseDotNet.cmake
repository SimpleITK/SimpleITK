#
# A CMake Module for using the modern (post .NET Framework) .NET SDK.
#
# The following global variables are assumed to exist:
#   DOTNET_SOURCE_DIRECTORY - path to the generated C# sources (SWIG output)
#   DOTNET_BINARY_DIRECTORY - path to place the generated csproj/build output
#
# The following variables are set:
#   DOTNET_CONFIGURATION - the MSBuild configuration used ("Debug" or "Release")
#   DOTNET_TEST_TARGET_FRAMEWORK - the single TFM that test/example executables
#                                  are compiled and run against
#   DOTNET_INTERPRETER - command used to run a built managed assembly
#
# The following macros are defined:
#   DOTNET_ADD_LIBRARY( name [sources...] ) - build a multi-targeted managed
#     library via an SDK-style csproj and "dotnet build". Sets
#     DOTNET_<name>_OUTPUT_DIRECTORY to "<DOTNET_BINARY_DIRECTORY>/bin/<DOTNET_CONFIGURATION>",
#     which contains one subdirectory per target framework.
#   DOTNET_ADD_EXECUTABLE( name managed_dll [sources...] ) - compile a single
#     standalone executable assembly directly with csc (no csproj), referencing
#     the given managed library. This avoids generating a csproj per
#     test/example, matching the legacy CSHARP_ADD_PROJECT compile-one-file
#     model. A companion "<name>.runtimeconfig.json" is generated so the
#     result can be run with "dotnet <name>.dll".
#

if(NOT DOTNET_EXECUTABLE)
  message(WARNING "A dotnet SDK executable was not found on your system")
endif()

# Cached (not plain `set()`) so these remain visible from sibling directory scopes
# (e.g. Testing/Unit/dotnet, Examples/dotnet), which do not inherit variables set
# here in Wrapping/dotnet's scope -- only cache variables are globally visible.
if(NOT CMAKE_BUILD_TYPE OR CMAKE_BUILD_TYPE MATCHES "^Debug$")
  set(DOTNET_CONFIGURATION "Debug" CACHE INTERNAL "")
else()
  set(DOTNET_CONFIGURATION "Release" CACHE INTERNAL "")
endif()

if(NOT DOTNET_TEST_TARGET_FRAMEWORK)
  list(GET DOTNET_TARGET_FRAMEWORKS 0 _dotnet_test_tfm_default)
  set(
    DOTNET_TEST_TARGET_FRAMEWORK
    "${_dotnet_test_tfm_default}"
    CACHE STRING
    "Single target framework that test/example executables are compiled and run against."
  )
endif()

set(DOTNET_INTERPRETER "${DOTNET_EXECUTABLE}" CACHE INTERNAL "")

get_filename_component(
  _dotnet_current_list_dir
  "${CMAKE_CURRENT_LIST_FILE}"
  DIRECTORY
)
set(DOTNET_CMAKE_MODULE_DIR "${_dotnet_current_list_dir}" CACHE INTERNAL "")
get_filename_component(_dotnet_root_dir "${DOTNET_EXECUTABLE}" DIRECTORY)
set(DOTNET_ROOT_DIR "${_dotnet_root_dir}" CACHE INTERNAL "")

# Locate the Roslyn csc.dll shipped inside the SDK, used by DOTNET_ADD_EXECUTABLE
# for direct single-file compiles (Option 3: no csproj generated per test).
function(_dotnet_find_csc_compiler out_var)
  file(GLOB _csc_candidates "${DOTNET_ROOT_DIR}/sdk/*/Roslyn/bincore/csc.dll")
  if(NOT _csc_candidates)
    message(
      FATAL_ERROR
      "Unable to locate csc.dll under the dotnet SDK installation: ${_dotnet_root_dir}"
    )
  endif()
  # lexicographic sort is sufficient since SDK feature-band directories are same-width
  list(SORT _csc_candidates)
  list(GET _csc_candidates -1 _csc_latest)
  set(${out_var} "${_csc_latest}" PARENT_SCOPE)
endfunction()

# Locate the reference assemblies for a given TFM, needed because raw csc
# invocations do not get the implicit reference resolution that "dotnet build" provides.
function(_dotnet_find_ref_assemblies tfm out_var)
  file(
    GLOB _ref_dirs
    "${DOTNET_ROOT_DIR}/packs/Microsoft.NETCore.App.Ref/*/ref/${tfm}"
  )
  if(NOT _ref_dirs)
    message(
      FATAL_ERROR
      "Unable to locate ${tfm} reference assemblies under the dotnet SDK installation: ${DOTNET_ROOT_DIR}"
    )
  endif()
  list(SORT _ref_dirs)
  list(GET _ref_dirs -1 _ref_dir_latest)
  file(GLOB _ref_dlls "${_ref_dir_latest}/*.dll")
  set(${out_var} "${_ref_dlls}" PARENT_SCOPE)
endfunction()

# Resolve a mixed list of literal source paths and glob patterns into a sorted file list.
function(_dotnet_resolve_sources out_var)
  set(_sources)
  foreach(_it ${ARGN})
    if(_it MATCHES "[*]")
      file(GLOB _glob ${_it})
      list(APPEND _sources ${_glob})
    else()
      list(APPEND _sources ${_it})
    endif()
  endforeach()
  list(SORT _sources)
  set(${out_var} "${_sources}" PARENT_SCOPE)
endfunction()

macro(DOTNET_ADD_LIBRARY name)
  _dotnet_resolve_sources(_dotnet_lib_sources ${ARGN})

  set(_dotnet_lib_compile_items "")
  foreach(_dotnet_lib_src ${_dotnet_lib_sources})
    string(
      APPEND
      _dotnet_lib_compile_items
      "    <Compile Include=\"${_dotnet_lib_src}\" />\n"
    )
  endforeach()

  set(DOTNET_LIBRARY_NAME "${name}")
  set(DOTNET_LIBRARY_COMPILE_ITEMS "${_dotnet_lib_compile_items}")
  set(_dotnet_lib_csproj "${DOTNET_BINARY_DIRECTORY}/${name}.csproj")
  configure_file(
    "${DOTNET_CMAKE_MODULE_DIR}/UseDotNet.ManagedLibrary.csproj.in"
    "${_dotnet_lib_csproj}"
    @ONLY
  )

  set(_dotnet_lib_byproducts)
  foreach(_dotnet_lib_tfm ${DOTNET_TARGET_FRAMEWORKS})
    list(
      APPEND
      _dotnet_lib_byproducts
      "${DOTNET_BINARY_DIRECTORY}/bin/${DOTNET_CONFIGURATION}/${_dotnet_lib_tfm}/${name}.dll"
    )
  endforeach()

  add_custom_command(
    OUTPUT
      ${_dotnet_lib_byproducts}
    COMMAND
      "${DOTNET_EXECUTABLE}" build "${_dotnet_lib_csproj}" -c
      "${DOTNET_CONFIGURATION}" --nologo
    WORKING_DIRECTORY "${DOTNET_BINARY_DIRECTORY}"
    DEPENDS
      ${_dotnet_lib_sources}
      "${_dotnet_lib_csproj}"
    COMMENT "Building .NET library ${name} (${DOTNET_TARGET_FRAMEWORKS})"
    VERBATIM
  )
  add_custom_target(${name} ALL DEPENDS ${_dotnet_lib_byproducts})

  set(
    DOTNET_${name}_OUTPUT_DIRECTORY
    "${DOTNET_BINARY_DIRECTORY}/bin/${DOTNET_CONFIGURATION}"
  )

  # Test/example executables are compiled directly with csc (Option 3, no csproj)
  # and rely on .NET's default same-directory assembly probing (no .deps.json is
  # generated for a raw csc build), so copy the test-TFM dll next to them once here
  # rather than duplicating this copy in every DOTNET_ADD_EXECUTABLE call.
  set(
    _dotnet_lib_test_tfm_dll
    "${DOTNET_BINARY_DIRECTORY}/bin/${DOTNET_CONFIGURATION}/${DOTNET_TEST_TARGET_FRAMEWORK}/${name}.dll"
  )
  set(_dotnet_lib_flat_copy "${DOTNET_BINARY_DIRECTORY}/${name}.dll")
  add_custom_command(
    TARGET ${name}
    POST_BUILD
    COMMAND
      "${CMAKE_COMMAND}" -E copy_if_different "${_dotnet_lib_test_tfm_dll}"
      "${_dotnet_lib_flat_copy}"
    BYPRODUCTS
      "${_dotnet_lib_flat_copy}"
    COMMENT
      "Copying ${name}.dll (${DOTNET_TEST_TARGET_FRAMEWORK}) next to test/example executables"
  )
endmacro()

macro(DOTNET_ADD_EXECUTABLE name managed_dll)
  _dotnet_find_csc_compiler(_dotnet_exe_csc)
  _dotnet_find_ref_assemblies("${DOTNET_TEST_TARGET_FRAMEWORK}" _dotnet_exe_refs)
  _dotnet_resolve_sources(_dotnet_exe_sources ${ARGN})

  set(_dotnet_exe_reference_args)
  foreach(_dotnet_exe_ref ${_dotnet_exe_refs})
    list(APPEND _dotnet_exe_reference_args "-reference:${_dotnet_exe_ref}")
  endforeach()
  list(APPEND _dotnet_exe_reference_args "-reference:${managed_dll}")

  set(_dotnet_exe_output "${DOTNET_BINARY_DIRECTORY}/${name}.dll")
  set(
    _dotnet_exe_runtimeconfig
    "${DOTNET_BINARY_DIRECTORY}/${name}.runtimeconfig.json"
  )

  # the managed library's flat same-directory copy (see DOTNET_ADD_LIBRARY) must
  # exist before this executable can run, though it is not this command's output
  get_filename_component(_dotnet_exe_managed_name "${managed_dll}" NAME)
  set(
    _dotnet_exe_managed_copy
    "${DOTNET_BINARY_DIRECTORY}/${_dotnet_exe_managed_name}"
  )

  string(
    REGEX REPLACE
    "^net"
    ""
    DOTNET_RUNTIMECONFIG_VERSION
    "${DOTNET_TEST_TARGET_FRAMEWORK}"
  )
  set(DOTNET_RUNTIMECONFIG_VERSION "${DOTNET_RUNTIMECONFIG_VERSION}.0")
  set(DOTNET_RUNTIMECONFIG_TFM "${DOTNET_TEST_TARGET_FRAMEWORK}")
  configure_file(
    "${DOTNET_CMAKE_MODULE_DIR}/UseDotNet.runtimeconfig.json.in"
    "${_dotnet_exe_runtimeconfig}"
    @ONLY
  )

  add_custom_command(
    OUTPUT
      "${_dotnet_exe_output}"
    COMMAND
      "${DOTNET_EXECUTABLE}" exec "${_dotnet_exe_csc}" -nologo -target:exe
      -out:"${_dotnet_exe_output}" ${_dotnet_exe_reference_args}
      ${_dotnet_exe_sources}
    WORKING_DIRECTORY "${DOTNET_BINARY_DIRECTORY}"
    DEPENDS
      ${_dotnet_exe_sources}
      "${managed_dll}"
      "${_dotnet_exe_managed_copy}"
    COMMENT
      "Compiling .NET executable ${name} (${DOTNET_TEST_TARGET_FRAMEWORK}, direct csc invocation)"
    VERBATIM
  )
  add_custom_target(
    ${name}
    ALL
    DEPENDS
      "${_dotnet_exe_output}"
      "${_dotnet_exe_runtimeconfig}"
  )
endmacro()
