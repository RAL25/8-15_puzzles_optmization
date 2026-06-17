#pragma once
#include <iostream>
#include <vector>
#include <array>
#include <cmath>
#include <chrono>
#include <algorithm>
#include <unordered_map>
#include <climits>
#include <random>
#include <cstdint>

#include "Heuristics.hpp"
#include "Instance.hpp"
#include "Solution.hpp"

using namespace std;

// ==============================================================================
// TABELAS GLOBAIS E PRÉ-COMPUTAÇÃO
// ==============================================================================

uint64_t zobrist_table[16][16]; // [peça][posição]
int dist_map[16][4][4];         // [peça][linha][coluna]
int goal_row[16];
int goal_col[16];

// ATENÇÃO: Chame esta função na primeira linha do seu int main() !!!
void init_game_data() {
    // 1. Zobrist Hash
    mt19937_64 rng(1337);
    for (int p = 0; p < 16; ++p) {
        for (int pos = 0; pos < 16; ++pos) {
            zobrist_table[p][pos] = rng();
        }
    }

    // 2. Coordenadas do Objetivo
    vector<int> goal = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0};
    for (int i = 0; i < 16; ++i) {
        if (goal[i] != 0) {
            goal_row[goal[i]] = i / 4;
            goal_col[goal[i]] = i % 4;
        }
    }

    // 3. Mapa de Distâncias Precalculadas para Manhattan em O(1)
    for (int p = 1; p < 16; ++p) {
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                dist_map[p][r][c] = abs(r - goal_row[p]) + abs(c - goal_col[p]);
            }
        }
    }
}

// ==============================================================================
// TRANSPOSITION TABLE COM TAMANHO FIXO (sem alocação dinâmica por iteração)
//
// PROBLEMAS DA VERSÃO ANTERIOR (unordered_map limpo a cada iteração):
//
//   1. LIMPEZA CARA: transposition_table.clear() num unordered_map com
//      milhões de entradas percorre todos os buckets — O(capacidade),
//      não O(entradas). Numa iteração de bound=50 com 10M nós visitados
//      isso desperdiçava segundos entre iterações.
//
//   2. MEMÓRIA ILIMITADA: o unordered_map crescia sem controle, podendo
//      consumir gigabytes em instâncias difíceis.
//
//   3. OVERHEAD DE HASH: unordered_map faz duplo hash internamente e
//      aloca nós no heap. Com uint64_t como chave isso é desnecessário.
//
// SOLUÇÃO: Tabela de endereçamento aberto com tamanho fixo por potência
// de 2. A "limpeza" é feita por um contador de geração (generation):
// uma entrada é considerada válida somente se entry.gen == current_gen.
// Trocar de geração custa O(1) — sem percorrer a tabela, sem free().
// ==============================================================================

// Tamanho da tabela: 2^23 = ~8 milhões de entradas.
// Cada entrada ocupa 13 bytes → total ~104 MB.
// Aumente para 1<<24 (~208 MB) se tiver RAM disponível.
static constexpr int TT_BITS  = 23;
static constexpr int TT_SIZE  = 1 << TT_BITS;          // 8.388.608
static constexpr int TT_MASK  = TT_SIZE - 1;            // máscara de índice

struct TTEntry {
    uint64_t key;   // hash completo (para detectar colisão de índice)
    int      g;     // menor g com que este estado foi visitado
    uint8_t  gen;   // geração em que esta entrada foi gravada
};

// ==============================================================================
// CLASSE DO SOLVER
// ==============================================================================

template <int N>
class IDASolverOtimizado {
private:
    vector<int> GOAL;
    unsigned long long states_evaluated;
    double execution_time_ms;
    int optimal_cost;
    const int FOUND = -1;

    // Tabela de transposição de tamanho fixo (alocada uma vez por instância)
    vector<TTEntry> tt;
    uint8_t current_gen; // geração atual; incrementar = "limpar" a tabela

