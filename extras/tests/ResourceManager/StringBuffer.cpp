// ArduinoJson - https://arduinojson.org
// Copyright © 2014-2026, Benoit BLANCHON
// MIT License

#include <ArduinoJson/Memory/StringBuffer.hpp>
#include <ArduinoJson/Variant/VariantImpl.hpp>
#include <catch.hpp>

#include "Allocators.hpp"
#include "Literals.hpp"

using namespace ArduinoJson::detail;

TEST_CASE("StringBuffer") {
  TimebombAllocator timebomb;
  SpyingAllocator spy(&timebomb);
  ResourceManager resources(&spy);
  StringBuffer sb(&resources);
  VariantData variant;

  SECTION("Tiny string") {
    auto ptr = sb.reserve(3);
    strcpy(ptr, "hi!");
    sb.save(&variant);

    REQUIRE(variant.type == VariantType::TinyString);
    REQUIRE(variant.asString() == "hi!");
  }

  SECTION("Tiny string can't contain NUL") {
    auto ptr = sb.reserve(3);
    memcpy(ptr, "a\0b", 3);
    sb.save(&variant);

    REQUIRE(variant.type == VariantType::LongString);

    auto str = variant.asString();
    REQUIRE(str.size() == 3);
    REQUIRE(str.c_str()[0] == 'a');
    REQUIRE(str.c_str()[1] == 0);
    REQUIRE(str.c_str()[2] == 'b');
  }

  SECTION("Tiny string can't have 4 characters") {
    auto ptr = sb.reserve(4);
    strcpy(ptr, "alfa");
    sb.save(&variant);

    REQUIRE(variant.type == VariantType::LongString);
    REQUIRE(variant.asString() == "alfa");
  }

  SECTION("Long string, no need to shrink") {
    auto ptr = sb.reserve(6);
    strcpy(ptr, "hello!");
    sb.save(&variant);

    REQUIRE(variant.type == VariantType::LongString);
    REQUIRE(variant.asString() == "hello!");
    REQUIRE(spy.log() == AllocatorLog{
                             Allocate(sizeofString(6)),
                         });
  }

  SECTION("Long string, shrink succeeds") {
    auto ptr = sb.reserve(100);
    sb.reserve(6);
    strcpy(ptr, "hello!");
    sb.save(&variant);

    REQUIRE(variant.type == VariantType::LongString);
    REQUIRE(variant.asString() == "hello!");
    REQUIRE(spy.log() == AllocatorLog{
                             Allocate(sizeofString(100)),
                             Reallocate(sizeofString(100), sizeofString(6)),
                         });
  }

  SECTION("Long string, shrink fails") {
    auto ptr = sb.reserve(100);
    timebomb.setCountdown(0);
    sb.reserve(6);
    strcpy(ptr, "hello!");
    sb.save(&variant);

    REQUIRE(variant.type == VariantType::LongString);
    REQUIRE(variant.asString() == "hello!");
    REQUIRE(spy.log() == AllocatorLog{
                             Allocate(sizeofString(100)),
                             ReallocateFail(sizeofString(100), sizeofString(6)),
                         });
  }
}
