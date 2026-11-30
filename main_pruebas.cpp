// Pruebas con instancias pequenas y medianas (secciones 5.2 a 5.4).
// Modos:
//   ./pruebas pequenas              -> n = 5, 8, 10, semillas 101-110, 4 algoritmos, 5 repeticiones
//   ./pruebas medianas              -> n = 12, 15, 18, 20 (uniforme) y n = 20 (agrupada)
//   ./pruebas unica ALG ESC n sem   -> una sola ejecucion (para medir la memoria en un proceso aparte)
//                                      ALG: bb | hk | mst | nn     ESC: u (uniforme) | a (agrupada)
#include "exactos.hpp"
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

// Optimo por enumeracion de todas las permutaciones, solo para verificar (n <= 10).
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

struct Medida {
    double costo = 0, tmed = 0, tsd = 0;
    long long ops = 0;
    bool terminado = true;   // false si supero el limite de tiempo
    bool valida = true;      // ruta factible y costo recalculado igual al informado
    bool costoConstante = true;  // mismo costo y operaciones en todas las repeticiones
    std::vector<int> ruta;
};

// Ejecuta un algoritmo 'reps' veces y devuelve mediana y desviacion estandar del tiempo.
template <typename F>
static Medida repetir(const Grafo& g, int reps, F&& alg) {
    Medida m;
    std::vector<double> t;
    for (int r = 0; r < reps; ++r) {
        bool fin = true;
        Resultado res = medirEjecucion("alg", g, [&](const Grafo& gg) { return alg(gg, fin); });
        t.push_back(res.tiempo_ms);
        if (r == 0) { m.costo = res.costo; m.ops = res.operaciones; m.ruta = res.ruta; }
        else if (std::fabs(res.costo - m.costo) > 1e-9 || res.operaciones != m.ops) m.costoConstante = false;
        m.terminado = m.terminado && fin;
        if (fin) m.valida = m.valida && rutaValida(g, res.ruta) && std::fabs(costoRuta(g, res.ruta) - res.costo) < 1e-9;
    }
    m.tmed = mediana(t);
    m.tsd = desvEst(t);
    return m;
}

static Medida correrBB(const Grafo& g, int reps, double limite) {
    return repetir(g, reps, [&](const Grafo& gg, bool& fin) {
        SalidaExacta s = branchAndBound(gg, limite);
        fin = s.completado;
        return s.solucion;
    });
}
static Medida correrHK(const Grafo& g, int reps) {
    return repetir(g, reps, [](const Grafo& gg, bool&) { return heldKarp(gg); });
}
static Medida correrMST(const Grafo& g, int reps) {
    return repetir(g, reps, [](const Grafo& gg, bool&) { return mstConDFS(gg); });
}
static Medida correrNN(const Grafo& g, int reps) {
    return repetir(g, reps, [](const Grafo& gg, bool&) { return nearestNeighbor(gg); });
}

static void fila(std::ofstream& csv, const std::string& esc, int n, unsigned sem, const std::string& alg,
                 const Medida& m, double ref) {
    csv << esc << "," << n << "," << sem << "," << alg << ",";
    if (m.terminado) csv << m.costo << "," << m.tmed << "," << m.tsd << "," << m.ops << "," << desviacionPct(m.costo, ref);
    else csv << "NA," << m.tmed << "," << m.tsd << "," << m.ops << ",NA";
    csv << "," << (m.terminado ? 1 : 0) << "," << (m.valida ? 1 : 0) << "," << (m.costoConstante ? 1 : 0) << "\n";
}

static const char* CABECERA = "escenario,n,semilla,algoritmo,costo,tiempo_mediana_ms,tiempo_sd_ms,operaciones,desviacion_pct,terminado,ruta_valida,determinista\n";

