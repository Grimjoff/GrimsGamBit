#include "board.h"
#include "movegen.h"

std::vector<Move> move_rc(const Board& board, Bitboard pt){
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
            if((board.occupied[board.whoseTurn] >> (sq+move)) & 1){continue;}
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
    using MoveGen = std::vector<Move>(*)(const Board&, Bitboard);
    const MoveGen generators[6] = { move_kn, move_rc, move_dg, move_k, move_q, move_p };
    int sq = __builtin_ctzll(board.pieces[!board.whoseTurn][KING]);
    for(int i = 0; i < 6; i++){
        std::vector<Move> moves = generators[i](board, board.pieces[board.whoseTurn][i]);
        for(Move move : moves){
            if(sq == move.to){return true;}
        }
    }
    return false;
};


uint64_t get_perft_rec(Board& board, int depth, int curr_depth){
    if(can_take_king(board)){return 0;}
    if(curr_depth == depth){return 1;}
    using MoveGen = std::vector<Move>(*)(const Board&, Bitboard);
    const MoveGen generators[6] = { move_kn, move_rc, move_dg, move_k, move_q, move_p };
    uint64_t  amount_moves = 0;
    for(int i = 0; i < 6; i++){
        std::vector<Move> moves = generators[i](board, board.pieces[board.whoseTurn][i]);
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
float bonus_points(Board& board, Bitboard pt, Piece type){
    float points = 0;
    uint64_t bonus_sq;
    Bitboard copy = pt;
    switch(type){
        case PAWN: {
            bonus_sq = 258704670720;
            while(pt){
                int sq = __builtin_ctzll(pt);
                points += ((bonus_sq >> sq) & 1) ? 0.2 : 0;
                points += (is_next_row(sq, sq-9) && (copy >> (sq - 9) & 1)) ? 0.1 : 0;
                points += (is_next_row(sq, sq-7) && copy >> (sq - 7) & 1) ? 0.1 : 0;
                points += 1;
                pt &= pt - 1;}
            break;}

        case KING:{
            if(get_total_piece_amount(board) >= 20){
                int sq = __builtin_ctzll(pt);
                int row = (sq - sq % 8)/8;
                if(row > 1 && row < 7){
                   points -= 1; 
                }
                break;
            }
        }
        case KNIGHT:{ 
            points += 3; 
            points += 0.05 * move_kn(board, pt).size();
            break;
        }
        case BISHOP:{
            points = 3.2; 
            points = 0.05 * move_dg(board, pt).size();
            break;
        }
        case ROOK:{
            points = 4.5;
            points = 0.2 * move_rc(board, pt).size();
            break;
        }
        case QUEEN:{
            points += 8;
            points += 0.3 * move_q(board,pt).size();
            break;
        }
        default: return 0;
    }
    return points;
}

float evaluate_pos(Board& board){
    float white = 0;        
    float black = 0;

    for(int i = 0; i < 6; i++){
        white += 1;
        black += 2;
    }
    return white+black;
}