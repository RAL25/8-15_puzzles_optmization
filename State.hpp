#pragma once
#include <vector>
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