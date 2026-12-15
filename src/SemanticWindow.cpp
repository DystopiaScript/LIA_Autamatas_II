#include "SemanticWindow.h"

#include "BytecodeVM.h"
#include "SemanticParser.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <QFileDialog>
#include <QFont>
#include <QLineEdit>
#include <QMessageBox>
#include <QLabel>
#include <QGroupBox>
#include <QGridLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextEdit>
#include <QStringList>
#include <QScrollArea>
#include <QFrame>
#include <QVBoxLayout>
#include <QCheckBox>
#include <QPushButton>
#include <QScrollBar>
#include <memory>

#include <algorithm>
#include <functional>
#include <utility>

namespace {

void prepararTabla(QTableWidget* tabla) {
    tabla->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tabla->setSelectionBehavior(QAbstractItemView::SelectRows);
    tabla->setAlternatingRowColors(true);
    tabla->horizontalHeader()->setStretchLastSection(true);
    tabla->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tabla->verticalHeader()->setVisible(false);
}

QTableWidgetItem* celda(const QString& texto) {
    auto* item = new QTableWidgetItem(texto);
    item->setTextAlignment(Qt::AlignCenter);
    return item;
}

// ----------------------------------------------------------------------------
// Formateo de elementos de las 5 pilas
// ----------------------------------------------------------------------------

QString formatearOperador(int cod, bool modoNumerico) {
    if (modoNumerico) {
        return QString::number(cod);
    }
    return QString::fromStdString(Semantica::codigoAOperador(cod));
}

QString formatearOperando(int cod, const Semantica::EstadoSemantico& estado, bool modoNumerico) {
    if (modoNumerico) {
        return QString::number(cod);
    }
    if (cod == Semantica::OPERANDO_NULO) {
        return "_";
    }
    // Variable en RAM virtual
    if (cod >= 0 && cod < Semantica::BASE_TEMPORALES) {
        for (const auto& [id, sim] : estado.tablaSimbolos) {
            if (sim.direccionRAM == cod) {
                return QString::fromStdString(id);
            }
        }
        return QString("VRAM[%1]").arg(cod);
    }
    // Temporal ($T1, $T2...)
    if (cod > Semantica::BASE_TEMPORALES && cod < Semantica::BASE_CONSTANTES) {
        int n = cod - Semantica::BASE_TEMPORALES;
        return QString("t%1").arg(n);
    }
    // Constante / Literal
    if (cod > Semantica::BASE_CONSTANTES) {
        auto it = estado.tablaLiterales.find(cod);
        if (it != estado.tablaLiterales.end()) {
            return QString::fromStdString(it->second);
        }
    }
    return QString::number(cod);
}

QString formatearTipo(int cod, bool modoNumerico) {
    if (modoNumerico) {
        return QString::number(cod);
    }
    switch (cod) {
        case Semantica::TIPO_NUM_ENTERO:   return "int";
        case Semantica::TIPO_NUM_REAL:     return "real";
        case Semantica::TIPO_NUM_CARACTER: return "char";
        case Semantica::TIPO_NUM_BOOLEANO: return "bool";
        case Semantica::TIPO_NUM_CADENA:   return "string";
        default:                           return "error";
    }
}

QString formatearAvail(int cod, bool modoNumerico) {
    if (modoNumerico) {
        return QString::number(cod);
    }
    int n = cod > Semantica::BASE_TEMPORALES ? (cod - Semantica::BASE_TEMPORALES) : cod;
    return QString("t%1").arg(n);
}

QString unirLista(const QStringList& items) {
    return items.isEmpty() ? "-" : items.join(", ");
}

Bytecode::Programa construirProgramaBytecode(const Semantica::EstadoSemantico& estado) {
    Bytecode::Programa prog;
    for (const auto& [nombre, sim] : estado.tablaSimbolos) {
        Bytecode::SimboloVM s;
        s.direccionRAM = sim.direccionRAM;
        s.nombre = sim.id;
        s.tipo = Semantica::tipoACodigo(sim.tipo);
        s.esConstante = sim.esConstante;
        s.valorInicial = sim.esConstante ? sim.valorConstante : "";
        s.totalElementos = (sim.dimensionada && sim.totalElementos > 0)
            ? sim.totalElementos
            : 1;
        prog.simbolos.push_back(s);
    }
    prog.literales = estado.tablaLiterales;
    for (const auto& c : estado.cuadruplos) {
        Bytecode::CuadruploVM qc;
        qc.coper = c.coperNum;
        qc.op1 = c.op1Num;
        qc.op2 = c.op2Num;
        qc.res = c.resNum;
        prog.cuadruplos.push_back(qc);
    }
    return prog;
}

} // namespace

