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

import operator
import warnings
import numpy as np
import pytest
import SimpleITK as sitk
import sys
import tempfile
import os.path
import shutil
import copy

try:
    import pickle5 as pickle
except ImportError:
    import pickle


def assert_image_equal(img1, img2, msg=None):
    """utility to compare two images"""
    assert img1.GetPixelID() == img2.GetPixelID()
    assert img1.GetOrigin() == img2.GetOrigin()
    assert img1.GetSpacing() == img2.GetSpacing()
    assert img1.GetDirection() == img2.GetDirection()
    assert img1.GetMetaDataKeys() == img2.GetMetaDataKeys()

    for k in img1.GetMetaDataKeys():
        assert img1.GetMetaData(k) == img2.GetMetaData(k)

    assert sitk.Hash(img1) == sitk.Hash(img2)


@pytest.fixture
def test_dir():
    temp_dir = tempfile.mkdtemp()
    yield temp_dir
    shutil.rmtree(temp_dir)


def test_deepcopy():
    """Test the custom __deepcopy__ method"""
    sz = [10, 10]
    img = sitk.Image(sz, sitk.sitkFloat32)
    img[1, 2] = 3.14
    img.SetSpacing([1.2, 3.4])

    img_dc = copy.deepcopy(img)
    assert_image_equal(img, img_dc)

    img_dc.SetOrigin([7, 8])
    assert img.GetOrigin() != img_dc.GetOrigin()

    img_dc.SetOrigin(img.GetOrigin())
    img_dc[9, 9] = 1.234
    assert sitk.Hash(img) != sitk.Hash(img_dc)

    img_c = copy.copy(img)
    assert_image_equal(img, img_c)

    img_c.SetOrigin([7, 8])
    assert img.GetOrigin() != img_c.GetOrigin()


@pytest.mark.filterwarnings("ignore::DeprecationWarning")
def test_get_item_metadata():
    """Test the __getitem__ with a string to access meta-data dictionary"""

    img = sitk.Image([10, 9, 11], sitk.sitkFloat32)
    img.SetSpacing([0.3, 0.1, 0.2])
    img.SetOrigin([-3.0, -2.0, -1.0])

    assert img["spacing"] == (0.3, 0.1, 0.2)
    assert img["origin"] == (-3.0, -2.0, -1.0)
    assert img["direction"] == (1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0)

    with pytest.raises(KeyError):
        img[""]

    with pytest.raises(KeyError):
        img["does_not_exit"]


