/*
 * SPDX-FileCopyrightText: Dora "cat" <cat@thenight.club>
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */

#ifndef GUARD_TOURMALINE_ECS_H
#define GUARD_TOURMALINE_ECS_H
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <tuple>
#include <type_traits>
#include <typeindex>
#include <typeinfo>
#include <utility>
#include <vector>

#include "../Concepts.hpp"
#include "../Containers/ChunkList.hpp"
#include "../Containers/Hashmap.hpp"
#include "../Containers/TypeList.hpp"
#include "../Types/UUID.hpp"
#include "../Types/UnspecifiedType.hpp"
#include "ECS/BuiltinComponents.hpp"
#include "ECS/Prefab.hpp"
#include "Logging.hpp"
#include "Random.hpp"

#include "Corrade/Containers/Containers.h"
#include "Corrade/Containers/Function.h"
#include "Corrade/Containers/StaticArray.h"
#include "Corrade/Containers/String.h"
#include "Corrade/Containers/StringView.h"

/**
 * @file
 * @brief Built-in Entity Component System.
 */

namespace Tourmaline::Systems::ECS {
/// @brief Alias for Tourmaline::Type::UUID. Entity UUIDs, Hook UUIDs, and
/// System UUIDs are stored seperately.
using Entity = Tourmaline::Type::UUID;
/// @brief Alias for Tourmaline::Type::UUID. Entity UUIDs, Hook UUIDs, and
/// System UUIDs are stored seperately.
using System = Tourmaline::Type::UUID;
/// @brief Alias for Tourmaline::Type::UUID. Entity UUIDs, Hook UUIDs, and
/// System UUIDs are stored seperately.
using Hook = Tourmaline::Type::UUID;

/// @brief The priority with which a system will run. Start will run first and
/// Final will run last. The default is Default.
enum class SystemPriority {
  Start = 0,
  Pre = 1,
  Default = 2,
  Post = 3,
  Final = 4
};

/**
 * @brief Represents the moment when the hook will be triggered.
 *
 * A value set to "Creation" will trigger when a component is added to an
 * entity. "Destruction" for when the component is removed from an entity.
 * "Both" will trigger in both cases.
 */
enum HookTo : uint8_t { Creation = 1, Destruction = 2, Both = 3 };

/**
 * @brief The fundamental class that owns the entire ECS system.
 *
 * @tparam ComponentList Almost never you would need to change this from its
 * default. However if you are using multiple different ECS' this might come in
 * handy.
 *
 * ECS system uses Tourmaline::Containers::TypeList with ID 10000 to store every
 * component class. If you use TypeLists you may want to not use this ID.
 */
template <typename ComponentList = Containers::TypeList<10'000>>
  requires Containers::isTypeList<ComponentList>
class World {
public:
  /**
   * @brief Creates a new world to hold all ECS information.
   */
  World() {};

  // ====== World controls ======
  /**
   * @brief Runs each system for one time. Could be interpreted as a
   * "World Tick".
   */
  void Step() {
    for (uint8_t priority = static_cast<int8_t>(SystemPriority::Start);
         priority <= static_cast<int8_t>(SystemPriority::Final); priority++) {
      for (const System &system : systemList[priority]) {
        InvokeSystem(system, false);
      }
    }
  }

  // ========  Entities  ========
  /**
   * @brief Creates an empty entity with
   * Tourmaline::Systems::Components::EntityId component.
   *
   * @param isEnabled Whether or not the entity should be enabled on creation.
   * @param presetUUID Useful if you need an entity to have a specific UUID.
   *
   * @return The created entity's UUID.
   */
  Entity CreateEntity(bool isEnabled = true,
                      Type::UUID presetUUID = Type::UUID::Empty) {
    bool isUnspecified = presetUUID == Type::UUID::Empty;
    Type::UUID newEntity = isUnspecified ? Random::GenerateUUID() : presetUUID;

    // In case someone is astronomically unlucky
    bool warned = false;
    while (EntityExists(newEntity)) {
      if (!isUnspecified && !warned) {
        Logging::LogFormatted(
            "Specified UUID {} already exists, generating a new UUID...",
            "ECS/CreateEntity", Logging::Warning, newEntity.asString());
        warned = true;
      }

      newEntity = Random::GenerateUUID();
    }

    auto record = entityList.Insert({});
    entityListRecords.Insert(newEntity, record);
    AddComponent<Components::EntityId>(newEntity, isEnabled, newEntity);

    if (!isEnabled) {
      SetEntityEnable(newEntity, isEnabled);
    }

    return newEntity;
  }