SemanticWindow::SemanticWindow(
    const SemanticAnalysisResult& resultado,
    QWidget* parent
) : QDialog(parent), m_resultado(resultado) {
    // Permitir maximizar y minimizar como una ventana normal
    setWindowFlags(Qt::Window | Qt::WindowMinMaxButtonsHint | Qt::WindowCloseButtonHint);

    setWindowTitle("Resultados del análisis semántico");
    resize(1450, 900);
    setMinimumSize(1100, 700);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(10);

    // Barra superior con estado y botón visible de maximizar / restaurar
    auto* topLayout = new QHBoxLayout();

    auto* estado = new QLabel(
        resultado.correcto
            ? "ANÁLISIS SEMÁNTICO: CORRECTO"
            : "ANÁLISIS SEMÁNTICO: CON ERRORES",
        this
    );
    estado->setStyleSheet(
        resultado.correcto
            ? "font-weight: bold; color: #187a2f; font-size: 15px;"
            : "font-weight: bold; color: #b3261e; font-size: 15px;"
    );
    topLayout->addWidget(estado);
    topLayout->addStretch();

    if (resultado.correcto) {
        auto* btnExportar = new QPushButton("Generar .liac", this);
        connect(btnExportar, &QPushButton::clicked, this, &SemanticWindow::onExportarBytecode);
        topLayout->addWidget(btnExportar);

        auto* btnEjecutar = new QPushButton("Ejecutar", this);
        btnEjecutar->setStyleSheet("QPushButton { background-color: #4CAF50; color: white; font-weight: bold; }");
        connect(btnEjecutar, &QPushButton::clicked, this, &SemanticWindow::onEjecutarBytecode);
        topLayout->addWidget(btnEjecutar);
    }

    auto* btnMaximizar = new QPushButton("Maximizar", this);
    connect(btnMaximizar, &QPushButton::clicked, this, [this, btnMaximizar]() {
        if (isMaximized()) {
            showNormal();
            btnMaximizar->setText("Maximizar");
        } else {
            showMaximized();
            btnMaximizar->setText("Restaurar");
        }
    });
    topLayout->addWidget(btnMaximizar);

    layout->addLayout(topLayout);

    auto* pestañas = new QTabWidget(this);
    pestañas->addTab(
        crearTablaSimbolos(resultado),
        "Tabla de símbolos"
    );
    pestañas->addTab(
        crearTablaConstantes(resultado),
        "Constantes"
    );
    pestañas->addTab(
        crearTablaCuadruplos(resultado),
        "Cuádruplos"
    );
    pestañas->addTab(
        crearTablasPilas(resultado),
        "Historial de Pilas"
    );

    QString errores;
    if (resultado.errores.empty()) {
        errores = "No se encontraron errores semánticos.";
    } else {
        for (const std::string& error : resultado.errores) {
            errores += QString::fromStdString(error) + '\n';
        }
    }
    pestañas->addTab(crearPanel(errores), "Errores semánticos");
    layout->addWidget(pestañas);
}

void SemanticWindow::onToggleSimbolosNumerico(bool checked) {
    poblarTablaSimbolos(checked);
}

void SemanticWindow::onToggleConstantesNumerico(bool checked) {
    poblarTablaConstantes(checked);
}

void SemanticWindow::onToggleModoNumerico(bool checked) {
    reconstruirColumnasPilas(checked);
}

void SemanticWindow::onToggleCuadruplosNumerico(bool checked) {
    poblarTablaCuadruplos(checked);
}

void SemanticWindow::onExportarBytecode() {
    if (!m_resultado.correcto) {
        QMessageBox::warning(this, "Exportar Bytecode", "No se puede exportar porque el análisis tiene errores.");
        return;
    }

    const QString ruta = QFileDialog::getSaveFileName(
        this,
        "Guardar archivo de bytecode LIA",
        "programa.liac",
        "Bytecode LIA (*.liac);;Todos los archivos (*.*)"
    );
    if (ruta.isEmpty()) {
        return;
    }

    const Bytecode::Programa prog = construirProgramaBytecode(m_resultado.estado);
    std::string error;
    if (!prog.guardarArchivo(ruta.toStdString(), error)) {
        QMessageBox::critical(this, "Error al exportar", QString::fromStdString(error));
        return;
    }

    QMessageBox::information(
        this,
        "Bytecode exportado",
        QString("Archivo generado correctamente:\n%1\n\nPuedes ejecutarlo en memoria desde aquí o desde consola con:\nlia_vm \"%1\"").arg(ruta)
    );
}

