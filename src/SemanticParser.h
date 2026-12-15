#ifndef SEMANTIC_PARSER_H
#define SEMANTIC_PARSER_H

/**
 * @file SemanticParser.h
 * @brief API modular para semántica y generación de código intermedio.
 *
 * Los módulos tienen responsabilidades separadas:
 *
 * 1. VerificacionSemantica:
 *    tabla de símbolos, PTipos, cubo semántico y compatibilidad de tipos.
 * 2. Declaraciones:
 *    acumulación de identificadores y registro de variables/constantes.
 * 3. Expresiones:
 *    acciones del diagrama de EXPR, FACT, TERM, relaciones, &&, || y !.
 * 4. EntradaSalida:
 *    validación de destinos y generación de input/output.
 * 5. GeneracionCodigo:
 *    PilaO, POper, AVAIL, CONT y cuádruplos.
 * 6. ControlFlujo:
 *    PSaltos y backpatching de estatutos condicionales.
 *
 * Esta capa permanece independiente del driver LL(1) de Parser.
 */

#include <cstddef>
#include <map>
#include <stack>
#include <string>
#include <vector>

namespace Semantica {

enum class TipoDato {
    ENTERO,
    REAL,
    CARACTER,
    BOOLEANO,
    CADENA,
    ERROR_SEMANTICO
};

// ============================================================================
// CODIGOS NUMERICOS PARA PILAS Y CUADRUPLOS (Requerimiento académico)
// ============================================================================

// Codigos de Tipos de Datos (Serie 300)
constexpr int TIPO_NUM_ENTERO    = 301;
constexpr int TIPO_NUM_REAL      = 302;
constexpr int TIPO_NUM_CARACTER  = 303;
constexpr int TIPO_NUM_BOOLEANO  = 304;
constexpr int TIPO_NUM_CADENA    = 305;
constexpr int TIPO_NUM_ERROR     = -1;

// Codigos de Operadores en POper y Cuadruplos (Gramemas y Serie 1000)
constexpr int OP_NUM_SUMA        = 105; // +
constexpr int OP_NUM_RESTA       = 106; // -
constexpr int OP_NUM_MULT        = 107; // *
constexpr int OP_NUM_DIV         = 108; // /
constexpr int OP_NUM_ASIG        = 109; // =
constexpr int OP_NUM_IGUAL       = 110; // ==
constexpr int OP_NUM_MENOR       = 111; // <
constexpr int OP_NUM_MENORIGUAL  = 112; // <=
constexpr int OP_NUM_MAYOR       = 113; // >
constexpr int OP_NUM_MAYORIGUAL  = 114; // >=
constexpr int OP_NUM_DIFERENTE   = 115; // !=
constexpr int OP_NUM_NOT         = 116; // !
constexpr int OP_NUM_AND         = 117; // &&
constexpr int OP_NUM_OR          = 118; // ||
constexpr int OP_NUM_PAREN_ABRE  = 119; // (
//constexpr int OP_NUM_CORCH_ABRE  = 121; // [
constexpr int OP_NUM_MODULO      = 128; // %
constexpr int OP_NUM_NEG         = 1001; // Menos unario (-)
constexpr int OP_NUM_GOTOFALSO   = 1002; // Salto condicional gotofalso
constexpr int OP_NUM_GOTO        = 1003; // Salto incondicional goto
constexpr int OP_NUM_INPUT       = 1004; // Entrada de datos
constexpr int OP_NUM_OUTPUT      = 1005; // Salida de datos
constexpr int OP_NUM_GOTOBREAK   = 1006; // Salto goto para break
constexpr int OP_NUM_GOTOVERDAD  = 1007; // Salto condicional gotoverdadero
// Operaciones para variables dimensionadas (rango + indireccion en VRAM)
constexpr int OP_NUM_VER         = 1008; // Verifica 0 <= indice < limite
constexpr int OP_NUM_CARGAR_IND  = 1009; // Lectura indirecta: res = vram[vram[op1]]
constexpr int OP_NUM_GUARDAR_IND = 1010; // Escritura indirecta: vram[vram[res]] = vram[op1]
constexpr int OP_NUM_INPUT_IND   = 1011; // Entrada indirecta: vram[vram[res]] = input

// Series de direccionamiento para PilaO
constexpr int BASE_TEMPORALES    = 2000; // $T1 = 2001, $T2 = 2002...
constexpr int BASE_CONSTANTES    = 3000; // Literales = 3001, 3002...
//constexpr int BASE_DIRECCIONES   = 6000; // Direcciones de memoria en variables dimensionadas
constexpr int OPERANDO_NULO      = -1;   // Operando vacio (_)

int operadorACodigo(const std::string& op);
std::string codigoAOperador(int cod);

int tipoACodigo(TipoDato tipo);
TipoDato codigoATipo(int cod);

struct EstadoSemantico;
int registrarLiteral(EstadoSemantico& estado, const std::string& valor, TipoDato tipo);
std::string resolverOperandoVisual(const EstadoSemantico& estado, int opNum);

struct MetadataArreglo {
    bool esArreglo = false;
    int multiplicador = 0;
    int suma = 0;
    int numeroDimension = 1;
    int size = 1;
    Semantica::MetadataArreglo* nodoSiguiente = nullptr;
};

struct Simbolo {
    std::string id;
    TipoDato tipo = TipoDato::ERROR_SEMANTICO;
    // No es un puntero C++ ni una direccion fisica del proceso. Es la
    // posicion logica que el compilador asigna dentro de la memoria virtual
    // del programa fuente para poder generar y leer cuadruplos.
    int direccionRAM = -1;
    MetadataArreglo* apuntador = nullptr;
    bool dimensionada = false;
    bool inicializada = false;
    bool esConstante = false;
    std::string valorConstante;
    // Valor conocido durante la simulacion semantica. No representa memoria
    // real: permite mostrar, por ejemplo, que resultado vale 30 despues de
    // procesar `resultado = base + 20`. Si el dato depende de input, queda
    // en false porque el compilador no conoce la entrada futura.
    bool valorConocido = false;
    std::string valorActual;
    int dimensionTotal = 0;
    int totalElementos = 0;
    int base = 0;
};

struct declaracionPendiente{
    std::string id;
    MetadataArreglo* apuntador = nullptr;
    int dimensionTotal = 0;
    int totalElementos = 0;
};
struct Cuadruplo {
    // Campos numericos exigidos para las pilas y cuadruplos
    int coperNum = 0;
    int op1Num = OPERANDO_NULO;
    int op2Num = OPERANDO_NULO;
    int resNum = OPERANDO_NULO;

