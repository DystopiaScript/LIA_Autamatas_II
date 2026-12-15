# Documentación Técnica: Estatutos, Semántica y Máquina Virtual LIA

**Proyecto:** Compilador LIA (Lenguajes y Autómatas II)  
**Rama:** `SemanticParser`

---

## 1. Arquitectura General del Pipeline

El sistema divide la compilación y la ejecución en dos etapas desacopladas:

1. **Front-End y Código Intermedio (Compilador):**
   - `Lexer` (`src/Lexer.cpp`): convierte el código fuente `.lia` en un flujo de tokens bajo demanda.
   - `Parser` (`src/Parser.cpp`): ejecuta el driver predictivo LL(1) no recursivo sobre la matriz predictiva (`29 x 45`) y la tabla de producciones (`68` producciones).
   - `Semantica` (`src/SemanticParser.cpp`): dispara acciones semánticas embebidas en las producciones y en los *match* de terminales, validando tipos con el cubo semántico y generando una lista lineal de cuádruplos numéricos (`EstadoSemantico::cuadruplos`).

2. **Serialización a Bytecode (`.liac`) y Máquina Virtual (`BytecodeVM`):**
   - `Bytecode::Programa` (`src/BytecodeVM.h`, `src/BytecodeVM.cpp`): serializa la tabla de símbolos, literales y cuádruplos numéricos a un archivo `.liac`.
   - `Bytecode::VirtualMachine` (`src/BytecodeVM.cpp`): carga el `.liac` en una memoria virtual (`VRAM`) y ejecuta los cuádruplos mediante un ciclo *Fetch-Decode-Execute* controlado por un contador de programa (`PC`).
   - Existen dos clientes para la misma VM: el ejecutable independiente de consola `lia_vm.exe` (`vm/main_vm.cpp`) y la consola integrada en `SemanticWindow` (`src/SemanticWindow.cpp`).

---

## 2. Convención de Direcciones y Códigos Internos

Todas las pilas (`PilaO`, `PTipos`, `POper`, `PSaltos`, `temporalesDisponibles`) y los cuádruplos operan exclusivamente con enteros (`int`):

### 2.1 Rangos de Direccionamiento en `VRAM`
| Rango numérico | Uso | Origen |
|---|---|---|
| `0 .. 1999` | Variables declaradas por el usuario | `Simbolo::direccionRAM` (asignación secuencial) |
| `2001 .. 2999` | Registros temporales (`$T1`, `$T2`, ...) | `BASE_TEMPORALES (2000) + n` |
| `3001 ..` | Literales y constantes | `BASE_CONSTANTES (3000) + n` en `tablaLiterales` |
| `-1` | Operando nulo (`_`) | `OPERANDO_NULO` |

### 2.2 Códigos de Tipos (`PTipos`)
| Código | Tipo LIA |
|---|---|
| `301` | `int` (`TIPO_NUM_ENTERO`) |
| `302` | `float` / `real` (`TIPO_NUM_REAL`) |
| `303` | `char` (`TIPO_NUM_CARACTER`) |
| `304` | `bool` (`TIPO_NUM_BOOLEANO`) |
| `305` | `string` (`TIPO_NUM_CADENA`) |

### 2.3 Códigos de Operación (`POper` y `coperNum`)
- Aritméticos: `+` (`105`), `-` (`106`), `*` (`107`), `/` (`108`), `%` (`128`), `NEG` (`1001`).
- Asignación: `=` (`109`).
- Relacionales: `==` (`110`), `<` (`111`), `<=` (`112`), `>` (`113`), `>=` (`114`), `!=` (`115`).
- Lógicos: `!` (`116`), `&&` (`117`), `||` (`118`).
- Marca de fondo falso de paréntesis: `(` (`119`).
- Control de flujo y E/S: `gotofalso` (`1002`), `goto` (`1003`), `input` (`1004`), `output` (`1005`), `gotobreak` (`1006`), `gotoverdadero` (`1007`).

---

## 3. Detalle Técnico por Estatuto

### 3.1 Declaración de Variables (`def`) y Constantes (`const`)
- **Gramática:**
  - Prod. 2: `DECLARA -> def id LID : TIPO ; DECLARA`
  - Prod. 4: `LID -> , id LID` | Prod. 5: `LID -> epsilon`
  - Prod. 67: `DECLARA -> const id : TIPO = FACT ; DECLARA`
