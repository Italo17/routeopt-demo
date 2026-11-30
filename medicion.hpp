#pragma once
#include "grafo.hpp"
#include "ruta.hpp"
#include "aproximacion.hpp"
#include <string>
#include <vector>
#include <chrono>
#include <cstddef>

#if defined(__unix__) || defined(__APPLE__)
#include <sys/resource.h>
#endif

struct Resultado {
    std::string algoritmo;
    std::vector<int> ruta;
    double costo = 0.0;
    double tiempo_ms = 0.0;
    std::size_t memoria_kb = 0;
    long long operaciones = 0;
    double desviacion_pct = 0.0;
    bool completado = true;
};

inline std::size_t obtenerMemoriaPicoKB() {
#if defined(__unix__) || defined(__APPLE__)
    struct rusage uso {};
    if (getrusage(RUSAGE_SELF, &uso) == 0) {
#if defined(__APPLE__)
        return static_cast<std::size_t>(uso.ru_maxrss / 1024);
#else
        return static_cast<std::size_t>(uso.ru_maxrss);
#endif
    }
#endif
    return 0;
}

template <typename Func>
inline Resultado medirEjecucion(const std::string& nombreAlgoritmo,
                                const Grafo& g,
                                Func&& fn,
                                double costoReferencia = -1.0) {
    std::size_t memAntes = obtenerMemoriaPicoKB();
    auto tInicio = std::chrono::steady_clock::now();

    SalidaRuta sal = fn(g);

    auto tFin = std::chrono::steady_clock::now();
    std::size_t memDespues = obtenerMemoriaPicoKB();

    Resultado r;
    r.algoritmo = nombreAlgoritmo;
    r.ruta = std::move(sal.ruta);
    r.costo = sal.costo;
    r.tiempo_ms = std::chrono::duration<double, std::milli>(tFin - tInicio).count();
    r.memoria_kb = (memDespues > memAntes) ? (memDespues - memAntes) : memDespues;
    r.operaciones = sal.operaciones;
    r.desviacion_pct = (costoReferencia > 0.0) ? desviacionPct(r.costo, costoReferencia) : 0.0;
    r.completado = !r.ruta.empty() && rutaValida(g, r.ruta);
    return r;
}
