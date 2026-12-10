# Correcciones de Variables Dimensionadas y Ejecucion en BytecodeVM

Este documento resume que se modifico, en que lineas exactas, la comparacion **Antes vs Despues** y por que era necesario para que las variables dimensionadas (1D, 2D, 3D y N-D) ejecuten realmente en `BytecodeVM` y `.liac`.

---

## 1. Lo que ya estaba bien (no se movio)
V
Las acciones semanticas de variables diVmensionadas ya estaban correctamente insertadas en las producciones LL(1) de `Parser.cpp`:
- Declaracion (`DIM`, producciones 69 y 70): `ACC_DIM_NODO`, `ACC_DIM_INT`, `ACC_DIM_MULT`.
- Acceso (`DIM2` y `LDIM2`, producciones 71 a 74): `ACC_DIM_ALID`, `ACC_DIM_INID`, `ACC_DIM_VDIM`, `ACC_DIM_SDIM`, `ACC_DIM_FDIM`.

No se creo ninguna accion nueva ni se cambio la sintaxis (`def cubo[5][3][3] : int;` para declarar y `cubo[3, 2, 1]` para acceder).

---

## 2. Cual era el problema principal

En `PilaO` y en los cuadruplos, un temporal (`2001..`) siempre significa **valor**.
Con un arreglo (`v[i]` o `cubo[3, 2, 1]`), la direccion de la celda (`base + desplazamiento`) solo se conoce al ejecutar y queda en un temporal (`$Tdir`), pero:
- El resto del compilador (`+`, `*`, `=`, `output`, `if`) y `BytecodeVM` trataban `$Tdir` como **valor** y no como **direccion apuntada en `vram`**.
- Ademas, al declarar el arreglo solo se reservaba 1 celda en RAM en vez de `totalElementos`, y en lectura (`FACT`) se apilaba dos veces el `id` del arreglo (`ACC_FACT_ID` + `ACC_DIM_ALID`).

La solucion fue separar **valor** de **direccion** mediante 3 cuadruplos explicitos:
- `VER` (`1008`): valida `0 <= indice < size` en ejecucion.
- `CARGAR_IND` (`1009`): en lectura (`FACT`), lee `vram[vram[$Tdir]]` hacia un temporal normal `$Tval` y deja `$Tval` (un **valor**) en `PilaO`.
- `GUARDAR_IND` (`1010`): en escritura (`v[i] = expr`), guarda `expr` en `vram[vram[$Tdir]]`.

---

## 3. Cambios puntuales por archivo (Antes vs Despues)

### A. `src/Parser.cpp`

1. **Fila `17 EXPR` en `MATRIZ_PREDICTIVA` (linea 65):**
   - **Antes:** tenia `73` en la columna `,` y `34` en la columna `]`.
   - **Despues:** ambas columnas quedaron en `-1`.

2. **Produccion 4 `LID` (lineas 96-97):**
   - **Antes:** `{4, 124, 101, ACC_DEF_ID, 3, 0, ...}` (no permitia arreglos despues de una coma).
   - **Despues:** `{5, 124, 101, ACC_DEF_ID, 30, 3, 0, ...}` (agrega `DIM` para soportar `def v[5], x, i : int;`).

3. **Produccion 67 `const` (lineas 222-223):**
   - **Antes:** `{12, 216, 101, ACC_CONST_ID, 30, 131, 4, ...}` (llamaba `DIM` y tronaba en `calcularMultiplicadores` porque `const` no llena `declaracionesPendientes`).
   - **Despues:** `{11, 216, 101, ACC_CONST_ID, 131, 4, ...}` (se retiro `30`).

4. **Produccion 69 `DIM` (lineas 226-227):**
   - **Antes:** `{8, 121, ACC_DIM_NODO, 102, ACC_DIM_INT, 122, 30, 0, ...}` (longitud `8` con solo `6` simbolos: empujaba dos `0` a la pila).
   - **Despues:** `{6, 121, ACC_DIM_NODO, 102, ACC_DIM_INT, 122, 30, 0, ...}`.

5. **`columnaDe(FIN_ENTRADA)` (lineas 810-811):**
   - **Antes:** `case FIN_ENTRADA: return 44;` (chocaba con `[`, que ahora es columna `44`).
   - **Despues:** `case FIN_ENTRADA: return 46;`.

