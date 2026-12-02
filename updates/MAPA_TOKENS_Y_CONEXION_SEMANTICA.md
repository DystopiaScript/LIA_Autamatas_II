# Conexión Parser-Semántica y Mapa Completo de Tokens

**Proyecto:** Compilador LIA (Lenguajes y Autómatas II)  
**Archivos de referencia:** `src/Lexer.cpp`, `src/Parser.h`, `src/Parser.cpp`, `src/SemanticParser.h`, `src/SemanticParser.cpp`, `src/BytecodeVM.h`

---

## 1. Cómo se conecta la semántica en `Parser` con `SemanticParser`

El análisis semántico no lee el código fuente directamente; opera acoplado al recorrido LL(1) mediante un objeto compartido y tres puntos de enlace:

1. **Estado compartido (`Parser::estadoSemantico`):**
   `Parser` posee el atributo `Semantica::EstadoSemantico estadoSemantico;` (`src/Parser.h`), donde viven la tabla de símbolos (`tablaSimbolos`), la tabla de literales (`tablaLiterales`), las 5 pilas numéricas (`PilaO`, `PTipos`, `POper`, `PSaltos`, `temporalesDisponibles`), el contador `CONT` y el vector `cuadruplos`.

2. **Conexión de entrada (`Parser::Analiza()` en `src/Parser.cpp`):**
   Mientras el driver LL(1) procesa la pila sintáctica y pide tokens con `lexer->Dame_un_token()`, dispara dos ganchos hacia `SemanticParser`:
   - **Gancho de Producción (`ejecutarAccionDeProduccion(n)`):** se llama cuando la `MATRIZ_PREDICTIVA` selecciona una regla `n` (`1..68`), antes de insertar su lado derecho en la pila. Traduce el número `n` mediante un `switch` hacia funciones de `Declaraciones`, `VerificacionSemantica`, `Expresiones`, `EntradaSalida` y `ControlFlujo`.
   - **Gancho de Match (`ejecutarAccionDeMatch(X)`):** se llama cuando el terminal `X` en el tope de la pila coincide con el token actual `a`, antes de sacarlo de la pila. Pasa `tokenActual.lexema` o el tipo reconocido (`PR_INT`..`PR_STRING`) a `SemanticParser`, o cierra bloques y expresiones (`)`, `;`, `then`, `{`, `}`, `dowhile`).

3. **Evaluación final (`Semantica::Interprete::ejecutarCuadruplos`):**
   Al terminar `Analiza()`, si `sintaxisCorrecta && semanticaCorrecta`, `Parser` invoca al intérprete interno sobre `estadoSemantico` para reflejar los valores finales de las variables en `tablaSimbolos`.

---

## 2. Mapa Completo de Tokens y Códigos Internos

### 2.1 Gramemas entregados por el `Lexer` (`100 .. 131`)

| Código (Gramema) | Token / Símbolo | Notas |
|---|---|---|
| `100` | Palabra reservada genérica | El `Parser` la distingue por su `lexema` (`RESERVADA_A_CODIGO`) |
| `101` | `id` (Identificador) | Nombres de variables, constantes o clase |
| `102` | `cteentera` | Constante numérica entera |
| `103` | `ctereal` | Constante numérica real (decimal) |
| `104` | `ctenotacion` | Constante en notación científica (`E`/`e`) |
| `105` | `+` | Operador suma |
| `106` | `-` | Operador resta / menos unario |
| `107` | `*` | Operador multiplicación |
| `108` | `/` | Operador división |
| `109` | `=` | Operador asignación |
| `110` | `==` | Operador relacional igual |
| `111` | `<` | Operador relacional menor que |
| `112` | `<=` | Operador relacional menor o igual |
| `113` | `>` | Operador relacional mayor que |
| `114` | `>=` | Operador relacional mayor o igual |
| `115` | `!=` | Operador relacional diferente |
| `116` | `!` | Operador lógico NOT |
| `117` | `&&` | Operador lógico AND |
| `118` | `\|\|` | Operador lógico OR |
| `119` | `(` | Paréntesis que abre |
| `120` | `)` | Paréntesis que cierra |
| `121` | `[` | Corchete que abre |
| `122` | `]` | Corchete que cierra |
| `123` | `;` | Punto y coma |
| `124` | `,` | Coma |
| `125` | `ctecaracter` | Constante de carácter (`'a'`) |
| `126` | `ctestring` | Constante de cadena (`"texto"`) |
| `127` | Comentario de línea (`$...`) | Consumido internamente por el `Lexer` |
| `128` | `%` | Operador módulo |
| `129` | `{` | Llave que abre |
| `130` | `}` | Llave que cierra |
| `131` | `:` | Dos puntos |
| `999` | `$` (`FIN_ENTRADA`) | Token virtual de fin de archivo |

---

### 2.2 Errores Léxicos del `Lexer` (`500 .. 508`)

| Código | Significado |
|---|---|
| `500` | Punto decimal sin dígitos posteriores |
| `501` | Exponente (`E`/`e`) inválido en notación científica |
| `502` | Signo en exponente sin dígitos posteriores |
| `503` | `&` incompleto (se esperaba `&&`) |
| `504` | `\|` incompleto (se esperaba `\|\|`) |
| `505` | Carácter vacío (`''`) |
| `506` | Carácter inválido o no reconocido al inicio de token |
| `507` | Constante carácter sin comilla de cierre o con más de un carácter |
| `508` | Cadena sin comilla de cierre antes del salto de línea |

---

