Reading and Writing for Images and Transforms
*********************************************

.. _image-io:

Images
======

There are numerous file formats support by SimpleITK's image readers and writers.
Support for a particular format is handled by a specific ITK
`ImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1ImageIOBase.html>`_ class.
By default, the ImageIO is automatically determined for a particular file based
on the file name suffix and/or the contents of the file's header.
Advanced SimpleITK installations can configure or extend which file formats
are supported by SimpleITK. A list of registered ImageIO's can be found using the
``GetRegisteredImageIOs()`` method, but is posted here:

    - `BMPImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1BMPImageIO.html>`_ ( \*.bmp, \*.BMP )
    - `BioRadImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1BioRadImageIO.html>`_ ( \*.PIC, \*.pic )
    - `Bruker2dseqImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1Bruker2dseqImageIO.html>`_
    - `GDCMImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1GDCMImageIO.html>`_
    - `GE4ImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1GE4ImageIO.html>`_
    - `GE5ImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1GE5ImageIO.html>`_
    - `GiplImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1GiplImageIO.html>`_ ( \*.gipl \*.gipl.gz)
    - `HDF5ImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1HDF5ImageIO.html>`_
    - `JPEGImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1JPEGImageIO.html>`_ ( \*.jpg, \*.JPG, \*.jpeg, \*.JPEG )
    - `LSMImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1LSMImageIO.html>`_ ( \*.tif, \*.TIF, \*.tiff, \*.TIFF, \*.lsm, \*.LSM )
    - `MINCImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1MINCImageIO.html>`_ ( \*.mnc, \*.MNC )
    - `MRCImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1MRCImageIO.html>`_ ( \*.mrc, \*.rec )
    - `MetaImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1MetaImageIO.html>`_ ( \*.mha, \*.mhd )
    - `NiftiImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1NiftiImageIO.html>`_ ( \*.nia, \*.nii, \*.nii.gz, \*.hdr, \*.img, \*.img.gz )
    - `NrrdImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1NrrdImageIO.html>`_ ( \*.nrrd, \*.nhdr )
    - `PNGImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1PNGImageIO.html>`_ ( \*.png, \*.PNG )
    - `StimulateImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1StimulateImageIO.html>`_
    - `TIFFImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1TIFFImageIO.html>`_ ( \*.tif, \*.TIF, \*.tiff, \*.TIFF )
    - `VTKImageIO <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1VTKImageIO.html>`_ ( \*.vtk )


A read and write example using SimpleITK's `ImageFileReader <https://simpleitk.org/doxygen/latest/html/classitk_1_1simple_1_1ImageFileReader.html>`_ and `ImageFileWriter <https://simpleitk.org/doxygen/latest/html/classitk_1_1simple_1_1ImageFileWriter.html>`_ classes:

.. tabs::
  .. tab:: C#

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.cs
       :language: csharp
       :start-after: //START_OO_IMAGE_READER_WRITER_EXAMPLE
       :end-before: //END_OO_IMAGE_READER_WRITER_EXAMPLE

  .. tab:: C++

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.cxx
       :language: cpp
       :start-after: // START_OO_IMAGE_READER_WRITER_EXAMPLE
       :end-before: // END_OO_IMAGE_READER_WRITER_EXAMPLE

  .. tab:: Java

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.java
       :language: java
       :start-after: //START_OO_IMAGE_READER_WRITER_EXAMPLE
       :end-before: //END_OO_IMAGE_READER_WRITER_EXAMPLE

  .. tab:: Lua

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.lua
       :language: lua
       :start-after: --START_OO_IMAGE_READER_WRITER_EXAMPLE
       :end-before: --END_OO_IMAGE_READER_WRITER_EXAMPLE

  .. tab:: Python

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.py
       :language: python
       :start-after: #START_OO_IMAGE_READER_WRITER_EXAMPLE
       :end-before: #END_OO_IMAGE_READER_WRITER_EXAMPLE

  .. tab:: R

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.R
       :language: r
       :start-after: #START_OO_IMAGE_READER_WRITER_EXAMPLE
       :end-before: #END_OO_IMAGE_READER_WRITER_EXAMPLE

  .. tab:: Ruby

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.rb
       :language: ruby
       :start-after: #START_OO_IMAGE_READER_WRITER_EXAMPLE
       :end-before: #END_OO_IMAGE_READER_WRITER_EXAMPLE

  .. tab:: Tcl

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.tcl
       :language: tcl
       :start-after: #START_OO_IMAGE_READER_WRITER_EXAMPLE
       :end-before: #END_OO_IMAGE_READER_WRITER_EXAMPLE

