#include <string_view>
#include <cstdint>
#include <cctype>
#include <iostream>
#include <vector>


using Bitboard = uint64_t;

enum Color{BLACK, WHITE};
enum Piece{KNIGHT, ROOK, BISHOP, KING, QUEEN, PAWN};

struct Board{
    Bitboard pieces[2][6]{};
    Bitboard occupied[2]{};
    Bitboard all{};
    bool whoseTurn = WHITE;

};

struct Move{
    int from; 
    int to;
    char piece;
};
std::string convertbb(int sq){
    char file = 'a' + sq % 8;
    int rank = 8 - sq/8;

    return std::string(1, file) + std::to_string(rank);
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

void print_bb(Bitboard board){
    for(int sq = 0; sq < 64; sq++){
        if((board >> sq) & 1){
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
            board.occupied[c] |= (1ULL << sq);
            board.all |= (1ULL << sq);
            sq++;
        }
    }
}

std::vector<Move> move_rc(const Board& board, Bitboard pt){
    Bitboard curr_moves = 0;
    Bitboard all_moves = 0; 
    std::vector<Move> moves;
    while(pt){
        int sq = __builtin_ctzll(pt);
        int start_idx = sq - sq % 8; 
        // check rows
        for(int i = start_idx; i < start_idx + 8; i++) {
            if((board.all >> i) & 1){
                if(i < sq){
                    curr_moves = 0;
                    curr_moves |= (1ULL << i);
                }
                else if (i > sq){
                    curr_moves |= (1ULL << i);
                    break;
                }
            }

                else {
                    curr_moves |= (1ULL << i);
                }
            }
            all_moves |= curr_moves;
            curr_moves = 0;
        // check cols    
        for(int j = sq % 8; j < 63; j+=8){
            if((board.all >> j) & 1){
                if(j < sq){
                    curr_moves = 0;
                    curr_moves |= (1ULL << j);
                }
                else if (j > sq){
                    curr_moves |= (1ULL << j);
                    break;
                }
            }

                else {
                    curr_moves |= (1ULL << j);
                }
            }

    all_moves |= curr_moves;
    pt &= pt - 1;
    all_moves &= ~board.occupied[board.whoseTurn];
    while(all_moves){
            int to = __builtin_ctzll(all_moves);
            moves.push_back({sq, to, 'r'});
            all_moves &= all_moves -1;
        } 
    }
    return moves;
};

std::vector<Move> move_dg(const Board& board, Bitboard pt){
    Bitboard all_moves = 0;
    std::vector<Move> moves;
    while(pt){
        Bitboard curr_moves = 0;
        int sq = __builtin_ctzll(pt); 
        int col = sq % 8;
        int row = (sq - sq % 8) / 8;             
        int top_l = sq - 9 * std::min(row, col);       
        int top_r = sq - 7 * std::min(row, 7 - col);

        for(int i = top_l; i < 64; i+=9) {
             if((board.all >> i) & 1){
                if(i < sq){
                    curr_moves = 0;
                    curr_moves |= (1ULL << i);
                }
                else if (i > sq){
                    curr_moves |= (1ULL << i);
                    break;
                }
            }
                else {
                    curr_moves |= (1ULL << i);
                }
            if(i % 8 == 7){break;}    
            }

         all_moves |= curr_moves;
         curr_moves = 0;
         for(int i = top_r; i < 63; i+=7) {
             if((board.all >> i) & 1){
                if(i < sq){
                    curr_moves = 0;
                    curr_moves |= (1ULL << i);
                }
                else if (i > sq){
                    curr_moves |= (1ULL << i);
                    break;
                }
            }
                else {
                    curr_moves |= (1ULL << i);
                }
            if(i % 8 == 0){break;}    
            }    
        
        all_moves |= curr_moves;
        pt &= pt-1;
        all_moves &= ~board.occupied[board.whoseTurn];
        while(all_moves){
            int to = __builtin_ctzll(all_moves);
            moves.push_back({sq, to, 'b'});
            all_moves &= all_moves -1;
        }  
    }
        return moves;   
    };

std::vector<Move> move_p(const Board& board, Bitboard pt){
    bool color = board.whoseTurn == WHITE;
    int startrow = color ? 6 : 1;
    int sign = color ? -1 : 1;
    std::vector<Move> moves; 
    int diag_vals[2] = {sign*7, sign*9}; 
    Bitboard all_moves = 0;
    while(pt){
        Bitboard curr_moves = 0;
        int sq = __builtin_ctzll(pt);
        int row = (sq - sq%8)/8;
        int amt_reps = (row == startrow) ? 2 : 1;

        for(int i = amt_reps; i > 0; i--){
            if((board.all >> (sq + i * sign * 8)) & 1) {
                curr_moves = 0;
            }
            else{curr_moves |= (1ULL << (sq + i * sign * 8));}
        }
        for(int j = 0; j < 2; j++){
            if(sq / 8 != ((sq + diag_vals[j]) / 8)-sign){continue;}
            if((board.all >> (sq + diag_vals[j])) & 1){
                curr_moves |= (1ULL << (sq + diag_vals[j]));
            }
        }
        pt &= pt - 1;
        all_moves |= curr_moves;
        all_moves &= ~board.occupied[board.whoseTurn];while(all_moves){
            int to = __builtin_ctzll(all_moves);
            moves.push_back({sq, to, 'b'});
            all_moves &= all_moves -1;
        }  
    }
    return moves;
};

std::vector<Move> move_kn(const Board& board, Bitboard pt){
    int move_idx[8] = {6,-6,10,-10,15,-15,17,-17};
    int new_row[8] = {1,-1,1,-1,2,-2,2,-2};
    std::vector<Move> moves;
    while(pt){
        int sq = __builtin_ctzll(pt);
        for(int i = 0; i < 8; i++){
            int move = move_idx[i];
            if(sq+move > 63 || sq+move < 0){continue;}
            if((sq+move) / 8 != (sq / 8) + new_row[i]){continue;}
            if((board.occupied[board.whoseTurn] << (sq+move)) & 1){continue;}
            moves.push_back({sq, sq+move, 'n'}); 
        }
        pt &= pt - 1;
    }
    return moves;
}

std::vector<Move> move_k(const Board& board, Bitboard pt){
    int moves_idx[8] = {-7,-8,-9,-1,1,7,8,9};
    int new_row[8] = {-1,-1,-1,0,0,1,1,1};
    std::vector<Move> moves;
    int sq = __builtin_ctzll(pt);
    for(int i = 0; i < 8; i++){
        int move = moves_idx[i];
        if(sq + move > 63 || sq + move < 0){continue;}
        if((sq+move) / 8 != (sq / 8) + new_row[i]){continue;}
        if((board.occupied[board.whoseTurn] >> (sq+move)) & 1){continue;}
        moves.push_back({sq, sq+move, 'k'}); 
    }
    return moves;
};

std::vector<Move> move_q(const Board& board, Bitboard pt){
    std::vector dg_moves = move_dg(board, pt);
    std::vector rc_moves = move_rc(board, pt);
    dg_moves.insert(dg_moves.end(), rc_moves.begin(), rc_moves.end());
    for (Move& m : dg_moves) {
        m.piece = 'q';
    }
    return dg_moves;
    
}
int main(){
    Board board;
    // setup(board, "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR"); // default
    setup(board, "2q3k1/pp6/8/3P4/1P2Nppp/6P1/P3QPBP/4R1K1");
    //showAllMoves(board);
    std::vector<Move> moves = move_q(board, board.pieces[WHITE][QUEEN]);
    for (const Move& m : moves) {
    std::cout << convertbb(m.from) << " -> " << convertbb(m.to) << " (" << m.piece << ")\n";
}
};