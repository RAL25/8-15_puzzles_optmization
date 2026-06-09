#pragma once
#include <iostream>
#include <vector>
#include <cmath>
#include <chrono>
#include <algorithm>
#include <limits>

// Configurações do 15-puzzle (Grade 4x4)
const int GRID_SIZE = 4;
const int BOARD_SIZE = GRID_SIZE * GRID_SIZE;
const std::vector<int> GOAL = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0};
const int INF = std::numeric_limits<int>::max();

// Variáveis globais para métricas e controle exigidos pelo projeto
unsigned long long states_evaluated = 0;
std::vector<std::vector<int>> solution_path;

// Função Heurística: Distância de Manhattan para a grade 4x4
/*
int calculateManhattan(const std::vector<int>& board) {
    int distance = 0;
    for (int i = 0; i < BOARD_SIZE; ++i) {
        int value = board[i];
        if (value != 0) {
            int curr_x = i / GRID_SIZE;
            int curr_y = i % GRID_SIZE;
            
            int target_idx = value - 1; 
            int target_x = target_idx / GRID_SIZE;
            int target_y = target_idx % GRID_SIZE;
            
            distance += std::abs(curr_x - target_x) + std::abs(curr_y - target_y);
        }
    }
    return distance;
}
*/
// Função Heurística Avançada: Manhattan + Conflito Linear (Linear Conflict)
int calculateHeuristic(const std::vector<int>& board) {
    int distance = 0;

    // 1. Distância de Manhattan Tradicional
    for (int i = 0; i < BOARD_SIZE; ++i) {
        int value = board[i];
        if (value != 0) {
            int curr_x = i / GRID_SIZE;
            int curr_y = i % GRID_SIZE;
            int target_idx = value - 1; 
            int target_x = target_idx / GRID_SIZE;
            int target_y = target_idx % GRID_SIZE;
            distance += std::abs(curr_x - target_x) + std::abs(curr_y - target_y);
        }
    }

    // 2. Conflito Linear nas Linhas
    for (int r = 0; r < GRID_SIZE; ++r) {
        for (int c1 = 0; c1 < GRID_SIZE; ++c1) {
            int idx1 = r * GRID_SIZE + c1;
            int val1 = board[idx1];
            if (val1 == 0) continue;
            
            // Verifica se a peça val1 pertence a esta linha r no objetivo
            if ((val1 - 1) / GRID_SIZE != r) continue;

            for (int c2 = c1 + 1; c2 < GRID_SIZE; ++c2) {
                int idx2 = r * GRID_SIZE + c2;
                int val2 = board[idx2];
                if (val2 == 0) continue;

                // Verifica se a peça val2 também pertence a esta linha r no objetivo
                if ((val2 - 1) / GRID_SIZE != r) continue;

                // Se a peça val1 está à esquerda de val2, mas no objetivo ela deveria estar à direita
                int target_c1 = (val1 - 1) % GRID_SIZE;
                int target_c2 = (val2 - 1) % GRID_SIZE;
                if (target_c1 > target_c2) {
                    distance += 2; // Adiciona a penalidade de desvio
                }
            }
        }
    }

    // 3. Conflito Linear nas Colunas
    for (int c = 0; c < GRID_SIZE; ++c) {
        for (int r1 = 0; r1 < GRID_SIZE; ++r1) {
            int idx1 = r1 * GRID_SIZE + c;
            int val1 = board[idx1];
            if (val1 == 0) continue;

            // Verifica se a peça val1 pertence a esta coluna c no objetivo
            if ((val1 - 1) % GRID_SIZE != c) continue;

            for (int r2 = r1 + 1; r2 < GRID_SIZE; ++r2) {
                int idx2 = r2 * GRID_SIZE + c;
                int val2 = board[idx2];
                if (val2 == 0) continue;

                // Verifica se a peça val2 também pertence a esta coluna c no objetivo
                if ((val2 - 1) % GRID_SIZE != c) continue;

                // Se a peça val1 está acima de val2, mas no objetivo deveria estar abaixo
                int target_r1 = (val1 - 1) / GRID_SIZE;
                int target_r2 = (val2 - 1) / GRID_SIZE;
                if (target_r1 > target_r2) {
                    distance += 2; // Adiciona a penalidade de desvio
                }
            }
        }
    }

    return distance;
}

