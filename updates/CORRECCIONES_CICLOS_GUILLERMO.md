# Correcciones al Commit de Ciclos (`while`, `do-while`, `loop` y `break`)

**Proyecto:** Compilador LIA (Lenguajes y Autómatas II)  
**Archivos involucrados:** `src/Parser.h`, `src/Parser.cpp`, `src/SemanticParser.h`, `src/SemanticParser.cpp`, `src/BytecodeVM.h`, `src/BytecodeVM.cpp`

---

## 1. Contexto

En el último commit de Guillermo se agregaron los estatutos de control repetitivo (`while`, `do-while`, `loop`) y la instrucción de ruptura (`break`). Al probarlos combinados y anidados (como en `ejemplos/12_prueba_ciclos.lia`), surgieron tres fallos en el manejo de saltos, llaves de cierre y códigos numéricos.

---

## 2. Detalle de las Correcciones Realizadas

### Corrección 1: Guardar el inicio de la condición del `while` en `PSaltos`
- **Archivo:** `src/Parser.cpp` (`ejecutarAccionDeProduccion`, `case 24`)
- **Qué pasaba antes:**
  Al seleccionar la producción `24` (`EST_WHILE -> while ( EXPR ) { ESTATUTOS }`), únicamente se activaba `condicionWhilePendiente = true;`, pero nunca se guardaba en `PSaltos` el número de cuádruplo donde empieza a evaluarse `EXPR`.
  Al llegar a `{`, `iniciarWhile()` metía el `gotofalso` en `PSaltos`, y al cerrar `}` `finalizarWhile()` intentaba sacar dos elementos de `PSaltos` (el `gotofalso` y el retorno), provocando los errores:
  - `[SALTOS] Falta el inicio de condicion del WHILE`
  - `[SALTOS] Falta el gotofalso del WHILE`
- **Cómo se corrigió:**
  En `case 24` se agregó:
  ```cpp
  estadoSemantico.PSaltos.push(estadoSemantico.CONT);
  condicionWhilePendiente = true;
  ```
  De este modo, `PSaltos` conserva debajo la dirección de retorno para el `goto` del final del ciclo, y encima el índice del `gotofalso` pendiente de rellenar.

---

### Corrección 2: Pila `bloquesAbiertos` para evitar colisión de llaves `}`
- **Archivos:** `src/Parser.h` (`enum class TipoBloque`, `bloquesAbiertos`) y `src/Parser.cpp` (`ejecutarAccionDeMatch`)
- **Qué pasaba antes:**
  `if`, `while` y `loop` comparten el mismo token de cierre (`LLAVE_CIERRA` = `}`), y cada uno revisaba por separado su propia bandera (`elseIfPendiente`, `whilePendiente`, `loopPendiente`).
  Cuando había un `if` dentro de un `loop` o un `while` (por ejemplo `loop { ... if ( acum > 40 ) then { break ; } }`), al llegar a la primera `}` (la del `if`), también se cumplía `loopPendiente && terminalEsperado == LLAVE_CIERRA`, por lo que `finalizarLoop()` se ejecutaba antes de tiempo y cerraba el ciclo equivocado.
- **Cómo se corrigió:**
  Se agregó la pila `std::vector<TipoBloque> bloquesAbiertos;` con 4 tipos de bloque:
  - `BLOQUE_CLASS` (al abrir `{` de la clase principal)
  - `BLOQUE_IF` (al hacer *match* con `then`)
  - `BLOQUE_WHILE` (al hacer *match* con `{` del `while`)
  - `BLOQUE_LOOP` (al activar `case 26` del `loop`)

  Cada vez que el `Parser` hace *match* con `}`, consulta `bloquesAbiertos.back()`, lo desapila con `pop_back()` y ejecuta únicamente el cierre correspondiente a ese bloque (`finalizarIf()`, `finalizarWhile()`, o `finalizarLoop()`), junto con `completarBreak()` cuando se trata de un ciclo. Además, `Parser::reset()` limpia `bloquesAbiertos`, `saltosWhile`, `saltosDoWhile`, `saltosLoop` y `loopPendiente`.

---

### Corrección 3: Códigos numéricos y ejecución de `gotobreak` y `gotoverdadero`
- **Archivos:** `src/SemanticParser.h`, `src/SemanticParser.cpp`, `src/BytecodeVM.h`, `src/BytecodeVM.cpp`
- **Qué pasaba antes:**
  `break` emite cuádruplos con operador `"gotobreak"` y `do-while` emite `"gotoverdadero"`, pero `operadorACodigo()`, `codigoAOperador()` y el intérprete `ejecutarCuadruplos()` no tenían registrados esos dos operadores en sus tablas numéricas.
- **Cómo se corrigió:**
  1. Se asignaron los códigos numéricos fijos:
     - `OP_NUM_GOTOBREAK = 1006`
     - `OP_NUM_GOTOVERDAD = 1007`
  2. Se añadieron ambos casos en `operadorACodigo()` y `codigoAOperador()`.
  3. Se implementó su ejecución tanto en `Semantica::Interprete::ejecutarCuadruplos()` como en `Bytecode::VirtualMachine::ejecutar()`:
     - `gotobreak` (`1006`): salto incondicional al destino rellenado al salir del ciclo (`pc = destino`).
     - `gotoverdadero` (`1007`): si la condición evaluada es `"true"` o `"1"`, salta al inicio del cuerpo del `do-while`; en caso contrario avanza a `pc + 1`.

---

## 3. Resultado de Verificación

Con estas tres correcciones aplicadas, el archivo de prueba `ejemplos/12_prueba_ciclos.lia` (que combina `while`, `do-while`, `loop` y `if` + `break` en un mismo programa) compila con sintaxis y semántica correctas, produce en la tabla de símbolos `acum = 41` e `i = 5`, y se ejecuta en `lia_vm.exe` imprimiendo `41` tras `43` instrucciones.
