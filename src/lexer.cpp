#include <algorithm>
#include <cctype>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "lexer.hpp"
#include "token.hpp"
#include "tokenType.hpp"

namespace cass::json {

void Lexer::nextState(State state) {
  this->state = state;
  lexeme += c;
}

void Lexer::addTokenAndReset(TokenType token) {
  tokens.emplace_back(token, lexeme);
  lexeme.clear();
  state = State::READ_CHAR;
}

void Lexer::throwLexicalError(const std::string &message, int position,
                              char character) {
  throw lexical_error("cass::json::lexical_error::" + message +
                      " at position: " + std::to_string(position) +
                      " but found '" + std::string(1, character) + "'");
}

void Lexer::tokenLine(std::string line, int lineNumber) {
  int initialSize = tokens.size();
  state = State::READ_CHAR;
  previusState = state;
  lexeme = "";

  for (int i = 0; i < line.size(); i++) {

    c = line[i];

    switch (state) {

    case State::READ_CHAR: {

      if (std::ranges::contains(ws, c)) {
        continue;
      }

      auto it = symbols.find(c);

      if (it != symbols.end()) {
        tokens.emplace_back(it->second, std::string(1, c));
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
        state = State::READ_CHAR;
        tokens.emplace_back(TokenType::STRING, lexeme);
        lexeme.clear();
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
        i--;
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
        i--;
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
        i--;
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

        i--;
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
          i--;
        } else {
          throw std::runtime_error("Invalid token: " + lexeme);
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
    }
  }

  switch (state) {
  case State::ESCAPED:
  case State::ESCAPED_HEX1:
  case State::ESCAPED_HEX2:
  case State::ESCAPED_HEX3:
  case State::ESCAPED_HEX4:
    throw std::runtime_error(
        "Unterminated string literal at the end of the line");

  case State::EXPONENT_SIGN:
    throw std::runtime_error("Invalid token in the line: " + lexeme);

  case State::NUMBER:
    addTokenAndReset(TokenType::NUMBER_INT);
    break;
  case State::FRACTION_NUMBER:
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
      tokens.emplace_back(it->second, lexeme);
    } else {
      throw std::runtime_error("Invalid token in the line: " + lexeme);
    }
    break;
  }

  case State::READ_CHAR:
    break;

  default:
    throw std::runtime_error("Invalid State.");
  }

  for (int j = initialSize; j < tokens.size(); j++) {
    tokens[j].setLine(lineNumber);
  }
}
}; // namespace cass::json