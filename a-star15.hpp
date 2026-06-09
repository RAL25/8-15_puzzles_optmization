#include <iostream>
#include <vector>
#include <queue>
#include <unordered_set>
#include <cmath>
#include <chrono>
#include <algorithm>

// Para o 15-puzzle, a grade é 4x4 (16 elementos)
const int GRID_SIZE = 4;
const int BOARD_SIZE = GRID_SIZE * GRID_SIZE;

struct State {
    std::vector<int> board;
    int g, h;
    int zero_index;
    
    int get_f() const { return g + h; }

    // Ordenação da Fila de Prioridade (menor f(n) primeiro)
    bool operator>(const State& other) const {
        return this->get_f() > other.get_f();
    }
};

// Hash customizado para std::vector
struct VectorHash {
    std::size_t operator()(const std::vector<int>& v) const {
        std::size_t hash = 0;
        for (int i : v) {
            hash ^= std::hash<int>()(i) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
        }
        return hash;
    }
};

// Estado objetivo para o 15-puzzle: {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0}
const std::vector<int> GOAL = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0};

// Cálculo da Distância de Manhattan adaptada para 4x4
int calculateManhattan(const std::vector<int>& board) {
    int distance = 0;
    for (int i = 0; i < BOARD_SIZE; ++i) {
        int value = board[i];
        if (value != 0) {
            // Posição atual na grade 4x4
            int curr_x = i / GRID_SIZE;
            int curr_y = i % GRID_SIZE;
            
            // Posição que a peça deveria estar no objetivo
            int target_idx = value - 1; 
            int target_x = target_idx / GRID_SIZE;
            int target_y = target_idx % GRID_SIZE;
            
            distance += std::abs(curr_x - target_x) + std::abs(curr_y - target_y);
        }
    }
    return distance;
}

// Geração de vizinhos válidos para a grade 4x4
std::vector<int> getNeighbors(int zero_idx) {
    std::vector<int> neighbors;
    int r = zero_idx / GRID_SIZE;
    int c = zero_idx % GRID_SIZE;

    if (r > 0) neighbors.push_back(zero_idx - GRID_SIZE); // Cima
    if (r < GRID_SIZE - 1) neighbors.push_back(zero_idx + GRID_SIZE); // Baixo
    if (c > 0) neighbors.push_back(zero_idx - 1); // Esquerda
    if (c < GRID_SIZE - 1) neighbors.push_back(zero_idx + 1); // Direita

    return neighbors;
}

// Algoritmo A* principal
void solveAStar(const std::vector<int>& initial_board) {
    std::priority_queue<State, std::vector<State>, std::greater<State>> open_list;
    std::unordered_set<std::vector<int>, VectorHash> closed_list;

    State start;
    start.board = initial_board;
    start.g = 0;
    start.h = calculateManhattan(initial_board);
    auto it = std::find(initial_board.begin(), initial_board.end(), 0);
    start.zero_index = std::distance(initial_board.begin(), it);

    open_list.push(start);
    
    unsigned long long states_evaluated = 0;
    auto start_time = std::chrono::high_resolution_clock::now();

    while (!open_list.empty()) {
        State current = open_list.top();
        open_list.pop();

        if (closed_list.count(current.board)) continue;
        
        closed_list.insert(current.board);
        states_evaluated++;

        if (current.board == GOAL) {
            auto end_time = std::chrono::high_resolution_clock::now();
            std::chrono::duration<double, std::milli> duration = end_time - start_time;

            std::cout << "--- SOLUÇÃO ENCONTRADA (15-PUZZLE) ---" << std::endl;
            std::cout << "Custo Ótimo (Movimentos): " << current.g << std::endl;
            std::cout << "Estados Avaliados: " << states_evaluated << std::endl;
            std::cout << "Tempo de Execucao: " << duration.count() << " ms" << std::endl;
            return;
        }

        for (int next_zero : getNeighbors(current.zero_index)) {
            State next_state = current;
            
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

void solve() {
    // Exemplo de instância do arquivo "15puzzle_instances.txt"
    // Linha de exemplo: 14 13 15 7 11 12 9 5 6 0 2 1 4 8 10 3
    std::vector<int> initial_instance = {14, 13, 15, 7, 11, 12, 9, 5, 6, 0, 2, 1, 4, 8, 10, 3};

    std::cout << "Executando A* para o 15-puzzle..." << std::endl;
    solveAStar(initial_instance);

}