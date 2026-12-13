module;

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

module cass.json.parser;

import cass.json;
import cass.json.token;
import cass.json.token_type;

namespace cass::json {

namespace {

int hexDigit(char c) {
  if (c >= '0' && c <= '9')
    return c - '0';
  if (c >= 'a' && c <= 'f')
    return c - 'a' + 10;
  if (c >= 'A' && c <= 'F')
    return c - 'A' + 10;
  return 0;
}

void appendUtf8(std::string &out, char32_t cp) {
  if (cp <= 0x7F) {
    out += static_cast<char>(cp);
  } else if (cp <= 0x7FF) {
    out += static_cast<char>(0xC0 | (cp >> 6));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  } else if (cp <= 0xFFFF) {
    out += static_cast<char>(0xE0 | (cp >> 12));
    out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  } else {
    out += static_cast<char>(0xF0 | (cp >> 18));
    out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
    out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  }
}

// Convierte el contenido crudo de un literal de cadena (ya validado por el
// lexer) a UTF-8, resolviendo los escapes de JSON.
std::string unescape(std::string_view raw) {
  std::string out;
  out.reserve(raw.size());

  for (size_t i = 0; i < raw.size(); ++i) {
    if (raw[i] != '\\' || i + 1 == raw.size()) {
      out += raw[i];
      continue;
    }

    switch (raw[++i]) {
    case '"':
      out += '"';
      break;
    case '\\':
      out += '\\';
      break;
    case '/':
      out += '/';
      break;
    case 'b':
      out += '\b';
      break;
    case 'f':
      out += '\f';
      break;
    case 'n':
      out += '\n';
      break;
    case 'r':
      out += '\r';
      break;
    case 't':
      out += '\t';
      break;
    case 'u': {
      char32_t cp = 0;
      for (int k = 0; k < 4 && i + 1 < raw.size(); ++k) {
        cp = (cp << 4) | static_cast<char32_t>(hexDigit(raw[++i]));
      }

      // Par de subrogados UTF-16 (\uD800-\uDBFF + \uDC00-\uDFFF).
      if (cp >= 0xD800 && cp <= 0xDBFF && i + 6 < raw.size() &&
          raw[i + 1] == '\\' && raw[i + 2] == 'u') {
        char32_t low = 0;
        size_t j = i + 3;
        for (int k = 0; k < 4; ++k, ++j) {
          low = (low << 4) | static_cast<char32_t>(hexDigit(raw[j]));
        }
        if (low >= 0xDC00 && low <= 0xDFFF) {
          cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
          i += 6;
        }
      }

      if (cp >= 0xD800 && cp <= 0xDFFF) {
        cp = 0xFFFD; // subrogado suelto: carácter de reemplazo
      }
      appendUtf8(out, cp);
      break;
    }
    default:
      // El lexer ya rechaza cualquier otro escape.
      out += raw[i];
      break;
    }
  }

  return out;
}

} // namespace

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
    return Json(unescape(value));
    break;
  case TokenType::NUMBER_INT:
    match(TokenType::NUMBER_INT);
    return Json(std::stoll(value));
    break;
  case TokenType::NUMBER_FLOAT:
    match(TokenType::NUMBER_FLOAT);
    return Json(std::stod(value));
    break;
  case TokenType::TRUE:
    match(TokenType::TRUE);
    return Json(true);
    break;
  case TokenType::FALSE:
    match(TokenType::FALSE);
    return Json(false);
    break;
  case TokenType::NUL:
    match(TokenType::NUL);
    return Json();
    break;
  default:
    throw parser_error(
        "cass::json::parser_error::Unexpected token. Expected a value but "
        "found '" +
            std::string(Token::tokenTypeToString(type)) + "'.",
        current().getLine());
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

  auto value = unescape(current().getLexeme());
  object[value] = member();

  while (current().getType() == TokenType::COMMA) {
    match(TokenType::COMMA);
    value = unescape(current().getLexeme());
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
  if (current().getType() == TokenType::RIGHT_BRACE) {
    return Json(std::move(array));
  }

  array.push_back(element());

  while (current().getType() == TokenType::COMMA) {
    match(TokenType::COMMA);
    array.push_back(element());
  }

  return Json(std::move(array));
}

} // namespace cass::json
