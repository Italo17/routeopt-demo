# RouteOpt

Prototipo en C++17 para optimizar rutas de distribución (problema del viajante).
Algoritmos: Branch and Bound, Held-Karp (exactos), MST + DFS y Nearest Neighbor (aproximados).

## Estructura
- src/: cabeceras (location, instancia, grafo, ruta, exactos, aproximacion, medicion) y programas main*.cpp
- datos/: instancia de ejemplo (ejemplo_n4.csv) y resultados de las pruebas (CSV)
- graficos/: figuras de los resultados

## Compilar
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build

Requiere g++ 13 (o compatible con C++17) y CMake 3.10+.

## Ejecutables (en build/)
- routeopt_grafo: carga datos/ejemplo_n4.csv, construye y valida el grafo
- routeopt_aprox: ejemplo n = 4 y comparación MST+DFS / Nearest Neighbor
- routeopt_pruebas: pruebas pequeñas, medianas o una instancia (modos: pequenas, medianas, unica)
- routeopt_grandes: pruebas con 50 a 1000 clientes (solo aproximados)
- routeopt_experimentos: experimentos completos; escribe resultados_routeopt.csv
