#pragma once
#include "grafo.hpp"
#include "ruta.hpp"
#include <vector>

// Salida de cada algoritmo: la ruta, su costo y las aristas evaluadas.
struct SalidaRuta {
    std::vector<int> ruta;
    double costo = 0.0;
    long long operaciones = 0;
};

// ---- Arbol de expansion minima (Prim con matriz de adyacencia, O(V^2)) ----
struct ArbolMST {
    std::vector<int> padre;               // padre[0] = -1
    std::vector<std::vector<int>> hijos;  // hijos de cada vertice, en orden creciente
    double peso = 0.0;
    long long operaciones = 0;
};

inline ArbolMST primMST(const Grafo& g) {
    const int V = g.tamano();
    ArbolMST t;
    t.padre.assign(V, -1);
    t.hijos.assign(V, {});
    std::vector<double> clave(V, INF);
    std::vector<bool> enArbol(V, false);
    clave[0] = 0.0;

    for (int it = 0; it < V; ++it) {
        // vertice fuera del arbol con menor clave (en empate, el de menor indice)
        int u = -1;
        for (int v = 0; v < V; ++v)
            if (!enArbol[v] && (u == -1 || clave[v] < clave[u])) u = v;
        enArbol[u] = true;
        if (t.padre[u] != -1) t.peso += g.w[t.padre[u]][u];

        for (int v = 0; v < V; ++v) {
            if (enArbol[v]) continue;
            ++t.operaciones;
            if (g.w[u][v] < clave[v]) {
                clave[v] = g.w[u][v];
                t.padre[v] = u;
            }
        }
    }
    for (int v = 1; v < V; ++v) t.hijos[t.padre[v]].push_back(v);
    return t;
}

// ---- Recorrido DFS en preorden del arbol, O(V) ----
inline std::vector<int> preordenDFS(const ArbolMST& t) {
    std::vector<int> orden;
    std::vector<int> pila{0};
    while (!pila.empty()) {
        int u = pila.back();
        pila.pop_back();
        orden.push_back(u);
        // se apilan al reves para visitar primero al hijo de menor indice
        for (auto it = t.hijos[u].rbegin(); it != t.hijos[u].rend(); ++it) pila.push_back(*it);
    }
    return orden;
}

// MST + DFS. La cota de 2 veces el optimo solo vale si la matriz es simetrica
// y cumple la desigualdad triangular (ver Grafo::validar).
inline SalidaRuta mstConDFS(const Grafo& g, double* pesoMST = nullptr) {
    ArbolMST t = primMST(g);
    SalidaRuta s;
    s.ruta = preordenDFS(t);
    s.ruta.push_back(0);
    s.costo = costoRuta(g, s.ruta);
    s.operaciones = t.operaciones;
    if (pesoMST) *pesoMST = t.peso;
    return s;
}

// ---- Nearest Neighbor, O(n^2) ----
// Desde el centro va siempre al cliente no visitado mas cercano; en empate, el de menor indice.
inline SalidaRuta nearestNeighbor(const Grafo& g) {
    const int V = g.tamano();
    SalidaRuta s;
    std::vector<bool> visitado(V, false);
    visitado[0] = true;
    s.ruta.push_back(0);
    int actual = 0;
    for (int paso = 1; paso < V; ++paso) {
        int mejor = -1;
        for (int v = 1; v < V; ++v) {
            if (visitado[v]) continue;
            ++s.operaciones;
            if (mejor == -1 || g.w[actual][v] < g.w[actual][mejor]) mejor = v;
        }
        visitado[mejor] = true;
        s.ruta.push_back(mejor);
        actual = mejor;
    }
    s.ruta.push_back(0);
    s.costo = costoRuta(g, s.ruta);
    return s;
}
