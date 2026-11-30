#pragma once
// RouteOpt - Capa de datos: grafo completo ponderado, matriz de distancias y validacion (RF03, RF04, RF05)
#include "instancia.hpp"
#include <vector>
#include <string>
#include <queue>
#include <limits>
#include <cmath>
#include <algorithm>

using Matriz = std::vector<std::vector<double>>;
constexpr double INF = std::numeric_limits<double>::infinity();

// Informe de validacion: que condiciones cumple la instancia y que algoritmos quedan habilitados.
struct ReporteValidacion {
    bool pesosValidos = true;      // finitos, no negativos, w(i,i)=0
    bool simetrica = true;
    bool triangular = true;
    bool conexo = true;
    std::vector<std::string> mensajes;

    bool backtrackingYHeldKarp() const { return pesosValidos && conexo; }
    bool mstConGarantia() const { return pesosValidos && conexo && simetrica && triangular; }
};

class Grafo {
public:
    Matriz w; // (n+1) x (n+1)

    int tamano() const { return static_cast<int>(w.size()); } // |V| = n+1
    int clientes() const { return tamano() - 1; }

    // Distancia euclidiana (RF03, datos simulados)
    static Grafo desdeInstancia(const Instancia& inst) {
        Grafo g;
        const int V = static_cast<int>(inst.ubicaciones.size());
        g.w.assign(V, std::vector<double>(V, 0.0));
        for (int i = 0; i < V; ++i)
            for (int j = i + 1; j < V; ++j) {
                double dx = inst.ubicaciones[i].x - inst.ubicaciones[j].x;
                double dy = inst.ubicaciones[i].y - inst.ubicaciones[j].y;
                g.w[i][j] = g.w[j][i] = std::sqrt(dx * dx + dy * dy);
            }
        return g;
    }

    // Matriz importada (por ejemplo de un servicio de geolocalizacion). INF = no hay arista directa.
    static Grafo desdeMatriz(Matriz m) { Grafo g; g.w = std::move(m); return g; }

    // Completa el grafo con caminos minimos (Dijkstra desde cada vertice) cuando la red vial es incompleta.
    // Costo: V ejecuciones de O((V+E) log V).
    void completarConDijkstra() {
        const int V = tamano();
        Matriz res(V, std::vector<double>(V, INF));
        for (int s = 0; s < V; ++s) {
            std::vector<double> dist(V, INF);
            using P = std::pair<double, int>;
            std::priority_queue<P, std::vector<P>, std::greater<P>> pq;
            dist[s] = 0; pq.push({0.0, s});
            while (!pq.empty()) {
                auto [d, u] = pq.top(); pq.pop();
                if (d > dist[u]) continue;
                for (int v = 0; v < V; ++v) {
                    if (v == u || !std::isfinite(w[u][v])) continue;
                    if (d + w[u][v] < dist[v]) { dist[v] = d + w[u][v]; pq.push({dist[v], v}); }
                }
            }
            res[s] = dist;
        }
        w = std::move(res);
    }

    // Validacion de la instancia (RF05). tol = tolerancia para simetria y desigualdad triangular.
    // muestreoTriangular > 0 limita la verificacion O(n^3) a ese numero de ternas en instancias grandes.
    ReporteValidacion validar(double tol = 1e-9, long long muestreoTriangular = 0, unsigned semilla = 1) const {
        ReporteValidacion r;
        const int V = tamano();
        // 1) pesos validos: w(i,i)=0, finitos y no negativos
        for (int i = 0; i < V && r.pesosValidos; ++i)
            for (int j = 0; j < V; ++j) {
                if (i == j && std::fabs(w[i][j]) > tol) { r.pesosValidos = false; r.mensajes.push_back("w(" + std::to_string(i) + "," + std::to_string(i) + ") distinto de 0"); break; }
                if (i != j && (!std::isfinite(w[i][j]) || w[i][j] < 0)) {
                    r.pesosValidos = false;
                    r.mensajes.push_back("peso invalido en w(" + std::to_string(i) + "," + std::to_string(j) + ")");
                    break;
                }
            }
        // 2) simetria
        for (int i = 0; i < V && r.simetrica; ++i)
            for (int j = i + 1; j < V; ++j)
                if (std::isfinite(w[i][j]) && std::isfinite(w[j][i]) && std::fabs(w[i][j] - w[j][i]) > tol) {
                    r.simetrica = false;
                    r.mensajes.push_back("matriz asimetrica en (" + std::to_string(i) + "," + std::to_string(j) + ")");
                    break;
                }
        // 3) conectividad: DFS desde 0 usando aristas finitas (dirigido: alcanzable desde 0 y de vuelta)
        r.conexo = alcanzaTodos(false) && alcanzaTodos(true);
        if (!r.conexo) r.mensajes.push_back("el grafo no es conexo");
        // 4) desigualdad triangular (solo si los pesos son validos)
        if (r.pesosValidos) {
            if (muestreoTriangular <= 0) {
                for (int i = 0; i < V && r.triangular; ++i)
                    for (int j = 0; j < V && r.triangular; ++j) {
                        if (i == j) continue;
                        for (int k = 0; k < V; ++k) {
                            if (k == i || k == j) continue;
                            if (w[i][k] > w[i][j] + w[j][k] + tol) {
                                r.triangular = false;
                                r.mensajes.push_back("desigualdad triangular violada: w(" + std::to_string(i) + "," + std::to_string(k) + ") > w(" + std::to_string(i) + "," + std::to_string(j) + ")+w(" + std::to_string(j) + "," + std::to_string(k) + ")");
                                break;
                            }
                        }
                    }
            } else if (V >= 3) {
                std::mt19937 gen(semilla);
                std::uniform_int_distribution<int> d(0, V - 1);
                for (long long t = 0; t < muestreoTriangular && r.triangular; ++t) {
                    int i = d(gen), j = d(gen), k = d(gen);
                    if (i == j || j == k || i == k) continue;
                    if (w[i][k] > w[i][j] + w[j][k] + tol) {
                        r.triangular = false;
                        r.mensajes.push_back("desigualdad triangular violada (muestreo)");
                    }
                }
            }
        }
        return r;
    }

private:
    bool alcanzaTodos(bool transpuesto) const {
        const int V = tamano();
        std::vector<bool> vis(V, false);
        std::vector<int> pila{0};
        vis[0] = true;
        int cont = 1;
        while (!pila.empty()) {
            int u = pila.back(); pila.pop_back();
            for (int v = 0; v < V; ++v) {
                double peso = transpuesto ? w[v][u] : w[u][v];
                if (!vis[v] && v != u && std::isfinite(peso)) { vis[v] = true; ++cont; pila.push_back(v); }
            }
        }
        return cont == V;
    }
};

// Costo de una ruta cerrada (RF06): la ruta incluye 0 al inicio y al final.
inline double costoRuta(const Grafo& g, const std::vector<int>& ruta) {
    double c = 0;
    for (size_t i = 0; i + 1 < ruta.size(); ++i) c += g.w[ruta[i]][ruta[i + 1]];
    return c;
}
