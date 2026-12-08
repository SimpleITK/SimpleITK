/*=========================================================================
 *
 *  Copyright NumFOCUS
 *
 *  Licensed under the Apache License, Version 2.0 (the "License");
 *  you may not use this file except in compliance with the License.
 *  You may obtain a copy of the License at
 *
 *         http://www.apache.org/licenses/LICENSE-2.0.txt
 *
 *  Unless required by applicable law or agreed to in writing, software
 *  distributed under the License is distributed on an "AS IS" BASIS,
 *  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the License for the specific language governing permissions and
 *  limitations under the License.
 *
 *=========================================================================*/
#include <SimpleITKTestHarness.h>
#include <sitkImageFileReader.h>
#include <sitkImageSeriesReader.h>
#include <sitkImageFileWriter.h>
#include <sitkImageSeriesWriter.h>
#include <sitkHashImageFilter.h>
#include <sitkPhysicalPointImageSource.h>
#include <sitkAdditiveGaussianNoiseImageFilter.h>
#include <sitkExtractImageFilter.h>
#include <sitkRegionOfInterestImageFilter.h>

#include <itkImageIOBase.h>
#include <itkObjectFactoryBase.h>
#include <itkCreateObjectFunction.h>
#include <itkDataObject.h>
#include <itkVersion.h>
#include <itkExceptionObject.h>
#include <itkMetaDataObject.h>

#include <clocale>
#include <cmath>
#include <string>
#include <itksys/SystemTools.hxx>

namespace
{
// A minimal ImageIOBase that reports an inconsistent (numberOfComponents>1,
// pixelType==SCALAR) state, to exercise ImageReaderBase::GetPixelIDFromImageIO's
// diagnostic exception for that case, without relying on a real ImageIO having a bug.
class InconsistentPixelTypeImageIO : public itk::ImageIOBase
{
public:
  using Self = InconsistentPixelTypeImageIO;
  using Superclass = itk::ImageIOBase;
  using Pointer = itk::SmartPointer<Self>;

  itkOverrideGetNameOfClassMacro(InconsistentPixelTypeImageIO);
  itkNewMacro(Self);

  bool
  CanReadFile(const char *) override
  {
    return true;
  }
  bool
  CanWriteFile(const char *) override
  {
    return false;
  }

  void
  ReadImageInformation() override
  {
    this->SetNumberOfDimensions(2);
    this->SetDimensions(0, 1);
    this->SetDimensions(1, 1);
    this->SetComponentType(itk::IOComponentEnum::FLOAT);
    this->SetNumberOfComponents(3);
    this->SetPixelType(itk::IOPixelEnum::SCALAR);
  }

  void
  Read(void *) override
  {}
  void
  WriteImageInformation() override
  {}
  void
  Write(const void *) override
  {}
};

class InconsistentPixelTypeImageIOFactory : public itk::ObjectFactoryBase
{
public:
  using Self = InconsistentPixelTypeImageIOFactory;
  using Superclass = itk::ObjectFactoryBase;
  using Pointer = itk::SmartPointer<Self>;

  const char *
  GetITKSourceVersion() const override
  {
    return ITK_SOURCE_VERSION;
  }
  const char *
  GetDescription() const override
  {
    return "InconsistentPixelTypeImageIO test factory";
  }

  itkOverrideGetNameOfClassMacro(InconsistentPixelTypeImageIOFactory);
  itkFactorylessNewMacro(Self);

protected:
  InconsistentPixelTypeImageIOFactory()
  {
    this->RegisterOverride("itkImageIOBase",
                           "InconsistentPixelTypeImageIO",
                           "Inconsistent PixelType Test ImageIO",
                           true,
                           itk::CreateObjectFunction<InconsistentPixelTypeImageIO>::New());
  }
};

// RAII helper registering InconsistentPixelTypeImageIOFactory for the lifetime of the instance.
class InconsistentPixelTypeImageIOFactoryRegistration
{
public:
  InconsistentPixelTypeImageIOFactoryRegistration() { itk::ObjectFactoryBase::RegisterFactory(m_Factory); }
  ~InconsistentPixelTypeImageIOFactoryRegistration() { itk::ObjectFactoryBase::UnRegisterFactory(m_Factory); }

private:
  InconsistentPixelTypeImageIOFactory::Pointer m_Factory{ InconsistentPixelTypeImageIOFactory::New() };
};
} // namespace


TEST(IO, ImageFileReader_InconsistentPixelTypeExceptionMessage)
{
  namespace sitk = itk::simple;

  const InconsistentPixelTypeImageIOFactoryRegistration registration;

  sitk::ImageFileReader reader;
  reader.SetImageIO("InconsistentPixelTypeImageIO");
  reader.SetFileName("does-not-matter.iotest");

  try
  {
    reader.Execute();
    FAIL() << "Expected sitk::GenericException to be thrown.";
  }
  catch (const sitk::GenericException & e)
  {
    const std::string what(e.what());
    EXPECT_NE(what.find("PixelType=\"scalar\""), std::string::npos) << what;
    EXPECT_NE(what.find("NumberOfComponents=3"), std::string::npos) << what;
    EXPECT_NE(what.find("ComponentType=\"float\""), std::string::npos) << what;
    EXPECT_NE(what.find("InconsistentPixelTypeImageIO"), std::string::npos) << what;
  }
}


TEST(IO, ImageFileReader)
{

  namespace sitk = itk::simple;

  sitk::HashImageFilter hasher;
  sitk::ImageFileReader reader;

  EXPECT_EQ(reader.GetOutputPixelType(), sitk::sitkUnknown);

  EXPECT_EQ(reader.GetLoadPrivateTags(), false);
  reader.LoadPrivateTagsOn();
  EXPECT_EQ(reader.GetLoadPrivateTags(), true);
  reader.LoadPrivateTagsOff();
  EXPECT_EQ(reader.GetLoadPrivateTags(), false);

  reader.SetLoadPrivateTags(true);
  EXPECT_EQ(reader.GetLoadPrivateTags(), true);

  reader.SetLoadPrivateTags(false);
  EXPECT_EQ(reader.GetLoadPrivateTags(), false);

  using MapType = std::map<std::string, std::string>;
  MapType mapping;

  // Configure the mapping between filename and MD5 hash
  mapping["Input/RA-Short.nrrd"] = "a963bd6a755b853103a2d195e01a50d3";
  mapping["Input/RA-Float.nrrd"] = "3ccccde44efaa3d688a86e94335c1f16";
  mapping["Input/RA-Slice-Short.nrrd"] = "22cdc0af7d51934a744b9c4fd4748cd1";
  mapping["Input/RA-Slice-Float.nrrd"] = "999078d36a4491d691cc93d8c3ed29fc";
  mapping["Input/Ramp-Zero-One-Float.nrrd"] = "f47efe1a6f48cb5cfe1aa23232f1168b";
  mapping["Input/Ramp-One-Zero-Float.nrrd"] = "0b18fac85955571d069b3666ff987119";
  mapping["Input/Ramp-Up-Short.nrrd"] = "86f2ea8a68b3069f33f2271829a30aa2";
  mapping["Input/Ramp-Down-Short.nrrd"] = "71f5c852a6251069fa1d60f796463343";
  mapping["Input/STAPLE1.png"] = "095f00a68a84df4396914fa758f34dcc";
  mapping["Input/STAPLE2.png"] = "301858f5eee39b092d28d9837f008fb8";


  // Loop over the map, load each file, and compare the hash value
  for (MapType::iterator it = mapping.begin(); it != mapping.end(); ++it)
  {
    reader.SetFileName(dataFinder.GetFile(it->first));
    EXPECT_EQ(reader.GetFileName(), dataFinder.GetFile(it->first));
    sitk::Image image = reader.Execute();
    ASSERT_NE(image.GetITKBase(), nullptr);
    hasher.SetHashFunction(sitk::HashImageFilter::MD5);
    EXPECT_EQ(it->second, hasher.Execute(image)) << " reading " << it->first;
    // Try the functional interface
    EXPECT_EQ(it->second, hasher.Execute(sitk::ReadImage(dataFinder.GetFile(it->first)))) << "Functional interface";
  }

  EXPECT_EQ("ImageFileReader", reader.GetName());
  EXPECT_NO_THROW(reader.ToString());

  std::string fileName = dataFinder.GetFile("Input/RA-Short.nrrd");
  sitk::Image image;

  image = sitk::ReadImage(fileName, sitk::sitkInt32);
  EXPECT_EQ(image.GetPixelID(), sitk::sitkInt32);
  EXPECT_EQ(sitk::Hash(image), "f1045032b6862753b7e6b71771b552c40b8eaf32") << "Short to " << sitk::sitkInt32;

  image = sitk::ReadImage(fileName, sitk::sitkVectorInt16);
  EXPECT_EQ(image.GetPixelID(), sitk::sitkVectorInt16);
  EXPECT_EQ(sitk::Hash(image), "126ea8c3ef5573ca1e4e0deece920c2c4a4f38b5") << "Short to " << sitk::sitkVectorInt16;

  EXPECT_NO_THROW(image = sitk::ReadImage(fileName, sitk::sitkInt32, "NrrdImageIO"));
  EXPECT_EQ(image.GetPixelID(), sitk::sitkInt32);
  EXPECT_EQ(sitk::Hash(image), "f1045032b6862753b7e6b71771b552c40b8eaf32") << "Short to " << sitk::sitkInt32;

  EXPECT_THROW(sitk::ReadImage(fileName, sitk::sitkInt32, "DoesNoExistImageIO"), sitk::GenericException);
  EXPECT_ANY_THROW(sitk::ReadImage(fileName, sitk::sitkInt32, "GDCMImageIO"));

  reader.SetOutputPixelType(sitk::sitkVectorInt32);
  EXPECT_EQ(reader.GetOutputPixelType(), sitk::sitkVectorInt32);

  std::vector<std::string> ios;
  EXPECT_NO_THROW(ios = reader.GetRegisteredImageIOs());
  EXPECT_TRUE(std::find(ios.begin(), ios.end(), "GDCMImageIO") != ios.end());

  reader.SetFileName(fileName);
  image = reader.Execute();
}