    // Campos visuales legibles para SemanticWindow
    std::string coper;
    std::string op1;
    std::string op2;
    std::string res;

    // Operandos con sus referencias internas preservadas (@VRAM[n], $Tn, o literales)
    // para que el intérprete distinga una dirección RAM de un número literal.
    std::string op1Raw;
    std::string op2Raw;
    std::string resRaw;
};

struct HistorialPilas {
    int paso = 0;
    std::string accion;
    // Registros numericos de las pilas
    std::vector<int> operandosNum;
    std::vector<int> tiposNum;
    std::vector<int> operadoresNum;
    std::vector<int> availNum;
    std::vector<int> dimensiones;
    std::vector<int> saltos;

    // Cadenas formateadas numericamente para la interfaz visual
    std::vector<std::string> operandos;
    std::vector<std::string> tipos;
    std::vector<std::string> operadores;
    std::vector<std::string> avail;
};

struct EstadoSemantico {
    // ---------------------------------------------------------------------
    // Estado de verificación semántica
    // ---------------------------------------------------------------------
    std::map<std::string, Simbolo> tablaSimbolos;

    // ---------------------------------------------------------------------
    // Pilas de trabajo numericas (Requerimiento de la materia)
    // ---------------------------------------------------------------------
    std::stack<int> PilaO;   // Direcciones RAM (0..), Temporales (2001..), Literales (3001..)
    std::stack<int> PTipos;  // Codigos de tipo (301..305)
    std::stack<int> POper;   // Codigos de operadores (105..128, 1001..1005)
    std::stack<int> PSaltos; // Indices de cuadruplos para backpatching
    std::stack<int> PDim;    // Pila auxiliar para acceder a variables dimensionadas

    // ---------------------------------------------------------------------
    // Generación de código intermedio
    // ---------------------------------------------------------------------
    // AVAIL: temporales disponibles para reutilización (codigos numericos 2001, 2002...)
    std::stack<int> temporalesDisponibles;
    int siguienteTemporal = 1;

    // Tabla de constantes literales reconocidas (mapea id 3001.. a texto literal)
    std::map<int, std::string> tablaLiterales;
    std::map<std::string, int> literalAId;
    int siguienteLiteral = BASE_CONSTANTES + 1;

    // CONT: dirección del siguiente cuádruplo. El material inicia en 1.
    int CONT = 1;
    std::vector<Cuadruplo> cuadruplos;
    std::vector<HistorialPilas> historialPilas;

