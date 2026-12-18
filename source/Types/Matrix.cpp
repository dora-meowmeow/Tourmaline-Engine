/*
 * SPDX-FileCopyrightText: Dora "cat" <cat@thenight.club>
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */

#include "Magnum/Math/Angle.h"
#include "Magnum/Math/Math.h"
#include "Magnum/Math/Matrix3.h" // IWYU pragma: keep
#include "Magnum/Math/Matrix4.h"
#include "Magnum/Math/Quaternion.h"

#include "Magnum/Math/Vector3.h"
#include "Systems/Logging.hpp"
#include "Types/Matrix.hpp"
#include "Types/Units.hpp"

using namespace Tourmaline;
using namespace Magnum::Math;

Vector3<float>
Type::Matrix::getEulerAngles(Tourmaline::Type::AngleUnit anglesIn) const {
  Vector3<Rad<float>> result =
      Magnum::Math::Quaternion<float>::fromMatrix(this->rotation()).toEuler();

  if (anglesIn == AngleUnit::Radians) {
    return Vector3<float>(result);
  }
  return Vector3<float>(Vector3<Deg<float>>(result));
}

Type::Matrix &Type::Matrix::rotateEuler(const Vector3<float> &angles,
                                        Apply order, AngleUnit anglesIn) {
  // I regret adding euler angles
  Quaternion<float> rotation;
  Vector3<Rad<float>> radAngles;
  if (anglesIn == AngleUnit::Degrees) {
    radAngles = Vector3<Rad<float>>(Vector3<Deg<float>>(angles));
  } else {
    radAngles = Vector3<Rad<float>>(angles);
  }

  rotation =
      Quaternion<float>::rotation(radAngles.z(), Vector3<float>::zAxis()) *
      Quaternion<float>::rotation(radAngles.y(), Vector3<float>::yAxis()) *
      Quaternion<float>::rotation(radAngles.x(), Vector3<float>::xAxis());

  return rotateQuaternion(rotation, order);
}

Magnum::Math::Quaternion<float> Type::Matrix::getQuaternion() const {
  return Magnum::Math::Quaternion<float>::fromMatrix(rotation());
}

Type::Matrix &Type::Matrix::rotate(float angle,
                                   Magnum::Math::Vector3<float> rotationAxis,
                                   Apply order, AngleUnit anglesIn) {
  if (rotationAxis.isZero()) {
    Systems::Logging::Log("Tried to rotate with a vector that is equal to "
                          "(0,0,0). This is impossible since this vector "
                          "cannot be an axis. Returning...",
                          "Matrix/rotate", Systems::Logging::Warning);
    return *this;
  }

  Quaternion<float> rotation;
  if (anglesIn == AngleUnit::Radians) [[likely]] {
    rotation = Quaternion<float>::rotation(Rad<float>(angle),
                                           rotationAxis.normalized());
  } else {
    rotation = Quaternion<float>::rotation(Rad<float>(Deg<float>(angle)),
                                           rotationAxis.normalized());
  }

  return rotateQuaternion(rotation, order);
}

Type::Matrix &
Type::Matrix::rotateQuaternion(Magnum::Math::Quaternion<float> quaternion,
                               Apply order) {
  if (order == Apply::Locally) {
    *this =
        Matrix4::from(rotationScaling() * quaternion.toMatrix(), translation());
    return *this;
  }

  *this =
      Matrix4::from(quaternion.toMatrix() * rotationScaling(), translation());

  return *this;
}

Type::Matrix &
Type::Matrix::translate(const Magnum::Math::Vector3<float> &position,
                        Apply order) {
  if (order == Apply::Locally) {
    Matrix3x3<float> normalizedAxies = rotation();
    translation() += position.x() * normalizedAxies[0] +
                     position.y() * normalizedAxies[1] +
                     position.z() * normalizedAxies[2];
    return *this;
  }
  translation() += position;
  return *this;
}

Type::Matrix &
Type::Matrix::setTranslation(const Magnum::Math::Vector3<float> &position) {
  translation() = position;
  return *this;
}

Type::Matrix &Type::Matrix::scale(const Magnum::Math::Vector3<float> &scaleBy,
                                  Apply order) {
  if (order == Apply::Locally) {
    *this = *this * Matrix::scaling(scaleBy);
    return *this;
  }
  *this = Matrix::scaling(scaleBy) * *this;
  return *this;
}

Type::Matrix &Type::Matrix::scale(float scaleBy, Apply order) {
  return scale(Vector3<float>{scaleBy}, order);
}

Type::Matrix &
Type::Matrix::setScaling(const Magnum::Math::Vector3<float> &scale) {
  Matrix3x3<float> top = rotation();
  // Trying best to preserve rotation
  for (uint8_t index = 0; index < 3; index++) {
    (*this)[index][index] = scale[index] * top[index][index];
  }
  return *this;
}

Type::Matrix &Type::Matrix::setScaling(float scale) {
  return setScaling(Vector3<float>{scale});
}

Magnum::Math::Matrix4<float> &Type::Matrix::asMagnumMatrix() {
  return *static_cast<Magnum::Math::Matrix4<float> *>(this);
}
