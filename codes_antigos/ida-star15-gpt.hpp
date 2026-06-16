#include <iostream>
#include <vector>
#include <array>
#include <algorithm>
#include <cmath>

using namespace std;

const int INT_MAX = 1000000000;

struct State {
    array<int,16> board;
    int zeroPos;
};
const array<int,16> GOAL =
{
    1,2,3,4,
    5,6,7,8,
    9,10,11,12,
    13,14,15,0
};
enum Move
{
    UP,
    DOWN,
    LEFT,
    RIGHT
};

char moveToChar(Move m)
{
    switch(m)
    {
        case UP: return 'U';
        case DOWN: return 'D';
        case LEFT: return 'L';
        case RIGHT: return 'R';
    }

    return '?';
}
int manhattan(const State& s)
{
    int h = 0;

    for(int i = 0; i < 16; i++)
    {
        int value = s.board[i];

        if(value == 0)
            continue;

        int currentRow = i / 4;
        int currentCol = i % 4;

        int goalRow = (value - 1) / 4;
        int goalCol = (value - 1) % 4;

        h += abs(currentRow - goalRow)
           + abs(currentCol - goalCol);
    }

    return h;
}
bool isGoal(const State& s)
{
    return s.board == GOAL;
}
bool applyMove(State& s, Move m)
{
    int row = s.zeroPos / 4;
    int col = s.zeroPos % 4;

    int newPos = -1;

    if(m == UP && row > 0)
        newPos = s.zeroPos - 4;

    else if(m == DOWN && row < 3)
        newPos = s.zeroPos + 4;

    else if(m == LEFT && col > 0)
        newPos = s.zeroPos - 1;

    else if(m == RIGHT && col < 3)
        newPos = s.zeroPos + 1;

    if(newPos == -1)
        return false;

    swap(s.board[s.zeroPos], s.board[newPos]);
    s.zeroPos = newPos;

    return true;
}
bool isOpposite(Move a, Move b)
{
    return
        (a == UP && b == DOWN) ||
        (a == DOWN && b == UP) ||
        (a == LEFT && b == RIGHT) ||
        (a == RIGHT && b == LEFT);
}
long long expandedStates = 0;

vector<Move> solution;
const int FOUND = -1;

int search(
    State& current,
    int g,
    int threshold,
    vector<Move>& path,
    Move lastMove
)
{
    expandedStates++;

    int h = manhattan(current);

    int f = g + h;

    if(f > threshold)
        return f;

    if(isGoal(current))
    {
        solution = path;
        return FOUND;
    }

    int minimum = INT_MAX;

    Move moves[4] =
    {
        UP,
        DOWN,
        LEFT,
        RIGHT
    };

    for(Move m : moves)
    {
        if(!path.empty() && isOpposite(m,lastMove))
            continue;

        State next = current;

        if(!applyMove(next,m))
            continue;

        path.push_back(m);

        int result =
            search(
                next,
                g + 1,
                threshold,
                path,
                m
            );

        if(result == FOUND)
            return FOUND;

        minimum = min(minimum,result);

        path.pop_back();
    }

    return minimum;
}
bool idaStar(State initial)
{
    expandedStates = 0;

    int threshold = manhattan(initial);

    vector<Move> path;

    while(true)
    {
        int result =
            search(
                initial,
                0,
                threshold,
                path,
                UP
            );

        if(result == FOUND)
            return true;

        if(result == INT_MAX)
            return false;

        threshold = result;
    }
}
void printSolution()
{
    cout << "\nMovimentos:\n";

    for(Move m : solution)
        cout << moveToChar(m) << " ";

    cout << "\n";

    cout << "\nQuantidade de movimentos: "
         << solution.size()
         << "\n";

    cout << "\nEstados expandidos: "
         << expandedStates
         << "\n";
}
void solve()
{
    State initial;

    initial.board = {1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 10, 11, 12, 13, 14, 15 };
    // {
    //     14,13,15,7,
    //     11,12,9,5,
    //     6,0,2,1,
    //     4,8,10,3
    // };

    for(int i=0;i<16;i++)
    {
        if(initial.board[i] == 0)
        {
            initial.zeroPos = i;
            break;
        }
    }

    bool solved = idaStar(initial);

    if(solved)
        printSolution();
    else
        cout << "Sem solução\n";
}