- **Comportamiento semántico:**
  - En `def`, `Declaraciones::iniciarDeclaracion()` limpia la lista temporal `identificadoresPendientes`. Cada `match` con `IDENTIFICADOR` mientras `declaracionActiva == true` acumula el lexema; al hacer `match` con `TIPO` (`PR_INT`, `PR_FLOAT`, `PR_CHAR`, `PR_BOOL`, `PR_STRING`), `Declaraciones::declararVariables()` registra cada identificador en `tablaSimbolos` con su `direccionRAM` única.
  - En `const`, `constanteActiva` guarda nombre (`idConstantePendiente`), tipo (`tipoConstantePendiente`) y valor literal (`valorConstantePendiente`). Al hacer `match` con `;`, `Declaraciones::declararConstante()` valida que el literal coincida con el tipo y lo registra con `esConstante = true` y `inicializada = true`.

---

### 3.2 Expresiones y Reciclaje de Temporales (`AVAILS`)
- **Gramática por niveles de precedencia:**
  1. `EXPR` / `EXPR'` (`||`, precedencia 1) — Prod. 34–36
  2. `EXPR2` / `EXPR2'` (`&&`, precedencia 2) — Prod. 37–39
  3. `EXPR3` (`!` unario y `-` unario `NEG`) — Prod. 40, 41, 68
  4. `EXPR4` / `EXPR4'` (`OPREL`: `==`, `!=`, `<`, `<=`, `>`, `>=`, precedencia 3) — Prod. 42–50
  5. `EXPR5` / `EXPR5'` (`+`, `-`, precedencia 4) — Prod. 51–54
  6. `TERM` / `TERM'` (`*`, `/`, `%`, precedencia 5) — Prod. 55–59
  7. `FACT` (`id`, constantes, `( EXPR )`) — Prod. 60–66
- **Mecanismo de reducción:**
  - `FACT -> id` apila la `direccionRAM` (o valor constante) en `PilaO` y su tipo en `PTipos`.
  - `FACT -> literal` registra el literal en `tablaLiterales` (`3001..`) y apila su código en `PilaO`.
  - `FACT -> ( EXPR )` inserta la marca `119` (`(`) en `POper`; al cerrar `)`, `Expresiones::cerrarParentesis()` reduce todo hasta encontrar `119`.
  - Las producciones épsilon (`36`, `39`, `44`, `54`, `59`) llaman a `reducirOperadoresConPrecedenciaMinima(minPrec)`.
  - Al reducir una operación binaria (`reducirOperacion()`): extrae dos operandos y sus tipos, consulta el cubo semántico, solicita un temporal a `obtenerTemporalAvail()`, emite `(coperNum, op1Num, op2Num, tempCod)`, libera los operandos si eran temporales (`liberarTemporalAvail()`) para regresarlos a `temporalesDisponibles`, y apila el temporal resultante en `PilaO`.

---

### 3.3 Asignación (`EST_ASIG`)
- **Gramática:** Prod. 20: `EST_ASIG -> id = EXPR ;`
- **Acción semántica:**
  1. Al seleccionar Prod. 20, `VerificacionSemantica::iniciarAsignacion()` valida que `id` exista y no sea constante, guardando `idDestinoAsignacion` y activando `asignacionActiva = true`.
  2. Se evalúa `EXPR`, dejando su resultado en el tope de `PilaO` y `PTipos`.
  3. Al hacer `match` con `;`, `Expresiones::finalizarAsignacion()` valida compatibilidad de tipos en el cubo semántico para `=`, genera el cuádruplo `(109, exprCod, -1, dirRAM_id)`, libera `exprCod` si era temporal y marca la variable como inicializada.

---

### 3.4 Condicional Simple y Doble (`EST_IF` y `SINO`)
- **Gramática:**
  - Prod. 21: `EST_IF -> if ( EXPR ) then { ESTATUTOS SINO }`
  - Prod. 22: `SINO -> else ESTATUTOS`
  - Prod. 23: `SINO -> epsilon`