// ----------------------------------------------------------------------------------------------
static int pequenas() {
    std::ofstream csv("pruebas_pequenas.csv");
    csv << std::setprecision(10) << CABECERA;
    int fallas = 0, comparaciones = 0, okBBHK = 0, okFB = 0, okCota = 0, okMenor = 0, okValida = 0, okDet = 0, okLB = 0, total = 0;
    for (int n : {5, 8, 10}) {
        for (unsigned s = 101; s <= 110; ++s) {
            Grafo g = Grafo::desdeInstancia(generarUniforme(n, s));
            Medida bb = correrBB(g, 5, 60.0), hk = correrHK(g, 5), mst = correrMST(g, 5), nn = correrNN(g, 5);
            double fb = optimoFuerzaBruta(g);
            double pesoMST = 0; mstConDFS(g, &pesoMST);
            double opt = hk.costo;
            fila(csv, "uniforme", n, s, "BranchAndBound", bb, opt);
            fila(csv, "uniforme", n, s, "HeldKarp", hk, opt);
            fila(csv, "uniforme", n, s, "MST+DFS", mst, opt);
            fila(csv, "uniforme", n, s, "NearestNeighbor", nn, opt);
            ++total;
            bool a = std::fabs(bb.costo - hk.costo) < 1e-9; okBBHK += a;
            bool b = std::fabs(fb - hk.costo) < 1e-9 && std::fabs(fb - bb.costo) < 1e-9; okFB += b;
            bool c = mst.costo <= 2 * opt + 1e-9; okCota += c;
            bool d = mst.costo >= opt - 1e-9 && nn.costo >= opt - 1e-9; okMenor += d;
            bool e = bb.valida && hk.valida && mst.valida && nn.valida; okValida += e;
            bool f = bb.costoConstante && hk.costoConstante && mst.costoConstante && nn.costoConstante; okDet += f;
            bool h = pesoMST <= opt + 1e-9; okLB += h;
            if (!(a && b && c && d && e && f && h)) { ++fallas; std::cerr << "FALLA n=" << n << " semilla=" << s << "\n"; }
        }
    }
    comparaciones = total;
    std::cout << "== Validacion en instancias pequenas (" << comparaciones << " instancias) ==\n"
              << "B&B == Held-Karp                      : " << okBBHK << "/" << total << "\n"
              << "B&B == Held-Karp == fuerza bruta      : " << okFB << "/" << total << "\n"
              << "MST+DFS <= 2 * optimo                 : " << okCota << "/" << total << "\n"
              << "peso MST <= optimo                    : " << okLB << "/" << total << "\n"
              << "ningun costo menor al optimo          : " << okMenor << "/" << total << "\n"
              << "rutas validas y costo recalculado igual: " << okValida << "/" << total << "\n"
              << "resultado igual en las 5 repeticiones : " << okDet << "/" << total << "\n";
    return fallas;
}

