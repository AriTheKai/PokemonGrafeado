// algoritmos.hpp - Algoritmos de grafos (los vistos en el Tema 4 de AED1).
#pragma once
#include <algorithm>
#include <functional>
#include <queue>
#include <stdexcept>
#include <string>
#include <vector>
#include "grafo.hpp"

const double INF = 1e18;

inline bool permitida(const Arista& a, unsigned mask) { return (mask & a.req) == a.req; }

inline void bfs(const Grafo& g, int s, unsigned mask, std::vector<int>& dist, std::vector<int>& prev) {
    dist.assign(g.n, -1);
    prev.assign(g.n, -1);
    std::queue<int> q;
    dist[s] = 0;
    q.push(s);
    while (!q.empty()) {
        int u = q.front(); q.pop();
        for (const Arista& a : g.ady[u]) {
            if (!permitida(a, mask) || dist[a.destino] != -1) continue;
            dist[a.destino] = dist[u] + 1;
            prev[a.destino] = u;
            q.push(a.destino);
        }
    }
}

inline int componentes(const Grafo& g, unsigned mask, std::vector<int>& comp) {
    comp.assign(g.n, -1);
    int c = 0;
    for (int s = 0; s < g.n; s++) {
        if (comp[s] != -1) continue;
        std::queue<int> q;
        comp[s] = c;
        q.push(s);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            for (const Arista& a : g.ady[u])
                if (permitida(a, mask) && comp[a.destino] == -1) { comp[a.destino] = c; q.push(a.destino); }
        }
        c++;
    }
    return c;
}

struct ResDij { std::vector<double> dist; std::vector<int> prev; };

inline ResDij dijkstraLista(const Grafo& g, int s, unsigned mask) {
    ResDij r{std::vector<double>(g.n, INF), std::vector<int>(g.n, -1)};
    using P = std::pair<double, int>;
    std::priority_queue<P, std::vector<P>, std::greater<P>> pq;
    r.dist[s] = 0;
    pq.push({0, s});
    while (!pq.empty()) {
        auto [d, u] = pq.top(); pq.pop();
        if (d > r.dist[u]) continue;
        for (const Arista& a : g.ady[u]) {
            if (!permitida(a, mask)) continue;
            if (d + a.peso < r.dist[a.destino]) {
                r.dist[a.destino] = d + a.peso;
                r.prev[a.destino] = u;
                pq.push({r.dist[a.destino], a.destino});
            }
        }
    }
    return r;
}

inline std::vector<std::vector<double>> matrizCostes(const Grafo& g, unsigned mask) {
    std::vector<std::vector<double>> C(g.n, std::vector<double>(g.n, INF));
    for (int u = 0; u < g.n; u++) {
        C[u][u] = 0;
        for (const Arista& a : g.ady[u]) if (permitida(a, mask)) C[u][a.destino] = std::min(C[u][a.destino], a.peso);
    }
    return C;
}

inline ResDij dijkstraMatriz(const std::vector<std::vector<double>>& C, int s) {
    int n = (int)C.size();
    ResDij r{std::vector<double>(n, INF), std::vector<int>(n, -1)};
    std::vector<char> hecho(n, 0);
    r.dist[s] = 0;
    for (int it = 0; it < n; it++) {
        int v = -1;
        for (int i = 0; i < n; i++) if (!hecho[i] && (v == -1 || r.dist[i] < r.dist[v])) v = i;
        if (v == -1 || r.dist[v] >= INF) break;
        hecho[v] = 1;
        for (int w = 0; w < n; w++)
            if (!hecho[w] && C[v][w] < INF && r.dist[v] + C[v][w] < r.dist[w]) { r.dist[w] = r.dist[v] + C[v][w]; r.prev[w] = v; }
    }
    return r;
}

inline std::vector<int> reconstruir(const std::vector<int>& prev, int s, int t) {
    std::vector<int> p;
    for (int v = t; v != -1; v = prev[v]) { p.push_back(v); if (v == s) break; }
    std::reverse(p.begin(), p.end());
    return p;
}

inline int bitsNecesarios(const Grafo& g) {
    unsigned o = 0;
    for (int u = 0; u < g.n; u++) { o |= g.otorga[u]; for (const Arista& a : g.ady[u]) o |= a.req; }
    int k = 0;
    while (o >> k) k++;
    return std::max(k, 1);
}

struct ResEstados { int K; std::vector<double> dist; std::vector<long long> prev; };

