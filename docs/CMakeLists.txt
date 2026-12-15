cmake_minimum_required(VERSION 3.16.3...3.31.0 FATAL_ERROR)

project(SimpleITKSphinx-Data LANGUAGES NONE)

set(SimpleITK_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")
list(INSERT CMAKE_MODULE_PATH 0 "${SimpleITK_SOURCE_DIR}/CMake")

# Use ExternalData module to either download data to get from local
# data store.
include(sitkExternalData)

# The notebook data is also mirrored in the SimpleITK-Notebooks S3 bucket, so
# this store is only added for the documentation build.
list(
  APPEND
  ExternalData_URL_TEMPLATES
  "https://s3.amazonaws.com/simpleitk/public/notebooks/%(algo)/%(hash)"
)

set(_target "SimpleITKSphinx-Data")
set(_algo "sha512")

# Directories holding "<name>.sha512" content links; the data is placed next
# to its link.
set(
  _data_dirs
  images
  source/notebooks/Data
)

foreach(_dir ${_data_dirs})
  file(
    GLOB_RECURSE data_links
    RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/${_dir}/*.${_algo}"
  )

  foreach(link ${data_links})
    string(REGEX REPLACE "\\.${_algo}$" "" link ${link})
    get_filename_component(_output_path "${link}" DIRECTORY)
    set(_output_path "${CMAKE_CURRENT_SOURCE_DIR}/${_output_path}/")

    ExternalData_Expand_Arguments(
      "${_target}"
      data_location
      DATA{${link}}
    )

    if(link MATCHES "\\.zip$")
      # Archives are extracted into a directory named after the archive.
      string(REGEX REPLACE "\\.zip$" "" _archive_dir "${link}")
      get_filename_component(_archive_dir "${_archive_dir}" NAME)
      set(
        COPY_DATA_COMMAND
        ${COPY_DATA_COMMAND}
        COMMAND
        ${CMAKE_COMMAND}
        -E
        make_directory
        "${_output_path}${_archive_dir}"
        COMMAND
        ${CMAKE_COMMAND}
        -E
        chdir
        "${_output_path}${_archive_dir}"
        ${CMAKE_COMMAND}
        -E
        tar
        xf
        ${data_location}
      )
    else()
      set(
        COPY_DATA_COMMAND
        ${COPY_DATA_COMMAND}
        COMMAND
        ${CMAKE_COMMAND}
        -E
        copy
        ${data_location}
        "${_output_path}"
      )
    endif()
  endforeach()
endforeach()

ExternalData_Add_Target("${_target}")

add_custom_command(TARGET "${_target}" POST_BUILD ${COPY_DATA_COMMAND})
