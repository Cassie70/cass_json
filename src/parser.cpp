#include "parser.hpp"
#include <cass/json.hpp>

namespace cass::json {

void Parser::match(TokenType tt) {
  if (current().getType() == tt) {
    if (current().getType() != TokenType::EOFI) {
      advance();
      // std::cout << "Match " << current().string() << "\n";
    }
  } else {
    hasErrosrs = true;
    throw parser_error(
        "cass::json::parser_error::Unexpected token. Expected '" +
            std::string(Token::tokenTypeToString(tt)) + "' after '" +
            previous().getLexeme() + "' but found: '" + current().getLexeme() +
            "'.",
        current().getLine());
  }
}

Json Parser::parse() { return json(); }

Json Parser::json() {
  auto data = element();
  match(TokenType::EOFI);
  return data;
}

Json Parser::element() {
  auto type = current().getType();
  auto value = current().getLexeme();
  switch (type) {
  case TokenType::LEFT_BRACKET:
    return object();
    break;
  case TokenType::LEFT_BRACE:
    return array();
    break;
  case TokenType::STRING:
    match(TokenType::STRING);
    return Json(value);
    break;
  case TokenType::NUMBER_INT:
    match(TokenType::NUMBER_INT);
    return Json(std::stoll(value));
    break;
  case TokenType::NUMBER_FLOAT:
    match(TokenType::NUMBER_FLOAT);
    return Json(std::stod(value));
    break;
  case (TokenType::TRUE):
    match(TokenType::TRUE);
    return Json(value == "true");
    break;
  case (TokenType::FALSE):
    match(TokenType::FALSE);
    return Json(value == "false");
    break;
  case (TokenType::NUL):
    match(TokenType::NUL);
    return Json();
    break;
  default:
    return Json();
    break;
  }
}

Json Parser::object() {
  match(TokenType::LEFT_BRACKET);
  auto data = members();
  match(TokenType::RIGHT_BRACKET);
  return data;
}

Json Parser::members() {
  JsonObject object;
  if (current().getType() == TokenType::RIGHT_BRACKET) {
    return Json(std::move(object));
  }

  auto value = current().getLexeme();
  object[value] = member();

  while (current().getType() == TokenType::COMMA) {
    match(TokenType::COMMA);
    value = current().getLexeme();
    object[value] = member();
  }

  return Json(std::move(object));
}

Json Parser::array() {
  match(TokenType::LEFT_BRACE);
  auto data = elements();
  match(TokenType::RIGHT_BRACE);
  return data;
}

Json Parser::member() {
  match(TokenType::STRING);
  match(TokenType::COLON);
  return element();
}

Json Parser::elements() {
  JsonArray array;
  array.push_back(element());

  while (current().getType() == TokenType::COMMA) {
    match(TokenType::COMMA);
    array.push_back(element());
  }

  return Json(std::move(array));
}
}; // namespace cass::json
