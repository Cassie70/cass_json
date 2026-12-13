module;

#include <cstddef>
#include <expected>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

module cass.json;

import cass.json.lexer;
import cass.json.parser;

namespace cass {

Json::Json(std::initializer_list<Json> init) {
  bool object = true;
  JsonObject obj;

  for (const Json &element : init) {
    if (!element.isArray() || element.size() != 2 || !element[0].isString()) {
      object = false;
      break;
    }
    obj[element[0].get<std::string>()] = element[1];
  }

  if (object) {
    data = std::move(obj);
  } else {
    data = JsonArray(init);
  }
}

std::expected<cass::Json, std::string>
cass::Json::string(std::string_view json) {
  cass::json::Lexer lexer;
  try {
    for (char c : json) {
      lexer.tokenize(c);
    }
    lexer.end();
    /*
    for (const auto &t : lexer.tokens) {
      std::cout << t << std::endl;
    }
    */
    json::Parser parser(lexer.tokens);
    return parser.parse();

  } catch (const json::parser_error &e) {
    return std::unexpected("cass::Json::string::Invalid json. Error at line " +
                           std::to_string(e.getLine()) + ": " + e.what());
  } catch (const json::lexical_error &e) {
    return std::unexpected("cass::Json::string::Invalid json. Error at line " +
                           std::to_string(e.getLine()) + ": " + e.what());
  } catch (const std::exception &e) {
    return std::unexpected("cass::Json::string::Invalid json. " +
                           std::string(e.what()));
  }
}

std::expected<Json, std::string> Json::file(const std::filesystem::path &path) {
  std::ifstream file(path);

  if (!file.is_open()) {
    return std::unexpected("cass::Json::file::File couldn't be opened: " +
                           path.string());
  }

  cass::json::Lexer lexer;
  try {
    char c;

    while (file.get(c)) {
      lexer.tokenize(c);
    }

    lexer.end();
    /*
    for (const auto &t : lexer.tokens) {
      std::cout << t << std::endl;
    }
    */
    json::Parser parser(lexer.tokens);

    return parser.parse();

  } catch (const json::parser_error &e) {
    return std::unexpected("cass::Json::file::Invalid json. Error at line " +
                           std::to_string(e.getLine()) + ": " + e.what());
  } catch (const json::lexical_error &e) {
    return std::unexpected("cass::Json::file::Invalid json. Error at line " +
                           std::to_string(e.getLine()) + ": " + e.what());
  } catch (const std::exception &e) {
    return std::unexpected("cass::Json::file::Invalid json. " +
                           std::string(e.what()));
  }
}

size_t Json::size() const {
  if (const auto *arr = std::get_if<JsonArray>(&data))
    return arr->size();
  if (const auto *obj = std::get_if<JsonObject>(&data))
    return obj->size();
  throw json_error("size() called on non-array/object Json");
}

Json &Json::operator[](size_t index) {
  if (auto *arr = std::get_if<JsonArray>(&data)) {
    if (index >= arr->size())
      throw json_error("Index out of bounds");
    return (*arr)[index];
  }
  throw json_error("Not an array");
}

const Json &Json::operator[](size_t index) const {
  if (const auto *arr = std::get_if<JsonArray>(&data)) {
    if (index >= arr->size())
      throw json_error("Index out of bounds");
    return (*arr)[index];
  }
  throw json_error("Not an array");
}

Json &Json::operator[](int index) {
  return operator[](static_cast<size_t>(index));
}

const Json &Json::operator[](int index) const {
  return operator[](static_cast<size_t>(index));
}

Json &Json::operator[](const std::string &key) {
  if (auto *obj = std::get_if<JsonObject>(&data)) {
    return (*obj)[key];
  }
  throw json_error("Not an object");
}

const Json &Json::operator[](const std::string &key) const {
  if (const auto *obj = std::get_if<JsonObject>(&data)) {
    auto it = obj->find(key);
    if (it == obj->end())
      throw json_error("Key not found");
    return it->second;
  }
  throw json_error("Not an object");
}

Json &Json::operator[](const char *key) { return operator[](std::string(key)); }

const Json &Json::operator[](const char *key) const {
  return operator[](std::string(key));
}

} // namespace cass
