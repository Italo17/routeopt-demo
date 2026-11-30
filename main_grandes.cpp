// Pruebas con instancias grandes (n = 50 a 1000): MST + DFS y Nearest Neighbor.
// Referencia de calidad: el menor costo entre los dos metodos (no se conoce el optimo).
// Uso:  ./grandes
#include "aproximacion.hpp"
#include "medicion.hpp"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <string>

static double mediana(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    size_t m = v.size() / 2;
    return v.size() % 2 ? v[m] : (v[m - 1] + v[m]) / 2.0;
}
static double desvEst(const std::vector<double>& v) {
    double m = std::accumulate(v.begin(), v.end(), 0.0) / v.size(), s = 0;
    for (double x : v) s += (x - m) * (x - m);
    return v.size() > 1 ? std::sqrt(s / (v.size() - 1)) : 0.0;
}

struct Medida {
    double costo = 0, tmed = 0, tsd = 0, pesoMST = 0;
    long long ops = 0;
    bool valida = true, determinista = true;
};

template <typename F>
static Medida repetir(const Grafo& g, int reps, F&& alg) {
    Medida m;
    std::vector<double> t;
    for (int r = 0; r < reps; ++r) {
        double peso = 0;
        Resultado res = medirEjecucion("alg", g, [&](const Grafo& gg) { return alg(gg, peso); });
        t.push_back(res.tiempo_ms);
        if (r == 0) { m.costo = res.costo; m.ops = res.operaciones; m.pesoMST = peso; }
        else if (std::fabs(res.costo - m.costo) > 1e-9 || res.operaciones != m.ops) m.determinista = false;
        m.valida = m.valida && rutaValida(g, res.ruta) && std::fabs(costoRuta(g, res.ruta) - res.costo) < 1e-9;
    }
    m.tmed = mediana(t);
    m.tsd = desvEst(t);
    return m;
}

int main() {
    std::ofstream csv("pruebas_grandes.csv");
    csv << std::setprecision(10)
        << "escenario,n,semilla,algoritmo,costo,tiempo_mediana_ms,tiempo_sd_ms,operaciones,desviacion_pct,peso_mst,ruta_valida,determinista,simetrica_y_triangular\n";
    int total = 0, okValida = 0, okDet = 0, okCota = 0, okSim = 0;
    struct Caso { std::string esc; int n; unsigned s; };
    std::vector<Caso> casos;
    for (int n : {50, 100, 200, 500, 1000}) for (unsigned s = 101; s <= 110; ++s) casos.push_back({"uniforme", n, s});
    for (unsigned s = 201; s <= 205; ++s) casos.push_back({"agrupada", 200, s});

    for (const auto& c : casos) {
        Grafo g = c.esc == "uniforme" ? Grafo::desdeInstancia(generarUniforme(c.n, c.s))
                                      : Grafo::desdeInstancia(generarAgrupada(c.n, c.s));
        // validacion previa: simetria y desigualdad triangular (por muestreo en instancias grandes)
        ReporteValidacion rep = g.validar(1e-9, 1000000);
        Medida mst = repetir(g, 5, [](const Grafo& gg, double& peso) { return mstConDFS(gg, &peso); });
        Medida nn = repetir(g, 5, [](const Grafo& gg, double&) { return nearestNeighbor(gg); });
        double ref = std::min(mst.costo, nn.costo);
        for (int k = 0; k < 2; ++k) {
            const Medida& m = k == 0 ? mst : nn;
            csv << c.esc << "," << c.n << "," << c.s << "," << (k == 0 ? "MST+DFS" : "NearestNeighbor") << ","
                << m.costo << "," << m.tmed << "," << m.tsd << "," << m.ops << ","
                << desviacionPct(m.costo, ref) << "," << (k == 0 ? m.pesoMST : 0.0) << ","
                << (m.valida ? 1 : 0) << "," << (m.determinista ? 1 : 0) << "," << (rep.mstConGarantia() ? 1 : 0) << "\n";
        }
        ++total;
        okValida += mst.valida && nn.valida;
        okDet += mst.determinista && nn.determinista;
        okSim += rep.mstConGarantia();
        okCota += mst.costo <= 2 * mst.pesoMST + 1e-9;   // cota demostrable: C(MST+DFS) <= 2 * peso(MST)
        std::cerr << c.esc << " n=" << c.n << " s=" << c.s << " listo\n";
    }
    std::cout << "== Instancias grandes (" << total << " instancias) ==\n"
              << "rutas validas y costo recalculado igual    : " << okValida << "/" << total << "\n"
              << "resultado igual en las 5 repeticiones      : " << okDet << "/" << total << "\n"
              << "MST+DFS <= 2 * peso del MST                : " << okCota << "/" << total << "\n"
              << "simetria y triangular (muestreo 10^6)      : " << okSim << "/" << total << "\n";
    return okValida == total && okDet == total && okCota == total ? 0 : 1;
}
