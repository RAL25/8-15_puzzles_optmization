#pragma once
#include <vector>
#include <string>

using namespace std;

class Solution {
private:
    vector<int> initial_board;
    vector<int> board;
    int optimal_cost;
    unsigned long long states_evaluated;
    double execution_time_ms;

public:
    Solution(const vector<int>& initial_board, const vector<int>& board, int cost, unsigned long long states, double time)
        : initial_board(initial_board), board(board), optimal_cost(cost), states_evaluated(states), execution_time_ms(time) {
    }

    const vector<int>& getInitialBoard() const { return initial_board; }
    const vector<int>& getBoard() const { return board; }
    int getOptimalCost() const { return optimal_cost; }
    unsigned long long getStatesEvaluated() const { return states_evaluated; }
    double getExecutionTimeMs() const { return execution_time_ms; }
};