  /**
   * @brief Creates an entity with
   * a Tourmaline::Systems::Components::EntityId component, as well as the
   * components in a given Tourmaline::Systems::ECS::Prefab, with specific
   * values set per component.
   *
   * @tparam Components This field should be automatically filled by the
   * prefab itself.
   *
   * @param prefab The Prefab to use for the creation of the entity.
   * @param isEnabled Whether or not the entity should be enabled on creation.
   * @param presetUUID Useful if you need an entity to have a specific UUID.
   *
   * @return The created entity's UUID.
   */
  template <isAComponent... Components>
  Entity CreateFromPrefab(const Prefab<Components...> &prefab,
                          bool isEnabled = true,
                          Type::UUID presetUUID = Type::UUID::Empty) {
    Entity entity = CreateEntity(isEnabled, presetUUID);

    [&]<std::size_t... index>(std::index_sequence<index...>) {
      (AddComponent<Components>(entity, true,
                                prefab.template GetComponent<Components>()),
       ...);
    }(std::make_index_sequence<sizeof...(Components)>{});

    return entity;
  }

  /**
   * @brief Checks if an entity UUID is valid (the entity exists).
   *
   * @param entity Entity UUID to check.
   *
   * @return True if the entity exists, false otherwise.
   */
  [[nodiscard("Pointless call of EntityExists")]]
  bool EntityExists(const Entity &entity) noexcept {
    return entityListRecords.Has(entity);
  }

  /**
   * @brief Destroys an entity (if it exists) and every component owned.
   *
   * @param entity Entity UUID of the entity to attempt to destroy.
   *
   * @return True if the entity existed and was successfully destroyed,
   * false otherwise.
   */
  bool DestroyEntity(Entity entity) {
    if (!EntityExists(entity)) {
      return false;
    }

    const Containers::ChunkListRecord &record = entityListRecords.Get(entity);

    // Should trigger hooks automatically
    // Added & to make it run at runtime
    [&]<std::size_t... index>(std::index_sequence<index...>) {
      (RemoveComponent<
           std::tuple_element_t<index, decltype(ComponentList::GetTuple())>>(
           entity),
       ...);
    }(std::make_index_sequence<ComponentList::GetCount() - 1>{});

    // Had to be done last. Since without this no other hook would fire
    removeComponent<Components::EntityId>(entity);

    // A very rare situation might happen to make this not trigger
    if (entityList.Remove(record)) [[likely]] {
      entityListRecords.Remove(entity);
      return true;
    }

    // A very awkward situation to be in
    return false;
  }

  /**
   * @brief Enables/disables an entity for use by a system.
   *
   * @param entity Entity UUID of the entity to enable/disable.
   * @param beEnabled True to enable, false to disable.
   */
  void SetEntityEnable(const Entity &entity, bool beEnabled = true) noexcept {
    auto record = entityListRecords.Get(entity);
    std::get<std::optional<Components::EntityId>>(entityList.Get(record))
        .value()
        .isEnabled = beEnabled;
  }

  /**
   * @brief Fetches whether an entity is enabled or disabled.
   *
   * @param entity Entity UUID of the entity to check.
   *
   * @return True if enabled, false if disabled.
   */
  [[nodiscard("Pointless call of GetEntityEnable")]]
  bool GetEntityEnable(const Entity &entity) noexcept {
    auto record = entityListRecords.Get(entity);
    return std::get<std::optional<Components::EntityId>>(entityList.Get(record))
        .value()
        .isEnabled;
  }