def test_spatial_key_protocol():
    """Test order-explicit spatial keys (ITK issue #6706)"""
    img = sitk.Image([10, 9, 11], sitk.sitkFloat32)
    img.SetSpacing([0.3, 0.1, 0.2])
    img.SetOrigin([-3.0, -2.0, -1.0])
    direction = (0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0)
    img.SetDirection(direction)
    matrix = np.array(direction).reshape(3, 3)

    np.testing.assert_array_equal(img["spacing_xyz"], (0.3, 0.1, 0.2))
    np.testing.assert_array_equal(img["origin_xyz"], (-3.0, -2.0, -1.0))
    np.testing.assert_array_equal(img["direction_xyz"], matrix)
    np.testing.assert_array_equal(img["size_xyz"], (10, 9, 11))
    np.testing.assert_array_equal(img["index_xyz"], (0, 0, 0))

    np.testing.assert_array_equal(img["spacing_zyx"], (0.2, 0.1, 0.3))
    np.testing.assert_array_equal(img["origin_zyx"], (-1.0, -2.0, -3.0))
    np.testing.assert_array_equal(img["direction_zyx"], matrix[::-1, ::-1])
    np.testing.assert_array_equal(img["size_zyx"], (11, 9, 10))
    np.testing.assert_array_equal(img["index_zyx"], (0, 0, 0))

    assert img["direction_xyz"].shape == (3, 3)
    assert img["direction_zyx"].shape == (3, 3)
    assert isinstance(img["origin_xyz"], np.ndarray)
    assert np.issubdtype(img["size_zyx"].dtype, np.integer)

    img["spacing_zyx"] = (0.6, 0.5, 0.4)
    assert img.GetSpacing() == (0.4, 0.5, 0.6)
    img["origin_xyz"] = np.array([1.0, 2.0, 3.0])
    assert img.GetOrigin() == (1.0, 2.0, 3.0)

    # Flat sequences, nested sequences, and arrays set the same direction.
    for value in (
        tuple(reversed(direction)),
        matrix[::-1, ::-1],
        matrix[::-1, ::-1].tolist(),
    ):
        img.SetDirection((1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0))
        img["direction_zyx"] = value
        assert img.GetDirection() == direction
    img["direction_xyz"] = img["direction_xyz"]
    assert img.GetDirection() == direction
    img["direction_zyx"] = img["direction_zyx"]
    assert img.GetDirection() == direction

    with pytest.raises(ValueError):
        img["spacing_zyx"] = (0.6, 0.5)
    with pytest.raises(ValueError):
        img["direction_xyz"] = (1.0, 0.0, 0.0, 1.0)
    with pytest.raises(TypeError):
        img["spacing_xyz"] = "123"
    with pytest.raises(TypeError):
        img["spacing_xyz"] = ["1.5", "2", "3"]
    with pytest.raises(TypeError):
        img["spacing_xyz"] = 1.0
    # nesting is only a square direction matrix, never a ragged or flat-origin list
    for key, value in (
        ("origin_xyz", [[1.0, 2.0], [3.0]]),
        ("origin_xyz", [[1.0, 2.0, 3.0]]),
        ("direction_xyz", [[1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0]]),
        ("direction_xyz", np.zeros((9, 1))),
        ("direction_xyz", [[1.0, 0.0], [0.0, 1.0], [0.0, 0.0]]),
        ("direction_xyz", [1.0, [0.0, 0.0], 0.0, 1.0, 0.0, 0.0, 0.0, 1.0]),
    ):
        with pytest.raises(ValueError):
            img[key] = value

    with pytest.raises(KeyError):
        img["size_xyz"] = (2, 2, 2)
    with pytest.raises(ValueError):
        img["index_zyx"] = (1, 0, 0)
    with pytest.raises(ValueError):
        img["index_xyz"] = (0.5, 0, 0)
    with pytest.raises(ValueError):
        img["index_xyz"] = (0, 0)
    img["index_xyz"] = (0, 0, 0)

    for key in ("spacing_xyz", "index_zyx"):
        assert key in img
        with pytest.raises(KeyError):
            del img[key]

    with warnings.catch_warnings(record=True) as caught:
        warnings.simplefilter("always")
        assert img["spacing"] == tuple(img["spacing_xyz"])
        assert img["direction"] == direction
        img["spacing"] = img["spacing"]
    deprecations = [w for w in caught if issubclass(w.category, DeprecationWarning)]
    assert len(deprecations) == 4
    assert "6706" in str(deprecations[0].message)

    with warnings.catch_warnings(record=True) as caught:
        warnings.simplefilter("always")
        img["spacing_xyz"]
        img["origin_zyx"]
    assert not [w for w in caught if issubclass(w.category, DeprecationWarning)]

    # The 2D rotation [[0, 1], [-1, 0]] equals the transpose of its flip, so use a
    # direction for which transposing and flipping give different matrices.
    img2d = sitk.Image([4, 5], sitk.sitkUInt8)
    img2d.SetDirection((1.0, 2.0, 3.0, 5.0))
    np.testing.assert_array_equal(img2d["direction_xyz"], [[1.0, 2.0], [3.0, 5.0]])
    np.testing.assert_array_equal(img2d["direction_zyx"], [[5.0, 3.0], [2.0, 1.0]])
    np.testing.assert_array_equal(img2d["size_zyx"], (5, 4))
    img2d["direction_zyx"] = [[5.0, 3.0], [2.0, 1.0]]
    assert img2d.GetDirection() == (1.0, 2.0, 3.0, 5.0)
    img2d["origin_zyx"] = (7.0, 6.0)
    assert img2d.GetOrigin() == (6.0, 7.0)
    with pytest.raises(ValueError):
        img2d["spacing_xyz"] = (1.0, 1.0, 1.0)

    # Dimensions other than 2 and 3 follow the same rules.
    img4d = sitk.Image([2, 3, 4, 5], sitk.sitkUInt8)
    img4d.SetSpacing((1.0, 2.0, 3.0, 4.0))
    np.testing.assert_array_equal(img4d["spacing_zyx"], (4.0, 3.0, 2.0, 1.0))
    np.testing.assert_array_equal(img4d["size_zyx"], (5, 4, 3, 2))
    np.testing.assert_array_equal(
        img4d["direction_zyx"], np.eye(4)
    )
    img4d["spacing_zyx"] = (8.0, 6.0, 4.0, 2.0)
    assert img4d.GetSpacing() == (2.0, 4.0, 6.0, 8.0)


