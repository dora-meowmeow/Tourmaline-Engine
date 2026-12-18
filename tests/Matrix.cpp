/*
 * SPDX-FileCopyrightText: Dora "cat" <cat@thenight.club>
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */

#include "Types/Matrix.hpp"
#include "Corrade/TestSuite/Tester.h"
#include "Magnum/Math/Matrix4.h"
#include "Magnum/Math/Quaternion.h"
#include "Magnum/Math/Vector3.h"
#include "Tests.hpp"
#include "Types/Units.hpp"
#include <numbers>

using namespace Tourmaline;
using namespace Magnum;

// I got the expected values mostly from blender
// Thank you to blender for being awesome :D

void Tests::Matrix_Create() {
  // Since this tests run BEFORE GetValues (it has to because how else?)
  // I won't be checking if the data here is *valid*, however in next test
  // we can do so. Just seeing if I can construct as expected.
  //
  // I expect this to fail in incredibly niche edge cases.
  Type::Matrix empty;
  Type::Matrix filled(5);
  Type::Matrix copy(filled); // This must be a copy since const Matrix&
  (void)copy;
  Math::Matrix4<float> magnumMatrix;
  Type::Matrix copyFromMagnum(
      magnumMatrix); // This too must be a copy since const Matrix&
  Type::Matrix fromTranslate = Type::Matrix::FromTranslation({1, 0, -20});
  (void)fromTranslate;
  CORRADE_VERIFY(true);
}

void Tests::Matrix_GetValues() {
  // Have to assume that Magnum is correct
  Type::Matrix matrix;
  Math::Vector3<float> expected{0.0f};
  CORRADE_COMPARE(matrix.getEulerAngles(), expected);

  Rad rotation{std::numbers::pi / 4.0f};
  expected.y() = static_cast<float>(rotation);
  // Local translation
  matrix = matrix * Math::Matrix4<float>::rotation(rotation, matrix.up());
  CORRADE_COMPARE(matrix.getEulerAngles(), expected);
  rotation = Rad{std::numbers::pi / 3.0f};

  // Global
  matrix =
      Math::Matrix4<float>::rotation(rotation, {1.0f, 0.0f, 0.0f}) * matrix;
  expected = {67.7923, 20.7048, 40.8934};
  CORRADE_COMPARE(matrix.getEulerAngles(Type::AngleUnit::Degrees), expected);

  // Quats
  matrix = {};
  Math::Quaternion<float> quad = Math::Quaternion<float>::rotation(
      Rad{std::numbers::pi / 4.0f}, {0.0f, 1.0f, 0.0f});
  matrix = Math::Matrix4<float>::from(
      matrix.rotationScaling() * quad.toMatrix(), {});
  CORRADE_COMPARE(matrix.getQuaternion(), quad);

  Math::Quaternion<float> quad2 = Math::Quaternion<float>::rotation(
      Rad{std::numbers::pi / 3.0f}, {1.0f, 0.0f, 0.0f});
  matrix = Math::Matrix4<float>::from(
      quad2.toMatrix() * matrix.rotationScaling(), {});
  CORRADE_COMPARE(matrix.getQuaternion(), quad2 * quad);
}

void Tests::Matrix_RotateQuaternion() {
  // rotate and rotateEuler uses rotateQuaternion in the back
  Type::Matrix matrix;
  Math::Quaternion<float> expected, appliedRotation;
  appliedRotation = Math::Quaternion<float>::rotation(
      Rad(std::numbers::pi / 6),
      Math::Vector3<float>{1.0f, 1.0f, 0.0f}.normalized());
  expected = appliedRotation;
  matrix.rotateQuaternion(appliedRotation);
  CORRADE_COMPARE(matrix.getQuaternion(), expected);

  appliedRotation = Math::Quaternion<float>::rotation(
      Rad{std::numbers::pi / 3},
      Math::Vector3<float>{2.0f, 0.0f, -1.2f}.normalized());
  expected = expected * appliedRotation;
  matrix.rotateQuaternion(appliedRotation, Type::Apply::Locally);
  CORRADE_COMPARE(matrix.getQuaternion(), expected);

  appliedRotation = Math::Quaternion<float>::rotation(
      Rad{std::numbers::pi / 8},
      Math::Vector3<float>{0.2f, -1.0f, 0.5f}.normalized());
  expected = appliedRotation * expected;
  matrix.rotateQuaternion(appliedRotation, Type::Apply::Globally);
  CORRADE_COMPARE(matrix.getQuaternion(), expected);
}