- **Acción semántica y cuádruplos:**
  1. Al activar Prod. 21 se enciende `condicionIfPendiente`.
  2. Tras reducir `EXPR`, al hacer `match` con `then` (`PR_THEN`), se apila `BLOQUE_IF` en `bloquesAbiertos` y se llama a `ControlFlujo::iniciarIf()`:
     - Verifica que el tope de `PTipos` sea `BOOLEANO` (`304`).
     - Genera `(1002 [gotofalso], condCod, -1, ___)` en la posición `saltoFalso` y apila `saltoFalso` en `PSaltos`.
  3. **Si hay rama `else` (Prod. 22):**
     - `ControlFlujo::iniciarElse()` saca `saltoFalso` de `PSaltos`, genera `(1003 [goto], -1, -1, ___)` al final de la rama `then`, rellena `saltoFalso` con `CONT` (inicio del `else`), apila el nuevo `goto` en `PSaltos` y activa `elseIfPendiente`.
     - Al hacer `match` con `}` del `BLOQUE_IF` (o al aplicar Prod. 23 `SINO -> epsilon`), `ControlFlujo::finalizarIf()` saca el salto pendiente de `PSaltos` y lo rellena con `CONT`.

---

### 3.5 Ciclo `while` (`EST_WHILE`)
- **Gramática:** Prod. 24: `EST_WHILE -> while ( EXPR ) { ESTATUTOS }`
- **Acción semántica y cuádruplos:**
  1. Al seleccionar Prod. 24, se guarda el inicio de la evaluación de la condición: `estadoSemantico.PSaltos.push(estadoSemantico.CONT)` y se activa `condicionWhilePendiente`.
  2. Tras evaluar `EXPR`, al hacer `match` con `{`, se apila `BLOQUE_WHILE` en `bloquesAbiertos` y se llama a `ControlFlujo::iniciarWhile()`:
     - Valida tipo `BOOLEANO`.
     - Genera `(1002 [gotofalso], condCod, -1, ___)` y apila su índice en `PSaltos` (encima de la dirección de retorno).
  3. Al cerrar `}` correspondiente a `BLOQUE_WHILE`:
     - `ControlFlujo::finalizarWhile()` extrae `saltoFalso` y `inicioCondicion` de `PSaltos` (preservando cualquier `gotobreak` interno), genera `(1003 [goto], -1, -1, inicioCondicion)` y rellena `saltoFalso` con `CONT`.
     - `ControlFlujo::completarBreak()` rellena los `gotobreak` pendientes de ese ciclo con `CONT`.

---

### 3.6 Ciclo `do - dowhile` (`EST_DO`)
- **Gramática:** Prod. 25: `EST_DO -> do ESTATUTOS dowhile ( EXPR ) ;`
- **Acción semántica y cuádruplos:**
  1. Al seleccionar Prod. 25, `ControlFlujo::iniciarDoWhile()` guarda `CONT` (inicio del cuerpo) en `PSaltos` y activa `doWhilePendiente`.
  2. Al hacer `match` con `dowhile`, pasa a `condicionDoWhilePendiente = true` para esperar la reducción de `EXPR`.
  3. Al hacer `match` con `;` final, `ControlFlujo::finalizarDoWhile()` valida que `EXPR` sea `BOOLEANO`, extrae `inicioCuerpo` de `PSaltos` (preservando posibles `gotobreak`) y genera `(1007 [gotoverdadero], condCod, -1, inicioCuerpo)`. Luego `completarBreak()` cierra los `break` pendientes con `CONT`.

---

### 3.7 Ciclo `loop` (`EST_LOOP`)
- **Gramática:** Prod. 26: `EST_LOOP -> loop { ESTATUTOS }`
- **Acción semántica y cuádruplos:**
  1. Al seleccionar Prod. 26, `ControlFlujo::iniciarLoop()` guarda `CONT` (inicio del cuerpo) en `PSaltos` y apila `BLOQUE_LOOP` en `bloquesAbiertos`.
  2. Al cerrar `}` de `BLOQUE_LOOP`, `ControlFlujo::finalizarLoop()` toma la dirección de retorno de `PSaltos` (preservando `gotobreak`), genera `(1003 [goto], -1, -1, inicioCuerpo)` y `completarBreak()` rellena todos los `gotobreak` del ciclo con `CONT`.