#ifdef SITK_INT64_PIXELIDS
TEST(IO, ReadWriteInt64)
{

  namespace sitk = itk::simple;

  sitk::Image img1 = sitk::Image(10, 10, sitk::sitkUInt64);
  img1.SetPixelAsUInt64(std::vector<uint32_t>(2, 1), 1u);
  img1.SetPixelAsUInt64(std::vector<uint32_t>(2, 2), uint64_t(4294967296));

  sitk::Image img2 = sitk::Image(10, 10, sitk::sitkInt64);
  img2.SetPixelAsInt64(std::vector<uint32_t>(2, 1), 1u);
  img2.SetPixelAsInt64(std::vector<uint32_t>(2, 2), int64_t(4294967296));
  img2.SetPixelAsInt64(std::vector<uint32_t>(2, 3), -1);
  img2.SetPixelAsInt64(std::vector<uint32_t>(2, 4), int64_t(-4294967296));


  const char * extension_list[] = { "mha", "nii", "nrrd", nullptr };

  for (unsigned int i = 0; extension_list[i]; ++i)
  {
    const std::string filename = dataFinder.GetOutputFile("IO.ReadWriteInt64.") + extension_list[i];

    sitk::WriteImage(img1, filename);
    sitk::Image out = sitk::ReadImage(filename);

    EXPECT_EQ(img1.GetPixelID(), out.GetPixelID()) << "filename : " << filename;
    EXPECT_EQ(sitk::Hash(img1), sitk::Hash(out)) << "filename : " << filename;
    ;

    sitk::WriteImage(img2, filename);
    out = sitk::ReadImage(filename);

    EXPECT_EQ(img2.GetPixelID(), out.GetPixelID()) << "filename : " << filename;
    ;
    EXPECT_EQ(sitk::Hash(img2), sitk::Hash(out)) << "filename : " << filename;
    ;
  }
}
#endif

TEST(IO, ImageFileWriter)
{
  namespace sitk = itk::simple;

  sitk::ImageFileWriter writer;

  sitk::Image img = sitk::Image(10, 10, sitk::sitkUInt16);

  std::string filename = dataFinder.GetOutputFile("IO.ImageFileWriter1.mha");
  writer.SetFileName(filename);

  ProgressUpdate progressCmd(writer);
  writer.AddCommand(sitk::sitkProgressEvent, progressCmd);

  CountCommand abortCmd(writer);
  writer.AddCommand(sitk::sitkAbortEvent, abortCmd);

  CountCommand deleteCmd(writer);
  writer.AddCommand(sitk::sitkDeleteEvent, deleteCmd);

  CountCommand endCmd(writer);
  writer.AddCommand(sitk::sitkEndEvent, endCmd);

  CountCommand iterCmd(writer);
  writer.AddCommand(sitk::sitkIterationEvent, iterCmd);

  CountCommand startCmd(writer);
  writer.AddCommand(sitk::sitkStartEvent, startCmd);

  CountCommand userCmd(writer);
  writer.AddCommand(sitk::sitkUserEvent, userCmd);

  EXPECT_NO_THROW(writer.Execute(img));

  EXPECT_EQ(1.0, progressCmd.m_Progress);
  EXPECT_EQ(0, abortCmd.m_Count);
  EXPECT_EQ(1, deleteCmd.m_Count);
  EXPECT_EQ(1, endCmd.m_Count);
  EXPECT_EQ(0, iterCmd.m_Count);
  EXPECT_EQ(1, startCmd.m_Count);
  EXPECT_EQ(0, userCmd.m_Count);

  EXPECT_EQ("ImageFileWriter", writer.GetName());
  EXPECT_NO_THROW(writer.ToString());

  std::vector<std::string> ios;
  EXPECT_NO_THROW(ios = writer.GetRegisteredImageIOs());
  EXPECT_TRUE(std::find(ios.begin(), ios.end(), "GDCMImageIO") != ios.end());
}

TEST(IO, ImageFileWriter_Compression)
{
  namespace sitk = itk::simple;

  sitk::Image generatedImage = sitk::Image(10, 10, sitk::sitkUInt8);

  generatedImage = sitk::AdditiveGaussianNoise(generatedImage, 32.0, 0.0, 99u);
  const std::string expectedHash = sitk::Hash(generatedImage);

  std::string filename = dataFinder.GetOutputFile("IO.ImageFileWriter_Compression.nrrd");

  sitk::ImageFileWriter writer;

  EXPECT_EQ(writer.GetCompressor(), "");
  EXPECT_EQ(writer.GetCompressionLevel(), -1);

  writer.UseCompressionOn();

  writer.SetFileName(filename);
  writer.SetCompressor("does_not_exist");
  writer.SetCompressionLevel(10);
  EXPECT_NO_THROW(writer.Execute(generatedImage));
  EXPECT_EQ(expectedHash, sitk::Hash(sitk::ReadImage(filename)));
  EXPECT_EQ("does_not_exist", writer.GetCompressor());
  EXPECT_EQ(10, writer.GetCompressionLevel());

  writer.SetCompressor("gzip");
  writer.SetCompressionLevel(9);
  EXPECT_NO_THROW(writer.Execute(generatedImage));
  EXPECT_EQ(expectedHash, sitk::Hash(sitk::ReadImage(filename)));

  writer.SetCompressor("gzip");
  writer.SetCompressionLevel(1);
  EXPECT_NO_THROW(writer.Execute(generatedImage));
  EXPECT_EQ(expectedHash, sitk::Hash(sitk::ReadImage(filename)));

  filename = dataFinder.GetOutputFile("IO.ImageFileWriter_Compression.tiff");

  writer.SetFileName(filename);

  writer.SetCompressor("JPEG");
  writer.SetCompressionLevel(50);
  EXPECT_NO_THROW(writer.Execute(generatedImage));
  // No hash comparison due to lossy compression
  // EXPECT_EQ(expectedHash, sitk::Hash(sitk::ReadImage(filename)));

  writer.SetCompressor("packbits");
  writer.SetCompressionLevel(1);
  EXPECT_NO_THROW(writer.Execute(generatedImage));
  EXPECT_EQ(expectedHash, sitk::Hash(sitk::ReadImage(filename)));
}

TEST(IO, ReadWrite)
{
  namespace sitk = itk::simple;
  sitk::HashImageFilter hasher;
  sitk::ImageFileReader reader;
  sitk::ImageFileWriter writer;

  // From the command line utility
  std::string md5 = "a963bd6a755b853103a2d195e01a50d3";
  std::string sha1 = "126ea8c3ef5573ca1e4e0deece920c2c4a4f38b5";


  ProgressUpdate progressCmd(reader);
  reader.AddCommand(sitk::sitkProgressEvent, progressCmd);

  CountCommand abortCmd(reader);
  reader.AddCommand(sitk::sitkAbortEvent, abortCmd);

  CountCommand deleteCmd(reader);
  reader.AddCommand(sitk::sitkDeleteEvent, deleteCmd);

  CountCommand endCmd(reader);
  reader.AddCommand(sitk::sitkEndEvent, endCmd);

  CountCommand iterCmd(reader);
  reader.AddCommand(sitk::sitkIterationEvent, iterCmd);

  CountCommand startCmd(reader);
  reader.AddCommand(sitk::sitkStartEvent, startCmd);

  CountCommand userCmd(reader);
  reader.AddCommand(sitk::sitkUserEvent, userCmd);


  reader.SetFileName(dataFinder.GetFile("Input/RA-Short.nrrd"));
  sitk::Image image = reader.Execute();
  ASSERT_NE(image.GetITKBase(), nullptr);
  hasher.SetHashFunction(sitk::HashImageFilter::MD5);
  EXPECT_EQ(md5, hasher.Execute(image));
  hasher.SetHashFunction(sitk::HashImageFilter::SHA1);
  EXPECT_EQ(sha1, hasher.Execute(image));
  // JIRA SIMPLEITK-459 reader does not report any progress
  // EXPECT_EQ ( 1.0, progressCmd.m_Progress );
  EXPECT_EQ(0, abortCmd.m_Count);
  EXPECT_EQ(1, deleteCmd.m_Count);
  EXPECT_EQ(1, endCmd.m_Count);
  EXPECT_EQ(0, iterCmd.m_Count);
  EXPECT_EQ(1, startCmd.m_Count);
  EXPECT_EQ(0, userCmd.m_Count);


  // Write it out
  std::string filename = dataFinder.GetOutputFile("IO.ReadWrite.nrrd");
  writer.SetFileName(filename);
  writer.Execute(image);
  ASSERT_TRUE(dataFinder.FileExists(filename));

  reader.SetFileName(filename);
  image = reader.Execute();
  ASSERT_NE(image.GetITKBase(), nullptr);

  // Make sure we wrote and read the file correctly
  hasher.SetHashFunction(sitk::HashImageFilter::MD5);
  EXPECT_EQ(md5, hasher.Execute(image));
  hasher.SetHashFunction(sitk::HashImageFilter::SHA1);
  EXPECT_EQ(sha1, hasher.Execute(image));

  // Again, with the functional interface
  filename = dataFinder.GetOutputFile("IO.ReadWrite-Functional.nrrd");
  sitk::WriteImage(image, filename);
  ASSERT_TRUE(dataFinder.FileExists(filename));

  reader.SetFileName(filename);
  image = reader.Execute();
  ASSERT_NE(image.GetITKBase(), nullptr);

  // Make sure we wrote and read the file correctly
  hasher.SetHashFunction(sitk::HashImageFilter::MD5);
  EXPECT_EQ(md5, hasher.Execute(image));
  hasher.SetHashFunction(sitk::HashImageFilter::SHA1);
  EXPECT_EQ(sha1, hasher.Execute(image));
}


// Regression test for https://github.com/SimpleITK/SimpleITK/issues/2702
// Round-tripping a vector-pixel-type image through HDF5 raised
// "Unknown PixelType" on read.
TEST(IO, HDF5_ReadWriteVectorPixelType)
{
  namespace sitk = itk::simple;

  sitk::ImageFileWriter writer;

  const std::vector<unsigned int> size{ 5u, 7u };
  sitk::Image                     image(size, sitk::sitkVectorFloat32, 3u);

  for (unsigned int y = 0; y < size[1]; ++y)
  {
    for (unsigned int x = 0; x < size[0]; ++x)
    {
      image.SetPixelAsVectorFloat32({ x, y }, { static_cast<float>(x), static_cast<float>(y), 1 });
    }
  }

  const std::string filename = dataFinder.GetOutputFile("IO.HDF5_ReadWriteVectorPixelType.hdf5");

  ASSERT_NO_THROW(sitk::WriteImage(image, filename));
  ASSERT_TRUE(dataFinder.FileExists(filename));

  sitk::Image result;
  ASSERT_NO_THROW(result = sitk::ReadImage(filename));

  EXPECT_EQ(result.GetPixelID(), sitk::sitkVectorFloat32);
  EXPECT_EQ(result.GetNumberOfComponentsPerPixel(), 3u);
  EXPECT_EQ(sitk::Hash(image), sitk::Hash(result));
}


