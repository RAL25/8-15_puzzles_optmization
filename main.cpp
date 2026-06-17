#include <fstream>
#include <iostream>
#include <vector>
#include <filesystem>

#include "Instance.hpp"
// #include "Solver.hpp"         // A* original (para 8-puzzle)
#include "IDASolver.hpp"      // IDA* otimizado (para 15-puzzle)
#include "FileUtils.hpp"

using namespace std;
namespace fs = std::filesystem;

// -------------------------------------------------------------------------
// COMO ESCOLHER O MODO DE HEURÍSTICA PARA O 15-PUZZLE:
//
//  MODO 1 — Manhattan + Conflito Linear (sem PDB):
//    Mais rápido de iniciar. Resolve instâncias medianas em segundos/minutos.
//    Para instâncias difíceis (ótimo > 50 movimentos) pode demorar horas.
//
//  MODO 2 — PDB (Pattern Database):
//    Gera as tabelas uma vez por execução (~30s–2min dependendo do grupo).
//    Depois resolve qualquer instância em segundos.
//    Recomendado para o conjunto de instâncias do trabalho.
//
//    Partição padrão para 15-puzzle:
//      Grupo A: peças {1,2,3,4,5,6,7,8}   (canto superior + linha do meio)
//      Grupo B: peças {9,10,11,12,13,14,15}
//
//    Partição alternativa (heurística mais forte, geração mais lenta):
//      Grupo A: {1,2,3,4,5,6,7}
//      Grupo B: {8,9,10,11,12,13,14,15}
// -------------------------------------------------------------------------

int main() {
    int temp;
    // Inicializar as tabelas globais
    init_game_data();
    // string puzzle_8in  = "./ins/8puzzle_instances.txt";
    string puzzle_15in = "./ins/exemplo15.txt";

    // -----------------------------------------------------------------------
    // 8-PUZZLE — usa A* original (ótimo em memória para tabuleiro 3×3)
    // -----------------------------------------------------------------------
    /*
    if (fs::exists(puzzle_8in)) {
        ifstream input8File(puzzle_8in);
        vector<Solution> solutions8;

        while (input8File >> temp) {
            vector<int> tabuleiro(9);
            tabuleiro[0] = temp;
            for (int i = 1; i < 9; i++) input8File >> tabuleiro[i];

            Instance<3> instance(tabuleiro);
            cout << "=== 8-Puzzle ===" << endl;
            instance.printInstance();

            const vector<int> GOAL = {1, 2, 3, 4, 5, 6, 7, 8, 0};
            AStartSolver<3> solver(GOAL);

            solutions8.push_back(solver.solve(instance));
        }
        input8File.close();
        FileUtils::exportToCSV("resultados_8puzzle.csv", solutions8);
    } else {
        cerr << "Aviso: " << puzzle_8in << " nao encontrado." << endl;
    }
        */

    // -----------------------------------------------------------------------
    // 15-PUZZLE — usa IDA* Otimizado
    // -----------------------------------------------------------------------
    if (!fs::exists(puzzle_15in)) {
        cerr << "Erro: " << puzzle_15in << " nao encontrado." << endl;
        return 1;
    }

    const vector<int> GOAL15 = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,0};
    IDASolverOtimizado<4> solver15(GOAL15);

    // -----------------------------------------------------------------------
    // MODO 2: Descomente as linhas abaixo para usar PDB.
    // O PDB é construído UMA VEZ e reutilizado para todas as instâncias.
    // -----------------------------------------------------------------------
    

    ifstream input15File(puzzle_15in);
    vector<Solution> solutions15;

    while (input15File >> temp) {
        vector<int> tabuleiro(16);
        tabuleiro[0] = temp;
        for (int i = 1; i < 16; i++) input15File >> tabuleiro[i];

        Instance<4> instance(tabuleiro);
        cout << "=== 15-Puzzle ===" << endl;
        instance.printInstance();

        solutions15.push_back(solver15.solve(instance));
    }
    input15File.close();
    FileUtils::exportToCSV("resultados_15puzzle_ida_otimizado.csv", solutions15);

    return 0;
}

/*
#include <fstream>
#include <iostream>
#include <vector>
#include <filesystem>

#include "Instance.hpp"
#include "Solver.hpp"
#include "FileUtils.hpp"
#include "IDASolver.hpp"

using namespace std;
namespace fs = std::filesystem;

int main() {

    int temp;

    // string puzzle_8in = "./ins/8puzzle_instances.txt";
    string puzzle_15in = "./ins/15puzzle_instances.txt";

    // if (!fs::exists(puzzle_8in)) {
    //     cerr << "Erro: O diretorio '" << puzzle_8in << "' nao foi encontrado!"
    //         << endl;
    //     return 1;
    // }

    if (!fs::exists(puzzle_15in)) {
        cerr << "Erro: O diretorio '" << puzzle_15in << "' nao foi encontrado!"
            << endl;
        return 1;
    }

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

        // AStartSolver<4> solver(GOAL);    // A* 15 puzzle
        IDASolver<4> solver(GOAL);          // IDA* 15 puzzle

        Solution solution = solver.solve(instance);
        solutions15.push_back(solution);
    }
    input15File.close();
    FileUtils::exportToCSV("resultados_15puzzle_manhattan_linear_conflict.csv", solutions15);

}
*/

// #include "a-star8.hpp"
// #include "a-star15.hpp"
// #include "ida-star15.hpp"
// #include "ida-star15-gpt.hpp"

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