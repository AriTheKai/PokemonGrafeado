// main.cpp - Programa principal. Un modo de ejecucion por experimento.
#include <chrono>
#include <cmath>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <set>
#include <unordered_map>
#include "algoritmos.hpp"

using Reloj = std::chrono::steady_clock;
static volatile double sumidero = 0;  // evita que el compilador elimine las llamadas que se cronometran

struct Opciones {
    std::string modo, datos = "datos_json", origen, destino;
    unsigned mask = ~0u;       // por defecto no se filtra por habilidades de aristas (el dataset actual no las usa)
    bool maskDada = false;
    bool estricto = false;     // Pokemon pedidos que no estan en ningun nodo => legendario bloqueado
    int rep = 200;             // repeticiones para medir tiempos
    int maxExacto = 12;        // maximo de objetivos para la busqueda exhaustiva con poda
};

static std::string fmt(double d) { std::ostringstream s; s << d; return s.str(); }

static void uso() {
    std::cout <<
R"(Uso: grafos <modo> [opciones]

Modos:
  ◓ resumen       Tamño del grafo, tipos de nodo, componentes, requisitos detectados.
  ◓ caminos       BFS y Dijkstra (lista y matriz). Necesita "--origen". Con "--destino" muestra el camino.
  ◓ componentes   Componentes conexas (sin tener en cuenta el sentido de los arcos).
  ◓ fuertes       Componentes fuertemente conexas (respeta el sentido de los arcos).
  ◓ criticos      Puntos de articulacion (Tarjan; el grafo se trata como no dirigido).
  ◓ estados       Dijkstra sobre (nodo, Pokemon conseguidos): coste real de cada legendario respetando "requiere_en_equipo". Necesita "--origen".
  ◓ orden         Orden topologico (Kahn y DFS) de las dependencias, y deteccion de ciclos.
  ◓ viajante      Floyd + orden de captura mas corto: heuristica, busqueda con poda y DP. Necesita "--origen".

Opciones:
  --datos CARPETA   carpeta con Rutas.json, Aristas.json, Apariciones.json y Legendarios.json (por defecto: datos_json)
  --origen ID       nodo de partida (id o nombre)
  --destino ID      nodo destino (modo caminos)
  --estricto        los Pokemon pedidos que no estan en ningun nodo (Castform, Reshiram) NO se dan por conseguidos: los legendarios que dependen de ellos quedan bloqueados.
  --mask N          habilidades (bits) para filtrar aristas con "requisito"; estados empieza con N (por defecto 0)
  --rep N           repeticiones para medir tiempos (por defecto 200)
  --max-exacto N    maximo de objetivos para la busqueda con poda (por defecto 12)
)";
}

static int nodoObligatorio(const Grafo& g, const std::string& nombre, const char* opcion) {
    if (nombre.empty()) throw std::runtime_error(std::string("Falta la opcion ") + opcion);
    int v = g.resolver(nombre);
    if (v < 0) throw std::runtime_error("Nodo desconocido: '" + nombre + "'");
    return v;
}

template <class F>
static double medirMs(int rep, F f) {  // tiempo medio en milisegundos
    auto t0 = Reloj::now();
    for (int i = 0; i < rep; i++) f();
    return std::chrono::duration<double, std::milli>(Reloj::now() - t0).count() / rep;
}

static std::string etiqueta(const Grafo& g, int v) { return g.nombre[v] + " [" + g.idNodo[v] + "]"; }

static void imprimirCamino(const Grafo& g, const std::vector<int>& p) {
    for (size_t i = 0; i < p.size(); i++) std::cout << (i ? " -> " : "") << g.nombre[p[i]];
    std::cout << "\n";
}

static void imprimirCondiciones(const Legendario& leg) {
    auto lista = [](const char* tit, const std::vector<std::string>& v) {
        std::cout << " [" << tit << ": ";
        for (size_t i = 0; i < v.size(); i++) std::cout << (i ? ", " : "") << v[i];
        std::cout << "]";
    };
    if (!leg.requiereCapturados.empty()) lista("req_capturados", leg.requiereCapturados);
    if (!leg.requiereEnEquipo.empty()) lista("req_equipo", leg.requiereEnEquipo);
    if (!leg.condicionEquipo.empty()) std::cout << " [cond_equipo: " << leg.condicionEquipo << " (no modelable)]";
    if (leg.viaIntercambio) std::cout << " [via_intercambio]";
}