TEST(IO, 2DFormats)
{
  itk::simple::HashImageFilter hasher;

  itk::simple::Image image = itk::simple::ReadImage(dataFinder.GetFile("Input/RA-Slice-Short.png"));
  ASSERT_NE(image.GetITKBase(), nullptr);
  hasher.SetHashFunction(itk::simple::HashImageFilter::SHA1);
  EXPECT_EQ("bf0f7bae60b0322222e224941c31f37a981901aa", hasher.Execute(image));
  ASSERT_EQ(2u, image.GetDimension());
  EXPECT_EQ(64u, image.GetWidth());
  EXPECT_EQ(64u, image.GetHeight());
  EXPECT_EQ(0u, image.GetDepth());
}

namespace sitk = itk::simple;

TEST(IO, SeriesReader)
{

  std::vector<sitk::PathType> fileNames;
  fileNames.push_back(dataFinder.GetFile("Input/BlackDots.png"));
  fileNames.push_back(dataFinder.GetFile("Input/BlackDots.png"));
  fileNames.push_back(dataFinder.GetFile("Input/BlackDots.png"));

  sitk::ImageSeriesReader reader;

  EXPECT_THROW(reader.Execute(), sitk::GenericException);

  EXPECT_EQ(reader.GetOutputPixelType(), sitk::sitkUnknown);
  EXPECT_EQ(0u, reader.GetFileNames().size());

  ProgressUpdate progressCmd(reader);
  reader.AddCommand(sitk::sitkProgressEvent, progressCmd);

  CountCommand abortCmd(reader);
  reader.AddCommand(sitk::sitkAbortEvent, abortCmd);

  CountCommand deleteCmd(reader);
  reader.AddCommand(sitk::sitkDeleteEvent, deleteCmd);

  CountCommand endCmd(reader);
  reader.AddCommand(sitk::sitkEndEvent, endCmd);

  CountCommand iterCmd(reader);
  reader.AddCommand(sitk::sitkIterationEvent, iterCmd);

  CountCommand startCmd(reader);
  reader.AddCommand(sitk::sitkStartEvent, startCmd);

  CountCommand userCmd(reader);
  reader.AddCommand(sitk::sitkUserEvent, userCmd);

  reader.SetFileNames(fileNames);
  sitk::Image image = reader.Execute();
  EXPECT_EQ("b13c0a17109e3a5058e8f225c9ef2dbcf79ac240", sitk::Hash(image));
  EXPECT_EQ(3u, reader.GetFileNames().size());
  EXPECT_EQ(3u, image.GetDimension());
  EXPECT_EQ(256u, image.GetWidth());
  EXPECT_EQ(256u, image.GetHeight());
  EXPECT_EQ(3u, image.GetDepth());
  EXPECT_EQ(1.0, progressCmd.m_Progress);
  EXPECT_EQ(0, abortCmd.m_Count);
  EXPECT_EQ(1, deleteCmd.m_Count);
  EXPECT_EQ(1, endCmd.m_Count);
  EXPECT_EQ(0, iterCmd.m_Count);
  EXPECT_EQ(1, startCmd.m_Count);
  EXPECT_EQ(0, userCmd.m_Count);


  fileNames.push_back(dataFinder.GetFile("Input/WhiteDots.png"));
  image = sitk::ReadImage(fileNames);
  EXPECT_EQ("62fff5903956f108fbafd506e31c1e733e527820", sitk::Hash(image));
  EXPECT_EQ(4u, image.GetDepth());

  fileNames.resize(0);
  fileNames.push_back(dataFinder.GetFile("Input/VM1111Shrink-RGB.png"));
  fileNames.push_back(dataFinder.GetFile("Input/VM1111Shrink-RGB.png"));
  fileNames.push_back(dataFinder.GetFile("Input/VM1111Shrink-RGB.png"));
  reader.SetFileNames(fileNames);
  image = reader.Execute();
  EXPECT_EQ(3u, image.GetDepth());
  EXPECT_EQ("bb42b8d3991132b4860adbc4b3f6c38313f52b4c", sitk::Hash(image));

  EXPECT_EQ("ImageSeriesReader", reader.GetName());
  EXPECT_NO_THROW(reader.ToString());

  reader.SetOutputPixelType(sitk::sitkUInt8);
  EXPECT_EQ(reader.GetOutputPixelType(), sitk::sitkUInt8);
  image = reader.Execute();
  EXPECT_EQ(3u, image.GetDepth());
  EXPECT_EQ("a51361940fdf6c33cf700e1002e5f5ca5b88cc42", sitk::Hash(image));

  std::vector<std::string> ios;
  EXPECT_NO_THROW(ios = reader.GetRegisteredImageIOs());
  EXPECT_TRUE(std::find(ios.begin(), ios.end(), "GDCMImageIO") != ios.end());

  fileNames.resize(0);
  reader.SetFileNames(fileNames);
  EXPECT_THROW(reader.Execute(), sitk::GenericException);
}


TEST(IO, Write_BadName)
{

  sitk::Image image = sitk::ReadImage(dataFinder.GetFile("Input/BlackDots.png"));
  EXPECT_EQ("0188164c9932359b3f33f176d0d73661c4dc04a8", sitk::Hash(image));

  ASSERT_THROW(sitk::WriteImage(image, dataFinder.GetOutputFile("this.isafilenamewithnoimageio")), std::exception)
    << "Checking for assert on bad output image name.";
}


TEST(IO, DicomSeriesReader)
{

  std::vector<sitk::PathType> fileNames;
  std::vector<std::string>    seriesIDs;
  std::string                 dicomDir;

  sitk::ImageSeriesReader reader;

  dicomDir = dataFinder.GetDirectory() + "/Input/DicomSeries";

  seriesIDs = reader.GetGDCMSeriesIDs(dicomDir);

  ASSERT_FALSE(seriesIDs.empty());
  EXPECT_EQ("1.2.840.113619.2.133.1762890640.1886.1055165015.999", seriesIDs[0]);

  fileNames = reader.GetGDCMSeriesFileNames(dicomDir);

  reader.SetFileNames(fileNames);
  sitk::Image image = reader.Execute();
  EXPECT_EQ("f5ad2854d68fc87a141e112e529d47424b58acfb", sitk::Hash(image));

  fileNames = reader.GetGDCMSeriesFileNames(dicomDir, "1.2.840.113619.2.133.1762890640.1886.1055165015.999");
  EXPECT_EQ(3u, fileNames.size());

  // Use the original seriesIDs, first series, and attempt to list the
  // series files using the "decorated" series information
  // (useSeriesDetails). They should not match and will result in an
  // empty vector.
  bool useSeriesDetails = true;
  fileNames = reader.GetGDCMSeriesFileNames(dicomDir, seriesIDs[0], useSeriesDetails);
  EXPECT_EQ(0u, fileNames.size());

  // Now, get the "decorated" series information and it will match what
  // is used in the GetGDCMSeriesFileNames method.
  seriesIDs = reader.GetGDCMSeriesIDs(dicomDir, useSeriesDetails);
  fileNames = reader.GetGDCMSeriesFileNames(dicomDir, seriesIDs[0], useSeriesDetails);
  EXPECT_EQ(3u, fileNames.size());

  // When reading a series each slice has its own meta-data dictionary
  // so the user has to decide on how to combine them, our image will
  // return an empty dictionary.
  std::vector<std::string> metaDataKeys = image.GetMetaDataKeys();
  EXPECT_EQ(0u, metaDataKeys.size());


  EXPECT_FALSE(reader.GetMetaDataDictionaryArrayUpdate());
  reader.MetaDataDictionaryArrayUpdateOn();
  EXPECT_TRUE(reader.GetMetaDataDictionaryArrayUpdate());

  image = reader.Execute();
  EXPECT_EQ(3u, image.GetSize()[2]);
  for (unsigned int i = 0; i < image.GetSize()[2]; ++i)
  {
    std::vector<std::string> keys = reader.GetMetaDataKeys(0);
    EXPECT_EQ(95u, keys.size());

    for (unsigned int j = 0; j < keys.size(); ++j)
    {
      EXPECT_TRUE(reader.HasMetaDataKey(i, keys[j]));
      EXPECT_NO_THROW(reader.GetMetaData(i, keys[j]));
    }
  }
  EXPECT_FALSE(reader.HasMetaDataKey(0, "nothing"));
  EXPECT_ANY_THROW(reader.GetMetaDataKeys(99));
  EXPECT_ANY_THROW(reader.HasMetaDataKey(99, "nothing"));
  EXPECT_ANY_THROW(reader.GetMetaData(99, "nothing"));

  // Test setting and getting of ForceOrthogonalDirection
  EXPECT_TRUE(reader.GetForceOrthogonalDirection());
  reader.SetForceOrthogonalDirection(false);
  EXPECT_FALSE(reader.GetForceOrthogonalDirection());
  reader.SetForceOrthogonalDirection(true);
  EXPECT_TRUE(reader.GetForceOrthogonalDirection());
  reader.ForceOrthogonalDirectionOff();
  EXPECT_FALSE(reader.GetForceOrthogonalDirection());
  reader.ForceOrthogonalDirectionOn();
  EXPECT_TRUE(reader.GetForceOrthogonalDirection());

  // Test setting and getting of ReverseOrder
  EXPECT_FALSE(reader.GetReverseOrder());
  reader.SetReverseOrder(true);
  EXPECT_TRUE(reader.GetReverseOrder());
  reader.SetReverseOrder(false);
  EXPECT_FALSE(reader.GetReverseOrder());
  reader.ReverseOrderOn();
  EXPECT_TRUE(reader.GetReverseOrder());
  reader.ReverseOrderOff();
  EXPECT_FALSE(reader.GetReverseOrder());

  sitk::Image image2 = reader.Execute();

  reader.ReverseOrderOn();

  sitk::Image image2_reverse = reader.Execute();


  EXPECT_EQ(image2.GetSize(), image2_reverse.GetSize());
  EXPECT_NE(image2.GetOrigin(), image2_reverse.GetOrigin());
  EXPECT_EQ(image2.GetSpacing(), image2_reverse.GetSpacing());
  // ITK PR#5357 fixed ForceOrthogonalDirection to negate the z-column when
  // reading in reverse order. X/y-columns are unaffected; z-column must match
  // in magnitude (sign may differ: ITK < 6.0 preserved the sign (pre-fix),
  // ITK >= 6.0 negates it (post ITK PR#5357)).
  {
    const auto d = image2.GetDirection();
    const auto dr = image2_reverse.GetDirection();
    ASSERT_EQ(d.size(), dr.size());
    ASSERT_EQ(d.size(), 9u);
    for (size_t i : { 0u, 1u, 3u, 4u, 6u, 7u })
    {
      EXPECT_NEAR(d[i], dr[i], 1e-10) << "Direction element [" << i
                                      << "] (x/y-column) should be unchanged by ReverseOrder";
    }
    for (size_t i : { 2u, 5u, 8u })
    {
      EXPECT_NEAR(std::abs(d[i]), std::abs(dr[i]), 1e-10)
        << "Direction z-column element [" << i << "] magnitude should be unchanged by ReverseOrder";
    }
  }
  EXPECT_EQ(image2.GetPixelID(), image2_reverse.GetPixelID());
  EXPECT_EQ(image2.GetDimension(), image2_reverse.GetDimension());
  EXPECT_EQ(image2.GetNumberOfComponentsPerPixel(), image2_reverse.GetNumberOfComponentsPerPixel());


  reader.ReverseOrderOn();
  reader.ForceOrthogonalDirectionOff();

  image2_reverse = reader.Execute();


  std::cout << image2.ToString() << std::endl;
  std::cout << image2_reverse.ToString() << std::endl;

  EXPECT_EQ(image2.GetSize(), image2_reverse.GetSize());
  EXPECT_NE(image2.GetOrigin(), image2_reverse.GetOrigin());
  EXPECT_EQ(image2.GetSpacing(), image2_reverse.GetSpacing());
  EXPECT_NE(image2.GetDirection(), image2_reverse.GetDirection());
  EXPECT_EQ(image2.GetPixelID(), image2_reverse.GetPixelID());
  EXPECT_EQ(image2.GetDimension(), image2_reverse.GetDimension());
  EXPECT_EQ(image2.GetNumberOfComponentsPerPixel(), image2_reverse.GetNumberOfComponentsPerPixel());
}

