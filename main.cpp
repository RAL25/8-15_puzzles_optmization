#include <iostream>
#include <vector>
#include "a-star8.hpp"
// #include "a-star15.hpp"
// #include "ida-star15.hpp"
// #include "ida-star15-gpt.hpp"
using namespace std;

int main(){
    int temp;

    // Enquanto conseguir ler o primeiro número de uma linha
    while (cin >> temp) {
        vector<int> tabuleiro(9); // Já cria o vetor com tamanho 9
        tabuleiro[0] = temp;

        for (int i = 1; i < 9; i++) {
            cin >> tabuleiro[i];
        }

        for(int a : tabuleiro){
            cout<<a<<" ";
        }
        cout<<endl;
        // Envia este tabuleiro específico para ser resolvido
        solveAStar(tabuleiro);
    // solve();
    }

}
// g++ -o main main.cpp
// ./main < exemplo.txt
//  g++ -g -Wall -Werror main.cpp
/*
./a.out < ins/exemplo15.txt & pid=$!; tempo=0; while kill -0 $pid 2>/dev/null; do sleep 1; tempo=$((tempo+1)); echo -ne "\r⏱️  Tempo Decorrido: ${tempo}s"; done; 
*/