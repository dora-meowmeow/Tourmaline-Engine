/*
 * SPDX-FileCopyrightText: Dora "cat" <cat@thenight.club>
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */

#ifndef GUARD_TOURMALINE_BUILTIN_COMPONENTS_H
#define GUARD_TOURMALINE_BUILTIN_COMPONENTS_H

#include "../../Containers/TypeList.hpp"
#include "../../Types/Matrix.hpp"
#include "../../Types/UUID.hpp"
#include <concepts>
#include <type_traits>

/**
 * @file
 * @brief Builtin components and Base component.
 */

namespace Tourmaline::Systems::ECS {
/// @brief Used for when you need to know if a type inherits from
/// Tourmaline::Systems::ECS::Component.
///
/// @note if you want to know if a type is a component use isAComponent concept
/// instead.
struct ComponentTag {};

/// @brief Base component that every component must publicly inherit from.
template <typename ComponentType,
          Containers::isTypeList ComponentList = Containers::TypeList<10'000>,
          bool = ComponentList::template AddType<ComponentType>()>
struct Component : public ComponentTag {
public:
  /**
   * @brief Whether or not if the component is enabled.
   */
  bool isEnabled = true;
};

/**
 * @brief Check if a type is a valid component.
 * @tparam T type to check if it inherits from
 * Tourmaline::Systems::ECS::Component and satisfies std::is_aggregate.
 */
template <typename T>
concept isAComponent =
    std::derived_from<T, ECS::ComponentTag> && std::is_aggregate_v<T>;

} // namespace Tourmaline::Systems::ECS
namespace Tourmaline::Systems::Components {
/**
 * @brief Fundamental Entity component that every entity in ECS needs to have.
 * This is mostly here to make the codebase for ECS::World easier to
 * manage.
 */
struct EntityId : public ECS::Component<EntityId> {
  /**
   * @brief UUID of the entity that owns it.
   */
  const Type::UUID uuid;
};
/**
 * @brief Fundamental Transform component that every entity in ECS must have.
 */
struct Transform : public ECS::Component<Transform> {
  /**
   * @brief Transformation Matrix used to manipulate an object in 3D space.
   *
   * @see [What is a transformation
   * matrix?](https://www.geeksforgeeks.org/maths/transformation-matrix/)
   * @see Tourmaline::Type::Matrix
   * @see Magnum::Math::Matrix4
   */
  Type::Matrix Matrix{};
};
} // namespace Tourmaline::Systems::Components
#endif