void SemanticWindow::onEjecutarBytecode() {
    if (!m_resultado.correcto) {
        QMessageBox::warning(this, "Ejecutar Bytecode", "No se puede ejecutar porque el análisis tiene errores.");
        return;
    }

    // Serializar y recargar desde bytecode para verificar el flujo real de la VM
    const Bytecode::Programa progCompilado = construirProgramaBytecode(m_resultado.estado);
    Bytecode::Programa progEnMemoria;
    std::string errorCarga;
    if (!progEnMemoria.desdeTexto(progCompilado.aTexto(), errorCarga)) {
        QMessageBox::critical(this, "Error de Bytecode", QString::fromStdString(errorCarga));
        return;
    }

    QDialog consolaDlg(this);
    consolaDlg.setWindowTitle("Consola de Ejecución - Máquina Virtual LIA");
    consolaDlg.resize(740, 500);
    consolaDlg.setModal(true);

    auto* dlgLayout = new QVBoxLayout(&consolaDlg);
    auto* lblInfo = new QLabel(
        QString("Bytecode cargado en memoria: %1 símbolos | %2 literales | %3 cuádruplos")
            .arg(progEnMemoria.simbolos.size())
            .arg(progEnMemoria.literales.size())
            .arg(progEnMemoria.cuadruplos.size()),
        &consolaDlg
    );
    lblInfo->setStyleSheet("font-family: 'Consolas', monospace; font-weight: bold;");
    dlgLayout->addWidget(lblInfo);

    auto* consola = new QTextEdit(&consolaDlg);
    consola->setReadOnly(true);
    consola->setStyleSheet(
        "QTextEdit { background-color: #0f172a; color: #e2e8f0; "
        "font-family: 'Consolas', 'Courier New', monospace; font-size: 10pt; "
        "border: 1px solid #334155; border-top-left-radius: 6px; border-top-right-radius: 6px; padding: 8px; }"
    );
    dlgLayout->addWidget(consola, 1);

    // Barra inferior de entrada estilo terminal oscura
    auto* inputFrame = new QFrame(&consolaDlg);
    inputFrame->setStyleSheet(
        "QFrame { background-color: #1e293b; border: 1px solid #334155; "
        "border-top: none; border-bottom-left-radius: 6px; border-bottom-right-radius: 6px; padding: 4px; }"
    );
    auto* inputLayout = new QHBoxLayout(inputFrame);
    inputLayout->setContentsMargins(6, 4, 6, 4);
    inputLayout->setSpacing(6);

    auto* lblPrompt = new QLabel(">", inputFrame);
    lblPrompt->setStyleSheet("color: #38bdf8; font-family: 'Consolas', monospace; font-weight: bold; font-size: 11pt; border: none;");
    inputLayout->addWidget(lblPrompt);

    auto* inputEdit = new QLineEdit(inputFrame);
    inputEdit->setEnabled(false);
    inputEdit->setPlaceholderText("Esperando ejecución...");
    inputEdit->setStyleSheet(
        "QLineEdit { background-color: #0f172a; color: #f8fafc; border: 1px solid #475569; "
        "border-radius: 4px; padding: 4px 8px; font-family: 'Consolas', monospace; font-size: 10pt; }"
        "QLineEdit:disabled { background-color: #1e293b; color: #64748b; border: 1px solid #334155; }"
    );
    inputLayout->addWidget(inputEdit, 1);

    auto* btnEnviar = new QPushButton("Enviar", inputFrame);
    btnEnviar->setEnabled(false);
    btnEnviar->setCursor(Qt::PointingHandCursor);
    btnEnviar->setStyleSheet(
        "QPushButton { background-color: #2563eb; color: white; font-weight: bold; padding: 5px 12px; border-radius: 4px; }"
        "QPushButton:disabled { background-color: #334155; color: #64748b; }"
    );
    inputLayout->addWidget(btnEnviar);
    dlgLayout->addWidget(inputFrame);

    auto* btnCerrar = new QPushButton("Cerrar", &consolaDlg);
    connect(btnCerrar, &QPushButton::clicked, &consolaDlg, &QDialog::accept);
    dlgLayout->addWidget(btnCerrar);

    bool ventanaCerrada = false;
    connect(&consolaDlg, &QDialog::finished, [&ventanaCerrada]() {
        ventanaCerrada = true;
    });

    consolaDlg.show();
    QCoreApplication::processEvents();

    Bytecode::VirtualMachine vm;
    const auto res = vm.ejecutar(
        progEnMemoria,
        [consola](const std::string& salida) {
            consola->append(QString::fromStdString(salida));
            QCoreApplication::processEvents();
        },
        [&](const std::string& nombreVar, int tipo, std::string& outValor) -> bool {
            if (ventanaCerrada) {
                return false;
            }
            const QString prompt = QString("[input %1 (%2)]:")
                .arg(QString::fromStdString(nombreVar))
                .arg(QString::fromStdString(Bytecode::nombreTipo(tipo)));

            consola->append(QString("<span style='color:#38bdf8;'>%1</span>").arg(prompt));
            inputEdit->clear();
            inputEdit->setPlaceholderText(QString("Escribe el valor para %1 y presiona Enter...").arg(QString::fromStdString(nombreVar)));
            inputEdit->setEnabled(true);
            btnEnviar->setEnabled(true);
            inputEdit->setFocus();

            QEventLoop loop;
            bool enviado = false;
            auto connEnter = connect(inputEdit, &QLineEdit::returnPressed, &loop, [&]() {
                enviado = true;
                loop.quit();
            });
            auto connBtn = connect(btnEnviar, &QPushButton::clicked, &loop, [&]() {
                enviado = true;
                loop.quit();
            });
            auto connClose = connect(&consolaDlg, &QDialog::finished, &loop, [&]() {
                ventanaCerrada = true;
                loop.quit();
            });

            loop.exec();

            disconnect(connEnter);
            disconnect(connBtn);
            disconnect(connClose);

            inputEdit->setEnabled(false);
            btnEnviar->setEnabled(false);
            inputEdit->setPlaceholderText("Ejecutando...");

            if (!enviado || ventanaCerrada) {
                return false;
            }

            const QString texto = inputEdit->text();
            inputEdit->clear();
            outValor = texto.toStdString();
            consola->append(QString("<span style='color:#4ade80;'>&gt; %1</span>").arg(texto.toHtmlEscaped()));
            QCoreApplication::processEvents();
            return true;
        }
    );

    inputEdit->setPlaceholderText("Ejecución finalizada.");
    consola->append("");
    if (res.exito) {
        consola->append(
            QString("--- Ejecución finalizada correctamente (%1 instrucciones) ---")
                .arg(res.pasosEjecutados)
        );
    } else {
        consola->append(
            QString("[ERROR DE EJECUCIÓN] %1").arg(QString::fromStdString(res.error))
        );
    }

    if (!progEnMemoria.simbolos.empty()) {
        consola->append("\n--- Estado final de variables en VRAM ---");
        for (const auto& s : progEnMemoria.simbolos) {
            if (s.esConstante) continue;
            if (s.totalElementos > 1) {
                QStringList celdasEscritas;
                for (int k = 0; k < s.totalElementos; ++k) {
                    auto it = res.vramFinal.find(s.direccionRAM + k);
                    if (it != res.vramFinal.end() && it->second.inicializada) {
                        const QString val = QString::fromStdString(it->second.valor);
                        // Si el arreglo es pequeño (<= 10) mostrar todas; si es grande mostrar las no-cero
                        if (s.totalElementos <= 10 || (val != "0" && val != "0.0" && val != "false" && !val.isEmpty())) {
                            celdasEscritas.append(QString("[%1]=%2").arg(k).arg(val));
                        }
                    }
                }
                const QString resumen = celdasEscritas.isEmpty()
                    ? "<todas en valor inicial>"
                    : celdasEscritas.join(", ");
                consola->append(
                    QString("  VRAM[%1..%2] %3 (%4 celdas): %5")
                        .arg(s.direccionRAM)
                        .arg(s.direccionRAM + s.totalElementos - 1)
                        .arg(QString::fromStdString(s.nombre))
                        .arg(s.totalElementos)
                        .arg(resumen)
                );
            } else {
                auto it = res.vramFinal.find(s.direccionRAM);
                const QString val = (it != res.vramFinal.end() && it->second.inicializada)
                    ? QString::fromStdString(it->second.valor)
                    : "<no inicializada>";
                consola->append(
                    QString("  VRAM[%1] %2 = %3")
                        .arg(s.direccionRAM)
                        .arg(QString::fromStdString(s.nombre))
                        .arg(val)
                );
            }
        }
    }

    if (!ventanaCerrada && consolaDlg.isVisible()) {
        consolaDlg.exec();
    }
}