  /**
   * @brief Sets a label/name on an entity.
   *
   * @param entity Entity UUID of the entity to be labeled.
   * @param label The label/name to be set.
   *
   */
  void SetEntityLabel(const Entity &entity, Corrade::Containers::String label) {
    if (entityLabelList.Has(entity)) {
      entityLabelList.Get(entity) = label;
      return;
    }
    entityLabelList.Insert(entity, label);
  }

  /**
   * @brief Fetches entity's label/name, if available (i.e. present).
   *
   * @param entity Entity UUID of the entity from which to fetch the label.
   *
   * @return If labeled, returns the labeled name. Otherwise, returns the string
   * "unknown".
   */
  [[nodiscard("Pointless call of GetEntityLabel")]]
  Corrade::Containers::StringView
  GetEntityLabel(const Entity &entity) noexcept {
    if (entityLabelList.Has(entity)) {
      return entityLabelList.Get(entity);
    }

    static Corrade::Containers::String unknown = "unknown";
    return unknown;
  }

  // ======== Systems ========
  /**
   * @brief Overload of AddSystem for convenience.
   *
   * This is an overload for the sake of convenience, for when specifying
   * a class instance. It doesn't do anything differently except
   * take a different order of arguments.
   *
   * @htmlinclude SystemTypeRequirements.html
   */
  template <typename SystemFunction, typename Instance>
  System AddSystem(SystemFunction &&system, Instance *instance,
                   SystemPriority priority = SystemPriority::Default,
                   bool enabled = true) {
    return AddSystem(std::forward<SystemFunction>(system), priority, enabled,
                     instance);
  }

  /**
   * @brief Adds any function, provided it follows the rules specified below, as
   * a system.
   *
   * @tparam SystemFunction A function (could be a member function of a class)
   * which follows the rules specified below.
   * @tparam Instance If the function is a member function of a class, set this
   * as the class type. Otherwise leave it as is.
   *
   * @param system The function to add as a system.
   * @param priority Refer to Tourmaline::System::ECS::SystemPriority.
   * @param enabled Whether the system should be enabled from creation.
   * @param instance A pointer to a class instance. Required for member
   * functions of a class that AREN'T static (as context to run the function
   * in).
   *
   * @return The System UUID of the created system.
   * @htmlinclude SystemTypeRequirements.html
   */
  template <typename SystemFunction, typename Instance = Type::UnspecifiedType>
  System AddSystem(SystemFunction &&system,
                   SystemPriority priority = SystemPriority::Default,
                   bool enabled = true, Instance *instance = nullptr) {
    using Traits = Concepts::FunctionTraits<SystemFunction>;
    using returnType = Traits::returnType;
    using arguments = Traits::arguments;
    constexpr bool requiresInstance =
        std::is_member_function_pointer_v<SystemFunction>;

    // This is no longer hell :D
    static_assert(std::is_void_v<returnType>, "Return type must be void!");
    if constexpr (requiresInstance) {
      static_assert(std::is_class_v<Instance>,
                    "Non-static pointer-to-member functions must supply which "
                    "instance to run the function on!");
    }

    System newSystem = Random::GenerateUUID();
    systemFunction internalFunction =
        [system, instance, requiresInstance](decltype(ComponentTuple) &args) {
          [&]<std::size_t... index>(std::index_sequence<index...>) {
            // Making sure that everything is infact a component
            static_assert((isAComponent<std::remove_cvref_t<
                               typename Traits::template argument<index>>> &&
                           ...),
                          "Every argument must be derived from ECS::Component");

            // Has all the values to run?
            if (((std::get<std::optional<std::remove_cvref_t<
                      typename Traits::template argument<index>>>>(args)
                      .has_value()) &&
                 ...)) {
              // Is Everything Enabled?
              if (((std::get<std::optional<std::remove_cvref_t<
                        typename Traits::template argument<index>>>>(args)
                        .value()
                        .isEnabled) &&
                   ...)) [[likely]] {
                // Pointer to Member functions
                if constexpr (requiresInstance) {
                  (instance->*system)(
                      (std::get<std::optional<std::remove_cvref_t<
                           typename Traits::template argument<index>>>>(args)
                           .value())...);
                } else {
                  system((std::get<std::optional<std::remove_cvref_t<
                              typename Traits::template argument<index>>>>(args)
                              .value())...);
                }
              }
            }
          }(std::make_integer_sequence<std::size_t, Traits::argumentCount>{});
        };

    // Registering the system
    systemRegistry.Insert(newSystem, {std::move(internalFunction),
                                      typeid(arguments), priority, enabled});
    systemList[static_cast<int32_t>(priority)].push_back(newSystem);
    return newSystem;
  }

