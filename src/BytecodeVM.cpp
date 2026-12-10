#include "BytecodeVM.h"

#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace Bytecode {

namespace {

std::string escaparTexto(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '\\') out += "\\\\";
        else if (c == '|') out += "\\p";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else out += c;
    }
    return out;
}

std::string desescaparTexto(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            char next = s[i + 1];
            if (next == '\\') { out += '\\'; ++i; }
            else if (next == 'p') { out += '|'; ++i; }
            else if (next == 'n') { out += '\n'; ++i; }
            else if (next == 'r') { out += '\r'; ++i; }
            else { out += s[i]; }
        } else {
            out += s[i];
        }
    }
    return out;
}

std::vector<std::string> dividirCampos(const std::string& linea) {
    std::vector<std::string> campos;
    std::string actual;
    for (size_t i = 0; i < linea.size(); ++i) {
        if (linea[i] == '|') {
            campos.push_back(actual);
            actual.clear();
        } else {
            actual += linea[i];
        }
    }
    campos.push_back(actual);
    return campos;
}

std::string quitarComillas(const std::string& s) {
    if (s.size() >= 2 &&
        ((s.front() == '"' && s.back() == '"') ||
         (s.front() == '\'' && s.back() == '\''))) {
        return s.substr(1, s.size() - 2);
    }
    return s;
}

bool esCadenaLiteral(const std::string& s) {
    return s.size() >= 2 && s.front() == '"' && s.back() == '"';
}

bool esCaracterLiteral(const std::string& s) {
    return s.size() >= 2 && s.front() == '\'' && s.back() == '\'';
}

bool esNumeroEntero(const std::string& s) {
    if (s.empty()) return false;
    size_t i = (s[0] == '-' || s[0] == '+') ? 1 : 0;
    if (i >= s.size()) return false;
    for (; i < s.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    }
    return true;
}

std::string formatearNumero(double v, bool entero) {
    if (entero) {
        return std::to_string(static_cast<long long>(std::llround(v)));
    }
    std::ostringstream oss;
    oss << v;
    return oss.str();
}

int inferirTipoLiteral(const std::string& val) {
    if (val == "true" || val == "false") return TIPO_BOOLEANO;
    if (esCadenaLiteral(val)) return TIPO_CADENA;
    if (esCaracterLiteral(val)) return TIPO_CARACTER;
    if (esNumeroEntero(val)) return TIPO_ENTERO;
    return TIPO_REAL;
}

