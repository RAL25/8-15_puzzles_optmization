#include <iostream>
#include <vector>
// #include "a-star8.hpp"
// #include "a-star15.hpp"
#include "ida-star15.hpp"
// #include "ida-star15-gpt.hpp"
using namespace std;

int main(){
    int temp;

    // Enquanto conseguir ler o primeiro número de uma linha
    while (cin >> temp) {
        vector<int> tabuleiro(16); // Já cria o vetor com tamanho 9
        tabuleiro[0] = temp;

        for (int i = 1; i < 16; i++) {
            cin >> tabuleiro[i];
        }

        for(int a : tabuleiro){
            cout<<a<<" ";
        }
        cout<<endl;
        // Envia este tabuleiro específico para ser resolvido
        solveIDAStar(tabuleiro);
    // solve();
    }

}
// g++ -o main main.cpp
// ./main < exemplo.txt