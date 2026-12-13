module;

#include <stdexcept>
#include <string>
#include <vector>

export module cass.json.parser;

import cass.json;
import cass.json.token;
import cass.json.token_type;

export namespace cass::json {

class parser_error : public std::runtime_error {
  int line;

public:
  parser_error(const std::string &message, int line = 0)
      : std::runtime_error(message), line(line) {}
  int getLine() const { return line; }
};

class Parser {
private:
  int i = 0;
  bool hasErrosrs = false;
  const std::vector<Token> &tokens;

  const Token &current() const { return tokens[i]; }
  const Token &advance() { return tokens[i++]; }
  const Token &previous() const {
    if (i == 0) {
      return tokens[i];
    }
    return tokens[i - 1];
  }

public:
  Parser(const std::vector<Token> &tokens) : tokens(tokens) {}

  Json parse();

private:
  void match(TokenType tt);

  Json json();
  Json element();
  Json object();
  Json members();
  Json array();
  Json member();
  Json elements();
};

} // namespace cass::json