void Tests::Matrix_RotateEuler() {
  Type::Matrix matrix;
  Math::Vector3<float> expected{0.0f},
      appliedRotation{std::numbers::pi / 4, 0.0f, 0.0f};
  expected = appliedRotation;
  matrix.rotateEuler(appliedRotation);
  CORRADE_COMPARE(matrix.getEulerAngles(), expected);

  appliedRotation = {-std::numbers::pi / 8, std::numbers::pi / 12,
                     -std::numbers::pi / 6};
  // I got this result from doing these rotations on blender Z->Y->X
  expected = {0.41003, 0.55215, -0.187249};
  matrix.rotateEuler(appliedRotation, Type::Apply::Locally);
  CORRADE_COMPARE(matrix.getEulerAngles(), expected);

  expected = {-0.145636, 0.676414, -0.984963};
  matrix.rotateEuler(appliedRotation, Type::Apply::Globally);
  CORRADE_COMPARE(matrix.getEulerAngles(), expected);
}

void Tests::Matrix_Translate() {
  Type::Matrix matrix;
  Math::Vector3<float> expected{0.0f};
  CORRADE_COMPARE(matrix.translation(), expected);

  matrix.setTranslation({1.0f, 0.5f, -2.2f});
  expected = {1.0f, 0.5f, -2.2f};
  CORRADE_COMPARE(matrix.translation(), expected);

  matrix.translate({-1.0f, 4.25f, 0.2});
  expected = {0.0f, 4.75f, -2.0f};
  CORRADE_COMPARE(matrix.translation(), expected);

  // Rotation + Translate globally and locally
  matrix.rotate(std::numbers::pi / 4.0f, {1.0f, 0.0f, 0.0f},
                Type::Apply::Globally);
  CORRADE_COMPARE(matrix.translation(), expected);

  matrix.translate({-0.5f, 1.0f, 2.5f}, Type::Apply::Globally);
  expected = {-0.5f, 5.75f, 0.5f};
  CORRADE_COMPARE(matrix.translation(), expected);

  matrix.translate({-1.0f, 1.0f, 0.5f}, Type::Apply::Locally);
  expected = {-1.5f, 6.10355, 1.56066};
  CORRADE_COMPARE(matrix.translation(), expected);
}

void Tests::Matrix_Scale() {
  Type::Matrix matrix;
  Math::Vector3<float> expected{1.0f};
  CORRADE_COMPARE(matrix.scaling(), expected);

  matrix.setScaling(0.25f);
  expected = Math::Vector3<float>{0.25};
  CORRADE_COMPARE(matrix.scaling(), expected);

  matrix.setScaling({0.25f, 0.5f, 1.5f});
  expected = {0.25f, 0.5f, 1.5f};
  CORRADE_COMPARE(matrix.scaling(), expected);

  matrix.scale(2.0f);
  expected *= 2.0f;
  CORRADE_COMPARE(matrix.scaling(), expected);

  matrix.scale({2.0f, 1.0f, 0.25f});
  expected = {1.0f, 1.0f, 0.75f};
  CORRADE_COMPARE(matrix.scaling(), expected);

  // Rotation + Scaling global and local
  matrix.rotate(std::numbers::pi / 4.0f, {1.0f, 0.0f, 0.0f},
                Type::Apply::Globally);
  CORRADE_COMPARE(matrix.scaling(), expected);

  matrix.scale(2.0f, Type::Apply::Locally);
  expected *= 2.0f;
  CORRADE_COMPARE(matrix.scaling(), expected);

  matrix.setScaling({1.0f, 1.0f, 0.75f});
  matrix.scale(2.0f, Type::Apply::Globally);
  expected = {2, 3.16228, 2.37171};
  CORRADE_COMPARE(matrix.scaling(), expected);
}
