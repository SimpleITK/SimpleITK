#
# DotNet Packaging
#
# Produces a per-RID intermediate staging zip laid out following NuGet
# conventions (runtimes/<rid>/native, lib/<tfm>). A separate CI "combine" job
# merges the per-RID zips from every platform build into a single multi-RID
# .nupkg via "dotnet pack" -- that step cannot run from a single-platform
# CMake build.
#

if(NOT DEFINED SimpleITK_DOTNET_RID)
  if(MSVC)
    if(CMAKE_CL_64)
      set(SimpleITK_DOTNET_RID "win-x64")
    else()
      set(SimpleITK_DOTNET_RID "win-x86")
    endif()
  elseif(APPLE)
    if(
      CMAKE_OSX_ARCHITECTURES
        MATCHES
        "arm64"
      OR
        CMAKE_SYSTEM_PROCESSOR
          MATCHES
          "arm64"
    )
      set(SimpleITK_DOTNET_RID "osx-arm64")
    else()
      set(SimpleITK_DOTNET_RID "osx-x64")
    endif()
  elseif(UNIX)
    set(SimpleITK_DOTNET_RID "linux-x64")
  else()
    set(SimpleITK_DOTNET_RID "unknown")
  endif()
endif()

set(
  DOTNET_PACKAGE_STAGE_DIR
  "SimpleITK-${SimpleITK_VERSION}-DotNet-${SimpleITK_DOTNET_RID}"
)

add_custom_target(
  dist.DotNet
  COMMENT "Creating DotNet package ${DOTNET_PACKAGE_STAGE_DIR}.zip"
  DEPENDS
    SimpleITKDotNetManaged
)

add_custom_command(
  TARGET dist.DotNet
  PRE_BUILD
  COMMAND
    ${CMAKE_COMMAND} -E remove_directory "${DOTNET_PACKAGE_STAGE_DIR}"
  COMMAND
    ${CMAKE_COMMAND} -E make_directory
    "${DOTNET_PACKAGE_STAGE_DIR}/runtimes/${SimpleITK_DOTNET_RID}/native"
  COMMENT "Creating DotNet staging directory..."
)

add_custom_command(
  TARGET dist.DotNet
  POST_BUILD
  COMMAND
    ${CMAKE_COMMAND} -E copy_if_different
    "$<TARGET_FILE:${SWIG_MODULE_SimpleITKDotNetNative_TARGET_NAME}>"
    "${DOTNET_PACKAGE_STAGE_DIR}/runtimes/${SimpleITK_DOTNET_RID}/native/"
  COMMENT "Copying native library to DotNet stage..."
)

# managed assembly is architecture independent, but is still staged per-RID
# build; the combine step de-duplicates identical "lib/<tfm>" content.
foreach(_dotnet_tfm ${DOTNET_TARGET_FRAMEWORKS})
  add_custom_command(
    TARGET dist.DotNet
    POST_BUILD
    COMMAND
      ${CMAKE_COMMAND} -E make_directory
      "${DOTNET_PACKAGE_STAGE_DIR}/lib/${_dotnet_tfm}"
    COMMAND
      ${CMAKE_COMMAND} -E copy_if_different
      "${DOTNET_SimpleITKDotNetManaged_OUTPUT_DIRECTORY}/${_dotnet_tfm}/SimpleITKDotNetManaged.dll"
      "${DOTNET_PACKAGE_STAGE_DIR}/lib/${_dotnet_tfm}/"
    COMMENT "Copying ${_dotnet_tfm} managed assembly to DotNet stage..."
  )
endforeach()

foreach(_f ${SimpleITK_DOC_FILES})
  add_custom_command(
    TARGET dist.DotNet
    POST_BUILD
    COMMAND
      ${CMAKE_COMMAND} -E copy_if_different "${_f}"
      "${DOTNET_PACKAGE_STAGE_DIR}/"
    COMMENT "Copying ${_f} to DotNet stage..."
  )
endforeach()

add_custom_command(
  TARGET dist.DotNet
  POST_BUILD
  COMMAND
    ${CMAKE_COMMAND} -E tar cf "${DOTNET_PACKAGE_STAGE_DIR}.zip" --format=zip
    "${DOTNET_PACKAGE_STAGE_DIR}"
  COMMENT "Packaging DotNet distribution (intermediate, per-RID)..."
)

add_dependencies(dist dist.DotNet)
