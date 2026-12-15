#include "../src/BytecodeVM.h"

#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Uso: lia_vm <archivo.liac>" << std::endl;
        return 1;
    }

    const std::string ruta = argv[1];
    Bytecode::Programa programa;
    std::string errorCarga;
    if (!programa.cargarArchivo(ruta, errorCarga)) {
        std::cerr << "Error al cargar bytecode: " << errorCarga << std::endl;
        return 1;
    }

    Bytecode::VirtualMachine vm;
    auto resultado = vm.ejecutar(
        programa,
        [](const std::string& salida) {
            std::cout << salida << std::endl;
        },
        [](const std::string& nombreVar, int tipo, std::string& outValor) -> bool {
            std::cout << "[input " << nombreVar << " (" << Bytecode::nombreTipo(tipo) << ")]: " << std::flush;
            if (!std::getline(std::cin, outValor)) {
                return false;
            }
            // Limpiar \r final y posible BOM UTF-8 en Windows
            if (outValor.size() >= 3 &&
                static_cast<unsigned char>(outValor[0]) == 0xEF &&
                static_cast<unsigned char>(outValor[1]) == 0xBB &&
                static_cast<unsigned char>(outValor[2]) == 0xBF) {
                outValor.erase(0, 3);
            }
            while (!outValor.empty() && (outValor.back() == '\r' || outValor.back() == '\n' || outValor.back() == ' ' || outValor.back() == '\t')) {
                outValor.pop_back();
            }
            size_t inicio = 0;
            while (inicio < outValor.size() && (outValor[inicio] == ' ' || outValor[inicio] == '\t')) {
                ++inicio;
            }
            if (inicio > 0) {
                outValor.erase(0, inicio);
            }
            return true;
        }
    );

    if (!resultado.exito) {
        std::cerr << "\n[VM ERROR] " << resultado.error << std::endl;
        return 1;
    }

    std::cout << "\n[VM] Ejecucion finalizada (" << resultado.pasosEjecutados
              << " instrucciones ejecutadas)." << std::endl;
    return 0;
}