The above example specifies using the PNGImageIO to read the file.
If that line is omitted, SimpleITK would determine which IO to use automatically,
based on the file name's suffix and/or the file's header.

A more compact example using SimpleITK's procedural interface:

.. tabs::
  .. tab:: C#

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.cs
       :language: csharp
       :start-after: //START_PROCEDURAL_IMAGE_READER_WRITER_EXAMPLE
       :end-before: //END_PROCEDURAL_IMAGE_READER_WRITER_EXAMPLE

  .. tab:: C++

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.cxx
       :language: cpp
       :start-after: // START_PROCEDURAL_IMAGE_READER_WRITER_EXAMPLE
       :end-before: // END_PROCEDURAL_IMAGE_READER_WRITER_EXAMPLE

  .. tab:: Java

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.java
       :language: java
       :start-after: //START_PROCEDURAL_IMAGE_READER_WRITER_EXAMPLE
       :end-before: //END_PROCEDURAL_IMAGE_READER_WRITER_EXAMPLE

  .. tab:: Lua

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.lua
       :language: lua
       :start-after: --START_PROCEDURAL_IMAGE_READER_WRITER_EXAMPLE
       :end-before: --END_PROCEDURAL_IMAGE_READER_WRITER_EXAMPLE

  .. tab:: Python

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.py
       :language: python
       :start-after: #START_PROCEDURAL_IMAGE_READER_WRITER_EXAMPLE
       :end-before: #END_PROCEDURAL_IMAGE_READER_WRITER_EXAMPLE

  .. tab:: R

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.R
       :language: r
       :start-after: #START_PROCEDURAL_IMAGE_READER_WRITER_EXAMPLE
       :end-before: #END_PROCEDURAL_IMAGE_READER_WRITER_EXAMPLE

  .. tab:: Ruby

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.rb
       :language: ruby
       :start-after: #START_PROCEDURAL_IMAGE_READER_WRITER_EXAMPLE
       :end-before: #END_PROCEDURAL_IMAGE_READER_WRITER_EXAMPLE

  .. tab:: Tcl

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.tcl
       :language: tcl
       :start-after: #START_PROCEDURAL_IMAGE_READER_WRITER_EXAMPLE
       :end-before: #END_PROCEDURAL_IMAGE_READER_WRITER_EXAMPLE

Similarly, if the imageIO parameter is omitted, SimpleITK will determine
which IO to use automatically.

Finally, one can also specify the desired pixel type for the returned image,
regardless of the underlying pixel type. This is done via the ``SetOutputPixelType`` of
the ``ImageFileReader`` or setting the ``ReadImage``'s ``outputPixelType`` parameter.

When reading a scalar image and specifying a different scalar type from the underlying one,
the returned image's pixel type will be a simple casting of the actual type. This casting can result
in loss of data when performing a narrowing conversion. For example, if
the underlying pixel type is ``sitk.sitkFloat32`` and the specified pixel type
is ``sitk.sitkUInt8``. Explicitly specifying a pixel type is commonly done in conjunction
with the SimpleITK registration framework. This framework only accepts images with
float pixel types. Therefore, it is common to read the images and specify their pixel type as
``sitk.sitkFloat32`` or ``sitk.sitkFloat64``.

When reading a vector image and specifying the pixel type as a scalar, the returned pixel
values are computed based on the number of channels in the original image. This conversion makes
several assumptions, three channels mean an RGB image, four channels an RGBA image. These assumptions are
useful, but may not be what you need if the original image was not in these color-spaces (e.g. HSV).

For those looking for further details, the ITK class which deals with these conversions is
`ConvertPixelBuffer <https://docs.itk.org/projects/doxygen/en/stable/classitk_1_1ConvertPixelBuffer.html>`_.