//modos
static void modoResumen(const Grafo& g, const Opciones& o, const std::vector<Legendario>& legs, const InfoRequisitos& info) {
    std::map<std::string, int> tipos;
    for (const auto& t : g.tipo) tipos[t.empty() ? "(sin tipo)" : t]++;
    std::vector<int> comp, fu;
    int nc = componentes(simetrizado(g), ~0u, comp);
    int nf = fuertementeConexas(g, ~0u, fu);
    size_t totalApar = 0;
    for (const auto& ap : g.apariciones) totalApar += ap.size();
    int nleg = 0;
    for (const auto& l : legs) if (l.clase != "objeto") nleg++;
    std::cout << "Carpeta de datos: " << o.datos << "\n";
    std::cout << "Nodos: " << g.n << "\nArcos: " << g.arcos() << "  (aristas logicas: " << g.aristas()
              << ", arcos de un solo sentido: " << g.unSentido() << ")\n";
    for (auto& kv : tipos) std::cout << "  tipo " << kv.first << ": " << kv.second << "\n";
    std::cout << "Componentes conexas (sin sentidos): " << nc << "\n";
    std::cout << "Componentes fuertemente conexas (con sentidos): " << nf << "\n";
    std::cout << "Entradas de apariciones registradas: " << totalApar << "\n";
    std::cout << "Legendarios: " << nleg << "\n";
    std::cout << "\nPokemon pedidos 'en equipo' que se consiguen en el mapa (se convierten en requisitos):\n";
    if (info.items.empty()) std::cout << "  (ninguno)\n";
    for (size_t k = 0; k < info.items.size(); k++) {
        std::cout << "  " << info.items[k] << " (bit " << info.bitItem[k] << ") en:";
        for (const auto& n : info.nodosItem[k]) std::cout << " " << n;
        std::cout << "\n";
    }
    for (const auto& x : info.sinSitio)
        std::cout << "AVISO: '" << x << "' se pide 'en equipo' pero no aparece en ningun nodo de Apariciones.json. "
                  << (o.estricto ? "Con --estricto los legendarios que lo necesitan quedan bloqueados." : "Se asume que ya se tiene al empezar (usa --estricto para no asumirlo).") << "\n";
    for (const auto& c : info.condiciones) std::cout << "AVISO: condicion no modelable con el mapa: " << c << "\n";
}

static void modoCaminos(const Grafo& g, const Opciones& o) {
    int s = nodoObligatorio(g, o.origen, "--origen");
    std::vector<int> dist, prev;
    bfs(g, s, o.mask, dist, prev);
    ResDij dl = dijkstraLista(g, s, o.mask);
    auto C = matrizCostes(g, o.mask);
    ResDij dm = dijkstraMatriz(C, s);
    bool igual = true;
    for (int v = 0; v < g.n; v++) if (std::abs(dl.dist[v] - dm.dist[v]) > 1e-9) igual = false;

    std::cout << "Origen: " << etiqueta(g, s) << "  (mascara de habilidades: " << o.mask << ")\n";
    std::cout << "Dijkstra con lista y con matriz dan las mismas distancias: " << (igual ? "si" : "NO (revisar)") << "\n\n";
    if (!o.destino.empty()) {
        int t = nodoObligatorio(g, o.destino, "--destino");
        std::cout << "Destino: " << etiqueta(g, t) << "\n";
        if (dist[t] < 0) { std::cout << "No es alcanzable con esas habilidades.\n"; }
        else {
            std::cout << "BFS (saltos): " << dist[t] << "\n  camino: "; imprimirCamino(g, reconstruir(prev, s, t));
            std::cout << "Dijkstra (coste): " << fmt(dl.dist[t]) << "\n  camino: "; imprimirCamino(g, reconstruir(dl.prev, s, t));
        }
    } else {
        std::cout << std::left << std::setw(34) << "nodo" << std::setw(10) << "saltos" << "coste\n";
        for (int v = 0; v < g.n; v++)
            std::cout << std::left << std::setw(34) << etiqueta(g, v)
                      << std::setw(10) << (dist[v] < 0 ? std::string("-") : std::to_string(dist[v]))
                      << (dl.dist[v] >= INF ? std::string("inalcanzable") : fmt(dl.dist[v])) << "\n";
    }
    std::cout << "\nTiempos medios (" << o.rep << " repeticiones, ms):\n";
    std::vector<int> d2, p2;
    std::cout << "  BFS:                       " << medirMs(o.rep, [&] { bfs(g, s, o.mask, d2, p2); sumidero = sumidero + d2[0]; }) << "\n";
    std::cout << "  Dijkstra lista + cola:     " << medirMs(o.rep, [&] { auto r = dijkstraLista(g, s, o.mask); sumidero = sumidero + r.dist[0]; }) << "\n";
    std::cout << "  Dijkstra matriz O(V^2):    " << medirMs(o.rep, [&] { auto r = dijkstraMatriz(C, s); sumidero = sumidero + r.dist[0]; }) << "\n";
}

