.. _lbl_symmetric_normalization_example:

SyN Image Registration Method
=============================


Overview
--------

This example registers two images in two stages. The ImageRegistrationMethod
finds an affine transform, and the `SyNImageRegistrationMethod
<https://simpleitk.org/doxygen/latest/html/classitk_1_1simple_1_1SyNImageRegistrationMethod.html>`_
then finds a deformation that starts from it, passed with
**SetMovingInitialTransform**. The complete mapping from the fixed image to the
moving image is the composite of the two transforms.

See :ref:`lbl_symmetric_normalization` for the settings of the class.

Code
----

.. tabs::

  .. tab:: C++

    .. literalinclude:: ../../Examples/SyNImageRegistrationMethod/SyNImageRegistrationMethod.cxx
       :language: c++
       :lines: 18-

  .. tab:: Python

    .. literalinclude:: ../../Examples/SyNImageRegistrationMethod/SyNImageRegistrationMethod.py
       :language: python
       :lines: 1,19-
