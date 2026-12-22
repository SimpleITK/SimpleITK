add_executable(SyNImageRegistrationMethod SyNImageRegistrationMethod.cxx)
target_link_libraries(SyNImageRegistrationMethod ${SimpleITK_LIBRARIES})

if(NOT BUILD_TESTING)
  return()
endif()

sitk_add_test(
  NAME CXX.Example.SyNImageRegistrationMethod
  COMMAND
    $<TARGET_FILE:SyNImageRegistrationMethod>
    DATA{${SimpleITK_DATA_ROOT}/Input/BrainProtonDensitySliceBorder20.png}
    DATA{${SimpleITK_DATA_ROOT}/Input/BrainProtonDensitySliceBSplined10.png}
    ${SimpleITK_TEST_OUTPUT_DIR}/SyNImageRegistrationMethod.hdf5
)

sitk_add_python_test(
  Example.SyNImageRegistrationMethod
  "${CMAKE_CURRENT_SOURCE_DIR}/SyNImageRegistrationMethod.py"
  DATA{${SimpleITK_DATA_ROOT}/Input/BrainProtonDensitySliceBorder20.png}
  DATA{${SimpleITK_DATA_ROOT}/Input/BrainProtonDensitySliceBSplined10.png}
  ${SimpleITK_TEST_OUTPUT_DIR}/PythonSyNImageRegistrationMethod.hdf5
)