    // Mapa auxiliar para propagar valores conocidos entre cuadruplos:
    //
    //     10 + 20 -> $T1 -> resultado
    //
    // No reemplaza a la memoria virtual. Solo permite presentar en la
    // interfaz los resultados que se pueden deducir sin ejecutar el programa.
    std::map<std::string, std::string> valoresTemporales;

    // Contador de direcciones logicas de la RAM virtual del programa.
    // Comienza en cero para que la primera variable ocupe VRAM[0].
    int siguienteDireccionRAM = 0;

    // ---------------------------------------------------------------------
    // Estado transitorio de declaraciones y asignaciones
    // ---------------------------------------------------------------------
    std::vector<std::string> identificadoresPendientes;
    std::vector<declaracionPendiente> declaracionesPendientes;
    std::string idDestinoAsignacion;
    TipoDato tipoDestinoAsignacion = TipoDato::ERROR_SEMANTICO;

    // Estado de indireccion para variables dimensionadas (distingue escritura vs lectura)
    bool enLadoIzquierdoAsignacion = false;
    bool destinoAsignacionEsArreglo = false;
    int direccionTemporalDestinoArreglo = OPERANDO_NULO;
    std::stack<bool> pilaEsEscrituraArreglo;

    int dim=0;
    MetadataArreglo* nodoActual = nullptr; 
    int base=0;
};

std::string tipoToString(TipoDato tipo);

/**
 * Acciones de VERIFICACIÓN SEMÁNTICA.
 *
 * Estas acciones trabajan principalmente con la tabla de símbolos, PTipos y
 * el cubo semántico. No generan cuádruplos por sí mismas.
 */
namespace VerificacionSemantica {

/**
 * Registra una variable simple, asignándole tipo y dirección RAM.
 * Rechaza identificadores vacíos, tipos inválidos y redeclaraciones.
 */
void registrarSimbolo(
    EstadoSemantico& estado,
    const std::string& id,
    TipoDato tipo,
    int& pos
);

/**
 * Busca un identificador declarado. Si no existe, lanza un error semántico.
 */
const Simbolo& buscarSimbolo(
    const EstadoSemantico& estado,
    const std::string& id
);

/**
 * Apila un tipo válido en PTipos. Debe acompañar a un elemento de PilaO.
 */
void apilarTipo(
    EstadoSemantico& estado,
    TipoDato tipo
);

/**
 * Consulta la compatibilidad de dos tipos para un operador binario.
 * Devuelve ERROR_SEMANTICO cuando la combinación no es válida.
 */
TipoDato CuboSemantico(
    TipoDato t1,
    const std::string& operador,
    TipoDato t2
);

/**
 * Consume dos tipos, consulta el cubo semántico y apila el tipo resultante.
 */
void validarOperacion(
    EstadoSemantico& estado,
    const std::string& operador
);

/**
 * Valida operaciones unarias: '!' para BOOLEANO y 'NEG' para ENTERO/REAL.
 */
void validarOperacionUnaria(
    EstadoSemantico& estado,
    const std::string& operador
);

/**
 * Determina si el tipo fuente puede asignarse al tipo destino.
 */
bool tiposCompatiblesAsignacion(
    TipoDato destino,
    TipoDato fuente
);

/**
 * Inicia el contexto de una asignación y valida su identificador destino.
 */
void iniciarAsignacion(
    EstadoSemantico& estado,
    const std::string& idDestino
);

/**
 * Valida el tipo final de la expresión contra el destino actual.
 */
void validarAsignacion(
    EstadoSemantico& estado,
    TipoDato tipoExpresion
);

/**
 * Conserva un identificador mientras la declaración aún no tiene tipo.
 */
void acumularIdentificadorDeclaracion(
    EstadoSemantico& estado,
    const std::string& id
);

/**
 * Registra todos los identificadores pendientes con el tipo indicado.
 */
void registrarDeclaracion(
    EstadoSemantico& estado,
    TipoDato tipo
);

} // namespace VerificacionSemantica

/**
 * Acciones semánticas de DECLARACIONES.
 *
 * Este módulo no modifica la gramática. Permite que el parser, al reconocer
 * una declaración, acumule identificadores y después los registre como
 * variables o constantes.
 */
namespace Declaraciones {

/** Limpia los identificadores acumulados de una declaración anterior. */
void iniciarDeclaracion(EstadoSemantico& estado);

/** Añade un identificador a la declaración que está siendo construida. */
void acumularIdentificador(
    EstadoSemantico& estado,
    const std::string& id
);

/** Registra como variables todos los identificadores acumulados. */
void declararVariables(
    EstadoSemantico& estado,
    TipoDato tipo
);

/**  */
void crearNodo(
    EstadoSemantico& estado
);

/**  */
void verificarEntero(
    EstadoSemantico& estado,
    std::string& valor
);

/**  */
void calcularMultiplicadores(
    EstadoSemantico& estado
);

void reiniciarDimension(
    EstadoSemantico& estado
);

/** */
std::string obtenerDimensiones(
    Simbolo simbolo
);

/** Registra una constante con su tipo y representación textual de valor. */
void declararConstante(
    EstadoSemantico& estado,
    const std::string& id,
    TipoDato tipo,
    const std::string& valor
);

} // namespace Declaraciones

/**
 * Acciones semánticas de EXPRESIONES.
 *
 * Una expresión puede ser aritmética o booleana. Incluye constantes,
 * identificadores, paréntesis, operadores aritméticos, relacionales, AND y
 * OR. El resultado queda en el tope de PilaO y PTipos.
 */
namespace Expresiones {

/** Busca un id, apila su dirección/valor y apila su tipo. */
void apilarIdentificador(
    EstadoSemantico& estado,
    const std::string& id
);

/** Apila una constante literal y su tipo correspondiente. */
void apilarConstante(
    EstadoSemantico& estado,
    const std::string& valor,
    TipoDato tipo
);

/** Guarda un operador binario en POper. */
void recibirOperador(
    EstadoSemantico& estado,
    const std::string& operador
);

/** Guarda '!' o convierte '-' unario en 'NEG' dentro de POper. */
void recibirOperadorUnario(
    EstadoSemantico& estado,
    const std::string& operador
);

/** Inserta la marca de fondo falso '(' en POper. */
void abrirParentesis(EstadoSemantico& estado);

/** Reduce hasta '(' y elimina la marca de fondo falso. */
void cerrarParentesis(EstadoSemantico& estado);

/** Reduce todos los operadores restantes de la expresión actual. */
void finalizarOperacionPendiente(EstadoSemantico& estado);

/** Extrae el resultado y su tipo de las pilas de la expresión. */
std::string obtenerResultado(
    EstadoSemantico& estado
);

/**
 * Finaliza una asignación usando el resultado que está en las pilas.
 *
 * Esta operación no apila '=' en POper. Primero valida el tipo del
 * resultado, después consume exactamente un elemento de PilaO y PTipos y
 * finalmente genera el cuádruplo de asignación.
 */
void finalizarAsignacion(EstadoSemantico& estado);

void almacenarId(
    EstadoSemantico& estado,
    std::string id
);

void iniciarDimension(
    EstadoSemantico& estado
);
void verificarDimension(
    EstadoSemantico& estado
);
void siguienteDimension(
    EstadoSemantico& estado
);
void finalizarAccesoDimensionado(
    EstadoSemantico& estado
);

} // namespace Expresiones

/**
 * Acciones semánticas de entrada y salida.
 *
 * Entrada recibe identificadores; salida recibe el resultado de una
 * expresión. La generación se mantiene separada de la validación.
 */
namespace EntradaSalida {

/** Comprueba que input reciba una variable existente y modificable. */
void validarDestinoEntrada(
    const EstadoSemantico& estado,
    const std::string& id
);

/** Genera el cuádruplo input para una variable. */
int generarEntrada(
    EstadoSemantico& estado,
    const std::string& id
);

/**
 * Genera `(output, _, _, resultado)` para el resultado de una expresión.
 */
int generarSalida(
    EstadoSemantico& estado,
    const std::string& resultadoExpresion
);

} // namespace EntradaSalida

/**
 * Acciones de GENERACIÓN DE CÓDIGO INTERMEDIO.
 *
 * Estas acciones trabajan con PilaO, POper, AVAIL y CONT. Algunas se ejecutan
 * en el mismo punto que una verificación de tipos, pero sus responsabilidades
 * son distintas.
 */
namespace GeneracionCodigo {

/** Guarda una fotografia de las cuatro pilas despues de una accion. */
void registrarEstadoPilas(
    EstadoSemantico& estado,
    const std::string& accion
);

/** Coloca un operando textual en PilaO. */
void apilarOperando(
    EstadoSemantico& estado,
    const std::string& operando
);

/** Coloca un operador reconocido en POper. */
void guardarOperador(
    EstadoSemantico& estado,
    const std::string& operador
);

/** Inserta o reutiliza la marca de apertura de un paréntesis. */
void abrirParentesis(EstadoSemantico& estado);

void abrirCorchete(EstadoSemantico& estado);

/** Reduce operadores hasta encontrar y quitar '('. */
void cerrarParentesis(EstadoSemantico& estado);

void cerrarCorchete(EstadoSemantico& estado);

/** Obtiene un temporal nuevo o reutilizado desde AVAIL. */
std::string obtenerTemporalAvail(EstadoSemantico& estado);

/** Devuelve un temporal que ya no se necesita a AVAIL. */
void liberarTemporalAvail(
    EstadoSemantico& estado,
    const std::string& operando
);

/** Crea un cuádruplo y devuelve su índice lógico en CONT. */
int generarCuadruplo(
    EstadoSemantico& estado,
    const std::string& operador,
    const std::string& op1,
    const std::string& op2,
    const std::string& resultado
);

/** Valida y genera una operación binaria con dos operandos. */
void reducirOperacion(
    EstadoSemantico& estado,
    const std::string& operador
);

/** Valida y genera una operación unaria, actualmente '!'. */
void reducirOperacionUnaria(
    EstadoSemantico& estado,
    const std::string& operador
);

/** Genera la asignación del resultado de una expresión al destino. */
void generarAsignacion(
    EstadoSemantico& estado,
    const std::string& expresion
);

/** Devuelve la prioridad del operador o -1 si no es reconocido. */
int precedencia(const std::string& operador);

} // namespace GeneracionCodigo

/**
 * Acciones de GENERACIÓN Y RELLENADO DE SALTOS.
 */
namespace ControlFlujo {

// --- [ESTATUTO: IF-THEN / IF-THEN-ELSE] ---
/**
 * Consume la condición de PilaO/PTipos y genera un gotofalso pendiente.
 * La condición debe ser de tipo BOOLEANO.
 */
void iniciarIf(EstadoSemantico& estado);

/**
 * Genera el goto que salta el bloque ELSE, rellena el gotofalso con el
 * inicio del ELSE y conserva el goto pendiente en PSaltos.
 */
void iniciarElse(EstadoSemantico& estado);

/**
 * Completa el salto pendiente al finalizar un IF-THEN o un IF-THEN-ELSE.
 */
void finalizarIf(EstadoSemantico& estado);

// --- [ESTATUTO: WHILE] ---
/**
 * Valida que la condición de POper y PTipos es booleana
 * y genera el gotofalso pendiente
 */
void iniciarWhile(EstadoSemantico& estado);

/**
 * Crea un goto que se devuelve al gotofalso pendiente
 * y rellena el gotofalso pendiente
 */
void finalizarWhile(EstadoSemantico& estado);

// --- [ESTATUTO: DO-WHILE] ---
/**
 * Guarda CONT en PSaltos
 */
void iniciarDoWhile(EstadoSemantico& estado);

/**
 * Valida que la condición de POper y PTipos es booleana
 * y genera un gotoverdadero hacia el valor guardado en PSaltos
 */
void finalizarDoWhile(EstadoSemantico& estado);

// --- [ESTATUTO: LOOP] ---
/**
 * Guarda CONT en PSaltos
 */
void iniciarLoop(EstadoSemantico& estado);

/**
 * Genera un goto hacia el valor almacenadao en PSaltos
 */
void finalizarLoop(EstadoSemantico& estado);

// --- [ESTATUTO: BREAK] ---
/**
 * Genera un gotobreak pendiente
 */
int colocarBreak(EstadoSemantico& estado);

/**
 * Busca el último elemento de PSaltos en búsqueda de un gotobreak pendiente
 * En caso de serlo, rellena el gotobreakpendiente
 */
void completarBreak(EstadoSemantico& estado);

/** Genera un salto pendiente y lo registra en PSaltos. */
int generarSalto(
    EstadoSemantico& estado,
    const std::string& operador,
    const std::string& operando
);

/** Completa el destino de un salto ya generado. */
void completarSalto(
    EstadoSemantico& estado,
    int indiceCuadruplo,
    int destino
);

} // namespace ControlFlujo


/**
 * Módulo de INTERPRETACIÓN / EVALUACIÓN DE CUÁDRUPLOS.
 *
 * Simula la ejecución secuencial y con saltos (gotofalso, goto) de los
 * cuádruplos generados, actualizando la memoria de variables de forma
 * que la tabla de símbolos refleje el valor final de la rama efectivamente
 * ejecutada.
 */
namespace Interprete {

void ejecutarCuadruplos(EstadoSemantico& estado);

} // namespace Interprete

/**
 * Limpia el estado completo antes de iniciar otro análisis.
 */
void reiniciarEstado(EstadoSemantico& estado);

} // namespace Semantica

#endif // SEMANTIC_PARSER_H
