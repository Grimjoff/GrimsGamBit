#include <string_view>
#include <cstdint>
#include <cctype>
#include <iostream>
#include <vector>
#include "movegen.h"
#include "board.h"



int main(){
    Board board;
    setup(board, "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR"); // default
    //setup(board, "2q3k1/pp6/8/3P4/1P2Nppp/6P1/P3QPBP/4R1K1");
    //showAllMoves(board);
    //std::vector<Move> moves = move_kn(board, board.pieces[WHITE][KNIGHT]);
    //for (const Move& m : moves) {
        //std::cout << convertbb(m.from) << " -> " << convertbb(m.to) << " (" << m.piece << ")\n";
//}
    for(int i = 0; i < 6; i++){
    uint64_t perft = get_perft_rec(board, i);
    std::cout << "Output for " << i << " moves " << perft << std::endl;
    }
};