#pragma once
#include <vector>
#include <cmath>
#include <functional>

using namespace std;

template <int N>
int calculateLinearConflict(const vector<int>& board) {
    int conflicts = 0;

    // Verificar linhas
    for (int r = 0; r < N; ++r) {
        for (int i = 0; i < N; ++i) {
            int idx1 = r * N + i;
            int val1 = board[idx1];

            if (val1 == 0 || (val1 - 1) / N != r) continue;

            for (int j = i + 1; j < N; ++j) {
                int idx2 = r * N + j;
                int val2 = board[idx2];

                if (val2 == 0 || (val2 - 1) / N != r) continue;

                if (val1 > val2) {
                    conflicts++;
                }
            }
        }
    }

    // Verificar colunas
    for (int c = 0; c < N; ++c) {
        for (int i = 0; i < N; ++i) {
            int idx1 = i * N + c;
            int val1 = board[idx1];

            if (val1 == 0 || (val1 - 1) % N != c) continue;

            for (int j = i + 1; j < N; ++j) {
                int idx2 = j * N + c;
                int val2 = board[idx2];

                if (val2 == 0 || (val2 - 1) % N != c) continue;

                if (val1 > val2) {
                    conflicts++;
                }
            }
        }
    }

    return 2 * conflicts;
}

template <int N>
int calculateManhattan(const vector<int>& board) {
    int distance = 0;
    int total_cells = N * N;
    for (int i = 0; i < total_cells; ++i) {
        int value = board[i];
        if (value != 0) {
            // Posição atual (x1, y1)
            int curr_x = i / N;
            int curr_y = i % N;
            int target_idx = value - 1;
            int target_x = target_idx / N;
            int target_y = target_idx % N;

            distance += abs(curr_x - target_x) + abs(curr_y - target_y);
        }
    }
    int linear_conflict = calculateLinearConflict<N>(board);
    // int linear_conflict = 0;
    return distance + linear_conflict;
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

template <int N>
vector<int> getNeighbors(int zero_idx) {
    vector<int> neighbors;
    int r = zero_idx / N;
    int c = zero_idx % N;

    if (r > 0) neighbors.push_back(zero_idx - N); // Cima
    if (r < N - 1) neighbors.push_back(zero_idx + N); // Baixo
    if (c > 0) neighbors.push_back(zero_idx - 1); // Esquerda
    if (c < N - 1) neighbors.push_back(zero_idx + 1); // Direita

    return neighbors;
}
