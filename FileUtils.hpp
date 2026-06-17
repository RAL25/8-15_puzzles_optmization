#pragma once
#include <iostream>
#include <fstream>
#include <vector>
#include <string>

#include "Solution.hpp"

using namespace std;

class FileUtils {
public:
    static void exportToCSV(const string& filename, const vector<Solution>& solutions) {
        ofstream file(filename);

        if (!file.is_open()) {
            cout << "Erro ao criar o arquivo CSV: " << filename << endl;
            return;
        }

        file << "Instance;Optimal_Cost;States_Evaluated;Time_MS\n";

        // Escreve os dados de cada solução lida
        for (const auto& sol : solutions) {
            string initial_board_str = "[";
            const auto& initial_board = sol.getInitialBoard();

            for (size_t i = 0; i < initial_board.size(); ++i) {
                initial_board_str += to_string(initial_board[i]);
                if (i < initial_board.size() - 1) {
                    initial_board_str += " "; // Adiciona um separador entre os números
                }
            }
            initial_board_str += "]";

            file << initial_board_str << ";"
                << sol.getOptimalCost() << ";"
                << sol.getStatesEvaluated() << ";"
                << sol.getExecutionTimeMs() << "\n";
        }

        file.close();
        cout << "Relatorio CSV exportado com sucesso: " << filename << endl;
    }
};