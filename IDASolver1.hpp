#pragma once
#include <iostream>
#include <vector>
#include <cmath>
#include <chrono>
#include <algorithm>

#include "Heuristics.hpp"
#include "Instance.hpp"
#include "Solution.hpp"

using namespace std;

template <int N>
class IDASolver {
private:
    vector<int> GOAL;
    unsigned long long states_evaluated;
    double execution_time_ms;
    int optimal_cost;
    
    // Flag para identificar quando a solução foi encontrada
    const int FOUND = -1;

    // Função recursiva de Busca em Profundidade Limitada (DFS)
    int search(vector<int>& current_board, int g, int bound, int zero_idx, int prev_zero_idx, vector<vector<int>>& path) {
        
        int h = calculateManhattan<N>(current_board); // Já inclui Conflito Linear
        int f = g + h;

        // Se o custo estimado ultrapassar o limite atual, retorna este custo para ser o novo limite
        if (f > bound) {
            return f;
        }

        // Se encontrou o objetivo, sinaliza com a flag FOUND
        if (current_board == GOAL) {
            return FOUND;
        }

        int min_bound = INT32_MAX;
        vector<int> neighbors = getNeighbors<N>(zero_idx);

        for (int next_zero : neighbors) {
            // OTIMIZAÇÃO CRÍTICA: Não desfazer o movimento que acabou de ser feito (evita loops imediatos de tamanho 2)
            if (next_zero == prev_zero_idx) continue;

            // Faz o movimento
            swap(current_board[zero_idx], current_board[next_zero]);
            states_evaluated++;

            // Adiciona ao caminho para poder imprimir a solução depois
            path.push_back(current_board);

            // Chama a recursão para o próximo nível
            int t = search(current_board, g + 1, bound, next_zero, zero_idx, path);

            if (t == FOUND) {
                return FOUND;
            }

            if (t < min_bound) {
                min_bound = t;
            }

            // Backtracking: desfaz o movimento e remove do caminho
            path.pop_back();
            swap(current_board[zero_idx], current_board[next_zero]);
        }

        return min_bound;
    }

public:
    IDASolver(const vector<int>& goal) : GOAL(goal), states_evaluated(0), execution_time_ms(0), optimal_cost(-1) {}

    void printPath(const vector<vector<int>>& path) const {
        cout << "\n--- SEQUENCIA DE MOVIMENTOS ---" << endl;
        for (size_t passo = 0; passo < path.size(); ++passo) {
            cout << "Passo " << passo << ": " << endl;

            for (int i = 0; i < N * N; ++i) {
                cout << path[passo][i] << " ";
                if ((i + 1) % N == 0) {
                    cout << endl;
                }
            }
        }
        cout << "-------------------------------\n" << endl;
    }

    Solution solve(const Instance<N>& instance) {
        states_evaluated = 0;
        execution_time_ms = 0.0;
        optimal_cost = -1;

        vector<int> current_board = instance.getBoard();
        vector<int> initial_board = current_board;
        
        int zero_idx = -1;
        for (size_t i = 0; i < current_board.size(); i++) {
            if (current_board[i] == 0) {
                zero_idx = i;
                break;
            }
        }

        // O limite inicial é a heurística do estado inicial
        int bound = calculateManhattan<N>(current_board);
        
        vector<vector<int>> path;
        path.push_back(current_board); // O caminho começa com o tabuleiro inicial

        auto start_time = chrono::high_resolution_clock::now();

        // Loop principal do Iterative Deepening
        while (true) {
            int t = search(current_board, 0, bound, zero_idx, -1, path);
            
            if (t == FOUND) {
                auto end_time = chrono::high_resolution_clock::now();
                chrono::duration<double, milli> duration = end_time - start_time;
                execution_time_ms = duration.count();
                optimal_cost = path.size() - 1; // O custo é o número de transições (tamanho do caminho - 1)

                cout << "--- SOLUÇÃO ENCONTRADA (IDA*) ---" << endl;
                cout << "Custo Ótimo (Movimentos): " << optimal_cost << endl;
                cout << "Estados Avaliados: " << states_evaluated << endl;
                cout << "Tempo de Execucao: " << execution_time_ms << " ms" << endl;

                printPath(path);
                return Solution(initial_board, GOAL, optimal_cost, states_evaluated, execution_time_ms);
            }
            
            // Se a busca esgotar sem achar (impossível se tiver solução), previne loop infinito
            if (t == INT32_MAX) {
                cout << "Nao foi possivel encontrar uma solucao." << endl;
                return Solution(initial_board, {}, -1, states_evaluated, 0.0);
            }

            // O novo limite passa a ser o menor 'f' que excedeu o limite anterior
            bound = t; 
        }
    }
};