// Regression test for the failOnAmbiguousOrdering parameter added to
// ImageSeriesReader::GetGDCMSeriesFileNames. Rather than adding new baseline
// DICOM data, the existing DicomSeries slices are read back and rewritten
// with an identical Image Position (Patient) tag so that the series can no
// longer be ordered geometrically.
TEST(IO, ImageSeriesReader_GetGDCMSeriesFileNames)
{
  const std::string dicomDir = dataFinder.GetDirectory() + "/Input/DicomSeries";

  const std::vector<sitk::PathType> orderedFileNames = sitk::ImageSeriesReader::GetGDCMSeriesFileNames(dicomDir);
  ASSERT_GE(orderedFileNames.size(), 2u);

  // The original series can be sorted geometrically, so both modes succeed.
  EXPECT_NO_THROW(sitk::ImageSeriesReader::GetGDCMSeriesFileNames(dicomDir, "", false, false, false, true));
  EXPECT_NO_THROW(sitk::ImageSeriesReader::GetGDCMSeriesFileNames(dicomDir, "", false, false, false, false));

  const sitk::PathType ambiguousDir = dataFinder.GetOutputDirectory() + "/IO.ImageSeriesReader_GetGDCMSeriesFileNames";
  if (itksys::SystemTools::FileExists(ambiguousDir))
  {
    itksys::SystemTools::RemoveADirectory(ambiguousDir);
  }
  itksys::SystemTools::MakeDirectory(ambiguousDir);

  sitk::ImageFileReader reader;
  sitk::ImageFileWriter writer;
  // Preserve the original study/series UIDs so the rewritten slices are still
  // recognized as a single series.
  writer.KeepOriginalImageUIDOn();

  for (size_t i = 0; i < orderedFileNames.size(); ++i)
  {
    reader.SetFileName(orderedFileNames[i]);
    sitk::Image slice = reader.Execute();

    // Force a duplicate Image Position (Patient) to make the ordering ambiguous.
    slice.SetMetaData("0020|0032", "0\\0\\0");

    writer.SetFileName(ambiguousDir + "/" + std::to_string(i) + ".dcm");
    writer.Execute(slice);
  }

  // The legacy heuristics do not require geometric ordering and should still succeed.
  std::vector<sitk::PathType> legacyFileNames;
  EXPECT_NO_THROW(legacyFileNames =
                    sitk::ImageSeriesReader::GetGDCMSeriesFileNames(ambiguousDir, "", false, false, false, false));
  EXPECT_EQ(orderedFileNames.size(), legacyFileNames.size());

  // The non heuristic approach should fail
  EXPECT_THROW(sitk::ImageSeriesReader::GetGDCMSeriesFileNames(ambiguousDir, "", false, false, false, true),
               itk::ExceptionObject);
}


TEST(IO, ImageSeriesReader_Spacing)
{
  sitk::ImageSeriesReader reader;

  // create DICOM series with spacing that is greater than the default threshold
  const sitk::PathType seriesDir = dataFinder.GetOutputDirectory() + "/SeriesSpacing";

  if (itksys::SystemTools::FileExists(seriesDir))
  {
    itksys::SystemTools::RemoveADirectory(seriesDir);
  }
  itksys::SystemTools::MakeDirectory(seriesDir);

  const std::vector<sitk::PathType> seriesPaths{ seriesDir + "/000000.mha",
                                                 seriesDir + "/000001.mha",
                                                 seriesDir + "/000002.mha" };
  auto                              image = sitk::Image(10, 10, (unsigned int)seriesPaths.size(), sitk::sitkUInt8);
  image.SetSpacing({ 2.0, 3.0, 1.12999 });

  for (size_t i = 0; i < seriesPaths.size(); ++i)
  {
    auto slice = sitk::Extract(image, { image.GetSize()[0], image.GetSize()[1], 1 }, { 0, 0, static_cast<int>(i) });
    auto origin = slice.GetOrigin();
    if (i == image.GetSize()[2] - 1)
    {
      origin[2] += 1e-5;
      slice.SetOrigin(origin);
    }

    sitk::WriteImage(slice, seriesPaths[i]);
  };

  std::vector<std::string> filenames;
  for (auto fn : seriesPaths)
  {
    filenames.push_back(fn);
  }
  reader.SetFileNames(filenames);

  MockLogger logger;
  logger.SetAsGlobalITKLogger();
  EXPECT_NEAR(1e-4, reader.GetSpacingWarningRelThreshold(), 1e-10)
    << "Checking default value of GetSpacingWarningRelThreshold";

  reader.Execute();

  EXPECT_EQ(logger.m_DisplayWarningText.str().length(), 0u)
    << "Checking warnings: " << logger.m_DisplayWarningText.str();

  logger.Clear();

  reader.SetSpacingWarningRelThreshold(1e-24);
  EXPECT_NEAR(1e-24, reader.GetSpacingWarningRelThreshold(), 1e-10)
    << "Checking value of GetSpacingWarningRelThreshold after SetSpacingWarningRelThreshold";

  reader.Execute();

  // check that the warning was issued contains "nonuniformity"
  EXPECT_NE(logger.m_DisplayWarningText.str().find("nonuniformity"), std::string::npos)
    << "Checking expected warning in " << logger.m_DisplayWarningText.str();
}

// Direction must follow the order the files were given: slices read
// top-to-bottom (decreasing z) get third direction column (0,0,-1),
// bottom-to-top get (0,0,+1).
TEST(IO, ImageSeriesReader_DirectionFromSliceOrder)
{
  // 3-slice axial series: positions decrease in z, orientation axial
  // (row (1,0,0), column (0,1,0)).
  const std::vector<std::string> positions{ "-216.500\\-216.500\\70.000",
                                            "-216.500\\-216.500\\-187.500",
                                            "-216.500\\-216.500\\-445.000" };
  const std::string              orientation = "1.000000\\0.000000\\0.000000\\0.000000\\1.000000\\0.000000";

  // SpacingBetweenSlices variants: absent, positive, negative. The empty
  // string means the tag is not written at all.
  const std::vector<std::pair<std::string, std::string>> spacingBetweenSlicesCases{
    { "absent", "" },
    { "plus", "1" },
    { "minus", "-1" },
  };

  auto image = sitk::Image(2, 2, (unsigned int)positions.size(), sitk::sitkUInt16);

  sitk::ImageFileWriter writer;
  writer.KeepOriginalImageUIDOn();

  for (const auto & spacingCase : spacingBetweenSlicesCases)
  {
    const sitk::PathType caseDir =
      dataFinder.GetOutputDirectory() + "/IO.ImageSeriesReader_DirectionFromSliceOrder/" + spacingCase.first;
    if (itksys::SystemTools::FileExists(caseDir))
    {
      itksys::SystemTools::RemoveADirectory(caseDir);
    }
    itksys::SystemTools::MakeDirectory(caseDir);

    std::vector<std::string> fileNames;
    for (size_t i = 0; i < positions.size(); ++i)
    {
      auto slice = sitk::Extract(image, { 2, 2, 1 }, { 0, 0, static_cast<int>(i) });
      slice.SetMetaData("0020|0032", positions[i]);          // Image Position (Patient)
      slice.SetMetaData("0020|0037", orientation);           // Image Orientation (Patient)
      slice.SetMetaData("0008|0060", "CT");                  // Modality
      slice.SetMetaData("0020|0013", std::to_string(i + 1)); // Instance Number
      slice.SetMetaData("0010|0010", "Test^Patient");
      // Distinct Series Instance UID per slice.
      slice.SetMetaData("0020|000e", "1.2.3.4.5.6.7.8." + std::to_string(i + 1));
      if (!spacingCase.second.empty())
      {
        slice.SetMetaData("0018|0088", spacingCase.second); // Spacing Between Slices
      }

      const sitk::PathType fileName = caseDir + "/" + std::to_string(i) + ".dcm";
      writer.SetFileName(fileName);
      writer.Execute(slice);
      fileNames.push_back(fileName);
    }

    // NOTE: the written SpacingBetweenSlices value is not asserted —
    // GDCM derives it from image spacing, so it may differ from the
    // value set above. The direction assertions are unaffected.
    sitk::ImageSeriesReader reader;

    // Top-to-bottom: slices step in -z, third direction column (0,0,-1),
    // origin at the first slice position.
    reader.SetFileNames(fileNames);
    sitk::Image imageTopToBottom = reader.Execute();
    EXPECT_EQ(imageTopToBottom.GetSize(), std::vector<unsigned int>({ 2, 2, 3 }));
    EXPECT_EQ(imageTopToBottom.GetOrigin(), std::vector<double>({ -216.5, -216.5, 70.0 }))
      << "SpacingBetweenSlices case '" << spacingCase.first << "'";
    EXPECT_EQ(imageTopToBottom.GetDirection(), std::vector<double>({ 1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, -1.0 }))
      << "SpacingBetweenSlices case '" << spacingCase.first << "'";
    EXPECT_NEAR(imageTopToBottom.GetSpacing()[2], 257.5, 1e-6)
      << "SpacingBetweenSlices case '" << spacingCase.first << "'";
    // Physical z of the first/last planes must match the first/last
    // files' positions.
    EXPECT_NEAR(imageTopToBottom.TransformIndexToPhysicalPoint({ 0, 0, 0 })[2], 70.0, 1e-6)
      << "SpacingBetweenSlices case '" << spacingCase.first << "'";
    EXPECT_NEAR(imageTopToBottom.TransformIndexToPhysicalPoint({ 0, 0, 2 })[2], -445.0, 1e-6)
      << "SpacingBetweenSlices case '" << spacingCase.first << "'";

    // Bottom-to-top: slices step in +z, third direction column (0,0,+1),
    // origin at the last slice position.
    std::vector<std::string> reversedFileNames(fileNames.rbegin(), fileNames.rend());
    reader.SetFileNames(reversedFileNames);
    sitk::Image imageBottomToTop = reader.Execute();
    EXPECT_EQ(imageBottomToTop.GetSize(), std::vector<unsigned int>({ 2, 2, 3 }));
    EXPECT_EQ(imageBottomToTop.GetOrigin(), std::vector<double>({ -216.5, -216.5, -445.0 }))
      << "SpacingBetweenSlices case '" << spacingCase.first << "'";
    EXPECT_EQ(imageBottomToTop.GetDirection(), std::vector<double>({ 1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0 }))
      << "SpacingBetweenSlices case '" << spacingCase.first << "'";
    EXPECT_NEAR(imageBottomToTop.GetSpacing()[2], 257.5, 1e-6)
      << "SpacingBetweenSlices case '" << spacingCase.first << "'";
    EXPECT_NEAR(imageBottomToTop.TransformIndexToPhysicalPoint({ 0, 0, 0 })[2], -445.0, 1e-6)
      << "SpacingBetweenSlices case '" << spacingCase.first << "'";
    EXPECT_NEAR(imageBottomToTop.TransformIndexToPhysicalPoint({ 0, 0, 2 })[2], 70.0, 1e-6)
      << "SpacingBetweenSlices case '" << spacingCase.first << "'";
  }
}