def test_spatial_key_protocol_without_numpy(monkeypatch):
    """Without NumPy the order-explicit keys raise ImportError, the setters and
    the bare keys keep working"""
    monkeypatch.setitem(sys.modules, "numpy", None)

    img = sitk.Image([10, 9, 11], sitk.sitkFloat32)
    direction = (0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0)
    img.SetDirection(direction)

    for key in ("spacing_xyz", "origin_zyx", "direction_xyz", "size_zyx", "index_xyz"):
        with pytest.raises(ImportError, match="NumPy is required"):
            img[key]

    img["spacing_zyx"] = (0.6, 0.5, 0.4)
    assert img.GetSpacing() == (0.4, 0.5, 0.6)
    img["direction_xyz"] = direction
    assert img.GetDirection() == direction
    with pytest.warns(DeprecationWarning):
        assert img["spacing"] == (0.4, 0.5, 0.6)


@pytest.mark.filterwarnings("ignore::DeprecationWarning")
def test_setitem_metadata():
    """Test the __setitem__ with a string to access meta-data dictionary"""

    img = sitk.Image([10, 9], sitk.sitkFloat32)

    img["spacing"] = [0.3, 0.1, 0.2]
    assert img["spacing"] == (0.3, 0.1)
    assert img.GetSpacing() == (0.3, 0.1)

    img["origin"] = [-3.0, -2.0, -1.0]
    assert img["origin"] == (-3.0, -2.0)
    assert img.GetOrigin() == (-3.0, -2.0)

    with pytest.raises(RuntimeError):
        img["direction"] = (-1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0)

    img["direction"] = (-1.0, 0.0, 0.0, 1.0)
    assert img["direction"] == (-1.0, 0.0, 0.0, 1.0)
    assert img.GetDirection() == (-1.0, 0.0, 0.0, 1.0)

    with pytest.raises(TypeError):
        img["test"] = 1


def test_delitem_metadata():
    """Test the __delitem__ with a string key to remove elements from meta-data"""
    img = sitk.Image([10, 9], sitk.sitkFloat32)

    for k in ["origin", "spacing", "direction"]:
        with pytest.raises(KeyError):
            del img[k]

    for k in [1.0, [1, 2], (3, 4)]:
        with pytest.raises(TypeError):
            k in img


def test_contains_metadata():
    """Test the __contains__ with a string key"""
    img = sitk.Image([10, 9], sitk.sitkFloat32)

    for k in ["origin", "spacing", "direction"]:
        assert k in img

    for k in [1.0, [1, 2], (3, 4)]:
        with pytest.raises(TypeError):
            k in img


def test_pickle_file(test_dir):
    """Test the custom pickling and un-pickling interface"""
    img = sitk.Image([10, 9, 11], sitk.sitkFloat32)
    img = sitk.AdditiveGaussianNoise(img)

    # test the default protocol
    fname = os.path.join(test_dir, "image_protocol_default.pickle")
    with open(fname, "wb") as fp:
        pickle.dump(copy.deepcopy(img), fp)

    with open(fname, "rb") as fp:
        ret = pickle.load(fp)

    assert_image_equal(img, ret)

    # test all available protocols
    for prot in reversed(range(1, pickle.HIGHEST_PROTOCOL + 1)):
        fname = os.path.join(test_dir, f"image_protocol_{prot}.pickle")
        print(f"Testing pickle protocol {fname}.")

        with open(fname, "wb") as fp:
            pickle.dump(copy.deepcopy(img), fp, protocol=prot)

        with open(fname, "rb") as fp:
            ret = pickle.load(fp)

        assert_image_equal(img, ret)


