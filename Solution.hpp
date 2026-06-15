#pragma once
#include <vector>
#include <string>

using namespace std;

class Solution {
private:
    vector<int> board;
    int optimal_cost;
    unsigned long long states_evaluated;
    double execution_time_ms;

public:
    Solution(const vector<int>& board, int cost, unsigned long long states, double time)
        : board(board), optimal_cost(cost), states_evaluated(states), execution_time_ms(time) {
    }

    // Getters para o FileUtils acessar os dados
    const vector<int>& getBoard() const { return board; }
    int getOptimalCost() const { return optimal_cost; }
    unsigned long long getStatesEvaluated() const { return states_evaluated; }
    double getExecutionTimeMs() const { return execution_time_ms; }
};