inline ResEstados dijkstraEstados(const Grafo& g, int s, unsigned maskIni) {
    int K = bitsNecesarios(g);
    if (K > 20) throw std::runtime_error("Demasiadas habilidades distintas (" + std::to_string(K) + " bits): el grafo de estados seria enorme");
    unsigned lim = (1u << K) - 1;
    size_t S = (size_t)g.n << K;
    ResEstados r{K, std::vector<double>(S, INF), std::vector<long long>(S, -1)};
    using P = std::pair<double, size_t>;
    std::priority_queue<P, std::vector<P>, std::greater<P>> pq;
    size_t ini = ((size_t)s << K) | ((maskIni | g.otorga[s]) & lim);
    r.dist[ini] = 0;
    pq.push({0, ini});
    while (!pq.empty()) {
        auto [d, st] = pq.top(); pq.pop();
        if (d > r.dist[st]) continue;
        int u = (int)(st >> K);
        unsigned m = (unsigned)(st & lim);
        for (const Arista& a : g.ady[u]) {
            if (!permitida(a, m)) continue;
            size_t st2 = ((size_t)a.destino << K) | ((m | g.otorga[a.destino]) & lim);
            if (d + a.peso < r.dist[st2]) {
                r.dist[st2] = d + a.peso;
                r.prev[st2] = (long long)st;
                pq.push({r.dist[st2], st2});
            }
        }
    }
    return r;
}

struct Articulacion {
    const Grafo& g; unsigned mask;
    std::vector<int> ndfs, low; std::vector<char> esAP; int t = 0;
    Articulacion(const Grafo& gr, unsigned m) : g(gr), mask(m), ndfs(gr.n, 0), low(gr.n, 0), esAP(gr.n, 0) {}
    void dfs(int u, int padre) {
        ndfs[u] = low[u] = ++t;
        int hijos = 0;
        for (const Arista& a : g.ady[u]) {
            if (!permitida(a, mask)) continue;
            int v = a.destino;
            if (ndfs[v] == 0) {
                hijos++;
                dfs(v, u);
                low[u] = std::min(low[u], low[v]);
                if (padre != -1 && low[v] >= ndfs[u]) esAP[u] = 1;
            } else if (v != padre) {
                low[u] = std::min(low[u], ndfs[v]);
            }
        }
        if (padre == -1 && hijos >= 2) esAP[u] = 1;
    }
    std::vector<int> calcular() {
        for (int s = 0; s < g.n; s++) if (ndfs[s] == 0) dfs(s, -1);
        std::vector<int> r;
        for (int v = 0; v < g.n; v++) if (esAP[v]) r.push_back(v);
        return r;
    }
};

inline std::vector<int> ordenKahn(int n, const std::vector<std::pair<int, int>>& deps, bool& ciclo) {
    std::vector<std::vector<int>> ady(n);
    std::vector<int> grado(n, 0);
    for (auto [a, b] : deps) { ady[a].push_back(b); grado[b]++; }
    std::queue<int> q;
    for (int i = 0; i < n; i++) if (grado[i] == 0) q.push(i);
    std::vector<int> orden;
    while (!q.empty()) {
        int u = q.front(); q.pop();
        orden.push_back(u);
        for (int v : ady[u]) if (--grado[v] == 0) q.push(v);
    }
    ciclo = (int)orden.size() < n;
    return orden;
}

inline std::vector<int> ordenDFS(int n, const std::vector<std::pair<int, int>>& deps, bool& ciclo) {
    std::vector<std::vector<int>> ady(n);
    for (auto [a, b] : deps) ady[a].push_back(b);
    std::vector<int> estado(n, 0), post;
    ciclo = false;
    std::function<void(int)> dfs = [&](int u) {
        estado[u] = 1;
        for (int v : ady[u]) {
            if (estado[v] == 1) ciclo = true;
            else if (estado[v] == 0) dfs(v);
        }
        estado[u] = 2;
        post.push_back(u);
    };
    for (int i = 0; i < n; i++) if (estado[i] == 0) dfs(i);
    std::reverse(post.begin(), post.end());
    return post;
}

inline std::vector<std::vector<double>> floyd(const Grafo& g, unsigned mask) {
    auto D = matrizCostes(g, mask);
    int n = g.n;
    for (int k = 0; k < n; k++)
        for (int i = 0; i < n; i++) {
            if (D[i][k] >= INF) continue;
            for (int j = 0; j < n; j++)
                if (D[k][j] < INF && D[i][k] + D[k][j] < D[i][j]) D[i][j] = D[i][k] + D[k][j];
        }
    return D;
}