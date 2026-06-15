#pragma once
#include <iostream>
#include <vector>

using namespace std;

template <int N>
class Instance {

private:
    vector<int> board;

public:
    Instance(const vector<int>& board) : board(board) {}

    ~Instance() {};

    const vector<int>& getBoard() const { return board; }

    void printInstance() {
        for (size_t i = 0; i < board.size(); i++) {
            if (i > 0 && i % N == 0) {
                cout << endl;
            }
            cout << board[i] << " ";
        }
        cout << endl;
    }
};