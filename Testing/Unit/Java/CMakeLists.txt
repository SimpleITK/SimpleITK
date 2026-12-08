#
# Java Tests
#
sitk_add_java_test(
  ProcessObjectTest
  "${CMAKE_CURRENT_SOURCE_DIR}/sitkProcessObjectTest.java"
)

sitk_add_java_test(ImageTests "${CMAKE_CURRENT_SOURCE_DIR}/sitkImageTests.java")

sitk_add_java_test(
  ImageRegistrationMethodTest
  "${CMAKE_CURRENT_SOURCE_DIR}/sitkImageRegistrationMethodTest.java"
)