---

### 3.8 Ruptura `break` (`EST_BREAK`)
- **Gramática:** Prod. 27: `EST_BREAK -> break ;`
- **Acción semántica:**
  - `ControlFlujo::colocarBreak()` emite `(1006 [gotobreak], -1, -1, ___)` y apila su índice en `PSaltos`.
  - Cuando el ciclo contenedor (`while`, `do-while` o `loop`) finaliza, `completarBreak()` recorre el tope de `PSaltos` y rellena cada `gotobreak` perteneciente a ese ciclo con la dirección `CONT` posterior al ciclo.

---

### 3.9 Entrada (`input`) y Salida (`output`)
- **Gramática:**
  - Prod. 31–33: `EST_READ -> input ( id LIDR ) ;`
  - Prod. 28–30: `EST_WRITE -> output ( EXPR LEXPR ) ;`
- **Acción semántica:**
  - `input`: al activar Prod. 31 se enciende `entradaPorIdentificadorActiva`. Cada `match` con `IDENTIFICADOR` llama a `EntradaSalida::generarEntrada()`, que verifica la existencia de la variable (no constante), la marca como inicializada y emite `(1004 [input], -1, -1, dirRAM_id)`.
  - `output`: al encontrar `,` (Prod. 29) o `)` al cerrar el `output`, se consume el resultado de `PilaO`/`PTipos`, se emite `(1005 [output], -1, -1, resCod)` y se libera `resCod` si era un temporal.

---

## 4. Control de Bloques Anidados (`bloquesAbiertos`)

Dado que `class`, `if`, `while` y `loop` utilizan `{` y `}` para delimitar su alcance, `Parser` mantiene la pila `std::vector<TipoBloque> bloquesAbiertos`:
- Apertura: empuja `BLOQUE_CLASS`, `BLOQUE_IF`, `BLOQUE_WHILE` o `BLOQUE_LOOP`.
- Cierre (`match` con `}`): consulta `bloquesAbiertos.back()`, desapila el bloque y ejecuta únicamente la acción de cierre correspondiente a ese tipo de estructura. Esto garantiza el anidamiento arbitrario entre ciclos y condicionales.

---

## 5. Ciclo de Ejecución en la Máquina Virtual (`BytecodeVM`)

Cuando `Bytecode::VirtualMachine::ejecutar()` carga un `Bytecode::Programa`:

1. **Inicialización de `VRAM`:**
   - Crea entradas para cada símbolo (`0..1999`), marcando como inicializadas solo las constantes.
   - Carga la tabla de literales (`3001..`) infiriendo su tipo base.
2. **Bucle *Fetch-Decode-Execute* (`PC = 1` hasta `cuadruplos.size()`):**
   - **Asignación (`109`):** copia el valor de `vram[op1]` en `vram[res]`.
   - **Saltos:**
     - `1003` (`goto`) y `1006` (`gotobreak`): asignan `PC = res`.
     - `1002` (`gotofalso`): salta a `res` si `vram[op1]` es `"false"` o `"0"`; de lo contrario `PC++`.
     - `1007` (`gotoverdadero`): salta a `res` si `vram[op1]` es `"true"` o `"1"`; de lo contrario `PC++`.
   - **Entrada (`1004`):** invoca `onInput(nombreVar, tipo, valor)` (en `lia_vm` usa `std::getline`, en la consola Qt usa la barra inferior con `QEventLoop`), ajusta formato de cadena/carácter si aplica y escribe en `vram[res]`.
   - **Salida (`1005`):** lee `vram[res]`, remueve comillas externas si es literal de texto/carácter e invoca `onOutput(texto)`.
   - **Operaciones unarias (`116`, `1001`) y binarias (`105..128`):** leen los operandos desde `vram` (lanzando excepción si alguno no está inicializado o si ocurre división/módulo entre cero) y almacenan el resultado tipado en `vram[res]`.
3. **Protección y resultado:**
   - Mantiene un contador `pasos` con tope `maxPasos` (por defecto `100000`) para detener ciclos infinitos.
   - Al concluir, devuelve `ResultadoEjecucion` con el estado de éxito/error, total de instrucciones ejecutadas y una instantánea de `vramFinal`.
