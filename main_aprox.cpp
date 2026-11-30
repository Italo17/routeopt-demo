// Pruebas de MST + DFS, Nearest Neighbor y validacion de rutas.
#include "aproximacion.hpp"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <numeric>

// Optimo por fuerza bruta (n! permutaciones). Solo para n <= 10, se usa para verificar.
static double optimoFuerzaBruta(const Grafo& g) {
    const int n = g.clientes();
    std::vector<int> perm(n);
    std::iota(perm.begin(), perm.end(), 1);
    double mejor = INF;
    do {
        double c = g.w[0][perm[0]];
        for (int i = 0; i + 1 < n; ++i) c += g.w[perm[i]][perm[i + 1]];
        c += g.w[perm[n - 1]][0];
        mejor = std::min(mejor, c);
    } while (std::next_permutation(perm.begin(), perm.end()));
    return mejor;
}

int main() {
    std::cout << std::fixed << std::setprecision(2);
    bool todoOk = true;

    // 1) Ejemplo de 4 clientes
    Instancia inst = cargarCSV("ejemplo_n4.csv");
    Grafo g = Grafo::desdeInstancia(inst);
    double pesoMST = 0;
    SalidaRuta mst = mstConDFS(g, &pesoMST);
    SalidaRuta nn = nearestNeighbor(g);
    double opt = optimoFuerzaBruta(g);
    std::cout << "== Ejemplo n=4 ==\n"
              << "Optimo (fuerza bruta): " << opt << "\n"
              << "Peso del MST         : " << pesoMST << "\n"
              << "MST+DFS : " << rutaATexto(mst.ruta) << " | costo " << mst.costo
              << " | desv " << desviacionPct(mst.costo, opt) << " % | aristas evaluadas " << mst.operaciones << "\n"
              << "Nearest : " << rutaATexto(nn.ruta) << " | costo " << nn.costo
              << " | desv " << desviacionPct(nn.costo, opt) << " % | aristas evaluadas " << nn.operaciones << "\n";
    bool cotaMST = mst.costo <= 2 * pesoMST + 1e-9;
    todoOk = todoOk && cotaMST;
    std::cout << "Cota MST+DFS: " << mst.costo << " <= 2 * " << pesoMST << " = " << 2 * pesoMST
              << (cotaMST ? "  OK" : "  FALLA") << "\n\n";

    // 2) Instancias pequenas: comparacion con el optimo
    std::cout << "== Instancias pequenas (semillas 101-110) ==\n"
              << std::setw(4) << "n" << std::setw(14) << "MST+DFS dev%" << std::setw(10) << "NN dev%"
              << std::setw(12) << "max ratio" << std::setw(15) << "rutas validas" << std::setw(10) << "ratio<=2" << "\n";
    for (int n : {5, 8, 10}) {
        double sumMst = 0, sumNn = 0, maxRatio = 0;
        bool validas = true, cota = true;
        for (unsigned s = 101; s <= 110; ++s) {
            Grafo gi = Grafo::desdeInstancia(generarUniforme(n, s));
            double o = optimoFuerzaBruta(gi);
            SalidaRuta a = mstConDFS(gi), b = nearestNeighbor(gi);
            validas = validas && rutaValida(gi, a.ruta) && rutaValida(gi, b.ruta);
            validas = validas && std::fabs(a.costo - costoRuta(gi, a.ruta)) < 1e-9;
            sumMst += desviacionPct(a.costo, o);
            sumNn += desviacionPct(b.costo, o);
            maxRatio = std::max(maxRatio, a.costo / o);
            cota = cota && a.costo <= 2 * o + 1e-9 && a.costo >= o - 1e-9 && b.costo >= o - 1e-9;
        }
        todoOk = todoOk && validas && cota;
        std::cout << std::setw(4) << n << std::setw(14) << sumMst / 10 << std::setw(10) << sumNn / 10
                  << std::setw(12) << maxRatio << std::setw(15) << (validas ? "si" : "NO")
                  << std::setw(10) << (cota ? "si" : "NO") << "\n";
    }

    // 3) Instancias grandes: referencia = mejor costo entre los dos metodos
    std::cout << "\n== Instancias grandes (semilla 101) ==\n"
              << std::setw(6) << "n" << std::setw(12) << "MST+DFS" << std::setw(12) << "NN"
              << std::setw(12) << "MST dev%" << std::setw(10) << "NN dev%" << std::setw(10) << "validas" << "\n";
    for (int n : {50, 100, 200, 500, 1000}) {
        Grafo gi = Grafo::desdeInstancia(generarUniforme(n, 101));
        SalidaRuta a = mstConDFS(gi), b = nearestNeighbor(gi);
        double mejor = std::min(a.costo, b.costo);
        bool ok = rutaValida(gi, a.ruta) && rutaValida(gi, b.ruta);
        todoOk = todoOk && ok;
        std::cout << std::setw(6) << n << std::setw(12) << a.costo << std::setw(12) << b.costo
                  << std::setw(12) << desviacionPct(a.costo, mejor) << std::setw(10) << desviacionPct(b.costo, mejor)
                  << std::setw(10) << (ok ? "si" : "NO") << "\n";
    }

    // 4) Rutas mal formadas: deben ser rechazadas
    std::cout << "\n== Rutas invalidas ==\n";
    std::vector<std::vector<int>> malas = {{0, 1, 2, 3, 0}, {1, 2, 3, 4, 0, 0}, {0, 1, 1, 3, 4, 0}, {0, 1, 2, 3, 9, 0}};
    for (const auto& r : malas) {
        std::string motivo;
        bool v = rutaValida(g, r, &motivo);
        todoOk = todoOk && !v;
        std::cout << rutaATexto(r) << " -> " << (v ? "ACEPTADA (error)" : "rechazada: " + motivo) << "\n";
    }

    std::cout << "\nResultado global: " << (todoOk ? "TODAS LAS PRUEBAS OK" : "HAY FALLAS") << "\n";
    return todoOk ? 0 : 1;
}
