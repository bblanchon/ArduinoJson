// ArduinoJson - https://arduinojson.org
// Copyright © 2014-2026, Benoit BLANCHON
// MIT License

#include <ArduinoJson.h>
#include <catch.hpp>

#include "Allocators.hpp"
#include "Literals.hpp"

using ArduinoJson::detail::sizeofPool;
using ArduinoJson::detail::sizeofString;

TEST_CASE("JsonDocument assignment") {
  TestAllocator allocator;

  SECTION("Copy assignment same capacity") {
    JsonDocument doc1(&allocator);
    deserializeJson(doc1, "{\"hello\":\"world\"}");
    JsonDocument doc2(&allocator);
    allocator.clearLog();

    doc2 = doc1;

    REQUIRE(doc2.as<std::string>() == "{\"hello\":\"world\"}");

    REQUIRE(allocator.log() == AllocatorLog{
                                   Allocate(sizeofPool()),
                                   Allocate(sizeofString("hello")),
                                   Allocate(sizeofString("world")),
                               });
  }

  SECTION("Copy assignment reallocates when capacity is smaller") {
    JsonDocument doc1(&allocator);
    deserializeJson(doc1, "[{\"hello\":\"world\"}]");
    JsonDocument doc2(&allocator);
    allocator.clearLog();

    doc2 = doc1;

    REQUIRE(doc2.as<std::string>() == "[{\"hello\":\"world\"}]");
    REQUIRE(allocator.log() == AllocatorLog{
                                   Allocate(sizeofPool()),
                                   Allocate(sizeofString("hello")),
                                   Allocate(sizeofString("world")),
                               });
  }

  SECTION("Copy assignment reallocates when capacity is larger") {
    JsonDocument doc1(&allocator);
    deserializeJson(doc1, "{\"hello\":\"world\"}");
    JsonDocument doc2(&allocator);
    allocator.clearLog();

    doc2 = doc1;

    REQUIRE(doc2.as<std::string>() == "{\"hello\":\"world\"}");
    REQUIRE(allocator.log() == AllocatorLog{
                                   Allocate(sizeofPool()),
                                   Allocate(sizeofString("hello")),
                                   Allocate(sizeofString("world")),
                               });
  }

  SECTION("Move assign") {
    {
      JsonDocument doc1(&allocator);
      doc1["hello"_s] = "world"_s;
      JsonDocument doc2(&allocator);

      doc2 = std::move(doc1);

      REQUIRE(doc2.as<std::string>() == "{\"hello\":\"world\"}");

      // NOLINTNEXTLINE(clang-analyzer-cplusplus.Move)
      REQUIRE(doc1.as<std::string>() == "null");
    }
    REQUIRE(allocator.log() == AllocatorLog{
                                   Allocate(sizeofPool()),
                                   Allocate(sizeofString("hello")),
                                   Allocate(sizeofString("world")),
                                   Deallocate(sizeofString("hello")),
                                   Deallocate(sizeofString("world")),
                                   Deallocate(sizeofPool()),
                               });
  }

  SECTION("Assign from JsonObject") {
    JsonDocument doc1;
    JsonObject obj = doc1.to<JsonObject>();
    obj["hello"] = "world";

    JsonDocument doc2;
    doc2 = obj;

    REQUIRE(doc2.as<std::string>() == "{\"hello\":\"world\"}");
  }

  SECTION("Assign from JsonArray") {
    JsonDocument doc1;
    JsonArray arr = doc1.to<JsonArray>();
    arr.add("hello");

    JsonDocument doc2;
    doc2 = arr;

    REQUIRE(doc2.as<std::string>() == "[\"hello\"]");
  }

  SECTION("Assign from JsonVariant") {
    JsonDocument doc1;
    deserializeJson(doc1, "42");

    JsonDocument doc2;
    doc2 = doc1.as<JsonVariant>();

    REQUIRE(doc2.as<std::string>() == "42");
  }

  SECTION("Assign from MemberProxy") {
    JsonDocument doc1;
    doc1["value"] = 42;

    JsonDocument doc2;
    doc2 = doc1["value"];

    REQUIRE(doc2.as<std::string>() == "42");
  }

  SECTION("Assign from ElementProxy") {
    JsonDocument doc1;
    doc1[0] = 42;

    JsonDocument doc2;
    doc2 = doc1[0];

    REQUIRE(doc2.as<std::string>() == "42");
  }
}