QTextEdit* SemanticWindow::crearPanel(const QString& texto) {
    auto* panel = new QTextEdit(this);
    panel->setReadOnly(true);
    panel->setFont(QFont("Courier New", 10));
    panel->setPlainText(texto);
    return panel;
}

QWidget* SemanticWindow::crearTablaSimbolos(
    const SemanticAnalysisResult& resultado
) {
    (void)resultado;
    auto* panel = new QWidget(this);
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(8, 8, 8, 8);
    panelLayout->setSpacing(6);

    auto* topBar = new QHBoxLayout();
    auto* lblInfo = new QLabel("Variables declaradas y asignación de memoria virtual (VRAM)", panel);
    lblInfo->setStyleSheet("font-size: 9pt;");
    topBar->addWidget(lblInfo);
    topBar->addStretch();

    m_chkSimbolosNumericos = new QCheckBox("Modo numérico (códigos)", panel);
    m_chkSimbolosNumericos->setToolTip(
        "Muestra los códigos internos numéricos: tipo (301..305), dirección RAM base, "
        "banderas (1/0) y total de celdas."
    );
    connect(m_chkSimbolosNumericos, &QCheckBox::toggled,
            this, &SemanticWindow::onToggleSimbolosNumerico);
    topBar->addWidget(m_chkSimbolosNumericos);
    panelLayout->addLayout(topBar);

    m_tablaSimbolos = new QTableWidget(panel);
    m_tablaSimbolos->setColumnCount(6);
    m_tablaSimbolos->setHorizontalHeaderLabels({
        "Identificador",
        "Tipo",
        "RAM virtual",
        "Inicializada",
        "Valor actual",
        "Apuntador"
    });
    prepararTabla(m_tablaSimbolos);
    poblarTablaSimbolos(false);

    panelLayout->addWidget(m_tablaSimbolos, 1);
    return panel;
}