TEST(IO, ImageSeriesWriter)
{

  sitk::ImageSeriesWriter writer;

  EXPECT_FALSE(writer.GetUseCompression());
  writer.UseCompressionOn();
  EXPECT_TRUE(writer.GetUseCompression());
  writer.UseCompressionOff();
  EXPECT_FALSE(writer.GetUseCompression());

  EXPECT_EQ(writer.GetCompressor(), "");
  EXPECT_EQ(writer.GetCompressionLevel(), -1);

  EXPECT_NO_THROW(writer.ToString());


  std::vector<sitk::PathType> fileNames;
  fileNames.push_back(dataFinder.GetOutputDirectory() + "/ImageSeriesWriter_1.png");
  fileNames.push_back(dataFinder.GetOutputDirectory() + "/ImageSeriesWriter_2.png");
  fileNames.push_back(dataFinder.GetOutputDirectory() + "/ImageSeriesWriter_3.png");

  std::vector<unsigned int> size;
  size.push_back(10);
  size.push_back(10);
  size.push_back(3);

  sitk::Image image(size, sitk::sitkUInt8);

  EXPECT_ANY_THROW(writer.Execute(image));

  writer.SetFileNames(fileNames);

  EXPECT_EQ(writer.GetFileNames().size(), 3u);

  EXPECT_NO_THROW(writer.Execute(image));

  fileNames.push_back(dataFinder.GetOutputDirectory() + "/ImageSeriesWriter_4.png");
  EXPECT_ANY_THROW(sitk::WriteImage(image, fileNames));

  fileNames.pop_back();
  fileNames.pop_back();

  EXPECT_ANY_THROW(sitk::WriteImage(image, fileNames));

  fileNames.resize(0);
  writer.SetFileNames(fileNames);
  EXPECT_ANY_THROW(writer.Execute(image));

  // Check writing DICOM series throws an exception
  fileNames.clear();
  fileNames.push_back(dataFinder.GetOutputDirectory() + "/ImageSeriesWriter_1.dcm");
  fileNames.push_back(dataFinder.GetOutputDirectory() + "/ImageSeriesWriter_2.dcm");
  fileNames.push_back(dataFinder.GetOutputDirectory() + "/ImageSeriesWriter_3.dcm");

  EXPECT_ANY_THROW(sitk::WriteImage(image, fileNames));

  writer.SetFileNames(fileNames);
  EXPECT_ANY_THROW(writer.Execute(image));

  fileNames.clear();
  fileNames.push_back(dataFinder.GetOutputDirectory() + "/ImageSeriesWriter_1.DICOM");
  fileNames.push_back(dataFinder.GetOutputDirectory() + "/ImageSeriesWriter_2.DICOM");
  fileNames.push_back(dataFinder.GetOutputDirectory() + "/ImageSeriesWriter_3.DICOM");

  EXPECT_ANY_THROW(sitk::WriteImage(image, fileNames));

  std::vector<std::string> ios;
  EXPECT_NO_THROW(ios = writer.GetRegisteredImageIOs());
  EXPECT_TRUE(std::find(ios.begin(), ios.end(), "GDCMImageIO") != ios.end());
}


TEST(IO, VectorImageSeriesWriter)
{


  std::vector<sitk::PathType> fileNames;
  fileNames.push_back(dataFinder.GetOutputDirectory() + "/VectorImageSeriesWriter_1.png");
  fileNames.push_back(dataFinder.GetOutputDirectory() + "/VectorImageSeriesWriter_2.png");
  fileNames.push_back(dataFinder.GetOutputDirectory() + "/VectorImageSeriesWriter_3.png");

  std::vector<unsigned int> size;
  size.push_back(10);
  size.push_back(10);
  size.push_back(3);

  sitk::Image image = sitk::PhysicalPointSource(sitk::sitkVectorUInt8, size);

  sitk::ImageSeriesWriter writer;
  writer.SetFileNames(fileNames);

  EXPECT_NO_THROW(writer.Execute(image));


  sitk::Image result = sitk::ReadImage(fileNames[0]);

  EXPECT_EQ("1729319806705e94181c9b9f4bd5e0ac854935db", sitk::Hash(result));
}

TEST(IO, ImageFileReader_ImageInformation)
{
  const std::string dicomFile1 = dataFinder.GetDirectory() + "/Input/DicomSeries/Image0075.dcm";
  const std::string file2 = dataFinder.GetDirectory() + "/Input/fruit.png";

  sitk::ImageFileReader reader;
  reader.SetFileName(dicomFile1);
  EXPECT_EQ(reader.GetPixelID(), sitk::sitkUnknown);
  EXPECT_EQ(reader.GetPixelIDValue(), sitk::sitkUnknown);
  EXPECT_EQ(reader.GetDimension(), 0u);
  EXPECT_EQ(reader.GetNumberOfComponents(), 0u);
  EXPECT_VECTOR_DOUBLE_NEAR(reader.GetOrigin(), std::vector<double>(), 1e-8);
  EXPECT_VECTOR_DOUBLE_NEAR(reader.GetSpacing(), std::vector<double>(), 1e-8);
  EXPECT_VECTOR_DOUBLE_NEAR(reader.GetDirection(), std::vector<double>(), 1e-8);
  EXPECT_VECTOR_NEAR(reader.GetSize(), std::vector<int>(), 1e-10);
  EXPECT_ANY_THROW(reader.GetMetaDataKeys());
  EXPECT_ANY_THROW(reader.HasMetaDataKey("nothing"));
  EXPECT_ANY_THROW(reader.GetMetaData("nothing"));


  sitk::Image image = sitk::ReadImage(dicomFile1);
  reader.ReadImageInformation();

  EXPECT_EQ(reader.GetPixelID(), sitk::sitkInt16);
  EXPECT_EQ(reader.GetPixelID(), image.GetPixelID());
  EXPECT_EQ(reader.GetPixelIDValue(), sitk::sitkInt16);
  EXPECT_EQ(reader.GetPixelIDValue(), image.GetPixelIDValue());
  EXPECT_EQ(reader.GetDimension(), 3u);
  EXPECT_EQ(reader.GetDimension(), image.GetDimension());
  EXPECT_EQ(reader.GetNumberOfComponents(), 1u);
  EXPECT_EQ(reader.GetNumberOfComponents(), image.GetNumberOfComponentsPerPixel());
  EXPECT_VECTOR_DOUBLE_NEAR(reader.GetOrigin(), v3(-112, -21.687999, 126.894000), 1e-6);
  EXPECT_VECTOR_DOUBLE_NEAR(reader.GetOrigin(), image.GetOrigin(), 1e-6);
  EXPECT_VECTOR_DOUBLE_NEAR(reader.GetSpacing(), v3(0.859375, 0.8593899, 1.600000), 1e-6);
  EXPECT_VECTOR_DOUBLE_NEAR(reader.GetSpacing(), image.GetSpacing(), 1e-6);
  EXPECT_VECTOR_DOUBLE_NEAR(
    reader.GetDirection(),
    v9(1, 0, -0, 0, 0.46665081166793676, 0.88444164305490258, 0, -0.88444164305490258, 0.46665081166793676),
    1e-8);
  EXPECT_VECTOR_DOUBLE_NEAR(reader.GetDirection(), image.GetDirection(), 1e-16);
  EXPECT_VECTOR_NEAR(reader.GetSize(), v3(256.0, 256.0, 1.0), 1e-10);

  std::vector<std::string> keys = reader.GetMetaDataKeys();
  for (unsigned int i = 0; i < keys.size(); ++i)
  {
    EXPECT_TRUE(reader.HasMetaDataKey(keys[i]));
    EXPECT_TRUE(image.HasMetaDataKey(keys[i]));
    EXPECT_NO_THROW(reader.GetMetaData(keys[i]));
  }
  EXPECT_EQ(reader.GetMetaData("0008|0031"), "153128");

  // Checks that a  reader updates exiting information
  reader.SetFileName(file2);
  reader.Execute();

  EXPECT_EQ(reader.GetPixelID(), sitk::sitkVectorUInt8);
  EXPECT_EQ(reader.GetPixelIDValue(), sitk::sitkVectorUInt8);
  EXPECT_EQ(reader.GetDimension(), 2u);
  EXPECT_EQ(reader.GetNumberOfComponents(), 3u);
  EXPECT_VECTOR_DOUBLE_NEAR(reader.GetOrigin(), v2(0.0, 0.0), 1e-8);
  EXPECT_VECTOR_DOUBLE_NEAR(reader.GetSpacing(), v2(1.0, 1.0), 1e-8);
  EXPECT_VECTOR_DOUBLE_NEAR(reader.GetDirection(), v4(1.0, 0.0, 0.0, 1.0), 1e-8);
  EXPECT_VECTOR_NEAR(reader.GetSize(), v2(179.0, 240.0), 1e-10);
  EXPECT_EQ(reader.GetMetaDataKeys().size(), 0u);
}


