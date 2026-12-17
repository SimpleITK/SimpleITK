# SimpleITK Release v2.6.0

**Announcing the SimpleITK 2.6.0 Release!**

SimpleITK 2.6 brings many new features developed for SimpleITK 3.0 to the 2.x series, without the API changes of a major revision. The features include the new native Python Buffer interface, packaging with scikit-build-core, and SimpleElastix now included in the binaries!

## Installing SimpleITK

Complete instructions on getting started with SimpleITK including downloading binaries or building SimpleITK can be found on the SimpleITK [Read the Docs web page](https://simpleitk.readthedocs.io/en/v2.6.0/index.html).

### Python Binary Downloads

Python binary wheels are available for download. It is important to have the latest version of pip for correct wheel compatibility and installation. To install the latest SimpleITK package from PyPI:

```
python -m pip install --upgrade pip
python -m pip install SimpleITK
```

The binary distribution contains wheels built on the Python 3.11 stable API (see [PEP 384](https://peps.python.org/pep-0384/)) which work with Python 3.11 and later, a wheel for Python 3.10, and free-threaded wheels for Python 3.14 and 3.15.

### Anaconda Binary Downloads

SimpleITK Conda binaries are available for the conda-forge ecosystem. To get started run the following command:

```
conda create --name sitk python=3.15 simpleitk --channel conda-forge --override-channels
```

### Getting Started

To get started with pre-compiled Java, C#, or R bindings, and if needed building SimpleITK from source code, see the [Getting Started Guide](https://simpleitk.readthedocs.io/en/v2.6.0/gettingStarted.html).

## Release Highlights

The 2.6 release brings the most exciting new features from SimpleITK 3.0 back to the 2.x series.

### New Python Buffer and NumPy Array Interface for Image

The biggest change in this release is a new, native implementation of the Python buffer interface for `SimpleITK.Image`, backported from SimpleITK 3.0. The `Image` class now provides the following directly, with no intermediate copies:

- `Image.__array_interface__`, the NumPy array interface, so `np.asarray(image)` returns a zero-copy, read-only view of the pixel buffer and `np.array(image, copy=True)` returns a copy. This works on all supported Python versions and for scalar, complex and vector pixel types.
- `Image.__buffer__` ([PEP 688](https://peps.python.org/pep-0688/)), so `memoryview(image)` works with Python 3.12 and later.
- Pickling with protocol 5 uses the buffer directly, avoiding an extra copy of the pixel data.

```python
import numpy as np
import SimpleITK as sitk

img = sitk.Image((2, 5), sitk.sitkVectorUInt8, 3)
view = np.asarray(img)               # zero-copy, read-only view
copy = np.array(img, copy=True)      # independent copy
mv = memoryview(img)                 # Python >= 3.12
```

The new `ImageBuffer` type, implemented in C, holds a reference to the `Image` for as long as a view exists, so the pixel buffer can't be freed while a NumPy array or memoryview still uses it. It also takes part in Python's cyclic garbage collection, so reference cycles involving an image buffer are collected. `GetArrayViewFromImage` and `GetArrayFromImage` are now built on this interface. This enables usage of buffers from temporary images.

```python
import matplotlib.pyplot as plt
import SimpleITK as sitk

plt.imshow(sitk.GaussianSource(size=[64] * 2))
```

The new interface changes some behavior relative to 2.5; see Behavior Changes below.

#### New Python Image Notebooks

The updated `Image` class and its buffer interface are documented in two new Jupyter notebooks:

- [Image Basics](https://simpleitk.readthedocs.io/en/v2.6.0/notebooks/01_Image_Basics.html) introduces the `Image` class: construction, pixel types, origin, spacing and direction, physical coordinates and accessing pixels.
- [Pythonic Image](https://simpleitk.readthedocs.io/en/v2.6.0/notebooks/02_Pythonic_Image.html) covers the Pythonic interface of `Image`: the NumPy and buffer protocol interfaces, slicing, mathematical and comparison operators, assignment, copies and references, and pickling.

The [notebooks index](https://simpleitk.readthedocs.io/en/v2.6.0/notebooks/index.html) lists all of the notebooks included in the documentation. Additional notebooks, including R versions, are available in the [SimpleITK-Notebooks](https://github.com/InsightSoftwareConsortium/SimpleITK-Notebooks) repository.

### SimpleElastix in Binary Distributions

**SimpleElastix is now included in the SimpleITK binary distributions.**

[elastix](https://elastix.dev/) is an open-source toolbox for rigid and non-rigid registration of medical images, built on ITK. It  is described in the paper [*elastix: a toolbox for intensity based medical image registration*](https://doi.org/10.1109/tmi.2009.2035616) (IEEE Transactions on Medical Imaging, 2010). Its modular design lets users configure, test, and compare registration methods for a specific application, and it has an active user community, [documentation](https://github.com/SuperElastix/elastix/wiki), and a user forum.

SimpleElastix, described in [SimpleElastix: A User-Friendly, Multi-lingual Library for Medical Image Registration](https://doi.org/10.1109/CVPRW.2016.78), makes elastix available from SimpleITK in all of its supported languages through the `ElastixImageFilter` and `TransformixImageFilter` classes. Registration is configured with parameter maps rather than with code. SimpleITK provides defaults for common cases such as rigid, affine, and B-spline registration, and the elastix [Model Zoo](https://elastix.dev/modelzoo.html) offers parameter files for a wide range of registration problems. A first registration can therefore be run in a few lines of code, without writing the optimizer, metric, and interpolator setup by hand.

The new SimpleElastix documentation and examples, in Python, Java, C#, Lua and R, are part of the 2.6 Read the Docs site:

- [SimpleElastix](https://simpleitk.readthedocs.io/en/v2.6.0/link_Elastix_docs.html) - overview of the SimpleElastix examples and the `ElastixImageFilter` and `TransformixImageFilter` classes.
- [Elastix Registration](https://simpleitk.readthedocs.io/en/v2.6.0/link_ElastixRegistration_docs.html) - registration with `ElastixImageFilter` and applying transforms with `TransformixImageFilter`.
- [Elastix Parameter Maps](https://simpleitk.readthedocs.io/en/v2.6.0/link_ElastixParameterMaps_docs.html) - creating, modifying, reading and writing elastix parameter maps.

Additional changes:

- The binary distributions include [elastix 5.3.1](https://github.com/SuperElastix/elastix/releases/tag/5.3.1). Elastix 5.3 renamed the "nonrigid" transform to "bspline"; SimpleITK's default parameter maps and documentation use the new name.
- Added `ElastixImageFilter::GetTransformParameterMaps`, an alias of `GetTransformParameterMap`, so code written for SimpleITK 2.6 uses the same API as 3.0. The singular name is retained, so there is no API break. The Elastix examples now use the plural form.
- SimpleElastix is not enabled by default when building from source. To enable it with a pip source build, pass the CMake option `SimpleITK_USE_ELASTIX`:
  `pip install . --config-settings=cmake.define.SimpleITK_USE_ELASTIX=ON`. See the [building documentation](https://simpleitk.readthedocs.io/en/v2.6.0/building.html) and the [FAQ](https://simpleitk.readthedocs.io/en/v2.6.0/faq.html).

### Python Packaging with scikit-build-core

Python wheels are now built with [scikit-build-core](https://scikit-build-core.readthedocs.io/) instead of `setup.py`, and a root `pyproject.toml` is added. `pip install .`, `pip wheel .` and source distribution builds now work from a clean checkout. The Python source distribution (sdist) is built by the release workflow and published with the wheels. When building the wheel, the ITK build tree is used rather than an install tree to save build time and disk space.

Linux wheels are now built with `manylinux_2_28`; `manylinux2014` is end-of-life.

### New Filter: WeightedAddImageFilter

Added wrapping for `itk::WeightedAddImageFilter` and the procedural `WeightedAdd` function, which computes `alpha*image1 + (1-alpha)*image2` with an `Alpha` parameter (default 0.5). Basic scalar and vector pixel types in 2D and 3D are supported.

### Documentation

- Python `Image` notebooks are now built as part of the Sphinx documentation.
- The Elastix Sphinx documentation and examples are now part of the 2.x documentation.
- The building documentation describes Python source builds with `pip install .` and how to pass CMake options such as `SimpleITK_USE_ELASTIX`. The outdated Luarocks and Anaconda build shortcuts are removed.
- Links to ITK classes in the generated Doxygen documentation now resolve against the latest ITK documentation at `docs.itk.org`.

## Behavior Changes

- **Read-only array views:** `GetArrayViewFromImage` and `np.asarray(image)` return read-only views. Requesting a writable buffer raises a `BufferError`. Use `GetArrayFromImage` or `np.array(image, copy=True)` for a modifiable copy, and `GetImageFromArray` to create an image from modified data. Modifying an image while a view of it exists is a programming error with undefined results.
- **Single-component vector images:** the array of a vector pixel image always has a trailing component axis, even when there is only one component. For example, a vector image of size `(9, 10)` with one component per pixel now gives an array of shape `(10, 9, 1)` rather than `(10, 9)`.
- **`GetArrayViewFromImage` no longer makes the image unique:** the array shares the pixel buffer with the image instead of first forcing a private copy of the image.

## Breaking Changes and Build Requirements

- `LabelIntensityStatisticsImageFilter` no longer accepts signed label images; only unsigned label pixel types are supported, matching SimpleITK 3.0.
- The minimum required CMake version is raised from 3.16.3 to 3.19.0. This also applies to building the Examples.
- Building the Python wrapping requires SWIG 4.3.0 or later; free-threaded Python requires SWIG 4.4.0 or later.

## Bug Fixes

- `Add` and `Subtract` with `VectorImage` inputs, and `PasteImageFilter`, now check that the images have the same number of components per pixel. Previously a mismatch could read past the end of a buffer or silently ignore components.
- Python `Image` arithmetic and bitwise operators now return `NotImplemented` for unsupported operands, so `image * numpy_array` falls back to the reflected operator like `numpy_array * image`.
- Python `Image` scalar modulus operators (`%`, `%=`) now work, and the reflected `__rmod__` was added.
- Fixed the CMake CMP0175 warning from multiple `COMMENT` arguments in the Java distribution target, and the duplicate `-lm` linker warnings when building the Examples with AppleClang.

## ITK 5.4.8

This distribution is based on the [Insight Toolkit 5.4.8 release](https://github.com/InsightSoftwareConsortium/ITK/releases/tag/v5.4.8). The optional SimpleElastix build uses [elastix 5.3.1](https://github.com/SuperElastix/elastix/releases/tag/5.3.1).

## Contributors

Thank you to @BakaryGibba and @Zephyr761 for their contributions to this release.

## What's Changed
* ENH: Remove signed label support from LabelIntensityStatisticsImageFilter (backport) by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2813
* Backport comment spell check to pre-commit by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2824
* COMP: Raise CMake minimum to 3.19 and policy ceiling to 3.28 by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2827
* Update pre-commit hooks to match main by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2825
* Backport: modernized Python buffer/array interface for Image (clean history) by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2829
* ENH: Build Python wheels with scikit-build-core instead of setup.py by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2832
* ENH: Connect SuperBuild's install to scikit-build-core (SKBUILD) by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2834
* CI: Package Linux wheels with manylinux_2_28 instead of manylinux2014 by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2838
* BUG: Unify .gitignore between main and release by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2847
* BUG: Add two missing .gitignore entries, also backported to release by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2848
* BUG: Unify .gitignore between main and release by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2845
* CI: Enable Elastix in Package workflow builds by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2842
* BUG: Ignore .claude/settings.local.json by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2850
* ENH: Add root pyproject.toml for scikit-build-core packaging by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2844
* ENH: Build and publish the Python sdist in the Package workflow by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2852
* BUG: Backport ImageBuffer cyclic garbage collection by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2853
* BUG: Exclude Python sdist from GitHub release assets by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2859
* CI: Use GitHub-hosted macos-15 runner for macOS ARM packaging by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2856
* ENH: Add wrapping for itk::WeightedAddImageFilter (release backport) by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2858
* CI: Remove CMP0140 warning from release dashboard driver by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2862
* ENH: Use ITK build tree for Python wheel builds by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2867
* BUG: Return NotImplemented from Image operators for unsupported operands by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2881
* BUG: Check vector component count in binary functor filters by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2880
* DOC: Use docs.itk.org latest Doxygen as ITK tag root URL by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2886
* BUG: Check components in PasteImageFilter source image by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2887
* ENH: Add ElastixImageFilter::GetTransformParameterMaps by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2895
* DOC: Backport Elastix Sphinx documentation and examples to release by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2893
* DOC: Backport Python Image notebooks to release by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2900
* BUG: Fix Python Image scalar modulus operators (release) by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2899
* DOC: Use SimpleITK 2.6.0rc1 release for docs build by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2903
* ENH: Backport SimpleITK_DEAD_STRIP to release to reduce Linux wheel size by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2905
* DOC: Document pip source builds with Elastix for 2.6 release by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2910
* DOC: Use GetTransformParameterMaps in Elastix examples by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2907
* COMP: Fix multiple COMMENT arguments in add_custom_command (CMP0175) by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2913
* COMP: Use CMake policy range for Examples to avoid duplicate -lm warnings by @blowekamp in https://github.com/SimpleITK/SimpleITK/pull/2912


**Full Changelog**: https://github.com/SimpleITK/SimpleITK/compare/v2.5.8...v2.6.0
