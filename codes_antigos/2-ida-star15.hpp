// ida-star 15 puzzle com WALKING DISTANCE
#pragma once
#include <iostream>
#include <vector>
#include <cmath>
#include <chrono>
#include <algorithm>
#include <limits>
#include <unordered_map>
#include <queue>
#include <cstdint>

// Configurações do 15-puzzle (Grade 4x4)
const int GRID_SIZE = 4;
const int BOARD_SIZE = GRID_SIZE * GRID_SIZE;
const std::vector<int> GOAL = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0};
const int INF = std::numeric_limits<int>::max();

// Variáveis globais para métricas e controle
unsigned long long states_evaluated = 0;
std::vector<std::vector<int>> solution_path;

// ==============================================================================
// HEURÍSTICA DE NÍVEL 3: WALKING DISTANCE (PATTERN DATABASE EM MEMÓRIA)
// ==============================================================================

// Tabela Hash global para guardar as distâncias pré-computadas
std::unordered_map<uint64_t, uint8_t> wd_table;

// Função auxiliar: Empacota a matriz de configuração (C) e a linha/coluna do espaço vazio (b) num inteiro de 64 bits
inline uint64_t packWD(const int C[4][4], int b) {
    uint64_t key = 0;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            key = (key << 3) | C[i][j]; // Cada célula precisa de no máximo 3 bits (valores de 0 a 4)
        }
    }
    key = (key << 2) | b; // A posição do vazio precisa de 2 bits (valores de 0 a 3)
    return key;
}

// Função auxiliar: Desempacota o inteiro de 64 bits de volta para a matriz e variável b
inline void unpackWD(uint64_t key, int C[4][4], int& b) {
    b = key & 3;
    key >>= 2;
    for (int i = 3; i >= 0; --i) {
        for (int j = 3; j >= 0; --j) {
            C[i][j] = key & 7;
            key >>= 3;
        }
    }
}

// Pré-computa o Banco de Dados de Padrões (BFS partindo do estado objetivo)
void precomputeWD() {
    if (!wd_table.empty()) return; // Já foi computada

    std::cout << "Pré-computando Pattern Database (Walking Distance)... " << std::flush;
    auto start_wd = std::chrono::high_resolution_clock::now();

    // Estado Objetivo (Abstrato para Linhas/Colunas)
    int C[4][4] = {0};
    C[0][0] = 4; C[1][1] = 4; C[2][2] = 4; C[3][3] = 3;
    int b = 3; // O vazio está na última linha/coluna

    uint64_t start_key = packWD(C, b);
    wd_table[start_key] = 0;

    std::queue<uint64_t> q;
    q.push(start_key);

    while (!q.empty()) {
        uint64_t current_key = q.front();
        q.pop();

        uint8_t dist = wd_table[current_key];
        int curr_C[4][4];
        int curr_b;
        unpackWD(current_key, curr_C, curr_b);

        // Define os vizinhos válidos para mover o espaço vazio (cima/baixo ou esquerda/direita abstraído)
        std::vector<int> next_bs;
        if (curr_b > 0) next_bs.push_back(curr_b - 1);
        if (curr_b < 3) next_bs.push_back(curr_b + 1);

        for (int next_b : next_bs) {
            // Tentamos trocar uma peça da linha 'next_b' para a linha do vazio 'curr_b'
            for (int k = 0; k < 4; ++k) {
                if (curr_C[next_b][k] > 0) { // Se existe uma peça com destino 'k' nesta linha
                    curr_C[next_b][k]--;     // Remove a peça da linha antiga
                    curr_C[curr_b][k]++;     // Move a peça para a linha do vazio

                    uint64_t next_key = packWD(curr_C, next_b);
                    
                    if (wd_table.find(next_key) == wd_table.end()) {
                        wd_table[next_key] = dist + 1;
                        q.push(next_key);
                    }

                    // Backtracking (desfaz o movimento para testar a próxima combinação)
                    curr_C[next_b][k]++;
                    curr_C[curr_b][k]--;
                }
            }
        }
    }
    
    auto end_wd = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> duration = end_wd - start_wd;
    std::cout << "OK! (" << wd_table.size() << " estados em " << duration.count() << " ms)\n\n";
}