std::string evaluarOperacionBinaria(
    int op,
    const CeldaVRAM& a,
    const CeldaVRAM& b,
    int pc,
    int& outTipo
) {
    const std::string& v1 = a.valor;
    const std::string& v2 = b.valor;

    if (op == OP_AND || op == OP_OR) {
        bool b1 = (v1 == "true" || v1 == "1");
        bool b2 = (v2 == "true" || v2 == "1");
        outTipo = TIPO_BOOLEANO;
        bool res = (op == OP_AND) ? (b1 && b2) : (b1 || b2);
        return res ? "true" : "false";
    }

    // Concatenación o comparación de cadenas
    if (a.tipo == TIPO_CADENA || b.tipo == TIPO_CADENA ||
        esCadenaLiteral(v1) || esCadenaLiteral(v2)) {
        std::string s1 = quitarComillas(v1);
        std::string s2 = quitarComillas(v2);
        if (op == OP_SUMA) {
            outTipo = TIPO_CADENA;
            return "\"" + s1 + s2 + "\"";
        }
        if (op == OP_IGUAL || op == OP_DIFERENTE) {
            outTipo = TIPO_BOOLEANO;
            bool eq = (s1 == s2);
            return ((op == OP_IGUAL) ? eq : !eq) ? "true" : "false";
        }
    }

    // Comparación booleana
    if ((a.tipo == TIPO_BOOLEANO || v1 == "true" || v1 == "false") &&
        (b.tipo == TIPO_BOOLEANO || v2 == "true" || v2 == "false") &&
        (op == OP_IGUAL || op == OP_DIFERENTE)) {
        outTipo = TIPO_BOOLEANO;
        bool eq = (v1 == v2);
        return ((op == OP_IGUAL) ? eq : !eq) ? "true" : "false";
    }

    // Comparación de caracteres
    if ((a.tipo == TIPO_CARACTER || esCaracterLiteral(v1)) &&
        (b.tipo == TIPO_CARACTER || esCaracterLiteral(v2))) {
        std::string c1 = quitarComillas(v1);
        std::string c2 = quitarComillas(v2);
        outTipo = TIPO_BOOLEANO;
        if (op == OP_IGUAL) return (c1 == c2) ? "true" : "false";
        if (op == OP_DIFERENTE) return (c1 != c2) ? "true" : "false";
        if (op == OP_MENOR) return (c1 < c2) ? "true" : "false";
        if (op == OP_MENORIGUAL) return (c1 <= c2) ? "true" : "false";
        if (op == OP_MAYOR) return (c1 > c2) ? "true" : "false";
        if (op == OP_MAYORIGUAL) return (c1 >= c2) ? "true" : "false";
    }

    // Operaciones numéricas
    double n1 = 0.0;
    double n2 = 0.0;
    try {
        n1 = std::stod(v1);
        n2 = std::stod(v2);
    } catch (...) {
        throw std::runtime_error(
            "Error en cuádruplo " + std::to_string(pc) +
            ": operando no numérico ('" + v1 + "', '" + v2 + "')"
        );
    }

    const bool ambosEnteros =
        (a.tipo == TIPO_ENTERO || esNumeroEntero(v1)) &&
        (b.tipo == TIPO_ENTERO || esNumeroEntero(v2));

    switch (op) {
        case OP_SUMA:
            outTipo = ambosEnteros ? TIPO_ENTERO : TIPO_REAL;
            return formatearNumero(n1 + n2, ambosEnteros);
        case OP_RESTA:
            outTipo = ambosEnteros ? TIPO_ENTERO : TIPO_REAL;
            return formatearNumero(n1 - n2, ambosEnteros);
        case OP_MULT:
            outTipo = ambosEnteros ? TIPO_ENTERO : TIPO_REAL;
            return formatearNumero(n1 * n2, ambosEnteros);
        case OP_DIV:
            if (n2 == 0.0) {
                throw std::runtime_error(
                    "Error en cuádruplo " + std::to_string(pc) + ": división entre cero"
                );
            }
            if (ambosEnteros) {
                outTipo = TIPO_ENTERO;
                long long i1 = std::llround(n1);
                long long i2 = std::llround(n2);
                return std::to_string(i1 / i2);
            }
            outTipo = TIPO_REAL;
            return formatearNumero(n1 / n2, false);
        case OP_MODULO: {
            long long i1 = std::llround(n1);
            long long i2 = std::llround(n2);
            if (i2 == 0) {
                throw std::runtime_error(
                    "Error en cuádruplo " + std::to_string(pc) + ": módulo entre cero"
                );
            }
            outTipo = TIPO_ENTERO;
            return std::to_string(i1 % i2);
        }
        case OP_IGUAL:
            outTipo = TIPO_BOOLEANO;
            return (n1 == n2) ? "true" : "false";
        case OP_DIFERENTE:
            outTipo = TIPO_BOOLEANO;
            return (n1 != n2) ? "true" : "false";
        case OP_MENOR:
            outTipo = TIPO_BOOLEANO;
            return (n1 < n2) ? "true" : "false";
        case OP_MENORIGUAL:
            outTipo = TIPO_BOOLEANO;
            return (n1 <= n2) ? "true" : "false";
        case OP_MAYOR:
            outTipo = TIPO_BOOLEANO;
            return (n1 > n2) ? "true" : "false";
        case OP_MAYORIGUAL:
            outTipo = TIPO_BOOLEANO;
            return (n1 >= n2) ? "true" : "false";
        default:
            throw std::runtime_error(
                "Error en cuádruplo " + std::to_string(pc) +
                ": código de operador desconocido (" + std::to_string(op) + ")"
            );
    }
}

} // namespace

std::string nombreTipo(int tipo) {
    switch (tipo) {
        case TIPO_ENTERO:   return "int";
        case TIPO_REAL:     return "float";
        case TIPO_CARACTER: return "char";
        case TIPO_BOOLEANO: return "bool";
        case TIPO_CADENA:   return "string";
        default:            return "desconocido";
    }
}