    // -----------------------------------------------------------------------
    // lookup: verifica se o estado já foi visitado com g menor ou igual.
    // Retorna true se deve ser podado (já visitado com custo ≤ g atual).
    // -----------------------------------------------------------------------
    inline bool tt_lookup(uint64_t hash, int g) const {
        int idx = hash & TT_MASK;
        const TTEntry& e = tt[idx];
        // Entrada válida somente se mesma geração E mesma chave (sem colisão)
        return (e.gen == current_gen) && (e.key == hash) && (e.g <= g);
    }

    // -----------------------------------------------------------------------
    // store: grava ou atualiza a entrada. Sempre sobrescreve — política
    // "always replace", adequada para IDA* onde o bound sobe monotonicamente.
    // -----------------------------------------------------------------------
    inline void tt_store(uint64_t hash, int g) {
        int idx = hash & TT_MASK;
        tt[idx] = {hash, g, current_gen};
    }

    // -----------------------------------------------------------------------
    // new_generation: "limpa" a tabela em O(1) incrementando o contador.
    // Chamado uma vez por iteração do IDA*, no lugar do clear() anterior.
    // -----------------------------------------------------------------------
    inline void new_generation() {
        ++current_gen;
        // uint8_t transborda em 256 iterações. Se isso acontecer,
        // zerarmos a tabela de verdade (raro — bounds raramente passam de 80).
        if (current_gen == 0) {
            fill(tt.begin(), tt.end(), TTEntry{0, 0, 0});
            current_gen = 1;
        }
    }

    // Calcula o hash inicial percorrendo o tabuleiro uma vez
    uint64_t compute_initial_hash(const vector<int>& board) {
        uint64_t h = 0;
        for (int i = 0; i < N * N; ++i) {
            h ^= zobrist_table[board[i]][i];
        }
        return h;
    }

    // Calcula a Manhattan pura inicial (sem LC)
    int compute_initial_pure_manhattan(const vector<int>& board) {
        int dist = 0;
        for (int i = 0; i < N * N; ++i) {
            int piece = board[i];
            if (piece != 0) {
                dist += dist_map[piece][i / N][i % N];
            }
        }
        return dist;
    }

