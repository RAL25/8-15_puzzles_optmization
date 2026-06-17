#pragma once
#include <iostream>
#include <vector>
#include <array>
#include <cmath>
#include <chrono>
#include <algorithm>
#include <unordered_map>
#include <climits>

#include "Heuristics.hpp"
#include "Instance.hpp"
#include "Solution.hpp"

#include <random>
#include <cstdint>

uint64_t zobrist_table[16][16]; // [peça][posição]
// Global
int dist_map[16][4][4]; // [peça][linha][coluna]

void init_zobrist() {
    mt19937_64 rng(1337);
    for (int p = 0; p < 16; ++p)
        for (int pos = 0; pos < 16; ++pos)
            zobrist_table[p][pos] = rng();
}

using namespace std;


template <int N>
class IDASolverOtimizado {
private:
    // Tabela de Transposição: armazena a menor profundidade (g) vista para aquele hash
    unordered_map<uint64_t, int> transposition_table;
    
    // Função para calcular o hash inicial de um tabuleiro
    uint64_t compute_initial_hash(const vector<int>& board) {
        uint64_t h = 0;
        for (int i = 0; i < N*N; ++i) {
            h ^= zobrist_table[board[i]][i];
        }
        return h;
    }

    vector<int> GOAL;
    unsigned long long states_evaluated;
    double execution_time_ms;
    int optimal_cost;
    const int FOUND = -1;

    // ------------------------------------------------------------------
    // Heurística: PDB ou Manhattan + Conflito Linear
    // ------------------------------------------------------------------
    inline int heuristic(const vector<int>& board) const {
        return calculateManhattan<N>(board);
    }

    // ------------------------------------------------------------------
    // DFS limitado — usa int[] em vez de vector<int> para evitar
    // alocações no heap durante a recursão.
    // ------------------------------------------------------------------
    // (vector<int>& board, int g, int bound, int zero_idx,
    //     int prev_zero_idx, vector<pair<int,int>>& moves) 
    int search(vector<int>& board, uint64_t& current_hash, int& current_manhattan,
               int g, int bound, int zero_idx, int prev_zero_idx, 
               vector<pair<int,int>>& moves){

        
        int f = g + current_manhattan;
        if (f > bound) return f;
        if (current_manhattan == 0) return FOUND;

        // --- Tabela de Transposição ---
        if (transposition_table.count(current_hash) && transposition_table[current_hash] <= g) {
            return INT_MAX; 
        }
        transposition_table[current_hash] = g;

        int h = heuristic(board);
        int f = g + h;

        if (f > bound) return f;
        if (board == GOAL) return FOUND;

        states_evaluated++;
        int min_bound = INT_MAX;

        // Gera vizinhos
        int r = zero_idx / N, c = zero_idx % N;

        int dirs[4];
        int nd = 0;

        if (r > 0) dirs[nd++] = zero_idx - N;
        if (r < N - 1) dirs[nd++] = zero_idx + N;
        if (c > 0) dirs[nd++] = zero_idx - 1;
        if (c < N - 1) dirs[nd++] = zero_idx + 1;

        // Estrutura auxiliar
        struct Child {
            int next_zero;
            int h;
        };

        vector<Child> children;
        children.reserve(4);

        // Calcula a heurística de cada filho
        for (int d = 0; d < nd; d++) {

            int next_zero = dirs[d];

            if (next_zero == prev_zero_idx)
                continue;

            swap(board[zero_idx], board[next_zero]);

            children.push_back({
                next_zero,
                heuristic(board)
            });

            swap(board[zero_idx], board[next_zero]);
        }

        // Ordena pelo menor h primeiro
        sort(children.begin(),
            children.end(),
            [](const Child& a, const Child& b)
        {
            return a.h < b.h;
        });

        // Explora os filhos na ordem ordenada
        // Explora os filhos na ordem ordenada
        for (const auto& child : children) {

            int next_zero = child.next_zero;
            int piece = board[next_zero]; // A peça que está se movendo para o vazio

            // --- 1. APLICA MOVIMENTO INCREMENTAL ---
            // Atualiza Hash (Zobrist)
            current_hash ^= zobrist_table[piece][next_zero];
            current_hash ^= zobrist_table[0][zero_idx];
            current_hash ^= zobrist_table[piece][zero_idx];
            current_hash ^= zobrist_table[0][next_zero];

            // Atualiza Manhattan (Incremental)
            int old_r = next_zero / N, old_c = next_zero % N;
            int new_r = zero_idx / N, new_c = zero_idx % N;
            // Remove custo antigo da peça e adiciona custo na nova posição
            // Obs: você precisa de uma tabela precalculada de distâncias (dist_map[peça][r][c])
            current_manhattan = current_manhattan - dist_map[piece][old_r][old_c] + dist_map[piece][new_r][new_c];

            swap(board[zero_idx], board[next_zero]);
            moves.push_back({zero_idx, next_zero});

            // Chama a recursão passando os valores já atualizados
            int t = search(
                board, current_hash, current_manhattan, // Passando as referências atualizadas
                g + 1, bound, next_zero, zero_idx, moves
            );

            if (t == FOUND) return FOUND;
            if (t < min_bound) min_bound = t;

            // --- 2. BACKTRACKING (REVERTE) ---
            moves.pop_back();
            swap(board[zero_idx], board[next_zero]);

            // Reverte o Hash (XOR é seu próprio inverso)
            current_hash ^= zobrist_table[piece][next_zero];
            current_hash ^= zobrist_table[0][zero_idx];
            current_hash ^= zobrist_table[piece][zero_idx];
            current_hash ^= zobrist_table[0][next_zero];

            // Reverte Manhattan (subtrai o novo, soma o antigo)
            current_manhattan = current_manhattan - dist_map[piece][new_r][new_c] + dist_map[piece][old_r][old_c];
        }
        /*
        for (const auto& child : children) {
            
            int next_zero = child.next_zero;

            swap(board[zero_idx], board[next_zero]);

            moves.push_back({zero_idx, next_zero});

            int t = search(
                board,
                g + 1,
                bound,
                next_zero,
                zero_idx,
                moves
            );

            if (t == FOUND)
                return FOUND;

            if (t < min_bound)
                min_bound = t;

                moves.pop_back();
                
                swap(board[zero_idx], board[next_zero]);
            }
        */

        return min_bound;
    }

public:
    IDASolverOtimizado(const vector<int>& goal)
        : GOAL(goal), states_evaluated(0), execution_time_ms(0), optimal_cost(-1) {}

    

