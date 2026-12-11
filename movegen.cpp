#include "board.h"
#include "movegen.h"

std::vector<Move> move_rc(const Board& board, Bitboard pt, Color us, bool eval){
    Bitboard curr_moves = 0;
    Bitboard all_moves = 0; 
    std::vector<Move> moves;
    while(pt){
        curr_moves = 0;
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
        for(int j = sq % 8; j < 64; j+=8){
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
    if(!eval){all_moves &= ~board.occupied[us];}
    while(all_moves){
            int to = __builtin_ctzll(all_moves);
            moves.push_back({sq, to, 'r'});
            all_moves &= all_moves -1;
        } 
    }
    return moves;
};

std::vector<Move> move_dg(const Board& board, Bitboard pt, Color us, bool eval){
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
        if(!eval){all_moves &= ~board.occupied[us];}
        while(all_moves){
            int to = __builtin_ctzll(all_moves);
            moves.push_back({sq, to, 'b'});
            all_moves &= all_moves -1;
        }  
    }
        return moves;   
    };

std::vector<Move> move_p(const Board& board, Bitboard pt, Color us, bool eval){
    bool color = us == WHITE;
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
        if(!eval){all_moves &= ~board.occupied[us];}
        while(all_moves){
            int to = __builtin_ctzll(all_moves);
            moves.push_back({sq, to, 'b'});
            all_moves &= all_moves -1;
        }  
    }
    return moves;
};

std::vector<Move> move_kn(const Board& board, Bitboard pt, Color us, bool eval){
    int move_idx[8] = {6,-6,10,-10,15,-15,17,-17};
    int new_row[8] = {1,-1,1,-1,2,-2,2,-2};
    std::vector<Move> moves;
    while(pt){
        int sq = __builtin_ctzll(pt);
        for(int i = 0; i < 8; i++){
            int move = move_idx[i];
            if(sq+move > 63 || sq+move < 0){continue;}
            if((sq+move) / 8 != (sq / 8) + new_row[i]){continue;}
            if((!eval && (board.occupied[us] >> (sq+move)) & 1)){continue;}
            moves.push_back({sq, sq+move, 'n'});
        }
        pt &= pt - 1;
    }
    return moves;
}

std::vector<Move> move_k(const Board& board, Bitboard pt, Color us, bool eval){
    int moves_idx[8] = {-7,-8,-9,-1,1,7,8,9};
    int new_row[8] = {-1,-1,-1,0,0,1,1,1};
    std::vector<Move> moves;
    int sq = __builtin_ctzll(pt);
    for(int i = 0; i < 8; i++){
        int move = moves_idx[i];
        if(sq + move > 63 || sq + move < 0){continue;}
        if((sq+move) / 8 != (sq / 8) + new_row[i]){continue;}
        if((!eval && (board.occupied[us] >> (sq+move)) & 1)){continue;}

        moves.push_back({sq, sq+move, 'k'});
    }
    return moves;
};

std::vector<Move> move_q(const Board& board, Bitboard pt, Color us, bool eval){
    std::vector dg_moves = move_dg(board, pt, us, eval);
    std::vector rc_moves = move_rc(board, pt, us, eval);
    dg_moves.insert(dg_moves.end(), rc_moves.begin(), rc_moves.end());
    for (Move& m : dg_moves) {
        m.piece = 'q';
    }
    return dg_moves;
    
}

void make_move(Board& board, int from, int to, int pt){
     for(int i = 0; i < 6; i++){
        board.pieces[!board.whoseTurn][i] &= ~(1ULL << to);
        }   
     board.pieces[board.whoseTurn][pt] |= (1ULL << to);
     board.pieces[board.whoseTurn][pt] &= ~(1ULL << from);
     board.occupied[board.whoseTurn]   &= ~(1ULL << from);  
     board.occupied[board.whoseTurn]   |=  (1ULL << to);    
     board.occupied[!board.whoseTurn] &= ~(1ULL << to);
     board.whoseTurn = !board.whoseTurn;
     board.all = board.occupied[0] | board.occupied[1];
}