def test_pickle():
    """Test the custom pickling and un-pickling interface"""
    img = sitk.Image([10, 9, 11], sitk.sitkFloat32)
    img = sitk.AdditiveGaussianNoise(img)

    p = pickle.dumps(copy.deepcopy(img))
    ret = pickle.loads(p)
    assert_image_equal(img, ret)

    # test all available protocols
    for prot in reversed(range(1, pickle.HIGHEST_PROTOCOL + 1)):
        print(f"Testing pickle protocol {prot}.")
        p = pickle.dumps(copy.deepcopy(img), protocol=prot)
        ret = pickle.loads(p)
        assert_image_equal(img, ret)


def test_iterable():
    """Test that the Image object is iterable"""
    image = sitk.Image(10, 10, sitk.sitkInt32)
    image[9, 9] = 10
    assert sum(image) == 10


def test_set_get_pixel():
    """Test methods for setting and getting pixel"""
    image = sitk.Image(10, 10, sitk.sitkInt32)

    image.SetPixel(0, 0, 1)
    image[[0, 1]] = 2
    image[9, 9] = 3
    image.SetPixel([0, 2], 4)

    assert image.GetPixel(1, 1) == 0
    assert image.GetPixel([0, 2]) == 4
    assert image[0, 1] == 2
    assert image[[9, 9]] == 3
    assert len(image) == 100


def test_inplace_operators():
    """Test in place operators with images"""
    image1 = sitk.Image([2, 2], sitk.sitkFloat64)
    image2 = image1 + 1.0
    image1["test"] = "value"

    assert image1[1, 1] == 0.0
    assert image2[1, 1] == 1.0
    assert image1["test"] == "value"

    image1 += image2
    assert image1[1, 1] == 1.0
    assert image1["test"] == "value"

    image1 *= image2 + 5.5
    assert image1[0, 0] == 6.5
    assert image1["test"] == "value"

    image1 -= image2
    assert image1[0, 0] == 5.5
    assert image1["test"] == "value"

    image1 /= image2 * 2.0
    assert image1[0, 0] == 2.75
    assert image1["test"] == "value"

    image1 //= image2 * 2.0
    assert image1[0, 0] == 1.0
    assert image1["test"] == "value"

    image1 **= image2
    assert image1[0, 0] == 1.0
    assert image1["test"] == "value"

    # Test binary operations
    image1 = sitk.Image([3, 3], sitk.sitkUInt32)
    image2 = sitk.Image([3, 3], sitk.sitkUInt32)
    image1["test"] = "value"

    image1 += image2 + 0b10001110101
    assert image1[1, 1] == 1141
    assert image1["test"] == "value"

    image1 &= image2 + 0b11111111011
    assert image1[1, 1] == 1137
    assert image1["test"] == "value"

    image1 |= image2 + 0b00000000111
    assert image1[1, 1] == 1143
    assert image1["test"] == "value"

    image1 ^= image2 + 0b00000001101
    assert image1[1, 1] == 1146
    assert image1["test"] == "value"

    image1 %= image2 + 4
    assert image1[1, 1] == 2
    assert image1["test"] == "value"


def test_inplace_operators_exception():
    """Test exception generated during inplace operation"""
    size = [1, 1]
    img = sitk.Image(size, sitk.sitkUInt32)
    img["test"] = "1"

    with pytest.raises(RuntimeError):
        img += sitk.Cast(img, sitk.sitkFloat32)

    # Check the image and meta-data dictionary are the same
    assert img.GetSize() == tuple(size)
    assert "test" in img
    assert img["test"] == "1"


