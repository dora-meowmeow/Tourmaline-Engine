/*
 * SPDX-FileCopyrightText: Dora "cat" <cat@thenight.club>
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */
#include "Systems/ECS.hpp"
#include "Systems/ECS/BuiltinComponents.hpp"
#include "Systems/ECS/Prefab.hpp"
#include "Systems/Logging.hpp"
#include "Systems/Random.hpp"

#include "Corrade/TestSuite/Tester.h"
#include "ECS_Common.hpp"
#include "Tests.hpp"

using namespace Tourmaline;
using namespace Systems;

struct Speed : public ECS::Component<Speed> {
  // This is for sake of an example. In actual games use
  // Magnum's Vector2 or Vector3.
  float velocityX = 0.0f, velocityY = 0.0f;
};
struct isEnemy : public ECS::Component<isEnemy> {};

ECS::Prefab<Components::Transform, isEnemy> enemyPrefab{};

ECS::World testWorld;
ECS::Entity testEntityX, testEntityY, testEntityZ;
void Tests::ECS_WorldCreate() {
  // Make sure all the types we expect are here
  Logging::LogFormatted("Tuple type: {}", "Tests/ECS", Logging::Info,
                        typeid(testWorld.ComponentTuple).name());
  constexpr bool hasSpeed =
      has_type<std::optional<Speed>, decltype(testWorld.ComponentTuple)>::value;
  constexpr bool hasEnemy = has_type<std::optional<isEnemy>,
                                     decltype(testWorld.ComponentTuple)>::value;
  constexpr bool hasInherited =
      has_type<std::optional<isAlive>,
               decltype(testWorld.ComponentTuple)>::value;

  CORRADE_FAIL_IF(!hasSpeed, "Component Speed is missing!");
  CORRADE_FAIL_IF(!hasEnemy, "Component Speed is missing!");
  CORRADE_FAIL_IF(!hasInherited, "Component isAlive is missing! This type "
                                 "should've been \"Inherited\" from a header.");
}

void Tests::ECS_EntityCreate() {
  try {
    testEntityX = testWorld.CreateEntity();
  } catch (...) {
    CORRADE_FAIL_IF(true, "Entity creation threw an error!");
  }

  Logging::Log("Following warning log from CreateEntity is expected!",
               "Tests/ECS");

  testEntityY =
      testWorld.CreateEntity(true, {"6B62E1F98D234BE92E6D93A3C7B0FDCA"});
  testEntityZ =
      testWorld.CreateEntity(true, {"6B62E1F98D234BE92E6D93A3C7B0FDCA"});
  CORRADE_FAIL_IF(testEntityX == testEntityY,
                  "Two entities have the same UUID!");
  CORRADE_FAIL_IF(testEntityY == testEntityZ,
                  "Two entities have the same UUID!");
}

void Tests::ECS_EntityExists() {
  ECS::Entity fakeEntity = Random::GenerateUUID();
  CORRADE_COMPARE(testWorld.EntityExists(fakeEntity), false);
  CORRADE_COMPARE(testWorld.EntityExists(testEntityX), true);
  CORRADE_COMPARE(testWorld.EntityExists(testEntityY), true);
  CORRADE_COMPARE(testWorld.EntityExists(testEntityZ), true);
}

void Tests::ECS_EntityLabel() {
  testWorld.SetEntityLabel(testEntityX, "Enemy");
  testWorld.SetEntityLabel(testEntityY, "Player");
  CORRADE_COMPARE(testWorld.GetEntityLabel(testEntityX), "Enemy");
  CORRADE_COMPARE(testWorld.GetEntityLabel(testEntityY), "Player");
  CORRADE_COMPARE(testWorld.GetEntityLabel(testEntityZ), "unknown");
}

void Tests::ECS_ComponentCreate() {
  testWorld.AddComponent<Components::Transform>(testEntityY);
  testWorld.AddComponent<isAlive>(testEntityY);
  testWorld.AddComponent<Speed>(testEntityY);
  CORRADE_VERIFY(true);
}

void Tests::ECS_ComponentHas() {
  CORRADE_COMPARE(testWorld.HasComponent<Components::EntityId>(testEntityY),
                  true);
  CORRADE_COMPARE(testWorld.HasComponent<Components::Transform>(testEntityY),
                  true);
  CORRADE_COMPARE(testWorld.HasComponent<isAlive>(testEntityY), true);
  CORRADE_COMPARE(testWorld.HasComponent<Speed>(testEntityY), true);
  CORRADE_COMPARE(testWorld.HasComponent<isEnemy>(testEntityY), false);
}

