// RouteOpt - Ejecucion de un solo algoritmo sobre una instancia generada (para la demo).
// Uso: routeopt_demo ALG ESC n semilla [limite_s]
//   ALG: bb | hk | mst | nn      ESC: u (uniforme) | a (agrupada)
// Salida (texto): lineas "P,id,x,y" con las coordenadas y una linea "R,..." con el resultado.
#include "exactos.hpp"
#include "aproximacion.hpp"
#include "ruta.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>

static long picoKB() {
    long kb = 0;
    std::ifstream st("/proc/self/status");
    for (std::string l; std::getline(st, l);)
        if (l.rfind("VmHWM:", 0) == 0) kb = std::stol(l.substr(6));
    return kb;
}

int main(int argc, char** argv) {
    if (argc < 5) { std::cerr << "uso: routeopt_demo bb|hk|mst|nn u|a n semilla [limite_s]\n"; return 1; }
    std::string alg = argv[1], esc = argv[2];
    int n = std::stoi(argv[3]);
    unsigned sem = static_cast<unsigned>(std::stoul(argv[4]));
    double limite = argc > 5 ? std::stod(argv[5]) : 60.0;

    Instancia inst = esc == "a" ? generarAgrupada(n, sem) : generarUniforme(n, sem);
    Grafo g = Grafo::desdeInstancia(inst);
    for (size_t i = 0; i < inst.ubicaciones.size(); ++i)
        std::cout << "P," << i << "," << inst.ubicaciones[i].x << "," << inst.ubicaciones[i].y << "\n";

    SalidaRuta sal; bool terminado = true;
    auto t0 = std::chrono::steady_clock::now();
    if (alg == "bb") { SalidaExacta e = branchAndBound(g, limite); sal = e.solucion; terminado = e.completado; }
    else if (alg == "hk") sal = heldKarp(g);
    else if (alg == "mst") sal = mstConDFS(g);
    else sal = nearestNeighbor(g);
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();

    std::cout.precision(10);
    std::cout << "R," << alg << "," << sal.costo << "," << ms << "," << sal.operaciones << "," << picoKB() << ","
              << (terminado ? 1 : 0) << ",";
    for (size_t i = 0; i < sal.ruta.size(); ++i) std::cout << (i ? " " : "") << sal.ruta[i];
    std::cout << "\n";
    return 0;
}
