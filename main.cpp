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
    setup(board, "3r4/5k1p/3p2p1/1p1N1p2/5P2/1P1RPKPP/r7/8");
    //showAllMoves(board);
    //std::vector<Move> moves = move_kn(board, board.pieces[WHITE][KNIGHT]);
    //for (const Move& m : moves) {
        //std::cout << convertbb(m.from) << " -> " << convertbb(m.to) << " (" << m.piece << ")\n";
    int score = eval(board);
    std::cout << score << std::endl;
};