TEST(IO, ImageFileReader_SetImageIO)
{
  namespace sitk = itk::simple;

  sitk::HashImageFilter hasher;
  sitk::ImageFileReader reader;
  sitk::Image           image;

  EXPECT_EQ("", reader.GetImageIO());

  reader.SetFileName(dataFinder.GetFile("Input/RA-Slice-Short.png"));

  reader.SetImageIO("SomethingThatDoesNotExist");
  EXPECT_ANY_THROW(reader.ReadImageInformation());
  EXPECT_ANY_THROW(reader.Execute());
  EXPECT_EQ("SomethingThatDoesNotExist", reader.GetImageIO());

  reader.SetImageIO("MetaImageIO");
  EXPECT_ANY_THROW(reader.Execute());
  EXPECT_ANY_THROW(reader.ReadImageInformation());

  reader.SetImageIO("PNGImageIO");
  EXPECT_EQ("PNGImageIO", reader.GetImageIO());
  EXPECT_NO_THROW(reader.ReadImageInformation());

  EXPECT_VECTOR_NEAR(v2(64, 64), reader.GetSize(), 0.0);
  EXPECT_EQ(2u, reader.GetDimension());
  EXPECT_EQ(1u, reader.GetNumberOfComponents());


  EXPECT_NO_THROW(image = reader.Execute());
  EXPECT_EQ("PNGImageIO", reader.GetImageIO());
  EXPECT_EQ("bf0f7bae60b0322222e224941c31f37a981901aa", hasher.Execute(image));


  ASSERT_NE(image.GetITKBase(), nullptr);
  EXPECT_EQ(2u, image.GetDimension());
  EXPECT_EQ(64u, image.GetWidth());
  EXPECT_EQ(64u, image.GetHeight());
  EXPECT_EQ(0u, image.GetDepth());
}


TEST(IO, ImageFileReader_GetImageIOFromFileName)
{
  namespace sitk = itk::simple;

  std::string imageio;

  const std::string filename1 = dataFinder.GetFile("Input/RA-Slice-Short.png");
  EXPECT_EQ("PNGImageIO", sitk::ImageFileReader::GetImageIOFromFileName(filename1));

  const std::string filename2 = dataFinder.GetFile("Input/cthead1-Float.mha");
  EXPECT_EQ("MetaImageIO", sitk::ImageFileReader::GetImageIOFromFileName(filename2));

  EXPECT_NO_THROW(imageio = sitk::ImageFileReader::GetImageIOFromFileName("file_does_not_exist"));
  EXPECT_EQ("", imageio);
}


TEST(IO, ImageFileReader_CanStreamRead)
{
  namespace sitk = itk::simple;

  sitk::Image image = sitk::Image(10, 10, sitk::sitkUInt8);

  sitk::ImageFileReader reader;

  // Default constructed reader has not read any file yet.
  EXPECT_FALSE(reader.CanStreamRead());

  // Formats whose ImageIO is expected to support streamed reading for an
  // uncompressed, freshly written file. Formats that currently do not
  // support streaming are intentionally not tested here, so that ITK adding
  // streaming support for them in the future does not break this test.
  struct FormatExpectation
  {
    std::string extension;
    std::string imageIOName;
  };

  const FormatExpectation formats[] = {
    // Overrides CanStreamRead() and reports true when uncompressed/binary.
    { "mha", "MetaImageIO" },
    { "vtk", "VTKImageIO" },
    // Derive from itk::StreamingImageIOBase, which reports true unconditionally.
    { "hdf5", "HDF5ImageIO" },
    { "mrc", "MRCImageIO" },
  };

  for (const auto & format : formats)
  {
    const std::string filename = dataFinder.GetOutputFile("IO.ImageFileReader_CanStreamRead." + format.extension);

    ASSERT_NO_THROW(sitk::WriteImage(image, filename)) << "writing " << filename;

    EXPECT_EQ(format.imageIOName, sitk::ImageFileReader::GetImageIOFromFileName(filename))
      << "ImageIO for " << filename;

    reader.SetFileName(filename);
    ASSERT_NO_THROW(reader.ReadImageInformation()) << "reading information for " << filename;
    EXPECT_TRUE(reader.CanStreamRead()) << "CanStreamRead for " << filename;

    // Execute must agree, without requiring a prior call to ReadImageInformation.
    sitk::ImageFileReader freshReader;
    freshReader.SetFileName(filename);
    ASSERT_NO_THROW(freshReader.Execute()) << "executing " << filename;
    EXPECT_TRUE(freshReader.CanStreamRead()) << "CanStreamRead for " << filename;
  }

  // MetaImageIO: streaming is disabled when the file is compressed.
  const std::string     mhaFilename = dataFinder.GetOutputFile("IO.ImageFileReader_CanStreamRead.mha");
  sitk::ImageFileWriter compressedWriter;
  compressedWriter.SetFileName(mhaFilename);
  compressedWriter.UseCompressionOn();
  compressedWriter.Execute(image);
  reader.SetFileName(mhaFilename);
  reader.ReadImageInformation();
  EXPECT_FALSE(reader.CanStreamRead());
}


TEST(IO, ImageFileReader_Extract1)
{

  sitk::ImageFileReader reader;
  EXPECT_EQ(reader.GetExtractIndex(), std::vector<int>());

  EXPECT_EQ(reader.GetExtractSize(), std::vector<unsigned int>());

  reader.SetFileName(dataFinder.GetFile("Input/cthead1-Float.mha"));

  ASSERT_NO_THROW(reader.ReadImageInformation());

  const std::vector<uint64_t> fullSize64 = reader.GetSize();

  sitk::Image fullImage = reader.Execute();

  EXPECT_VECTOR_NEAR(reader.GetSize(), fullImage.GetSize(), 1e-10);

  std::vector<unsigned int> extractSize(fullSize64.size());
  for (size_t i = 0; i < extractSize.size(); ++i)
  {
    extractSize[i] = std::max(1u, static_cast<unsigned int>(fullSize64[i] / 2));
  }

  reader.SetExtractSize(extractSize);
  EXPECT_EQ(extractSize, reader.GetExtractSize());

  sitk::Image extractImage1 = reader.Execute();

  EXPECT_EQ(fullSize64, reader.GetSize());
  EXPECT_EQ(extractSize, extractImage1.GetSize());
  EXPECT_EQ(fullImage.GetOrigin(), reader.GetOrigin());
  EXPECT_EQ(fullImage.GetOrigin(), extractImage1.GetOrigin());
  EXPECT_EQ(fullImage.GetPixelAsFloat(std::vector<uint32_t>(2, 0)),
            extractImage1.GetPixelAsFloat(std::vector<uint32_t>(2, 0)));
  EXPECT_EQ(fullImage.GetPixelAsFloat(std::vector<uint32_t>(2, 13)),
            extractImage1.GetPixelAsFloat(std::vector<uint32_t>(2, 13)));

  std::vector<int> extractIndex(fullSize64.size());
  std::fill(extractIndex.begin(), extractIndex.end(), 2);

  reader.SetExtractIndex(extractIndex);
  EXPECT_EQ(extractIndex, reader.GetExtractIndex());

  sitk::Image extractImage2 = reader.Execute();

  EXPECT_EQ(fullSize64, reader.GetSize());
  EXPECT_EQ(extractSize, extractImage1.GetSize());
  EXPECT_EQ(fullImage.GetOrigin(), reader.GetOrigin());
  EXPECT_NE(fullImage.GetOrigin(), extractImage2.GetOrigin());
  EXPECT_EQ(fullImage.GetPixelAsFloat(std::vector<uint32_t>(2, 2)),
            extractImage2.GetPixelAsFloat(std::vector<uint32_t>(2, 0)));
  EXPECT_EQ(fullImage.GetPixelAsFloat(std::vector<uint32_t>(2, 15)),
            extractImage2.GetPixelAsFloat(std::vector<uint32_t>(2, 13)));
}


TEST(IO, NrrdNumericMetadata)
{
  sitk::Image image(5, 4, 3, sitk::sitkUInt8);
  image.SetMetaData("NRRD_thicknesses[0]", "NaN");
  image.SetMetaData("NRRD_thicknesses[1]", " +8.5e0\t");
  itk::EncapsulateMetaData<double>(image.GetITKBase()->GetMetaDataDictionary(), "NRRD_thicknesses[2]", 6.25);
  image.SetMetaData("NRRD_old min", "-1.25");
  image.SetMetaData("NRRD_old max", "9.75e0");
  image.SetMetaData("test_string", "unchanged");

  const auto filename = dataFinder.GetOutputFile("NrrdNumericMetadata.nrrd");
  sitk::WriteImage(image, filename);
  const auto result = sitk::ReadImage(filename);
  EXPECT_FALSE(result.HasMetaDataKey("NRRD_thicknesses[0]"));
  EXPECT_EQ("8.5", result.GetMetaData("NRRD_thicknesses[1]"));
  EXPECT_EQ("6.25", result.GetMetaData("NRRD_thicknesses[2]"));
  EXPECT_EQ("-1.25", result.GetMetaData("NRRD_old min"));
  EXPECT_EQ("9.75", result.GetMetaData("NRRD_old max"));
  EXPECT_EQ("unchanged", result.GetMetaData("test_string"));
  EXPECT_EQ(" +8.5e0\t", image.GetMetaData("NRRD_thicknesses[1]"));

  for (const char * invalid : { "8.5 invalid", "8,5", "", "1e999" })
  {
    SCOPED_TRACE(invalid);
    image.SetMetaData("NRRD_thicknesses[1]", invalid);
    EXPECT_ANY_THROW(sitk::WriteImage(image, filename));
  }

  const auto metaImageFilename = dataFinder.GetOutputFile("NrrdNumericMetadata.mha");
  sitk::WriteImage(image, metaImageFilename);
  EXPECT_EQ("1e999", sitk::ReadImage(metaImageFilename).GetMetaData("NRRD_thicknesses[1]"));
}


TEST(IO, NrrdNumericMetadataCommaLocale)
{
  struct RestoreNumericLocale
  {
    const std::string previous = std::setlocale(LC_NUMERIC, nullptr);
    ~RestoreNumericLocale() { std::setlocale(LC_NUMERIC, previous.c_str()); }
  } restore;

  const char * selected = nullptr;
  for (const char * name : { "de_DE.UTF-8", "de_DE.utf8", "German_Germany.1252" })
  {
    selected = std::setlocale(LC_NUMERIC, name);
    if (selected)
    {
      break;
    }
  }
  if (!selected)
  {
    GTEST_SKIP() << "No German decimal-comma locale available.";
  }
  ASSERT_STREQ(",", std::localeconv()->decimal_point);
  const std::string activeLocale = selected;

  sitk::Image image(5, 4, 3, sitk::sitkUInt8);
  image.SetMetaData("NRRD_thicknesses[1]", "8.5");
  image.SetMetaData("NRRD_old min", "-2.25e1");

  const auto filename = dataFinder.GetOutputFile("NrrdNumericMetadataCommaLocale.nrrd");
  sitk::WriteImage(image, filename);
  const auto result = sitk::ReadImage(filename);
  EXPECT_EQ("8.5", result.GetMetaData("NRRD_thicknesses[1]"));
  EXPECT_EQ("-22.5", result.GetMetaData("NRRD_old min"));
  EXPECT_EQ(activeLocale, std::setlocale(LC_NUMERIC, nullptr));
}

