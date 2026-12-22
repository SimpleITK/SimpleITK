#!/usr/bin/env python
# =========================================================================
#
#  Copyright NumFOCUS
#
#  Licensed under the Apache License, Version 2.0 (the "License");
#  you may not use this file except in compliance with the License.
#  You may obtain a copy of the License at
#
#         http://www.apache.org/licenses/LICENSE-2.0.txt
#
#  Unless required by applicable law or agreed to in writing, software
#  distributed under the License is distributed on an "AS IS" BASIS,
#  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
#  See the License for the specific language governing permissions and
#  limitations under the License.
#
# =========================================================================

"""A SimpleITK example that registers two images with an affine transform
followed by symmetric normalization (SyN)."""

import os
import sys

import SimpleITK as sitk


def command_iteration(method):
    """Callback invoked at each iteration."""
    print(
        f"Level {method.GetCurrentLevel()}"
        f" iteration {method.GetCurrentIteration()}"
        f" metric value {method.GetMetricValue():.5f}"
    )


if len(sys.argv) < 4:
    print(
        "Usage:",
        sys.argv[0],
        "<fixedImageFile> <movingImageFile> <outputTransformFile>",
    )
    sys.exit(1)

fixed = sitk.ReadImage(sys.argv[1], sitk.sitkFloat32)
moving = sitk.ReadImage(sys.argv[2], sitk.sitkFloat32)

# Stage 1: affine
affine = sitk.CenteredTransformInitializer(
    fixed, moving, sitk.AffineTransform(fixed.GetDimension())
)

affine_method = sitk.ImageRegistrationMethod()
affine_method.SetMetricAsMattesMutualInformation()
affine_method.SetInterpolator(sitk.sitkLinear)
affine_method.SetShrinkFactorsPerLevel([3, 2, 1])
affine_method.SetSmoothingSigmasPerLevel([2, 1, 1])
affine_method.SetOptimizerAsGradientDescent(
    learningRate=1.0,
    numberOfIterations=100,
    estimateLearningRate=affine_method.Once,
)
affine_method.SetOptimizerScalesFromPhysicalShift()
affine_method.SetInitialTransform(affine)
affine = affine_method.Execute(fixed, moving)

# Stage 2: SyN, which starts from the affine result
syn_method = sitk.SyNImageRegistrationMethod()
syn_method.SetMetricAsANTSNeighborhoodCorrelation(4)
syn_method.SetShrinkFactorsPerLevel([3, 2, 1])
syn_method.SetSmoothingSigmasPerLevel([2, 1, 0])
syn_method.SetNumberOfIterationsPerLevel([40, 20, 10])
syn_method.SetMovingInitialTransform(affine)
syn_method.AddCommand(sitk.sitkIterationEvent, lambda: command_iteration(syn_method))

deformable = syn_method.Execute(fixed, moving)

print(f"Stop condition: {syn_method.GetStopConditionDescription()}")
print(f"Metric value: {syn_method.GetMetricValue():.5f}")

# The result maps the fixed image to the moving image.
composite = sitk.CompositeTransform([affine, deformable])
sitk.WriteTransform(composite, sys.argv[3])

if "SITK_NOSHOW" not in os.environ:
    warped = sitk.Resample(moving, fixed, composite, sitk.sitkLinear, 0.0)
    simg1 = sitk.Cast(sitk.RescaleIntensity(fixed), sitk.sitkUInt8)
    simg2 = sitk.Cast(sitk.RescaleIntensity(warped), sitk.sitkUInt8)
    cimg = sitk.Compose(simg1, simg2, simg1 // 2.0 + simg2 // 2.0)
    sitk.Show(cimg, "SyN Registration Composition")