std::string Programa::aTexto() const {
    std::ostringstream oss;
    oss << "# LIA BYTECODE v1.0\n";
    oss << "[SIMBOLOS]\n";
    for (const auto& s : simbolos) {
        oss << s.direccionRAM << "|"
            << escaparTexto(s.nombre) << "|"
            << s.tipo << "|"
            << (s.esConstante ? 1 : 0) << "|"
            << escaparTexto(s.valorInicial);
        // Sexta columna opcional para variables dimensionadas (compatible con .liac de 5 columnas)
        if (s.totalElementos > 1) {
            oss << "|" << s.totalElementos;
        }
        oss << "\n";
    }

    oss << "[LITERALES]\n";
    for (const auto& [cod, val] : literales) {
        oss << cod << "|" << escaparTexto(val) << "\n";
    }

    oss << "[CUADRUPLOS]\n";
    for (size_t i = 0; i < cuadruplos.size(); ++i) {
        const auto& c = cuadruplos[i];
        oss << (i + 1) << "|"
            << c.coper << "|"
            << c.op1 << "|"
            << c.op2 << "|"
            << c.res << "\n";
    }
    return oss.str();
}

bool Programa::desdeTexto(const std::string& contenido, std::string& error) {
    simbolos.clear();
    literales.clear();
    cuadruplos.clear();

    std::istringstream iss(contenido);
    std::string linea;
    enum class Seccion { NINGUNA, SIMBOLOS, LITERALES, CUADRUPLOS };
    Seccion seccion = Seccion::NINGUNA;
    int numLinea = 0;

    try {
        while (std::getline(iss, linea)) {
            ++numLinea;
            if (!linea.empty() && linea.back() == '\r') {
                linea.pop_back();
            }
            if (linea.empty() || linea[0] == '#') {
                continue;
            }
            if (linea == "[SIMBOLOS]") { seccion = Seccion::SIMBOLOS; continue; }
            if (linea == "[LITERALES]") { seccion = Seccion::LITERALES; continue; }
            if (linea == "[CUADRUPLOS]") { seccion = Seccion::CUADRUPLOS; continue; }

            auto campos = dividirCampos(linea);
            if (seccion == Seccion::SIMBOLOS) {
                if (campos.size() < 5) {
                    error = "Línea " + std::to_string(numLinea) + ": símbolo incompleto";
                    return false;
                }
                SimboloVM s;
                s.direccionRAM = std::stoi(campos[0]);
                s.nombre = desescaparTexto(campos[1]);
                s.tipo = std::stoi(campos[2]);
                s.esConstante = (std::stoi(campos[3]) != 0);
                s.valorInicial = desescaparTexto(campos[4]);
                s.totalElementos = (campos.size() >= 6 && !campos[5].empty())
                    ? std::max(1, std::stoi(campos[5]))
                    : 1;
                simbolos.push_back(s);
            } else if (seccion == Seccion::LITERALES) {
                if (campos.size() < 2) {
                    error = "Línea " + std::to_string(numLinea) + ": literal incompleto";
                    return false;
                }
                int cod = std::stoi(campos[0]);
                literales[cod] = desescaparTexto(campos[1]);
            } else if (seccion == Seccion::CUADRUPLOS) {
                if (campos.size() < 5) {
                    error = "Línea " + std::to_string(numLinea) + ": cuádruplo incompleto";
                    return false;
                }
                CuadruploVM c;
                c.coper = std::stoi(campos[1]);
                c.op1 = std::stoi(campos[2]);
                c.op2 = std::stoi(campos[3]);
                c.res = std::stoi(campos[4]);
                cuadruplos.push_back(c);
            }
        }
    } catch (const std::exception& e) {
        error = "Error al parsear bytecode en línea " + std::to_string(numLinea) + ": " + e.what();
        return false;
    }

    return true;
}

bool Programa::guardarArchivo(const std::string& ruta, std::string& error) const {
    std::ofstream out(ruta, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        error = "No se pudo abrir el archivo para escritura: " + ruta;
        return false;
    }
    out << aTexto();
    if (!out.good()) {
        error = "Error al escribir el archivo de bytecode: " + ruta;
        return false;
    }
    return true;
}

bool Programa::cargarArchivo(const std::string& ruta, std::string& error) {
    std::ifstream in(ruta, std::ios::in);
    if (!in.is_open()) {
        error = "No se pudo abrir el archivo de bytecode: " + ruta;
        return false;
    }
    std::ostringstream oss;
    oss << in.rdbuf();
    return desdeTexto(oss.str(), error);
}

