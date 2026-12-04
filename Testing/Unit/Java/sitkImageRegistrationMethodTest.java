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

import org.itk.simple.ImageRegistrationMethod;
import org.itk.simple.SeedEnum;
import org.itk.simple.VectorDouble;

class sitkImageRegistrationMethodTest {
  public static void main(String[] args) {
    ImageRegistrationMethod registration = new ImageRegistrationMethod();
    SeedEnum seed = SeedEnum.sitkWallClock;

    registration.setMetricSamplingPercentage(0.01, seed);
    VectorDouble percentages = registration.getMetricSamplingPercentagePerLevel();
    if (percentages.size() != 1 || percentages.get(0) != 0.01) {
      throw new AssertionError("Expected a sampling percentage of 0.01");
    }

    registration.setMetricSamplingPercentagePerLevel(new VectorDouble(new double[] { 0.25, 0.5 }), seed);
    percentages = registration.getMetricSamplingPercentagePerLevel();
    if (percentages.size() != 2 || percentages.get(0) != 0.25 || percentages.get(1) != 0.5) {
      throw new AssertionError("Expected sampling percentages of 0.25 and 0.5");
    }
    registration.setOptimizerAsOnePlusOneEvolutionary(100, 1.5e-4, 1.01, -1.0, -1.0, seed);

    registration.setMetricSamplingPercentage(0.01, 0L);
    registration.setMetricSamplingPercentage(0.01, 4294967295L);
    registration.setMetricSamplingPercentage(0.01);
  }
}
