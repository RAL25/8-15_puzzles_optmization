#include <iostream>
#include <vector>
#include "2-ida-star15.hpp"
using namespace std;

int main(){
    int temp;
    vector<int> tabuleiro(16); // Já cria o vetor com tamanho 16
    cout<<"instancia: "<<endl;
    while (cin >> temp) {
        tabuleiro.push_back(temp);
        cout<<temp<<" ";
    }
    cout<<endl;
    solveIDAStar(tabuleiro);
}