def test_inplace_operators_constants():
    """Test in place operators with numeric constants"""
    image = sitk.Image([2, 2], sitk.sitkFloat64)
    image["test"] = "value"

    assert image[0, 0] == 0.0
    assert image["test"] == "value"

    image += 3.125
    assert image[0, 0] == 3.125
    assert image["test"] == "value"

    image *= 2.0
    assert image[0, 0] == 6.25
    assert image["test"] == "value"

    image -= 4.0
    assert image[0, 0] == 2.25
    assert image["test"] == "value"

    image /= 0.25
    assert image[0, 0] == 9.0
    assert image["test"] == "value"

    image //= 2.2
    assert image[0, 0] == 4.0
    assert image["test"] == "value"

    image **= 2.0
    assert image[0, 0] == 16.0
    assert image["test"] == "value"

    # Test binary operations
    image = sitk.Image([3, 3], sitk.sitkUInt32)
    image["test"] = "value"

    image += 0b10001110101
    assert image[1, 1] == 1141
    assert image["test"] == "value"

    image &= 0b11111111011
    assert image[1, 1] == 1137
    assert image["test"] == "value"

    image |= 0b00000000111
    assert image[1, 1] == 1143
    assert image["test"] == "value"

    image ^= 0b00000001101
    assert image[1, 1] == 1146
    assert image["test"] == "value"

    image %= 4
    assert image[1, 1] == 2
    assert image["test"] == "value"


ARITHMETIC_OPERATORS = [
    operator.add,
    operator.sub,
    operator.mul,
    operator.truediv,
    operator.floordiv,
    operator.pow,
    operator.mod,
]
BITWISE_OPERATORS = [operator.and_, operator.or_, operator.xor]

ARITHMETIC_METHODS = [
    f"__{prefix}{name}__"
    for prefix in ("", "r")
    for name in ("add", "sub", "mul", "div", "truediv", "floordiv", "pow")
] + ["__mod__", "__rmod__"]
BITWISE_METHODS = [
    f"__{prefix}{name}__" for prefix in ("", "r") for name in ("and", "or", "xor")
]


@pytest.mark.parametrize("method", ARITHMETIC_METHODS)
def test_arithmetic_methods_return_not_implemented_for_ndarray(method):
    image = sitk.Image([2, 2], sitk.sitkFloat32)

    assert getattr(image, method)(np.ones((2, 2), dtype=np.float32)) is NotImplemented


@pytest.mark.parametrize("method", BITWISE_METHODS)
def test_bitwise_methods_return_not_implemented_for_ndarray(method):
    image = sitk.Image([2, 2], sitk.sitkUInt8)

    assert getattr(image, method)(np.ones((2, 2), dtype=np.uint8)) is NotImplemented


@pytest.mark.parametrize("op", ARITHMETIC_OPERATORS, ids=lambda op: op.__name__)
def test_arithmetic_operators_with_ndarray(op):
    values = np.arange(1, 13, dtype=np.float64).reshape(3, 4)
    array = np.full((3, 4), 2.0)
    image = sitk.GetImageFromArray(values)

    np.testing.assert_allclose(op(image, array), op(values, array))
    np.testing.assert_allclose(op(array, image), op(array, values))


@pytest.mark.parametrize("op", BITWISE_OPERATORS, ids=lambda op: op.__name__)
def test_bitwise_operators_with_ndarray(op):
    values = np.arange(12, dtype=np.uint8).reshape(3, 4)
    array = np.full((3, 4), 6, dtype=np.uint8)
    image = sitk.GetImageFromArray(values)

    np.testing.assert_array_equal(op(image, array), op(values, array))
    np.testing.assert_array_equal(op(array, image), op(array, values))


def test_operators_with_unsupported_operand_raise_type_error():
    image = sitk.Image([2, 2], sitk.sitkFloat32)

    with pytest.raises(TypeError):
        image + object()
    with pytest.raises(TypeError):
        object() * image


