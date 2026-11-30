#pragma once
// RouteOpt - Capa de datos: ubicaciones (RF01, RF02)
#include <string>

struct Location {
    int id = 0;              // 0 = centro de distribucion, 1..n = clientes
    std::string nombre;
    double x = 0.0, y = 0.0; // coordenadas en km
};
