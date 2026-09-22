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

  if (!result) {
    std::cerr << result.error() << std::endl;
    return -1;
  }

  auto json = *result;

  std::cout << json.get<float>() + 2 << std::endl;

  return 0;
}