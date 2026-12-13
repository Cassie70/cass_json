module;

#include <map>
#include <stdexcept>
#include <string>
#include <vector>

export module cass.json.lexer;

import cass.json.token;
import cass.json.token_type;

export namespace cass::json {

class lexical_error : public std::runtime_error {
private:
  int line;

public:
  lexical_error(const std::string &message, int line)
      : std::runtime_error(message), line(line) {}
  int getLine() const { return line; }
};

class Lexer {
private:
  enum class State {
    READ_CHAR,
    STRING,
    ESCAPED,
    ESCAPED_HEX1,
    ESCAPED_HEX2,
    ESCAPED_HEX3,
    ESCAPED_HEX4,
    NUMBER,
    NEGATIVE_NUMBER,
    FRACTION,
    FRACTION_NUMBER,
    EXPONENT,
    EXPONENT_SIGN,
    EXPONENT_NUMBER,
    RESERVED_WORD
  };

  std::map<char, TokenType> symbols = {
      {'{', TokenType::LEFT_BRACKET}, {'}', TokenType::RIGHT_BRACKET},
      {',', TokenType::COMMA},        {':', TokenType::COLON},
      {'[', TokenType::LEFT_BRACE},   {']', TokenType::RIGHT_BRACE}};

  std::map<std::string, TokenType> reservedWords = {{"true", TokenType::TRUE},
                                                    {"false", TokenType::FALSE},
                                                    {"null", TokenType::NUL}};

  std::vector<char> ws = {' ', '\t', '\n', '\r'};

  std::vector<char> escaped = {'"', '\\', '/', 'b', 'f', 'n', 'r', 't', 'u'};

  State state = State::READ_CHAR;
  std::string lexeme = "";
  int i = 0;
  int line = 1;
  char c;

  void nextState(State state);
  void addTokenAndReset(TokenType token);

  void throwLexicalError(const std::string &message, int position,
                         char character);

public:
  std::vector<Token> tokens = {};

  Lexer();

  void tokenize(char c);
  void end();
};

} // namespace cass::json
