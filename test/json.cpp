#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <format>
#include <fstream>
#include <sstream>
#include <string>

import cass.json;

using cass::Json;

namespace {

Json parse(const std::string &input) {
  INFO("input: " << input);
  auto result = Json::string(input);
  REQUIRE(result.has_value());
  return *result;
}

bool rejects(const std::string &input) {
  INFO("input: " << input);
  return !Json::string(input).has_value();
}

} // namespace

TEST_CASE("escalares") {
  REQUIRE(parse("null").isNull());
  REQUIRE(parse("true").get<bool>() == true);
  REQUIRE(parse("false").get<bool>() == false); // antes devolvía true
  REQUIRE(parse("0").isInt());
  REQUIRE(parse("42").get<int>() == 42);
  REQUIRE(parse("-42").get<int>() == -42);
  REQUIRE(parse("3.5").isDouble());
  REQUIRE(parse("3.5").get<double>() == 3.5);
  REQUIRE(parse("-0.25").get<double>() == -0.25);
  REQUIRE(parse("1e3").get<double>() == 1000.0); // antes valía 1
  REQUIRE(parse("-2.5e-1").get<double>() == -0.25);
  REQUIRE(parse("\"hola\"").get<std::string>() == "hola");
  REQUIRE(parse("\"\"").get<std::string>().empty());
}

TEST_CASE("arrays") {
  REQUIRE(parse("[]").isArray());
  REQUIRE(parse("[]").size() == 0); // antes producía [null]
  REQUIRE(std::format("{:c}", parse("[]")) == "[]");
  REQUIRE(parse("[1,2,3]").size() == 3);
  REQUIRE(parse("[1,2,3]")[1].get<int>() == 2);
  REQUIRE(parse("[[]]").size() == 1);
  REQUIRE(parse("[[]]")[0].size() == 0);
  REQUIRE(parse("[[1],2]")[0][0].get<int>() == 1);
}

TEST_CASE("objetos") {
  REQUIRE(parse("{}").size() == 0);
  REQUIRE(std::format("{:c}", parse("{}")) == "{}");

  auto doc = parse(R"({"a":1,"b":"x"})");
  REQUIRE(doc.size() == 2);
  REQUIRE(doc["a"].get<int>() == 1);
  REQUIRE(doc["b"].get<std::string>() == "x");
  REQUIRE(parse(R"({"a":{"b":[1,2]}})")["a"]["b"][1].get<int>() == 2);
}

TEST_CASE("escapes") {
  REQUIRE(parse(R"("a\tb")").get<std::string>() == "a\tb");
  REQUIRE(parse(R"("a\nb")").get<std::string>() == "a\nb");
  REQUIRE(parse(R"("\"\\\/\b\f\r")").get<std::string>() == "\"\\/\b\f\r");
  REQUIRE(parse(R"("\u0041")").get<std::string>() == "A");
  REQUIRE(parse(R"("\u00e9")").get<std::string>() == "\xC3\xA9");
  REQUIRE(parse(R"("\uD83D\uDE00")").get<std::string>() == "\xF0\x9F\x98\x80");

  auto doc = parse(R"({"a\tb":1})");
  REQUIRE(doc.size() == 1);
  REQUIRE(doc["a\tb"].get<int>() == 1);
}

TEST_CASE("entradas inválidas") {
  REQUIRE(rejects(""));
  REQUIRE(rejects("   "));
  REQUIRE(rejects("{not json"));
  REQUIRE(rejects("[1,]"));
  REQUIRE(rejects("[1 2]"));
  REQUIRE(rejects("[,]"));
  REQUIRE(rejects("["));
  REQUIRE(rejects(R"({"a":})"));
  REQUIRE(rejects(R"({"a":1,})"));
  REQUIRE(rejects("\"sin cerrar"));
  REQUIRE(rejects("tru"));
  REQUIRE(rejects("-"));

  auto bad = Json::string("{not json");
  REQUIRE(!bad.has_value());
  REQUIRE(bad.error().starts_with("cass::Json::string::Invalid json. Error at line "));
}

TEST_CASE("acceso y errores de tipo") {
  auto doc = parse(R"({"a":[1,2],"b":"x"})");

  REQUIRE(doc["a"].size() == 2);
  REQUIRE_THROWS_AS(doc["b"].size(), cass::json_error);
  REQUIRE_THROWS_AS(doc["b"].get<int>(), cass::json_error);
  REQUIRE_THROWS_AS(doc["a"].get<std::string>(), cass::json_error);
  REQUIRE_THROWS_AS(doc["a"][9], cass::json_error);

  const Json &cdoc = doc;
  REQUIRE_THROWS_AS(cdoc["no_existe"], cass::json_error);
}

TEST_CASE("formato") {
  auto doc = parse(R"({"a":1})");

  REQUIRE(std::format("{:c}", doc) == R"({"a":1})");
  REQUIRE(std::format("{}", doc) == "{\n  \"a\": 1\n}");
  REQUIRE(std::format("{:0}", doc) == "{\n\"a\": 1\n}");
  REQUIRE(std::format("{:c}", parse("false")) == "false");

  std::ostringstream os;
  os << doc;
  REQUIRE(os.str() == R"({"a":1})");
}

TEST_CASE("initializer_list y file") {
  Json built = {Json(cass::JsonArray{Json("key"), Json(7)})};
  REQUIRE(built.isObject());
  REQUIRE(built["key"].get<int>() == 7);

  Json as_array = {Json(1), Json(2), Json(3)};
  REQUIRE(as_array.isArray());
  REQUIRE(as_array.size() == 3);

  const auto path =
      std::filesystem::temp_directory_path() / "cass_json_test.json";
  {
    std::ofstream out(path);
    out << R"({"ok": true, "n": 2.5})";
  }

  auto file = Json::file(path);
  REQUIRE(file.has_value());
  REQUIRE((*file)["ok"].get<bool>() == true);
  REQUIRE((*file)["n"].get<double>() == 2.5);

  std::filesystem::remove(path);
  REQUIRE(!Json::file("no_existe_este_archivo.json").has_value());
}
