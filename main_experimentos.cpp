#include "exactos.hpp"
#include "medicion.hpp"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <algorithm>
#include <cmath>

static double mediana(std::vector<double> v) {
    if (v.empty()) return 0.0;
    std::sort(v.begin(), v.end());
    size_t m = v.size() / 2;
    return (v.size() % 2 == 0) ? (v[m - 1] + v[m]) / 2.0 : v[m];
}

int main() {
    std::ofstream csv("resultados_routeopt.csv");
    csv << "escenario,n,semilla,algoritmo,costo,tiempo_mediana_ms,memoria_kb,operaciones,desviacion_pct,completado\n";
    std::cout << std::fixed << std::setprecision(3);

    for (int n : {5, 8, 10}) {
        for (unsigned s = 101; s <= 110; ++s) {
            Grafo g = Grafo::desdeInstancia(generarUniforme(n, s));
            Resultado rHK = medirEjecucion("Held-Karp", g, [](const Grafo& gr) { return heldKarp(gr); });
            double opt = rHK.costo;

            std::vector<double> tBB;
            Resultado rBB;
            for (int rep = 0; rep < 5; ++rep) {
                rBB = medirEjecucion("BranchAndBound", g, [](const Grafo& gr) {
                    return branchAndBound(gr, 60.0).solucion;
                }, opt);
                tBB.push_back(rBB.tiempo_ms);
            }
            rBB.tiempo_ms = mediana(tBB);

            Resultado rMST = medirEjecucion("MST+DFS", g, [](const Grafo& gr) { return mstConDFS(gr); }, opt);
            Resultado rNN  = medirEjecucion("NearestNeighbor", g, [](const Grafo& gr) { return nearestNeighbor(gr); }, opt);

            for (const auto& r : {rBB, rHK, rMST, rNN}) {
                csv << "Uniforme," << n << "," << s << "," << r.algoritmo << ","
                    << r.costo << "," << r.tiempo_ms << "," << r.memoria_kb << ","
                    << r.operaciones << "," << r.desviacion_pct << "," << r.completado << "\n";
            }
        }
    }

    for (int n : {12, 15, 18, 20}) {
        for (unsigned s = 101; s <= 110; ++s) {
            Grafo g = Grafo::desdeInstancia(generarUniforme(n, s));
            Resultado rHK = medirEjecucion("Held-Karp", g, [](const Grafo& gr) { return heldKarp(gr); });
            double opt = rHK.costo;

            Resultado rBB = medirEjecucion("BranchAndBound", g, [](const Grafo& gr) {
                return branchAndBound(gr, 60.0).solucion;
            }, opt);
            Resultado rMST = medirEjecucion("MST+DFS", g, [](const Grafo& gr) { return mstConDFS(gr); }, opt);
            Resultado rNN  = medirEjecucion("NearestNeighbor", g, [](const Grafo& gr) { return nearestNeighbor(gr); }, opt);

            for (const auto& r : {rBB, rHK, rMST, rNN}) {
                csv << "Uniforme," << n << "," << s << "," << r.algoritmo << ","
                    << r.costo << "," << r.tiempo_ms << "," << r.memoria_kb << ","
                    << r.operaciones << "," << r.desviacion_pct << "," << r.completado << "\n";
            }
        }
    }

    for (int n : {50, 100, 200, 500, 1000}) {
        for (unsigned s = 101; s <= 110; ++s) {
            Grafo g = Grafo::desdeInstancia(generarUniforme(n, s));
            SalidaRuta salMST = mstConDFS(g);
            SalidaRuta salNN  = nearestNeighbor(g);
            double ref = std::min(salMST.costo, salNN.costo);

            Resultado rMST = medirEjecucion("MST+DFS", g, [](const Grafo& gr) { return mstConDFS(gr); }, ref);
            Resultado rNN  = medirEjecucion("NearestNeighbor", g, [](const Grafo& gr) { return nearestNeighbor(gr); }, ref);

            for (const auto& r : {rMST, rNN}) {
                csv << "Uniforme," << n << "," << s << "," << r.algoritmo << ","
                    << r.costo << "," << r.tiempo_ms << "," << r.memoria_kb << ","
                    << r.operaciones << "," << r.desviacion_pct << "," << r.completado << "\n";
            }
        }
    }

    std::cout << "Experimentos completados. Resultados exportados a resultados_routeopt.csv\n";
    return 0;
}