### 2.3 Palabras Reservadas Traducidas por el `Parser` (`200 .. 217`)

El `Lexer` entrega todas estas palabras con gramema `100`, y `Parser::codigoDelToken()` las mapea según su `lexema`:

| Código | Enum en `Parser.h` | Lexema(s) |
|---|---|---|
| `200` | `PR_CLASS` | `class` |
| `201` | `PR_DEF` | `def` |
| `202` | `PR_INT` | `int` |
| `203` | `PR_FLOAT` | `float`, `real` |
| `204` | `PR_CHAR` | `char` |
| `205` | `PR_BOOL` | `bool` |
| `206` | `PR_STRING` | `string` |
| `207` | `PR_IF` | `if` |
| `208` | `PR_ELSE` | `else` |
| `209` | `PR_WHILE` | `while` |
| `210` | `PR_DO` | `do` |
| `211` | `PR_DOWHILE` | `dowhile` |
| `212` | `PR_LOOP` | `loop` |
| `213` | `PR_BREAK` | `break` |
| `214` | `PR_INPUT` | `input` |
| `215` | `PR_OUTPUT` | `output` |
| `216` | `PR_CONST` | `const` |
| `217` | `PR_THEN` | `then` |

*(Nota: `endclass` tiene entrada `100` en `Lexer::PALABRAS_RESERVADAS`, pero no forma parte de la gramática actual).*

---

### 2.4 No Terminales de la Gramática LL(1) (`1 .. 29`)

Representan las filas de `MATRIZ_PREDICTIVA` (`indice = codigo - 1`):

| Código | Enum en `Parser.h` | Símbolo |
|---|---|---|
| `1` | `NT_PROGRAM` | `PROGRAM` |
| `2` | `NT_DECLARA` | `DECLARA` |
| `3` | `NT_LID` | `LID` |
| `4` | `NT_TIPO` | `TIPO` |
| `5` | `NT_ESTATUTOS` | `ESTATUTOS` |
| `6` | `NT_EST_ASIG` | `EST_ASIG` |
| `7` | `NT_EST_IF` | `EST_IF` |
| `8` | `NT_SINO` | `SINO` |
| `9` | `NT_EST_WHILE` | `EST_WHILE` |
| `10` | `NT_EST_DO` | `EST_DO` |
| `11` | `NT_EST_LOOP` | `EST_LOOP` |
| `12` | `NT_EST_BREAK` | `EST_BREAK` |
| `13` | `NT_EST_WRITE` | `EST_WRITE` |
| `14` | `NT_LEXPR` | `LEXPR` |
| `15` | `NT_EST_READ` | `EST_READ` |
| `16` | `NT_LIDR` | `LIDR` |
| `17` | `NT_EXPR` | `EXPR` |
| `18` | `NT_EXPR_P` | `EXPR'` |
| `19` | `NT_EXPR2` | `EXPR2` |
| `20` | `NT_EXPR2_P` | `EXPR2'` |
| `21` | `NT_EXPR3` | `EXPR3` |
| `22` | `NT_EXPR4` | `EXPR4` |
| `23` | `NT_EXPR4_P` | `EXPR4'` |
| `24` | `NT_OPREL` | `OPREL` |
| `25` | `NT_EXPR5` | `EXPR5` |
| `26` | `NT_EXPR5_P` | `EXPR5'` |
| `27` | `NT_TERM` | `TERM` |
| `28` | `NT_TERM_P` | `TERM'` |
| `29` | `NT_FACT` | `FACT` |

---

### 2.5 Códigos Internos Semánticos y de `BytecodeVM`

#### Códigos de Tipo (`PTipos` y `[SIMBOLOS]`)
| Código | Constante | Tipo |
|---|---|---|
| `301` | `TIPO_NUM_ENTERO` | `int` |
| `302` | `TIPO_NUM_REAL` | `float` / `real` |
| `303` | `TIPO_NUM_CARACTER` | `char` |
| `304` | `TIPO_NUM_BOOLEANO` | `bool` |
| `305` | `TIPO_NUM_CADENA` | `string` |
| `-1` | `TIPO_NUM_ERROR` | Error de tipo |

#### Instrucciones Especiales en `POper` / Cuádruplos (`1001 .. 1007`)
*(Los operadores binarios/unarios normales conservan su mismo código de gramema `105 .. 128`)*

| Código | Constante | Operación |
|---|---|---|
| `1001` | `OP_NUM_NEG` | Menos unario (`NEG`) |
| `1002` | `OP_NUM_GOTOFALSO` | Salto condicional `gotofalso` |
| `1003` | `OP_NUM_GOTO` | Salto incondicional `goto` |
| `1004` | `OP_NUM_INPUT` | Entrada de datos `input` |
| `1005` | `OP_NUM_OUTPUT` | Salida de datos `output` |
| `1006` | `OP_NUM_GOTOBREAK` | Salto de ruptura `gotobreak` |
| `1007` | `OP_NUM_GOTOVERDAD` | Salto condicional `gotoverdadero` |

#### Direccionamiento de Operandos (`PilaO`, Cuádruplos y `VRAM`)
| Rango | Significado |
|---|---|
| `-1` | Operando nulo (`_`, `OPERANDO_NULO`) |
| `0 .. 1999` | Variables declaradas (`direccionRAM`) |
| `2001 .. 2999` | Registros temporales (`BASE_TEMPORALES + n`, ej. `2001` = `$T1`) |
| `3001 ..` | Literales y constantes (`BASE_CONSTANTES + n`, ej. `3001` = primera literal) |
