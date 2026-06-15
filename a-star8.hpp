#pragma once
#include <iostream>
#include <vector>
#include <queue>
#include <unordered_set>
#include <cmath>
#include <chrono>
#include <algorithm>
#include <set>
#include <memory>

using namespace std;

struct State {
    vector<int> board;
    int currentCost, heuristicCost;
    int zero_idx;
    shared_ptr<State> parent;

    int get_totalCost() const { return currentCost + heuristicCost; }

    State(vector<int> board, int currentCost, int heuristicCost, int zero_index, shared_ptr<State> parent = nullptr) :
        board(board), currentCost(currentCost), heuristicCost(heuristicCost), zero_idx(zero_index), parent(parent) {
    }
};

struct CompareNode {
    bool operator()(const shared_ptr<State>& a, const shared_ptr<State>& b) const {
        return a->get_totalCost() > b->get_totalCost();
    }
};

// Função para calcular a Distância de Manhattan (Heurística h(n))
int calculateManhattan(const vector<int>& board) {
    int distance = 0;
    for (int i = 0; i < 9; ++i) {
        int value = board[i];
        if (value != 0) {
            // Posição atual (x1, y1)
            int curr_x = i / 3;
            int curr_y = i % 3;
            int target_idx = value - 1;
            int target_x = target_idx / 3;
            int target_y = target_idx % 3;

            distance += abs(curr_x - target_x) + abs(curr_y - target_y);
        }
    }
    return distance;
}

struct VectorHash {
    size_t operator()(const vector<int>& board) const {
        size_t hash_value = 0;
        for (int x : board) {
            hash_value ^= hash<int>()(x) + 0x9e3779b9 + (hash_value << 6) + (hash_value >> 2);
        }
        return hash_value;
    }
};

// Retorna os índices vizinhos válidos para mover o espaço '0'
vector<int> getNeighbors(int zero_idx) {
    vector<int> neighbors;
    int r = zero_idx / 3;
    int c = zero_idx % 3;

    if (r > 0) neighbors.push_back(zero_idx - 3); // Cima
    if (r < 2) neighbors.push_back(zero_idx + 3); // Baixo
    if (c > 0) neighbors.push_back(zero_idx - 1); // Esquerda
    if (c < 2) neighbors.push_back(zero_idx + 1); // Direita

    return neighbors;
}

// Algoritmo A* principal
void solveAStar(const Instance& instance, const vector<int>& GOAL) {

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

    int initialHeuristic = calculateManhattan(initialBoard);
    auto startState = make_shared<State>(initialBoard, 0, initialHeuristic, zeroIdxInitial, nullptr);
    open_list.push(startState);

    unsigned long long states_evaluated = 0;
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

            cout << "--- SOLUÇÃO ENCONTRADA ---" << endl;
            cout << "Custo Ótimo (Movimentos): " << current->currentCost << endl;
            cout << "Estados Avaliados: " << states_evaluated << endl;
            cout << "Tempo de Execucao: " << duration.count() << " ms" << endl;
            return;
        }

        // Expande os nós vizinhos gerando novos estados válidos
        vector<int> neighbors = getNeighbors(current->zero_idx);

        for (int next_zero : neighbors) {
            vector<int> next_state = current->board;

            // Realiza o movimento
            swap(next_state[current->zero_idx], next_state[next_zero]);

            if (closed_list.count(next_state)) continue;

            int new_current_cost = current->currentCost + 1;
            int new_heuristic_cost = calculateManhattan(next_state);

            auto nextStatePtr = make_shared<State>(next_state, new_current_cost, new_heuristic_cost, next_zero, current);
            open_list.push(nextStatePtr);
        }
    }

    cout << "Nao foi possivel encontrar uma solucao." << endl;
}