// Função de busca em profundidade (DFS) do IDA*
int search(std::vector<int>& board, int zero_index, int g, int bound, int prev_zero) {
    states_evaluated++;
    
    int h = calculateHeuristic(board);
    int f = g + h;
    
    // Poda: se o custo estimado atual ultrapassar o limite (bound), interrompe esta ramificação
    if (f > bound) return f;
    
    // Objetivo encontrado! Sinaliza retornando -1
    if (board == GOAL) return -1; 

    int min_over_bound = INF;

    // Coordenadas do espaço vazio (0)
    int r = zero_index / GRID_SIZE;
    int c = zero_index % GRID_SIZE;

    // Vetores de direção para movimentos: Cima, Baixo, Esquerda, Direita
    int dRow[] = {-1, 1, 0, 0};
    int dCol[] = {0, 0, -1, 1};

    for (int i = 0; i < 4; ++i) {
        int next_r = r + dRow[i];
        int next_c = c + dCol[i];

        // Verifica os limites da grade 4x4
        if (next_r >= 0 && next_r < GRID_SIZE && next_c >= 0 && next_c < GRID_SIZE) {
            int next_zero = next_r * GRID_SIZE + next_c;

            // OTIMIZAÇÃO CRUCIAL: Evita voltar imediatamente para a posição anterior (pai)
            if (next_zero == prev_zero) continue;

            // Realiza o movimento (Troca)
            std::swap(board[zero_index], board[next_zero]);

            // Chamada recursiva para o próximo nível
            int t = search(board, next_zero, g + 1, bound, zero_index);

            // Se a solução foi encontrada por este caminho
            if (t == -1) {
                // Guarda o estado atual para reconstruir o passo a passo de forma linear
                solution_path.push_back(board);
                return -1;
            }

            // Se não encontrou, armazena o menor custo que estourou o limite para o próximo ciclo
            if (t < min_over_bound) {
                min_over_bound = t;
            }

            // Desfaz o movimento (Backtracking) para testar a próxima direção
            std::swap(board[zero_index], board[next_zero]);
        }
    }
    return min_over_bound;
}

// Função para formatar a impressão do tabuleiro na tela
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

// Função principal que gerencia os ciclos de aumento do limite (bound)
void solveIDAStar(const std::vector<int>& initial_board) {
    states_evaluated = 0;
    solution_path.clear();

    // Encontra a posição inicial do '0'
    auto it = std::find(initial_board.begin(), initial_board.end(), 0);
    int zero_index = std::distance(initial_board.begin(), it);

    // O limite inicial é a própria distância de Manhattan do estado inicial
    int bound = calculateHeuristic(initial_board);
    std::vector<int> board = initial_board;

    auto start_time = std::chrono::high_resolution_clock::now();

    while (true) {
        int t = search(board, zero_index, 0, bound, -1);

        if (t == -1) { // Solução ótima encontrada!
            auto end_time = std::chrono::high_resolution_clock::now();
            std::chrono::duration<double, std::milli> duration = end_time - start_time;

            // Insere o estado inicial e inverte o vetor (pois a recursão guarda de trás para frente)
            solution_path.push_back(initial_board);
            std::reverse(solution_path.begin(), solution_path.end());

            std::cout << "=== SOLUÇÃO ENCONTRADA COM IDA* (15-PUZZLE) ===\n";
            std::cout << "Custo Ótimo (Movimentos): " << solution_path.size() - 1 << "\n";
            std::cout << "Estados Avaliados: " << states_evaluated << "\n";
            std::cout << "Tempo de Execução: " << duration.count() << " ms\n\n";

            // // Exibição passo a passo exigida pelo professor
            // bool SHOW_STEP_BY_STEP = true; 
            // if (SHOW_STEP_BY_STEP) {
            //     std::cout << "Exibindo o passo a passo dos movimentos:\n\n";
            //     for (size_t i = 0; i < solution_path.size(); ++i) {
            //         std::cout << "Passo " << i << ":\n";
            //         printBoard(solution_path[i]);
            //     }
            // }
            return;
        }

        if (t == INF) {
            std::cout << "O tabuleiro não possui solução.\n";
            return;
        }

        // Incrementa o limite para o menor valor que superou o corte na iteração anterior
        bound = t;
    }
}

void solve() {
    // Instância adaptada para testes rápidos.
    // Dica: Instâncias muito distantes do objetivo podem demorar alguns segundos rodando.
    std::vector<int> initial_instance = {1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 10, 12, 13, 14, 11, 15};

    std::cout << "Tabuleiro Inicial:\n";
    printBoard(initial_instance);

    std::cout << "Executando IDA*...\n";
    solveIDAStar(initial_instance);

}