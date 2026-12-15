#include "MainWindow.h"
#include "SemanticWindow.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QFont>
#include <QFileInfo>
#include <QTextBlock>
/**
 * @file MainWindow.cpp
 * @brief Implementación de la ventana principal
 */

// CONSTRUCTOR Y DESTRUCTOR

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), lexer(nullptr), parser(nullptr),
      ventanaSemantica(nullptr), archivoActual(""), modificado(false) {

    // Crear instancia del lexer
    lexer = new Lexer();

    // Crear instancia del parser (analizador sintáctico predictivo)
    parser = new Parser();

    // Configurar la interfaz
    setupUI();

    // Conectar señales y slots
    setupConnections();
}

MainWindow::~MainWindow() {
    if (ventanaSemantica != nullptr) {
        ventanaSemantica->close();
        delete ventanaSemantica;
        ventanaSemantica = nullptr;
    }
    // Liberar memoria del lexer
    if (lexer != nullptr) {
        delete lexer;
        lexer = nullptr;
    }
    // Liberar memoria del parser
    if (parser != nullptr) {
        delete parser;
        parser = nullptr;
    }
}

// CONFIGURACIÓN DE LA INTERFAZ

void MainWindow::setupUI() {
    // Widget central
    QWidget* centralWidget = new QWidget(this);  // Widget contenedor para el layout principal
    setCentralWidget(centralWidget); // Establecer el widget central de la ventana principal
    
    // Layout principal horizontal
    QHBoxLayout* layoutPrincipal = new QHBoxLayout(centralWidget);
    
    // ========== PANEL IZQUIERDO ==========
    QVBoxLayout* layoutIzquierdo = new QVBoxLayout();
    
    // Editor de texto
    editorTexto = new QTextEdit();
    editorTexto->setFont(QFont("Courier New", 10));
    editorTexto->setPlaceholderText("Escribe o carga tu código LIA aquí...");
    layoutIzquierdo->addWidget(editorTexto); // Agregar editor al layout izquierdo arriba del todo del lado izquierdo
    
    // Botones
    QHBoxLayout* layoutBotones = new QHBoxLayout(); // Layout horizontal para los botones de control dena
    btnAbrir = new QPushButton("Abrir"); 
    btnGuardar = new QPushButton("Guardar");
    btnLimpiar = new QPushButton("Limpiar");
    btnAnalizar = new QPushButton("Analizar");
    btnSalir = new QPushButton("Salir");
    
    // Estilo para el botón Analizar (destacado)
    btnAnalizar->setStyleSheet("QPushButton { background-color: #4CAF50; color: white; font-weight: bold; }");
    
    layoutBotones->addWidget(btnAbrir);
    layoutBotones->addWidget(btnGuardar);
    layoutBotones->addWidget(btnLimpiar);
    layoutBotones->addWidget(btnAnalizar);
    layoutBotones->addWidget(btnSalir);
    layoutIzquierdo->addLayout(layoutBotones); // Agregar layout de botones al layout izquierdo abajo del editor
    
    // ========== PANEL DERECHO ==========
    QVBoxLayout* layoutDerecho = new QVBoxLayout();
    
    // Panel de Tokens
    QLabel* labelTokens = new QLabel("Tokens:");
    labelTokens->setStyleSheet("font-weight: bold; font-size: 12pt;");
    layoutDerecho->addWidget(labelTokens);
    
    panelTokens = new QTextEdit();
    panelTokens->setReadOnly(true);
    panelTokens->setFont(QFont("Courier New", 9));
    layoutDerecho->addWidget(panelTokens);
    
    // Panel auxiliar
    QLabel* labelSintaxis = new QLabel("Sintaxis:");
    labelSintaxis->setStyleSheet("font-weight: bold; font-size: 12pt;");
    layoutDerecho->addWidget(labelSintaxis);
    
    panelSintaxis = new QTextEdit();
    panelSintaxis->setReadOnly(true);
    panelSintaxis->setFont(QFont("Courier New", 9));
    panelSintaxis->setPlainText("Presiona 'Analizar' para ejecutar el análisis sintáctico");
    layoutDerecho->addWidget(panelSintaxis);
    
    // Panel de Errores
    QLabel* labelErrores = new QLabel("Errores:");
    labelErrores->setStyleSheet("font-weight: bold; font-size: 12pt;");
    layoutDerecho->addWidget(labelErrores);
    
    panelErrores = new QTextEdit();
    panelErrores->setReadOnly(true);
    panelErrores->setFont(QFont("Courier New", 9));
    layoutDerecho->addWidget(panelErrores);
    
    // ========== AGREGAR PANELES AL LAYOUT PRINCIPAL ==========
    layoutPrincipal->addLayout(layoutIzquierdo, 2);  // 2/3 del ancho
    layoutPrincipal->addLayout(layoutDerecho, 1);    // 1/3 del ancho
    
    // ========== CONFIGURAR VENTANA ==========
    setWindowTitle("Analizador Léxico LIA");
    resize(1200, 700);
}

