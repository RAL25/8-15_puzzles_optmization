#pragma once
#include <iostream>
#include <vector>
#include <queue>
#include <unordered_set>
#include <cmath>
#include <chrono>
#include <algorithm>
#include <memory>

#include "State.hpp"
#include "Heuristics.hpp"
#include "Instance.hpp"
#include "Solution.hpp"

using namespace std;

template <int N>
class AStartSolver {
private:
    vector<int> GOAL;
    unsigned long long states_evaluated;
    double execution_time_ms;
    int optimal_cost;

public:
    AStartSolver(const vector<int>& goal) : GOAL(goal), states_evaluated(0), execution_time_ms(0), optimal_cost(-1) {}
    unsigned long long getStatesEvaluated() const { return states_evaluated; }
    double getExecutionTime() const { return execution_time_ms; }
    int getOptimalCost() const { return optimal_cost; }

    void printPath(shared_ptr<State> endState) const {
        vector<vector<int>> path;
        shared_ptr<State> current = endState;

        while (current != nullptr) {
            path.push_back(current->board);
            current = current->parent;
        }

        reverse(path.begin(), path.end());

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

        vector<int> initialBoard = instance.getBoard();
        int zeroIdxInitial = -1;

        for (size_t i = 0; i < initialBoard.size(); i++) {
            if (initialBoard[i] == 0) {
                zeroIdxInitial = i;
                break;
            }
        }

        // Fila de prioridade (Open List) - menor f(n) no topo
        priority_queue<shared_ptr<State>, vector<shared_ptr<State>>, CompareNode> open_list;
        unordered_set<vector<int>, VectorHash> closed_list;

        int initialHeuristic = calculateManhattan<N>(initialBoard);
        auto startState = make_shared<State>(initialBoard, 0, initialHeuristic, zeroIdxInitial, nullptr);
        open_list.push(startState);

        auto start_time = chrono::high_resolution_clock::now();

        while (!open_list.empty()) {
            auto current = open_list.top();
            open_list.pop();

            // Se já foi visitado por um caminho menor, ignora
            if (closed_list.count(current->board)) continue;

            // Marca como visitado
            closed_list.insert(current->board);
            states_evaluated++;

            // Verifica se alcançou o objetivo
            if (current->board == GOAL) {
                auto end_time = chrono::high_resolution_clock::now();
                chrono::duration<double, milli> duration = end_time - start_time;
                execution_time_ms = duration.count();
                optimal_cost = current->currentCost;

                cout << "--- SOLUÇÃO ENCONTRADA ---" << endl;
                cout << "Custo Ótimo (Movimentos): " << current->currentCost << endl;
                cout << "Estados Avaliados: " << states_evaluated << endl;
                cout << "Tempo de Execucao: " << duration.count() << " ms" << endl;

                printPath(current);
                return Solution(initialBoard, current->board, current->currentCost, states_evaluated, execution_time_ms);
            }

            // Expande os nós vizinhos gerando novos estados válidos
            vector<int> neighbors = getNeighbors<N>(current->zero_idx);

            for (int next_zero : neighbors) {
                vector<int> next_state = current->board;

                // Realiza o movimento
                swap(next_state[current->zero_idx], next_state[next_zero]);

                if (closed_list.count(next_state)) continue;

                int new_current_cost = current->currentCost + 1;
                int new_heuristic_cost = calculateManhattan<N>(next_state);

                auto nextStatePtr = make_shared<State>(next_state, new_current_cost, new_heuristic_cost, next_zero, current);
                open_list.push(nextStatePtr);
            }
        }

        cout << "Nao foi possivel encontrar uma solucao." << endl;
        return Solution(initialBoard, {}, -1, 0, 0.0);
    }
};