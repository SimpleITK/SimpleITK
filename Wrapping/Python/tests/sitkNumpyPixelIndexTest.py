# ==========================================================================
#
#   Copyright NumFOCUS
#
#   Licensed under the Apache License, Version 2.0 (the "License");
#   you may not use this file except in compliance with the License.
#   You may obtain a copy of the License at
#
#          http://www.apache.org/licenses/LICENSE-2.0.txt
#
#   Unless required by applicable law or agreed to in writing, software
#   distributed under the License is distributed on an "AS IS" BASIS,
#   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
#   See the License for the specific language governing permissions and
#   limitations under the License.
#
# ==========================================================================*/
import numpy as np
import pytest

import SimpleITK as sitk


@pytest.mark.parametrize("index_type", [np.int32, np.int64, np.uint8, np.uint64])
def test_numpy_integer_pixel_indices(index_type):
    image = sitk.Image([3, 3], sitk.sitkUInt64)
    i = index_type(1)
    value = 2**53 + 1

    image[i, i] = value
    assert image[i, i] == value
    assert image.GetPixel(i, i) == value
    assert image.GetPixel([i, i]) == value

    image.SetPixel(i, i, value + 1)
    assert image[i, i] == value + 1
    image.SetPixel([i, i], value)
    assert image[i, i] == value


def test_numpy_integer_mixed_indices():
    image = sitk.Image([3, 4, 5], sitk.sitkUInt8)
    layer = np.int64(-1)

    image[..., layer] = 7
    assert image[..., layer].GetSize() == (3, 4)
    assert image[1, 2, 4] == 7
    assert image[1, 2, 3] == 0
    with pytest.raises(IndexError):
        image[1, 2, np.uint64(2**63)]


@pytest.mark.parametrize("index", [True, np.bool_(True), 1.0, np.float64(1.0)])
def test_image_brackets_reject_boolean_and_float_indices(index):
    image = sitk.Image([3, 3], sitk.sitkUInt8)

    with pytest.raises(IndexError):
        image[index, index]
    with pytest.raises(IndexError):
        image[index, index] = 1