void Tests::ECS_EntityDestroy() {
  // Empty destroy
  testWorld.DestroyEntity(testWorld.CreateEntity());

  testWorld.DestroyEntity(testEntityX);
  testWorld.DestroyEntity(testEntityZ);

  CORRADE_COMPARE(testWorld.EntityExists(testEntityX), false);
  CORRADE_COMPARE(testWorld.EntityExists(testEntityY), true);
  CORRADE_COMPARE(testWorld.EntityExists(testEntityZ), false);
}

void Tests::ECS_EntityPrefabCreate() {
  auto &transform = enemyPrefab.GetComponent<Components::Transform>();

  transform.Matrix.setTranslation({2.0f, 1.0f, -2.0f});
  testEntityX = testWorld.CreateFromPrefab(enemyPrefab);

  transform.Matrix.setTranslation({0.0f, 5.0f, 0.0f});
  testEntityZ = testWorld.CreateFromPrefab(enemyPrefab);

  CORRADE_COMPARE(testWorld.EntityExists(testEntityX), true);
  CORRADE_COMPARE(testWorld.EntityExists(testEntityZ), true);

  // Check
  CORRADE_COMPARE(testWorld.HasComponent<Components::Transform>(testEntityX),
                  true);
  CORRADE_COMPARE(testWorld.HasComponent<isEnemy>(testEntityX), true);

  CORRADE_COMPARE(testWorld.HasComponent<Speed>(testEntityX), false);
  CORRADE_COMPARE(testWorld.HasComponent<isAlive>(testEntityX), false);

  // Other one too just in case
  CORRADE_COMPARE(testWorld.HasComponent<Components::Transform>(testEntityZ),
                  true);
  CORRADE_COMPARE(testWorld.HasComponent<isEnemy>(testEntityZ), true);

  CORRADE_COMPARE(testWorld.HasComponent<Speed>(testEntityZ), false);
  CORRADE_COMPARE(testWorld.HasComponent<isAlive>(testEntityZ), false);
}

void Tests::ECS_ComponentGet() {
  Speed &speed = testWorld.GetComponent<Speed>(testEntityY);
  speed.velocityX += 5;
  speed.velocityY += 1;

  Speed &speedRefetch = testWorld.GetComponent<Speed>(testEntityY);
  CORRADE_COMPARE(speed.velocityX == speedRefetch.velocityX &&
                      speed.velocityY == speedRefetch.velocityY,
                  true);
  try {
    Logging::Log("Following error log from GetComponent is expected!",
                 "Tests/ECS");
    Speed &thrown = testWorld.GetComponent<Speed>(testEntityX);
    (void)thrown;
    // Should have thrown above
    CORRADE_FAIL_IF(true, "Get component with an entity that doesn't have the "
                          "component did not throw!");
  } catch (...) {
    // Should be here
    CORRADE_VERIFY(true);
  }

  // Did prefabs carry?
  auto translation = testWorld.GetComponent<Components::Transform>(testEntityX)
                         .Matrix.translation();
  Magnum::Math::Vector3<float> expected{2.0f, 1.0f, -2.0f};
  CORRADE_COMPARE(translation, expected);

  translation = testWorld.GetComponent<Components::Transform>(testEntityZ)
                    .Matrix.translation();
  expected = {0.0f, 5.0f, 0.0f};
  CORRADE_COMPARE(translation, expected);
}

void Tests::ECS_ComponentDestroy() {
  testWorld.RemoveComponent<isAlive>(testEntityY);
  CORRADE_COMPARE(testWorld.HasComponent<isAlive>(testEntityY), false);
}

// ========= Hooks =========
bool testHook_Creation = false, testHook_Destruction = false,
     testHook_BothCreation = false, testHook_BothDestruction = false;
ECS::Hook testHookC, testHookB, testHookD;

void TestHook_C(const Components::EntityId &, const Speed &) {
  testHook_Creation = true;
}

void TestHook_B(const Components::EntityId &, const Speed &) {
  if (testHook_BothCreation) {
    testHook_BothDestruction = true;
    return;
  }

  testHook_BothCreation = true;
}

void TestHook_D(const Components::EntityId &, const Speed &) {
  testHook_Destruction = true;
}

void Tests::ECS_HookCreate() {
  testHookC = testWorld.AddHook(&TestHook_C, ECS::HookTo::Creation);
  testHookB = testWorld.AddHook(&TestHook_B, ECS::HookTo::Both);
  testHookD = testWorld.AddHook(&TestHook_D, ECS::HookTo::Destruction);
  CORRADE_COMPARE(testWorld.GetHookEnable(testHookC), true);
  CORRADE_COMPARE(testWorld.GetHookEnable(testHookB), true);
  CORRADE_COMPARE(testWorld.GetHookEnable(testHookD), true);
}

