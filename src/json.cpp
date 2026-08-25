#include "lexer.hpp"
#include "parser.hpp"
#include <cass/json.hpp>
#include <fstream>
#include <iostream>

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

Json Json::fromString(std::string json) {
  cass::json::Lexer lexer;

  try {
    lexer.tokenLine(json);
    lexer.tokens.emplace_back(cass::json::TokenType::EOFI, "");

    for (const auto &token : lexer.tokens) {
      std::cout << token << "\n";
    }
    std::cout << "\n";

    json::Parser parser(lexer.tokens);
    return parser.parse();
  } catch (const std::runtime_error &e) {
    std::throw_with_nested(json_error("cass_json::Invalid json."));
  }
}

Json Json::fromFile(const std::filesystem::path &path) {
  std::ifstream file(path);

  if (!file.is_open()) {
    throw json_error("cass_json::File couldn't be opened: " + path.string());
  }

  std::string line;
  cass::json::Lexer lexer;
  int i = 0;

  try {
    while (std::getline(file, line)) {
      i++;
      lexer.tokenLine(line, i);
    }

    lexer.tokens.emplace_back(cass::json::TokenType::EOFI, "");
    lexer.tokens.back().setLine(i);
    json::Parser parser(lexer.tokens);
    return parser.parse();
  } catch (const json::parser_error &e) {
    file.close();
    std::string errorMsg =
        "cass_json::Error parsing JSON at line " + std::to_string(e.getLine());
    std::throw_with_nested(json_error(errorMsg));
  } catch (const std::runtime_error &e) {
    file.close();
    std::string errorMsg =
        "cass_json::Error parsing JSON at line " + std::to_string(i);
    std::throw_with_nested(json_error(errorMsg));
  }

  file.close();
  return Json();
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