// ArduinoJson - https://arduinojson.org
// Copyright © 2014-2026, Benoit BLANCHON
// MIT License

#include <ArduinoJson.h>

#include <catch.hpp>
#include <string>

#include "Allocators.hpp"
#include "Literals.hpp"

using ArduinoJson::detail::sizeofArray;
using ArduinoJson::detail::sizeofObject;
using ArduinoJson::detail::sizeofPool;
using ArduinoJson::detail::sizeofString;

TEST_CASE("deserializeJson(JsonDocument&)") {
  TestAllocator allocator;
  JsonDocument doc(&allocator);
  doc.add("hello"_s);
  allocator.clearLog();

  auto err = deserializeJson(doc, "[42]");

  REQUIRE(err == DeserializationError::Ok);
  REQUIRE(doc.as<std::string>() == "[42]");
  REQUIRE(allocator.log() == AllocatorLog{
                                 Deallocate(sizeofPool()),
                                 Deallocate(sizeofString("hello")),
                                 Allocate(sizeofPool()),
                                 Reallocate(sizeofPool(), sizeofArray(1)),
                             });
}

TEST_CASE("deserializeJson(JsonVariant)") {
  SECTION("variant is bound") {
    TestAllocator allocator;
    JsonDocument doc(&allocator);
    doc.add("hello"_s);
    allocator.clearLog();

    JsonVariant variant = doc[0];

    auto err = deserializeJson(variant, "[42]");

    REQUIRE(err == DeserializationError::Ok);
    REQUIRE(doc.as<std::string>() == "[[42]]");
    REQUIRE(allocator.log() == AllocatorLog{
                                   Deallocate(sizeofString("hello")),
                               });
  }

  SECTION("variant is unbound") {
    JsonVariant variant;

    auto err = deserializeJson(variant, "[42]");

    REQUIRE(err == DeserializationError::NoMemory);
  }
}

TEST_CASE("deserializeJson(ElementProxy)") {
  TestAllocator allocator;
  JsonDocument doc(&allocator);
  doc.add("hello"_s);
  allocator.clearLog();

  SECTION("element already exists") {
    auto err = deserializeJson(doc[0], "[42]");

    REQUIRE(err == DeserializationError::Ok);
    REQUIRE(doc.as<std::string>() == "[[42]]");
    REQUIRE(allocator.log() == AllocatorLog{
                                   Deallocate(sizeofString("hello")),
                               });
  }

  SECTION("element must be created") {
    auto err = deserializeJson(doc[1], "[42]");

    REQUIRE(err == DeserializationError::Ok);
    REQUIRE(doc.as<std::string>() == "[\"hello\",[42]]");
    REQUIRE(allocator.log() == AllocatorLog{});
  }
}

TEST_CASE("deserializeJson(MemberProxy)") {
  TestAllocator allocator;
  JsonDocument doc(&allocator);
  doc["hello"_s] = "world"_s;
  allocator.clearLog();

  SECTION("member already exists") {
    auto err = deserializeJson(doc["hello"], "[42]");

    REQUIRE(err == DeserializationError::Ok);
    REQUIRE(doc.as<std::string>() == "{\"hello\":[42]}");
    REQUIRE(allocator.log() == AllocatorLog{
                                   Deallocate(sizeofString("world")),
                               });
  }

  SECTION("member must be created exists") {
    auto err = deserializeJson(doc["value"], "[42]");

    REQUIRE(err == DeserializationError::Ok);
    REQUIRE(doc.as<std::string>() == "{\"hello\":\"world\",\"value\":[42]}");
    REQUIRE(allocator.log() == AllocatorLog{
                                   Allocate(sizeofString("value")),
                               });
  }
}
