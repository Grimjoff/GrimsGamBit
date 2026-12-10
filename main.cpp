#include <string_view>
#include <cstdint>
#include <cctype>
#include <iostream>
#include <vector>
#include "movegen.h"
#include "board.h"


void perft_check(Board& board, int depth){
    for(int i = 0; i < depth; i++){
        uint64_t perft = get_perft_rec(board, i);
        std::cout << "Output for " << i << " moves " << perft << std::endl;
}
}
int main(){
    Board board;
    //setup(board, "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR"); // default
    setup(board, "r2q1rk1/1p1bppbp/p2p1np1/2n5/2P5/1P3NP1/PB1NPPBP/R2Q1RK1 w - - 2 11");
    //showAllMoves(board);
    //std::vector<Move> moves = move_kn(board, board.pieces[WHITE][KNIGHT]);
    //for (const Move& m : moves) {
        //std::cout << convertbb(m.from) << " -> " << convertbb(m.to) << " (" << m.piece << ")\n";
//}
    float eval_white = 0;
    for(int j = 0; j < 6; j++){
        if(board.pieces[WHITE][j] != 0){
         eval_white += bonus_points(board, board.pieces[WHITE][j], Piece(j));
        }
    }

    float eval_black = 0;
    for(int j = 0; j < 6; j++){
        if(board.pieces[BLACK][j] != 0){
         eval_black += bonus_points(board, board.pieces[BLACK][j], Piece(j));
    }
}
    
    std::cout << eval_white << std::endl;
    std::cout << eval_black << std::endl;

};