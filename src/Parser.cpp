#include "Parser.h"

#include <stdexcept>
#include <iostream>

// ============================================================================
// INTEGRACION SINTACTICO-SEMANTICA
//
// Parser.cpp conserva el driver predictivo original. La integracion no
// reemplaza la matriz ni la pila sintactica: agrega acciones en dos puntos:
//
// 1. Al aplicar una produccion, por ejemplo EXPR5' -> + EXPR5.
// 2. Al hacer match de un terminal, por ejemplo id, int o ';'.
//
// Esta separacion es importante porque algunas acciones dependen de la
// produccion elegida y otras necesitan el lexema del token actual.
// ============================================================================

/**
 * @file Parser.cpp
 * @brief Implementación del Analizador Sintáctico Predictivo de LIA
 *
 * DATOS:
 *  - MATRIZ_PREDICTIVA  29x45
 *  - PRODUCCIONES       68x10 (longitud + hasta 9 símbolos)
 *  - RESERVADA_A_CODIGO (17 palabras reservadas de la gramática)
 *
 * El driver (función Analiza) implementa fielmente el algoritmo de manejo
 * de la matriz predictiva visto en clase (los 4 casos terminal/no terminal).
 */

// ======================================================================================
// MATRIZ PREDICTIVA M[X, a]   (29 no terminales x 45 terminales)
// Valor = número de producción (1-66) | -1 = error sintáctico
// ======================================================================================
// Columnas:
//        0   id          9  float       18  loop        27  ;        36  <=    45  ]
//        1   cteentera   10 char        19  break       28  ,        37  >     46  $
//        2   ctereal     11 bool        20  input       29  =        38  >=
//        3   ctenotacion 12 string      21  output      30  !        39  +
//        4   ctecaracter 13 if          22  (           31  ||       40  -
//        5   ctestring   14 else        23  )           32  &&       41  *
//        6   class       15 while       24  {           33  ==       42  /
//        7   def         16 do          25  }           34  !=       43  %
//        8   int         17 dowhile     26  :           35  <        44  [
// =======================================================================================
const int Parser::MATRIZ_PREDICTIVA[NUM_NO_TERMINALES][NUM_TERMINALES] = {
//                id  cte ctr ctn ctc cts cls def int flt chr bol str  if els whl  do dwh lop brk inp out   (   )   {   }   :   ;   ,   =   !  ||  &&  ==  !=   <  <=   >  >=   +   -   *   /   %   [   ]   $
/* 1 PROGRAM  */ { -1, -1, -1, -1, -1, -1,  1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
/* 2 DECLARA  */ {  3, -1, -1, -1, -1, -1, -1,  2, -1, -1, -1, -1, -1,  3, -1,  3,  3, -1,  3,  3,  3,  3, -1, -1, -1,  3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
/* 3 LID      */ { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  5, -1,  4, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
/* 4 TIPO     */ { -1, -1, -1, -1, -1, -1, -1, -1,  6,  7,  8,  9, 10, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
/* 5 ESTATUTOS*/ { 11, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 12, 19, 13, 14, 19, 17, 18, 16, 15, -1, -1, -1, 19, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
/* 6 EST_ASIG */ { 20, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
/* 7 EST_IF   */ { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 21, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
/* 8 SINO     */ { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 22, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 23, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
/* 9 EST_WHILE*/ { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 24, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
/*10 EST_DO   */ { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 25, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
/*11 EST_LOOP */ { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 26, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
/*12 EST_BREAK*/ { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 27, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
/*13 EST_WRITE*/ { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 28, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
/*14 LEXPR    */ { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 30, -1, -1, -1, -1, 29, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 30, -1},
/*15 EST_READ */ { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 31, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
/*16 LIDR     */ { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 33, -1, -1, -1, -1, 32, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 33, -1},
/*17 EXPR     */ { 34, 34, 34, 34, 34, 34, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 34, -1, -1, -1, -1, -1, 73, -1, 34, -1, -1, -1, -1, -1, -1, -1, -1, -1, 34, -1, -1, -1, -1, 34, -1},
/*18 EXPR'    */ { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 36, -1, -1, -1, 36, 36, -1, -1, 35, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 36, 36, -1},
/*19 EXPR2    */ { 37, 37, 37, 37, 37, 37, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 37, -1, -1, -1, -1, -1, -1, -1, 37, -1, -1, -1, -1, -1, -1, -1, -1, -1, 37, -1, -1, -1, -1, -1, -1},
/*20 EXPR2'   */ { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 39, -1, -1, -1, 39, 39, -1, -1, 39, 38, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 39, 39, -1},
/*21 EXPR3    */ { 41, 41, 41, 41, 41, 41, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 41, -1, -1, -1, -1, -1, -1, -1, 40, -1, -1, -1, -1, -1, -1, -1, -1, -1, 68, -1, -1, -1, -1, -1, -1},
/*22 EXPR4    */ { 42, 42, 42, 42, 42, 42, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 42, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
/*23 EXPR4'   */ { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 44, -1, -1, -1, 44, 44, -1, -1, 44, 44, 43, 43, 43, 43, 43, 43, -1, -1, -1, -1, -1, 44, 44, -1},
/*24 OPREL    */ { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 45, 46, 47, 48, 49, 50, -1, -1, -1, -1, -1, -1, -1, -1},
/*25 EXPR5    */ { 51, 51, 51, 51, 51, 51, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 51, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
/*26 EXPR5'   */ { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 54, -1, -1, -1, 54, 54, -1, -1, 54, 54, 54, 54, 54, 54, 54, 54, 52, 53, -1, -1, -1, 54, 54, -1},
/*27 TERM     */ { 55, 55, 55, 55, 55, 55, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 55, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
/*28 TERM'    */ { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 59, -1, -1, -1, 59, 59, -1, -1, 59, 59, 59, 59, 59, 59, 59, 59, 59, 59, 56, 57, 58, 59, 59, -1},
/*29 FACT     */ { 60, 61, 62, 63, 64, 65, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 66, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
/*30 DIM      */ { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 70, -1, 70, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 69, -1, -1},
/*31 DIM2     */ { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 72, -1, -1, -1, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 71, 72, -1},
/*32 LDIM2    */ { -1, -1, -1, -1, -1, -1,  1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 73, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 74, -1}
};

// ============================================================================
// MATRIZ DE PRODUCCIONES   (68 producciones x [longitud + 9 símbolos])
// Columna 0 = longitud del lado derecho (0 = épsilon)
// Columnas 1..9 = códigos de los símbolos EN ORDEN DE LECTURA
// El driver los inserta a la pila EN ORDEN INVERSO (del último al primero)
// ============================================================================
const int Parser::PRODUCCIONES[NUM_PRODUCCIONES][MAX_LADO_DERECHO + 1] = {
/* 1 PROGRAM -> class ( id ) { DECLARA ESTATUTOS } */
    {8, 200,119,101,120,129,  2,  5,130,  0,  0,  0,  0,  0},
/* 2 DECLARA -> def [INI] id [ID] DIM LID : TIPO [TIPO] ; DECLARA */
    {11, 201, ACC_DEF_INICIAR, 101, ACC_DEF_ID, 30, 3, 131, 4, ACC_DEF_TIPO, 123, 2, 0, 0},
/* 3 DECLARA -> epsilon */
    {0,  -1,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/* 4 LID -> , id [ID] LID */
    {4, 124, 101, ACC_DEF_ID, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/* 5 LID -> epsilon */
    {0,  -1,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/* 6 TIPO -> int */
    {1, 202,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/* 7 TIPO -> float */
    {1, 203,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/* 8 TIPO -> char */
    {1, 204,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/* 9 TIPO -> bool */
    {1, 205,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*10 TIPO -> string */
    {1, 206,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*11 ESTATUTOS -> EST_ASIG ESTATUTOS */
    {2,   6,  5,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*12 ESTATUTOS -> EST_IF ESTATUTOS */
    {2,   7,  5,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*13 ESTATUTOS -> EST_WHILE ESTATUTOS */
    {2,   9,  5,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*14 ESTATUTOS -> EST_DO ESTATUTOS */
    {2,  10,  5,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*15 ESTATUTOS -> EST_READ ESTATUTOS */
    {2,  15,  5,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*16 ESTATUTOS -> EST_WRITE ESTATUTOS */
    {2,  13,  5,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*17 ESTATUTOS -> EST_LOOP ESTATUTOS */
    {2,  11,  5,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*18 ESTATUTOS -> EST_BREAK ESTATUTOS */
    {2,  12,  5,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*19 ESTATUTOS -> epsilon */
    {0,  -1,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*20 EST_ASIG -> id [INI] DIM2 = EXPR ; [FIN] */
    {7, 101, ACC_ASIG_INI, 31,109, 17, 123, ACC_ASIG_FIN, 0, 0, 0, 0, 0, 0},
/*21 EST_IF -> if ( EXPR ) then [COND] { ESTATUTOS SINO } [FIN] */
    {11, 207, 119, 17, 120, 217, ACC_IF_COND, 129, 5, 8, 130, ACC_IF_FIN, 0, 0},
/*22 SINO -> else [ELSE] ESTATUTOS */
    {3, 208, ACC_IF_ELSE, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*23 SINO -> epsilon */
    {0,  -1,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*24 EST_WHILE -> [INI] while ( EXPR ) [COND] { ESTATUTOS } [FIN] */
    {10, ACC_WHILE_INI, 209, 119, 17, 120, ACC_WHILE_COND, 129, 5, 130, ACC_WHILE_FIN, 0, 0, 0},
/*25 EST_DO -> [INI] do ESTATUTOS dowhile ( EXPR ) ; [FIN] */
    {9, ACC_DO_INI, 210, 5, 211, 119, 17, 120, 123, ACC_DO_FIN, 0, 0, 0, 0},
/*26 EST_LOOP -> [INI] loop { ESTATUTOS } [FIN] */
    {6, ACC_LOOP_INI, 212, 129, 5, 130, ACC_LOOP_FIN, 0, 0, 0, 0, 0, 0, 0},
/*27 EST_BREAK -> break [BREAK] ; */
    {3, 213, ACC_BREAK, 123, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*28 EST_WRITE -> output ( EXPR [OUT] LEXPR ) ; */
    {7, 215, 119, 17, ACC_OUTPUT_EXPR, 14, 120, 123, 0, 0, 0, 0, 0, 0},
/*29 LEXPR -> , EXPR [OUT] LEXPR */
    {4, 124, 17, ACC_OUTPUT_EXPR, 14, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*30 LEXPR -> epsilon */
    {0,  -1,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*31 EST_READ -> input ( id [IN] LIDR ) ; */
    {7, 214, 119, 101, ACC_INPUT_ID, 16, 120, 123, 0, 0, 0, 0, 0, 0},
/*32 LIDR -> , id [IN] LIDR */
    {4, 124, 101, ACC_INPUT_ID, 16, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*33 LIDR -> epsilon */
    {0,  -1,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*34 EXPR -> EXPR2 EXPR' */
    {2,  19, 18,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*35 EXPR' -> || [OP_BIN] EXPR */
    {3, 118, ACC_OP_BIN, 17, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*36 EXPR' -> [RED_OR] (epsilon) */
    {1, ACC_RED_OR, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*37 EXPR2 -> EXPR3 EXPR2' */
    {2,  21, 20,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*38 EXPR2' -> && [OP_BIN] EXPR2 */
    {3, 117, ACC_OP_BIN, 19, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*39 EXPR2' -> [RED_AND] (epsilon) */
    {1, ACC_RED_AND, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*40 EXPR3 -> ! [OP_NOT] EXPR4 */
    {3, 116, ACC_OP_NOT, 22, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*41 EXPR3 -> EXPR4 */
    {1,  22,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*42 EXPR4 -> EXPR5 EXPR4' */
    {2,  25, 23,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*43 EXPR4' -> OPREL [OP_BIN] EXPR5 */
    {3,  24, ACC_OP_BIN, 25, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*44 EXPR4' -> [RED_REL] (epsilon) */
    {1, ACC_RED_REL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*45 OPREL -> == */
    {1, 110,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*46 OPREL -> != */
    {1, 115,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*47 OPREL -> < */
    {1, 111,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*48 OPREL -> <= */
    {1, 112,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*49 OPREL -> > */
    {1, 113,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*50 OPREL -> >= */
    {1, 114,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*51 EXPR5 -> TERM EXPR5' */
    {2,  27, 26,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*52 EXPR5' -> + [OP_BIN] EXPR5 */
    {3, 105, ACC_OP_BIN, 25, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*53 EXPR5' -> - [OP_BIN] EXPR5 */
    {3, 106, ACC_OP_BIN, 25, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*54 EXPR5' -> [RED_SUMA] (epsilon) */
    {1, ACC_RED_SUMA, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*55 TERM -> FACT TERM' */
    {2,  29, 28,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*56 TERM' -> * [OP_BIN] TERM */
    {3, 107, ACC_OP_BIN, 27, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*57 TERM' -> / [OP_BIN] TERM */
    {3, 108, ACC_OP_BIN, 27, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*58 TERM' -> % [OP_BIN] TERM */
    {3, 128, ACC_OP_BIN, 27, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*59 TERM' -> [RED_MULT] (epsilon) */
    {1, ACC_RED_MULT, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*60 FACT -> id [FACT_ID] DIM2 */
    {3, 101, ACC_FACT_ID, 31, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*61 FACT -> cteentera [FACT_ENT] */
    {2, 102, ACC_FACT_ENT, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*62 FACT -> ctereal [FACT_REAL] */
    {2, 103, ACC_FACT_REAL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*63 FACT -> ctenotacion [FACT_REAL] */
    {2, 104, ACC_FACT_REAL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*64 FACT -> ctecaracter [FACT_CHAR] */
    {2, 125, ACC_FACT_CHAR, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*65 FACT -> ctestring [FACT_STR] */
    {2, 126, ACC_FACT_STR, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*66 FACT -> ( [PAREN_ABRE] EXPR ) [PAREN_CIERRA] */
    {5, 119, ACC_PAREN_ABRE, 17, 120, ACC_PAREN_CIERRA, 0, 0, 0, 0, 0, 0, 0, 0},
/*67 DECLARA -> const id [ID] DIM : TIPO [TIPO] = FACT [FIN] ; DECLARA */
    {12, 216, 101, ACC_CONST_ID, 30, 131, 4, ACC_CONST_TIPO, 109, 29, ACC_CONST_FIN, 123, 2, 0},
/*68 EXPR3 -> - [OP_NEG] EXPR4 */
    {3, 106, ACC_OP_NEG, 22, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
/*69 DIM -> [ cteentera ] DIM*/
    {8, 121, ACC_DIM_NODO, 102, ACC_DIM_INT, 122,  30,  0,  0,  0,  0,  0,  0, 0},
/*70 DIM -> ε */
    {1,  ACC_DIM_MULT,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*71 DIM2 -> [ EXPR LDIM2  ]*/
    {8,  ACC_DIM_ALID,  121,  ACC_DIM_INID,  17,  ACC_DIM_VDIM,  32,  122,  ACC_DIM_FDIM,  0,  0,  0,  0,  0},
/*72 DIM2 -> ε */
    {0,  -1,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
/*73 LDIM2 -> , EXPR LDIM2*/
    {5,  124, ACC_DIM_SDIM ,17,  ACC_DIM_VDIM,  32,  0,  0,  0,  0,  0,  0,  0,  0},
/*74 LDIM2 -> ε*/
    {0,  -1,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0}
};

// ============================================================================
// TABLA DE PALABRAS RESERVADAS DEL PARSER (lexema -> código serie 200)
// ============================================================================
const std::map<std::string, int> Parser::RESERVADA_A_CODIGO = {
    {"class",   PR_CLASS},
    {"def",     PR_DEF},
    {"int",     PR_INT},
    {"float",   PR_FLOAT},
    // `real` es un alias de `float`: ambos representan TipoDato::REAL y
    // reutilizan la misma columna y producción de la gramática.
    {"real",    PR_FLOAT},
    {"char",    PR_CHAR},
    {"bool",    PR_BOOL},
    {"string",  PR_STRING},
    {"if",      PR_IF},
    {"then",    PR_THEN},
    {"else",    PR_ELSE},
    {"while",   PR_WHILE},
    {"do",      PR_DO},
    {"dowhile", PR_DOWHILE},
    {"loop",    PR_LOOP},
    {"break",   PR_BREAK},
    {"input",   PR_INPUT},
    {"output",  PR_OUTPUT},
    // const no se confunde con un identificador porque el lexer la entrega
    // como palabra reservada y codigoDelToken la traduce a PR_CONST.
    {"const",   PR_CONST}
    // Nota: "endclass" es reservada del lexer pero NO forma parte de la
    // gramática (el programa cierra con '}'), por eso no aparece aquí.
};

// ========== CONSTRUCTOR Y DESTRUCTOR ==========

Parser::Parser()
    : lexer(nullptr),
      sintaxisCorrecta(false),
      semanticaCorrecta(true) {
    // Constructor por defecto
}

Parser::~Parser() {
    // Destructor (no hay recursos dinámicos que liberar)
}

// ========== FUNCIÓN PRINCIPAL DE ANÁLISIS (EL DRIVER) ==========

bool Parser::Analiza() {
    // Reiniciar estado
    reset();

    // Sin léxico conectado no se puede analizar (defensivo)
    if (lexer == nullptr) {
        return false;
    }

    // 1. INICIALIZAR LA PILA: $ en el fondo, PROGRAM en el tope
    pila.push(FIN_ENTRADA);
    pila.push(NT_PROGRAM);

    // Pedir el PRIMER token al léxico (modelo bajo demanda "Dame_un_token")
    tokenActual = lexer->Dame_un_token();
    if (!validarTokenLexico()) {
        return false;   // Error léxico detectado y reportado
    }

    // 2. BUCLE PRINCIPAL DEL DRIVER
    // Cada paso de la traza se registra ANTES de modificar la pila, para que
    // cada renglón muestre: pila actual | token actual | acción que se ejecuta
    // (mismo formato que la "Pila de Ejecución" vista en clase)
    // Las excepciones de la capa semantica se capturan al nivel del driver.
    // Asi un error de tipos no se confunde con un error de sintaxis.
    try {
    while (!pila.empty()) {
        int X = pila.top();             // símbolo del tope de la pila
        int a = codigoTokenActual();    // código del token actual (o $)

        if (X >= 400 && X < 500) {
            // ================= X ES ACCIÓN SEMÁNTICA =================
            // Se ejecuta directamente cuando le toca salir de la pila.
            registrarPaso("Accion semantica: " + nombreSimbolo(X));
            try {
                ejecutarAccionSemantica(X);
            } catch (const std::exception& error) {
                semanticaCorrecta = false;
                erroresSemanticos.push_back(error.what());
                registrarPaso("ERROR SEMANTICO: " + std::string(error.what()));
            }
            pila.pop();
            continue;
        }

        if (X >= 100) {
            // ================= X ES TERMINAL =================
            if (X == a && a == FIN_ENTRADA) {
                // CASO 1: tope == token == $  -> ACEPTAR
                registrarPaso("$ = $. La cadena de entrada es SINTACTICAMENTE CORRECTA");
                sintaxisCorrecta = true;
                pila.pop();
                break;

            } else if (X == a) {
                // CASO 2: MATCH -> guardar ultimoToken, sacar de la pila y pedir nuevo token
                registrarPaso(nombreSimbolo(X) + " = '" + lexemaActual() +
                              "'. Match: sacar de la pila y pedir nuevo token");
                ultimoToken = tokenActual;
                pila.pop();
                tokenActual = lexer->Dame_un_token();
                if (!validarTokenLexico()) {
                    return false;   // Error léxico detectado y reportado
                }

            } else {
                // CASO 3: el terminal esperado NO coincide con el token
                if (a == FIN_ENTRADA) {
                    // La entrada se agotó pero la pila esperaba más símbolos
                    registrarPaso("ERROR: fin de archivo, se esperaba '" +
                                  nombreSimbolo(X) + "'");
                    reportarError(ERROR_SIN_FIN_INESPERADO,
                                  nombreSimbolo(X), "$ (fin de archivo)");
                } else {
                    registrarPaso("ERROR: se esperaba '" + nombreSimbolo(X) +
                                  "' y se encontro '" + lexemaActual() + "'");
                    reportarError(ERROR_SIN_TERMINAL_NO_COINCIDE,
                                  nombreSimbolo(X), lexemaActual());
                }
                break;  // detener el análisis en el primer error
            }

        } else {
            // ================= X ES NO TERMINAL =================
            int col = columnaDe(a);
            int n = (col != -1) ? MATRIZ_PREDICTIVA[X - 1][col] : -1;
            // La tabla original se conserva con sus 45 columnas. La nueva
            // palabra reservada const se dirige explícitamente a la
            // producción 67 para no desplazar las columnas existentes ni
            // invalidar las producciones que ya estaban probadas.
            if (X == NT_DECLARA && a == PR_CONST) {
                n = 67;
            }
            // La gramática histórica tenía input/output intercambiados.
            // Estas dos rutas conservan la matriz original sin desplazar
            // columnas y seleccionan ahora los estatutos convencionales:
            // output(EXPR, ...) e input(id, ...).
            if (X == NT_EST_WRITE && a == PR_INPUT) {
                n = 31;
            }
            if (X == NT_EST_READ && a == PR_OUTPUT) {
                n = 28;
            }

            if (n != -1) {
                // Aplicar la producción n: sacar X e insertar su lado
                // derecho EN ORDEN INVERSO (símbolos y acciones en su posición exacta)
                int longitud = PRODUCCIONES[n - 1][0];

                if (longitud == 0) {
                    // Producción épsilon: solo se elimina X de la pila
                    registrarPaso("M[" + nombreSimbolo(X) + ", " + nombreSimbolo(a) +
                                  "] = " + std::to_string(n) +
                                  ". Deriva a epsilon: solo se elimina " + nombreSimbolo(X));
                    pila.pop();
                } else {
                    registrarPaso("M[" + nombreSimbolo(X) + ", " + nombreSimbolo(a) +
                                  "] = " + std::to_string(n) + ". Sacar " + nombreSimbolo(X) +
                                  " e insertar su derivacion (invertida)");
                    pila.pop();
                    for (int i = longitud; i >= 1; i--) {
                        pila.push(PRODUCCIONES[n - 1][i]);
                    }
                }

            } else {
                // Celda vacía (-1): el token no puede iniciar la construcción X
                registrarPaso("ERROR: M[" + nombreSimbolo(X) + ", " + nombreSimbolo(a) +
                              "] = -1. Token inesperado '" + lexemaActual() + "'");
                reportarError(ERROR_SIN_TOKEN_INESPERADO,
                              esperadosDe(X), lexemaActual());
                break;  // detener el análisis en el primer error
            }
        }
    }
    } catch (const std::exception& error) {
            // Un error semántico no debe convertirse artificialmente en un error
            // sintáctico. Se conserva la traza y se informa en su propia fase.
            semanticaCorrecta = false;
            erroresSemanticos.push_back(error.what());
            registrarPaso("ERROR SEMANTICO: " + std::string(error.what()));
    }
    // Nota: ya no se necesita el chequeo de "tokens sobrantes": si tras el
    // programa quedan tokens, el tope será $ y el token actual será otro,
    // cayendo de forma natural en el CASO 3 (error de terminal).

    // [SEMANTICA] Gancho 3 (Fin): evaluar cuadruplos para actualizar tabla de simbolos.
    if (sintaxisCorrecta && semanticaCorrecta) {
        try {
            Semantica::Interprete::ejecutarCuadruplos(estadoSemantico);
        } catch (const std::exception& error) {
            // La evaluacion de cuádruplos es una fase de resolución semántica
            // para reflejar los valores de la rama ejecutada.
        }
    }

    return sintaxisCorrecta;
}

// ========== FUNCIONES DE CONTROL ==========

void Parser::setLexer(Lexer* lex) {
    lexer = lex;
}

void Parser::reset() {
    sintaxisCorrecta = false;
    tokenActual = Token();
    ultimoToken = Token();
    errores.clear();
    traza.clear();
    Semantica::reiniciarEstado(estadoSemantico);
    erroresSemanticos.clear();
    semanticaCorrecta = true;
    idConstantePendiente.clear();
    tipoConstantePendiente = Semantica::TipoDato::ERROR_SEMANTICO;
    // Vaciar la pila (std::stack no tiene clear())
    while (!pila.empty()) {
        pila.pop();
    }
}

// ========== FUNCIONES DE ACCESO A RESULTADOS ==========

const std::vector<ErrorSintactico>& Parser::getErrores() const {
    return errores;
}

const std::vector<std::string>& Parser::getTraza() const {
    return traza;
}

bool Parser::esCorrecto() const {
    return sintaxisCorrecta;
}

bool Parser::semanticaEsCorrecta() const {
    return semanticaCorrecta;
}

const Semantica::EstadoSemantico& Parser::getEstadoSemantico() const {
    return estadoSemantico;
}

const std::vector<std::string>& Parser::getErroresSemanticos() const {
    return erroresSemanticos;
}

// ============================================================================
// ACCIONES SEMANTICAS INTEGRADAS EN LAS PRODUCCIONES LL(1)
//
// Cada accion (401..436) esta insertada directamente en PRODUCCIONES[] y se
// ejecuta en orden cuando sale de la pila sintactica en Analiza().
//
// Todas operan sobre `estadoSemantico` (SemanticParser.h), donde viven:
//  - tablaSimbolos          : variables y constantes declaradas (id -> tipo, VRAM)
//  - PilaO / PTipos         : pilas de operandos y sus tipos (para expresiones)
//  - POper                  : pila de operadores pendientes (precedencia + '(')
//  - PSaltos                : pila de saltos pendientes para backpatching (if/ciclos)
//  - temporalesDisponibles  : pila AVAIL para reutilizar temporales ($T1, $T2...)
//  - cuadruplos / CONT      : vector de cuadruplos generados y contador (inicia en 1)
// ============================================================================

void Parser::ejecutarAccionSemantica(int codigoAccion) {
    // Abre el namespace Semantica para llamar directo a Declaraciones, Expresiones, ControlFlujo, etc.
    using namespace Semantica;

    // Convierte el ultimo token de tipo leido (int, float/real, char, bool, string) a TipoDato.
    // Se reutiliza en ACC_DEF_TIPO y ACC_CONST_TIPO.
    auto tokenATipoDato = [this]() -> TipoDato {
        const int cod = codigoDelToken(ultimoToken);
        if (cod == PR_INT) return TipoDato::ENTERO;
        if (cod == PR_FLOAT) return TipoDato::REAL;
        if (cod == PR_CHAR) return TipoDato::CARACTER;
        if (cod == PR_BOOL) return TipoDato::BOOLEANO;
        if (cod == PR_STRING) return TipoDato::CADENA;
        return TipoDato::ERROR_SEMANTICO;
    };

    switch (codigoAccion) {
        // --- 1. Declaraciones (def / const): actualizan tablaSimbolos ---
        case ACC_DEF_INICIAR:
            Declaraciones::iniciarDeclaracion(estadoSemantico); // Limpia lista temporal de ids
            break;
        case ACC_DEF_ID:
            Declaraciones::acumularIdentificador(estadoSemantico, ultimoToken.lexema); // Guarda id leido
            break;
        case ACC_DEF_TIPO:
            Declaraciones::declararVariables(estadoSemantico, tokenATipoDato()); // Registra ids en tablaSimbolos
            break;
        case ACC_CONST_ID:
            idConstantePendiente = ultimoToken.lexema; // Guarda nombre de la constante
            break;
        case ACC_CONST_TIPO:
            tipoConstantePendiente = tokenATipoDato(); // Guarda tipo de la constante
            break;
        case ACC_CONST_FIN: {
            // FACT ya apilo el literal en PilaO y PTipos; lo extraemos para registrar la constante.
            std::string valorLiteral;
            if (!estadoSemantico.PilaO.empty()) {
                const int codLit = estadoSemantico.PilaO.top();
                estadoSemantico.PilaO.pop();
                auto it = estadoSemantico.tablaLiterales.find(codLit);
                valorLiteral = (it != estadoSemantico.tablaLiterales.end())
                    ? it->second
                    : std::to_string(codLit);
            }
            if (!estadoSemantico.PTipos.empty()) {
                estadoSemantico.PTipos.pop();
            }
            Declaraciones::declararConstante(
                estadoSemantico,
                idConstantePendiente,
                tipoConstantePendiente,
                valorLiteral
            );
            idConstantePendiente.clear();
            tipoConstantePendiente = TipoDato::ERROR_SEMANTICO;
            break;
        }
        case ACC_DIM_NODO:
            Declaraciones::crearNodo(estadoSemantico);
            break;
        case ACC_DIM_INT:
            Declaraciones::verificarEntero(estadoSemantico, ultimoToken.lexema);
            break;
        case ACC_DIM_MULT:
            Declaraciones::calcularMultiplicadores(estadoSemantico);
            break;
        case ACC_DIM_RBT:
            Declaraciones::reiniciarDimension(estadoSemantico);
            break;

        // --- 2. Asignacion: valida destino y emite cuadruplo '=' ---
        case ACC_ASIG_INI:
            VerificacionSemantica::iniciarAsignacion(estadoSemantico, ultimoToken.lexema); // Valida que exista y no sea const
            break;
        case ACC_ASIG_FIN:
            Expresiones::finalizarAsignacion(estadoSemantico); // Saca resultado de PilaO/PTipos y emite cuadruplo '='
            break;

        // --- 3. Control de flujo: usa PSaltos para backpatching y emite gotofalso / goto / gotoverdadero ---
        case ACC_IF_COND:
            ControlFlujo::iniciarIf(estadoSemantico); // Saca condicion de PilaO, emite gotofalso y guarda su indice en PSaltos
            break;
        case ACC_IF_ELSE:
            ControlFlujo::iniciarElse(estadoSemantico); // Emite goto al fin del if y rellena el gotofalso pendiente
            break;
        case ACC_IF_FIN:
            ControlFlujo::finalizarIf(estadoSemantico); // Rellena el salto pendiente en PSaltos con CONT actual
            break;
        case ACC_WHILE_INI:
            estadoSemantico.PSaltos.push(estadoSemantico.CONT); // Guarda en PSaltos el inicio de la condicion
            break;
        case ACC_WHILE_COND:
            ControlFlujo::iniciarWhile(estadoSemantico); // Emite gotofalso y apila su indice en PSaltos
            break;
        case ACC_WHILE_FIN:
            ControlFlujo::finalizarWhile(estadoSemantico); // Emite goto al inicio y rellena gotofalso
            ControlFlujo::completarBreak(estadoSemantico); // Rellena los gotobreak de PSaltos dentro del ciclo
            break;
        case ACC_DO_INI:
            ControlFlujo::iniciarDoWhile(estadoSemantico); // Guarda en PSaltos el inicio del cuerpo
            break;
        case ACC_DO_FIN:
            ControlFlujo::finalizarDoWhile(estadoSemantico); // Emite gotoverdadero al inicio guardado en PSaltos
            ControlFlujo::completarBreak(estadoSemantico); // Rellena breaks pendientes del ciclo
            break;
        case ACC_LOOP_INI:
            ControlFlujo::iniciarLoop(estadoSemantico); // Guarda en PSaltos el inicio del loop
            break;
        case ACC_LOOP_FIN:
            ControlFlujo::finalizarLoop(estadoSemantico); // Emite goto incondicional al inicio
            ControlFlujo::completarBreak(estadoSemantico); // Rellena breaks que rompen el loop
            break;
        case ACC_BREAK:
            ControlFlujo::colocarBreak(estadoSemantico); // Emite gotobreak pendiente y guarda su indice en PSaltos
            break;

        // --- 4. Entrada y salida: emiten cuadruplos input / output ---
        case ACC_INPUT_ID:
            EntradaSalida::generarEntrada(estadoSemantico, ultimoToken.lexema); // Emite cuadruplo input para la variable
            break;
        case ACC_OUTPUT_EXPR:
            if (!estadoSemantico.PilaO.empty()) {
                // Saca operando/tipo de PilaO/PTipos y emite cuadruplo output
                const std::string res = Expresiones::obtenerResultado(estadoSemantico);
                EntradaSalida::generarSalida(estadoSemantico, res);
            }
            break;

        // --- 5. Expresiones (18 acciones del diagrama): usan PilaO, PTipos, POper y AVAIL -> cuadruplos ---
        case ACC_FACT_ID: // [Accion 1] Apila direccion RAM en PilaO y tipo en PTipos
            Expresiones::apilarIdentificador(estadoSemantico, ultimoToken.lexema);
            break;
        case ACC_FACT_ENT: // [Accion 1] Apila literal entero en PilaO y ENTERO en PTipos
            Expresiones::apilarConstante(estadoSemantico, ultimoToken.lexema, TipoDato::ENTERO);
            break;
        case ACC_FACT_REAL: // [Accion 1] Apila literal real en PilaO y REAL en PTipos
            Expresiones::apilarConstante(estadoSemantico, ultimoToken.lexema, TipoDato::REAL);
            break;
        case ACC_FACT_CHAR: // [Accion 1] Apila literal char en PilaO y CARACTER en PTipos
            Expresiones::apilarConstante(estadoSemantico, ultimoToken.lexema, TipoDato::CARACTER);
            break;
        case ACC_FACT_STR: // [Accion 1] Apila literal string en PilaO y CADENA en PTipos
            Expresiones::apilarConstante(estadoSemantico, ultimoToken.lexema, TipoDato::CADENA);
            break;
        case ACC_PAREN_ABRE: // [Accion 5] Mete marca '(' en POper (fondo falso)
            Expresiones::abrirParentesis(estadoSemantico);
            break;
        case ACC_PAREN_CIERRA: // [Accion 6] Reduce operadores de POper hasta '(' y quita la marca
            Expresiones::cerrarParentesis(estadoSemantico);
            break;
        case ACC_OP_NEG: // [Accion 2] Mete operador unario NEG en POper
            Expresiones::recibirOperadorUnario(estadoSemantico, "-");
            break;
        case ACC_OP_NOT: // [Accion 13] Mete operador unario '!' en POper
            Expresiones::recibirOperadorUnario(estadoSemantico, "!");
            break;
        case ACC_OP_BIN: // [Acciones 7, 9, 11, 15, 17] Mete operador binario en POper (si procede, reduce antes)
            Expresiones::recibirOperador(estadoSemantico, ultimoToken.lexema);
            break;
        case ACC_RED_OR: // [Accion 18] Saca de POper operadores con precedencia >= 1 y emite cuadruplos
            reducirOperadoresConPrecedenciaMinima(1);
            break;
        case ACC_RED_AND: // [Accion 16] Saca de POper operadores con precedencia >= 2 y emite cuadruplos
            reducirOperadoresConPrecedenciaMinima(2);
            break;
        case ACC_RED_REL: // [Accion 12] Saca de POper operadores con precedencia >= 3 y emite cuadruplos
            reducirOperadoresConPrecedenciaMinima(3);
            break;
        case ACC_RED_SUMA: // [Accion 10] Saca de POper operadores con precedencia >= 4 y emite cuadruplos
            reducirOperadoresConPrecedenciaMinima(4);
            break;
        case ACC_RED_MULT: // [Accion 8 (+ 3, 4, 14)] Saca de POper operadores con precedencia >= 5 (incluye unarios)
            reducirOperadoresConPrecedenciaMinima(5);
            break;
        case ACC_DIM_ALID:
            Expresiones::almacenarId(estadoSemantico, ultimoToken.lexema);
            break;
        case ACC_DIM_INID:
            Expresiones::iniciarDimension(estadoSemantico);
            break;
        case ACC_DIM_VDIM:
            Expresiones::verificarDimension(estadoSemantico);
            break;
        case ACC_DIM_SDIM:
            Expresiones::siguienteDimension(estadoSemantico);
            break;
        case ACC_DIM_FDIM:
            Expresiones::finalizarAccesoDimensionado(estadoSemantico);
            break;
        default:
            break;
    }
    
}

/**
 * @brief Implementa las acciones de reduccion de expresiones.
 *
 * La pila POper conserva operadores mientras se reconocen operandos. Cuando
 * la gramatica llega a una produccion epsilon de un nivel, esta funcion saca
 * los operadores que ya deben evaluarse, consulta el cubo semantico y crea
 * los cuádruplos correspondientes.
 */
void Parser::reducirOperadoresConPrecedenciaMinima(
    int precedenciaMinima
) {
    using namespace Semantica;

    while (!estadoSemantico.POper.empty() &&
           estadoSemantico.POper.top() != OP_NUM_PAREN_ABRE &&
           GeneracionCodigo::precedencia(
               codigoAOperador(estadoSemantico.POper.top())
           ) >= precedenciaMinima) {
        const int codOp = estadoSemantico.POper.top();
        estadoSemantico.POper.pop();
        const std::string operador = codigoAOperador(codOp);

        if (operador == "!" || operador == "NEG") {
            // [Acciones 3, 4 y 14] Reduccion unaria:
            // 'NEG' valida tipo numerico (Accion 3) o lanza error en char/string (Accion 4);
            // '!' valida tipo booleano y genera cuádruplo NOT (Accion 14).
            GeneracionCodigo::reducirOperacionUnaria(
                estadoSemantico,
                operador
            );
        } else {
            GeneracionCodigo::reducirOperacion(
                estadoSemantico,
                operador
            );
        }
    }
}

// ========== FUNCIONES AUXILIARES (PUENTE LEXER-PARSER) ==========

int Parser::codigoDelToken(const Token& t) const {
    // Las palabras reservadas llegan del lexer con gramema 100:
    // se distinguen por su lexema usando la tabla serie 200
    if (t.gramema == 100) {
        std::map<std::string, int>::const_iterator it = RESERVADA_A_CODIGO.find(t.lexema);
        if (it != RESERVADA_A_CODIGO.end()) {
            return it->second;
        }
        // Reservada que no usa la gramática (ej: endclass):
        // se regresa el gramema original y caerá en celda -1 (error sintáctico)
        return t.gramema;
    }
    // Para el resto de tokens el gramema del lexer ES el código del terminal
    return t.gramema;
}

int Parser::columnaDe(int codigoTerminal) const {
    switch (codigoTerminal) {
        // --- identificador y constantes ---
        case 101: return 0;   // id
        case 102: return 1;   // cteentera
        case 103: return 2;   // ctereal
        case 104: return 3;   // ctenotacion
        case 125: return 4;   // ctecaracter
        case 126: return 5;   // ctestring
        // --- palabras reservadas (serie 200) ---
        case PR_CLASS:   return 6;
        case PR_DEF:     return 7;
        case PR_INT:     return 8;
        case PR_FLOAT:   return 9;
        case PR_CHAR:    return 10;
        case PR_BOOL:    return 11;
        case PR_STRING:  return 12;
        case PR_IF:      return 13;
        case PR_ELSE:    return 14;
        case PR_WHILE:   return 15;
        case PR_DO:      return 16;
        case PR_DOWHILE: return 17;
        case PR_LOOP:    return 18;
        case PR_BREAK:   return 19;
        case PR_INPUT:   return 20;
        case PR_OUTPUT:  return 21;
        // --- delimitadores ---
        case 121: return 44;  // [
        case 122: return 45;  // ]
        case 119: return 22;  // (
        case 120: return 23;  // )
        case 129: return 24;  // {
        case 130: return 25;  // }
        case 131: return 26;  // :
        case 123: return 27;  // ;
        case 124: return 28;  // ,
        // --- operadores ---
        case 109: return 29;  // =  (asignación)
        case 116: return 30;  // !
        case 118: return 31;  // ||
        case 117: return 32;  // &&
        case 110: return 33;  // ==
        case 115: return 34;  // !=
        case 111: return 35;  // <
        case 112: return 36;  // <=
        case 113: return 37;  // >
        case 114: return 38;  // >=
        case 105: return 39;  // +
        case 106: return 40;  // -
        case 107: return 41;  // *
        case 108: return 42;  // /
        case 128: return 43;  // %
        // --- fin de entrada ---
        case FIN_ENTRADA: return 44;  // $

        default:  return -1;  // código que no es terminal de la gramática
    }
}

int Parser::codigoTokenActual() const {
    // El token actual ya viene del léxico (incluido el token "$" al final).
    return codigoDelToken(tokenActual);
}

bool Parser::validarTokenLexico() {
    // Verifica si el token actual es un error léxico.
   
    if (tokenActual.gramema >= 500 && tokenActual.gramema < 600) {
        // Es un error léxico: reportarlo y detener
        reportarError(tokenActual.gramema, "token válido", tokenActual.lexema);
        registrarPaso("ERROR LEXICO (" + std::to_string(tokenActual.gramema) +
                      "): '" + tokenActual.lexema + "'. Se detiene el análisis");
        return false;
    }
    return true;
}

std::string Parser::lexemaActual() const {
    return tokenActual.lexema;
}

int Parser::lineaActual() const {
    return tokenActual.linea;
}

int Parser::columnaActual() const {
    return tokenActual.columna;
}

std::string Parser::nombreSimbolo(int codigo) const {
    switch (codigo) {
        // --- no terminales (1-29) ---
        case NT_PROGRAM:   return "PROGRAM";
        case NT_DECLARA:   return "DECLARA";
        case NT_LID:       return "LID";
        case NT_TIPO:      return "TIPO";
        case NT_ESTATUTOS: return "ESTATUTOS";
        case NT_EST_ASIG:  return "EST_ASIG";
        case NT_EST_IF:    return "EST_IF";
        case NT_SINO:      return "SINO";
        case NT_EST_WHILE: return "EST_WHILE";
        case NT_EST_DO:    return "EST_DO";
        case NT_EST_LOOP:  return "EST_LOOP";
        case NT_EST_BREAK: return "EST_BREAK";
        case NT_EST_WRITE: return "EST_WRITE";
        case NT_LEXPR:     return "LEXPR";
        case NT_EST_READ:  return "EST_READ";
        case NT_LIDR:      return "LIDR";
        case NT_EXPR:      return "EXPR";
        case NT_EXPR_P:    return "EXPR'";
        case NT_EXPR2:     return "EXPR2";
        case NT_EXPR2_P:   return "EXPR2'";
        case NT_EXPR3:     return "EXPR3";
        case NT_EXPR4:     return "EXPR4";
        case NT_EXPR4_P:   return "EXPR4'";
        case NT_OPREL:     return "OPREL";
        case NT_EXPR5:     return "EXPR5";
        case NT_EXPR5_P:   return "EXPR5'";
        case NT_TERM:      return "TERM";
        case NT_TERM_P:    return "TERM'";
        case NT_FACT:      return "FACT";
        case NT_DIM:       return "DIM";
        case NT_DIM2:      return "DIM2";
        case NT_LDIM2:     return "DIM2";
        // --- terminales: id y constantes ---
        case 101: return "id";
        case 102: return "cteentera";
        case 103: return "ctereal";
        case 104: return "ctenotacion";
        case 125: return "ctecaracter";
        case 126: return "ctestring";
        // --- terminales: palabras reservadas ---
        case PR_CLASS:   return "class";
        case PR_DEF:     return "def";
        case PR_INT:     return "int";
        case PR_FLOAT:   return "float";
        case PR_CHAR:    return "char";
        case PR_BOOL:    return "bool";
        case PR_STRING:  return "string";
        case PR_IF:      return "if";
        case PR_THEN:    return "then";
        case PR_ELSE:    return "else";
        case PR_WHILE:   return "while";
        case PR_DO:      return "do";
        case PR_DOWHILE: return "dowhile";
        case PR_LOOP:    return "loop";
        case PR_BREAK:   return "break";
        case PR_INPUT:   return "input";
        case PR_OUTPUT:  return "output";
        case PR_CONST:   return "const";
        // --- terminales: delimitadores y operadores ---
        case 119: return "(";
        case 120: return ")";
        case 121: return "[";
        case 122: return "]";
        case 129: return "{";
        case 130: return "}";
        case 131: return ":";
        case 123: return ";";
        case 124: return ",";
        case 109: return "=";
        case 116: return "!";
        case 118: return "||";
        case 117: return "&&";
        case 110: return "==";
        case 115: return "!=";
        case 111: return "<";
        case 112: return "<=";
        case 113: return ">";
        case 114: return ">=";
        case 105: return "+";
        case 106: return "-";
        case 107: return "*";
        case 108: return "/";
        case 128: return "%";
        case FIN_ENTRADA: return "$";
        // --- acciones semánticas (serie 400): solo uso visual en la traza/GUI, no afecta la ejecucion ---
        case ACC_DEF_INICIAR:  return "ACC_DEF_INICIAR";
        case ACC_DEF_ID:       return "ACC_DEF_ID";
        case ACC_DEF_TIPO:     return "ACC_DEF_TIPO";
        case ACC_CONST_ID:     return "ACC_CONST_ID";
        case ACC_CONST_TIPO:   return "ACC_CONST_TIPO";
        case ACC_CONST_FIN:    return "ACC_CONST_FIN";
        case ACC_ASIG_INI:     return "ACC_ASIG_INI";
        case ACC_ASIG_FIN:     return "ACC_ASIG_FIN";
        case ACC_IF_COND:      return "ACC_IF_COND";
        case ACC_IF_ELSE:      return "ACC_IF_ELSE";
        case ACC_IF_FIN:       return "ACC_IF_FIN";
        case ACC_WHILE_INI:    return "ACC_WHILE_INI";
        case ACC_WHILE_COND:   return "ACC_WHILE_COND";
        case ACC_WHILE_FIN:    return "ACC_WHILE_FIN";
        case ACC_DO_INI:       return "ACC_DO_INI";
        case ACC_DO_FIN:       return "ACC_DO_FIN";
        case ACC_LOOP_INI:     return "ACC_LOOP_INI";
        case ACC_LOOP_FIN:     return "ACC_LOOP_FIN";
        case ACC_BREAK:        return "ACC_BREAK";
        case ACC_INPUT_ID:     return "ACC_INPUT_ID";
        case ACC_OUTPUT_EXPR:  return "ACC_OUTPUT_EXPR";
        case ACC_FACT_ID:      return "ACC_FACT_ID";
        case ACC_FACT_ENT:     return "ACC_FACT_ENT";
        case ACC_FACT_REAL:    return "ACC_FACT_REAL";
        case ACC_FACT_CHAR:    return "ACC_FACT_CHAR";
        case ACC_FACT_STR:     return "ACC_FACT_STR";
        case ACC_PAREN_ABRE:   return "ACC_PAREN_ABRE";
        case ACC_PAREN_CIERRA: return "ACC_PAREN_CIERRA";
        case ACC_OP_NEG:       return "ACC_OP_NEG";
        case ACC_OP_NOT:       return "ACC_OP_NOT";
        case ACC_OP_BIN:       return "ACC_OP_BIN";
        case ACC_RED_OR:       return "ACC_RED_OR";
        case ACC_RED_AND:      return "ACC_RED_AND";
        case ACC_RED_REL:      return "ACC_RED_REL";
        case ACC_RED_SUMA:     return "ACC_RED_SUMA";
        case ACC_RED_MULT:     return "ACC_RED_MULT";

        default: return "?(" + std::to_string(codigo) + ")";
    }
}

std::string Parser::esperadosDe(int codigoNoTerminal) const {
    // Los terminales esperados son las columnas con celda != -1 en la fila
    // del no terminal: salen DIRECTO de la matriz predictiva (sus FIRST,
    // más los FOLLOW si tiene producción épsilon)
    std::string resultado;
    if (codigoNoTerminal < 1 || codigoNoTerminal > NUM_NO_TERMINALES) {
        return resultado;
    }

    // Tabla inversa columna -> código de terminal (mismo orden que columnaDe)
    static const int CODIGO_POR_COLUMNA[NUM_TERMINALES] = {
        101, 102, 103, 104, 125, 126,                         // 0-5
        PR_CLASS, PR_DEF, PR_INT, PR_FLOAT, PR_CHAR,          // 6-10
        PR_BOOL, PR_STRING, PR_IF, PR_ELSE, PR_WHILE,         // 11-15
        PR_DO, PR_DOWHILE, PR_LOOP, PR_BREAK, PR_INPUT,       // 16-20
        PR_OUTPUT, 119, 120, 129, 130, 131, 123, 124,         // 21-28
        109, 116, 118, 117, 110, 115, 111, 112, 113, 114,     // 29-38
        105, 106, 107, 108, 128, 121 , 122, FIN_ENTRADA       // 39-46
    };

    for (int col = 0; col < NUM_TERMINALES; col++) {
        if (MATRIZ_PREDICTIVA[codigoNoTerminal - 1][col] != -1) {
            if (!resultado.empty()) {
                resultado += ", ";
            }
            resultado += nombreSimbolo(CODIGO_POR_COLUMNA[col]);
        }
    }
    return resultado;
}

void Parser::reportarError(int codigo, const std::string& esperado, const std::string& encontrado) {
    ErrorSintactico error(lineaActual(), columnaActual(), codigo, esperado, encontrado);
    errores.push_back(error);
}

void Parser::registrarPaso(const std::string& accion) {
    // Formato de la traza (estilo "Pila de Ejecución" vista en clase):
    //   PILA: <contenido> | ENTRADA: <lexema actual> | ACCION: <accion>
    std::string paso = "PILA: " + pilaToString() +
                       " | ENTRADA: " + lexemaActual() +
                       " | " + accion;
    traza.push_back(paso);
}

std::string Parser::pilaToString() const {
    // std::stack no permite iterar: se copia y se vacía la copia.
    // El tope queda a la IZQUIERDA del string resultante.
    std::stack<int> copia = pila;
    std::string resultado;
    while (!copia.empty()) {
        if (!resultado.empty()) {
            resultado += " ";
        }
        resultado += nombreSimbolo(copia.top());
        copia.pop();
    }
    return resultado;
}
