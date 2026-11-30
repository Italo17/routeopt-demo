// RouteOpt - Avance 2, seccion 2: prototipo y construccion del grafo
// Demuestra: carga de datos, matriz de distancias, grafo, validacion, Dijkstra y reproducibilidad.
#include "grafo.hpp"
#include <iostream>
#include <iomanip>
#include <cassert>

static void imprimirMatriz(const Grafo& g) {
    std::cout << std::fixed << std::setprecision(2);
    for (const auto& fila : g.w) {
        for (double v : fila) std::cout << std::setw(8) << v;
        std::cout << "\n";
    }
}

static void imprimirReporte(const std::string& titulo, const ReporteValidacion& r) {
    std::cout << "[" << titulo << "]\n"
              << "  pesos validos : " << (r.pesosValidos ? "si" : "NO") << "\n"
              << "  simetrica     : " << (r.simetrica ? "si" : "NO") << "\n"
              << "  triangular    : " << (r.triangular ? "si" : "NO") << "\n"
              << "  conexo        : " << (r.conexo ? "si" : "NO") << "\n"
              << "  B&B / Held-Karp habilitados : " << (r.backtrackingYHeldKarp() ? "si" : "no") << "\n"
              << "  MST+DFS con garantia <= 2   : " << (r.mstConGarantia() ? "si" : "no") << "\n";
    for (const auto& m : r.mensajes) std::cout << "  - " << m << "\n";
}

int main(int argc, char** argv) {
    std::string ruta = argc > 1 ? argv[1] : "ejemplo_n4.csv";

    // 1) Carga desde CSV y construccion del grafo (RF01-RF04)
    Instancia inst = cargarCSV(ruta);
    std::cout << "Instancia: " << inst.origen << " | n = " << inst.n() << " clientes\n";
    Grafo g = Grafo::desdeInstancia(inst);
    std::cout << "Matriz de pesos (distancia euclidiana):\n";
    imprimirMatriz(g);

    // 2) Validacion (RF05)
    imprimirReporte("Validacion del ejemplo n=4", g.validar());

    // 3) Costo de rutas del Avance 1 (RF06)
    std::vector<int> r1{0, 4, 1, 2, 3, 0}, r2{0, 4, 2, 1, 3, 0};
    std::cout << "C(0-4-1-2-3-0) = " << costoRuta(g, r1) << "  (esperado 22)\n";
    std::cout << "C(0-4-2-1-3-0) = " << costoRuta(g, r2) << "  (esperado 24)\n";

    // 4) Instancia con una arista negativa y una asimetria: validacion debe detectarlas
    Grafo mala = g;
    mala.w[1][3] = -1;
    imprimirReporte("Peso negativo", mala.validar());
    Grafo asim = g;
    asim.w[1][2] = 9;
    imprimirReporte("Matriz asimetrica", asim.validar());

    // 5) Violacion de la desigualdad triangular
    Grafo tri = g;
    tri.w[1][3] = tri.w[3][1] = 20; // 20 > w(1,4)+w(4,3) = 8
    imprimirReporte("Sin desigualdad triangular", tri.validar());

    // 6) Red vial incompleta: se completa con Dijkstra (aristas faltantes = INF)
    Matriz parcial = {
        {0, 2, INF, INF},
        {2, 0, 3, INF},
        {INF, 3, 0, 4},
        {INF, INF, 4, 0}};
    Grafo red = Grafo::desdeMatriz(parcial);
    imprimirReporte("Red incompleta (antes de Dijkstra)", red.validar());
    red.completarConDijkstra();
    std::cout << "Matriz tras Dijkstra:\n";
    imprimirMatriz(red);
    imprimirReporte("Red completada con Dijkstra", red.validar());

    // 7) Reproducibilidad del generador con semilla (RNF04)
    Instancia a = generarUniforme(20, 101), b = generarUniforme(20, 101), c = generarUniforme(20, 102);
    bool igual = true, distinta = false;
    for (int i = 0; i <= 20; ++i) {
        if (a.ubicaciones[i].x != b.ubicaciones[i].x || a.ubicaciones[i].y != b.ubicaciones[i].y) igual = false;
        if (a.ubicaciones[i].x != c.ubicaciones[i].x || a.ubicaciones[i].y != c.ubicaciones[i].y) distinta = true;
    }
    std::cout << "Misma semilla -> misma instancia: " << (igual ? "si" : "NO")
              << " | semilla distinta -> instancia distinta: " << (distinta ? "si" : "NO") << "\n";

    // 8) Validacion de una instancia generada de 20 y de una grande con muestreo
    Grafo g20 = Grafo::desdeInstancia(a);
    imprimirReporte("Generada n=20 semilla 101", g20.validar(1e-9));
    Grafo g1000 = Grafo::desdeInstancia(generarUniforme(1000, 101));
    imprimirReporte("Generada n=1000 (triangular por muestreo)", g1000.validar(1e-9, 1000000));
    Grafo gag = Grafo::desdeInstancia(generarAgrupada(200, 201));
    imprimirReporte("Agrupada n=200 semilla 201", gag.validar(1e-9, 1000000));
    return 0;
}