  /**
   * @brief Gives a list of all systems added.
   *
   * @return A view of a list of vectors. There are in total 5 entries,
   * one per system priority level.
   * The first vector consists of the highest priority level systems,
   * and the remaining 4 vectors are ordered in decreasing priority level.
   *
   * @note Refer to Tourmaline::System::ECS::SystemPriority for
   * more information.
   */
  [[nodiscard("Pointless call of ListAllSystems")]]
  std::span<std::vector<System>> ListAllSystems() {
    return systemList;
  }

  /**
   * @brief Checks if a system is enabled/disabled.
   *
   * @param system System UUID of the system to check.
   *
   * @return True if enabled, false otherwise.
   */
  [[nodiscard("Pointless call of GetSystemEnable")]]
  bool GetSystemEnable(const System &system) noexcept {
    return systemRegistry.Has(system) && systemRegistry.Get(system).isEnabled;
  }

  /**
   * @brief Enables/disables a system.
   *
   * @param system System UUID of the system to enable/disable.
   * @param beEnabled True to enable, false to disable.
   */
  void SetSystemEnable(const System &system, bool beEnabled = true) {
    if (!systemRegistry.Has(system)) [[unlikely]] {
      Logging::LogFormatted(
          "System {} does not exist therefore it cannot be set!",
          "ECS/SetSystemEnable", Logging::Warning, system.asString());
      return;
    }

    systemRegistry.Get(system).isEnabled = beEnabled;
  }

  /**
   * @brief Force run a system at any point of the execution.
   *
   * @param system System UUID of the system to force run.
   * @param ignoreEnabled if set to true, this function
   * won't care whether the system is enabled or not. Otherwise it will
   * follow the enable/disable rule of the system.
   */
  void InvokeSystem(const System &system, bool ignoreEnabled = true) {
    // Same reason as before for why this has to be here
    systemStorage &storage = systemRegistry.Get(system);
    if (storage.isEnabled || ignoreEnabled) {
      for (auto &entry : entityList) {
        // This check COULD be done in function itself
        const std::optional<Components::EntityId> &entityId =
            std::get<std::optional<Components::EntityId>>(entry);
        if (entityId.value().isEnabled) {
          storage.function(entry);
        }
      }
    }
  }

  /**
   * @brief Removes a system (if it exists).
   *
   * @param system System UUID of the system to attempt to remove.
   *
   * @return True if the system existed and was successfully destroyed,
   * false otherwise.
   */
  bool RemoveSystem(const System &system) {
    if (systemRegistry.Has(system)) [[unlikely]] {
      int32_t priority =
          static_cast<int32_t>(systemRegistry.Get(system).priority);
      systemList[priority].erase(std::find(systemList[priority].begin(),
                                           systemList[priority].end(), system));
      systemRegistry.Remove(system);
      return true;
    }

    Logging::LogFormatted("Tried to remove a non-existent system with ID {}",
                          "ECS/DestroySystem", Logging::Warning,
                          system.asString());
    return false;
  }