6. **`nombreSimbolo()` (lineas 969-980):**
   - **Antes:** `ACC_DIM_*`, `[` y `]` imprimian `?(437)` en la traza.
   - **Despues:** devuelven `"ACC_DIM_NODO"`..`"ACC_DIM_FDIM"`, `"["` y `"]"`.

---

### B. `src/SemanticParser.h`

1. **Opcodes de indireccion (lineas 78-85):**
   - **Despues:** se agregaron `OP_NUM_VER = 1008`, `OP_NUM_CARGAR_IND = 1009`, `OP_NUM_GUARDAR_IND = 1010`, `OP_NUM_INPUT_IND = 1011`.

2. **Estado transitorio en `EstadoSemantico` (lineas 230-237):**
   - **Antes:** solo tenia `idDestinoAsignacion`, `tipoDestinoAsignacion`, `dim`, `nodoActual` (sin inicializar) y `base`.
   - **Despues:** se agregaron `enLadoIzquierdoAsignacion`, `destinoAsignacionEsArreglo`, `direccionTemporalDestinoArreglo`, `pilaEsEscrituraArreglo` y se inicializo `nodoActual = nullptr`.

---

### C. `src/SemanticParser.cpp`

1. **`operadorACodigo()` y `codigoAOperador()` (lineas 188-226):**
   - **Despues:** se mapearon `"VER"`, `"CARGAR_IND"`, `"GUARDAR_IND"`, `"INPUT_IND"` <-> `1008..1011`.

2. **Reserva de RAM en `registrarSimbolo()` (lineas 405-417):**
   - **Antes:**
     ```cpp
     simbolo.direccionRAM = estado.siguienteDireccionRAM++;
     ```
   - **Despues:**
     ```cpp
     const int celdasAReservar =
         (simbolo.dimensionada && simbolo.totalElementos > 0)
             ? simbolo.totalElementos
             : 1;
     simbolo.direccionRAM = estado.siguienteDireccionRAM;
     simbolo.base = simbolo.direccionRAM;
     estado.siguienteDireccionRAM += celdasAReservar;
     ```

3. **Inicio de asignacion y declaraciones (`iniciarAsignacion` lineas 564-572, `iniciarDeclaracion` lineas 633-637):**
   - En `iniciarAsignacion`: activa `enLadoIzquierdoAsignacion = true` y reinicia `destinoAsignacionEsArreglo = false` y `direccionTemporalDestinoArreglo = OPERANDO_NULO`.
   - En `iniciarDeclaracion`: limpia tambien `estado.declaracionesPendientes.clear()`.

4. **`crearNodo()` (lineas 673-678) y `calcularMultiplicadores()` (lineas 751-791):**
   - **Antes:** `crearNodo` metia `-1` en `POper`, y `calcularMultiplicadores` lanzaba error si `declaracionesPendientes` estaba vacia y separaba `if (dimensionTotal == 1)` del `while`.
   - **Despues:** `crearNodo` usa `OP_NUM_PAREN_ABRE` (`119`), `calcularMultiplicadores` retorna limpio si esta vacia, hace `pop` seguro de `OP_NUM_PAREN_ABRE` y usa un solo `while` para 1D, 2D, 3D o N-D.

5. **`apilarIdentificador()` (lineas 904-913):**
   - **Despues:** agrega `estado.enLadoIzquierdoAsignacion = false;` al inicio para que una asignacion escalar con lectura de arreglo (`x = v[0];`) trate `v[0]` como lectura y no como escritura.

6. **`almacenarId()` (lineas 1130-1155):**
   - **Antes:** siempre hacia `PilaO.push(simbolo.direccionRAM)` y `PTipos.push(...)`, duplicando el `id` en `FACT` (donde `ACC_FACT_ID` ya lo habia apilado).
   - **Despues:** lee `esEscritura = estado.enLadoIzquierdoAsignacion`, lo apaga de inmediato (para soportar anidados como `v[a[0]] = 5;`), lo guarda en `pilaEsEscrituraArreglo`, y solo apila en `PilaO`/`PTipos` si `esEscritura == true`.

7. **`verificarDimension()` (lineas 1202-1226):**
   - **Antes:** validaba `if (indice < 1 || indice > n->size)` (base 1, que pisaba la siguiente variable) y no generaba cuadruplo para indices variables (`v[i]`).
   - **Despues:** valida base `0` (`indice < 0 || indice >= n->size`) si es literal conocido y siempre emite `(VER, indiceRaw, "0", std::to_string(n->size))` para validarlo en tiempo de ejecucion en la VM.

