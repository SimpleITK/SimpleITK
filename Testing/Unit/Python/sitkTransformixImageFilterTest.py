from __future__ import print_function
import sys
import unittest


import SimpleITK as sitk


class TransformixImageFilterTest(unittest.TestCase):
    """Test the deformation field api"""

    def setUp(self):
        pass

    def test_TransformixImageFilter_GetDeformationField(self):
        fixedImage = sitk.Image(4, 4, sitk.sitkFloat32)
        movingImage = sitk.Image(4, 4, sitk.sitkFloat32)
        fixedImage[0, 0] = movingImage[0, 0] = 1
        fixedImage[0, 1] = movingImage[0, 1] = 1
        fixedImage[1, 0] = movingImage[1, 0] = 1
        fixedImage[1, 1] = movingImage[1, 1] = 1

        movingImage.SetOrigin((1, 1))

        # Dummy registration
        elastixImageFilter = sitk.ElastixImageFilter()
        elastixImageFilter.SetParameter("MaximumNumberOfIterations", "10")
        elastixImageFilter.SetFixedImage(fixedImage)
        elastixImageFilter.SetMovingImage(movingImage)
        elastixImageFilter.Execute()

        maps = elastixImageFilter.GetTransformParameterMaps()
        self.assertEqual(
            [dict(m) for m in maps],
            [dict(m) for m in elastixImageFilter.GetTransformParameterMap()],
        )

        transformixImageFilter = sitk.TransformixImageFilter()
        transformixImageFilter.SetTransformParameterMap(maps)
        transformixImageFilter.ComputeDeformationFieldOn()

        # Note: SetMovingImage appears necessary here, to avoid an error, saying
        # "ITK ERROR: TransformixFilter(...): Input MovingImage is required but not set."
        transformixImageFilter.SetMovingImage(movingImage)

        transformixImageFilter.Execute()
        deformationField = transformixImageFilter.GetDeformationField()


if __name__ == "__main__":
    unittest.main()