void MainWindow::setupConnections() {
    // Conectar botones a sus slots
    connect(btnAbrir, &QPushButton::clicked, this, &MainWindow::onAbrirArchivo);
    connect(btnGuardar, &QPushButton::clicked, this, &MainWindow::onGuardarArchivo);
    connect(btnLimpiar, &QPushButton::clicked, this, &MainWindow::onLimpiar);
    connect(btnAnalizar, &QPushButton::clicked, this, &MainWindow::onAnalizar);
    connect(btnSalir, &QPushButton::clicked, this, &MainWindow::onSalir);
    
    // Conectar cambios en el editor
    connect(editorTexto, &QTextEdit::textChanged, this, &MainWindow::onTextoModificado);
}

// ========== SLOTS DE BOTONES ==========

void MainWindow::onAbrirArchivo() {
    // Verificar cambios sin guardar
    if (!confirmarCambios()) {
        return;
    }
    
    // Mostrar diálogo de archivo
    QString filename = QFileDialog::getOpenFileName( // QFileDialog es una clase de Qt para mostrar diálogos de selección de archivos
        this,
        "Abrir archivo LIA", // Título del diálogo
        "", // Directorio inicial (vacío para usar el último)
        "Archivos LIA (*.lia)" // Filtros de archivos 
    );
    
    // Si el usuario canceló, retornar
    if (filename.isEmpty()) {
        return;
    }
    
    // Abrir archivo
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Error", "No se pudo abrir el archivo:\n" + filename);
        return;
    }
    
    // Leer contenido
    QTextStream in(&file); // QTextStream es una clase de Qt para leer/escribir texto de archivos o strings
    QString contenido = in.readAll(); // Lee todo el contenido del archivo como un QString
    file.close();
    
    // Cargar en editor
    editorTexto->setPlainText(contenido);
    
    // Actualizar estado
    archivoActual = filename;
    modificado = false;
    
    // Limpiar paneles de resultados
    limpiarPaneles();
    
    // Actualizar título de ventana
    setWindowTitle("Analizador Léxico LIA - " + QFileInfo(filename).fileName());
}

void MainWindow::onGuardarArchivo() {
    // Si no hay archivo actual, pedir nombre
    if (archivoActual.isEmpty()) {
        archivoActual = QFileDialog::getSaveFileName(
            this,
            "Guardar archivo LIA",
            "",
            "Archivos LIA (*.lia)"
        );
    }
    
    // Si el usuario canceló, retornar
    if (archivoActual.isEmpty()) {
        return;
    }
    
    // Abrir archivo para escritura
    QFile file(archivoActual);  // QFile es una clase de Qt para manejar archivos
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Error", "No se pudo guardar el archivo:\n" + archivoActual);
        return;
    }
    
    // Escribir contenido
    QTextStream out(&file); //out es un QTextStream para escribir texto en el archivo )
    out << editorTexto->toPlainText(); //toPlainText() obtiene el texto sin formato del editor
    file.close();
    
    // Actualizar estado
    modificado = false;
    
    // Actualizar título de ventana
    setWindowTitle("Analizador Léxico LIA - " + QFileInfo(archivoActual).fileName());
    
    // Mostrar confirmación
    QMessageBox::information(this, "Éxito", "Archivo guardado correctamente");
}

void MainWindow::onLimpiar() {
    // Verificar cambios sin guardar
    if (!confirmarCambios()) {
        return;
    }
    
    // Limpiar editor
    editorTexto->clear();
    
    // Limpiar paneles
    limpiarPaneles();
    if (ventanaSemantica != nullptr) {
        ventanaSemantica->close();
        delete ventanaSemantica;
        ventanaSemantica = nullptr;
    }
    
    // Reiniciar estado
    archivoActual = "";
    modificado = false;
    
    // Actualizar título de ventana
    setWindowTitle("Analizador Léxico LIA");
}

