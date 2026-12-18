/*
 * SPDX-FileCopyrightText: Dora "cat" <cat@thenight.club>
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */

#include <Tourmaline/Systems/ECS.hpp>
#include <Tourmaline/Systems/ECS/BuiltinComponents.hpp>
#include <Tourmaline/Systems/Logging.hpp>
#include <Tourmaline/Systems/Random.hpp>

using namespace Tourmaline;
using namespace Systems;

void move(Components::Transform &transform) {
  transform.Matrix.translate({Random::Generate(10.0f) - 5,
                              Random::Generate(10.0f) - 5,
                              Random::Generate(10.0f) - 5});
}

void rotate(Components::Transform &transform) {
  transform.Matrix.rotate(0.1, {1.0f, 0.0f, 0.0f});
}

void printLocation(const Components::EntityId &entity,
                   Components::Transform &transform) {
  auto translate = transform.Matrix.translation();
  auto rotate = transform.Matrix.getEulerAngles();

  Logging::LogFormatted(
      "Entity {} is at location ({}, {}, {}) with X rotation ({})", "Test",
      Logging::Info, entity.uuid.asString(), translate.x(), translate.y(),
      translate.z(), rotate.x());
}

constexpr uint8_t goal = 5;
constexpr uint8_t steps = 3;
int main() {
  ECS::World world{};

  for (uint8_t x = 0; x < goal; x++) {
    world.AddComponent<Components::Transform>(world.CreateEntity());
  }

  world.AddSystem(&move);
  world.AddSystem(&rotate, ECS::SystemPriority::Pre);
  world.AddSystem(&printLocation, ECS::SystemPriority::Post);

  for (uint8_t x = 0; x < steps; x++) {
    world.Step();
    Logging::Log("----- Next Step -----", "Test");
  }

  Logging::Log("Tourmaline ran the demo successfully", "Test");
}