def test_modulus_with_scalar():
    """Test scalar modulus operators, including the reflected and in-place forms"""
    image = sitk.Image([2, 2], sitk.sitkUInt32) + 7
    divisor = 3

    assert_image_equal(image % divisor, sitk.Modulus(image, divisor))
    assert image[0, 0] == 7
    assert (image % divisor)[0, 0] == 1

    assert_image_equal(10 % (image - 4), sitk.Modulus(10, image - 4))
    assert (10 % (image - 4))[0, 0] == 1

    image %= divisor
    assert image[0, 0] == 1

    # constants up to the maximum of the uint32_t C++ argument are accepted
    large = sitk.Image([2, 2], sitk.sitkUInt32) + 7
    large %= 2**31
    assert large[0, 0] == 7

    image = sitk.Image([2, 2], sitk.sitkUInt32) + 7
    with pytest.raises(TypeError):
        image %= -1
    with pytest.raises(TypeError):
        _ = image % -1
    with pytest.raises(TypeError):
        _ = image % object()
    with pytest.raises(TypeError):
        _ = object() % image


def test_vector_scalar_operators():
    """Test operators combining vector images with scalar images and constants"""
    vec = sitk.Compose(
        sitk.Image([3, 2], sitk.sitkFloat32) + 1,
        sitk.Image([3, 2], sitk.sitkFloat32) + 5,
    )
    vec.SetSpacing([0.5, 0.25])
    scalar = sitk.Image([3, 2], sitk.sitkFloat32) + 3
    scalar.SetSpacing([0.5, 0.25])

    cases = {
        "v + s": (vec + scalar, (4.0, 8.0)),
        "v + c": (vec + 2, (3.0, 7.0)),
        "c + v": (2 + vec, (3.0, 7.0)),
        "v - s": (vec - scalar, (-2.0, 2.0)),
        "v - c": (vec - 2, (-1.0, 3.0)),
        "c - v": (2 - vec, (1.0, -3.0)),
        "v * s": (vec * scalar, (3.0, 15.0)),
        "v * c": (vec * 2, (2.0, 10.0)),
        "c * v": (2 * vec, (2.0, 10.0)),
    }
    for name, (result, expected) in cases.items():
        assert result.GetPixelID() == sitk.sitkVectorFloat32, name
        assert result.GetNumberOfComponentsPerPixel() == 2, name
        assert result.GetSpacing() == vec.GetSpacing(), name
        assert result[0, 0] == expected, name

    # Divide with the scalar as the second operand; the / and // operators use other filters
    for name, result in {
        "Divide(v, s)": sitk.Divide(vec, scalar),
        "Divide(v, c)": sitk.Divide(vec, 2.0),
    }.items():
        assert result.GetPixelID() == sitk.sitkVectorFloat32, name
        assert result.GetSpacing() == vec.GetSpacing(), name
    assert sitk.Divide(vec, scalar)[0, 0] == pytest.approx((1.0 / 3.0, 5.0 / 3.0))
    assert sitk.Divide(vec, 2.0)[0, 0] == (0.5, 2.5)
    with pytest.raises(RuntimeError):
        sitk.Divide(2.0, vec)
    with pytest.raises(RuntimeError):
        sitk.Divide(scalar, vec)

    # DivideReal with the scalar as the second operand; the / operator uses this filter and
    # always produces a real (float64) result, even for an integer vector image
    for name, result in {
        "DivideReal(v, s)": sitk.DivideReal(vec, scalar),
        "DivideReal(v, c)": sitk.DivideReal(vec, 2.0),
        "v / s": vec / scalar,
        "v / c": vec / 2.0,
    }.items():
        assert result.GetPixelID() == sitk.sitkVectorFloat64, name
        assert result.GetSpacing() == vec.GetSpacing(), name
    assert sitk.DivideReal(vec, scalar)[0, 0] == pytest.approx((1.0 / 3.0, 5.0 / 3.0))
    assert (vec / 2.0)[0, 0] == (0.5, 2.5)
    with pytest.raises(RuntimeError):
        sitk.DivideReal(2.0, vec)
    with pytest.raises(RuntimeError):
        2.0 / vec
    with pytest.raises(RuntimeError):
        sitk.DivideReal(scalar, vec)

    # inputs are unchanged
    assert vec[0, 0] == (1.0, 5.0)
    assert scalar[0, 0] == 3.0

    vec += scalar
    assert vec[0, 0] == (4.0, 8.0)
    vec *= 2
    assert vec[0, 0] == (8.0, 16.0)

    with pytest.raises(RuntimeError):
        vec * vec
    with pytest.raises(RuntimeError):
        vec + sitk.Image([3, 2], sitk.sitkFloat64)
    with pytest.raises(RuntimeError):
        vec + sitk.Compose([scalar] * 3)

    # a scalar image must be the second operand
    with pytest.raises(RuntimeError):
        scalar + vec
    with pytest.raises(RuntimeError):
        scalar - vec
    with pytest.raises(RuntimeError):
        scalar * vec


