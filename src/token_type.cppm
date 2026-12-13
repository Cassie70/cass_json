export module cass.json.token_type;

export namespace cass::json {

enum class TokenType {
  // RESERVED WORDS
  TRUE,
  FALSE,
  NUL,
  // SYMBOLS
  LEFT_BRACKET,
  RIGHT_BRACKET,
  COMMA,
  COLON,
  LEFT_BRACE,
  RIGHT_BRACE,
  //
  STRING,
  NUMBER_INT,
  NUMBER_FLOAT,
  //
  EOFI
};

} // namespace cass::json
