// ArduinoJson - https://arduinojson.org
// Copyright © 2014-2026, Benoit BLANCHON
// MIT License

#include <ArduinoJson.h>
#include <catch.hpp>
#include "Allocators.hpp"

#include "Literals.hpp"

using ArduinoJson::detail::sizeofString;

TEST_CASE("JsonVariant::set(JsonVariant)") {
  TestAllocator allocator;
  JsonDocument doc1(&allocator);
  JsonDocument doc2(&allocator);
  JsonVariant var1 = doc1.to<JsonVariant>();
  JsonVariant var2 = doc2.to<JsonVariant>();

  SECTION("stores JsonArray by copy") {
    JsonArray arr = doc2.to<JsonArray>();
    JsonObject obj = arr.add<JsonObject>();
    obj["hello"] = "world";

    var1.set(arr);

    arr[0] = 666;
    REQUIRE(var1.as<std::string>() == "[{\"hello\":\"world\"}]");
  }

  SECTION("stores JsonObject by copy") {
    JsonObject obj = doc2.to<JsonObject>();
    JsonArray arr = obj["value"].to<JsonArray>();
    arr.add(42);

    var1.set(obj);

    obj["value"] = 666;
    REQUIRE(var1.as<std::string>() == "{\"value\":[42]}");
  }

  SECTION("stores string literals by copy") {
    var1.set("hello!!");
    allocator.clearLog();

    var2.set(var1);

    REQUIRE(allocator.log() == AllocatorLog{
                                   Allocate(sizeofString("hello!!")),
                               });
  }

  SECTION("stores char* by copy") {
    char str[] = "hello!!";
    var1.set(str);
    allocator.clearLog();

    var2.set(var1);

    REQUIRE(allocator.log() == AllocatorLog{
                                   Allocate(sizeofString("hello!!")),
                               });
  }

  SECTION("fails gracefully if string allocation fails") {
    char str[] = "hello!!";
    var1.set(str);
    allocator.setTimebomb(0);
    allocator.clearLog();

    var2.set(var1);

    REQUIRE(doc2.overflowed() == true);
    REQUIRE(allocator.log() == AllocatorLog{
                                   AllocateFail(sizeofString("hello!!")),
                               });
  }

  SECTION("stores std::string by copy") {
    var1.set("hello!!"_s);
    allocator.clearLog();

    var2.set(var1);

    REQUIRE(allocator.log() == AllocatorLog{
                                   Allocate(sizeofString("hello!!")),
                               });
  }

  SECTION("stores Serialized<const char*> by copy") {
    var1.set(serialized("hello!!", 7));
    allocator.clearLog();

    var2.set(var1);

    REQUIRE(allocator.log() == AllocatorLog{
                                   Allocate(sizeofString("hello!!")),
                               });
  }

  SECTION("stores Serialized<char*> by copy") {
    char str[] = "hello!!";
    var1.set(serialized(str, 7));
    allocator.clearLog();

    var2.set(var1);

    REQUIRE(allocator.log() == AllocatorLog{
                                   Allocate(sizeofString("hello!!")),
                               });
  }

  SECTION("stores Serialized<std::string> by copy") {
    var1.set(serialized("hello!!"_s));
    allocator.clearLog();

    var2.set(var1);

    REQUIRE(allocator.log() == AllocatorLog{
                                   Allocate(sizeofString("hello!!")),
                               });
  }

  SECTION("fails gracefully if raw string allocation fails") {
    var1.set(serialized("hello!!"_s));
    allocator.setTimebomb(0);
    allocator.clearLog();

    var2.set(var1);

    REQUIRE(doc2.overflowed() == true);
    REQUIRE(allocator.log() == AllocatorLog{
                                   AllocateFail(sizeofString("hello!!")),
                               });
  }

  SECTION("destination is unbound") {
    JsonVariant unboundVariant;

    unboundVariant.set(var1);

    REQUIRE(unboundVariant.isUnbound());
    REQUIRE(unboundVariant.isNull());
  }
}