// Cálculo super-rápido da heurística usando as tabelas pré-computadas (O(1))
int calculateHeuristic(const std::vector<int>& board) {
    int row_C[4][4] = {0};
    int col_C[4][4] = {0};
    int row_b = 0, col_b = 0;

    for (int i = 0; i < 16; ++i) {
        int val = board[i];
        int curr_r = i / 4;
        int curr_c = i % 4;

        if (val == 0) {
            row_b = curr_r;
            col_b = curr_c;
        } else {
            int target_r = (val - 1) / 4;
            int target_c = (val - 1) % 4;
            row_C[curr_r][target_r]++;
            col_C[curr_c][target_c]++;
        }
    }

    uint64_t row_key = packWD(row_C, row_b);
    uint64_t col_key = packWD(col_C, col_b);

    // O custo total é a soma da penalidade de linhas e colunas
    return wd_table[row_key] + wd_table[col_key];
}

// ==============================================================================

// Função de busca em profundidade (DFS) do IDA*
int search(std::vector<int>& board, int zero_index, int g, int bound, int prev_zero) {
    states_evaluated++;
    
    int h = calculateHeuristic(board);
    int f = g + h;
    
    // Poda
    if (f > bound) return f;
    
    // Objetivo encontrado!
    if (board == GOAL) return -1; 

    int min_over_bound = INF;

    int r = zero_index / GRID_SIZE;
    int c = zero_index % GRID_SIZE;

    int dRow[] = {-1, 1, 0, 0};
    int dCol[] = {0, 0, -1, 1};

    for (int i = 0; i < 4; ++i) {
        int next_r = r + dRow[i];
        int next_c = c + dCol[i];

        if (next_r >= 0 && next_r < GRID_SIZE && next_c >= 0 && next_c < GRID_SIZE) {
            int next_zero = next_r * GRID_SIZE + next_c;

            if (next_zero == prev_zero) continue;

            std::swap(board[zero_index], board[next_zero]);

            int t = search(board, next_zero, g + 1, bound, zero_index);

            if (t == -1) {
                solution_path.push_back(board);
                return -1;
            }

            if (t < min_over_bound) {
                min_over_bound = t;
            }

            std::swap(board[zero_index], board[next_zero]);
        }
    }
    return min_over_bound;
}

void printBoard(const std::vector<int>& board) {
    for (int i = 0; i < BOARD_SIZE; ++i) {
        if (board[i] == 0) std::cout << "[  ] ";
        else {
            if (board[i] < 10) std::cout << "[ " << board[i] << "] ";
            else std::cout << "[" << board[i] << "] ";
        }
        if ((i + 1) % GRID_SIZE == 0) std::cout << "\n";
    }
    std::cout << "---------------------\n";
}

void solveIDAStar(const std::vector<int>& initial_board) {
    // Garante que o banco de padrões está gerado na memória antes de buscar
    precomputeWD();

    states_evaluated = 0;
    solution_path.clear();

    auto it = std::find(initial_board.begin(), initial_board.end(), 0);
    int zero_index = std::distance(initial_board.begin(), it);

    int bound = calculateHeuristic(initial_board);
    std::vector<int> board = initial_board;

    auto start_time = std::chrono::high_resolution_clock::now();

    while (true) {
        int t = search(board, zero_index, 0, bound, -1);

        if (t == -1) { 
            auto end_time = std::chrono::high_resolution_clock::now();
            std::chrono::duration<double, std::milli> duration = end_time - start_time;

            solution_path.push_back(initial_board);
            std::reverse(solution_path.begin(), solution_path.end());

            std::cout << "\r=== SOLUÇÃO ENCONTRADA COM IDA* (WALKING DISTANCE) ===\n";
            std::cout << "Custo Ótimo (Movimentos): " << solution_path.size() - 1 << "\n";
            std::cout << "Estados Avaliados: " << states_evaluated << "\n";
            std::cout << "Tempo de Execução: " << duration.count() << " ms\n\n";

            return;
        }

        if (t == INF) {
            std::cout << "\nO tabuleiro não possui solução.\n";
            return;
        }

        bound = t;
    }
}

void solve() {
    std::vector<int> initial_instance = {1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 10, 12, 13, 14, 11, 15};
    std::cout << "Tabuleiro Inicial:\n";
    printBoard(initial_instance);
    solveIDAStar(initial_instance);
}