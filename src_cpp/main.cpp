// main.cpp - Programa principal adaptado a los datasets JSON.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "algoritmos.hpp"

using Reloj = std::chrono::steady_clock;
static volatile double sumidero = 0;

struct Opciones {
    std::string modo, datos = "datos_json", origen, destino;
    unsigned mask = ~0u;
    bool maskDada = false;
    int rep = 200;
    int maxExacto = 12;
};

static std::string fmt(double d) { std::ostringstream s; s << d; return s.str(); }

static void uso() {
    std::cout <<
R"(Uso: grafos <modo> [opciones]

Modos:
  resumen       Tamano del grafo, tipos de rutas, componentes, apariciones y legendarios.
  caminos       BFS y Dijkstra (lista y matriz). Necesita --origen. Con --destino muestra el camino.
  componentes   Componentes conexas.
  criticos      Puntos de articulacion (Tarjan).
  estados       Dijkstra sobre estados (nodo, habilidades). Necesita --origen; --mask = habilidades iniciales.
  orden         Orden topologico (Kahn y DFS) de dependencias entre legendarios, y deteccion de ciclos.
  viajante      Floyd + orden de captura: busqueda exacta frente a heuristica. Necesita --origen.

Opciones:
  --datos CARPETA   carpeta con Rutas.json, Aristas.json, Apariciones.json y Legendarios.json (por defecto: datos_json)
  --origen NOMBRE   nodo de partida (id o nombre)
  --destino NOMBRE  nodo destino (modo caminos)
  --mask N          habilidades como numero (bits). Por defecto: caminos/criticos/viajante usan todas
                    y estados empieza con 0.
  --rep N           repeticiones para medir tiempos (por defecto 200)
  --max-exacto N    maximo de objetivos para la busqueda exacta (por defecto 12)
)";
}

static int nodoObligatorio(const Grafo& g, const std::string& nombre, const char* opcion) {
    if (nombre.empty()) throw std::runtime_error(std::string("Falta la opcion ") + opcion);
    int v = g.resolver(nombre);
    if (v < 0) throw std::runtime_error("Nodo desconocido: '" + nombre + "'");
    return v;
}

template <class F>
static double medirMs(int rep, F f) {
    auto t0 = Reloj::now();
    for (int i = 0; i < rep; i++) f();
    return std::chrono::duration<double, std::milli>(Reloj::now() - t0).count() / rep;
}

static void imprimirCamino(const Grafo& g, const std::vector<int>& p) {
    for (size_t i = 0; i < p.size(); i++) std::cout << (i ? " -> " : "") << g.nombre[p[i]] << " (" << g.idNodo[p[i]] << ")";
    std::cout << "\n";
}

static void imprimirCondiciones(const Legendario& leg) {
    if (!leg.requiereCapturados.empty()) {
        std::cout << " [req_capturados: ";
        for (size_t i = 0; i < leg.requiereCapturados.size(); i++) std::cout << (i ? ", " : "") << leg.requiereCapturados[i];
        std::cout << "]";
    }
    if (!leg.requiereEnEquipo.empty()) {
        std::cout << " [req_equipo: ";
        for (size_t i = 0; i < leg.requiereEnEquipo.size(); i++) std::cout << (i ? ", " : "") << leg.requiereEnEquipo[i];
        std::cout << "]";
    }
    if (!leg.condicionEquipo.empty()) {
        std::cout << " [cond_equipo: " << leg.condicionEquipo << "]";
    }
    if (leg.viaIntercambio) {
        std::cout << " [via_intercambio: true]";
    }
}