void SemanticWindow::poblarTablaSimbolos(bool modoNumerico) {
    if (!m_tablaSimbolos) return;
    m_tablaSimbolos->clearSpans();
    m_tablaSimbolos->setRowCount(0);

    int fila = 0;
    for (const auto& entrada : m_resultado.estado.tablaSimbolos) {
        const auto& simbolo = entrada.second;
        if (simbolo.esConstante) {
            continue;
        }
        m_tablaSimbolos->insertRow(fila);
        m_tablaSimbolos->setItem(fila, 0, celda(
            modoNumerico
                ? QString::number(simbolo.direccionRAM)
                : QString::fromStdString(simbolo.id)
        ));
        m_tablaSimbolos->setItem(fila, 1, celda(
            modoNumerico
                ? QString::number(Semantica::tipoACodigo(simbolo.tipo))
                : QString::fromStdString(Semantica::tipoToString(simbolo.tipo))
        ));

        if (simbolo.dimensionada && simbolo.totalElementos > 1) {
            m_tablaSimbolos->setItem(fila, 2, celda(
                modoNumerico
                    ? QString("%1..%2 (%3)")
                        .arg(simbolo.direccionRAM)
                        .arg(simbolo.direccionRAM + simbolo.totalElementos - 1)
                        .arg(simbolo.totalElementos)
                    : QString("VRAM[%1..%2] (%3 celdas)")
                        .arg(simbolo.direccionRAM)
                        .arg(simbolo.direccionRAM + simbolo.totalElementos - 1)
                        .arg(simbolo.totalElementos)
            ));
            m_tablaSimbolos->setItem(fila, 3, celda(
                modoNumerico ? "0" : "Por celdas"
            ));
            m_tablaSimbolos->setItem(fila, 4, celda(
                modoNumerico ? "-1" : "En ejecución (arreglo)"
            ));
            m_tablaSimbolos->setItem(fila, 5, celda(
                modoNumerico
                    ? QString::number(simbolo.totalElementos)
                    : QString::fromStdString(Semantica::Declaraciones::obtenerDimensiones(simbolo))
            ));
        } else {
            m_tablaSimbolos->setItem(fila, 2, celda(
                modoNumerico
                    ? QString::number(simbolo.direccionRAM)
                    : QString("VRAM[%1]").arg(simbolo.direccionRAM)
            ));
            m_tablaSimbolos->setItem(fila, 3, celda(
                modoNumerico
                    ? (simbolo.inicializada ? "1" : "0")
                    : (simbolo.inicializada ? "Sí" : "No")
            ));
            m_tablaSimbolos->setItem(fila, 4, celda(
                simbolo.valorConocido
                    ? QString::fromStdString(simbolo.valorActual)
                    : (modoNumerico ? "-1" : "En ejecución")
            ));
            m_tablaSimbolos->setItem(fila, 5, celda(
                modoNumerico ? "0" : "NULL"
            ));
        }
        ++fila;
    }

    if (fila == 0) {
        m_tablaSimbolos->insertRow(0);
        m_tablaSimbolos->setItem(0, 0, celda("No hay variables declaradas"));
        m_tablaSimbolos->setSpan(0, 0, 1, 6);
    }
}