    // ------------------------------------------------------------------
    // DFS Limitado (Zobrist incremental + Manhattan incremental + TT)
    // ------------------------------------------------------------------
    int search(vector<int>& board, uint64_t& current_hash, int& current_pure_manhattan,
               int g, int bound, int zero_idx, int prev_zero_idx,
               vector<pair<int,int>>& moves) {

        int lc = calculateLinearConflict<N>(board);
        int f  = g + current_pure_manhattan + lc;

        if (f > bound) return f;
        if (current_pure_manhattan == 0 && lc == 0) return FOUND;

        // --- Transposition Table ---
        // Poda se já visitamos este estado com g menor ou igual na
        // iteração atual. Se o g armazenado for maior, atualizamos.
        if (tt_lookup(current_hash, g)) return INT_MAX;
        tt_store(current_hash, g);

        states_evaluated++;
        int min_bound = INT_MAX;

        // Gera vizinhos com arrays locais (sem alocação no heap)
        int r = zero_idx / N, c = zero_idx % N;
        int dirs[4];
        int nd = 0;
        if (r > 0)     dirs[nd++] = zero_idx - N;
        if (r < N - 1) dirs[nd++] = zero_idx + N;
        if (c > 0)     dirs[nd++] = zero_idx - 1;
        if (c < N - 1) dirs[nd++] = zero_idx + 1;

        // Estrutura auxiliar para ordenação dos filhos por h estimado
        struct Child { int next_zero; int h; };
        Child children[4];
        int nc = 0;

        for (int d = 0; d < nd; d++) {
            int next_zero = dirs[d];
            if (next_zero == prev_zero_idx) continue; // poda de movimento reverso

            int piece   = board[next_zero];
            int old_r   = next_zero / N, old_c = next_zero % N;
            int new_r   = zero_idx  / N, new_c = zero_idx  % N;

            // Manhattan incremental para este filho (sem aplicar o movimento)
            int child_pm = current_pure_manhattan
                         - dist_map[piece][old_r][old_c]
                         + dist_map[piece][new_r][new_c];

            // LC requer o tabuleiro modificado; aplicamos e revertemos
            swap(board[zero_idx], board[next_zero]);
            int child_lc = calculateLinearConflict<N>(board);
            swap(board[zero_idx], board[next_zero]);

            children[nc++] = {next_zero, child_pm + child_lc};
        }

        // Ordena pelo menor h estimado (move ordering: expande os mais
        // promissores primeiro, reduzindo re-expansões dentro do bound)
        sort(children, children + nc, [](const Child& a, const Child& b) {
            return a.h < b.h;
        });

        // Explora filhos na ordem ordenada
        for (int i = 0; i < nc; i++) {
            int next_zero = children[i].next_zero;
            int piece     = board[next_zero];
            int old_r     = next_zero / N, old_c = next_zero % N;
            int new_r     = zero_idx  / N, new_c = zero_idx  % N;

            // 1. Aplica movimento (incrementalmente)
            current_hash ^= zobrist_table[piece][next_zero];
            current_hash ^= zobrist_table[0][zero_idx];
            current_hash ^= zobrist_table[piece][zero_idx];
            current_hash ^= zobrist_table[0][next_zero];

            current_pure_manhattan += dist_map[piece][new_r][new_c]
                                    - dist_map[piece][old_r][old_c];

            swap(board[zero_idx], board[next_zero]);
            moves.push_back({zero_idx, next_zero});

            int t = search(board, current_hash, current_pure_manhattan,
                           g + 1, bound, next_zero, zero_idx, moves);

            if (t == FOUND) return FOUND;
            if (t < min_bound) min_bound = t;

            // 2. Backtracking (reverte)
            moves.pop_back();
            swap(board[zero_idx], board[next_zero]);

            current_hash ^= zobrist_table[piece][next_zero];
            current_hash ^= zobrist_table[0][zero_idx];
            current_hash ^= zobrist_table[piece][zero_idx];
            current_hash ^= zobrist_table[0][next_zero];

            current_pure_manhattan += dist_map[piece][old_r][old_c]
                                    - dist_map[piece][new_r][new_c];
        }

        return min_bound;
    }

public:
    IDASolverOtimizado(const vector<int>& goal)
        : GOAL(goal), states_evaluated(0), execution_time_ms(0),
          optimal_cost(-1), tt(TT_SIZE, {0, 0, 0}), current_gen(1) {}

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

        int pure_m = compute_initial_pure_manhattan(board);
        int bound  = pure_m + calculateLinearConflict<N>(board);

        vector<pair<int,int>> moves;
        moves.reserve(100);

        auto start_time = chrono::high_resolution_clock::now();

        while (true) {
            // "Limpa" a tabela em O(1) — apenas incrementa a geração
            new_generation();

            uint64_t current_hash      = compute_initial_hash(board);
            int      current_manhattan = pure_m;

            int t = search(board, current_hash, current_manhattan,
                           0, bound, zero_idx, -1, moves);

            if (t == FOUND) {
                auto end_time = chrono::high_resolution_clock::now();
                chrono::duration<double, milli> dur = end_time - start_time;
                execution_time_ms = dur.count();
                optimal_cost = static_cast<int>(moves.size());

                cout << "--- SOLUCAO ENCONTRADA (IDA* Otimizado) ---" << endl;
                cout << "Custo Otimo (Movimentos): " << optimal_cost        << endl;
                cout << "Estados Avaliados:        " << states_evaluated    << endl;
                cout << "Tempo de Execucao:        " << execution_time_ms   << " ms" << endl;

                // printPath(initial_board, moves);
                return Solution(initial_board, GOAL, optimal_cost, states_evaluated, execution_time_ms);
            }

            if (t == INT_MAX) {
                cout << "Sem solucao possivel." << endl;
                return Solution(initial_board, {}, -1, states_evaluated, 0.0);
            }

            bound = t;
            cout << "Bound incrementado para = " << bound
                 << " | Estados visitados = "    << states_evaluated << endl;
        }
    }
};