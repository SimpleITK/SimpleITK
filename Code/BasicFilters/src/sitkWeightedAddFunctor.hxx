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
#ifndef sitkWeightedAddFunctor_hxx
#define sitkWeightedAddFunctor_hxx

#include "itkNumericTraits.h"
#include "itkMath.h"

namespace itk::simple::detail
{

/** Weighted sum functor for use with itk::BinaryFunctorImageFilter.
 *
 * Equivalent to ITK's WeightedAdd2 functor. It is a local copy because ITK
 * versions before 6.0 take a pixel-valued alpha, which does not compile for
 * vector pixel types.
 */
template <typename TInput1, typename TInput2, typename TOutput>
class WeightedAddFunctor
{
public:
  using RealType = typename itk::NumericTraits<TInput1>::RealType;
  using ScalarRealType = typename itk::NumericTraits<TInput1>::ScalarRealType;

  WeightedAddFunctor() = default;
  ~WeightedAddFunctor() = default;

  bool
  operator==(const WeightedAddFunctor & other) const
  {
    return itk::Math::ExactlyEquals(m_Alpha, other.m_Alpha);
  }

  bool
  operator!=(const WeightedAddFunctor & other) const
  {
    return !(*this == other);
  }

  TOutput
  operator()(const TInput1 & A, const TInput2 & B) const
  {
    const RealType sum1 = static_cast<RealType>(A) * m_Alpha;
    const RealType sum2 = static_cast<RealType>(B) * m_Beta;

    return static_cast<TOutput>(sum1 + sum2);
  }

  void
  SetAlpha(ScalarRealType alpha)
  {
    m_Alpha = alpha;
    m_Beta = itk::NumericTraits<ScalarRealType>::OneValue() - m_Alpha;
  }

  ScalarRealType
  GetAlpha() const
  {
    return m_Alpha;
  }

private:
  ScalarRealType m_Alpha{ 0.0 };
  ScalarRealType m_Beta{ itk::NumericTraits<ScalarRealType>::OneValue() }; // avoids a subtraction at every pixel
};

} // namespace itk::simple::detail

#endif