TEST(IO, ImageFileReader_Extract2)
{

  sitk::Image generatedImage(100, 100, 100, sitk::sitkInt16);
  generatedImage.SetOrigin(v3(2.0, 4.0, 6.0));
  generatedImage.SetSpacing(v3(1.0, 2.0, 3.0));

  generatedImage = sitk::AdditiveGaussianNoise(generatedImage, 256.0, 0.0, 99u);

  generatedImage.SetMetaData("MyKey", "my_value");

  const ::testing::TestInfo * info = ::testing::UnitTest::GetInstance()->current_test_info();
  std::string                 filename = std::string(info->test_case_name()) + "." + info->name() + ".mha";
  filename = dataFinder.GetOutputFile(filename);

  sitk::WriteImage(generatedImage, filename);

  std::vector<int>          extractIndex(0);
  std::vector<unsigned int> extractSize(0);

  sitk::ImageFileReader reader;

  //
  // Test extraction with zero sized extract properties
  //
  reader.SetFileName(filename);
  reader.SetExtractIndex(extractIndex);
  reader.SetExtractSize(extractSize);

  sitk::Image result;
  EXPECT_NO_THROW(result = reader.Execute());
  EXPECT_EQ(sitk::Hash(generatedImage), sitk::Hash(result));
  EXPECT_TRUE(reader.HasMetaDataKey("MyKey"));
  EXPECT_EQ("my_value", reader.GetMetaData("MyKey"));
  EXPECT_TRUE(result.HasMetaDataKey("MyKey"));
  EXPECT_EQ("my_value", result.GetMetaData("MyKey"));
  EXPECT_EQ(generatedImage.GetOrigin(), result.GetOrigin());
  EXPECT_EQ(generatedImage.GetSpacing(), result.GetSpacing());

  extractIndex.resize(3);
  extractSize.resize(3);

  //
  // Test extraction with a 3d roi
  //
  extractIndex[0] = 1;
  extractIndex[1] = 2;
  extractIndex[2] = 3;

  extractSize[0] = 2;
  extractSize[1] = 3;
  extractSize[2] = 5;

  reader.SetExtractIndex(extractIndex);
  EXPECT_EQ(extractIndex, reader.GetExtractIndex());
  reader.SetExtractSize(extractSize);
  EXPECT_EQ(extractSize, reader.GetExtractSize());

  EXPECT_NO_THROW(result = reader.Execute());
  EXPECT_EQ(sitk::Hash(sitk::RegionOfInterest(generatedImage, extractSize, extractIndex)), sitk::Hash(result));
  EXPECT_TRUE(reader.HasMetaDataKey("MyKey"));
  EXPECT_EQ("my_value", reader.GetMetaData("MyKey"));
  EXPECT_TRUE(result.HasMetaDataKey("MyKey"));
  EXPECT_EQ("my_value", result.GetMetaData("MyKey"));
  EXPECT_EQ(generatedImage.GetSpacing(), result.GetSpacing());
  EXPECT_EQ(v3(3.0, 8.0, 15.0), result.GetOrigin());
  EXPECT_EQ(3u, result.GetDimension());
  EXPECT_EQ(extractSize, result.GetSize());


  //
  // Test extraction with collapsing x-dim
  //
  extractIndex[0] = 2;
  extractIndex[1] = 3;
  extractIndex[2] = 4;

  extractSize[0] = 0;
  extractSize[1] = 1;
  extractSize[2] = 2;

  reader.SetExtractIndex(extractIndex);
  EXPECT_EQ(extractIndex, reader.GetExtractIndex());
  reader.SetExtractSize(extractSize);
  EXPECT_EQ(extractSize, reader.GetExtractSize());

  result = reader.Execute();

  EXPECT_EQ(sitk::Hash(sitk::Extract(generatedImage, extractSize, extractIndex)), sitk::Hash(result));
  EXPECT_TRUE(reader.HasMetaDataKey("MyKey"));
  EXPECT_EQ("my_value", reader.GetMetaData("MyKey"));
  EXPECT_TRUE(result.HasMetaDataKey("MyKey"));
  EXPECT_EQ("my_value", result.GetMetaData("MyKey"));
  EXPECT_EQ(v2(2.0, 3.0), result.GetSpacing());
  EXPECT_EQ(v2(10.0, 18.0), result.GetOrigin());
  EXPECT_EQ(2u, result.GetDimension());
  EXPECT_EQ(1u, result.GetSize()[0]);
  EXPECT_EQ(2u, result.GetSize()[1]);

  //
  // Test extraction with collapsing y-dim
  //
  extractIndex[0] = 2;
  extractIndex[1] = 5;
  extractIndex[2] = 7;

  extractSize[0] = 3;
  extractSize[1] = 0;
  extractSize[2] = 5;

  reader.SetExtractIndex(extractIndex);
  EXPECT_EQ(extractIndex, reader.GetExtractIndex());
  reader.SetExtractSize(extractSize);
  EXPECT_EQ(extractSize, reader.GetExtractSize());

  EXPECT_NO_THROW(result = reader.Execute());

  EXPECT_EQ(sitk::Hash(sitk::Extract(generatedImage, extractSize, extractIndex)), sitk::Hash(result));
  EXPECT_TRUE(reader.HasMetaDataKey("MyKey"));
  EXPECT_EQ("my_value", reader.GetMetaData("MyKey"));
  EXPECT_TRUE(result.HasMetaDataKey("MyKey"));
  EXPECT_EQ("my_value", result.GetMetaData("MyKey"));
  EXPECT_EQ(v2(1.0, 3.0), result.GetSpacing());
  EXPECT_EQ(v2(4.0, 27.0), result.GetOrigin());
  EXPECT_EQ(2u, result.GetDimension());
  EXPECT_EQ(3u, result.GetSize()[0]);
  EXPECT_EQ(5u, result.GetSize()[1]);

  //
  // Test extraction with collapsing z-dim
  //
  extractIndex[0] = 1;
  extractIndex[1] = 3;
  extractIndex[2] = 5;

  extractSize[0] = 3;
  extractSize[1] = 5;
  extractSize[2] = 0;

  reader.SetExtractIndex(extractIndex);
  EXPECT_EQ(extractIndex, reader.GetExtractIndex());
  reader.SetExtractSize(extractSize);
  EXPECT_EQ(extractSize, reader.GetExtractSize());

  EXPECT_NO_THROW(result = reader.Execute());

  EXPECT_EQ(sitk::Hash(sitk::Extract(generatedImage, extractSize, extractIndex)), sitk::Hash(result));
  EXPECT_TRUE(reader.HasMetaDataKey("MyKey"));
  EXPECT_EQ("my_value", reader.GetMetaData("MyKey"));
  EXPECT_TRUE(result.HasMetaDataKey("MyKey"));
  EXPECT_EQ("my_value", result.GetMetaData("MyKey"));
  EXPECT_EQ(v2(1.0, 2.0), result.GetSpacing());
  EXPECT_EQ(v2(3.0, 10.0), result.GetOrigin());
  EXPECT_EQ(2u, result.GetDimension());
  EXPECT_EQ(3u, result.GetSize()[0]);
  EXPECT_EQ(5u, result.GetSize()[1]);
}


// Size [w,h] for a 3-D file is documented as equivalent to [w,h,0].
TEST(IO, ImageFileReader_ExtractImplicitZero)
{
  sitk::Image generatedImage(50, 60, 70, sitk::sitkInt16);
  generatedImage.SetOrigin(v3(1.0, 2.0, 3.0));
  generatedImage.SetSpacing(v3(0.5, 0.6, 0.7));
  // Rotation about z so the collapsed 2-D direction is not the identity.
  const double c = std::cos(0.5);
  const double s = std::sin(0.5);
  generatedImage.SetDirection({ c, -s, 0.0, s, c, 0.0, 0.0, 0.0, 1.0 });
  // Distinct values so that reading the wrong slice changes the hash.
  int16_t * buffer = generatedImage.GetBufferAsInt16();
  for (size_t i = 0; i < generatedImage.GetNumberOfPixels(); ++i)
  {
    buffer[i] = static_cast<int16_t>((i * 2654435761u) >> 16);
  }

  const ::testing::TestInfo * info = ::testing::UnitTest::GetInstance()->current_test_info();
  std::string                 filename = std::string(info->test_case_name()) + "." + info->name() + ".mha";
  filename = dataFinder.GetOutputFile(filename);
  sitk::WriteImage(generatedImage, filename);

  const std::vector<int> extractIndex{ 3, 4, 5 };
  const sitk::Image      expected = sitk::Extract(
    generatedImage, { 20u, 30u, 0u }, extractIndex, sitk::ExtractImageFilter::DIRECTIONCOLLAPSETOSUBMATRIX);

  sitk::ImageFileReader reader;
  reader.SetFileName(filename);
  reader.SetExtractIndex(extractIndex);

  for (const auto & extractSize : { std::vector<unsigned int>{ 20u, 30u, 0u }, std::vector<unsigned int>{ 20u, 30u } })
  {
    reader.SetExtractSize(extractSize);
    const sitk::Image result = reader.Execute();

    EXPECT_EQ(2u, result.GetDimension());
    EXPECT_EQ(sitk::Hash(expected), sitk::Hash(result));
    EXPECT_VECTOR_DOUBLE_NEAR(expected.GetOrigin(), result.GetOrigin(), 1e-10);
    EXPECT_VECTOR_DOUBLE_NEAR(expected.GetSpacing(), result.GetSpacing(), 1e-10);
    EXPECT_VECTOR_DOUBLE_NEAR(expected.GetDirection(), result.GetDirection(), 1e-10);
  }
}


