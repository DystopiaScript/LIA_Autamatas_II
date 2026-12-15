#ifndef BYTECODE_VM_H
#define BYTECODE_VM_H

#include <functional>
#include <map>
#include <string>
#include <vector>

namespace Bytecode {

// Códigos de tipo (compatibles con SemanticParser.h)
constexpr int TIPO_ENTERO   = 301;
constexpr int TIPO_REAL     = 302;
constexpr int TIPO_CARACTER = 303;
constexpr int TIPO_BOOLEANO = 304;
constexpr int TIPO_CADENA   = 305;

// Códigos de operación (compatibles con SemanticParser.h)
constexpr int OP_SUMA        = 105;
constexpr int OP_RESTA       = 106;
constexpr int OP_MULT        = 107;
constexpr int OP_DIV         = 108;
constexpr int OP_ASIG        = 109;
constexpr int OP_IGUAL       = 110;
constexpr int OP_MENOR       = 111;
constexpr int OP_MENORIGUAL  = 112;
constexpr int OP_MAYOR       = 113;
constexpr int OP_MAYORIGUAL  = 114;
constexpr int OP_DIFERENTE   = 115;
constexpr int OP_NOT         = 116;
constexpr int OP_AND         = 117;
constexpr int OP_OR          = 118;
constexpr int OP_MODULO      = 128;
constexpr int OP_NEG         = 1001;
constexpr int OP_GOTOFALSO   = 1002;
constexpr int OP_GOTO        = 1003;
constexpr int OP_INPUT       = 1004;
constexpr int OP_OUTPUT      = 1005;
constexpr int OP_GOTOBREAK   = 1006;
constexpr int OP_GOTOVERDAD  = 1007;
// Operaciones para variables dimensionadas (verificacion de rango e indireccion en VRAM)
constexpr int OP_VER         = 1008; // Valida 0 <= vram[op1] < vram[res]
constexpr int OP_CARGAR_IND  = 1009; // Lectura indirecta: vram[res] = vram[vram[op1]]
constexpr int OP_GUARDAR_IND = 1010; // Escritura indirecta: vram[vram[res]] = vram[op1]
constexpr int OP_INPUT_IND   = 1011; // Lectura de consola hacia celda apuntada: vram[vram[res]] = entrada

constexpr int BASE_TEMPORALES = 2000;
constexpr int BASE_CONSTANTES = 3000;
constexpr int OPERANDO_NULO   = -1;

struct SimboloVM {
    int direccionRAM = -1;
    std::string nombre;
    int tipo = TIPO_ENTERO;
    bool esConstante = false;
    std::string valorInicial;
    int totalElementos = 1; // 1 = escalar; >1 = cantidad total de celdas contiguas en VRAM
};

struct CuadruploVM {
    int coper = -1;
    int op1 = OPERANDO_NULO;
    int op2 = OPERANDO_NULO;
    int res = OPERANDO_NULO;
};

struct Programa {
    std::vector<SimboloVM> simbolos;
    std::map<int, std::string> literales;
    std::vector<CuadruploVM> cuadruplos;

    bool guardarArchivo(const std::string& ruta, std::string& error) const;
    bool cargarArchivo(const std::string& ruta, std::string& error);
    std::string aTexto() const;
    bool desdeTexto(const std::string& contenido, std::string& error);
};

struct CeldaVRAM {
    int tipo = TIPO_ENTERO;
    bool inicializada = false;
    std::string valor;
};

struct ResultadoEjecucion {
    bool exito = false;
    std::string error;
    int pasosEjecutados = 0;
    std::map<int, CeldaVRAM> vramFinal;
};

class VirtualMachine {
public:
    using OutputCallback = std::function<void(const std::string&)>;
    using InputCallback = std::function<bool(const std::string& nombreVar, int tipo, std::string& outValor)>;

    ResultadoEjecucion ejecutar(
        const Programa& programa,
        const OutputCallback& onOutput,
        const InputCallback& onInput,
        int maxPasos = 100000
    ) const;
};

std::string nombreTipo(int tipo);

} // namespace Bytecode

#endif // BYTECODE_VM_H
