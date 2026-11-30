#pragma once
// RouteOpt - Integracion de datos: carga desde CSV y generador con semilla (RF01, RF02, RNF04)
#include "location.hpp"
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <random>
#include <stdexcept>
#include <cmath>

struct Instancia {
    std::vector<Location> ubicaciones; // indice 0 = centro
    unsigned semilla = 0;              // 0 si viene de archivo
    std::string origen;                // "csv:<ruta>" o "generada"

    int n() const { return static_cast<int>(ubicaciones.size()) - 1; } // clientes sin contar el centro
};

// Formato CSV: id,nombre,x,y  (primera linea = encabezado; la fila con id 0 es el centro)
inline Instancia cargarCSV(const std::string& ruta) {
    std::ifstream f(ruta);
    if (!f) throw std::runtime_error("No se pudo abrir el archivo: " + ruta);

    Instancia inst;
    inst.origen = "csv:" + ruta;
    std::string linea;
    std::getline(f, linea); // encabezado
    int nlinea = 1;
    while (std::getline(f, linea)) {
        ++nlinea;
        if (linea.empty() || linea == "\r") continue;
        std::stringstream ss(linea);
        std::string campo;
        Location loc;
        try {
            std::getline(ss, campo, ','); loc.id = std::stoi(campo);
            std::getline(ss, loc.nombre, ',');
            std::getline(ss, campo, ','); loc.x = std::stod(campo);
            std::getline(ss, campo, ','); loc.y = std::stod(campo);
        } catch (const std::exception&) {
            throw std::runtime_error("Linea " + std::to_string(nlinea) + " mal formada: " + linea);
        }
        inst.ubicaciones.push_back(loc);
    }
    if (inst.ubicaciones.empty()) throw std::runtime_error("El archivo no contiene ubicaciones");
    // los ids deben ser consecutivos desde 0 y el 0 es el centro
    for (size_t i = 0; i < inst.ubicaciones.size(); ++i)
        if (inst.ubicaciones[i].id != static_cast<int>(i))
            throw std::runtime_error("Los ids deben ser consecutivos desde 0 (fila " + std::to_string(i) + ")");
    return inst;
}

// Generador uniforme: coordenadas enteras en una cuadricula size x size, centro en (size/2, size/2).
inline Instancia generarUniforme(int n, unsigned semilla, int size = 100) {
    Instancia inst;
    inst.semilla = semilla;
    inst.origen = "generada";
    std::mt19937 gen(semilla);
    std::uniform_int_distribution<int> d(0, size);
    inst.ubicaciones.push_back({0, "Centro", size / 2.0, size / 2.0});
    for (int i = 1; i <= n; ++i)
        inst.ubicaciones.push_back({i, "Cliente" + std::to_string(i),
                                    static_cast<double>(d(gen)), static_cast<double>(d(gen))});
    return inst;
}

// Generador con clientes agrupados en k zonas (escenario del plan experimental).
inline Instancia generarAgrupada(int n, unsigned semilla, int zonas = 3, int size = 100, double radio = 8.0) {
    Instancia inst;
    inst.semilla = semilla;
    inst.origen = "generada";
    std::mt19937 gen(semilla);
    std::uniform_int_distribution<int> centro(10, size - 10);
    std::normal_distribution<double> ruido(0.0, radio / 2.0);
    std::vector<std::pair<int,int>> c;
    for (int z = 0; z < zonas; ++z) c.push_back({centro(gen), centro(gen)});
    inst.ubicaciones.push_back({0, "Centro", size / 2.0, size / 2.0});
    std::uniform_int_distribution<int> zona(0, zonas - 1);
    for (int i = 1; i <= n; ++i) {
        auto [cx, cy] = c[zona(gen)];
        double x = std::min<double>(size, std::max<double>(0, std::round(cx + ruido(gen))));
        double y = std::min<double>(size, std::max<double>(0, std::round(cy + ruido(gen))));
        inst.ubicaciones.push_back({i, "Cliente" + std::to_string(i), x, y});
    }
    return inst;
}
