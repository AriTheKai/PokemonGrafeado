// grafo.hpp - Estructura del grafo y lectura de los datasets JSON.
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <set>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

struct Arista {
    int destino;
    double peso;
    unsigned req;        // mascara de bits: habilidades necesarias para cruzarla (0 = ninguna)
    bool bidireccional = true;
};

struct Legendario {
    std::string nombre;
    int nodo = -1;
    unsigned req = 0;                  // mascara de Pokemon "en equipo" que se consiguen en el mapa (se calcula solo)
    std::string clase = "legendario";  // "legendario" u "objeto" (Pokemon que hay que recoger antes de capturar)
    bool bloqueado = false;            // necesita algo que no esta en ningun nodo (solo aparece en --estricto)
    std::vector<std::string> requiereCapturados;
    std::vector<std::string> requiereEnEquipo;
    std::string condicionEquipo;
    bool viaIntercambio = false;
};

struct Grafo {
    int n = 0;
    std::vector<std::string> idNodo, nombre, tipo;
    std::vector<unsigned> otorga;                 // habilidades que se obtienen al llegar al nodo
    std::vector<std::vector<std::string>> apariciones; // pokemon salvajes por nodo
    std::vector<std::vector<Arista>> ady;         // lista de adyacencia
    std::unordered_map<std::string, int> porNombre;
    std::unordered_map<std::string, int> porId;

    // Acepta el id del JSON o el nombre del nodo. Devuelve -1 si no existe.
    int resolver(const std::string& tok) const {
        auto it = porId.find(tok);
        if (it != porId.end()) return it->second;
        it = porNombre.find(tok);
        if (it != porNombre.end()) return it->second;
        return -1;
    }

    long arcos() const {
        long t = 0;
        for (const auto& l : ady) t += (long)l.size();
        return t;
    }
    long unSentido() const {  // arcos u->v sin el arco v->u
        long t = 0;
        for (int u = 0; u < n; u++) for (const auto& a : ady[u]) {
            bool inv = false;
            for (const auto& b : ady[a.destino]) if (b.destino == u) { inv = true; break; }
            if (!inv) t++;
        }
        return t;
    }

    // Cuenta aristas logicas (una bidireccional cuenta como 1; dos opuestas dirigidas cuentan como 2).
    long aristas() const {
        long bidir = 0, unidir = 0;
        for (int u = 0; u < n; u++) {
            for (const auto& a : ady[u]) {
                if (a.bidireccional) {
                    if (u < a.destino) bidir++;
                } else {
                    unidir++;
                }
            }
        }
        return bidir + unidir;
    }
};

namespace json_ligero {

enum class Tipo { Nulo, Booleano, Numero, Cadena, Array, Objeto };

struct Valor {
    Tipo tipo = Tipo::Nulo;
    bool booleano = false;
    double numero = 0.0;
    std::string cadena;
    std::vector<Valor> arr;
    std::vector<std::pair<std::string, Valor>> obj;

    bool esObjeto() const { return tipo == Tipo::Objeto; }
    bool esArray() const { return tipo == Tipo::Array; }
    bool esCadena() const { return tipo == Tipo::Cadena; }
    bool esNumero() const { return tipo == Tipo::Numero; }
    bool esBooleano() const { return tipo == Tipo::Booleano; }

    const Valor* campo(const std::string& k) const {
        for (const auto& kv : obj) if (kv.first == k) return &kv.second;
        return nullptr;
    }

    std::string str(const std::string& k, const std::string& def = "") const {
        const Valor* v = campo(k);
        return (v && v->esCadena()) ? v->cadena : def;
    }

    double num(const std::string& k, double def = 0.0) const {
        const Valor* v = campo(k);
        return (v && v->esNumero()) ? v->numero : def;
    }

    bool boolVal(const std::string& k, bool def = false) const {
        const Valor* v = campo(k);
        return (v && v->esBooleano()) ? v->booleano : def;
    }

    std::vector<std::string> strArray(const std::string& k) const {
        std::vector<std::string> out;
        const Valor* v = campo(k);
        if (!v || !v->esArray()) return out;
        for (const auto& el : v->arr) if (el.esCadena()) out.push_back(el.cadena);
        return out;
    }
};

class Parser {
    std::string s;
    size_t pos = 0;

    void saltarEspacios() {
    while (pos < s.size()) {
        unsigned char c = static_cast<unsigned char>(s[pos]);
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') pos++;
        else break;
    }
}

