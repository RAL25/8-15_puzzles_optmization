No contexto do IDA\* (que é uma busca em profundidade), o Zobrist Hashing não é usado para ordenar a fila (função que cabe à Distância de Manhattan), mas sim para construir uma Tabela de Transposição. Isso evita que o IDA\* perca tempo reexplorando caminhos e subárvores duplicadas quando atinge o mesmo estado por ordens de movimentos diferentes (transposições).
Abaixo, veja como integrar as três técnicas de forma eficiente.

---

## ⚙️ Como integrar os três conceitos

Para que o sistema funcione com máxima eficiência, tanto o Zobrist Hash quanto a Distância de Manhattan devem ser calculados de forma incremental a cada movimento. Você nunca deve recalcular o tabuleiro do zero.

1.  Zobrist Hash Incremental:

- Remover o valor da peça da posição antiga (hash ^= tabela_zobrist[peça][pos_antiga]).
  - Inserir o valor da peça na nova posição (hash ^= tabela_zobrist[peça][pos_nova]).

2.  Manhattan Incremental:

- Subtrair a distância da peça movida na sua posição antiga.
  - Somar a distância da peça movida na sua posição nova.

3.  Tabela de Transposição:

- Usar o valor do Hash gerado para indexar um array/mapa global. Se o hash já existir e a profundidade gravada for melhor (ou igual), você pode podar o ramo imediatamente.

---

## 🛠️ Exemplo de Código em C++

Veja como adaptar a estrutura do tabuleiro e a função de movimento para atualizar o Hash e a Manhattan simultaneamente em tempo constante $O(1)$:

#include <iostream>#include <vector>#include <cmath>#include <random>#include <unordered_map>
using namespace std;
const int SIDE = 4;const int SIZE = 16;
// Estrutura de dados otimizada para o Tabuleirostruct Board {
vector<int> tiles;
int blank_pos;
uint64_t zobrist_hash; // Guarda o hash atualizado do estado
int manhattan_dist; // Guarda a distância de Manhattan atualizada
};
// Tabelas globais para pré-computaçãouint64_t zobrist_table[SIZE][SIZE]; // [peça][posição]int goal_row[SIZE];int goal_col[SIZE];
// Tabela de Transposição para o IDA\* (guarda a profundidade 'g' em que o hash foi visto)unordered_map<uint64_t, int> transposition_table;
// 1. INICIALIZAÇÃO HISTÓRICA DO ZOBRIST E MAPA DO OBJETIVOvoid init_tables() {
// Gerador de números aleatórios de 64 bits de alta qualidade
mt19937_64 rng(1337); // Semente fixa para consistência

    for (int p = 0; p < SIZE; ++p) {
        for (int pos = 0; pos < SIZE; ++pos) {
            zobrist_table[p][pos] = rng();
        }
    }

    // Posições finais do Jogo dos 15 clássico (0 no final)
    vector<int> goal = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,0};
    for (int i = 0; i < SIZE; ++i) {
        goal_row[goal[i]] = i / SIDE;
        goal_col[goal[i]] = i % SIDE;
    }

}
// 2. CÁLCULO INICIAL COMPLETO (Executado apenas 1 vez no início do jogo)void compute_initial_metrics(Board& board) {
board.zobrist_hash = 0;
board.manhattan_dist = 0;

    for (int i = 0; i < SIZE; ++i) {
        int val = board.tiles[i];

        // Aplica XOR para compor o Hash inicial
        board.zobrist_hash ^= zobrist_table[val][i];

        // Calcula a Manhattan inicial
        if (val != 0) {
            int r = i / SIDE;
            int c = i % SIDE;
            board.manhattan_dist += abs(r - goal_row[val]) + abs(c - goal_col[val]);
        }
    }

}
// 3. MOVIMENTO INCREMENTAL O(1) - Atualiza Zobrist e Manhattan ao mesmo tempovoid make_move(Board& board, int from_pos, int to_pos) {
int piece = board.tiles[to_pos]; // A peça que vai deslizar para o espaço vazio

    // --- ATUALIZAÇÃO DO ZOBRIST HASH ---
    // Remove os estados antigos usando XOR
    board.zobrist_hash ^= zobrist_table[piece][to_pos];  // Remove peça de onde ela estava
    board.zobrist_hash ^= zobrist_table[0][from_pos];    // Remove o vazio de onde ele estava

    // Insere os estados novos usando XOR
    board.zobrist_hash ^= zobrist_table[piece][from_pos]; // Insere peça na nova vaga
    board.zobrist_hash ^= zobrist_table[0][to_pos];       // Insere o vazio na antiga vaga de onde a peça saiu

    // --- ATUALIZAÇÃO DA DISTÂNCIA DE MANHATTAN ---
    // 1. Subtrai o custo antigo da peça movida
    int old_r = to_pos / SIDE, old_c = to_pos % SIDE;
    board.manhattan_dist -= (abs(old_r - goal_row[piece]) + abs(old_c - goal_col[piece]));

    // 2. Soma o novo custo da peça movida
    int new_r = from_pos / SIDE, new_c = from_pos % SIDE;
    board.manhattan_dist += (abs(new_r - goal_row[piece]) + abs(new_c - goal_col[piece]));

    // --- EXECUTA A TROCA FÍSICA NO VETOR ---
    swap(board.tiles[from_pos], board.tiles[to_pos]);
    board.blank_pos = to_pos;

}

---

## 🚀 Como isso altera a lógica do seu IDA\*?

Dentro da sua função recursiva do search do IDA\*, a Tabela de Transposição entra logo na primeira linha do código para podar caminhos repetidos:

int search(Board& current, int g, int threshold) {
int f = g + current.manhattan_dist; // Manhattan em O(1), sem loops!
if (f > threshold) return f;
if (current.manhattan_dist == 0) return -1; // Objetivo alcançado

    // --- PODA VIA ZOBRIST HASH ---
    // Se já visitamos esse hash nesta mesma busca com um custo menor ou igual (g), corte!
    if (transposition_table.count(current.zobrist_hash) && transposition_table[current.zobrist_hash] <= g) {
        return INF; // Atalho encontrado em outro ramo, encerra este
    }
    // Registra a profundidade atual do hash
    transposition_table[current.zobrist_hash] = g;

    // ... (Loop de movimentos chamando make_move e desfazendo depois) ...

    return min_val;

}

## 📈 Benefícios práticos dessa arquitetura

- Velocidade Bruta: Avaliar um nó no IDA\* padrão exige varrer o array de 16 posições para calcular a Manhattan. Com essa abordagem, a Manhattan e o Hash são atualizados em operações matemáticas diretas, economizando milhões de iterações de CPU por segundo.
- Memória Sob Controle: Como o IDA\* limpa e recomeça a busca a cada iteração de limite (threshold), você pode limpar a transposition_table a cada ciclo do loop principal para garantir que ela não cresça indefinidamente.
