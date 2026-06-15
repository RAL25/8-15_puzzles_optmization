#include <fstream>
#include <iostream>
#include <vector>
#include <filesystem>

#include "Instance.hpp"
#include "Solver.hpp"
#include "FileUtils.hpp"

// #include "a-star8.hpp"
// #include "a-star15.hpp"
// #include "ida-star15.hpp"
// #include "ida-star15-gpt.hpp"

using namespace std;
namespace fs = std::filesystem;

int main() {

    int temp;

    string puzzle_8in = "./ins/8puzzle_instances.txt";
    string puzzle_15in = "./ins/15puzzle_instances.txt";

    if (!fs::exists(puzzle_8in)) {
        cerr << "Erro: O diretorio '" << puzzle_8in << "' nao foi encontrado!"
            << endl;
        return 1;
    }

    if (!fs::exists(puzzle_15in)) {
        cerr << "Erro: O diretorio '" << puzzle_15in << "' nao foi encontrado!"
            << endl;
        return 1;
    }

    // ifstream input8File(puzzle_8in);
    // vector<Solution> solutions8;

    // while (input8File >> temp) {
    //     vector<int> tabuleiro(9);
    //     tabuleiro[0] = temp;

    //     for (int i = 1; i < 9; i++) {
    //         input8File >> tabuleiro[i];
    //     }

    //     Instance<3> instance(tabuleiro);
    //     instance.printInstance();

    //     const vector<int> GOAL = { 1, 2, 3, 4, 5, 6, 7, 8, 0 };
    //     AStartSolver<3> solver(GOAL);

    //     Solution solution = solver.solve(instance);
    //     solutions8.push_back(solution);
    // }
    // input8File.close();
    // FileUtils::exportToCSV("resultados_8puzzle_manhattan_linear_conflict.csv", solutions8);

    ifstream input15File(puzzle_15in);
    vector<Solution> solutions15;

    while (input15File >> temp) {
        vector<int> tabuleiro(16);
        tabuleiro[0] = temp;

        for (int i = 1; i < 16; i++) {
            input15File >> tabuleiro[i];
        }

        Instance<4> instance(tabuleiro);
        instance.printInstance();

        const vector<int> GOAL = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0 };
        AStartSolver<4> solver(GOAL);

        Solution solution = solver.solve(instance);
        solutions15.push_back(solution);
    }
    input15File.close();
    FileUtils::exportToCSV("resultados_15puzzle_manhattan_linear_conflict.csv", solutions15);

}