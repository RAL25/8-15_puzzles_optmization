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
            string board_str = "[";
            const auto& board = sol.getBoard();

            for (size_t i = 0; i < board.size(); ++i) {
                board_str += to_string(board[i]);
                if (i < board.size() - 1) {
                    board_str += " "; // Adiciona um separador entre os números
                }
            }
            board_str += "]";

            file << board_str << ";"
                << sol.getOptimalCost() << ";"
                << sol.getStatesEvaluated() << ";"
                << sol.getExecutionTimeMs() << "\n";
        }

        file.close();
        cout << "Relatorio CSV exportado com sucesso: " << filename << endl;
    }
};