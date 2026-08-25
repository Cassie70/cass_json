#include <cass/json.hpp>
#include <iostream>
#include <ostream>
#include <print>
#include <windows.h>

int main() {
  SetConsoleOutputCP(CP_UTF8);
  SetConsoleCP(CP_UTF8);

  auto result = cass::Json::file("../../json.json");

  if (result) {
    auto json = *result;
    auto chicha = json["hola"]["cara"]["de"]["bola"];

    std::print("{}", json["hola"]["cara"]["de"]["bola"]);
  } else {
    std::cerr << result.error() << std::endl;
  }

  return 0;
}