  // ======== Components ========
  /**
   * @brief Adds a component to an entity.
   *
   * @tparam Component Any type that publicly inherits
   * Tourmaline::Systems::ECS::Component.
   * @tparam ComponentArgs Types of the arguments to be used for the
   * construction of the component.
   *
   * @param entity Entity UUID of the entity to which the component will be
   * added.
   * @param isEnabled True if the entity should be active on creation,
   * false otherwise.
   * @param args Arguments to construct the component.
   */
  template <isAComponent Component, typename... ComponentArgs>
  Component &AddComponent(const Entity &entity, bool isEnabled = true,
                          ComponentArgs &&...args) {
    using cleanComponent = std::remove_cvref_t<Component>;
    const Containers::ChunkListRecord &record = entityListRecords.Get(entity);

    std::optional<cleanComponent> &rawComponent =
        std::get<std::optional<cleanComponent>>(entityList.Get(record));
    if (rawComponent.has_value()) {
      Logging::LogFormatted(
          "Entity {} already has component {}! You cannot add a component an "
          "entity already owns! Throwing...",
          "ECS/AddComponent", Logging::Error, entity.asString(),
          typeid(cleanComponent).name());
    }

    // I have been balancing between these three
    // and just got sick of it. Decided to deal with
    // every possible case... hopefully :crossing_fingers:
    using argsTuple = std::tuple<ComponentArgs...>;
    if constexpr (std::tuple_size_v<argsTuple> > 0) {
      using firstArg = std::remove_cvref_t<std::tuple_element_t<0, argsTuple>>;
      if constexpr (std::same_as<cleanComponent, firstArg>) {
        // Full constructor case
        rawComponent.emplace(std::forward<ComponentArgs>(args)...);
      } else {
        // Argument only case
        rawComponent.emplace(cleanComponent{
            {{}, isEnabled}, std::forward<ComponentArgs>(args)...});
      }
    } else {
      // No arguments/Default construction
      rawComponent.emplace(cleanComponent{{{}, isEnabled}});
    }

    triggerHooks<Component>(entity, HookTo::Creation);

    return rawComponent.value();
  }

  /**
   * @brief Fetches a specified component of an entity, if available (i.e.
   * present).
   *
   * @tparam Component Any type that publicly inherits
   * Tourmaline::Systems::ECS::Component.
   *
   * @param entity Entity UUID of the entity from which to fetch the component.
   *
   * @return A reference to the requested component.
   *
   * @warning If the requested component is not available, the program will
   * crash! Unless you are absolutely sure, please use
   * Tourmaline::Systems::ECS::World::HasComponent to check
   * if the component exists.
   */
  template <isAComponent Component>
  [[nodiscard("Pointless call of GetComponent")]]
  Component &GetComponent(const Entity &entity) {
    using cleanComponent = std::remove_cvref_t<Component>;
    const Containers::ChunkListRecord &record = entityListRecords.Get(entity);

    std::optional<cleanComponent> &rawComponent =
        std::get<std::optional<cleanComponent>>(entityList.Get(record));
    if (!rawComponent.has_value()) {
      Logging::LogFormatted("Entity {} does not have component {}!",
                            "ECS/GetComponent", Logging::Error,
                            entity.asString(), typeid(Component).name());
    }

    return rawComponent.value();
  }

  /**
   * @brief Checks if an entity has a component.
   *
   * @tparam Component Any type that publicly inherits
   * Tourmaline::Systems::ECS::Component.
   *
   * @param entity Entity UUID of the entity in which to check for the
   * component.
   *
   * @return True if the component is present, false otherwise.
   */
  template <isAComponent Component>
  [[nodiscard("Pointless call of HasComponent")]]
  bool HasComponent(const Entity &entity) {
    if (!EntityExists(entity)) {
      return false;
    }

    using cleanComponent = std::remove_cvref_t<Component>;
    const Containers::ChunkListRecord &record = entityListRecords.Get(entity);

    std::optional<cleanComponent> &rawComponent =
        std::get<std::optional<cleanComponent>>(entityList.Get(record));
    return rawComponent.has_value();
  }

  /**
   * @brief Removes a component from an entity.
   *
   * @tparam Component Any type that publicly inherits
   * Tourmaline::Systems::ECS::Component.
   *
   * @param entity Entity UUID of the entity from which to remove the component.
   *
   * @return True if the component was present and successfully removed, false
   * otherwise.
   *
   * @warning You cannot delete Tourmaline::Systems::Components::EntityId.
   */
  template <isAComponent Component> bool RemoveComponent(const Entity &entity) {
    if constexpr (std::is_same_v<std::remove_cvref_t<Component>,
                                 Components::EntityId>) {
      return false;
    }

    return removeComponent<Component>(entity);
  }

