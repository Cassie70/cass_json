#pragma once
#include <cstddef>
#include <exception>
#include <filesystem>
#include <format>
#include <iostream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

namespace cass {

class Json;

using JsonArray = std::vector<Json>;
using JsonObject = std::map<std::string, Json>;

class json_error : public std::runtime_error {
public:
  json_error(const std::string &message) : std::runtime_error(message) {}
};
class Json {
public:
private:
  std::variant<std::nullptr_t, bool, double, std::int64_t, std::string,
               JsonArray, JsonObject>
      data;

public:
  static void printException(const std::exception &e, int level = 0) {
    std::string indent_str(level * 2, ' ');
    if (const auto *json_err = dynamic_cast<const json_error *>(&e)) {
      std::cout << indent_str << "JSON Error: " << json_err->what() << '\n';
    } else {
      std::cout << indent_str << "Error: " << e.what() << '\n';
    }
    throw e;
  }

  Json(std::initializer_list<Json> init);

  Json() : data(nullptr) {}
  Json(bool v) : data(v) {}
  Json(std::int64_t v) : data(v) {}
  Json(int v) : data(static_cast<std::int64_t>(v)) {}
  Json(double v) : data(v) {}
  Json(const char *v) : data(std::string(v)) {}
  Json(const std::string &v) : data(v) {}
  Json(JsonArray v) : data(std::move(v)) {}
  Json(JsonObject v) : data(std::move(v)) {}

  static Json fromString(std::string json);
  static Json fromFile(const std::filesystem::path &path);

  bool isNull()   const { return std::holds_alternative<std::nullptr_t>(data); }
  bool isBool()   const { return std::holds_alternative<bool>(data); }
  bool isInt()    const { return std::holds_alternative<std::int64_t>(data); }
  bool isDouble() const { return std::holds_alternative<double>(data); }
  bool isNumber() const { return isInt() || isDouble(); }
  bool isString() const { return std::holds_alternative<std::string>(data); }
  bool isArray()  const { return std::holds_alternative<JsonArray>(data); }
  bool isObject() const { return std::holds_alternative<JsonObject>(data); }

  size_t size() const {
    if (const auto *arr = std::get_if<JsonArray>(&data))   return arr->size();
    if (const auto *obj = std::get_if<JsonObject>(&data))  return obj->size();
    throw json_error("size() called on non-array/object Json");
  }

  template <typename T> T get() const {
    if constexpr (std::is_same_v<T, int>) {
      if (const auto *val = std::get_if<std::int64_t>(&data)) {
        return static_cast<int>(*val);
      }
    } else if constexpr (std::is_same_v<T, float>) {
      if (const auto *val = std::get_if<double>(&data)) {
        return static_cast<float>(*val);
      }
    } else {
      if (const auto *val = std::get_if<T>(&data)) {
        return *val;
      }
    }
    throw json_error("Type mismatch in get<T>()");
  }

  Json &operator[](size_t index);
  const Json &operator[](size_t index) const;

  Json &operator[](int index);
  const Json &operator[](int index) const;

  Json &operator[](const std::string &key);
  const Json &operator[](const std::string &key) const;

  Json &operator[](const char *key);
  const Json &operator[](const char *key) const;

  template <typename OutIt>
  OutIt format_to(OutIt out, int indent_size = 2,
                  int current_indent = 0) const {
    bool compact = (indent_size < 0);
    std::string indent_str = compact ? "" : std::string(current_indent, ' ');
    std::string child_indent_str =
        compact ? "" : std::string(current_indent + indent_size, ' ');
    std::string newline = compact ? "" : "\n";
    std::string space = compact ? "" : " ";

    return std::visit(
        [&](auto &&arg) -> OutIt {
          using T = std::decay_t<decltype(arg)>;
          if constexpr (std::is_same_v<T, std::nullptr_t>) {
            return std::format_to(out, "null");
          } else if constexpr (std::is_same_v<T, bool>) {
            return std::format_to(out, "{}", arg ? "true" : "false");
          } else if constexpr (std::is_same_v<T, std::string>) {
            return std::format_to(out, "\"{}\"", arg);
          } else if constexpr (std::is_arithmetic_v<T>) {
            return std::format_to(out, "{}", arg);
          } else if constexpr (std::is_same_v<T, JsonArray>) {
            if (arg.empty())
              return std::format_to(out, "[]");
            out = std::format_to(out, "[{}", newline);
            for (size_t i = 0; i < arg.size(); ++i) {
              out = std::format_to(out, "{}", child_indent_str);
              out = arg[i].format_to(
                  out, indent_size, compact ? 0 : current_indent + indent_size);
              if (i + 1 < arg.size())
                out = std::format_to(out, ",");
              out = std::format_to(out, "{}", newline);
            }
            return std::format_to(out, "{}]", indent_str);
          } else if constexpr (std::is_same_v<T, JsonObject>) {
            if (arg.empty())
              return std::format_to(out, "{{}}");
            out = std::format_to(out, "{{{}", newline);
            size_t i = 0;
            for (const auto &[key, value] : arg) {
              out = std::format_to(out, "{}\"{}\":{}", child_indent_str, key,
                                   space);
              out = value.format_to(out, indent_size,
                                    compact ? 0 : current_indent + indent_size);
              if (++i < arg.size())
                out = std::format_to(out, ",");
              out = std::format_to(out, "{}", newline);
            }
            return std::format_to(out, "{}}}", indent_str);
          }
        },
        data);
  }

  friend std::ostream &operator<<(std::ostream &os, const Json &json) {
    json.format_to(std::ostream_iterator<char>(os), -1, 0);
    return os;
  }
};
} // namespace cass

template <> struct std::formatter<cass::Json> {
  int indent_size = 2;

  constexpr auto parse(std::format_parse_context &ctx) {
    auto it = ctx.begin(), end = ctx.end();
    if (it != end) {
      if (*it == 'c') {
        indent_size = -1;
        ++it;
      } else if (*it >= '0' && *it <= '9') {
        indent_size = *it - '0';
        ++it;
      }
    }
    if (it != end && *it != '}') {
      throw std::format_error("invalid format for cass::Json");
    }
    return it;
  }

  template <typename FormatContext>
  auto format(const cass::Json &json, FormatContext &ctx) const {
    return json.format_to(ctx.out(), indent_size, 0);
  }
};