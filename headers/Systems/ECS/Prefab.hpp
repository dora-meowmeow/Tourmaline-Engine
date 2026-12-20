/*
 * SPDX-FileCopyrightText: Dora "cat" <cat@thenight.club>
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */

#ifndef GUARD_TOURMALINE_PREFAB_H
#define GUARD_TOURMALINE_PREFAB_H

#include "BuiltinComponents.hpp"

#include <tuple>

/**
 * @file
 * @brief Basic Prefab capacity.
 */

namespace Tourmaline::Systems::ECS {

/**
 * @brief The prefab class. Prefabs are used to quickly mass produce
 * entities with multiple pre-determined components.
 *
 * @tparam Components Any classes that satisfy the
 * Tourmaline::Systems::Ecs::isAcomponent concept.
 */
template <isAComponent... Components> class Prefab {
private:
  std::tuple<Components...> components;

public:
  /// @brief The signature of the tuple of components.
  using tupleSignature = decltype(components);

  /**
   * @brief Tries to default construct every component.
   * @note While doing this should not cause any major issues, it is still not
   * recommended. Since any component that has a member that is declared but not
   * set any value will have a random value.
   */
  Prefab() : components() {}

  /**
   * @brief Constructs a prefab with the given arguments.
   * @param arguments These arguments are forwarded to construct each component
   * inside the prefab.
   */
  Prefab(Components... arguments)
      : components(std::forward_as_tuple(arguments...)) {}

  /**
   * @brief Fetches the internal tuple storage of components.
   * @return A reference to the internal tuple of components.
   */
  std::tuple<Components...> &GetTuple() { return components; }

  /**
   * @brief Fetches one specified component from the internal tuple.
   * @tparam Component any class that satisfies the
   * Tourmaline::Systems::ECS::isAComponent concept.
   * Must be a component type that is already inside this prefab.
   * @return A reference to the requested component.
   */
  template <isAComponent Component> Component &GetComponent() {
    return std::get<Component>(components);
  };

  /**
   * @brief Copies one specified component from the internal tuple.
   * @tparam Component any class that satisfies the
   * Tourmaline::Systems::ECS::isAComponent concept.
   * Must be a component type that is already inside this prefab.
   * @return A reference to the requested component.
   */
  template <isAComponent Component> Component GetComponent() const {
    return std::get<Component>(components);
  };
};

} // namespace Tourmaline::Systems::ECS
#endif