static void modoComponentes(const Grafo& g, const Opciones& o) {
    std::vector<int> comp;
    int nc = componentes(simetrizado(g), o.mask, comp);
    std::cout << "Componentes conexas (sin tener en cuenta el sentido de los arcos): " << nc << "\n";
    for (int c = 0; c < nc; c++) {
        int cnt = 0;
        std::string lista;
        for (int v = 0; v < g.n; v++) if (comp[v] == c) { cnt++; if (cnt <= 8) lista += (cnt > 1 ? ", " : "") + g.nombre[v]; }
        std::cout << "  #" << c << ": " << cnt << " nodos (" << lista << (cnt > 8 ? ", ..." : "") << ")\n";
    }
}

static void modoFuertes(const Grafo& g, const Opciones& o) {
    std::vector<int> comp;
    int nc = fuertementeConexas(g, o.mask, comp);
    std::cout << "Componentes fuertemente conexas: " << nc << "\n";
    for (int c = 0; c < nc; c++) {
        int cnt = 0;
        std::string lista;
        for (int v = 0; v < g.n; v++) if (comp[v] == c) { cnt++; if (cnt <= 8) lista += (cnt > 1 ? ", " : "") + g.nombre[v]; }
        std::cout << "  #" << c << ": " << cnt << " nodos (" << lista << (cnt > 8 ? ", ..." : "") << ")\n";
    }
    std::cout << "Tiempo medio: " << medirMs(o.rep, [&] { std::vector<int> c2; sumidero = sumidero + fuertementeConexas(g, o.mask, c2); }) << " ms\n";
}

static void modoCriticos(const Grafo& g0, const Opciones& o) {
    Grafo g = simetrizado(g0);  // el algoritmo esta definido para grafos no dirigidos
    double ms = medirMs(o.rep, [&] { Articulacion x(g, o.mask); sumidero = sumidero + x.calcular().size(); });
    Articulacion a(g, o.mask);
    std::vector<int> ap = a.calcular();
    std::cout << "Puntos de articulacion (grafo tratado como no dirigido): " << ap.size() << " (mascara " << o.mask << ")\n";
    for (int v : ap) std::cout << "  " << etiqueta(g, v) << "\n";
    std::cout << "Tiempo medio: " << ms << " ms\n";
}

// Mejor estado final para un objetivo: el de menor coste cuya mascara contiene 'need'.
struct MejorEstado { double coste = INF; long long estado = -1; };
static MejorEstado mejorEstado(const ResEstados& r, int nodo, unsigned need) {
    MejorEstado b;
    unsigned lim = (1u << r.K) - 1;
    for (unsigned m = 0; m <= lim; m++) {
        if ((m & need) != need) continue;
        size_t st = ((size_t)nodo << r.K) | m;
        if (r.dist[st] < b.coste) { b.coste = r.dist[st]; b.estado = (long long)st; }
    }
    return b;
}
static std::vector<int> rutaEstados(const ResEstados& r, long long fin) {
    std::vector<int> ruta;
    for (long long st = fin; st != -1; st = r.prev[st]) ruta.push_back((int)((size_t)st >> r.K));
    std::reverse(ruta.begin(), ruta.end());
    return ruta;
}