void MainWindow::onAnalizar() {
    // =====================================================================
    // FLUJO COMPLETO DE ANALISIS
    //
    // Esta funcion es el punto de entrada de la interfaz. No implementa las
    // reglas del lenguaje; coordina los modulos:
    //
    // 1. Lexer: reconoce caracteres y produce tokens bajo demanda.
    // 2. Parser: valida la gramatica LL(1).
    // 3. Acciones semanticas: se ejecutan dentro de Parser::Analiza().
    // 4. SemanticWindow: presenta el estado semantico producido.
    //
    // El parser recibe el lexer, no un vector precalculado de tokens.
    // =====================================================================
    // Obtener texto del editor
    QString texto = editorTexto->toPlainText();
    
    // Verificar que no esté vacío
    if (texto.trimmed().isEmpty()) {
        QMessageBox::warning(this, "Advertencia", "No hay código para analizar");
        return;
    }
    
    // Asegurar newline final para que el lexer cierre el último token
    if (!texto.endsWith('\n')) {
        texto.append('\n');
    }

    // Convertir a std::string
    std::string codigo = texto.toStdString();

    // ===== ANÁLISIS BAJO DEMANDA (una sola pasada) =====
    // El léxico ya NO corre completo de antemano: el sintáctico lo dirige y le
    // pide tokens uno por uno (lexer->Dame_un_token()). Ante el primer error
    // (léxico o sintáctico) el análisis se detiene.
    lexer->setSourceCode(codigo);   // carga el código y hace reset() del léxico
    parser->setLexer(lexer);        // el parser pedirá tokens a este léxico
    // Parser::Analiza() solicita tokens al lexer y, mientras aplica las
    // producciones, ejecuta las acciones semanticas embebidas.
    parser->Analiza();

    // Actualizar paneles:
    //  - Tokens: el historial visual (copia guardada durante el análisis on-demand)
    //  - Sintaxis: veredicto + pila de ejecución
    //  - Errores: resumen unificado (léxicos del lexer + sintácticos del parser)
    actualizarPanelTokens(lexer->getHistorialVisual());
    actualizarPanelSintaxis();
    actualizarPanelErrores(lexer->getErroresLexicos());
    resaltarLineasConError();

    // La ventana semantica solo se abre cuando el lexer y la sintaxis fueron
    // correctos. El resultado semantico ya fue generado por el parser; aqui
    // no se vuelve a recorrer lexer->getTokens().
    if (lexer->getErroresLexicos().empty() && parser->esCorrecto()) {
        // El parser ya ejecutó las acciones semánticas embebidas mientras
        // aplicaba las producciones LL(1). Aquí solamente empaquetamos su
        // resultado para que la ventana lo presente.
        SemanticAnalysisResult resultado;
        // Copia del estado producido durante Parser::Analiza().
        resultado.estado = parser->getEstadoSemantico();
        resultado.errores = parser->getErroresSemanticos();
        resultado.correcto = parser->semanticaEsCorrecta();

        if (ventanaSemantica != nullptr) {
            ventanaSemantica->close();
            delete ventanaSemantica;
        }
        ventanaSemantica = new SemanticWindow(resultado, this);
        ventanaSemantica->setAttribute(Qt::WA_DeleteOnClose, false);
        ventanaSemantica->show();
        ventanaSemantica->raise();
        ventanaSemantica->activateWindow();
    }
}

void MainWindow::onSalir() {
    // Verificar cambios sin guardar
    if (!confirmarCambios()) {
        return;
    }
    
    // Cerrar ventana
    close();
}

void MainWindow::onTextoModificado() {
    // Marcar como modificado
    modificado = true;
    
    // Actualizar título de ventana con asterisco
    QString titulo = "Analizador Léxico LIA";
    if (!archivoActual.isEmpty()) {
        titulo += " - *" + QFileInfo(archivoActual).fileName(); 
    } else {
        titulo = "*" + titulo;
    }
    setWindowTitle(titulo);
}

// FUNCIONES DE ACTUALIZACIÓN DE PANELES 

