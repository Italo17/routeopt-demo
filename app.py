import os, subprocess, sys
import matplotlib.pyplot as plt
import pandas as pd
import streamlit as st

st.set_page_config(page_title="RouteOpt", layout="wide")
st.title("RouteOpt")
st.caption("Demo del programa en C++ · Análisis y Diseño de Algoritmos · USIL")

import shutil, tempfile

@st.cache_resource(show_spinner="Compilando el programa en C++ (solo la primera vez)...")
def compilar():
    """Devuelve la ruta del ejecutable: usa ROUTEOPT_DEMO si existe; si no, compila src/main_demo.cpp con g++."""
    ruta = os.environ.get("ROUTEOPT_DEMO")
    if ruta and os.path.exists(ruta):
        return ruta
    salida = os.path.join(tempfile.gettempdir(), "routeopt_demo" + (".exe" if os.name == "nt" else ""))
    src = os.path.join("RouteOpt", "src") if os.path.exists(os.path.join("RouteOpt", "src")) else "."
    cxx = shutil.which("g++") or shutil.which("clang++")
    if cxx is None:
        return None
    p = subprocess.run([cxx, "-std=c++17", "-O2", "-I", src, os.path.join(src, "main_demo.cpp"), "-o", salida], capture_output=True, text=True)
    if p.returncode != 0:
        st.error("Error al compilar:\n" + p.stderr[-1500:])
        return None
    return salida

EXE = compilar()
NOMBRES = {"bb": "Branch and Bound", "hk": "Held-Karp", "mst": "MST + DFS", "nn": "Nearest Neighbor"}

def correr(alg, esc, n, sem, limite):
    p = subprocess.run([EXE, alg, esc, str(n), str(sem), str(limite)], capture_output=True, text=True, timeout=limite + 60)
    pts, res = [], None
    for l in p.stdout.splitlines():
        t = l.split(",")
        if t[0] == "P": pts.append((float(t[2]), float(t[3])))
        elif t[0] == "R":
            res = dict(costo=float(t[2]), ms=float(t[3]), ops=int(t[4]), mb=int(t[5]) / 1024, ok=t[6] == "1", ruta=[int(x) for x in t[7].split()])
    return pts, res

tab1, tab2 = st.tabs(["Demo en vivo (programa en C++)", "Resultados de los experimentos"])

with tab1:
    if EXE is None:
        st.error("No se pudo obtener el ejecutable de C++ (falta g++ o falló la compilación).")
        st.stop()
    c1, c2, c3, c4 = st.columns(4)
    n = c1.slider("Clientes (n)", 4, 22, 10)
    sem = c2.number_input("Semilla", 1, 9999, 101)
    esc = c3.selectbox("Distribución", ["uniforme", "agrupada"])
    limite = c4.number_input("Límite B&B (s)", 1, 2000, 20)
    algs = st.multiselect("Algoritmos", list(NOMBRES.values()), default=["Held-Karp", "MST + DFS", "Nearest Neighbor"])
    inv = {v: k for k, v in NOMBRES.items()}
    if "Held-Karp" in algs and n >= 21:
        st.warning("Con 21 o 22 clientes Held-Karp tarda varios segundos y usa más de 600 MB.")
    if "Branch and Bound" in algs and n > 15:
        st.warning("Branch and Bound se corta por el límite de tiempo con más de unos 15 a 18 clientes.")
    resultados, pts = {}, None
    with st.spinner("Ejecutando el programa en C++..."):
        for a in algs:
            p, r = correr(inv[a], "u" if esc == "uniforme" else "a", n, int(sem), int(limite))
            pts = p; resultados[a] = r
    ref = next((resultados[a]["costo"] for a in ("Held-Karp", "Branch and Bound") if a in resultados and resultados[a] and resultados[a]["ok"]), None)
    if resultados:
        filas = []
        for a, r in resultados.items():
            if r is None: continue
            filas.append({"Algoritmo": a, "Costo": round(r["costo"], 2), "Tiempo (ms)": round(r["ms"], 3), "Operaciones": r["ops"],
                          "Memoria pico (MB)": round(r["mb"], 1), "Desv. vs. óptimo (%)": round((r["costo"] - ref) / ref * 100, 2) if ref else None,
                          "Terminó": "sí" if r["ok"] else "no (límite)", "Ruta": " → ".join(map(str, r["ruta"]))})
        st.dataframe(pd.DataFrame(filas), hide_index=True, width="stretch")
        cols = st.columns(max(1, len(resultados)))
        for col, (a, r) in zip(cols, resultados.items()):
            if r is None or not r["ruta"]: continue
            fig, ax = plt.subplots(figsize=(4, 4))
            ax.plot([pts[i][0] for i in r["ruta"]], [pts[i][1] for i in r["ruta"]], "-", color="#2a78d6", lw=1.5)
            ax.scatter([q[0] for q in pts[1:]], [q[1] for q in pts[1:]], color="#eb6834", zorder=3)
            ax.scatter(*pts[0], color="#0f2a43", marker="s", s=80, zorder=4)
            for i, q in enumerate(pts): ax.annotate(str(i), q, xytext=(4, 4), textcoords="offset points", fontsize=8)
            ax.set_title(f"{a}\ncosto {r['costo']:.1f}", fontsize=10); ax.set_xticks([]); ax.set_yticks([])
            col.pyplot(fig); plt.close(fig)
        if ref is None:
            st.info("Agrega Held-Karp o Branch and Bound para calcular la desviación respecto del óptimo.")
    st.caption("Cada algoritmo corre en un proceso independiente del programa en C++ (así la memoria pico no se mezcla). Cuadrado azul: centro de distribución.")

with tab2:
    P = pd.read_csv("pruebas_pequenas.csv"); M = pd.read_csv("pruebas_medianas.csv"); Gd = pd.read_csv("pruebas_grandes.csv")
    st.subheader("Tiempo mediano de los algoritmos exactos (instancias uniformes)")
    T = pd.concat([P, M]); T = T[T["escenario"] == "uniforme"]
    st.line_chart(T.pivot_table(index="n", columns="algoritmo", values="tiempo_mediana_ms", aggfunc="median"), y_label="ms")
    st.subheader("Memoria pico (MB)")
    mem = pd.read_csv("memoria.csv"); mem["MB"] = mem["pico_kb"] / 1024
    st.dataframe(mem.pivot_table(index="n", columns="alg", values="MB").round(1), width="stretch")
    st.subheader("Costo medio en instancias grandes (50 a 1000 clientes)")
    st.dataframe(Gd[Gd["escenario"] == "uniforme"].pivot_table(index="n", columns="algoritmo", values="costo", aggfunc="mean").round(1), width="stretch")