TEST(IO, ImageFileReader_ExtractImplicitZero4D)
{
  if (SITK_MAX_DIMENSION < 4)
  {
    GTEST_SKIP() << "4D images are not supported.";
  }

  sitk::Image generatedImage(std::vector<unsigned int>{ 10, 12, 14, 6 }, sitk::sitkInt16);
  generatedImage.SetOrigin(std::vector<double>{ 1.0, 2.0, 3.0, 4.0 });
  generatedImage.SetSpacing(std::vector<double>{ 0.5, 0.6, 0.7, 0.8 });
  const double c = std::cos(0.5);
  const double s = std::sin(0.5);
  generatedImage.SetDirection({ c, -s, 0.0, 0.0, s, c, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0 });
  // Filters do not support 4D; fill with distinct values so reading the wrong slice changes the hash.
  int16_t * buffer = generatedImage.GetBufferAsInt16();
  for (size_t i = 0; i < generatedImage.GetNumberOfPixels(); ++i)
  {
    buffer[i] = static_cast<int16_t>((i * 2654435761u) >> 16);
  }

  const ::testing::TestInfo * info = ::testing::UnitTest::GetInstance()->current_test_info();
  std::string                 filename = std::string(info->test_case_name()) + "." + info->name() + ".mha";
  filename = dataFinder.GetOutputFile(filename);
  sitk::WriteImage(generatedImage, filename);

  const std::vector<int> extractIndex{ 1, 2, 3, 4 };
  const sitk::Image      expected = sitk::Extract(
    generatedImage, { 5u, 6u, 7u, 0u }, extractIndex, sitk::ExtractImageFilter::DIRECTIONCOLLAPSETOSUBMATRIX);

  sitk::ImageFileReader reader;
  reader.SetFileName(filename);
  reader.SetExtractIndex(extractIndex);

  for (const auto & extractSize :
       { std::vector<unsigned int>{ 5u, 6u, 7u, 0u }, std::vector<unsigned int>{ 5u, 6u, 7u } })
  {
    reader.SetExtractSize(extractSize);
    const sitk::Image result = reader.Execute();

    EXPECT_EQ(3u, result.GetDimension());
    EXPECT_EQ(sitk::Hash(expected), sitk::Hash(result));
    EXPECT_VECTOR_DOUBLE_NEAR(expected.GetOrigin(), result.GetOrigin(), 1e-10);
    EXPECT_VECTOR_DOUBLE_NEAR(expected.GetSpacing(), result.GetSpacing(), 1e-10);
    EXPECT_VECTOR_DOUBLE_NEAR(expected.GetDirection(), result.GetDirection(), 1e-10);
  }
}


TEST(IO, ImageFileReader_ExtractDirectionCollapseStrategy)
{
  const std::vector<double> identity2D = { 1.0, 0.0, 0.0, 1.0 };

  sitk::ImageFileReader reader;
  EXPECT_EQ(sitk::ImageFileReader::COLLAPSETOSUBMATRIX, reader.GetDirectionCollapseToStrategy());

  const ::testing::TestInfo * info = ::testing::UnitTest::GetInstance()->current_test_info();
  const std::string           prefix = std::string(info->test_case_name()) + "." + info->name();

  // Rotation about z: the 2x2 sub-matrix of the x-y axes is a valid rotation.
  sitk::Image image(10, 11, 12, sitk::sitkInt16);
  image.SetDirection({ 0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0 });
  const std::string filenameZ = dataFinder.GetOutputFile(prefix + "_Z.mha");
  sitk::WriteImage(image, filenameZ);

  reader.SetFileName(filenameZ);
  reader.SetExtractSize({ 10, 11, 0 });

  EXPECT_EQ(sitk::ImageFileReader::COLLAPSETOSUBMATRIX, reader.GetDirectionCollapseToStrategy());
  EXPECT_VECTOR_NEAR(reader.Execute().GetDirection(), std::vector<double>({ 0.0, -1.0, 1.0, 0.0 }), 1e-10);

  reader.SetDirectionCollapseToStrategy(sitk::ImageFileReader::COLLAPSETOIDENTITY);
  EXPECT_EQ(sitk::ImageFileReader::COLLAPSETOIDENTITY, reader.GetDirectionCollapseToStrategy());
  EXPECT_VECTOR_NEAR(reader.Execute().GetDirection(), identity2D, 1e-10);

  reader.SetDirectionCollapseToStrategy(sitk::ImageFileReader::COLLAPSETOGUESS);
  EXPECT_VECTOR_NEAR(reader.Execute().GetDirection(), std::vector<double>({ 0.0, -1.0, 1.0, 0.0 }), 1e-10);

  // Rotation about x: the x-z sub-matrix collapsing the y axis is singular.
  image.SetDirection({ 1.0, 0.0, 0.0, 0.0, 0.0, -1.0, 0.0, 1.0, 0.0 });
  const std::string filenameX = dataFinder.GetOutputFile(prefix + "_X.mha");
  sitk::WriteImage(image, filenameX);

  reader.SetFileName(filenameX);
  reader.SetExtractSize({ 10, 0, 12 });

  reader.SetDirectionCollapseToStrategy(sitk::ImageFileReader::COLLAPSETOSUBMATRIX);
  EXPECT_ANY_THROW(reader.Execute());

  reader.SetDirectionCollapseToStrategy(sitk::ImageFileReader::COLLAPSETOIDENTITY);
  EXPECT_VECTOR_NEAR(reader.Execute().GetDirection(), identity2D, 1e-10);

  reader.SetDirectionCollapseToStrategy(sitk::ImageFileReader::COLLAPSETOGUESS);
  EXPECT_VECTOR_NEAR(reader.Execute().GetDirection(), identity2D, 1e-10);
}


TEST(IO, ImageFileReader_5DExtract)
{
  const std::string file = dataFinder.GetDirectory() + "/Input/points_5d.mha";

  sitk::ImageFileReader reader;
  reader.SetFileName(file);

  reader.ReadImageInformation();

  EXPECT_EQ(reader.GetPixelID(), sitk::sitkVectorFloat32);
  EXPECT_EQ(reader.GetPixelIDValue(), sitk::sitkVectorFloat32);
  EXPECT_EQ(reader.GetDimension(), 5u);
  EXPECT_EQ(reader.GetNumberOfComponents(), 5u);
  EXPECT_VECTOR_DOUBLE_NEAR(reader.GetOrigin(), v5(0.0, 0.0, 0.0, 0.0, 0.0), 1e-8);
  EXPECT_VECTOR_DOUBLE_NEAR(reader.GetSpacing(), v5(1.0, 1.0, 1.0, 1.0, 1.0), 1e-6);
  std::vector<double> direction_i5(25u, 0.0);
  for (unsigned int i = 0; i < 5; ++i)
    direction_i5[i * 5 + i] = 1.0;
  EXPECT_VECTOR_DOUBLE_NEAR(reader.GetDirection(), direction_i5, 1e-8);
  EXPECT_VECTOR_NEAR(reader.GetSize(), v5(5.0, 5.0, 5.0, 5.0, 5.0), 1e-10);

  if (SITK_MAX_DIMENSION < 5)
  {
    EXPECT_ANY_THROW(reader.Execute());
  }
  else
  {
    sitk::Image output;
    EXPECT_NO_THROW(output = reader.Execute());
    EXPECT_VECTOR_DOUBLE_NEAR(output.GetOrigin(), reader.GetOrigin(), 1e-10);
    EXPECT_VECTOR_DOUBLE_NEAR(output.GetSpacing(), reader.GetSpacing(), 1e-10);
    EXPECT_VECTOR_DOUBLE_NEAR(output.GetDirection(), reader.GetDirection(), 1e-8);
  }

  std::vector<unsigned int> extractSize(5);
  std::vector<int>          extractIndex(5, 0);

  // extract first 3d region
  extractSize[0] = 5u;
  extractSize[1] = 5u;
  extractSize[2] = 5u;
  extractSize[3] = 0u;
  extractSize[4] = 0u;

  reader.SetExtractSize(extractSize);
  reader.SetExtractIndex(extractIndex);
  sitk::Image output = reader.Execute();

  EXPECT_EQ(output.GetSize(), std::vector<unsigned int>(3u, 5u));
  EXPECT_VECTOR_DOUBLE_NEAR(output.GetOrigin(), v3(0.0, 0.0, 0.0), 1e-10);
  EXPECT_VECTOR_DOUBLE_NEAR(output.GetSpacing(), v3(1.0, 1.0, 1.0), 1e-10);
  EXPECT_VECTOR_DOUBLE_NEAR(output.GetDirection(), v9(1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0), 1e-8);
  EXPECT_VECTOR_NEAR(output.GetPixelAsVectorFloat32(std::vector<uint32_t>(3u, 0u)), v5(0.0, 0.0, 0.0, 0.0, 0.0), 1e-10);
  EXPECT_VECTOR_NEAR(output.GetPixelAsVectorFloat32(std::vector<uint32_t>(3u, 4u)), v5(4.0, 4.0, 4.0, 0.0, 0.0), 1e-10);


  // extract  2d region
  extractSize[0] = 0u;
  extractSize[1] = 3u;
  extractSize[2] = 0u;
  extractSize[3] = 3u;
  extractSize[4] = 0u;

  extractIndex[0] = 1;
  extractIndex[1] = 1;
  extractIndex[2] = 2;
  extractIndex[3] = 2;
  extractIndex[4] = 4;


  reader.SetExtractSize(extractSize);
  reader.SetExtractIndex(extractIndex);
  output = reader.Execute();

  EXPECT_EQ(output.GetSize(), std::vector<unsigned int>(2u, 3u));
  EXPECT_VECTOR_DOUBLE_NEAR(output.GetOrigin(), v2(1.0, 2.0), 1e-10);
  EXPECT_VECTOR_DOUBLE_NEAR(output.GetSpacing(), v2(1.0, 1.0), 1e-10);
  EXPECT_VECTOR_DOUBLE_NEAR(output.GetDirection(), v4(1.0, 0.0, 0.0, 1.0), 1e-8);
  EXPECT_VECTOR_NEAR(output.GetPixelAsVectorFloat32(std::vector<uint32_t>(2u, 0u)), v5(1.0, 1.0, 2.0, 2.0, 4.0), 1e-10);
  EXPECT_VECTOR_NEAR(output.GetPixelAsVectorFloat32(std::vector<uint32_t>(2u, 1u)), v5(1.0, 2.0, 2.0, 3.0, 4.0), 1e-10);


  // Try some error cases
  extractSize = std::vector<unsigned int>(5u, 1u);
  extractIndex = std::vector<int>(5u, 5u);
  reader.SetExtractSize(extractSize);
  reader.SetExtractIndex(extractIndex);
  EXPECT_ANY_THROW(reader.Execute());

  extractSize[0] = 1u;
  reader.SetExtractSize(extractSize);
  reader.SetExtractIndex(extractIndex);
  EXPECT_ANY_THROW(reader.Execute());

  extractSize[0] = 1u;
  extractSize[1] = 6u;
  reader.SetExtractSize(extractSize);
  reader.SetExtractIndex(extractIndex);
  EXPECT_ANY_THROW(reader.Execute());

  extractSize = std::vector<unsigned int>(5u, 0u);
  extractSize[0] = 1u;
  extractSize[1] = 1u;
  extractIndex[4] = -1;
  reader.SetExtractSize(extractSize);
  reader.SetExtractIndex(extractIndex);
  EXPECT_ANY_THROW(reader.Execute());

  extractIndex[4] = 5;
  reader.SetExtractSize(extractSize);
  reader.SetExtractIndex(extractIndex);
  EXPECT_ANY_THROW(reader.Execute());
}
