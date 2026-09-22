#include <algorithm>
#include <cctype>
#include <map>
#include <string>
#include <vector>

#include "lexer.hpp"
#include "tokenType.hpp"

namespace cass::json {

Lexer::Lexer() {
  int initialSize = tokens.size();
  state = State::READ_CHAR;
  previusState = state;
  lexeme = "";
  i = 0;
  line = 1;
}

void Lexer::nextState(State state) {
  this->state = state;
  lexeme += c;
}

void Lexer::addTokenAndReset(TokenType token) {
  tokens.emplace_back(token, lexeme, line);
  lexeme.clear();
  state = State::READ_CHAR;
}

void Lexer::throwLexicalError(const std::string &message, int position,
                              char character) {
  throw lexical_error("cass::json::lexical_error::" + message +
                          " at position: " + std::to_string(position) +
                          " but found '" + std::string(1, character) + "'",
                      line);
}

void Lexer::tokenize(char c) {
  this->c = c;

  switch (state) {

  case State::READ_CHAR: {

    if (c == '\n') {
      line++;
      return;
    }

    if (std::ranges::contains(ws, c)) {
      return;
    }

    auto it = symbols.find(c);

    if (it != symbols.end()) {
      tokens.emplace_back(it->second, std::string(1, c), line);
      break;
    }

    switch (c) {
    case '"':
      state = State::STRING;
      break;
    case '-':
      nextState(State::NEGATIVE_NUMBER);
      break;
    case '0':
      nextState(State::FRACTION);
      break;
    default:
      if (std::isdigit(c)) {
        nextState(State::NUMBER);
      } else if (std::isalpha(c)) {
        nextState(State::RESERVED_WORD);
      } else {
        throwLexicalError("Invalid character.", i, c);
      }
      break;
    }

    break;
  }

  case State::STRING: {
    if (c == '\\') {
      nextState(State::ESCAPED);
    } else if (c == '"') {
      addTokenAndReset(TokenType::STRING);
    } else if (static_cast<unsigned char>(c) < 0x20) {
      throwLexicalError("Unescaped control character in string.", i, c);
    } else {
      nextState(State::STRING);
    }
    break;
  }

  case State::NUMBER: {
    if (std::isdigit(c)) {
      nextState(State::NUMBER);
    } else if (c == '.') {
      nextState(State::FRACTION_NUMBER);
    } else if (c == 'e' || c == 'E') {
      previusState = state;
      nextState(State::EXPONENT);
    } else {
      addTokenAndReset(TokenType::NUMBER_INT);
      tokenize(c);
    }
    break;
  }

  case State::NEGATIVE_NUMBER: {
    if (c == '0') {
      nextState(State::FRACTION);
    } else if (std::isdigit(c)) {
      nextState(State::NUMBER);
    } else {
      throwLexicalError("Expected a number.", i, c);
    }
    break;
  }

  case State::FRACTION: {
    if (c == '.') {
      nextState(State::FRACTION_NUMBER);
    } else {
      addTokenAndReset(TokenType::NUMBER_FLOAT);
      tokenize(c);
    }
    break;
  }
  case State::FRACTION_NUMBER: {
    if (std::isdigit(c)) {
      nextState(State::FRACTION_NUMBER);
    } else if (c == 'e' || c == 'E') {
      previusState = state;
      nextState(State::EXPONENT);
    } else {
      addTokenAndReset(TokenType::NUMBER_FLOAT);
      tokenize(c);
    }
    break;
  }

  case State::EXPONENT: {
    if (c == '+' || c == '-') {
      nextState(State::EXPONENT_SIGN);
    } else if (std::isdigit(c)) {
      nextState(State::EXPONENT_NUMBER);
    } else {
      throwLexicalError("Expected a number or +/-.", i, c);
    }
    break;
  }

  case State::EXPONENT_NUMBER: {
    if (std::isdigit(c)) {
      nextState(State::EXPONENT_NUMBER);
    } else {
      if (previusState == State::FRACTION_NUMBER) {
        addTokenAndReset(TokenType::NUMBER_FLOAT);
      } else {
        addTokenAndReset(TokenType::NUMBER_INT);
      }

      tokenize(c);
    }
    break;
  }

  case State::ESCAPED: {
    if (std::ranges::contains(escaped, c)) {
      if (c == 'u') {
        nextState(State::ESCAPED_HEX1);
      } else {
        nextState(State::STRING);
      }
    } else {
      throwLexicalError("Expected an escaped character.", i, c);
    }
    break;
  }

  case State::RESERVED_WORD: {
    if (std::isalpha(c)) {
      nextState(State::RESERVED_WORD);
    } else {
      auto it = reservedWords.find(lexeme);
      if (it != reservedWords.end()) {
        addTokenAndReset(it->second);
        tokenize(c);
      } else {
        throw lexical_error("cass::json::lexical_error::Invalid Token '" +
                                std::string(1, c) +
                                "'. at position: " + std::to_string(i),
                            line);
      }
    }
    break;
  }

  case State::ESCAPED_HEX1: {
    if (std::isxdigit(c)) {
      nextState(State::ESCAPED_HEX2);
    } else {
      throwLexicalError("Expected an hex value.", i, c);
    }
    break;
  }

  case State::ESCAPED_HEX2: {
    if (std::isxdigit(c)) {
      nextState(State::ESCAPED_HEX3);
    } else {
      throwLexicalError("Expected an hex value.", i, c);
    }
    break;
  }
  case State::ESCAPED_HEX3: {
    if (std::isxdigit(c)) {
      nextState(State::ESCAPED_HEX4);
    } else {
      throwLexicalError("Expected an hex value.", i, c);
    }
    break;
  }
  case State::ESCAPED_HEX4: {
    if (std::isxdigit(c)) {
      nextState(State::STRING);
    } else {
      throwLexicalError("Expected an hex value.", i, c);
    }
    break;
  }

  case State::EXPONENT_SIGN: {
    if (std::isdigit(c)) {
      nextState(State::EXPONENT_NUMBER);
    } else {
      throwLexicalError("Expected a number.", i, c);
    }
    break;
  }

  default:
    throw lexical_error("cass::json::lexical_error::Invalid State'" +
                            std::string(1, c) +
                            "'. at position: " + std::to_string(i),
                        line);
    break;
  }

  i++;
}

void Lexer::end() {
  switch (state) {
  case State::READ_CHAR:
    break;
  case State::NUMBER:
    addTokenAndReset(TokenType::NUMBER_INT);
    break;
  case State::FRACTION:
    // Cero (o -0) sin punto decimal
    addTokenAndReset(TokenType::NUMBER_INT);
    break;
  case State::FRACTION_NUMBER:
    if (!lexeme.empty() && lexeme.back() == '.') {
      throwLexicalError("Expected digit after decimal point.", i, '.');
    }
    addTokenAndReset(TokenType::NUMBER_FLOAT);
    break;
  case State::EXPONENT_NUMBER:
    if (previusState == State::FRACTION_NUMBER) {
      addTokenAndReset(TokenType::NUMBER_FLOAT);
    } else {
      addTokenAndReset(TokenType::NUMBER_INT);
    }
    break;
  case State::RESERVED_WORD: {
    auto it = reservedWords.find(lexeme);
    if (it != reservedWords.end()) {
      addTokenAndReset(it->second);
    } else {
      throw lexical_error("cass::json::lexical_error::Invalid Token '" +
                              lexeme + "'. at position: " + std::to_string(i),
                          line);
    }
    break;
  }
  case State::STRING:
    throw lexical_error(
        "cass::json::lexical_error::Unterminated string at position: " +
            std::to_string(i),
        line);
  case State::NEGATIVE_NUMBER:
    throw lexical_error(
        "cass::json::lexical_error::Expected a number after '-' at position: " +
            std::to_string(i),
        line);
  case State::EXPONENT:
  case State::EXPONENT_SIGN:
    throw lexical_error(
        "cass::json::lexical_error::Expected exponent number at position: " +
            std::to_string(i),
        line);
  case State::ESCAPED:
  case State::ESCAPED_HEX1:
  case State::ESCAPED_HEX2:
  case State::ESCAPED_HEX3:
  case State::ESCAPED_HEX4:
    throw lexical_error(
        "cass::json::lexical_error::Unfinished escape sequence at position: " +
            std::to_string(i),
        line);
  default:
    throw lexical_error(
        "cass::json::lexical_error::Unexpected end of input at position: " +
            std::to_string(i),
        line);
  }
  tokens.emplace_back(TokenType::EOFI, "", line);
}

}; // namespace cass::json