8. **`finalizarAccesoDimensionado()` (lineas 1328-1369):**
   - **Antes:** calculaba `t = aux1 + base` y metia `t` directo a `PilaO` como si fuera un valor.
   - **Despues:** calcula `tDir = aux1Raw + base` y revisa `esEscritura` (sacado de `pilaEsEscrituraArreglo`):
     - Si es **escritura** (`v[i] = ...`): guarda `tDir` en `estado.direccionTemporalDestinoArreglo` y marca `destinoAsignacionEsArreglo = true`.
     - Si es **lectura** (`FACT`): emite `(CARGAR_IND, tDir, "_", tVal)`, libera `tDir` a AVAIL y apila `tVal` (valor ya leido) en `PilaO`.

9. **`finalizarAsignacion()` (lineas 1071-1124):**
   - **Antes:** siempre llamaba `GeneracionCodigo::generarAsignacion(...)` (emitiendo `=`).
   - **Despues:** si `destinoAsignacionEsArreglo == true`, emite `(GUARDAR_IND, exprRaw, "_", dirRaw)` y libera ambos temporales; si el destino es un arreglo sin `[...]`, lanza error semantico.

10. **`Interprete::ejecutarCuadruplos()` (lineas 2405-2416) y `reiniciarEstado()` (lineas 2480-2518):**
    - `Interprete` ignora/salta limpiamente `1008..1011` para no tratarlos como operaciones binarias.
    - `reiniciarEstado` limpia `declaracionesPendientes`, banderas de arreglo y `pilaEsEscrituraArreglo`.

---

### D. `src/BytecodeVM.h`, `src/BytecodeVM.cpp` y `src/SemanticWindow.cpp`

1. **`src/BytecodeVM.h` (lineas 39-57):**
   - Se agregaron `OP_VER = 1008`, `OP_CARGAR_IND = 1009`, `OP_GUARDAR_IND = 1010`, `OP_INPUT_IND = 1011` y `int totalElementos = 1;` en `SimboloVM`.

2. **`src/SemanticWindow.cpp` (lineas 126-132):**
   - En `construirProgramaBytecode()`, copia `s.totalElementos = (sim.dimensionada && sim.totalElementos > 0) ? sim.totalElementos : 1;`.

3. **`src/BytecodeVM.cpp`:**
   - **`aTexto()` y `desdeTexto()` (lineas 254-265 y 318-323):**
     - **Antes:** `[SIMBOLOS]` solo escribia/leia 5 columnas (`dir|nombre|tipo|esConst|valIni`).
     - **Despues:** agrega `|totalElementos` como 6ta columna opcional cuando `totalElementos > 1` (compatible con `.liac` anteriores de 5 columnas).
   - **Carga en `vram` (lineas 387-400):**
     - **Antes:** solo inicializaba `vram[s.direccionRAM]`.
     - **Despues:** reserva todas las celdas `vram[s.direccionRAM + 0 .. totalElementos - 1]`.
   - **Ejecucion en `VirtualMachine::ejecutar()` (lineas 515-575):**
     - **Despues:** se agregaron los casos `OP_VER` (valida `limInf <= idx < limSup`), `OP_CARGAR_IND` (`vram[res] = vram[vram[op1]]`), `OP_GUARDAR_IND` (`vram[vram[res]] = vram[op1]`) y `OP_INPUT_IND`.

---

## 4. Pruebas verificadas

- `cmake --build build`: compilacion limpia para `AnalizadorLexicoLIA.exe` y `lia_vm.exe`.
- Regresion de ejemplos existentes: `01_basico_semantico.lia`, `06_constantes.lia`, `11_condicionales.lia` (`18, 0`), `12_prueba_ciclos.lia` (`41`), `13_demo_completa.lia` (entrada `4`).
- Prueba 1D + 2D (`def v[5], x, i : int; def m[2][3] : int;`, con `v[i + 2]` y `m[1, 2]`): salida `50, 25, 57, 57` en `lia_vm.exe`.
- Prueba 3D del pizarron (`def cubo[5][3][3] : int; cubo[3, 2, 1] = cubo[3, 2, 2] + cubo[2, 1, 0];`): salida `75` en `lia_vm.exe` (`56` instrucciones).
- Prueba de indice fuera de rango en tiempo de ejecucion (`i = 3; v[i] = 99;` sobre `v[3]`): detenido por `OP_VER` (`rango valido: 0..2`).