def test_evaluate_at_continuous_index():
    """Test for EvaluateAtContinuousIndex"""

    for pixel_type in (
        sitk.sitkFloat32,
        sitk.sitkFloat64,
        sitk.sitkUInt8,
        sitk.sitkInt8,
        sitk.sitkUInt16,
        sitk.sitkInt16,
        sitk.sitkUInt32,
        sitk.sitkInt32,
        sitk.sitkUInt64,
        sitk.sitkInt64,
    ):
        image = sitk.Image([2, 2], pixel_type)
        result = image.EvaluateAtContinuousIndex([0.5, 0.5])
        assert result == 0.0
        assert type(result) == float

    for pixel_type in (sitk.sitkComplexFloat32, sitk.sitkComplexFloat64):
        image = sitk.Image([2, 2], pixel_type)
        result = image.EvaluateAtContinuousIndex([0.5, 0.5])
        assert result == complex(0.0, 0.0)
        assert type(result) == complex

    for pixel_type in (
        sitk.sitkVectorFloat32,
        sitk.sitkVectorFloat64,
        sitk.sitkVectorUInt8,
        sitk.sitkVectorInt8,
        sitk.sitkVectorUInt16,
        sitk.sitkVectorInt16,
        sitk.sitkVectorUInt32,
        sitk.sitkVectorInt32,
        sitk.sitkVectorUInt64,
        sitk.sitkVectorInt64,
    ):
        image = sitk.Image([2, 2], pixel_type, 7)
        result = image.EvaluateAtContinuousIndex([0.5, 0.5])
        assert len(result) == 7
        assert all(i == 0 for i in result)


def test_evaluate_at_physical_point():
    """Test for EvaluateAtPhysicalPoint"""

    for pixel_type in (
        sitk.sitkFloat32,
        sitk.sitkFloat64,
        sitk.sitkUInt8,
        sitk.sitkInt8,
        sitk.sitkUInt16,
        sitk.sitkInt16,
        sitk.sitkUInt32,
        sitk.sitkInt32,
        sitk.sitkUInt64,
        sitk.sitkInt64,
    ):
        image = sitk.Image([2, 2], pixel_type)
        result = image.EvaluateAtPhysicalPoint([0.5, 0.5])
        assert result == 0.0
        assert type(result) == float

    for pixel_type in (sitk.sitkComplexFloat32, sitk.sitkComplexFloat64):
        image = sitk.Image([2, 2], pixel_type)
        result = image.EvaluateAtPhysicalPoint([0.5, 0.5])
        assert result == complex(0.0, 0.0)
        assert type(result) == complex

    for pixel_type in (
        sitk.sitkVectorFloat32,
        sitk.sitkVectorFloat64,
        sitk.sitkVectorUInt8,
        sitk.sitkVectorInt8,
        sitk.sitkVectorUInt16,
        sitk.sitkVectorInt16,
        sitk.sitkVectorUInt32,
        sitk.sitkVectorInt32,
        sitk.sitkVectorUInt64,
        sitk.sitkVectorInt64,
    ):
        image = sitk.Image([2, 2], pixel_type, 7)
        result = image.EvaluateAtPhysicalPoint([0.5, 0.5])
        assert len(result) == 7
        assert all(i == 0 for i in result)


