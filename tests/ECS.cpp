/*
 * SPDX-FileCopyrightText: Dora "cat" <cat@thenight.club>
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */

#include "Systems/ECS.hpp"
#include "Corrade/TestSuite/Tester.h"
#include "Systems/ECS/BuiltinComponents.hpp"
#include "Systems/Logging.hpp"
#include "Systems/Random.hpp"
#include "Tests.hpp"

using namespace Tourmaline;
using namespace Systems;

struct Status : public Tourmaline::Systems::ECS::Component<Status> {
  int Health = 100;
  int Mana = 50;
  float Sprint = 5.0f;
};
constexpr uint32_t ecsGoal = 50'000;
ECS::World world;

void moveWithRandom(Components::Transform &transform, Status) {
  transform.Matrix.translate({Random::Generate(10.f) - 5,
                              Random::Generate(10.f) - 5,
                              Random::Generate(10.f) - 5});
}

void reportPos(const Components::EntityId &entity,
               Components::Transform &transform) {
  auto translation = transform.Matrix.translation();
  auto rotation = transform.Matrix.getEulerAngles();
  Logging::LogFormatted("{} : ({},{},{}) ({},{},{})", "Info", Logging::Info,
                        entity.uuid.asString(), translation.x(),
                        translation.y(), translation.z(), rotation.x(),
                        rotation.y(), rotation.z());
}

void rotate(Components::Transform &transform) {
  transform.Matrix.rotateEuler({1.0f, 0.2f, -0.3f});
}

void CreationDeletion(const Components::EntityId &entity,
                      const Components::EntityId &) {
  Logging::LogFormatted("{}", "", Logging::Info, entity.uuid.asString());
}

void Tests::ECS_Benchmark_GoalCreate() {
  Logging::LogFormatted("Goal is {} entities", "Benchmark", Logging::Debug,
                        ecsGoal);
  Logging::LogFormatted("{}", "", Logging::Info,
                        typeid(world.ComponentTuple).name());
  // world.AddHook(&CreationDeletion, ECS::HookTo::Both);
  CORRADE_BENCHMARK(1) {
    for (uint64_t x = 0; x < ecsGoal; x++) {
      ECS::Entity entity = world.CreateEntity();
      world.AddComponent<Components::Transform>(entity);
      world.AddComponent<Status>(entity);
      // Random is slower
      if (x % 100 == 0) [[unlikely]] {
        world.SetEntityEnable(entity, false);
      }
    }
  }

  world.AddSystem(&moveWithRandom);
  world.AddSystem(&rotate, ECS::SystemPriority::Pre);
  // world.AddSystem(&reportPos, ECS::SystemPriority::Final);
}

void Tests::ECS_Benchmark_60Steps() {
  CORRADE_BENCHMARK(multiStepBatchCount) {
    uint16_t t = 61;
    while (t-- != 0) {
      world.Step();
    }
  }
}

void Tests::ECS_Benchmark_Step() {
  CORRADE_BENCHMARK(stepBatchCount) { world.Step(); }
}
