#pragma once
#include "grafo.hpp"
#include "ruta.hpp"
#include "aproximacion.hpp"
#include <vector>
#include <algorithm>
#include <chrono>
#include <stdexcept>

struct SalidaExacta {
    SalidaRuta solucion;
    bool completado = true;
};

namespace detail_exactos {

inline void bbDFS(const Grafo& g, int u, int visitados, double costoActual,
                  const std::vector<double>& minSalida, double cotaRestante,
                  std::vector<bool>& vis, std::vector<int>& rutaActual,
                  double& mejorCosto, std::vector<int>& mejorRuta,
                  long long& estados,
                  std::chrono::steady_clock::time_point tInicio,
                  double limiteSegundos, bool& timeout) {
    if (timeout) return;
    ++estados;

    if ((estados & 4095) == 0) {
        double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - tInicio).count();
        if (elapsed > limiteSegundos) { timeout = true; return; }
    }

    if (costoActual + cotaRestante >= mejorCosto) return;

    const int n = g.clientes();
    if (visitados == n) {
        double total = costoActual + g.w[u][0];
        if (total < mejorCosto) {
            mejorCosto = total;
            mejorRuta = rutaActual;
            mejorRuta.push_back(0);
        }
        return;
    }

    for (int v = 1; v <= n; ++v) {
        if (vis[v]) continue;
        vis[v] = true;
        rutaActual.push_back(v);
        bbDFS(g, v, visitados + 1, costoActual + g.w[u][v],
              minSalida, cotaRestante - minSalida[v],
              vis, rutaActual, mejorCosto, mejorRuta,
              estados, tInicio, limiteSegundos, timeout);
        rutaActual.pop_back();
        vis[v] = false;
    }
}

}

inline SalidaExacta branchAndBound(const Grafo& g, double limiteSegundos = 60.0) {
    const int V = g.tamano();
    std::vector<double> minSalida(V, INF);
    double sumaMin = 0.0;
    for (int i = 0; i < V; ++i) {
        for (int j = 0; j < V; ++j)
            if (i != j && g.w[i][j] < minSalida[i]) minSalida[i] = g.w[i][j];
        if (i >= 1) sumaMin += minSalida[i];
    }

    double mejorCosto = INF;
    std::vector<int> mejorRuta, rutaActual{0};
    std::vector<bool> vis(V, false);
    vis[0] = true;
    long long estados = 0;
    bool timeout = false;

    auto tInicio = std::chrono::steady_clock::now();
    detail_exactos::bbDFS(g, 0, 0, 0.0, minSalida, sumaMin,
                          vis, rutaActual, mejorCosto, mejorRuta,
                          estados, tInicio, limiteSegundos, timeout);

    SalidaExacta res;
    res.completado = !timeout;
    res.solucion.ruta = std::move(mejorRuta);
    res.solucion.costo = mejorCosto;
    res.solucion.operaciones = estados;
    return res;
}

inline SalidaRuta heldKarp(const Grafo& g) {
    const int n = g.clientes();
    if (n > 22) throw std::runtime_error("Held-Karp excede el limite de memoria para n > 22");

    SalidaRuta res;
    if (n == 0) { res.ruta = {0, 0}; return res; }

    const int numMasks = 1 << n;
    std::vector<std::vector<double>> dp(numMasks, std::vector<double>(n, INF));
    std::vector<std::vector<int>> padre(numMasks, std::vector<int>(n, -1));

    for (int j = 0; j < n; ++j) {
        dp[1 << j][j] = g.w[0][j + 1];
        ++res.operaciones;
    }

    for (int mask = 1; mask < numMasks; ++mask) {
        for (int j = 0; j < n; ++j) {
            if (!(mask & (1 << j))) continue;
            int prevMask = mask ^ (1 << j);
            if (prevMask == 0) continue;
            for (int k = 0; k < n; ++k) {
                if (!(prevMask & (1 << k))) continue;
                ++res.operaciones;
                double cand = dp[prevMask][k] + g.w[k + 1][j + 1];
                if (cand < dp[mask][j]) {
                    dp[mask][j] = cand;
                    padre[mask][j] = k;
                }
            }
        }
    }

    const int fullMask = numMasks - 1;
    double mejorCosto = INF;
    int ultimo = -1;
    for (int j = 0; j < n; ++j) {
        ++res.operaciones;
        double total = dp[fullMask][j] + g.w[j + 1][0];
        if (total < mejorCosto) { mejorCosto = total; ultimo = j; }
    }

    std::vector<int> ruta;
    ruta.reserve(n + 2);
    int maskActual = fullMask, nodoActual = ultimo;
    while (nodoActual != -1) {
        ruta.push_back(nodoActual + 1);
        int prev = padre[maskActual][nodoActual];
        maskActual ^= (1 << nodoActual);
        nodoActual = prev;
    }
    ruta.push_back(0);
    std::reverse(ruta.begin(), ruta.end());
    ruta.push_back(0);

    res.ruta = std::move(ruta);
    res.costo = mejorCosto;
    return res;
}