// ----------------------------------------------------------------------------------------------
static int medianas() {
    std::ofstream csv("pruebas_medianas.csv");
    csv << std::setprecision(10) << CABECERA;
    int fallas = 0, total = 0, okBBHK = 0, comparadosBB = 0, okCota = 0, okMenor = 0, okValida = 0, okDet = 0;
    struct Caso { std::string esc; int n; unsigned s; };
    std::vector<Caso> casos;
    for (int n : {12, 15, 18, 20}) for (unsigned s = 101; s <= 110; ++s) casos.push_back({"uniforme", n, s});
    for (unsigned s = 201; s <= 205; ++s) casos.push_back({"agrupada", 20, s});

    for (const auto& c : casos) {
        Grafo g = c.esc == "uniforme" ? Grafo::desdeInstancia(generarUniforme(c.n, c.s))
                                      : Grafo::desdeInstancia(generarAgrupada(c.n, c.s));
        Medida hk = correrHK(g, 5), mst = correrMST(g, 5), nn = correrNN(g, 5);
        double opt = hk.costo;
        fila(csv, c.esc, c.n, c.s, "HeldKarp", hk, opt);
        fila(csv, c.esc, c.n, c.s, "MST+DFS", mst, opt);
        fila(csv, c.esc, c.n, c.s, "NearestNeighbor", nn, opt);

        // Branch and Bound: n = 12 todas las semillas; n = 15, 18 y 20 solo semillas 101-103 (una ejecucion, limite 60 s)
        bool correrBBaqui = c.esc == "uniforme" && (c.n == 12 || c.s <= 103);
        bool bbOk = true;
        if (correrBBaqui) {
            Medida bb = correrBB(g, c.n == 12 ? 5 : 1, 60.0);
            fila(csv, c.esc, c.n, c.s, "BranchAndBound", bb, opt);
            if (bb.terminado) { ++comparadosBB; bool a = std::fabs(bb.costo - opt) < 1e-9; okBBHK += a; bbOk = a && bb.valida; }
            std::cerr << c.esc << " n=" << c.n << " s=" << c.s << " B&B " << (bb.terminado ? "ok " : "LIMITE ") << bb.tmed << " ms\n";
        }
        ++total;
        bool cota = mst.costo <= 2 * opt + 1e-9; okCota += cota;
        bool menor = mst.costo >= opt - 1e-9 && nn.costo >= opt - 1e-9; okMenor += menor;
        bool val = hk.valida && mst.valida && nn.valida; okValida += val;
        bool det = hk.costoConstante && mst.costoConstante && nn.costoConstante; okDet += det;
        if (!(cota && menor && val && det && bbOk)) { ++fallas; std::cerr << "FALLA " << c.esc << " n=" << c.n << " s=" << c.s << "\n"; }
    }
    std::cout << "== Validacion en instancias medianas (" << total << " instancias) ==\n"
              << "B&B == Held-Karp (cuando B&B termino) : " << okBBHK << "/" << comparadosBB << "\n"
              << "MST+DFS <= 2 * optimo                 : " << okCota << "/" << total << "\n"
              << "ningun costo menor al optimo          : " << okMenor << "/" << total << "\n"
              << "rutas validas y costo recalculado igual: " << okValida << "/" << total << "\n"
              << "resultado igual en las 5 repeticiones : " << okDet << "/" << total << "\n";
    return fallas;
}

// ----------------------------------------------------------------------------------------------
static int unica(const std::string& alg, const std::string& esc, int n, unsigned sem) {
    Grafo g = esc == "a" ? Grafo::desdeInstancia(generarAgrupada(n, sem)) : Grafo::desdeInstancia(generarUniforme(n, sem));
    Medida m;
    if (alg == "bb") m = correrBB(g, 1, 60.0);
    else if (alg == "hk") m = correrHK(g, 1);
    else if (alg == "mst") m = correrMST(g, 1);
    else m = correrNN(g, 1);
    // Pico de memoria residente del propio proceso (VmHWM de /proc/self/status, en KB, solo Linux).
    long picoKB = 0;
    std::ifstream st("/proc/self/status");
    for (std::string linea; std::getline(st, linea);)
        if (linea.rfind("VmHWM:", 0) == 0) picoKB = std::stol(linea.substr(6));
    std::cout << (m.terminado ? "terminado" : "limite") << " costo=" << m.costo << " tiempo_ms=" << m.tmed
              << " ops=" << m.ops << " pico_kb=" << picoKB << "\n";
    return 0;
}

int main(int argc, char** argv) {
    std::string modo = argc > 1 ? argv[1] : "pequenas";
    if (modo == "pequenas") return pequenas() ? 1 : 0;
    if (modo == "medianas") return medianas() ? 1 : 0;
    if (modo == "unica" && argc >= 6) return unica(argv[2], argv[3], std::stoi(argv[4]), static_cast<unsigned>(std::stoul(argv[5])));
    std::cerr << "uso: pruebas pequenas | medianas | unica ALG ESC n semilla\n";
    return 2;
}
