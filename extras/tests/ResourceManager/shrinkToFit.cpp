// ArduinoJson - https://arduinojson.org
// Copyright © 2014-2026, Benoit BLANCHON
// MIT License

#include <ArduinoJson/Memory/ResourceManager.hpp>

#include <catch.hpp>

#include "Allocators.hpp"

using namespace ArduinoJson::detail;

TEST_CASE("ResourceManager::shrinkToFit()") {
  TimebombAllocator timebomb;
  SpyingAllocator spyingAllocator(&timebomb);
  ResourceManager resources(&spyingAllocator);

  SECTION("empty") {
    resources.shrinkToFit();

    REQUIRE(spyingAllocator.log() == AllocatorLog{});
  }

  SECTION("only one pool") {
    resources.allocVariant();

    resources.shrinkToFit();

    REQUIRE(spyingAllocator.log() ==
            AllocatorLog{
                Allocate(sizeofPool()),
                Reallocate(sizeofPool(), sizeofPool(1)),
            });
  }

  SECTION("more pools than initial count") {
    for (size_t i = 0;
         i < ARDUINOJSON_POOL_CAPACITY * ARDUINOJSON_INITIAL_POOL_COUNT + 1;
         i++)
      resources.allocVariant();
    REQUIRE(spyingAllocator.log() ==
            AllocatorLog{
                Allocate(sizeofPool()) * ARDUINOJSON_INITIAL_POOL_COUNT,
                Allocate(sizeofPoolList(ARDUINOJSON_INITIAL_POOL_COUNT * 2)),
                Allocate(sizeofPool()),
            });

    spyingAllocator.clearLog();
    resources.shrinkToFit();

    REQUIRE(spyingAllocator.log() ==
            AllocatorLog{
                Reallocate(sizeofPool(), sizeofPool(1)),
                Reallocate(sizeofPoolList(ARDUINOJSON_INITIAL_POOL_COUNT * 2),
                           sizeofPoolList(ARDUINOJSON_INITIAL_POOL_COUNT + 1)),
            });
  }

  SECTION("realloc fails when shrinking pool list") {
    for (size_t i = 0;
         i < ARDUINOJSON_POOL_CAPACITY * ARDUINOJSON_INITIAL_POOL_COUNT + 1;
         i++)
      resources.allocVariant();

    spyingAllocator.clearLog();
    timebomb.setCountdown(1);
    resources.shrinkToFit();

    REQUIRE(
        spyingAllocator.log() ==
        AllocatorLog{
            Reallocate(sizeofPool(), sizeofPool(1)),
            ReallocateFail(sizeofPoolList(ARDUINOJSON_INITIAL_POOL_COUNT * 2),
                           sizeofPoolList(ARDUINOJSON_INITIAL_POOL_COUNT + 1)),
        });

    spyingAllocator.clearLog();
    timebomb.setCountdown(100);
    resources.clear();
    REQUIRE(spyingAllocator.log() ==
            AllocatorLog{
                Deallocate(sizeofPool()) * ARDUINOJSON_INITIAL_POOL_COUNT,
                Deallocate(sizeofPool(1)),
                Deallocate(sizeofPoolList(ARDUINOJSON_INITIAL_POOL_COUNT * 2)),
            });
  }
}
