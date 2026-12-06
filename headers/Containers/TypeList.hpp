/*
 * SPDX-FileCopyrightText: Dora "cat" <cat@thenight.club>
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */
#ifndef GUARD_TOURMALINE_TYPELIST_H
#define GUARD_TOURMALINE_TYPELIST_H
#include <cstddef>
#include <optional>
#include <tuple>
#include <type_traits>
#include <utility>

/**
 * @file
 * @brief A compile-time list of types.
 */

namespace Tourmaline::Containers {
class TypeListTag {};
/**
 * @brief A mutable at compile time list of unique types.
 *
 * Types can be registered to the TypeList. You can get the entire list as a
 * Tuple for runtime use.
 *
 * Few notes:
 * - From my experience MSVC, GCC, and Clang **should** support STMP done in
 * this class. However your milage may vary.
 * - As far as I am aware it is not possible to add a remove type feature.
 * - This is a bodge, I am waiting for all 3 mainline compilers to fully support
 * C++26. When that happens this class may be obsolete!
 * - What I am doing here is not good for compile time, I strongly discourage
 * heavy usage of this. Please only use it as a last resort.
 *
 * @tparam listID ID of the list. TypeList<1> and TypeList<2> will be treated as
 * separate lists.
 *
 * @note TypeList will remove any type qualifier when storing. For example:
 * `int`, `const int`, `int &`, and `const int&` all will be treated as `int`.
 *
 * @warning Do not make instances of this class! If you want a new separate
 * list, please pick a new listID.
 * Additionally TypeList only stores **unique** types! For example: You cannot
 * store `int` type twice.
 */
template <std::size_t listID> class TypeList : public TypeListTag {
  /// @cond
  struct Nothing {};
  template <typename Type, std::size_t listid = listID> struct IsRegistered {
    friend auto TypeList_CheckType(IsRegistered);
  };

  template <std::size_t ID, std::size_t listid = listID> struct TypeID {
    friend auto TypeList_GetTypeFromID(TypeID);
  };

  template <std::size_t ID, typename Type> struct MarkRegistered {
    friend auto TypeList_CheckType(IsRegistered<Type>) {}
    friend auto TypeList_GetTypeFromID(TypeID<ID>) {
      return std::type_identity<Type>{};
    }
  };
  /// @endcond

public:
  /**
   * @brief Counts the number of unique types stored.
   *
   * @tparam ID Do not touch this parameter.
   * @tparam unique Do not touch this parameter.
   *
   * @return Number of unique types stored.
   */
  template <std::size_t ID = 0, auto unique = [] {}>
  static consteval std::size_t GetCount() {
    if constexpr (requires { TypeList_GetTypeFromID(TypeID<ID>{}); }) {
      return GetCount<ID + 1>();
    } else {
      return ID;
    }
  }

  /**
   * @brief Checks if a type is already stored.
   *
   * @tparam Type Type to check.
   * @tparam unique Do not touch this parameter.
   *
   * @return true if already stored, false otherwise.
   */
  template <typename Type, auto unique = [] {}>
  static consteval bool HasType() {
    using type = std::remove_cvref<Type>::type;
    return requires { TypeList_CheckType(IsRegistered<type>{}); };
  }

  /**
   * @brief Tries to add a type to the list.
   *
   * @tparam Type Type to store.
   * @tparam unique Do not touch this parameter.
   * @tparam ID Do not touch this parameter.
   * @tparam exists Do not touch this parameter.
   *
   * @return true if the type was successfully stored, false if the type was
   * already stored in the list.
   */
  template <typename Type, auto unique = [] {},
            size_t ID = GetCount<0, unique>(), bool exists = HasType<Type>(),
            size_t = sizeof(std::conditional_t<
                            exists, Nothing,
                            MarkRegistered<ID, std::remove_cvref_t<Type>>>)>
  static consteval bool AddType() {
    return !exists;
  }

  /**
   * @brief Makes a tuple using the types inside the TypeList.
   *
   * @tparam unique Do not touch this parameter.
   *
   * @return The types stored in TypeList as an std::tuple.
   */
  template <auto unique = [] {}> static consteval auto GetTuple() {
    constexpr std::size_t ID = GetCount<0, unique>();
    return []<std::size_t... index>(std::index_sequence<index...>) {
      return std::tuple<typename decltype(TypeList_GetTypeFromID(
          TypeID<index>{}))::type...>{};
    }(std::make_index_sequence<ID>{});
  }

  /**
   * @brief Makes a tuple using the types inside TypeList wrapped with
   * std::optional.
   *
   * @tparam unique Do not touch this parameter.
   *
   * @return The types stored in TypeList as an std::tuple, each type is wrapped
   * with std::optional.
   */
  template <auto unique = [] {}> static consteval auto GetOptionalTuple() {
    constexpr std::size_t ID = GetCount<0, unique>();
    return []<std::size_t... index>(std::index_sequence<index...>) {
      return std::tuple<std::optional<typename decltype(TypeList_GetTypeFromID(
          TypeID<index>{}))::type>...>{};
    }(std::make_index_sequence<ID>{});
  }
};

template <typename T>
concept isTypeList = std::derived_from<T, TypeListTag>;

} // namespace Tourmaline::Containers
#endif