static void modoResumen(const Grafo& g, const Opciones& o, const std::vector<Legendario>& legs) {
    std::map<std::string, int> tipos;
    for (const auto& t : g.tipo) tipos[t.empty() ? "(sin tipo)" : t]++;
    std::vector<int> comp;
    int nc = componentes(g, ~0u, comp);
    size_t totalApar = 0;
    for (const auto& ap : g.apariciones) totalApar += ap.size();

    std::cout << "Carpeta de datos: " << o.datos << "\n";
    std::cout << "Nodos: " << g.n << "\nAristas registradas: " << g.aristas() << "\n";
    for (auto& kv : tipos) std::cout << "  tipo " << kv.first << ": " << kv.second << "\n";
    std::cout << "Componentes conexas (ignorando requisitos): " << nc << "\n";
    std::cout << "Entradas de apariciones registradas: " << totalApar << "\n";
    std::cout << "Bits de habilidades usados: " << bitsNecesarios(g) << "\n";
    std::cout << "Legendarios: " << legs.size() << "\n";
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

    std::cout << "Origen: " << g.nombre[s] << " (" << g.idNodo[s] << ")  (mascara de habilidades: " << o.mask << ")\n";
    std::cout << "Dijkstra con lista y con matriz dan las mismas distancias: " << (igual ? "si" : "NO (revisar)") << "\n\n";
    if (!o.destino.empty()) {
        int t = nodoObligatorio(g, o.destino, "--destino");
        std::cout << "Destino: " << g.nombre[t] << " (" << g.idNodo[t] << ")\n";
        if (dist[t] < 0) { std::cout << "No es alcanzable con esas habilidades.\n"; }
        else {
            std::cout << "BFS (saltos): " << dist[t] << "\n  camino: "; imprimirCamino(g, reconstruir(prev, s, t));
            std::cout << "Dijkstra (coste): " << fmt(dl.dist[t]) << "\n  camino: "; imprimirCamino(g, reconstruir(dl.prev, s, t));
        }
    } else {
        std::cout << std::left << std::setw(34) << "nodo" << std::setw(10) << "saltos" << "coste\n";
        for (int v = 0; v < g.n; v++) {
            std::string etiq = g.nombre[v] + " [" + g.idNodo[v] + "]";
            std::cout << std::left << std::setw(34) << etiq
                      << std::setw(10) << (dist[v] < 0 ? std::string("-") : std::to_string(dist[v]))
                      << (dl.dist[v] >= INF ? std::string("inalcanzable") : fmt(dl.dist[v])) << "\n";
        }
    }
    std::cout << "\nTiempos medios (" << o.rep << " repeticiones, ms):\n";
    std::vector<int> d2, p2;
    std::cout << "  BFS:                       " << medirMs(o.rep, [&] { bfs(g, s, o.mask, d2, p2); sumidero = sumidero + d2[0]; }) << "\n";
    std::cout << "  Dijkstra lista + cola:     " << medirMs(o.rep, [&] { auto r = dijkstraLista(g, s, o.mask); sumidero = sumidero + r.dist[0]; }) << "\n";
    std::cout << "  Dijkstra matriz O(V^2):    " << medirMs(o.rep, [&] { auto r = dijkstraMatriz(C, s); sumidero = sumidero + r.dist[0]; }) << "\n";
}

static void modoComponentes(const Grafo& g, const Opciones& o) {
    std::vector<int> comp;
    int nc = componentes(g, o.mask, comp);
    std::cout << "Componentes conexas: " << nc << "\n";
    for (int c = 0; c < nc; c++) {
        std::cout << "  #" << c << ": ";
        bool primero = true; int cnt = 0;
        for (int v = 0; v < g.n; v++) if (comp[v] == c) { std::cout << (primero ? "" : ", ") << g.nombre[v] << " (" << g.idNodo[v] << ")"; primero = false; cnt++; }
        std::cout << "  (" << cnt << " nodos)\n";
    }
}

static void modoCriticos(const Grafo& g, const Opciones& o) {
    Articulacion a(g, o.mask);
    std::vector<int> ap;
    double ms = medirMs(o.rep, [&] { Articulacion x(g, o.mask); sumidero = sumidero + x.calcular().size(); });
    ap = a.calcular();
    std::cout << "Puntos de articulacion: " << ap.size() << " (mascara " << o.mask << ")\n";
    for (int v : ap) std::cout << "  " << g.nombre[v] << " (" << g.idNodo[v] << ")\n";
    std::cout << "Tiempo medio: " << ms << " ms\n";
}

