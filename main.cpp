#include <string_view>
#include <cstdint>
#include <cctype>
#include <iostream>


using Bitboard = uint64_t;

enum Color{BLACK, WHITE};
enum Piece{KNIGHT, ROOK, BISHOP, KING, QUEEN, PAWN};

struct Board{
    Bitboard pieces[2][6]{};
};

void print_board(Board& board) {
    Bitboard allpieces = 0;
    // get white
    for( const auto& side : board.pieces){
        for(Bitboard bb : side)
        allpieces |= bb; // bit OR
    }

    for(int sq = 0; sq < 64; sq++){
        if((allpieces >> sq) & 1){
            std::cout << 1;
        }
        else{std::cout << 0;}
        if(sq % 8 == 7){std::cout << std::endl;}
    }
}
// Default Input : rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR
void setup(Board& board, std::string_view pieces){
    int sq = 0;
    
    for(char i : pieces){
        if(i == ' '){break;}
        if(i == '/'){continue;}
        else if(std::isdigit(i)){ sq += i - '0';}
        else{
            Color c = (i >= 'a') ? BLACK : WHITE;
            Piece pt = PAWN;

            switch(i | 32){
                case 'r' : pt = ROOK; break;
                case 'n' : pt = KNIGHT; break;
                case 'k' : pt = KING; break;
                case 'q' : pt = QUEEN; break;
                case 'p' : pt = PAWN; break;
                case 'b' : pt = BISHOP; break;
            }

            board.pieces[c][pt] |= (1ULL << sq);
            sq++;
        }
    }
}



int main(){
    Board board;
    setup(board, "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR");
    print_board(board);
};