  // ======== Hooks ========
  /**
   * @brief Adds a function that hooks into the component addition/removal
   * system.
   *
   * @tparam HookFunction A function (could be a member function of a class)
   * which follows the rules specified below.
   * @tparam Instance If the function is a member function of a class, set this
   * as the class type. Otherwise leave it as is.
   *
   *
   * @param hook The function to add as a hook.
   * @param hookPosition Refer to Tourmaline::System::ECS::HookTo.
   * @param isEnabled Whether the hook should be enabled from creation.
   * @param instance A pointer to a class instance. Required for member
   * functions of a class that AREN'T static (as context to run the function
   * in).
   *
   * @return The Hook UUID of the created hook.
   * @htmlinclude HookTypeRequirements.html
   */
  template <typename HookFunction, typename Instance = Type::UnspecifiedType>
  Hook AddHook(HookFunction &&hook, HookTo hookPosition, bool isEnabled = true,
               Instance *instance = nullptr) {
    using Traits = Concepts::FunctionTraits<HookFunction>;
    using returnType = Traits::returnType;
    using firstArgument =
        std::remove_cvref_t<typename Traits::template argument<0>>;
    using hookedComponent =
        std::remove_cvref_t<typename Traits::template argument<1>>;
    constexpr bool requiresInstance =
        std::is_member_function_pointer_v<HookFunction>;

    static_assert(std::is_void_v<returnType>, "Return type must be void!");
    if constexpr (requiresInstance) {
      static_assert(std::is_class_v<Instance>,
                    "Non-static pointer-to-member functions must supply which "
                    "instance to run the function on!");
    }

    static_assert(Traits::argumentCount == 2,
                  "A Hook is required to have exactly 2 arguments. First "
                  "argument being EntityId and second being the component "
                  "that is being hooked onto!");
    static_assert(std::is_same_v<firstArgument, Components::EntityId>,
                  "First Argument must be EntityId");
    static_assert(isAComponent<hookedComponent>,
                  "Second argument must be derived from "
                  "ECS::Component");

    Hook newHook = Random::GenerateUUID();
    hookFunction internalFunction = [hook, instance, requiresInstance,
                                     newHook](decltype(ComponentTuple) &args) {
      std::optional<Components::EntityId> &firstArgument =
          std::get<std::optional<Components::EntityId>>(args);
      std::optional<hookedComponent> &secondArgument =
          std::get<std::optional<hookedComponent>>(args);
      // I mean these SHOULD have values but just in case checking
      if (firstArgument.has_value() && secondArgument.has_value()) {
        // Pointer to Member functions
        if constexpr (requiresInstance) {
          (instance->*hook)(firstArgument.value(), secondArgument.value());
        } else {
          hook(firstArgument.value(), secondArgument.value());
        }
        return;
      }

      // This being a silent fail has fucked with me before
      Logging::LogFormatted("Hook with ID {} (Component {}) could not fire!",
                            "ECS/Hook", Logging::Warning, newHook.asString(),
                            typeid(hookedComponent).name());
    };

    std::type_index type = typeid(hookedComponent);
    hookRegistry.Insert(newHook, {newHook, std::move(internalFunction),
                                  hookPosition, type, isEnabled});
    if (componentHookMap.Has(type)) {
      componentHookMap.Get(type).push_back(newHook);
      return newHook;
    }

    componentHookMap.Insert(type, {newHook});
    return newHook;
  }

  /**
   * @brief Checks if a hook is enabled/disabled.
   *
   * @param hook Hook UUID of the hook to check.
   *
   * @return True if enabled, false otherwise.
   */
  [[nodiscard("Pointless call of GetHookEnable")]]
  bool GetHookEnable(const Hook &hook) noexcept {
    return hookRegistry.Has(hook) && hookRegistry.Get(hook).isEnabled;
  }