static void modoEstados(const Grafo& g, const Opciones& o, const std::vector<Legendario>& legs) {
    int s = nodoObligatorio(g, o.origen, "--origen");
    unsigned m0 = o.maskDada ? o.mask : 0u;
    ResEstados r = dijkstraEstados(g, s, m0);
    unsigned lim = (1u << r.K) - 1;
    std::cout << "Origen: " << g.nombre[s] << " (" << g.idNodo[s] << ")  habilidades iniciales: " << m0 << "  (bits usados: " << r.K << ", estados posibles: " << r.dist.size() << ")\n";
    std::vector<std::pair<std::string, const Legendario*>> objs;
    for (const auto& l : legs) objs.push_back({l.nombre + " @ " + g.nombre[l.nodo], &l});
    if (objs.empty() && !o.destino.empty()) { int t = nodoObligatorio(g, o.destino, "--destino"); objs.push_back({g.nombre[t], nullptr}); }
    if (objs.empty()) for (int v = 0; v < g.n; v++) objs.push_back({g.nombre[v], nullptr});
    for (const auto& ob : objs) {
        int nodoObj = ob.second ? ob.second->nodo : g.resolver(ob.first);
        if (nodoObj < 0) nodoObj = 0;
        size_t mejor = (size_t)-1; double d = INF;
        for (unsigned m = 0; m <= lim; m++) { size_t st = ((size_t)nodoObj << r.K) | m; if (r.dist[st] < d) { d = r.dist[st]; mejor = st; } }
        if (mejor == (size_t)-1) { std::cout << "  " << ob.first << ": INALCANZABLE\n"; continue; }
        std::vector<std::string> ruta;
        for (long long st = (long long)mejor; st != -1; st = r.prev[st]) ruta.push_back(g.nombre[(size_t)st >> r.K]);
        std::reverse(ruta.begin(), ruta.end());
        std::cout << "  " << ob.first << ": coste " << fmt(d) << "  habilidades finales " << (mejor & lim);
        if (ob.second) imprimirCondiciones(*ob.second);
        std::cout << "\n     ruta: ";
        for (size_t i = 0; i < ruta.size(); i++) std::cout << (i ? " -> " : "") << ruta[i];
        std::cout << "\n";
    }
    std::cout << "Tiempo medio: " << medirMs(o.rep, [&] { auto r = dijkstraEstados(g, s, m0); sumidero = sumidero + r.dist[0]; }) << " ms\n";
}

static bool ordenValido(const std::vector<int>& orden, const std::vector<std::pair<int, int>>& deps) {
    std::vector<int> pos(orden.size(), -1);
    for (size_t i = 0; i < orden.size(); i++) pos[orden[i]] = (int)i;
    for (auto [a, b] : deps) if (pos[a] < 0 || pos[b] < 0 || pos[a] > pos[b]) return false;
    return true;
}

static void modoOrden(const std::vector<Legendario>& legs, const std::vector<std::pair<int, int>>& deps, const Opciones& o) {
    if (legs.empty()) throw std::runtime_error("Hace falta Legendarios.json con elementos");
    int n = (int)legs.size();
    bool c1, c2;
    auto k = ordenKahn(n, deps, c1);
    auto d = ordenDFS(n, deps, c2);
    std::cout << "Elementos: " << n << "  dependencias (requiere_capturados): " << deps.size() << "\n";
    if (c1 || c2) {
        std::cout << "El grafo de dependencias tiene un CICLO: no existe orden topologico (revisar Legendarios.json).\n";
        std::cout << "  Kahn detecta ciclo: " << (c1 ? "si" : "no") << "   DFS detecta ciclo: " << (c2 ? "si" : "no") << "\n";
        return;
    }
    std::cout << "Es un DAG (sin ciclos).\n";
    std::cout << "Orden Kahn: "; for (size_t i = 0; i < k.size(); i++) std::cout << (i ? ", " : "") << legs[k[i]].nombre;
    std::cout << "\n  valido: " << (ordenValido(k, deps) ? "si" : "NO") << "\n";
    std::cout << "Orden DFS:  "; for (size_t i = 0; i < d.size(); i++) std::cout << (i ? ", " : "") << legs[d[i]].nombre;
    std::cout << "\n  valido: " << (ordenValido(d, deps) ? "si" : "NO") << "\n";
    std::cout << "Los dos ordenes " << (k == d ? "coinciden" : "son distintos (los dos son correctos: el orden topologico no es unico)") << ".\n";
    std::cout << "Tiempo medio (ms): Kahn " << medirMs(o.rep, [&] { bool c; sumidero = sumidero + ordenKahn(n, deps, c).size(); })
              << "  DFS " << medirMs(o.rep, [&] { bool c; sumidero = sumidero + ordenDFS(n, deps, c).size(); }) << "\n";
}

struct Exacto {
    const std::vector<std::vector<double>>& D; const std::vector<unsigned>& pred; int m;
    double mejor = INF; std::vector<int> mejorOrden, actual; long long nodos = 0;
    Exacto(const std::vector<std::vector<double>>& d, const std::vector<unsigned>& p, int mm) : D(d), pred(p), m(mm) {}
    void rec(int ult, unsigned vis, double coste) {
        nodos++;
        if (coste >= mejor) return;
        if (vis == (1u << (m + 1)) - 1) { mejor = coste; mejorOrden = actual; return; }
        for (int j = 1; j <= m; j++) {
            if (vis >> j & 1) continue;
            if (pred[j] & ~vis) continue;
            if (D[ult][j] >= INF) continue;
            actual.push_back(j);
            rec(j, vis | (1u << j), coste + D[ult][j]);
            actual.pop_back();
        }
    }
};

