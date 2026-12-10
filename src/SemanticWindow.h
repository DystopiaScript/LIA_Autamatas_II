#ifndef SEMANTIC_WINDOW_H
#define SEMANTIC_WINDOW_H

/**
 * @file SemanticWindow.h
 * @brief Ventana de consulta del resultado semantico.
 *
 * Esta clase pertenece a la presentacion, no al analisis. El parser ya
 * termino de recorrer el programa cuando se construye la ventana. Por eso
 * sus metodos solamente convierten el EstadoSemantico en controles Qt:
 *
 * - tabla de simbolos;
 * - constantes;
 * - cuadruplos;
 * - pilas de trabajo (cinco columnas verticales con historial completo);
 * - errores semanticos.
 */

#include <QDialog>
#include <QString>
#include <string>
#include <vector>
#include "SemanticParser.h"

class QTabWidget;
class QTextEdit;
class QTableWidget;
class QWidget;
class QCheckBox;

struct SemanticAnalysisResult {
    Semantica::EstadoSemantico estado;
    std::vector<std::string> errores;
    bool correcto = false;
};

class SemanticWindow : public QDialog {
    Q_OBJECT

public:
    explicit SemanticWindow(
        const SemanticAnalysisResult& resultado,
        QWidget* parent = nullptr
    );

private slots:
    void onToggleSimbolosNumerico(bool checked);
    void onToggleConstantesNumerico(bool checked);
    void onToggleModoNumerico(bool checked);
    void onToggleCuadruplosNumerico(bool checked);
    void onExportarBytecode();
    void onEjecutarBytecode();

private:
    QTextEdit* crearPanel(const QString& texto);

    QWidget* crearTablaSimbolos(
        const SemanticAnalysisResult& resultado
    );
    QWidget* crearTablaConstantes(
        const SemanticAnalysisResult& resultado
    );
    QWidget* crearTablasPilas(
        const SemanticAnalysisResult& resultado
    );
    QWidget* crearTablaCuadruplos(
        const SemanticAnalysisResult& resultado
    );

    void poblarTablaSimbolos(bool modoNumerico);
    void poblarTablaConstantes(bool modoNumerico);
    void reconstruirColumnasPilas(bool modoNumerico);
    void poblarTablaCuadruplos(bool modoNumerico);

    SemanticAnalysisResult m_resultado;
    QTableWidget* m_tablaSimbolos = nullptr;
    QCheckBox* m_chkSimbolosNumericos = nullptr;
    QTableWidget* m_tablaConstantes = nullptr;
    QCheckBox* m_chkConstantesNumericas = nullptr;
    QWidget* m_contenedorColumnasPilas = nullptr;
    QCheckBox* m_chkModoNumerico = nullptr;
    QTableWidget* m_tablaCuadruplos = nullptr;
    QCheckBox* m_chkCuadruplosNumericos = nullptr;
};

#endif // SEMANTIC_WINDOW_H