static void modoEstados(const Grafo& g, const Opciones& o, const std::vector<Legendario>& legs) {
    int s = nodoObligatorio(g, o.origen, "--origen");
    unsigned m0 = o.maskDada ? o.mask : 0u;
    ResEstados r = dijkstraEstados(g, s, m0);
    unsigned lim = (1u << r.K) - 1;
    std::cout << "Origen: " << etiqueta(g, s) << "  habilidades iniciales: " << m0 << "  (bits usados: " << r.K << ", estados posibles: " << r.dist.size() << ")\n";
    std::cout << "Aplica 'requiere_en_equipo' (Pokemon que se consiguen en el mapa). Las dependencias de captura\n"
                 "(requiere_capturados) se estudian en los modos 'orden' y 'viajante'.\n\n";
    for (const auto& l : legs) {
        if (l.clase == "objeto") continue;
        std::cout << "\n" << " ☁︎ " << l.nombre << " se encuentra en " << g.nombre[l.nodo];
        imprimirCondiciones(l);
        std::cout << "\n";
        if (l.bloqueado) { std::cout << "     BLOQUEADO (--estricto): depende de algo que no esta en el mapa\n"; continue; }
        MejorEstado b = mejorEstado(r, l.nodo, l.req & lim);
        if (b.estado < 0 || b.coste >= INF) { std::cout << "     INALCANZABLE con esos requisitos\n"; continue; }
        std::cout << "     coste " << fmt(b.coste) << "   ruta: ";
        imprimirCamino(g, rutaEstados(r, b.estado));
    }
    std::cout << "\n" << "Tiempo medio: " << medirMs(o.rep, [&] { auto x = dijkstraEstados(g, s, m0); sumidero = sumidero + x.dist[0]; }) << " ms\n";
}

static bool ordenValido(const std::vector<int>& orden, const std::vector<std::pair<int, int>>& deps) {
    std::vector<int> pos(orden.size(), -1);
    for (size_t i = 0; i < orden.size(); i++) pos[orden[i]] = (int)i;
    for (auto [a, b] : deps) if (pos[a] < 0 || pos[b] < 0 || pos[a] > pos[b]) return false;
    return true;
}

static std::string nombreMostrar(const Legendario& l) { return l.clase == "objeto" ? l.nombre + "[recoger]" : l.nombre; }

static void modoOrden(const std::vector<Legendario>& legs, const std::vector<std::pair<int, int>>& deps, const Opciones& o) {
    if (legs.empty()) throw std::runtime_error("Hace falta Legendarios.json con elementos");
    int n = (int)legs.size();
    bool c1, c2;
    auto k = ordenKahn(n, deps, c1);
    auto d = ordenDFS(n, deps, c2);
    std::cout << "Elementos: " << n << " legendarios y objetos a recoger que crean " << deps.size() << " dependencias: " << "\n";
    if (c1 || c2) {
        std::cout << "El grafo de dependencias tiene un CICLO: no existe orden topologico (revisar Legendarios.json).\n";
        std::cout << "  Kahn detecta ciclo: " << (c1 ? "si" : "no") << "   DFS detecta ciclo: " << (c2 ? "si" : "no") << "\n";
        return;
    }
    std::cout << "\n" << "Es un DAG (sin ciclos).\n";
    std::cout << "\n" << "Orden Kahn: "; for (size_t i = 0; i < k.size(); i++) std::cout << (i ? ", " : "") << nombreMostrar(legs[k[i]]);
    std::cout << "\n  ¿valido?: " << (ordenValido(k, deps) ? "si" : "NO") << "\n";
    std::cout << "\n" << "Orden DFS:  "; for (size_t i = 0; i < d.size(); i++) std::cout << (i ? ", " : "") << nombreMostrar(legs[d[i]]);
    std::cout << "\n  ¿valido?: " << (ordenValido(d, deps) ? "si" : "NO") << "\n";
    std::cout << "\n" << "Los dos ordenes " << (k == d ? "coinciden" : "son distintos (los dos son correctos ya que el orden topologico no es unico)") << ".\n";
    std::cout << "Tiempo medio (ms): Kahn " << medirMs(o.rep, [&] { bool c; sumidero = sumidero + ordenKahn(n, deps, c).size(); })
              << "  DFS " << medirMs(o.rep, [&] { bool c; sumidero = sumidero + ordenDFS(n, deps, c).size(); }) << "\n";
}

