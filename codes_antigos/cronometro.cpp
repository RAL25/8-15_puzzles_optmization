#include <iostream>
#include <chrono>
#include <thread>
#include <iomanip>

// Função para limpar a linha do terminal (funciona em Windows, Linux e Mac)
void limparLinha() {
    std::cout << "\r" << std::flush;
}

int main() {
    int horas = 0;
    int minutos = 0;
    int segundos = 0;

    std::cout << "Cronometro iniciado! Pressione Ctrl+C para parar.\n\n";

    while (true) {
        // Exibe o tempo formatado como 00:00:00
        limparLinha();
        std::cout << std::setfill('0') << std::setw(2) << horas << ":"
                  << std::setfill('0') << std::setw(2) << minutos << ":"
                  << std::setfill('0') << std::setw(2) << segundos << std::flush;

        // Espera exatamente 1 segundo
        std::this_thread::sleep_for(std::chrono::seconds(1));

        // Lógica de incremento do tempo
        segundos++;
        if (segundos == 60) {
            segundos = 0;
            minutos++;
            if (minutos == 60) {
                minutos = 0;
                horas++;
            }
        }
    }

    return 0;
}
