#include <cass/json.hpp>
#include <iostream>
#include <ostream>
#include <windows.h>

#include "cass/json.hpp"
#include <iostream>

int main() {

  SetConsoleOutputCP(CP_UTF8);
  SetConsoleCP(CP_UTF8);

  auto result = cass::Json::file("../../json.json");

  if (result) {

    auto json = *result;

  } else {

    std::cerr << result.error() << std::endl;
  }

  return 0;
}