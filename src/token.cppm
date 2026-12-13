module;

#include <ostream>
#include <string>
#include <string_view>
#include <unordered_map>

export module cass.json.token;

import cass.json.token_type;

export namespace cass::json {

class Token {
private:
  TokenType type;
  std::string lexeme;
  int line;

public:
  inline static const std::unordered_map<TokenType, std::string_view>
      tokenTypeNames = {{TokenType::TRUE, "TRUE"},
                        {TokenType::FALSE, "FALSE"},
                        {TokenType::NUL, "NUL"},
                        {TokenType::LEFT_BRACKET, "LEFT_BRACKET"},
                        {TokenType::RIGHT_BRACKET, "RIGHT_BRACKET"},
                        {TokenType::COMMA, "COMMA"},
                        {TokenType::COLON, "COLON"},
                        {TokenType::LEFT_BRACE, "LEFT_BRACE"},
                        {TokenType::RIGHT_BRACE, "RIGHT_BRACE"},
                        {TokenType::STRING, "STRING"},
                        {TokenType::NUMBER_INT, "NUMBER_INT"},
                        {TokenType::NUMBER_FLOAT, "NUMBER_FLOAT"},
                        {TokenType::EOFI, "EOF"}};

  static std::string_view tokenTypeToString(TokenType type) {
    auto it = tokenTypeNames.find(type);
    if (it != tokenTypeNames.end()) {
      return it->second;
    }
    return "UNKNOWN";
  }
  Token(TokenType type, std::string lexeme, int line)
      : type(type), lexeme(lexeme), line(line) {}

  const TokenType getType() const { return type; }
  int getLine() const { return line; }
  void setLine(int l) { line = l; }
  const std::string getLexeme() const { return lexeme; }

  std::string string() const {
    return std::string(tokenTypeToString(type)) + " -> " + lexeme;
  }

  friend std::ostream &operator<<(std::ostream &os, const Token &token) {
    os << token.string();
    return os;
  }
};

} // namespace cass::json