QWidget* SemanticWindow::crearTablaConstantes(
    const SemanticAnalysisResult& resultado
) {
    (void)resultado;
    auto* panel = new QWidget(this);
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(8, 8, 8, 8);
    panelLayout->setSpacing(6);

    auto* topBar = new QHBoxLayout();
    auto* lblInfo = new QLabel("Constantes declaradas (const)", panel);
    lblInfo->setStyleSheet("font-size: 9pt;");
    topBar->addWidget(lblInfo);
    topBar->addStretch();

    m_chkConstantesNumericas = new QCheckBox("Modo numérico (códigos)", panel);
    m_chkConstantesNumericas->setToolTip(
        "Muestra los códigos internos numéricos: dirección RAM, tipo (301..305) y bandera (1/0)."
    );
    connect(m_chkConstantesNumericas, &QCheckBox::toggled,
            this, &SemanticWindow::onToggleConstantesNumerico);
    topBar->addWidget(m_chkConstantesNumericas);
    panelLayout->addLayout(topBar);

    m_tablaConstantes = new QTableWidget(panel);
    m_tablaConstantes->setColumnCount(5);
    m_tablaConstantes->setHorizontalHeaderLabels({
        "Identificador",
        "Tipo",
        "Valor",
        "RAM virtual",
        "Inicializada"
    });
    prepararTabla(m_tablaConstantes);
    poblarTablaConstantes(false);

    panelLayout->addWidget(m_tablaConstantes, 1);
    return panel;
}

void SemanticWindow::poblarTablaConstantes(bool modoNumerico) {
    if (!m_tablaConstantes) return;
    m_tablaConstantes->clearSpans();
    m_tablaConstantes->setRowCount(0);

    int fila = 0;
    for (const auto& entrada : m_resultado.estado.tablaSimbolos) {
        const auto& simbolo = entrada.second;
        if (!simbolo.esConstante) {
            continue;
        }

        m_tablaConstantes->insertRow(fila);
        m_tablaConstantes->setItem(fila, 0, celda(
            modoNumerico
                ? QString::number(simbolo.direccionRAM)
                : QString::fromStdString(simbolo.id)
        ));
        m_tablaConstantes->setItem(fila, 1, celda(
            modoNumerico
                ? QString::number(Semantica::tipoACodigo(simbolo.tipo))
                : QString::fromStdString(Semantica::tipoToString(simbolo.tipo))
        ));
        m_tablaConstantes->setItem(fila, 2, celda(
            QString::fromStdString(simbolo.valorConstante)
        ));
        m_tablaConstantes->setItem(fila, 3, celda(
            modoNumerico
                ? QString::number(simbolo.direccionRAM)
                : QString("VRAM[%1]").arg(simbolo.direccionRAM)
        ));
        m_tablaConstantes->setItem(fila, 4, celda(
            modoNumerico
                ? (simbolo.inicializada ? "1" : "0")
                : (simbolo.inicializada ? "Sí" : "No")
        ));
        ++fila;
    }

    if (fila == 0) {
        m_tablaConstantes->insertRow(0);
        m_tablaConstantes->setItem(0, 0, celda("No hay constantes declaradas"));
        m_tablaConstantes->setSpan(0, 0, 1, 5);
    }
}

QWidget* SemanticWindow::crearTablaCuadruplos(
    const SemanticAnalysisResult& resultado
) {
    (void)resultado;
    auto* panel = new QWidget(this);
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(8, 8, 8, 8);
    panelLayout->setSpacing(6);

    auto* topBar = new QHBoxLayout();
    auto* lblInfo = new QLabel("Cuádruplos generados durante la compilación", panel);
    lblInfo->setStyleSheet("font-size: 9pt;");
    topBar->addWidget(lblInfo);
    topBar->addStretch();

    m_chkCuadruplosNumericos = new QCheckBox("Mostrar códigos numéricos internos", panel);
    m_chkCuadruplosNumericos->setChecked(false);
    connect(
        m_chkCuadruplosNumericos,
        &QCheckBox::toggled,
        this,
        &SemanticWindow::onToggleCuadruplosNumerico
    );
    topBar->addWidget(m_chkCuadruplosNumericos);
    panelLayout->addLayout(topBar);

    m_tablaCuadruplos = new QTableWidget(panel);
    m_tablaCuadruplos->setColumnCount(5);
    m_tablaCuadruplos->setHorizontalHeaderLabels({
        "CONT",
        "COPER",
        "OP1",
        "OP2",
        "RESULTADO"
    });
    panelLayout->addWidget(m_tablaCuadruplos, 1);

    poblarTablaCuadruplos(false);
    return panel;
}

