// ArduinoJson - https://arduinojson.org
// Copyright © 2014-2026, Benoit BLANCHON
// MIT License

#include <ArduinoJson.h>
#include <stdint.h>
#include <catch.hpp>

#include "Allocators.hpp"
#include "Literals.hpp"

using ArduinoJson::detail::sizeofString;

TEST_CASE("JsonVariant::clear()") {
  TestAllocator allocator;
  JsonDocument doc(&allocator);
  JsonVariant var = doc.to<JsonVariant>();

  SECTION("size goes back to zero") {
    var.add(42);
    var.clear();

    REQUIRE(var.size() == 0);
  }

  SECTION("isNull() return true") {
    var.add("hello");
    var.clear();

    REQUIRE(var.isNull() == true);
  }

  SECTION("releases owned string") {
    var.set("hello"_s);
    var.clear();

    REQUIRE(allocator.log() == AllocatorLog{
                                   Allocate(sizeofString("hello")),
                                   Deallocate(sizeofString("hello")),
                               });
  }
}