def test_masked_assign():

    mask_image = sitk.Image([2, 2], sitk.sitkUInt8)
    mask_image[0, 1] = 1
    mask_image[1, 0] = 2
    for pixel_type in (
        sitk.sitkFloat32,
        sitk.sitkFloat64,
        sitk.sitkUInt8,
        sitk.sitkInt8,
        sitk.sitkUInt16,
        sitk.sitkInt16,
        sitk.sitkUInt32,
        sitk.sitkInt32,
        sitk.sitkUInt64,
        sitk.sitkInt64,
    ):
        image = sitk.Image([2, 2], pixel_type)
        image["test"] = "value"

        image2 = sitk.Image([2, 2], pixel_type)
        image2 += 2

        image[mask_image] = image2
        assert image[0, 0] == 0
        assert image[1, 0] == 2
        assert image[0, 1] == 2
        assert image[1, 1] == 0
        assert image["test"] == "value"

    for pixel_type in (sitk.sitkComplexFloat32, sitk.sitkComplexFloat64):
        image = sitk.Image([2, 2], pixel_type)
        image["test"] = "value"

        image2 = sitk.Image([2, 2], pixel_type)
        image2 -= 1
        image[mask_image] = image2

        assert image[0, 0] == 0
        assert image[1, 0] == complex(-1, 0)
        assert image[0, 1] == complex(-1, 0)
        assert image[1, 1] == 0
        assert image["test"] == "value"

    for pixel_type in (
        sitk.sitkVectorFloat32,
        sitk.sitkVectorFloat64,
        sitk.sitkVectorUInt8,
        sitk.sitkVectorInt8,
        sitk.sitkVectorUInt16,
        sitk.sitkVectorInt16,
        sitk.sitkVectorUInt32,
        sitk.sitkVectorInt32,
        sitk.sitkVectorUInt64,
        sitk.sitkVectorInt64,
    ):
        image = sitk.Image([2, 2], pixel_type, 4)
        image["test"] = "value"

        image2 = sitk.Image([2, 2], pixel_type, 4)
        image2 += 2

        image[mask_image] = image2

        assert all(i == 0 for i in image[0, 0])
        assert all(i == 2 for i in image[1, 0])
        assert all(i == 2 for i in image[0, 1])
        assert all(i == 0 for i in image[1, 1])
        assert image["test"] == "value"


def test_masked_assign_constant():

    mask_image = sitk.Image([2, 2], sitk.sitkUInt8)
    mask_image[0, 1] = 1
    mask_image[1, 0] = 2
    for pixel_type in (
        sitk.sitkFloat32,
        sitk.sitkFloat64,
        sitk.sitkUInt8,
        sitk.sitkInt8,
        sitk.sitkUInt16,
        sitk.sitkInt16,
        sitk.sitkUInt32,
        sitk.sitkInt32,
        sitk.sitkUInt64,
        sitk.sitkInt64,
    ):
        image = sitk.Image([2, 2], pixel_type)
        image["test"] = "value"

        image[mask_image] = 2
        assert image[0, 0] == 0
        assert image[1, 0] == 2
        assert image[0, 1] == 2
        assert image[1, 1] == 0
        assert image["test"] == "value"

    for pixel_type in (
        sitk.sitkVectorFloat32,
        sitk.sitkVectorFloat64,
        sitk.sitkVectorUInt8,
        sitk.sitkVectorInt8,
        sitk.sitkVectorUInt16,
        sitk.sitkVectorInt16,
        sitk.sitkVectorUInt32,
        sitk.sitkVectorInt32,
        sitk.sitkVectorUInt64,
        sitk.sitkVectorInt64,
    ):
        image = sitk.Image([2, 2], pixel_type)
        image["test"] = "value"

        image[mask_image] = 2
        assert all(i == 0 for i in image[0, 0])
        assert all(i == 2 for i in image[1, 0])
        assert all(i == 2 for i in image[0, 1])
        assert all(i == 0 for i in image[1, 1])
        assert image["test"] == "value"


def test_legacy():
    """This is old testing cruft before unittest"""

    image = sitk.Image(10, 10, sitk.sitkInt32)

    image + image
    image + 1
    1 + image
    image - image
    image - 1
    1 - image
    image * image
    image * 1
    1 * image
    image / image
    1.0 / image
    image / 1.0
    image // image
    image // 1
    1 // image
    image & image
    image | image
    image ^ image
    ~image

    image += image
    image -= image
    assert image.GetPixel(1, 1) == 0

    image *= image
    assert image.GetPixel(1, 1) == 0

    # True division will results in "nan" while
    image /= image
    image //= image

    image = image * 0
