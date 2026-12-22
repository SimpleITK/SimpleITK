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

// This example registers two images with an affine transform followed by
// symmetric normalization (SyN).

#include <SimpleITK.h>
#include <cstdlib>
#include <iostream>

namespace sitk = itk::simple;


class IterationUpdate : public sitk::Command
{
public:
  IterationUpdate(const sitk::SyNImageRegistrationMethod & m)
    : m_Method(m)
  {}

  void
  Execute() override
  {
    std::cout << "Level " << m_Method.GetCurrentLevel() << " iteration " << m_Method.GetCurrentIteration()
              << " metric value " << m_Method.GetMetricValue() << std::endl;
  }

private:
  const sitk::SyNImageRegistrationMethod & m_Method;
};


int
main(int argc, char * argv[])
{
  if (argc < 4)
  {
    std::cerr << "Usage: " << argv[0] << " <fixedImageFile> <movingImageFile> <outputTransformFile>" << std::endl;
    return EXIT_FAILURE;
  }

  const sitk::Image fixed = sitk::ReadImage(argv[1], sitk::sitkFloat32);
  const sitk::Image moving = sitk::ReadImage(argv[2], sitk::sitkFloat32);

  // Stage 1: affine
  sitk::Transform affine =
    sitk::CenteredTransformInitializer(fixed, moving, sitk::AffineTransform(fixed.GetDimension()));

  sitk::ImageRegistrationMethod affineMethod;
  affineMethod.SetMetricAsMattesMutualInformation();
  affineMethod.SetInterpolator(sitk::sitkLinear);
  affineMethod.SetShrinkFactorsPerLevel({ 3, 2, 1 });
  affineMethod.SetSmoothingSigmasPerLevel({ 2.0, 1.0, 1.0 });
  affineMethod.SetOptimizerAsGradientDescent(1.0, 100, 1e-6, 10, sitk::ImageRegistrationMethod::Once);
  affineMethod.SetOptimizerScalesFromPhysicalShift();
  affineMethod.SetInitialTransform(affine, true);
  affineMethod.Execute(fixed, moving);

  // Stage 2: SyN, which starts from the affine result
  sitk::SyNImageRegistrationMethod synMethod;
  synMethod.SetMetricAsANTSNeighborhoodCorrelation(4);
  synMethod.SetShrinkFactorsPerLevel({ 3, 2, 1 });
  synMethod.SetSmoothingSigmasPerLevel({ 2.0, 1.0, 0.0 });
  synMethod.SetNumberOfIterationsPerLevel({ 40, 20, 10 });
  synMethod.SetMovingInitialTransform(affine);

  IterationUpdate cmd(synMethod);
  synMethod.AddCommand(sitk::sitkIterationEvent, cmd);

  const sitk::DisplacementFieldTransform deformable = synMethod.Execute(fixed, moving);

  std::cout << "Stop condition: " << synMethod.GetStopConditionDescription() << std::endl;
  std::cout << "Metric value: " << synMethod.GetMetricValue() << std::endl;

  // The result maps the fixed image to the moving image.
  const sitk::CompositeTransform composite({ affine, deformable });
  sitk::WriteTransform(composite, argv[3]);

  return EXIT_SUCCESS;
}
