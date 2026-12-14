// ArduinoJson - https://arduinojson.org
// Copyright © 2014-2026, Benoit BLANCHON
// MIT License

#pragma once

#include <ArduinoJson/Memory/ResourceManager.hpp>
#include <ArduinoJson/Strings/JsonString.hpp>

ARDUINOJSON_BEGIN_PRIVATE_NAMESPACE

class StringBuilder {
 public:
  static const StringNode::length_type initialCapacity = 31;

  StringBuilder(ResourceManager* resources) : resources_(resources) {}

  ~StringBuilder() {
    if (node_)
      resources_->destroyString(node_);
  }

  void startString() {
    size_ = 0;
    if (!node_)
      node_ = resources_->createString(initialCapacity);
  }

  void save(VariantData* variant) {
    ARDUINOJSON_ASSERT(variant != nullptr);
    ARDUINOJSON_ASSERT(node_ != nullptr);

    char* p = node_->data;
    if (isTinyString(p, size_)) {
      variant->setTinyString(adaptString(p, size_));
      return;
    }

    p[size_] = 0;
    StringNode* node = resources_->getString(adaptString(p, size_));
    if (!node) {
      if (node_->length != size_) {
        node = resources_->resizeString(node_, size_);
        ARDUINOJSON_ASSERT(node != nullptr);  // realloc to smaller can't fail
      } else {
        node = node_;
      }
      resources_->saveString(node);
      node_ = nullptr;  // next time we need a new string
    } else {
      node->references++;
    }
    variant->setLongString(node);
  }

  void append(const char* s) {
    while (*s)
      append(*s++);
  }

  void append(const char* s, size_t n) {
    while (n-- > 0)  // TODO: memcpy
      append(*s++);
  }

  void append(char c) {
    auto node = node_;

    if (!node)
      return;

    // HACK: only use small integers to reduce code size
    auto capacity = node->length;
    if (capacity == size_) {
      if (capacity <= (StringNode::maxLength - 1) / 2)
        node = resources_->resizeString(
            node, static_cast<StringNode::length_type>(capacity * 2 + 1));
      else {
        node = nullptr;
        resources_->reportIntegerOverflow();
      }

      if (!node) {
        resources_->destroyString(node_);
        node_ = nullptr;
        return;
      }

      node_ = node;
    }

    node->data[size_++] = c;
  }

  bool isValid() const {
    return node_ != nullptr;
  }

  size_t size() const {
    return size_;
  }

  JsonString str() const {
    ARDUINOJSON_ASSERT(node_ != nullptr);
    node_->data[size_] = 0;
    return JsonString(node_->data, size_);
  }

 private:
  ResourceManager* resources_;
  StringNode* node_ = nullptr;
  StringNode::length_type size_ = 0;
};

ARDUINOJSON_END_PRIVATE_NAMESPACE