    unsigned char peek() {
    saltarEspacios();
    if (pos >= s.size()) throw std::runtime_error("Fin de JSON inesperado");
    return static_cast<unsigned char>(s[pos]);
}

unsigned char get() {
    unsigned char c = peek();
    pos++;
    return c;
}

    static int hexVal(char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
        if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
        throw std::runtime_error("Escape \\u invalido en JSON");
    }

    static void appendUtf8(std::string& out, unsigned cp) {
        if (cp <= 0x7F) {
            out.push_back((char)cp);
        } else if (cp <= 0x7FF) {
            out.push_back((char)(0xC0 | (cp >> 6)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        } else if (cp <= 0xFFFF) {
            out.push_back((char)(0xE0 | (cp >> 12)));
            out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        } else {
            out.push_back((char)(0xF0 | (cp >> 18)));
            out.push_back((char)(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        }
    }

    std::string parseCadena() {
        if (get() != '"') throw std::runtime_error("Se esperaba '\"' en JSON");
        std::string out;
        while (pos < s.size()) {
            char c = s[pos++];
            if (c == '"') return out;
            if (c == '\\') {
                if (pos >= s.size()) throw std::runtime_error("Escape incompleto en JSON");
                char e = s[pos++];
                switch (e) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    case 'u': {
                        if (pos + 4 > s.size()) throw std::runtime_error("Escape \\u incompleto");
                        unsigned cp = 0;
                        for (int i = 0; i < 4; i++) cp = (cp << 4) | (unsigned)hexVal(s[pos++]);
                        if (cp >= 0xD800 && cp <= 0xDBFF && pos + 6 <= s.size() && s[pos] == '\\' && s[pos + 1] == 'u') {
                            pos += 2;
                            unsigned low = 0;
                            for (int i = 0; i < 4; i++) low = (low << 4) | (unsigned)hexVal(s[pos++]);
                            if (low >= 0xDC00 && low <= 0xDFFF) {
                                cp = 0x10000 + (((cp - 0xD800) << 10) | (low - 0xDC00));
                            }
                        }
                        appendUtf8(out, cp);
                        break;
                    }
                    default: out.push_back(e); break;
                }
            } else {
                out.push_back(c);
            }
        }
        throw std::runtime_error("Cadena sin cerrar en JSON");
    }

    Valor parseNumero() {
        size_t ini = pos;
        if (s[pos] == '-') pos++;
        while (pos < s.size() && std::isdigit((unsigned char)s[pos])) pos++;
        if (pos < s.size() && s[pos] == '.') {
            pos++;
            while (pos < s.size() && std::isdigit((unsigned char)s[pos])) pos++;
        }
        if (pos < s.size() && (s[pos] == 'e' || s[pos] == 'E')) {
            pos++;
            if (pos < s.size() && (s[pos] == '+' || s[pos] == '-')) pos++;
            while (pos < s.size() && std::isdigit((unsigned char)s[pos])) pos++;
        }
        Valor v;
        v.tipo = Tipo::Numero;
        v.numero = std::stod(s.substr(ini, pos - ini));
        return v;
    }

    Valor parseArray() {
        get(); // '['
        Valor v;
        v.tipo = Tipo::Array;
        if (peek() == ']') { get(); return v; }
        while (true) {
            v.arr.push_back(parseValor());
            char c = get();
            if (c == ']') break;
            if (c != ',') throw std::runtime_error("Se esperaba ',' o ']' en array JSON");
        }
        return v;
    }

    Valor parseObjeto() {
        get(); // '{'
        Valor v;
        v.tipo = Tipo::Objeto;
        if (peek() == '}') { get(); return v; }
        while (true) {
            std::string clave = parseCadena();
            if (get() != ':') throw std::runtime_error("Se esperaba ':' tras clave en objeto JSON");
            Valor val = parseValor();
            v.obj.emplace_back(std::move(clave), std::move(val));
            char c = get();
            if (c == '}') break;
            if (c != ',') throw std::runtime_error("Se esperaba ',' o '}' en objeto JSON");
        }
        return v;
    }

public:
    explicit Parser(std::string txt) : s(std::move(txt)) {
        if (s.size() >= 3 &&
            static_cast<unsigned char>(s[0]) == 0xEF &&
            static_cast<unsigned char>(s[1]) == 0xBB &&
            static_cast<unsigned char>(s[2]) == 0xBF) {
            pos = 3;
        }
    }

    Valor parseValor() {
        char c = peek();
        if (c == '{') return parseObjeto();
        if (c == '[') return parseArray();
        if (c == '"') { Valor v; v.tipo = Tipo::Cadena; v.cadena = parseCadena(); return v; }
        if (c == 't') {
            if (s.compare(pos, 4, "true") != 0) throw std::runtime_error("Token invalido en JSON");
            pos += 4; Valor v; v.tipo = Tipo::Booleano; v.booleano = true; return v;
        }
        if (c == 'f') {
            if (s.compare(pos, 5, "false") != 0) throw std::runtime_error("Token invalido en JSON");
            pos += 5; Valor v; v.tipo = Tipo::Booleano; v.booleano = false; return v;
        }
        if (c == 'n') {
            if (s.compare(pos, 4, "null") != 0) throw std::runtime_error("Token invalido en JSON");
            pos += 4; return Valor{};
        }
        if (c == '-' || std::isdigit((unsigned char)c)) return parseNumero();
     char buf[96];
std::snprintf(
    buf,
    sizeof(buf),
    "Caracter inesperado en JSON en pos %zu: 0x%02X",
    pos,
    static_cast<unsigned int>(static_cast<unsigned char>(c))
);
throw std::runtime_error(buf);
    }
};

inline Valor leerArchivo(const std::string& ruta) {
    std::ifstream f(ruta, std::ios::binary);
    if (!f) throw std::runtime_error("No se puede abrir " + ruta);
    std::ostringstream ss;
    ss << f.rdbuf();
    Parser p(ss.str());
    return p.parseValor();
}

} // namespace json_ligero

inline bool existeFichero(const std::string& ruta) { return std::ifstream(ruta).good(); }

inline Grafo cargarGrafo(const std::string& dir) {
    Grafo g;
    const std::string rRutas = dir + "/Rutas.json";
    const std::string rAristas = dir + "/Aristas.json";
    const std::string rApariciones = dir + "/Apariciones.json";

    json_ligero::Valor valRutas = json_ligero::leerArchivo(rRutas);
    if (!valRutas.esArray()) throw std::runtime_error(rRutas + " debe ser un array JSON");

    auto asegurarNodo = [&](const std::string& id, const std::string& nom, const std::string& tp, unsigned ot) -> int {
        auto it = g.porId.find(id);
        if (it != g.porId.end()) {
            if (!nom.empty()) g.nombre[it->second] = nom;
            if (!tp.empty()) g.tipo[it->second] = tp;
            if (ot != 0u) g.otorga[it->second] = ot;
            return it->second;
        }
        int idx = g.n++;
        std::string nombreFinal = nom.empty() ? id : nom;
        g.idNodo.push_back(id);
        g.nombre.push_back(nombreFinal);
        g.tipo.push_back(tp);
        g.otorga.push_back(ot);
        g.apariciones.emplace_back();
        g.porId[id] = idx;
        if (!g.porNombre.count(nombreFinal)) g.porNombre[nombreFinal] = idx;
        return idx;
    };

    for (const auto& item : valRutas.arr) {
        if (!item.esObjeto()) throw std::runtime_error(rRutas + ": cada elemento debe ser un objeto");
        std::string id = item.str("id");
        if (id.empty()) throw std::runtime_error(rRutas + ": falta 'id' en un nodo");
        std::string nom = item.str("nombre", id);
        std::string tp = item.str("tipo", "");
        unsigned ot = (unsigned)item.num("otorga", 0.0);
        asegurarNodo(id, nom, tp, ot);
    }

    if (existeFichero(rApariciones)) {
        json_ligero::Valor valAp = json_ligero::leerArchivo(rApariciones);
        if (!valAp.esArray()) throw std::runtime_error(rApariciones + " debe ser un array JSON");
        for (const auto& item : valAp.arr) {
            if (!item.esObjeto()) continue;
            std::string nid = item.str("nodo_id");
            if (nid.empty()) continue;
            std::string tp = item.str("tipo", "");
            int idx = asegurarNodo(nid, "", tp, 0u);  // nombre vacio: NO pisar el de Rutas.json
            if (g.tipo[idx].empty() && !tp.empty()) g.tipo[idx] = tp;
            g.apariciones[idx] = item.strArray("pokemon");
        }
    }

    g.ady.assign(g.n, {});
    json_ligero::Valor valAristas = json_ligero::leerArchivo(rAristas);
    if (!valAristas.esArray()) throw std::runtime_error(rAristas + " debe ser un array JSON");

    std::map<std::pair<int, int>, Arista> uniq;
    for (const auto& item : valAristas.arr) {
        if (!item.esObjeto()) throw std::runtime_error(rAristas + ": cada elemento debe ser un objeto");
        std::string origStr = item.str("origen");
        std::string destStr = item.str("destino");
        if (origStr.empty() || destStr.empty()) throw std::runtime_error(rAristas + ": falta 'origen' o 'destino'");
        int u = g.resolver(origStr);
        int v = g.resolver(destStr);
        if (u < 0) throw std::runtime_error(rAristas + ": nodo desconocido '" + origStr + "'");
        if (v < 0) throw std::runtime_error(rAristas + ": nodo desconocido '" + destStr + "'");

        const json_ligero::Valor* vPeso = item.campo("peso");
        if (!vPeso || !vPeso->esNumero()) throw std::runtime_error(rAristas + ": 'peso' invalido o no numerico");
        double w = vPeso->numero;
        if (w <= 0) throw std::runtime_error(rAristas + ": Dijkstra exige pesos positivos");

        unsigned req = (unsigned)item.num("requisito", 0.0);
        bool bidir = item.boolVal("bidireccional", true);

        auto insertarDir = [&](int a, int b, bool esBidir) {
            auto key = std::make_pair(a, b);
            auto it = uniq.find(key);
            if (it == uniq.end() || w < it->second.peso) {
                uniq[key] = Arista{b, w, req, esBidir};
            } else if (esBidir) {
                it->second.bidireccional = true;
            }
        };

        insertarDir(u, v, bidir);
        if (bidir) insertarDir(v, u, true);
    }

    for (const auto& kv : uniq) {
        g.ady[kv.first.first].push_back(kv.second);
    }
    return g;
}

inline std::vector<Legendario> cargarLegendarios(const std::string& dir, const Grafo& g) {
    std::vector<Legendario> res;
    const std::string r = dir + "/Legendarios.json";
    if (!existeFichero(r)) return res;
    json_ligero::Valor valLegs = json_ligero::leerArchivo(r);
    if (!valLegs.esArray()) throw std::runtime_error(r + " debe ser un array JSON");
    for (const auto& item : valLegs.arr) {
        if (!item.esObjeto()) continue;
        std::string poke = item.str("pokemon");
        std::string nid = item.str("nodo_id");
        if (poke.empty() || nid.empty()) throw std::runtime_error(r + ": faltan campos 'pokemon' o 'nodo_id'");
        int v = g.resolver(nid);
        if (v < 0) throw std::runtime_error(r + ": nodo desconocido '" + nid + "'");
        Legendario leg;
        leg.nombre = poke;
        leg.nodo = v;
        leg.requiereCapturados = item.strArray("requiere_capturados");
        leg.requiereEnEquipo = item.strArray("requiere_en_equipo");
        leg.condicionEquipo = item.str("condicion_equipo", "");
        leg.viaIntercambio = item.boolVal("via_intercambio", false);
        res.push_back(std::move(leg));
    }
    return res;
}

// Dependencias de captura "antes -> despues" (indices en legs):
//  - requiere_capturados: hay que haber capturado antes esos legendarios.
//  - requiere_en_equipo: si el Pokemon pedido es otro legendario (p. ej. Zekrom para Kyurem) o un
//    "objeto" que se recoge en el mapa (p. ej. Relicanth), tambien hay que conseguirlo antes.
//    Los que no estan en ningun nodo (Castform, Reshiram) no generan dependencia.
inline std::vector<std::pair<int, int>> cargarDependencias(const std::vector<Legendario>& legs) {
    std::vector<std::pair<int, int>> res;
    auto buscar = [&](const std::string& s) {
        for (size_t i = 0; i < legs.size(); i++) if (legs[i].nombre == s) return (int)i;
        return -1;
    };
    for (size_t b = 0; b < legs.size(); b++) {
        for (const auto& nom : legs[b].requiereCapturados) { int a = buscar(nom); if (a >= 0) res.push_back({a, (int)b}); }
        for (const auto& nom : legs[b].requiereEnEquipo) { int a = buscar(nom); if (a >= 0) res.push_back({a, (int)b}); }
    }
    return res;
}

// Version sin sentidos: si existe u->v pero no v->u, se anade v->u. Se usa para los algoritmos
// definidos sobre grafos NO dirigidos (componentes conexas, puntos de articulacion).
inline Grafo simetrizado(const Grafo& g) {
    Grafo s = g;
    std::map<std::pair<int, int>, Arista> m;
    for (int u = 0; u < g.n; u++) for (const Arista& a : g.ady[u]) m[{u, a.destino}] = a;
    for (int u = 0; u < g.n; u++) for (const Arista& a : g.ady[u])
        if (!m.count({a.destino, u})) { Arista r = a; r.destino = u; m[{a.destino, u}] = r; }
    s.ady.assign(g.n, {});
    for (const auto& kv : m) s.ady[kv.first.first].push_back(kv.second);
    return s;
}

// Resultado de interpretar "requiere_en_equipo" (ver prepararRequisitos).
struct InfoRequisitos {
    std::vector<std::string> items;                    // Pokemon pedidos "en equipo" que SI estan en el mapa
    std::vector<unsigned> bitItem;                     // bit asignado a cada uno
    std::vector<std::vector<std::string>> nodosItem;   // ids de nodo donde se consigue cada uno
    std::vector<std::string> sinSitio;                 // pedidos pero que no aparecen en ningun nodo
    std::vector<std::string> condiciones;              // condiciones que no se pueden modelar con el mapa
};

// Convierte "requiere_en_equipo" en requisitos del grafo, usando Apariciones.json:
//  - cada Pokemon pedido que aparece en algun nodo recibe un bit; llegar a ese nodo lo "otorga"
//  - cada legendario guarda en 'req' los bits que necesita para poder capturarlo
//  - se anade un "objeto" por cada uno (para que viajante/orden planifiquen ir a recogerlo)
//  - los Pokemon sin nodo (Castform, Reshiram) se asumen ya conseguidos, salvo con 'estricto' que marca como 'bloqueado' a los legendarios que dependen de ellos (de forma transitiva).
inline InfoRequisitos prepararRequisitos(Grafo& g, std::vector<Legendario>& legs, bool estricto) {
    InfoRequisitos info;
    std::set<std::string> esLeg, pedidos;
    for (const auto& l : legs) esLeg.insert(l.nombre);
    for (const auto& l : legs) for (const auto& x : l.requiereEnEquipo) if (!esLeg.count(x)) pedidos.insert(x);
    std::vector<Legendario> objetos;
    for (const auto& x : pedidos) {
        std::vector<int> donde;
        for (int v = 0; v < g.n; v++)
            if (std::find(g.apariciones[v].begin(), g.apariciones[v].end(), x) != g.apariciones[v].end()) donde.push_back(v);
        if (donde.empty()) { info.sinSitio.push_back(x); continue; }
        unsigned b = 1u << info.items.size();
        info.items.push_back(x);
        info.bitItem.push_back(b);
        info.nodosItem.emplace_back();
        for (int v : donde) { g.otorga[v] |= b; info.nodosItem.back().push_back(g.idNodo[v]); }
        Legendario o;
        o.nombre = x; o.nodo = donde[0]; o.clase = "objeto";
        objetos.push_back(o);
    }
    for (auto& l : legs) {
        for (const auto& x : l.requiereEnEquipo)
            for (size_t k = 0; k < info.items.size(); k++) if (info.items[k] == x) l.req |= info.bitItem[k];
        if (!l.condicionEquipo.empty()) info.condiciones.push_back(l.nombre + ": " + l.condicionEquipo);
    }
    if (estricto) {
        std::set<std::string> bloq;
        for (const auto& l : legs) for (const auto& x : l.requiereEnEquipo)
            if (std::find(info.sinSitio.begin(), info.sinSitio.end(), x) != info.sinSitio.end()) bloq.insert(l.nombre);
        for (bool cambio = true; cambio;) {
            cambio = false;
            for (const auto& l : legs) {
                if (bloq.count(l.nombre)) continue;
                bool dep = false;
                for (const auto& x : l.requiereCapturados) if (bloq.count(x)) dep = true;
                for (const auto& x : l.requiereEnEquipo) if (bloq.count(x)) dep = true;
                if (dep) { bloq.insert(l.nombre); cambio = true; }
            }
        }
        for (auto& l : legs) l.bloqueado = bloq.count(l.nombre) > 0;
    }
    for (auto& o : objetos) legs.push_back(o);
    return info;
}