ResultadoEjecucion VirtualMachine::ejecutar(
    const Programa& programa,
    const OutputCallback& onOutput,
    const InputCallback& onInput,
    int maxPasos
) const {
    ResultadoEjecucion resultado;
    std::map<int, CeldaVRAM> vram;
    std::map<int, SimboloVM> infoSimbolos;

    // 1. Cargar variables, constantes y bloques de variables dimensionadas en VRAM
    for (const auto& s : programa.simbolos) {
        const int celdas = (s.totalElementos > 1) ? s.totalElementos : 1;
        for (int offset = 0; offset < celdas; ++offset) {
            const int dir = s.direccionRAM + offset;
            infoSimbolos[dir] = s;
            CeldaVRAM celda;
            celda.tipo = s.tipo;
            celda.inicializada = (celdas == 1 && s.esConstante);
            celda.valor = (celdas == 1 && s.esConstante) ? s.valorInicial : "";
            vram[dir] = celda;
        }
    }

    // 2. Cargar tabla de literales en VRAM (solo lectura)
    for (const auto& [cod, val] : programa.literales) {
        CeldaVRAM celda;
        celda.tipo = inferirTipoLiteral(val);
        celda.inicializada = true;
        celda.valor = val;
        vram[cod] = celda;
    }

    auto leerCelda = [&](int dir, int pc) -> const CeldaVRAM& {
        auto it = vram.find(dir);
        if (it == vram.end() || !it->second.inicializada) {
            std::string nombre = std::to_string(dir);
            auto itSim = infoSimbolos.find(dir);
            if (itSim != infoSimbolos.end()) {
                nombre = itSim->second.nombre;
            }
            throw std::runtime_error(
                "Error en cuádruplo " + std::to_string(pc) +
                ": variable o dirección '" + nombre + "' no inicializada"
            );
        }
        return it->second;
    };

    const int totalCuadruplos = static_cast<int>(programa.cuadruplos.size());
    int pc = 1;
    int pasos = 0;

    try {
        while (pc >= 1 && pc <= totalCuadruplos) {
            if (++pasos > maxPasos) {
                throw std::runtime_error(
                    "Límite de ejecución alcanzado (" + std::to_string(maxPasos) +
                    " pasos). Posible ciclo infinito."
                );
            }

            const CuadruploVM& c = programa.cuadruplos[pc - 1];

            if (c.coper == OP_ASIG) {
                const CeldaVRAM& origen = leerCelda(c.op1, pc);
                CeldaVRAM& destino = vram[c.res];
                if (destino.tipo == 0 || c.res > BASE_TEMPORALES) {
                    destino.tipo = origen.tipo;
                }
                destino.valor = origen.valor;
                destino.inicializada = true;
                ++pc;
            } else if (c.coper == OP_GOTO || c.coper == OP_GOTOBREAK) {
                pc = c.res;
            } else if (c.coper == OP_GOTOFALSO) {
                const CeldaVRAM& cond = leerCelda(c.op1, pc);
                if (cond.valor == "false" || cond.valor == "0") {
                    pc = c.res;
                } else {
                    ++pc;
                }
            } else if (c.coper == OP_GOTOVERDAD) {
                const CeldaVRAM& cond = leerCelda(c.op1, pc);
                if (cond.valor == "true" || cond.valor == "1") {
                    pc = c.res;
                } else {
                    ++pc;
                }
            } else if (c.coper == OP_OUTPUT) {
                const CeldaVRAM& val = leerCelda(c.res, pc);
                if (onOutput) {
                    onOutput(quitarComillas(val.valor));
                }
                ++pc;
            } else if (c.coper == OP_INPUT) {
                std::string nombreVar = "@" + std::to_string(c.res);
                int tipoVar = TIPO_ENTERO;
                auto itSim = infoSimbolos.find(c.res);
                if (itSim != infoSimbolos.end()) {
                    nombreVar = itSim->second.nombre;
                    tipoVar = itSim->second.tipo;
                }

                std::string entrada;
                if (!onInput || !onInput(nombreVar, tipoVar, entrada)) {
                    throw std::runtime_error(
                        "Ejecución cancelada al solicitar entrada para '" + nombreVar + "'"
                    );
                }

                CeldaVRAM& destino = vram[c.res];
                destino.tipo = tipoVar;
                if (tipoVar == TIPO_CADENA && !esCadenaLiteral(entrada)) {
                    destino.valor = "\"" + entrada + "\"";
                } else if (tipoVar == TIPO_CARACTER && !esCaracterLiteral(entrada) && !entrada.empty()) {
                    destino.valor = std::string("'") + entrada[0] + "'";
                } else {
                    destino.valor = entrada;
                }
                destino.inicializada = true;
                ++pc;
            } else if (c.coper == OP_NOT) {
                const CeldaVRAM& a = leerCelda(c.op1, pc);
                bool b = (a.valor == "true" || a.valor == "1");
                vram[c.res] = {TIPO_BOOLEANO, true, b ? "false" : "true"};
                ++pc;
            } else if (c.coper == OP_NEG) {
                const CeldaVRAM& a = leerCelda(c.op1, pc);
                double num = 0.0;
                try {
                    num = std::stod(a.valor);
                } catch (...) {
                    throw std::runtime_error(
                        "Error en cuádruplo " + std::to_string(pc) +
                        ": no se puede negar '" + a.valor + "'"
                    );
                }
                bool esEnt = (a.tipo == TIPO_ENTERO || esNumeroEntero(a.valor));
                vram[c.res] = {esEnt ? TIPO_ENTERO : TIPO_REAL, true, formatearNumero(-num, esEnt)};
                ++pc;
            } else if (c.coper == OP_VER) {
                // Verifica en tiempo de ejecucion que el indice este en [limInf, limSup)
                const CeldaVRAM& idxCelda = leerCelda(c.op1, pc);
                const CeldaVRAM& infCelda = leerCelda(c.op2, pc);
                const CeldaVRAM& supCelda = leerCelda(c.res, pc);
                const int idx = std::stoi(idxCelda.valor);
                const int limInf = std::stoi(infCelda.valor);
                const int limSup = std::stoi(supCelda.valor);
                if (idx < limInf || idx >= limSup) {
                    throw std::runtime_error(
                        "Error en cuádruplo " + std::to_string(pc) +
                        ": índice fuera de rango (" + std::to_string(idx) +
                        ", rango válido: " + std::to_string(limInf) + ".." +
                        std::to_string(limSup - 1) + ")"
                    );
                }
                ++pc;
            } else if (c.coper == OP_CARGAR_IND) {
                // Lectura indirecta: op1 contiene un temporal con la direccion de la celda en VRAM
                const CeldaVRAM& dirCelda = leerCelda(c.op1, pc);
                const int dirEfectiva = std::stoi(dirCelda.valor);
                const CeldaVRAM& dato = leerCelda(dirEfectiva, pc);
                vram[c.res] = dato;
                ++pc;
            } else if (c.coper == OP_GUARDAR_IND) {
                // Escritura indirecta: res contiene el temporal con la direccion efectiva en VRAM
                const CeldaVRAM& origen = leerCelda(c.op1, pc);
                const CeldaVRAM& dirCelda = leerCelda(c.res, pc);
                const int dirEfectiva = std::stoi(dirCelda.valor);
                CeldaVRAM& destino = vram[dirEfectiva];
                if (destino.tipo == 0) {
                    destino.tipo = origen.tipo;
                }
                destino.valor = origen.valor;
                destino.inicializada = true;
                ++pc;
            } else if (c.coper == OP_INPUT_IND) {
                // Entrada indirecta hacia la celda apuntada por vram[c.res]
                const CeldaVRAM& dirCelda = leerCelda(c.res, pc);
                const int dirEfectiva = std::stoi(dirCelda.valor);
                std::string nombreVar = "@" + std::to_string(dirEfectiva);
                int tipoVar = TIPO_ENTERO;
                auto itSim = infoSimbolos.find(dirEfectiva);
                if (itSim != infoSimbolos.end()) {
                    nombreVar = itSim->second.nombre;
                    tipoVar = itSim->second.tipo;
                }
                std::string entrada;
                if (!onInput || !onInput(nombreVar, tipoVar, entrada)) {
                    throw std::runtime_error(
                        "Ejecución cancelada al solicitar entrada para '" + nombreVar + "'"
                    );
                }
                CeldaVRAM& destino = vram[dirEfectiva];
                destino.tipo = tipoVar;
                destino.valor = entrada;
                destino.inicializada = true;
                ++pc;
            } else {
                const CeldaVRAM& a = leerCelda(c.op1, pc);
                const CeldaVRAM& b = leerCelda(c.op2, pc);
                int tipoRes = TIPO_ENTERO;
                std::string valRes = evaluarOperacionBinaria(c.coper, a, b, pc, tipoRes);
                vram[c.res] = {tipoRes, true, valRes};
                ++pc;
            }
        }

        resultado.exito = true;
    } catch (const std::exception& e) {
        resultado.exito = false;
        resultado.error = e.what();
    }

    resultado.pasosEjecutados = pasos;
    resultado.vramFinal = std::move(vram);
    return resultado;
}

} // namespace Bytecode
