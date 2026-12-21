#
# DotNet Tests
#
sitk_add_dotnet_test(
  Test.ImageTest
  "${SimpleITK_SOURCE_DIR}/Testing/Unit/CSharp/CSharpImageTest.cs"
)
