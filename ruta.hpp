#pragma once
#include "grafo.hpp"
#include <vector>
#include <string>

// Una ruta es valida si empieza y termina en 0 y visita cada cliente una sola vez.
inline bool rutaValida(const Grafo& g, const std::vector<int>& ruta, std::string* motivo = nullptr) {
    auto fallo = [&](const std::string& m) { if (motivo) *motivo = m; return false; };
    const int n = g.clientes();
    if (static_cast<int>(ruta.size()) != n + 2) return fallo("longitud distinta de n+2");
    if (ruta.front() != 0 || ruta.back() != 0) return fallo("no empieza y termina en el centro 0");
    std::vector<bool> visto(n + 1, false);
    for (int k = 1; k <= n; ++k) {
        int c = ruta[k];
        if (c < 1 || c > n) return fallo("cliente fuera de rango: " + std::to_string(c));
        if (visto[c]) return fallo("cliente repetido: " + std::to_string(c));
        visto[c] = true;
    }
    return true;
}

// Desviacion porcentual respecto de una referencia.
inline double desviacionPct(double costo, double referencia) {
    if (referencia <= 0) return 0.0;
    return (costo - referencia) / referencia * 100.0;
}

// Convierte la ruta a texto: "0 -> 4 -> 1 -> 0".
inline std::string rutaATexto(const std::vector<int>& ruta) {
    std::string s;
    for (size_t i = 0; i < ruta.size(); ++i) {
        if (i) s += " -> ";
        s += std::to_string(ruta[i]);
    }
    return s;
}