//Viajante: orden de captura respetando precedencias
struct Exacto {  // busqueda exhaustiva con poda (diapositivas para TSP)
    const std::vector<std::vector<double>>& D; const std::vector<unsigned>& pred; int m;
    double mejor = INF; std::vector<int> mejorOrden, actual; long long nodos = 0;
    Exacto(const std::vector<std::vector<double>>& d, const std::vector<unsigned>& p, int mm) : D(d), pred(p), m(mm) {}
    void rec(int ult, unsigned vis, double coste) {
        nodos++;
        if (coste >= mejor) return;                          // poda
        if (vis == (1u << (m + 1)) - 1) { mejor = coste; mejorOrden = actual; return; }
        for (int j = 1; j <= m; j++) {
            if (vis >> j & 1) continue;
            if (pred[j] & ~vis) continue;                    // faltan predecesores por capturar
            if (D[ult][j] >= INF) continue;
            actual.push_back(j);
            rec(j, vis | (1u << j), coste + D[ult][j]);
            actual.pop_back();
        }
    }
};

// EXTENSION (no está en la teoría pero esq sino no sale bien): programacion dinamica sobre subconjuntos (Held-Karp) que solo
// visita subconjuntos validos respecto a las precedencias. Estado = (conjunto capturado, ultimo objetivo).
static bool exactoDP(const std::vector<std::vector<double>>& D, const std::vector<unsigned>& pred, int m,
                     double& mejor, std::vector<int>& orden, long long& estados) {
    if (m > 24) return false;
    using Clave = unsigned long long;                        // (mascara << 5) | ultimo
    struct Info { double c; Clave padre; };
    std::vector<std::unordered_map<Clave, Info>> capa(m + 1);
    capa[0][0] = {0.0, 0};
    estados = 1;
    for (int k = 0; k < m; k++) {
        for (const auto& kv : capa[k]) {
            unsigned mask = (unsigned)(kv.first >> 5);
            int ult = (int)(kv.first & 31);
            for (int j = 1; j <= m; j++) {
                if (mask >> j & 1) continue;
                if (pred[j] & ~mask) continue;
                if (D[ult][j] >= INF) continue;
                Clave nk = ((Clave)(mask | (1u << j)) << 5) | (Clave)j;
                double nc = kv.second.c + D[ult][j];
                auto it = capa[k + 1].find(nk);
                if (it == capa[k + 1].end()) { capa[k + 1][nk] = {nc, kv.first}; estados++; }
                else if (nc < it->second.c) it->second = {nc, kv.first};
            }
        }
    }
    mejor = INF;
    Clave fin = 0;
    for (const auto& kv : capa[m]) if (kv.second.c < mejor) { mejor = kv.second.c; fin = kv.first; }
    if (mejor >= INF) return false;
    orden.clear();
    Clave cur = fin;
    for (int k = m; k >= 1; k--) {
        orden.push_back((int)(cur & 31));
        cur = capa[k].at(cur).padre;
    }
    std::reverse(orden.begin(), orden.end());
    return true;
}

struct Plan {
    int s = -1, m = 0;
    std::vector<int> idx;                      // posicion en legs de cada objetivo 1..m
    std::vector<std::vector<double>> D;        // (m+1)x(m+1); fila/columna 0 = origen
    std::vector<unsigned> pred;
    std::vector<std::string> avisos;
    double msFloyd = 0;
    bool hayH = false; double costeH = INF, msH = 0; std::vector<int> ordH;
    bool hayB = false, omitidaB = false; double costeB = INF, msB = 0; long long nodosB = 0; std::vector<int> ordB;
    bool hayDP = false; double costeDP = INF, msDP = 0; long long estadosDP = 0; std::vector<int> ordDP;
};