void MainWindow::actualizarPanelTokens(const std::vector<Token>& tokens) {
    // Limpiar panel
    panelTokens->clear();
    
    // Si no hay tokens, mostrar mensaje
    if (tokens.empty()) {
        panelTokens->setPlainText("No se generaron tokens");
        return;
    }
    
    // Construir texto con todos los tokens
    QString texto;
    for (const Token& token : tokens) { //por cada token en la lista de tokens
        texto += QString("Línea %1, Col %2: %3 [%4]\n")  //+= concatena al texto existente con el nuevo token formateado y 
                .arg(token.linea)                       // asi se va construyendo el texto completo con todos los tokens
                .arg(token.columna)                     //formato: "Línea X, Col Y: lexema [GRAMEMA]"
                .arg(QString::fromStdString(token.lexema))
                .arg(QString::fromStdString(token.getGramemaName()));
    }
    
    // Establecer texto en el panel
    panelTokens->setPlainText(texto);
}

void MainWindow::actualizarPanelErrores(const std::vector<Error>& errors) {
    // Limpiar panel
    panelErrores->clear();

    // Este panel es el RESUMEN UNIFICADO de errores de ambas fases:
    // los léxicos (del Lexer) y los sintácticos (del Parser)
    const std::vector<Error>& erroresLexicos = errors;
    const std::vector<ErrorSintactico>& erroresSintacticos = parser->getErrores();

    // Si no hay errores de ninguna fase, mostrar mensaje de éxito
    if (erroresLexicos.empty() && erroresSintacticos.empty()) {
        panelErrores->setPlainText("Análisis completado sin errores");
        return;
    }

    QString texto;

    // --- Errores léxicos (usando Error::toString(), que escapa \n, \t, etc.) ---
    if (!erroresLexicos.empty()) {
        texto += QString("========== ERRORES LÉXICOS (%1) ==========\n\n")
                .arg(erroresLexicos.size());
        for (const Error& error : erroresLexicos) {
            texto += QString::fromStdString(error.toString()) + "\n\n";
        }
    }

    // --- Errores sintácticos (del análisis predictivo) ---
    if (!erroresSintacticos.empty()) {
        texto += QString("========== ERRORES SINTÁCTICOS (%1) ==========\n\n")
                .arg(erroresSintacticos.size());
        for (const ErrorSintactico& error : erroresSintacticos) {
            texto += QString::fromStdString(error.toString()) + "\n\n";
        }
    }

    // Establecer texto en el panel
    panelErrores->setPlainText(texto);
}

void MainWindow::actualizarPanelSintaxis() {
    // Limpiar panel
    panelSintaxis->clear();

    QString texto;

    // ===== VEREDICTO =====
    if (parser->esCorrecto()) {
        texto += "ANÁLISIS SINTÁCTICO: CORRECTO\n";
        texto += "La cadena de entrada cumple la gramática de LIA\n\n";
    } else if (parser->getErrores().empty()) {
        // Sin errores sintácticos pero esCorrecto()==false: el análisis se
        // detuvo por un ERROR LÉXICO (el léxico no pudo entregar un token).
        texto += "ANÁLISIS SINTÁCTICO: DETENIDO POR ERROR LÉXICO\n";
        texto += "El léxico encontró un error (ver el panel de Errores)\n\n";
    } else {
        texto += "ANÁLISIS SINTÁCTICO: CON ERRORES\n\n";
        // Listar los errores sintácticos (el driver se detiene en el primero)
        for (const ErrorSintactico& error : parser->getErrores()) {
            texto += QString::fromStdString(error.toString()) + "\n\n";
        }
    }

    // ===== PILA DE EJECUCIÓN (TRAZA) =====
    // Si la traza es muy larga se muestra condensada (inicio y final),
    // porque lo importante está en los primeros pasos y en el desenlace
    const std::vector<std::string>& trazaCompleta = parser->getTraza();
    const int totalPasos = static_cast<int>(trazaCompleta.size());
    const int LIMITE_COMPLETA = 60;  // hasta aquí se muestra completa
    const int PASOS_EXTREMO = 20;    // si es larga: primeros 20 y últimos 20

    texto += QString("========== PILA DE EJECUCIÓN (%1 pasos) ==========\n")
            .arg(totalPasos);

    if (totalPasos <= LIMITE_COMPLETA) {
        // Traza completa
        for (int i = 0; i < totalPasos; i++) {
            texto += QString("%1) %2\n")
                    .arg(i + 1)
                    .arg(QString::fromStdString(trazaCompleta[i]));
        }
    } else {
        // Traza condensada: inicio + final
        for (int i = 0; i < PASOS_EXTREMO; i++) {
            texto += QString("%1) %2\n")
                    .arg(i + 1)
                    .arg(QString::fromStdString(trazaCompleta[i]));
        }
        texto += QString("\n   . . . (%1 pasos intermedios omitidos) . . .\n\n")
                .arg(totalPasos - 2 * PASOS_EXTREMO);
        for (int i = totalPasos - PASOS_EXTREMO; i < totalPasos; i++) {
            texto += QString("%1) %2\n")
                    .arg(i + 1)
                    .arg(QString::fromStdString(trazaCompleta[i]));
        }
    }

    // Establecer texto en el panel
    panelSintaxis->setPlainText(texto);
}

