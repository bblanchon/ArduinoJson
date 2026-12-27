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

TEST_CASE("deserializeMsgPack(JsonDocument&)") {
  TestAllocator allocator;
  JsonDocument doc(&allocator);
  doc.add("hello"_s);
  allocator.clearLog();

  auto err = deserializeMsgPack(doc, "\x91\x2A");

  REQUIRE(err == DeserializationError::Ok);
  REQUIRE(doc.as<std::string>() == "[42]");
  REQUIRE(allocator.log() == AllocatorLog{
                                 Deallocate(sizeofPool()),
                                 Deallocate(sizeofString("hello")),
                                 Allocate(sizeofPool()),
                                 Reallocate(sizeofPool(), sizeofArray(1)),
                             });
}

TEST_CASE("deserializeMsgPack(JsonVariant)") {
  SECTION("variant is bound") {
    TestAllocator allocator;
    JsonDocument doc(&allocator);
    doc.add("hello"_s);
    allocator.clearLog();

    JsonVariant variant = doc[0];

    auto err = deserializeMsgPack(variant, "\x91\x2A");

    REQUIRE(err == DeserializationError::Ok);
    REQUIRE(doc.as<std::string>() == "[[42]]");
    REQUIRE(allocator.log() == AllocatorLog{
                                   Deallocate(sizeofString("hello")),
                               });
  }

  SECTION("variant is unbound") {
    JsonVariant variant;

    auto err = deserializeMsgPack(variant, "\x91\x2A");

    REQUIRE(err == DeserializationError::NoMemory);
  }
}

TEST_CASE("deserializeMsgPack(ElementProxy)") {
  TestAllocator allocator;
  JsonDocument doc(&allocator);
  doc.add("hello"_s);
  allocator.clearLog();

  SECTION("element already exists") {
    auto err = deserializeMsgPack(doc[0], "\x91\x2A");

    REQUIRE(err == DeserializationError::Ok);
    REQUIRE(doc.as<std::string>() == "[[42]]");
    REQUIRE(allocator.log() == AllocatorLog{
                                   Deallocate(sizeofString("hello")),
                               });
  }

  SECTION("element must be created exists") {
    auto err = deserializeMsgPack(doc[1], "\x91\x2A");

    REQUIRE(err == DeserializationError::Ok);
    REQUIRE(doc.as<std::string>() == "[\"hello\",[42]]");
    REQUIRE(allocator.log() == AllocatorLog{});
  }
}

TEST_CASE("deserializeMsgPack(MemberProxy)") {
  TestAllocator allocator;
  JsonDocument doc(&allocator);
  doc["hello"_s] = "world"_s;
  allocator.clearLog();

  SECTION("member already exists") {
    auto err = deserializeMsgPack(doc["hello"], "\x91\x2A");

    REQUIRE(err == DeserializationError::Ok);
    REQUIRE(doc.as<std::string>() == "{\"hello\":[42]}");
    REQUIRE(allocator.log() == AllocatorLog{
                                   Deallocate(sizeofString("world")),
                               });
  }

  SECTION("member must be created") {
    auto err = deserializeMsgPack(doc["value"], "\x91\x2A");

    REQUIRE(err == DeserializationError::Ok);
    REQUIRE(doc.as<std::string>() == "{\"hello\":\"world\",\"value\":[42]}");
    REQUIRE(allocator.log() == AllocatorLog{
                                   Allocate(sizeofString("value")),
                               });
  }
}