    void printPath(const vector<int>& initial_board,
                   const vector<pair<int,int>>& moves) const {
        cout << "\n--- SEQUENCIA DE MOVIMENTOS ---" << endl;
        vector<int> board = initial_board;
        cout << "Passo 0:" << endl;
        for (int i = 0; i < N * N; i++) {
            cout << board[i] << "\t";
            if ((i + 1) % N == 0) cout << endl;
        }
        for (size_t step = 0; step < moves.size(); step++) {
            swap(board[moves[step].first], board[moves[step].second]);
            cout << "Passo " << step + 1 << ":" << endl;
            for (int i = 0; i < N * N; i++) {
                cout << board[i] << "\t";
                if ((i + 1) % N == 0) cout << endl;
            }
        }
        cout << "-------------------------------\n" << endl;
    }

    Solution solve(const Instance<N>& instance) {
        states_evaluated = 0;
        execution_time_ms = 0.0;
        optimal_cost = -1;

        vector<int> board = instance.getBoard();
        vector<int> initial_board = board;

        int zero_idx = -1;
        for (int i = 0; i < N * N; i++)
            if (board[i] == 0) { zero_idx = i; break; }

        int bound = heuristic(board);
        vector<pair<int,int>> moves; // Sequência de trocas (zero_from, zero_to)
        moves.reserve(100);

        auto start_time = chrono::high_resolution_clock::now();

        while (true) {
            int t = search(board, 0, bound, zero_idx, -1, moves);

            if (t == FOUND) {
                auto end_time = chrono::high_resolution_clock::now();
                chrono::duration<double, milli> dur = end_time - start_time;
                execution_time_ms = dur.count();
                optimal_cost = static_cast<int>(moves.size());

                cout << "--- SOLUCAO ENCONTRADA (IDA* Otimizado) ---" << endl;
                cout << "Custo Otimo (Movimentos): " << optimal_cost << endl;
                cout << "Estados Avaliados:        " << states_evaluated << endl;
                cout << "Tempo de Execucao:        " << execution_time_ms << " ms" << endl;

                printPath(initial_board, moves);
                return Solution(initial_board, GOAL, optimal_cost, states_evaluated, execution_time_ms);
            }

            if (t == INT_MAX) {
                cout << "Sem solucao possivel." << endl;
                return Solution(initial_board, {}, -1, states_evaluated, 0.0);
            }

            bound = t;
            cout<< "Bound = "<< bound<< " | Estados = "<< states_evaluated<< endl;
        }
    }
};