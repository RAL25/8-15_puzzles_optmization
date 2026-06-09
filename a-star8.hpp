#pragma once
#include <iostream>
#include <vector>
#include <queue>
#include <unordered_set>
#include <cmath>
#include <chrono>
#include <algorithm>

// Representação do tabuleiro do 8-puzzle (vetor de 9 posições)
struct State {
    std::vector<int> board;
    int g, h;
    int zero_index; // Posição do número 0 (espaço vazio)
    
    int get_f() const { return g + h; }

    // Operador para a Fila de Prioridade ordenar do MENOR para o MAIOR f(n)
    bool operator>(const State& other) const {
        return this->get_f() > other.get_f();
    }
};

// Custom Hash para permitir o uso de std::vector no std::unordered_set (Closed List)
struct VectorHash {
    std::size_t operator()(const std::vector<int>& v) const {
        std::size_t hash = 0;
        for (int i : v) {
            hash ^= std::hash<int>()(i) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
        }
        return hash;
    }
};

// Estado objetivo final do 8-puzzle (conforme as instâncias)
const std::vector<int> GOAL = {1, 2, 3, 4, 5, 6, 7, 8, 0};

// Função para calcular a Distância de Manhattan (Heurística h(n))
int calculateManhattan(const std::vector<int>& board) {
    int distance = 0;
    for (int i = 0; i < 9; ++i) {
        int value = board[i];
        if (value != 0) {
            // Posição atual (x1, y1)
            int curr_x = i / 3;
            int curr_y = i % 3;
            // Posição objetivo (x2, y2) correspondente ao valor
            int target_idx = value - 1; 
            int target_x = target_idx / 3;
            int target_y = target_idx % 3;
            
            distance += std::abs(curr_x - target_x) + std::abs(curr_y - target_y);
        }
    }
    return distance;
}

// Retorna os índices vizinhos válidos para mover o espaço '0'
std::vector<int> getNeighbors(int zero_idx) {
    std::vector<int> neighbors;
    int r = zero_idx / 3;
    int c = zero_idx % 3;

    if (r > 0) neighbors.push_back(zero_idx - 3); // Cima
    if (r < 2) neighbors.push_back(zero_idx + 3); // Baixo
    if (c > 0) neighbors.push_back(zero_idx - 1); // Esquerda
    if (c < 2) neighbors.push_back(zero_idx + 1); // Direita

    return neighbors;
}

// Algoritmo A* principal
void solveAStar(const std::vector<int>& initial_board) {
    // Fila de prioridade (Open List) - menor f(n) no topo
    std::priority_queue<State, std::vector<State>, std::greater<State>> open_list;
    
    // Tabela hash para estados visitados (Closed List)
    std::unordered_set<std::vector<int>, VectorHash> closed_list;

    // Inicializa o estado inicial
    State start;
    start.board = initial_board;
    start.g = 0;
    start.h = calculateManhattan(initial_board);
    auto it = std::find(initial_board.begin(), initial_board.end(), 0);
    start.zero_index = std::distance(initial_board.begin(), it);

    open_list.push(start);
    
    unsigned long long states_evaluated = 0; // Contador exigido pelo professor
    auto start_time = std::chrono::high_resolution_clock::now();

    while (!open_list.empty()) {
        State current = open_list.top();
        open_list.pop();

        // Se já foi visitado por um caminho menor, ignora
        if (closed_list.count(current.board)) continue;
        
        // Marca como visitado e incrementa avaliação
        closed_list.insert(current.board);
        states_evaluated++; 

        // Verifica se alcançou o objetivo
        if (current.board == GOAL) {
            auto end_time = std::chrono::high_resolution_clock::now();
            std::chrono::duration<double, std::milli> duration = end_time - start_time;

            std::cout << "--- SOLUÇÃO ENCONTRADA ---" << std::endl;
            std::cout << "Custo Ótimo (Movimentos): " << current.g << std::endl; 
            std::cout << "Estados Avaliados: " << states_evaluated << std::endl; 
            std::cout << "Tempo de Execucao: " << duration.count() << " ms" << std::endl; 
            return;
        }

        // Expande os nós vizinhos gerando novos estados válidos
        for (int next_zero : getNeighbors(current.zero_index)) {
            State next_state = current;
            
            // Realiza o movimento trocando o '0' de posição
            std::swap(next_state.board[current.zero_index], next_state.board[next_zero]);
            
            if (closed_list.count(next_state.board) == 0) {
                next_state.g = current.g + 1;
                next_state.h = calculateManhattan(next_state.board);
                next_state.zero_index = next_zero;
                
                open_list.push(next_state);
            }
        }
    }
    std::cout << "Nao foi possivel encontrar uma solucao." << std::endl;
}

// int main() {
//     // Exemplo de instância simples do 8-puzzle (equivalente às do arquivo txt)
//     // 1 0 7 5 2 4 3 8 6 (Retirado das instâncias fornecidas)
//     std::vector<int> initial_instance = {1, 0, 7, 5, 2, 4, 3, 8, 6}; 

//     solveAStar(initial_instance);

//     return 0;
// }