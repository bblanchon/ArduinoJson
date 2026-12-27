// ArduinoJson - https://arduinojson.org
// Copyright © 2014-2026, Benoit BLANCHON
// MIT License

#include <ArduinoJson.h>
#include <catch.hpp>

#include "Allocators.hpp"

using ArduinoJson::detail::sizeofPool;
using ArduinoJson::detail::sizeofString;

TEST_CASE("deserializeMsgPack(): arrays") {
  TestAllocator allocator;
  JsonDocument doc(&allocator);

  SECTION("fixarray") {
    SECTION("empty") {
      allocator.setTimebomb(0);
      auto input = "\x90";

      auto error = deserializeMsgPack(doc, input);
      auto array = doc.as<JsonArray>();

      REQUIRE(error == DeserializationError::Ok);
      REQUIRE(array.size() == 0);
    }

    SECTION("two integers") {
      auto input = "\x92\x01\x02";

      SECTION("pool allocation succeeds") {
        allocator.setTimebomb(1);

        auto error = deserializeMsgPack(doc, input);
        auto array = doc.as<JsonArray>();

        REQUIRE(error == DeserializationError::Ok);
        REQUIRE(array.size() == 2);
        REQUIRE(array[0] == 1);
        REQUIRE(array[1] == 2);
      }

      SECTION("pool allocation fails") {
        allocator.setTimebomb(0);

        auto error = deserializeMsgPack(doc, input);

        REQUIRE(error == DeserializationError::NoMemory);
        REQUIRE(allocator.log() == AllocatorLog{
                                       AllocateFail(sizeofPool()),
                                   });
      }
    }

    SECTION("tiny strings") {
      allocator.setTimebomb(3);
      auto error = deserializeMsgPack(doc, "\x92\xA3xxx\xA3yyy");

      REQUIRE(error == DeserializationError::Ok);
      REQUIRE(doc.is<JsonArray>());
      REQUIRE(doc.size() == 2);
      REQUIRE(doc[0] == "xxx");
      REQUIRE(doc[1] == "yyy");
      REQUIRE(allocator.log() == AllocatorLog{
                                     Allocate(sizeofPool()),
                                     Allocate(sizeofString("xxx")),
                                     // Buffer is reused for the next string
                                     Deallocate(sizeofString("xxx")),
                                     Reallocate(sizeofPool(), sizeofPool(2)),
                                 });
    }
  }

  SECTION("array 16") {
    SECTION("empty") {
      allocator.setTimebomb(0);
      auto input = "\xDC\x00\x00";

      auto error = deserializeMsgPack(doc, input);
      auto array = doc.as<JsonArray>();

      REQUIRE(error == DeserializationError::Ok);
      REQUIRE(array.size() == 0);
    }

    SECTION("two strings") {
      allocator.setTimebomb(33);
      auto input = "\xDC\x00\x02\xA5hello\xA5world";

      auto error = deserializeMsgPack(doc, input);
      auto array = doc.as<JsonArray>();

      REQUIRE(error == DeserializationError::Ok);
      REQUIRE(array.size() == 2);
      REQUIRE(array[0] == "hello");
      REQUIRE(array[1] == "world");
    }

    SECTION("two integers") {
      auto input = "\xDC\x00\x02\x01\x02";

      SECTION("pool allocation succeeds") {
        allocator.setTimebomb(1);

        auto error = deserializeMsgPack(doc, input);

        auto array = doc.as<JsonArray>();
        REQUIRE(error == DeserializationError::Ok);
        REQUIRE(array.size() == 2);
        REQUIRE(array[0] == 1);
        REQUIRE(array[1] == 2);
      }

      SECTION("pool allocation fails") {
        allocator.setTimebomb(0);

        auto error = deserializeMsgPack(doc, input);

        REQUIRE(error == DeserializationError::NoMemory);
        REQUIRE(allocator.log() == AllocatorLog{
                                       AllocateFail(sizeofPool()),
                                   });
      }
    }
  }

  SECTION("array 32") {
    SECTION("empty") {
      auto input = "\xDD\x00\x00\x00\x00";
      allocator.setTimebomb(0);  // no allocation needed

      auto error = deserializeMsgPack(doc, input);
      auto array = doc.as<JsonArray>();

      REQUIRE(error == DeserializationError::Ok);
      REQUIRE(array.size() == 0);
    }

    SECTION("two floats") {
      auto input =
          "\xDD\x00\x00\x00\x02\xCA\x00\x00\x00\x00\xCA\x40\x48\xF5\xC3";

      SECTION("pool allocation succeeds") {
        allocator.setTimebomb(1);

        auto error = deserializeMsgPack(doc, input);

        auto array = doc.as<JsonArray>();
        REQUIRE(error == DeserializationError::Ok);
        REQUIRE(array.size() == 2);
        REQUIRE(array[0] == 0.0f);
        REQUIRE(array[1] == 3.14f);
      }

      SECTION("pool allocation fails") {
        allocator.setTimebomb(0);

        auto error = deserializeMsgPack(doc, input);

        REQUIRE(error == DeserializationError::NoMemory);
        REQUIRE(allocator.log() == AllocatorLog{
                                       AllocateFail(sizeofPool()),
                                   });
      }
    }
  }
}