void MainWindow::limpiarPaneles() {
    // Limpiar todos los paneles de resultados y resaltados de error
    panelTokens->clear();
    panelSintaxis->clear();
    panelErrores->clear();
    editorTexto->setExtraSelections({});
}

void MainWindow::resaltarLineasConError() {
    QList<QTextEdit::ExtraSelection> selecciones;
    int primeraLineaError = -1;

    auto agregarSubrayado = [&](int linea, int columna, int longitud) {
        if (linea <= 0) return;
        QTextBlock bloque = editorTexto->document()->findBlockByLineNumber(linea - 1);
        if (!bloque.isValid()) return;

        if (primeraLineaError == -1) {
            primeraLineaError = linea;
        }

        const QString textoLinea = bloque.text();
        const int inicioBloque = bloque.position();
        int inicioOffset = 0;
        int finOffset = textoLinea.length();

        if (columna > 0 && (columna - 1) < textoLinea.length() && longitud > 0) {
            inicioOffset = columna - 1;
            finOffset = qMin(inicioOffset + longitud, textoLinea.length());
        } else {
            while (inicioOffset < finOffset && textoLinea[inicioOffset].isSpace()) {
                ++inicioOffset;
            }
            while (finOffset > inicioOffset && textoLinea[finOffset - 1].isSpace()) {
                --finOffset;
            }
        }

        QTextEdit::ExtraSelection sel;
        sel.format.setUnderlineStyle(QTextCharFormat::SingleUnderline);
        sel.format.setUnderlineColor(QColor(255, 75, 75));

        QTextCursor cursor(editorTexto->document());
        if (finOffset > inicioOffset) {
            cursor.setPosition(inicioBloque + inicioOffset);
            cursor.setPosition(inicioBloque + finOffset, QTextCursor::KeepAnchor);
        } else {
            cursor.setPosition(inicioBloque);
            cursor.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        }
        sel.cursor = cursor;
        selecciones.append(sel);
    };

    for (const Error& err : lexer->getErroresLexicos()) {
        const int len = static_cast<int>(err.caracterProblematico.size());
        agregarSubrayado(err.linea, err.columna, len);
    }
    for (const ErrorSintactico& err : parser->getErrores()) {
        const int len = (err.encontrado.rfind("$", 0) == 0)
            ? 0
            : static_cast<int>(err.encontrado.size());
        agregarSubrayado(err.linea, err.columna, len);
    }

    editorTexto->setExtraSelections(selecciones);

    if (primeraLineaError > 0) {
        QTextBlock bloque = editorTexto->document()->findBlockByLineNumber(primeraLineaError - 1);
        if (bloque.isValid()) {
            QTextCursor cursor(bloque);
            editorTexto->setTextCursor(cursor);
            editorTexto->ensureCursorVisible();
        }
    }
}

// FUNCIONES AUXILIARES

bool MainWindow::confirmarCambios() {
    // Si no hay modificaciones, continuar sin preguntar
    if (!modificado) {
        return true;
    }
    
    // Mostrar diálogo de confirmación
    QMessageBox::StandardButton respuesta = QMessageBox::question(
        this,
        "Cambios sin guardar",
        "¿Desea guardar los cambios antes de continuar?",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel
    );
    
    // Procesar respuesta
    if (respuesta == QMessageBox::Save) {
        onGuardarArchivo();
        return true;
    } else if (respuesta == QMessageBox::Discard) {
        return true;
    } else {  // Cancel
        return false;
    }
}