static Plan planificar(const Grafo& g, const Opciones& o, const std::vector<Legendario>& legs, const std::vector<std::pair<int, int>>& deps) {
    Plan pl;
    pl.s = nodoObligatorio(g, o.origen, "--origen");
    if (legs.empty()) throw std::runtime_error("Hace falta Legendarios.json con elementos");
    auto t0 = Reloj::now();
    auto F = floyd(g, o.mask);
    pl.msFloyd = std::chrono::duration<double, std::milli>(Reloj::now() - t0).count();
    std::vector<int> lugar(legs.size(), -1);
    for (size_t i = 0; i < legs.size(); i++) {
        if (legs[i].bloqueado) { pl.avisos.push_back(legs[i].nombre + ": bloqueado (--estricto), se excluye"); continue; }
        if (F[pl.s][legs[i].nodo] >= INF) { pl.avisos.push_back(legs[i].nombre + ": no es alcanzable desde el origen, se excluye"); continue; }
        lugar[i] = (int)pl.idx.size() + 1;
        pl.idx.push_back((int)i);
    }
    pl.m = (int)pl.idx.size();
    int m = pl.m;
    std::vector<int> nodos = {pl.s};
    for (int i : pl.idx) nodos.push_back(legs[i].nodo);
    pl.D.assign(m + 1, std::vector<double>(m + 1, INF));
    for (int i = 0; i <= m; i++) for (int j = 0; j <= m; j++) pl.D[i][j] = F[nodos[i]][nodos[j]];
    pl.pred.assign(m + 1, 0);
    for (auto [a, b] : deps) if (lugar[a] > 0 && lugar[b] > 0) pl.pred[lugar[b]] |= 1u << lugar[a];
    if (m == 0) return pl;

    // Heuristica voraz: ir siempre al objetivo disponible mas cercano
    t0 = Reloj::now();
    unsigned vis = 1; int ult = 0; double c = 0; bool fallo = false;
    for (int paso = 0; paso < m; paso++) {
        int best = -1;
        for (int j = 1; j <= m; j++) {
            if (vis >> j & 1 || (pl.pred[j] & ~vis) || pl.D[ult][j] >= INF) continue;
            if (best == -1 || pl.D[ult][j] < pl.D[ult][best]) best = j;
        }
        if (best == -1) { fallo = true; break; }
        c += pl.D[ult][best]; pl.ordH.push_back(best); vis |= 1u << best; ult = best;
    }
    pl.msH = std::chrono::duration<double, std::milli>(Reloj::now() - t0).count();
    pl.hayH = !fallo; pl.costeH = c;

    // Busqueda exhaustiva con poda (solo si hay pocos objetivos)
    if (m <= o.maxExacto) {
        Exacto ex(pl.D, pl.pred, m);
        t0 = Reloj::now();
        ex.rec(0, 1u, 0);
        pl.msB = std::chrono::duration<double, std::milli>(Reloj::now() - t0).count();
        pl.hayB = ex.mejor < INF; pl.costeB = ex.mejor; pl.ordB = ex.mejorOrden; pl.nodosB = ex.nodos;
    } else pl.omitidaB = true;

    // DP sobre subconjuntos
    t0 = Reloj::now();
    pl.hayDP = exactoDP(pl.D, pl.pred, m, pl.costeDP, pl.ordDP, pl.estadosDP);
    pl.msDP = std::chrono::duration<double, std::milli>(Reloj::now() - t0).count();
    return pl;
}

static std::string nombreObj(const Plan& pl, const std::vector<Legendario>& legs, int j) { return nombreMostrar(legs[pl.idx[j - 1]]); }

