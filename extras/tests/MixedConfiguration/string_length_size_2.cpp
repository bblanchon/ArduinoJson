// ArduinoJson - https://arduinojson.org
// Copyright © 2014-2026, Benoit BLANCHON
// MIT License

#define ARDUINOJSON_STRING_LENGTH_SIZE 2
#include <ArduinoJson.h>

#include <catch.hpp>
#include <string>

#include "Allocators.hpp"
#include "Literals.hpp"

using ArduinoJson::detail::sizeofString;
using ArduinoJson::detail::sizeofStringBuffer;

TEST_CASE("ARDUINOJSON_STRING_LENGTH_SIZE == 2") {
  TestAllocator allocator;
  JsonDocument doc(&allocator);

  SECTION("set(std::string)") {
    SECTION("returns true if len <= 65535") {
      auto result = doc.set(std::string(65535, '?'));

      REQUIRE(result == true);
      REQUIRE(doc.overflowed() == false);
      REQUIRE(allocator.log() == AllocatorLog{
                                     Allocate(sizeofString(65535)),
                                 });
    }

    SECTION("returns false if len >= 65536") {
      auto result = doc.set(std::string(65536, '?'));

      REQUIRE(result == false);
      REQUIRE(doc.overflowed() == true);
      REQUIRE(allocator.log() == AllocatorLog{});
    }
  }

  SECTION("set(MsgPackBinary)") {
    SECTION("returns true if size <= 65532") {
      auto str = std::string(65532, '?');
      auto result = doc.set(MsgPackBinary(str.data(), str.size()));

      REQUIRE(result == true);
      REQUIRE(doc.overflowed() == false);
    }

    SECTION("returns false if size >= 65533") {
      auto str = std::string(65533, '?');
      auto result = doc.set(MsgPackBinary(str.data(), str.size()));

      REQUIRE(result == false);
      REQUIRE(doc.overflowed() == true);
      REQUIRE(allocator.log() == AllocatorLog{});
    }
  }

  SECTION("set(MsgPackExtension)") {
    SECTION("returns true if size <= 65531") {
      auto str = std::string(65531, '?');
      auto result = doc.set(MsgPackExtension(1, str.data(), str.size()));

      REQUIRE(result == true);
      REQUIRE(doc.overflowed() == false);
      REQUIRE(allocator.log() == AllocatorLog{
                                     Allocate(sizeofString(65535)),
                                 });
    }

    SECTION("returns false if size >= 65532") {
      auto str = std::string(65532, '?');
      auto result = doc.set(MsgPackExtension(1, str.data(), str.size()));

      REQUIRE(result == false);
      REQUIRE(doc.overflowed() == true);
      REQUIRE(allocator.log() == AllocatorLog{});
    }
  }

  SECTION("deserializeJson()") {
    SECTION("returns Ok if string length <= 65535") {
      auto input = "\"" + std::string(65535, '?') + "\"";

      auto err = deserializeJson(doc, input);

      REQUIRE(err == DeserializationError::Ok);
      REQUIRE(doc.overflowed() == false);
      REQUIRE(allocator.log() ==
              AllocatorLog{
                  Allocate(sizeofStringBuffer(1)),
                  Reallocate(sizeofStringBuffer(1), sizeofStringBuffer(2)),
                  Reallocate(sizeofStringBuffer(2), sizeofStringBuffer(3)),
                  Reallocate(sizeofStringBuffer(3), sizeofStringBuffer(4)),
                  Reallocate(sizeofStringBuffer(4), sizeofStringBuffer(5)),
                  Reallocate(sizeofStringBuffer(5), sizeofStringBuffer(6)),
                  Reallocate(sizeofStringBuffer(6), sizeofStringBuffer(7)),
                  Reallocate(sizeofStringBuffer(7), sizeofStringBuffer(8)),
                  Reallocate(sizeofStringBuffer(8), sizeofStringBuffer(9)),
                  Reallocate(sizeofStringBuffer(9), sizeofStringBuffer(10)),
                  Reallocate(sizeofStringBuffer(10), sizeofStringBuffer(11)),
                  Reallocate(sizeofStringBuffer(11), sizeofStringBuffer(12)),
              });
    }

    SECTION("returns NoMemory if string length >= 65536") {
      auto input = "\"" + std::string(65536, '?') + "\"";

      auto err = deserializeJson(doc, input);

      REQUIRE(err == DeserializationError::NoMemory);
      REQUIRE(doc.overflowed() == true);
      REQUIRE(allocator.log() ==
              AllocatorLog{
                  Allocate(sizeofStringBuffer(1)),
                  Reallocate(sizeofStringBuffer(1), sizeofStringBuffer(2)),
                  Reallocate(sizeofStringBuffer(2), sizeofStringBuffer(3)),
                  Reallocate(sizeofStringBuffer(3), sizeofStringBuffer(4)),
                  Reallocate(sizeofStringBuffer(4), sizeofStringBuffer(5)),
                  Reallocate(sizeofStringBuffer(5), sizeofStringBuffer(6)),
                  Reallocate(sizeofStringBuffer(6), sizeofStringBuffer(7)),
                  Reallocate(sizeofStringBuffer(7), sizeofStringBuffer(8)),
                  Reallocate(sizeofStringBuffer(8), sizeofStringBuffer(9)),
                  Reallocate(sizeofStringBuffer(9), sizeofStringBuffer(10)),
                  Reallocate(sizeofStringBuffer(10), sizeofStringBuffer(11)),
                  Reallocate(sizeofStringBuffer(11), sizeofStringBuffer(12)),
                  Deallocate(sizeofStringBuffer(12)),
              });
    }
  }

  SECTION("deserializeMsgPack()") {
    SECTION("returns Ok if string length <= 65535") {
      auto input = "\xda\xff\xff" + std::string(65535, '?');

      auto err = deserializeMsgPack(doc, input);

      REQUIRE(err == DeserializationError::Ok);
      REQUIRE(doc.overflowed() == false);
      REQUIRE(allocator.log() == AllocatorLog{
                                     Allocate(sizeofString(65535)),
                                 });
    }

    SECTION("returns NoMemory if string length >= 65536") {
      auto input = "\xdb\x00\x01\x00\x00"_s + std::string(65536, '?');

      auto err = deserializeMsgPack(doc, input);

      REQUIRE(err == DeserializationError::NoMemory);
      REQUIRE(doc.overflowed() == true);
      REQUIRE(allocator.log() == AllocatorLog{});
    }

    SECTION("returns Ok if binary size <= 65532") {
      auto input = "\xc5\xff\xfc" + std::string(65532, '?');

      auto err = deserializeMsgPack(doc, input);

      REQUIRE(err == DeserializationError::Ok);
      REQUIRE(doc.overflowed() == false);
      REQUIRE(allocator.log() == AllocatorLog{
                                     Allocate(sizeofString(65535)),
                                 });
    }

    SECTION("returns NoMemory if binary size >= 65534") {
      auto input = "\xc5\xff\xfd" + std::string(65534, '?');

      auto err = deserializeMsgPack(doc, input);

      REQUIRE(err == DeserializationError::NoMemory);
      REQUIRE(doc.overflowed() == true);
      REQUIRE(allocator.log() == AllocatorLog{});
    }

    // https://oss-fuzz.com/testcase?key=5354792971993088
    SECTION("doesn't overflow if binary size == 0xFFFF") {
      auto input = "\xc5\xff\xff"_s;

      auto err = deserializeMsgPack(doc, input);

      REQUIRE(err == DeserializationError::NoMemory);
      REQUIRE(doc.overflowed() == true);
      REQUIRE(allocator.log() == AllocatorLog{});
    }

    SECTION("returns Ok if extension size <= 65531") {
      auto input = "\xc8\xff\xfb\x01" + std::string(65531, '?');

      auto err = deserializeMsgPack(doc, input);

      REQUIRE(err == DeserializationError::Ok);
      REQUIRE(doc.overflowed() == false);
      REQUIRE(allocator.log() == AllocatorLog{
                                     Allocate(sizeofString(65535)),
                                 });
    }

    SECTION("returns NoMemory if extension size >= 65532") {
      auto input = "\xc8\xff\xfc\x01" + std::string(65532, '?');

      auto err = deserializeMsgPack(doc, input);

      REQUIRE(err == DeserializationError::NoMemory);
      REQUIRE(doc.overflowed() == true);
      REQUIRE(allocator.log() == AllocatorLog{});
    }
  }
}