.. _transformation-io:

Transformations
===============

In SimpleITK, transformation files can be written in several different formats.
Just as there are numerous IOs for images, there are several for transforms,
including TxtTransformIO, MINCTransformIO, HDF5TransformIO, and MatlabTransformIO
(although this list can be extended as well). These support a variety of file
formats, including .txt, .tfm, .xfm, .hdf and .mat.

Because of the size of displacement fields, writing them may require more careful
attention.  To save a displacement field we recommend using one of the binary
transformation file formats (e.g. .hdf, .mat). Saving it in a text based format
results in significantly larger files and longer IO runtimes. Another option is
to save the displacement field found in a DisplacementFieldTransform object as an
image (.nrrd, .nhdr, .mha, .mhd, .nii, .nii.gz).

Here is a simple example of creating a transformation, writing it to a file,
reading it back, and then comparing the results.

.. tabs::
  .. tab:: C#

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.cs
       :language: csharp
       :start-after: //START_PROCEDURAL_TRANSFORM_READER_WRITER_EXAMPLE
       :end-before: //END_PROCEDURAL_TRANSFORM_READER_WRITER_EXAMPLE

  .. tab:: C++

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.cxx
       :language: c++
       :start-after: // START_PROCEDURAL_TRANSFORM_READER_WRITER_EXAMPLE
       :end-before: // END_PROCEDURAL_TRANSFORM_READER_WRITER_EXAMPLE

  .. tab:: Java

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.java
       :language: java
       :start-after: //START_PROCEDURAL_TRANSFORM_READER_WRITER_EXAMPLE
       :end-before: //END_PROCEDURAL_TRANSFORM_READER_WRITER_EXAMPLE

  .. tab:: Lua

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.lua
       :language: lua
       :start-after: --START_PROCEDURAL_TRANSFORM_READER_WRITER_EXAMPLE
       :end-before: --END_PROCEDURAL_TRANSFORM_READER_WRITER_EXAMPLE

  .. tab:: Python

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.py
       :language: python
       :start-after: #START_PROCEDURAL_TRANSFORM_READER_WRITER_EXAMPLE
       :end-before: #END_PROCEDURAL_TRANSFORM_READER_WRITER_EXAMPLE

  .. tab:: R

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.R
       :language: r
       :start-after: #START_PROCEDURAL_TRANSFORM_READER_WRITER_EXAMPLE
       :end-before: #END_PROCEDURAL_TRANSFORM_READER_WRITER_EXAMPLE

  .. tab:: Ruby

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.rb
       :language: ruby
       :start-after: #START_PROCEDURAL_TRANSFORM_READER_WRITER_EXAMPLE
       :end-before: #END_PROCEDURAL_TRANSFORM_READER_WRITER_EXAMPLE

  .. tab:: Tcl

    .. literalinclude:: ../../Examples/SimpleIO/SimpleIO.tcl
       :language: tcl
       :start-after: #START_PROCEDURAL_TRANSFORM_READER_WRITER_EXAMPLE
       :end-before: #END_PROCEDURAL_TRANSFORM_READER_WRITER_EXAMPLE

In all languages, except Python, ``read_result`` returns an object of the
generic ``sitk.Transform()`` class and ``basic_transform`` creates a
``sitk.Euler2DTransform()`` object, but both
represent the same transformation. Although this example only uses a single
SimpleITK transformation, a .tfm file can hold a composite (set of
transformations).

Reading a displacement field image
----------------------------------

Use ``ReadImage`` for a displacement field stored as a vector image, such as a
NIfTI warp written by ANTs. ``ReadTransform`` reads files in a transformation
file format, such as .tfm. To use the field as a transform, read it as a
64-bit floating-point vector image with one component per spatial dimension:

.. code-block:: python

    import SimpleITK as sitk

    field = sitk.ReadImage("warp.nii.gz", outputPixelType=sitk.sitkVectorFloat64)
    transform = sitk.DisplacementFieldTransform(field)

``DisplacementFieldTransform`` takes ownership of the field and leaves
``field`` empty. To keep the image for further use, pass ``sitk.Image(field)``
to the constructor.
