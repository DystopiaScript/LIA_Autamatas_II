# Resumen de Cambios: Bytecode `.liac`, Máquina Virtual en Memoria y Mejoras de Interfaz

**Fecha:** 28 de noviembre de 2026  
**Rama Git:** `SemanticParser`  
**Proyecto:** Compilador LIA (Lenguajes y Autómatas II)

---

## 1. Alcance Actual del Lenguaje LIA

En esta etapa se dejó únicamente el conjunto de estatutos requeridos para la entrega, retirando las pruebas experimentales de `switch-case` y `for`:

- **Declaraciones:** `def` (`int`, `float`/`real`, `char`, `bool`, `string`) y `const`.
- **Asignación y expresiones:** `=`, aritméticos (`+`, `-`, `*`, `/`, `%`, `-` unario), relacionales (`<`, `<=`, `>`, `>=`, `==`, `!=`) y lógicos (`&&`, `||`, `!`) con paréntesis.
- **Control de flujo:** `if - then`, `if - then - else`, `while`, `do - dowhile`, `loop` y `break`.
- **Entrada / Salida:** `input (...)` y `output (...)`.

### Corrección conservada en `Parser.cpp`
Al retirar `switch-case` y `for` de [`src/Lexer.cpp`](file:///c:/Users/jashe/Desktop/Lia_Automata_II/src/Lexer.cpp), [`src/Parser.h`](file:///c:/Users/jashe/Desktop/Lia_Automata_II/src/Parser.h), [`src/Parser.cpp`](file:///c:/Users/jashe/Desktop/Lia_Automata_II/src/Parser.cpp), [`src/SemanticParser.h`](file:///c:/Users/jashe/Desktop/Lia_Automata_II/src/SemanticParser.h) y [`src/SemanticParser.cpp`](file:///c:/Users/jashe/Desktop/Lia_Automata_II/src/SemanticParser.cpp) (manteniendo la matriz predictiva de $29 \times 45$ y 68 producciones), se conservaron dos correcciones clave en [`src/Parser.cpp`](file:///c:/Users/jashe/Desktop/Lia_Automata_II/src/Parser.cpp):
- En `case 24` (`EST_WHILE`), guardar `estadoSemantico.CONT` en `PSaltos` antes de evaluar la condición.
- El registro de bloques abiertos (`bloquesAbiertos`: `BLOQUE_CLASS`, `BLOQUE_IF`, `BLOQUE_WHILE`, `BLOQUE_LOOP`) para que la llave de cierre `}` de un `if` interno no cierre por error un `while` o `loop` que lo contiene.

---

## 2. Compilación a Bytecode (`.liac`) y Máquina Virtual en Memoria

Se implementó una arquitectura estilo **`javac` + `java`** que separa la fase de compilación de la ejecución en memoria sin volver a usar el Lexer ni el Parser.

### 2.1 Formato `.liac` y Motor `VirtualMachine`
Archivos creados: [`src/BytecodeVM.h`](file:///c:/Users/jashe/Desktop/Lia_Automata_II/src/BytecodeVM.h) y [`src/BytecodeVM.cpp`](file:///c:/Users/jashe/Desktop/Lia_Automata_II/src/BytecodeVM.cpp).

El archivo `.liac` serializa tres secciones puramente numéricas:
1. **`[SIMBOLOS]`**: `direccionRAM | nombre | tipo | esConstante | valorInicial`
2. **`[LITERALES]`**: `codigo (3001..) | valor`
3. **`[CUADRUPLOS]`**: `pc | coperNum | op1Num | op2Num | resNum`

La clase `Bytecode::VirtualMachine::ejecutar(...)`:
- Reserva una tabla **`VRAM`** en memoria indexada por código numérico:
  - `0 .. 1999`: variables declaradas.
  - `2001 .. 2999`: temporales (`$T1`, `$T2`, ...).
  - `3001 ..`: constantes y literales.
- Ejecuta el ciclo *Fetch-Decode-Execute* con un contador de programa `PC = 1`.
- Resuelve operaciones aritméticas, relacionales, lógicas, asignaciones, saltos (`OP_GOTO`, `OP_GOTOFALSO`, `OP_GOTOVERDAD`, `OP_GOTOBREAK`) y entrada/salida (`OP_INPUT`, `OP_OUTPUT`) mediante *callbacks* (`onOutput` y `onInput`).
- Incluye detección de errores en tiempo de ejecución (división/módulo entre cero, variable no inicializada) y límite de pasos (`maxPasos = 100000`) para evitar bloqueos por ciclos infinitos.

### 2.2 Ejecutable independiente de consola (`lia_vm.exe`)
Archivo creado: [`vm/main_vm.cpp`](file:///c:/Users/jashe/Desktop/Lia_Automata_II/vm/main_vm.cpp), registrado en [`CMakeLists.txt`](file:///c:/Users/jashe/Desktop/Lia_Automata_II/CMakeLists.txt) como segundo target (`lia_vm`).

Permite ejecutar cualquier archivo `.liac` directamente desde terminal:
```powershell
.\build\lia_vm.exe programa.liac
```
Conectando `OP_OUTPUT` a `std::cout` y `OP_INPUT` a `std::getline(std::cin, ...)`.

---

## 3. Reciclaje Real de Temporales (`AVAILS`)

En [`src/SemanticParser.cpp`](file:///c:/Users/jashe/Desktop/Lia_Automata_II/src/SemanticParser.cpp) se corrigió el manejo de la pila `temporalesDisponibles`:
- Se eliminó la precarga artificial de 20 temporales (`t1..t20`) en `reiniciarEstado()`.
- Se corrigió el contador inicial `estado.siguienteTemporal = 1` (antes estaba en `21`, lo que hacía que los temporales generados aparecieran como `t21`, `t22`, `t23`).
- Se evitó insertar duplicados en `liberarTemporalAvail()`, de modo que los temporales se crean bajo demanda (`t1`, `t2`, ...) y se regresan a `AVAILS` al consumirse para reutilizarse en operaciones posteriores.

---

## 4. Mejoras en la Ventana de Análisis Semántico (`SemanticWindow`)

Archivos modificados: [`src/SemanticWindow.h`](file:///c:/Users/jashe/Desktop/Lia_Automata_II/src/SemanticWindow.h) y [`src/SemanticWindow.cpp`](file:///c:/Users/jashe/Desktop/Lia_Automata_II/src/SemanticWindow.cpp).

1. **Botones acordes a `MainWindow` y Consola Integrada:**
   - Se agregaron los botones **`Generar .liac`**, **`Ejecutar`** (destacado en `#4CAF50` igual que `Analizar`) y **`Maximizar`** / **`Restaurar`**.
   - Al presionar **`Ejecutar`**, se abre una **consola oscura integrada** dentro de la interfaz con una barra de entrada directa (`> _`) que espera `Enter` o clic en **Enviar** mediante un `QEventLoop` cuando se ejecuta `input(...)` (sin ventanas emergentes), mostrando las salidas de `output(...)` y el estado final de las variables en `VRAM`.

2. **Corrección de referencia colgante (`m_resultado`):**
   - `SemanticWindow` almacenaba `const SemanticAnalysisResult& m_resultado`, lo cual apuntaba a una variable local destruida al terminar `MainWindow::onAnalizar()`. Se cambió a copia por valor (`SemanticAnalysisResult m_resultado`) para que exportar y ejecutar funcionen correctamente.

3. **Tabla limpia para `Historial de Pilas`:**
   - Se unificó la vista de pilas en un `QTableWidget` de 6 columnas (`Paso`, `PilaO (Operandos)`, `PTipos (Tipos)`, `POper (Operadores)`, `PSaltos (Saltos)`, `AVAILS (Temporales)`) con el mismo formato que el resto de las pestañas.
   - Cada celda muestra **un solo movimiento por paso** (dejando vacía la celda si esa pila no cambió en ese paso, evitando repetir toda la pila fila tras fila).
   - Al activar **"Mostrar códigos numéricos internos"**, muestra exclusivamente los enteros internos (`0`, `105`, `301`, `2001`, `3001`) sin texto ni caracteres adicionales.

4. **Misma estética visual que `MainWindow`:**
   - Se retiró la hoja de estilos fija en tonos claros de `SemanticWindow`, heredando automáticamente la paleta nativa del sistema (modo oscuro/claro) igual que `MainWindow`.

---

## 5. Archivo de Prueba Integral

Se agregó [`ejemplos/13_demo_completa.lia`](file:///c:/Users/jashe/Desktop/Lia_Automata_II/ejemplos/13_demo_completa.lia), que reúne en un solo programa:
- Declaraciones `def` (`int`, `float`, `char`, `bool`, `string`) y `const` (`LIMITE`, `PI`).
- `input(n)` y múltiples `output(...)`.
- `if - then - else`, `while` (sumatoria `1..5`), `do - dowhile` (factorial) y `loop` con `break`.
- Expresiones aritméticas, relacionales y lógicas.
