/*
 * SPDX-FileCopyrightText: Dora "cat" <cat@thenight.club>
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */

/*
 * This file is exclusively here to check if a compontent defined in a different
 * TU carries to any TU that includes it. By default this should be true,
 * however nothing can be taken for granted when dealing with STMP.
 */

#include "Systems/ECS/BuiltinComponents.hpp"

using namespace Tourmaline;
using namespace Systems;

struct isAlive : public ECS::Component<isAlive> {};

// Putting it here cus it clutters ECS.cpp too much

// Source - https://stackoverflow.com/a/25958302
// Posted by Piotr Skotnicki, modified by community. See post 'Timeline' for
// change history Retrieved 2026-12-18, License - CC BY-SA 3.0
template <typename T, typename Tuple> struct has_type;
template <typename T> struct has_type<T, std::tuple<>> : std::false_type {};
template <typename T, typename U, typename... Ts>
struct has_type<T, std::tuple<U, Ts...>> : has_type<T, std::tuple<Ts...>> {};
template <typename T, typename... Ts>
struct has_type<T, std::tuple<T, Ts...>> : std::true_type {};