bool can_take_king(const Board& board){
    using MoveGen = std::vector<Move>(*)(const Board&, Bitboard, Color us, bool eval);
    const MoveGen generators[6] = { move_kn, move_rc, move_dg, move_k, move_q, move_p };
    int sq = __builtin_ctzll(board.pieces[!board.whoseTurn][KING]);
    for(int i = 0; i < 6; i++){
        std::vector<Move> moves = generators[i](board, board.pieces[board.whoseTurn][i], Color(board.whoseTurn), false);
        for(Move move : moves){
            if(sq == move.to){return true;}
        }
    }
    return false;
};


uint64_t get_perft_rec(Board& board, int depth, int curr_depth){
    if(can_take_king(board)){return 0;}
    if(curr_depth == depth){return 1;}
    using MoveGen = std::vector<Move>(*)(const Board&, Bitboard, Color us, bool eval);
    const MoveGen generators[6] = { move_kn, move_rc, move_dg, move_k, move_q, move_p };
    uint64_t  amount_moves = 0;
    for(int i = 0; i < 6; i++){
        std::vector<Move> moves = generators[i](board, board.pieces[board.whoseTurn][i], Color(board.whoseTurn), false);
        for(Move move : moves){
            Board new_board = board; 
            make_move(new_board, move.from, move.to, i);
            amount_moves += get_perft_rec(new_board, depth, curr_depth+1);
    }
}
    return amount_moves;

}

int get_total_piece_amount(Board& board){
    int counter = 0;
    Bitboard pt = board.all;
    while(pt){
        counter++;
        pt &= pt - 1;
            }
    return counter; 
}

bool is_next_row(int a, int b){
    if (b / 8 == a / 8 - 1 ) {return true;}
    else{return false;}
}
int eval(Board& board){
    int points = 0;
    uint64_t bonus_sq;
    Board board_temp = board;
    for(int i = 0; i < 2; i++){
        if(i == 1){ points *= -1;}
        for(int j = 0; j < 6; j++){
            Piece type = Piece(j);
            Bitboard pt = board_temp.pieces[i][j];
            Bitboard copy = pt;
            switch(type){
                case PAWN: {
                    bonus_sq = 258704670720;
                    while(pt){
                        int sq = __builtin_ctzll(pt);
                        points += ((bonus_sq >> sq) & 1) ? 20 : 0;
                        points += (is_next_row(sq, sq-9) && (copy >> (sq - 9) & 1)) ? 10 : 0;
                        points += (is_next_row(sq, sq-7) && copy >> (sq - 7) & 1) ? 10 : 0;
                        points += 100;
                        pt &= pt - 1;}
                    break;}

                case KING:{
                    if(get_total_piece_amount(board) >= 20){
                        int sq = __builtin_ctzll(pt);
                        int row = (sq)/8;
                        if(row > 1 && row < 6){
                        points -= 100; 
                        }
                    }
                    break;
                }
                case KNIGHT:{ 
                    while(pt){
                        points += 300; 
                        points += 1 * move_kn(board, pt, Color(i), true).size();
                        pt &= pt -1;
                }
                break;
            }
                case BISHOP:{
                    while(pt){
                    points += 320; 
                    points += 1 * move_dg(board, pt, Color(i), true).size();
                    pt &= pt -1; 
                }
                    break;
                }
                case ROOK:{
                    while(pt){
                    points += 450;
                    points += 0.5 * move_rc(board, pt, Color(i), true).size();
                    pt &= pt -1;
                    }
                    break;
                }
                case QUEEN:{
                    while(pt){
                    points += 800;
                    points += 1 * move_q(board,pt, Color(i),  true).size();
                    pt &= pt -1;
                    }
                    break;
                }
                default: return 0;
            }
        }
    }
    return points;
}
//std::vector<Move> find_best_move(Board board, int top, int depth, int curr_depth){}