  /**
   * @brief Enables/disables a hook.
   *
   * @param hook Hook UUID of the system to enable/disable.
   * @param beEnabled True to enable, false to disable.
   */
  void SetHookEnable(const Hook &hook, bool beEnabled = true) {
    if (!hookRegistry.Has(hook)) [[unlikely]] {
      Logging::LogFormatted(
          "Hook {} does not exist therefore it cannot be set!",
          "ECS/SetHookEnable", Logging::Warning, hook.asString());
      return;
    }

    hookRegistry.Get(hook).isEnabled = beEnabled;
  }

  /**
   * @brief Removes a Hook (if it exists).
   *
   * @param hook Hook UUID of the hook to attempt to remove.
   *
   * @return True if the hook existed and was successfully destroyed,
   * false otherwise.
   */
  bool RemoveHook(const Hook &hook) {
    if (!hookRegistry.Has(hook)) [[unlikely]] {
      Logging::LogFormatted(
          "Hook {} does not exist therefore it cannot be removed!",
          "ECS/RemoveHook", Logging::Warning, hook.asString());
      return false;
    }

    hookStorage &storage = hookRegistry.Get(hook);

    std::vector<Hook> &hooks = componentHookMap.Get(storage.hookedComponent);
    hooks.erase(std::find(hooks.begin(), hooks.end(), storage.ID));
    hookRegistry.Remove(hook);
    return true;
  }

  /// @warning Copying is not allowed, since the ECS world is meant to be
  /// a session with its own private session-sensitive variables.
  World(const World &) = delete;

  /// @warning Copying is not allowed, since the ECS world is meant to be
  /// a session with its own private session-sensitive variables.
  World &operator=(const World &) = delete;

private:
  // Useful in insertions
  template <isAComponent ComponentType>
  void triggerHooks(const Entity &entity, HookTo position) {
    static std::type_index type = typeid(ComponentType);

    if (!componentHookMap.Has(type)) {
      return;
    }

    const auto &record = entityListRecords.Get(entity);
    for (const Hook &hookId : componentHookMap.Get(type)) {
      hookStorage &hook = hookRegistry.Get(hookId);
      if (hook.isEnabled &&
          (hook.position == HookTo::Both || hook.position == position)) {
        hook.function(entityList.Get(record));
      }
    }
  }

  // Secret Remove with no checks :o
  template <isAComponent Component> bool removeComponent(const Entity &entity) {
    using cleanComponent = std::remove_cvref_t<Component>;
    const Containers::ChunkListRecord &record = entityListRecords.Get(entity);

    std::optional<cleanComponent> &rawComponent =
        std::get<std::optional<cleanComponent>>(entityList.Get(record));
    if (rawComponent.has_value()) {
      triggerHooks<cleanComponent>(entity, HookTo::Destruction);
      rawComponent.reset();
      return true;
    }
    return false;
  }

  // Entities and Components
  using componentId = std::type_index;

public:
  static inline auto ComponentTuple = ComponentList::GetOptionalTuple();

private:
  Containers::ChunkList<decltype(ComponentTuple)> entityList;
  Containers::Hashmap<Entity, Containers::ChunkListRecord> entityListRecords;
  Containers::Hashmap<Entity, Corrade::Containers::String> entityLabelList{};

  // Systems
  using systemFunction =
      Corrade::Containers::Function<void(decltype(ComponentTuple) &)>;

  struct systemStorage {
    systemFunction function;
    std::type_index arguments;
    SystemPriority priority;
    bool isEnabled = true;
  };

  Corrade::Containers::StaticArray<
      static_cast<int32_t>(SystemPriority::Final) + 1, std::vector<System>>
      systemList;
  Containers::Hashmap<System, systemStorage> systemRegistry{};

  // Hooks
  using hookFunction = systemFunction;
  struct hookStorage {
    Hook ID;
    hookFunction function;
    HookTo position;
    std::type_index hookedComponent;
    bool isEnabled = true;
  };
  Containers::Hashmap<Hook, hookStorage> hookRegistry;
  Containers::Hashmap<std::type_index, std::vector<Hook>> componentHookMap;
};
} // namespace Tourmaline::Systems::ECS
#endif
