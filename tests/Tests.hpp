/*
 * SPDX-FileCopyrightText: Dora "cat" <cat@thenight.club>
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */
#ifndef GUARD_TOURMALINE_TESTS_H
#define GUARD_TOURMALINE_TESTS_H

#include "Corrade/Containers/StringStlHash.h" // IWYU pragma: keep
#include "Corrade/TestSuite/Tester.h"

#include "Systems/Logging.hpp" // IWYU pragma: keep

#define CORRADE_VERIFY_TYPE(x, y) CORRADE_VERIFY(typeid(x) == typeid(y))

class Tests : public Corrade::TestSuite::Tester {
public:
  Tests() {
    // Random
    addTests({&Tests::Random_SetSeed});

    // ECS
    addTests({&Tests::ECS_WorldCreate, &Tests::ECS_EntityCreate,
              &Tests::ECS_EntityExists, &Tests::ECS_EntityLabel,
              &Tests::ECS_ComponentCreate, &Tests::ECS_ComponentHas,
              &Tests::ECS_EntityDestroy, &Tests::ECS_EntityPrefabCreate,
              &Tests::ECS_ComponentGet, &Tests::ECS_ComponentDestroy,
              &Tests::ECS_HookCreate, &Tests::ECS_HookRun,
              &Tests::ECS_HookDestroy, &Tests::ECS_SystemCreate,
              &Tests::ECS_SystemPriority, &Tests::ECS_SystemInvoke,
              &Tests::ECS_WorldStep, &Tests::ECS_SystemDestroy});

    // Logging
    addTests({&Tests::Logging_FormattedLogs, &Tests::Logging_ConsoleAndFileSync,
              &Tests::Logging_FileSwitching, &Tests::Logging_ErrorAndCritical});

    // Serialization
    addTests({&Tests::Serialization_CanSerialize,
              &Tests::Serialization_CanDeserialize});

    // BitArray
    addTests({&Tests::BitArray_SetBits, &Tests::BitArray_FlipBits,
              &Tests::BitArray_FindFirst, &Tests::BitArray_SetAll});

    // Hashlist
    addTests({&Tests::Hashlist_Insert, &Tests::Hashlist_Has,
              &Tests::Hashlist_Remove, &Tests::Hashlist_ListAndExtract,
              &Tests::Hashlist_Clear});

    // ChunkList
    addTests({&Tests::ChunkList_Insert, &Tests::ChunkList_Get,
              &Tests::ChunkList_Remove, &Tests::ChunkList_Iterator,
              &Tests::ChunkList_Clear});

    // Matrix
    addTests({&Tests::Matrix_Create, &Tests::Matrix_GetValues,
              &Tests::Matrix_RotateQuaternion, &Tests::Matrix_RotateEuler,
              &Tests::Matrix_Translate, &Tests::Matrix_Scale});

// Benchmarks
#ifdef TOURMALINE_WITH_BENCHMARKS
    // Random
    addBenchmarks({&Tests::Random_Benchmark_GeneratingIntegers},
                  randomBatchCount);

    // ECS
    addBenchmarks({&Tests::ECS_Benchmark_GoalCreate}, 1);
    addBenchmarks({&Tests::ECS_Benchmark_Step}, stepBatchCount);
    addBenchmarks({&Tests::ECS_Benchmark_60Steps}, multiStepBatchCount);
    addBenchmarks({&Tests::ChunkList_Benchmark_IteratorNoGaps,
                   &Tests::ChunkList_Benchmark_NonIteratorNoGaps},
                  chunklistBatchCount);

    // ChunkList
    addTests({&Tests::ChunkList_Benchmark_HelperMakeGaps});
    addBenchmarks({&Tests::ChunkList_Benchmark_IteratorWithGaps,
                   &Tests::ChunkList_Benchmark_NonIteratorWithGaps},
                  chunklistBatchCount);
#endif
  }

  // Tourmaline::Systems::Random
  static constexpr uint32_t randomBatchCount = 10;
  void Random_SetSeed();
  void Random_Benchmark_GeneratingIntegers();

  // Tourmaline::Systems::ECS
  void ECS_WorldCreate();
  void ECS_EntityCreate();
  void ECS_EntityExists();
  void ECS_EntityLabel();
  void ECS_ComponentCreate();
  void ECS_ComponentHas();
  void ECS_EntityDestroy();
  void ECS_EntityPrefabCreate();
  void ECS_ComponentGet();
  void ECS_ComponentDestroy();
  void ECS_HookCreate();
  void ECS_HookRun();
  void ECS_HookDestroy();
  void ECS_SystemCreate();
  void ECS_SystemPriority();
  void ECS_SystemInvoke();
  void ECS_WorldStep();
  void ECS_SystemDestroy();

  static constexpr uint32_t multiStepBatchCount = 5, stepBatchCount = 20;
  void ECS_Benchmark_GoalCreate();
  void ECS_Benchmark_Step();
  void ECS_Benchmark_60Steps();

  // Tourmaline::Systems::Logging
  void Logging_FormattedLogs();
  void Logging_ConsoleAndFileSync();
  void Logging_FileSwitching();
  void Logging_ErrorAndCritical();

  // Tourmaline::Systems::Serialization
  void Serialization_CanSerialize();
  void Serialization_CanDeserialize();

  // Tourmaline::Containers::BitArray
  void BitArray_SetBits();
  void BitArray_FlipBits();
  void BitArray_FindFirst();
  void BitArray_SetAll();

  // Tourmaline::Containers::Hashlist
  void Hashlist_Insert();
  void Hashlist_Has();
  void Hashlist_Remove();
  void Hashlist_ListAndExtract();
  void Hashlist_Clear();

  // Tourmaline::Containers::ChunkList
  void ChunkList_Insert();
  void ChunkList_Get();
  void ChunkList_Remove();
  void ChunkList_Iterator();
  void ChunkList_Clear();

  static constexpr uint32_t chunklistBatchCount = 20;
  void ChunkList_Benchmark_IteratorNoGaps();
  void ChunkList_Benchmark_NonIteratorNoGaps();
  void ChunkList_Benchmark_HelperMakeGaps();
  void ChunkList_Benchmark_IteratorWithGaps();
  void ChunkList_Benchmark_NonIteratorWithGaps();

  // Tourmaline::Types::Matrix
  void Matrix_Create();
  void Matrix_GetValues();
  void Matrix_RotateQuaternion();
  void Matrix_RotateEuler();
  void Matrix_Translate();
  void Matrix_Scale();

  // Helpers
  void Helper_SwitchSTDOUT(bool fakeSTD);
};

#endif