static void modoViajante(const Grafo& g, const Opciones& o, const std::vector<Legendario>& legs, const std::vector<std::pair<int, int>>& deps) {
    Plan pl = planificar(g, o, legs, deps);
    for (const auto& a : pl.avisos) std::cout << "Aviso: " << a << "\n";
    if (pl.m == 0) { std::cout << "Ningun objetivo alcanzable.\n"; return; }
    auto imprimir = [&](const std::vector<int>& ord) {
        std::cout << "    " << g.nombre[pl.s];
        for (int j : ord) std::cout << " -> " << nombreObj(pl, legs, j);
        std::cout << "\n";
    };
    std::cout << "Origen: " << etiqueta(g, pl.s) << "  objetivos: " << pl.m << " legendarios y objetos a recoger  (Floyd sobre " << g.n << " nodos: " << pl.msFloyd << " ms)\n";
    std::cout << "\nHeuristica (objetivo disponible mas cercano):\n";
    if (!pl.hayH) std::cout << "    no completa el recorrido (precedencias/alcanzabilidad)\n";
    else { std::cout << "    coste " << fmt(pl.costeH) << "  tiempo " << pl.msH << " ms\n"; imprimir(pl.ordH); }

    std::cout << "\nBusqueda exhaustiva con poda:\n";
    if (pl.omitidaB) std::cout << "    omitida: " << pl.m << " objetivos > --max-exacto " << o.maxExacto << "\n";
    else if (!pl.hayB) std::cout << "    no existe orden valido\n";
    else { std::cout << "    coste " << fmt(pl.costeB) << "  tiempo " << pl.msB << " ms  nodos explorados " << pl.nodosB << "\n"; imprimir(pl.ordB); }

    std::cout << "\nProgramacion dinamica sobre subconjuntos:\n";
    if (!pl.hayDP) std::cout << "    no disponible (mas de 24 objetivos o sin orden valido)\n";
    else { std::cout << "    coste " << fmt(pl.costeDP) << "  tiempo " << pl.msDP << " ms  estados " << pl.estadosDP << "\n"; imprimir(pl.ordDP); }

    if (pl.hayDP && pl.hayB) std::cout << "\nPoda y DP dan el mismo coste: " << (std::abs(pl.costeB - pl.costeDP) < 1e-9 ? "si" : "NO (revisar)") << "\n";
    if (pl.hayDP && pl.hayH && pl.costeDP > 0)
        std::cout << "\nHeuristica frente al optimo: " << std::fixed << std::setprecision(1) << (pl.costeH - pl.costeDP) / pl.costeDP * 100 << " % de mas\n";
    else if (pl.hayB && pl.hayH && pl.costeB > 0)
        std::cout << "\nHeuristica frente al optimo: " << std::fixed << std::setprecision(1) << (pl.costeH - pl.costeB) / pl.costeB * 100 << " % de mas\n";
}

int main(int argc, char** argv) {
    try {
        if (argc < 2 || std::string(argv[1]) == "-h" || std::string(argv[1]) == "--help") { uso(); return argc < 2 ? 1 : 0; }
        Opciones o; o.modo = argv[1];
        for (int i = 2; i < argc; i++) {
            std::string a = argv[i];
            auto val = [&]() -> std::string { if (i + 1 >= argc) throw std::runtime_error("Falta el valor de " + a); return argv[++i]; };
            if (a == "--datos") o.datos = val();
            else if (a == "--origen") o.origen = val();
            else if (a == "--destino") o.destino = val();
            else if (a == "--estricto") o.estricto = true;
            else if (a == "--mask") { o.mask = (unsigned)std::stoul(val()); o.maskDada = true; }
            else if (a == "--rep") o.rep = std::max(1, std::stoi(val()));
            else if (a == "--max-exacto") o.maxExacto = std::stoi(val());
            else throw std::runtime_error("Opcion desconocida: " + a);
        }
        Grafo g = cargarGrafo(o.datos);
        auto legs = cargarLegendarios(o.datos, g);
        InfoRequisitos info = prepararRequisitos(g, legs, o.estricto);
        auto deps = cargarDependencias(legs);
        if (o.modo == "resumen") modoResumen(g, o, legs, info);
        else if (o.modo == "caminos") modoCaminos(g, o);
        else if (o.modo == "componentes") modoComponentes(g, o);
        else if (o.modo == "fuertes") modoFuertes(g, o);
        else if (o.modo == "criticos") modoCriticos(g, o);
        else if (o.modo == "estados") modoEstados(g, o, legs);
        else if (o.modo == "orden") modoOrden(legs, deps, o);
        else if (o.modo == "viajante") modoViajante(g, o, legs, deps);
        else { std::cerr << "Modo desconocido: " << o.modo << "\n\n"; uso(); return 1; }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
