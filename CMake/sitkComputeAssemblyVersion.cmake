#
# Computes a 4-part "major.minor.build.revision" assembly version suitable for
# a C#/.NET AssemblyVersionAttribute, derived from the SimpleITK_VERSION_*
# variables defined in Version.cmake. Each component must fit in an unsigned
# 16-bit integer (see
# https://learn.microsoft.com/dotnet/api/system.reflection.assemblyversionattribute).
#
# Shared between Wrapping/CSharp and Wrapping/dotnet so the (non-obvious)
# bit-packing of POST/DEV/PATCH/TWEAK into build/revision does not drift
# between the two independent wrapping languages.
#
function(sitk_compute_assembly_version out_var)
  set(_build 0)
  if(
    DEFINED
      SimpleITK_VERSION_POST
    AND
      NOT
        "${SimpleITK_VERSION_POST}"
          STREQUAL
          ""
  )
    math(EXPR _build "${SimpleITK_VERSION_POST}")
  elseif(
    DEFINED
      SimpleITK_VERSION_DEV
    AND
      NOT
        "${SimpleITK_VERSION_DEV}"
          STREQUAL
          ""
  )
    math(EXPR _build "32768+${SimpleITK_VERSION_DEV}")
  endif()
  if(_build GREATER 65535)
    message(
      WARNING
      "Assembly build component overflowed, setting to 65535 instead of ${_build}."
    )
    set(_build 65535)
  endif()

  set(_revision 0)
  if(DEFINED SimpleITK_VERSION_PATCH)
    math(EXPR _revision "${SimpleITK_VERSION_PATCH}<<8")
    if(DEFINED SimpleITK_VERSION_TWEAK)
      math(EXPR _revision "${_revision}+${SimpleITK_VERSION_TWEAK}")
    endif()
  endif()
  if(_revision GREATER 65535)
    message(
      WARNING
      "Assembly revision component overflowed, setting to 65535 instead of ${_revision}."
    )
    set(_revision 65535)
  endif()

  set(
    ${out_var}
    "${SimpleITK_VERSION_MAJOR}.${SimpleITK_VERSION_MINOR}.${_build}.${_revision}"
    PARENT_SCOPE
  )
endfunction()
