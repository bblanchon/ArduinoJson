// ArduinoJson - https://arduinojson.org
// Copyright © 2014-2026, Benoit BLANCHON
// MIT License

#include <ArduinoJson.h>
#include <catch.hpp>

#include "Allocators.hpp"

using ArduinoJson::detail::sizeofPool;
using ArduinoJson::detail::sizeofString;

TEST_CASE("deserializeMsgPack(): objects") {
  TestAllocator allocator;
  JsonDocument doc(&allocator);

  SECTION("fixmap") {
    SECTION("empty") {
      auto input = "\x80";
      allocator.setTimebomb(0);  // no allocation needed

      auto error = deserializeMsgPack(doc, input);
      auto obj = doc.as<JsonObject>();

      REQUIRE(error == DeserializationError::Ok);
      REQUIRE(doc.is<JsonObject>());
      REQUIRE(obj.size() == 0);
    }

    SECTION("two integers") {
      auto input = "\x82\xA3one\x01\xA3two\x02";

      SECTION("pool allocation succeeds") {
        allocator.setTimebomb(2);

        auto error = deserializeMsgPack(doc, input);
        auto obj = doc.as<JsonObject>();

        REQUIRE(error == DeserializationError::Ok);
        REQUIRE(doc.is<JsonObject>());
        REQUIRE(obj.size() == 2);
        REQUIRE(obj["one"] == 1);
        REQUIRE(obj["two"] == 2);
      }

      SECTION("string allocation fails") {
        allocator.setTimebomb(0);

        auto error = deserializeMsgPack(doc, input);

        REQUIRE(error == DeserializationError::NoMemory);
        REQUIRE(allocator.log() == AllocatorLog{
                                       AllocateFail(sizeofString("one")),
                                   });
      }

      SECTION("pool alloction fails") {
        allocator.setTimebomb(1);

        auto error = deserializeMsgPack(doc, input);

        REQUIRE(error == DeserializationError::NoMemory);
        REQUIRE(allocator.log() == AllocatorLog{
                                       Allocate(sizeofString("one")),
                                       AllocateFail(sizeofPool()),
                                       Deallocate(sizeofString("one")),
                                   });
      }
    }

    SECTION("key is str 8") {
      auto input = "\x82\xd9\x03one\x01\xd9\x03two\x02";

      auto error = deserializeMsgPack(doc, input);
      auto obj = doc.as<JsonObject>();

      REQUIRE(error == DeserializationError::Ok);
      REQUIRE(doc.is<JsonObject>());
      REQUIRE(obj.size() == 2);
      REQUIRE(obj["one"] == 1);
      REQUIRE(obj["two"] == 2);
    }

    SECTION("key is str 16") {
      auto input = "\x82\xda\x00\x03one\x01\xda\x00\x03two\x02";

      auto error = deserializeMsgPack(doc, input);
      auto obj = doc.as<JsonObject>();

      REQUIRE(error == DeserializationError::Ok);
      REQUIRE(doc.is<JsonObject>());
      REQUIRE(obj.size() == 2);
      REQUIRE(obj["one"] == 1);
      REQUIRE(obj["two"] == 2);
    }

    SECTION("key is str 32") {
      const char* input =
          "\x82\xdb\x00\x00\x00\x03one\x01\xdb\x00\x00\x00\x03two\x02";

      auto error = deserializeMsgPack(doc, input);
      auto obj = doc.as<JsonObject>();

      REQUIRE(error == DeserializationError::Ok);
      REQUIRE(doc.is<JsonObject>());
      REQUIRE(obj.size() == 2);
      REQUIRE(obj["one"] == 1);
      REQUIRE(obj["two"] == 2);
    }
  }

  SECTION("map 16") {
    SECTION("empty") {
      auto input = "\xDE\x00\x00";
      allocator.setTimebomb(0);  // no allocation needed

      auto error = deserializeMsgPack(doc, input);
      auto obj = doc.as<JsonObject>();

      REQUIRE(error == DeserializationError::Ok);
      REQUIRE(doc.is<JsonObject>());
      REQUIRE(obj.size() == 0);
    }

    SECTION("two strings") {
      auto input = "\xDE\x00\x02\xA1H\xA5hello\xA1W\xA5world";

      auto error = deserializeMsgPack(doc, input);
      auto obj = doc.as<JsonObject>();

      REQUIRE(error == DeserializationError::Ok);
      REQUIRE(doc.is<JsonObject>());
      REQUIRE(obj.size() == 2);
      REQUIRE(obj["H"] == "hello");
      REQUIRE(obj["W"] == "world");
    }

    SECTION("two integers") {
      auto input = "\xDE\x00\x02\xA5Hello\x01\xA5World\x02";

      SECTION("allocation succeeds") {
        allocator.setTimebomb(3);

        auto error = deserializeMsgPack(doc, input);
        auto obj = doc.as<JsonObject>();

        REQUIRE(error == DeserializationError::Ok);
        REQUIRE(doc.is<JsonObject>());
        REQUIRE(obj.size() == 2);
        REQUIRE(obj["Hello"] == 1);
        REQUIRE(obj["World"] == 2);
      }

      SECTION("first key allocation fails") {
        allocator.setTimebomb(0);

        auto error = deserializeMsgPack(doc, input);

        REQUIRE(error == DeserializationError::NoMemory);
        REQUIRE(allocator.log() == AllocatorLog{
                                       AllocateFail(sizeofString("Hello")),
                                   });
      }

      SECTION("pool allocation fails") {
        allocator.setTimebomb(1);

        auto error = deserializeMsgPack(doc, input);

        REQUIRE(error == DeserializationError::NoMemory);
        REQUIRE(allocator.log() == AllocatorLog{
                                       Allocate(sizeofString("Hello")),
                                       AllocateFail(sizeofPool()),
                                       Deallocate(sizeofString("Hello")),
                                   });
      }

      SECTION("second key allocation fails") {
        allocator.setTimebomb(2);

        auto error = deserializeMsgPack(doc, input);

        REQUIRE(error == DeserializationError::NoMemory);
        REQUIRE(allocator.log() == AllocatorLog{
                                       Allocate(sizeofString("Hello")),
                                       Allocate(sizeofPool()),
                                       AllocateFail(sizeofString("World")),
                                       Reallocate(sizeofPool(), sizeofPool(2)),
                                   });
      }
    }
  }

  SECTION("map 32") {
    SECTION("empty") {
      auto input = "\xDF\x00\x00\x00\x00";

      auto error = deserializeMsgPack(doc, input);
      auto obj = doc.as<JsonObject>();

      REQUIRE(error == DeserializationError::Ok);
      REQUIRE(doc.is<JsonObject>());
      REQUIRE(obj.size() == 0);
    }

    SECTION("two floats") {
      const char* input =
          "\xDF\x00\x00\x00\x02\xA4zero\xCA\x00\x00\x00\x00\xA2pi\xCA\x40\x48"
          "\xF5\xC3";

      auto error = deserializeMsgPack(doc, input);
      auto obj = doc.as<JsonObject>();

      REQUIRE(error == DeserializationError::Ok);
      REQUIRE(doc.is<JsonObject>());
      REQUIRE(obj.size() == 2);
      REQUIRE(obj["zero"] == 0.0f);
      REQUIRE(obj["pi"] == 3.14f);
    }
  }

  SECTION("two integers") {
    auto input = "\xDF\x00\x00\x00\x02\xA5Hello\x01\xA5World\x02";

    SECTION("allocation succeeds") {
      allocator.setTimebomb(3);

      auto error = deserializeMsgPack(doc, input);
      auto obj = doc.as<JsonObject>();

      REQUIRE(error == DeserializationError::Ok);
      REQUIRE(doc.is<JsonObject>());
      REQUIRE(obj.size() == 2);
      REQUIRE(obj["Hello"] == 1);
      REQUIRE(obj["World"] == 2);
    }

    SECTION("first key allocation fails") {
      allocator.setTimebomb(0);

      auto error = deserializeMsgPack(doc, input);

      REQUIRE(error == DeserializationError::NoMemory);
      REQUIRE(allocator.log() == AllocatorLog{
                                     AllocateFail(sizeofString("Hello")),
                                 });
    }

    SECTION("pool allocation fails") {
      allocator.setTimebomb(1);

      auto error = deserializeMsgPack(doc, input);

      REQUIRE(error == DeserializationError::NoMemory);
      REQUIRE(allocator.log() == AllocatorLog{
                                     Allocate(sizeofString("Hello")),
                                     AllocateFail(sizeofPool()),
                                     Deallocate(sizeofString("Hello")),
                                 });
    }

    SECTION("second key allocation fails") {
      allocator.setTimebomb(2);

      auto error = deserializeMsgPack(doc, input);

      REQUIRE(error == DeserializationError::NoMemory);
      REQUIRE(allocator.log() == AllocatorLog{
                                     Allocate(sizeofString("Hello")),
                                     Allocate(sizeofPool()),
                                     AllocateFail(sizeofString("World")),
                                     Reallocate(sizeofPool(), sizeofPool(2)),
                                 });
    }
  }
}