void Tests::ECS_HookRun() {
  ECS::Entity entityT = testWorld.CreateEntity();
  testWorld.AddComponent<Speed>(entityT);

  CORRADE_COMPARE(testHook_Creation, true);
  CORRADE_COMPARE(testHook_BothCreation, true);

  testWorld.RemoveComponent<Speed>(entityT);
  CORRADE_COMPARE(testHook_Destruction, true);
  CORRADE_COMPARE(testHook_BothDestruction, true);

  // Enable/Disable
  testHook_Creation = false;
  testHook_Destruction = false;
  testHook_BothCreation = false;
  testHook_BothDestruction = false;
  testWorld.SetHookEnable(testHookB, false);
  CORRADE_COMPARE(testWorld.GetHookEnable(testHookB), false);

  testWorld.AddComponent<Speed>(entityT);
  CORRADE_COMPARE(testHook_Creation, true);
  CORRADE_COMPARE(testHook_BothCreation, false);

  testWorld.RemoveComponent<Speed>(entityT);
  CORRADE_COMPARE(testHook_Destruction, true);
  CORRADE_COMPARE(testHook_BothDestruction, false);

  testWorld.SetHookEnable(testHookB, true);
  // Entity destroy trigger
  testHook_Destruction = false;
  testHook_BothDestruction = false;
  testWorld.AddComponent<Speed>(entityT);

  testWorld.DestroyEntity(entityT);
  CORRADE_COMPARE(testHook_Destruction, true);
  CORRADE_COMPARE(testHook_BothDestruction, true);
}

void Tests::ECS_HookDestroy() {
  // I'm sure there is a more elegant way
  testHook_Creation = false;
  testHook_Destruction = false;
  testHook_BothCreation = false;
  testHook_BothDestruction = false;

  testWorld.RemoveHook(testHookC);
  ECS::Entity entityT = testWorld.CreateEntity();
  testWorld.AddComponent<Speed>(entityT);

  CORRADE_COMPARE(testHook_Creation, false);
  CORRADE_COMPARE(testHook_BothCreation, true);

  testWorld.RemoveHook(testHookB);
  testWorld.RemoveHook(testHookD);
  testWorld.DestroyEntity(entityT);

  CORRADE_COMPARE(testHook_Destruction, false);
  CORRADE_COMPARE(testHook_BothDestruction, false);
}

// ========= Systems =========
// Trying to fill every priority with random functions
void moveEnemies(Components::Transform &transform, isEnemy) {
  transform.Matrix.translate({2.0f, 0.0f, 0.0f});
}

void jumpEnemies(Components::Transform &transform, isEnemy) {
  transform.Matrix.translation().y() += 1.0f;
}

void movePlayer(Components::Transform &transform, Speed &speed, isAlive) {
  transform.Matrix.translate({speed.velocityX, speed.velocityY, 0.0f});
}

// No one should be able to call you
void moveImpossible(Components::Transform &transform, isAlive, isEnemy) {
  transform.Matrix.translate({999.0f, 999.0f, 0.0f});
}

void addSpeed(Speed &speed) {
  speed.velocityX += 1.0f;
  speed.velocityY += 0.1f;
}

void clearSpeed(Speed &speed) {
  speed.velocityX = 0.0f;
  speed.velocityY = 0.0f;
}

ECS::System systemList[6];
void Tests::ECS_SystemCreate() {
  systemList[0] =
      testWorld.AddSystem(&moveImpossible, ECS::SystemPriority::Default);
  systemList[1] = testWorld.AddSystem(&moveEnemies, ECS::SystemPriority::Start);
  systemList[2] = testWorld.AddSystem(&addSpeed, ECS::SystemPriority::Pre);
  systemList[3] =
      testWorld.AddSystem(&movePlayer, ECS::SystemPriority::Default);
  systemList[4] = testWorld.AddSystem(&clearSpeed, ECS::SystemPriority::Post);
  systemList[5] = testWorld.AddSystem(&jumpEnemies, ECS::SystemPriority::Final);

  // TODO: I should probably add SystemExists
  for (uint32_t x = 1; x < 6; x++) {
    CORRADE_COMPARE(testWorld.GetSystemEnable(systemList[x]), true);
  }
}

void Tests::ECS_SystemPriority() {
  std::span<std::vector<ECS::System>> systems = testWorld.ListAllSystems();
  for (uint32_t x = 1; x < 6; x++) {
    // also yes .asString is not efficient and UUID does support operator==
    CORRADE_COMPARE(systems[x - 1].back().asString(), systemList[x].asString());
  }
}

