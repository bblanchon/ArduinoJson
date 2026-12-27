// ArduinoJson - https://arduinojson.org
// Copyright © 2014-2026, Benoit BLANCHON
// MIT License

#include <ArduinoJson.h>
#include <catch.hpp>

#include <stdlib.h>  // malloc, free
#include <string>

#include "Allocators.hpp"
#include "Literals.hpp"

using ArduinoJson::detail::sizeofPool;
using ArduinoJson::detail::sizeofString;

TEST_CASE("JsonDocument::clear()") {
  TestAllocator allocator;
  JsonDocument doc(&allocator);

  SECTION("null") {
    doc.clear();

    REQUIRE(doc.isNull());
    REQUIRE(allocator.log() == AllocatorLog{});
  }

  SECTION("releases resources") {
    doc["hello"_s] = "world"_s;
    allocator.clearLog();

    doc.clear();

    REQUIRE(doc.isNull());
    REQUIRE(allocator.log() == AllocatorLog{
                                   Deallocate(sizeofPool()),
                                   Deallocate(sizeofString("hello")),
                                   Deallocate(sizeofString("world")),
                               });
  }

  SECTION("clear free list") {  // issue #2034
    JsonObject obj = doc.to<JsonObject>();
    obj["a"] = 1;
    obj.clear();  // puts the slot in the free list

    doc.clear();

    doc["b"] = 2;  // will it pick from the free list?
  }
}