void SemanticWindow::poblarTablaCuadruplos(bool modoNumerico) {
    if (!m_tablaCuadruplos) return;

    const auto& cuadruplos = m_resultado.estado.cuadruplos;
    m_tablaCuadruplos->setRowCount(static_cast<int>(cuadruplos.size()));

    for (int fila = 0; fila < static_cast<int>(cuadruplos.size()); ++fila) {
        const auto& c = cuadruplos[fila];
        m_tablaCuadruplos->setItem(fila, 0, celda(QString::number(fila + 1)));
        if (modoNumerico) {
            m_tablaCuadruplos->setItem(fila, 1, celda(QString::number(c.coperNum)));
            m_tablaCuadruplos->setItem(fila, 2, celda(QString::number(c.op1Num)));
            m_tablaCuadruplos->setItem(fila, 3, celda(QString::number(c.op2Num)));
            m_tablaCuadruplos->setItem(fila, 4, celda(QString::number(c.resNum)));
        } else {
            m_tablaCuadruplos->setItem(fila, 1, celda(QString::fromStdString(c.coper)));
            m_tablaCuadruplos->setItem(fila, 2, celda(QString::fromStdString(c.op1)));
            m_tablaCuadruplos->setItem(fila, 3, celda(QString::fromStdString(c.op2)));
            m_tablaCuadruplos->setItem(fila, 4, celda(QString::fromStdString(c.res)));
        }
    }

    prepararTabla(m_tablaCuadruplos);
}

QWidget* SemanticWindow::crearTablasPilas(
    const SemanticAnalysisResult& resultado
) {
    (void)resultado;
    auto* panel = new QWidget(this);
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(8, 8, 8, 8);
    panelLayout->setSpacing(6);

    auto* topBar = new QHBoxLayout();
    auto* lblInfo = new QLabel(
        "Un movimiento por celda (vacío si la pila no cambió en ese paso)",
        panel
    );
    lblInfo->setStyleSheet("font-size: 9pt;");
    topBar->addWidget(lblInfo);
    topBar->addStretch();

    m_chkModoNumerico = new QCheckBox("Mostrar códigos numéricos internos", panel);
    m_chkModoNumerico->setChecked(false);
    connect(m_chkModoNumerico, &QCheckBox::toggled, this, &SemanticWindow::onToggleModoNumerico);
    topBar->addWidget(m_chkModoNumerico);

    panelLayout->addLayout(topBar);

    m_contenedorColumnasPilas = new QWidget(panel);
    auto* colLayout = new QVBoxLayout(m_contenedorColumnasPilas);
    colLayout->setContentsMargins(0, 0, 0, 0);
    colLayout->setSpacing(0);
    panelLayout->addWidget(m_contenedorColumnasPilas, 1);

    reconstruirColumnasPilas(false);

    return panel;
}