void Tests::ECS_SystemInvoke() {
  Speed &playerSpeed = testWorld.GetComponent<Speed>(testEntityY);
  playerSpeed.velocityX = 0.0f;
  playerSpeed.velocityY = 0.0f;

  // addSpeed
  testWorld.InvokeSystem(systemList[2]);
  CORRADE_COMPARE(playerSpeed.velocityX, 1.0f);
  CORRADE_COMPARE(playerSpeed.velocityY, 0.1f);

  // addSpeed
  testWorld.InvokeSystem(systemList[2]);
  CORRADE_COMPARE(playerSpeed.velocityX, 2.0f);
  CORRADE_COMPARE(playerSpeed.velocityY, 0.2f);

  // clearSpeed
  testWorld.InvokeSystem(systemList[4]);
  CORRADE_COMPARE(playerSpeed.velocityX, 0.0f);
  CORRADE_COMPARE(playerSpeed.velocityY, 0.0f);
}

void Tests::ECS_WorldStep() {
  testWorld.AddComponent<isAlive>(testEntityY);
  auto &playerTranslation =
      testWorld.GetComponent<Components::Transform>(testEntityY)
          .Matrix.translation();
  Speed &playerSpeed = testWorld.GetComponent<Speed>(testEntityY);
  auto &enemyXTranslation =
      testWorld.GetComponent<Components::Transform>(testEntityX)
          .Matrix.translation();
  auto &enemyZTranslation =
      testWorld.GetComponent<Components::Transform>(testEntityZ)
          .Matrix.translation();
  // Resetting it from previous tests
  playerTranslation = {0.0f, 0.0f, 0.0f};
  enemyXTranslation = {0.0f, 0.0f, 0.0f};
  enemyZTranslation = {0.0f, 0.0f, 0.0f};

  testWorld.Step();
  CORRADE_COMPARE(playerSpeed.velocityX, 0.0f);
  CORRADE_COMPARE(playerSpeed.velocityY, 0.0f);

  CORRADE_COMPARE(playerTranslation.x(), 1.0f);
  CORRADE_COMPARE(playerTranslation.y(), 0.1f);

  CORRADE_COMPARE(enemyXTranslation.x(), 2.0f);
  CORRADE_COMPARE(enemyXTranslation.y(), 1.0f);
  CORRADE_COMPARE(enemyZTranslation.x(), 2.0f);
  CORRADE_COMPARE(enemyZTranslation.y(), 1.0f);

  testWorld.SetSystemEnable(systemList[5], false);
  testWorld.Step();
  CORRADE_COMPARE(playerSpeed.velocityX, 0.0f);
  CORRADE_COMPARE(playerSpeed.velocityY, 0.0f);

  CORRADE_COMPARE(playerTranslation.x(), 2.0f);
  CORRADE_COMPARE(playerTranslation.y(), 0.2f);

  CORRADE_COMPARE(enemyXTranslation.x(), 4.0f);
  CORRADE_COMPARE(enemyXTranslation.y(), 1.0f);
  CORRADE_COMPARE(enemyZTranslation.x(), 4.0f);
  CORRADE_COMPARE(enemyZTranslation.y(), 1.0f);
}

void Tests::ECS_SystemDestroy() {
  auto &playerTranslation =
      testWorld.GetComponent<Components::Transform>(testEntityY)
          .Matrix.translation();
  Speed &playerSpeed = testWorld.GetComponent<Speed>(testEntityY);
  auto &enemyXTranslation =
      testWorld.GetComponent<Components::Transform>(testEntityX)
          .Matrix.translation();
  auto &enemyZTranslation =
      testWorld.GetComponent<Components::Transform>(testEntityZ)
          .Matrix.translation();

  for (uint32_t x = 0; x < 5; x++) {
    testWorld.RemoveSystem(systemList[x]);
  }

  testWorld.Step();
  CORRADE_COMPARE(playerSpeed.velocityX, 0.0f);
  CORRADE_COMPARE(playerSpeed.velocityY, 0.0f);

  CORRADE_COMPARE(playerTranslation.x(), 2.0f);
  CORRADE_COMPARE(playerTranslation.y(), 0.2f);

  CORRADE_COMPARE(enemyXTranslation.x(), 4.0f);
  CORRADE_COMPARE(enemyXTranslation.y(), 1.0f);
  CORRADE_COMPARE(enemyZTranslation.x(), 4.0f);
  CORRADE_COMPARE(enemyZTranslation.y(), 1.0f);

  testWorld.SetSystemEnable(systemList[5], true);
  testWorld.Step();
  CORRADE_COMPARE(playerSpeed.velocityX, 0.0f);
  CORRADE_COMPARE(playerSpeed.velocityY, 0.0f);

  CORRADE_COMPARE(playerTranslation.x(), 2.0f);
  CORRADE_COMPARE(playerTranslation.y(), 0.2f);

  CORRADE_COMPARE(enemyXTranslation.x(), 4.0f);
  CORRADE_COMPARE(enemyXTranslation.y(), 2.0f);
  CORRADE_COMPARE(enemyZTranslation.x(), 4.0f);
  CORRADE_COMPARE(enemyZTranslation.y(), 2.0f);
}