static void modoViajante(const Grafo& g, const Opciones& o, const std::vector<Legendario>& legs, const std::vector<std::pair<int, int>>& deps) {
    int s = nodoObligatorio(g, o.origen, "--origen");
    if (legs.empty()) throw std::runtime_error("Hace falta Legendarios.json con elementos");
    auto t0 = Reloj::now();
    auto F = floyd(g, o.mask);
    double msFloyd = std::chrono::duration<double, std::milli>(Reloj::now() - t0).count();

    std::vector<int> idx;
    std::vector<int> lugar(legs.size(), -1);
    for (size_t i = 0; i < legs.size(); i++) {
        if (F[s][legs[i].nodo] >= INF) { std::cout << "Aviso: " << legs[i].nombre << " no es alcanzable (mascara " << o.mask << "), se excluye.\n"; continue; }
        lugar[i] = (int)idx.size() + 1; idx.push_back((int)i);
    }
    int m = (int)idx.size();
    if (m == 0) { std::cout << "Ningun legendario alcanzable.\n"; return; }
    std::vector<int> nodos = {s};
    for (int i : idx) nodos.push_back(legs[i].nodo);
    std::vector<std::vector<double>> D(m + 1, std::vector<double>(m + 1, INF));
    for (int i = 0; i <= m; i++) for (int j = 0; j <= m; j++) D[i][j] = F[nodos[i]][nodos[j]];
    std::vector<unsigned> pred(m + 1, 0);
    for (auto [a, b] : deps) if (lugar[a] > 0 && lugar[b] > 0) pred[lugar[b]] |= 1u << lugar[a];

    std::cout << "Origen: " << g.nombre[s] << " (" << g.idNodo[s] << ")  objetivos: " << m << "  (Floyd sobre " << g.n << " nodos: " << msFloyd << " ms)\n";
    auto nombreObj = [&](int j) { return legs[idx[j - 1]].nombre; };
    auto imprimir = [&](const std::vector<int>& ord) {
        std::cout << "    " << g.nombre[s]; for (int j : ord) std::cout << " -> " << nombreObj(j); std::cout << "\n";
    };

    t0 = Reloj::now();
    std::vector<int> ordH; unsigned vis = 1; int ult = 0; double costeH = 0; bool fallo = false;
    for (int paso = 0; paso < m; paso++) {
        int best = -1;
        for (int j = 1; j <= m; j++) {
            if (vis >> j & 1 || (pred[j] & ~vis) || D[ult][j] >= INF) continue;
            if (best == -1 || D[ult][j] < D[ult][best]) best = j;
        }
        if (best == -1) { fallo = true; break; }
        costeH += D[ult][best]; ordH.push_back(best); vis |= 1u << best; ult = best;
    }
    double msH = std::chrono::duration<double, std::milli>(Reloj::now() - t0).count();
    std::cout << "\nHeuristica (objetivo disponible mas cercano):\n";
    if (fallo) std::cout << "    no completa el recorrido (precedencias/alcanzabilidad)\n";
    else { std::cout << "    coste " << fmt(costeH) << "  tiempo " << msH << " ms\n"; imprimir(ordH); }

    std::cout << "\nBusqueda exacta:\n";
    if (m > o.maxExacto) { std::cout << "    omitida: " << m << " objetivos > --max-exacto " << o.maxExacto << "\n"; return; }
    Exacto ex(D, pred, m);
    t0 = Reloj::now();
    ex.rec(0, 1u, 0);
    double msE = std::chrono::duration<double, std::milli>(Reloj::now() - t0).count();
    if (ex.mejor >= INF) { std::cout << "    no existe orden valido\n"; return; }
    std::cout << "    coste " << fmt(ex.mejor) << "  tiempo " << msE << " ms  nodos explorados " << ex.nodos << "\n";
    imprimir(ex.mejorOrden);
    if (!fallo && ex.mejor > 0) std::cout << "\nDiferencia heuristica vs exacto: " << std::fixed << std::setprecision(1) << (costeH - ex.mejor) / ex.mejor * 100 << " %\n";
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
            else if (a == "--mask") { o.mask = (unsigned)std::stoul(val()); o.maskDada = true; }
            else if (a == "--rep") o.rep = std::max(1, std::stoi(val()));
            else if (a == "--max-exacto") o.maxExacto = std::stoi(val());
            else throw std::runtime_error("Opcion desconocida: " + a);
        }
        Grafo g = cargarGrafo(o.datos);
        auto legs = cargarLegendarios(o.datos, g);
        auto deps = cargarDependencias(o.datos, legs);
        if (o.modo == "resumen") modoResumen(g, o, legs);
        else if (o.modo == "caminos") modoCaminos(g, o);
        else if (o.modo == "componentes") modoComponentes(g, o);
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