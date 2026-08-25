#include <cass/json.hpp>
#include <iostream>
#include <print>
#include <windows.h>

int main() {
  SetConsoleOutputCP(CP_UTF8);
  SetConsoleCP(CP_UTF8);

  try {
    cass::Json json = cass::Json::fromString(
        R"({
      "nombre": "Cass",
      "apellido": "Casillas",
      "estatura": 1.77,
      "edad": 22,
      "chicha": 2e025,
      "hola": -2.e-10,
      "hobbies": ["programar", "leer"]
    })");

    std::cout << "Impresion completa (std::cout):\n" << json << "\n\n";

    // Si necesitas guardarlo en un std::string (por ejemplo, para mandarlo por
    // la red):
    std::string string_para_red = std::format("{:c}", json);
    std::cout << "String guardado en variable:\n" << string_para_red << "\n\n";

    std::string nombre = json["nombre"].get<std::string>();
    int edad = json["edad"].get<int>();
    std::string primer_hobby = json["hobbies"][0].get<std::string>();

    std::print("Acceso por [] y get<T>():\n");
    std::print("Nombre: {}\n", nombre);
    std::print("Edad: {}\n", edad);
    std::print("Primer hobby: {}\n", primer_hobby);

    json["edad"] = 23;

    std::print("{}", json);

  } catch (const cass::json_error &e) {
    cass::Json::printException(e);
  }

  return 0;
}