void SemanticWindow::reconstruirColumnasPilas(bool modoNumerico) {
    if (!m_contenedorColumnasPilas) return;

    QLayoutItem* item;
    while ((item = m_contenedorColumnasPilas->layout()->takeAt(0)) != nullptr) {
        if (item->widget()) {
            delete item->widget();
        }
        delete item;
    }

    auto* layout = qobject_cast<QVBoxLayout*>(m_contenedorColumnasPilas->layout());
    if (!layout) return;

    bool hayDimensionadas = false;
    for (const auto& entrada : m_resultado.estado.tablaSimbolos) {
        if (entrada.second.dimensionada) {
            hayDimensionadas = true;
            break;
        }
    }
    if (!hayDimensionadas) {
        for (const auto& paso : m_resultado.estado.historialPilas) {
            if (!paso.dimensiones.empty()) {
                hayDimensionadas = true;
                break;
            }
        }
    }

    auto* tabla = new QTableWidget(m_contenedorColumnasPilas);
    if (hayDimensionadas) {
        tabla->setColumnCount(7);
        tabla->setHorizontalHeaderLabels({
            "Paso",
            "PilaO (Operandos)",
            "PTipos (Tipos)",
            "POper (Operadores)",
            "PSaltos (Saltos)",
            "PDim (Dimensionadas)",
            "AVAILS (Temporales)"
        });
    } else {
        tabla->setColumnCount(6);
        tabla->setHorizontalHeaderLabels({
            "Paso",
            "PilaO (Operandos)",
            "PTipos (Tipos)",
            "POper (Operadores)",
            "PSaltos (Saltos)",
            "AVAILS (Temporales)"
        });
    }

    std::vector<int> prevOperadores;
    std::vector<int> prevOperandos;
    std::vector<int> prevTipos;
    std::vector<int> prevSaltos;
    std::vector<int> prevDimensiones;
    std::vector<int> prevAvails;

    auto describirCambio = [modoNumerico](const std::vector<int>& actual,
                                          const std::vector<int>& previo,
                                          const std::function<QString(int)>& fmt) -> QString {
        if (actual == previo) {
            return "";
        }
        if (actual.size() > previo.size()) {
            return fmt(actual.back());
        }
        if (actual.size() < previo.size()) {
            // Si el nuevo tope cambio respecto a lo que habia en esa posicion,
            // hubo reduccion (pop + push de temporal resultado, ej. + o CARGAR_IND).
            if (!actual.empty() && actual.back() != previo[actual.size() - 1]) {
                return fmt(actual.back());
            }
            if (previo.empty()) {
                return modoNumerico ? "" : "pop";
            }
            return modoNumerico ? fmt(previo.back()) : ("pop (" + fmt(previo.back()) + ")");
        }
        return actual.empty() ? "" : fmt(actual.back());
    };

    auto describirCambioDim = [&, modoNumerico](const std::vector<int>& actual,
                                                const std::vector<int>& previo) -> QString {
        if (actual == previo) {
            return "";
        }
        auto fmtElem = [&](int val, bool esNumeroDim) -> QString {
            if (esNumeroDim) {
                return modoNumerico ? QString::number(val) : ("dim " + QString::number(val));
            }
            return formatearOperando(val, m_resultado.estado, modoNumerico);
        };

        if (actual.size() > previo.size()) {
            if (actual.size() - previo.size() == 2) {
                const QString varTxt = fmtElem(actual[actual.size() - 2], false);
                const QString dimTxt = fmtElem(actual[actual.size() - 1], true);
                return varTxt + ", " + dimTxt;
            }
            const bool esDim = ((actual.size() - 1) % 2 == 1);
            return fmtElem(actual.back(), esDim);
        }
        if (actual.size() < previo.size()) {
            if (previo.size() - actual.size() == 2) {
                const QString varTxt = fmtElem(previo[previo.size() - 2], false);
                const QString dimTxt = fmtElem(previo[previo.size() - 1], true);
                return modoNumerico
                    ? (varTxt + ", " + dimTxt)
                    : ("pop (" + varTxt + ", " + dimTxt + ")");
            }
            if (previo.empty()) {
                return modoNumerico ? "" : "pop";
            }
            const bool esDim = ((previo.size() - 1) % 2 == 1);
            const QString txt = fmtElem(previo.back(), esDim);
            return modoNumerico ? txt : ("pop (" + txt + ")");
        }
        if (!actual.empty()) {
            const bool esDim = ((actual.size() - 1) % 2 == 1);
            return fmtElem(actual.back(), esDim);
        }
        return "";
    };

    int fila = 0;
    for (const auto& paso : m_resultado.estado.historialPilas) {
        const QString cOperandos = describirCambio(
            paso.operandosNum, prevOperandos,
            [&](int cod) { return formatearOperando(cod, m_resultado.estado, modoNumerico); }
        );
        const QString cTipos = describirCambio(
            paso.tiposNum, prevTipos,
            [&](int cod) { return formatearTipo(cod, modoNumerico); }
        );
        const QString cOperadores = describirCambio(
            paso.operadoresNum, prevOperadores,
            [&](int cod) { return formatearOperador(cod, modoNumerico); }
        );
        const QString cSaltos = describirCambio(
            paso.saltos, prevSaltos,
            [](int s) { return QString::number(s); }
        );
        const QString cDim = describirCambioDim(paso.dimensiones, prevDimensiones);

        QString cAvails;
        if (paso.availNum != prevAvails) {
            if (paso.availNum.size() > prevAvails.size()) {
                cAvails = formatearAvail(paso.availNum.back(), modoNumerico);
            } else if (paso.availNum.size() < prevAvails.size() && !prevAvails.empty()) {
                cAvails = modoNumerico
                    ? formatearAvail(prevAvails.back(), true)
                    : ("usa " + formatearAvail(prevAvails.back(), false));
            }
        }

        prevOperandos = paso.operandosNum;
        prevTipos = paso.tiposNum;
        prevOperadores = paso.operadoresNum;
        prevSaltos = paso.saltos;
        prevDimensiones = paso.dimensiones;
        prevAvails = paso.availNum;

        const bool dimVacio = !hayDimensionadas || cDim.isEmpty();
        if (cOperandos.isEmpty() && cTipos.isEmpty() &&
            cOperadores.isEmpty() && cSaltos.isEmpty() &&
            dimVacio && cAvails.isEmpty()) {
            continue;
        }

        tabla->insertRow(fila);
        tabla->setItem(fila, 0, celda(QString::number(fila + 1)));
        tabla->setItem(fila, 1, celda(cOperandos));
        tabla->setItem(fila, 2, celda(cTipos));
        tabla->setItem(fila, 3, celda(cOperadores));
        tabla->setItem(fila, 4, celda(cSaltos));
        if (hayDimensionadas) {
            tabla->setItem(fila, 5, celda(cDim));
            tabla->setItem(fila, 6, celda(cAvails));
        } else {
            tabla->setItem(fila, 5, celda(cAvails));
        }
        ++fila;
    }

    if (fila == 0) {
        tabla->insertRow(0);
        tabla->setItem(0, 0, celda("No hubo movimientos en las pilas."));
        tabla->setSpan(0, 0, 1, hayDimensionadas ? 7 : 6);
    }

    prepararTabla(tabla);
    tabla->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    layout->addWidget(tabla);
}
