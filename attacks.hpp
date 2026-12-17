#pragma once
#include <array>
#include <cstdint>
#include <random>

inline constexpr std::array<uint64_t, 64> KNIGHT_ATTACKS = [](){
    int move_idx[8] = {6,-6,10,-10,15,-15,17,-17};
    int new_row[8] = {1,-1,1,-1,2,-2,2,-2};
    std::array<uint64_t, 64> table{}; 
    for(int i = 0; i < 64; i++){
        uint64_t temp = 0ULL;
        for(int j = 0; j < 8; j++){
            int move = move_idx[j];
            int target = move + i;
            if(target > 63 || target < 0){continue;}
            if(target / 8 != (i / 8) + new_row[j]){continue;}
            
            temp |= (1ULL << target);
        }
        table[i] = temp;
    }
    return table;
}();

inline constexpr std::array<uint64_t, 64> KING_ATTACKS = [](){
    int moves_idx[8] = {-7,-8,-9,-1,1,7,8,9};
    int new_row[8] = {-1,-1,-1,0,0,1,1,1};
    std::array<uint64_t, 64> table{};
    for(int j = 0; j < 64; j++){
        uint64_t temp = 0ULL;
        for(int i = 0; i < 8; i++){
            int move = moves_idx[i];
            int target = move + i;
            if(target > 63 || target < 0){continue;}
            if((target) / 8 != (j / 8) + new_row[i]){continue;}
            temp |= (1ULL << target);
        }
        table[j] = temp;
}
    return table;
}();

inline constexpr std::array<std::array<uint64_t, 64>, 2> PAWN_ATTACKS = [](){
    std::array<std::array<uint64_t, 64>,2> table{};
    int move_idx[2] = {7,9}; 
    for(int i = 0; i < 2; i++){
        int sign = i == 0 ? -1 : 1;
        for(int sq = 0; sq < 64; sq++){
            uint64_t temp = 0ULL;
            for(int m : move_idx){
                int target = sq + sign * m;
                int row1 = sq / 8;
                if(target > 63 || target < 0){continue;}
                int row2 = target/8;
                if(row1 != row2 +(-1*sign)){continue;}
                temp |= (1ULL << target);
        }
        table[i][sq] = temp;
    }
    }
    return table;
}();

// ROOK FUNCS
inline constexpr std::array<uint64_t, 64> ROOK_LINES = [](){
    std::array<uint64_t, 64> table{};
    for(int sq = 0; sq < 64; sq++){
            uint64_t temp;

        int rowstart = (sq/8)*8;
        int col = sq%8;
        for(int i = 1; i <= 6; i++){
            temp |= (1ULL << (rowstart+i));
            temp |= (1ULL << (col+8*i));
        }
        temp &= ~(1ULL << sq);
        table[sq] = temp;
    }
    return table;
}
inline std::array<Bitboard, 64> ROOK_MAGICS{};
inline constexpr std::array<std::array<uint64_t, 4096>, 64> ROOK_ATTACK{}; 

Bitboard calc_rook_attacks(int sq, Bitboard blocks){
    Bitboard attacks = 0ULL;
        int col = sq%8;
        int row = sq/8;
        
    for(int gr = 1; gr <= 7-col; gr++){
        Bitboard temp = (1ULL << (sq + gr));
        attacks |= temp;
        if(blocks & temp){break;}
    }
    for (int gl = 1; gl <= col; gl++) {
        Bitboard temp = 1ULL << (sq - gl);
        attacks |= temp;
        if (blocks & temp) break;
    }

    for (int gu = 1; gu <= 7 - row; gu++) {
        Bitboard temp = 1ULL << (sq + gu * 8);
        attacks |= temp;
        if (blocks & temp) break;
    }

    for (int gd = 1; gd <= row; gd++) {
        Bitboard temp = 1ULL << (sq - gd * 8);
        attacks |= temp;
        if (blocks & temp) break;
    }
    return attacks;
}

Bitboard blocker_layout(int combo_id, Bitboard mask){
    Bitboard blockers = 0ULL;
    int bit_index = 0;
    while(mask){
    int sq = __builtin_ctzll(mask);

    if(combo_id & (1 << bit_index)){
        blockers |= (1ULL << sq);
    }
    
    mask &= mask - 1;
    bit_index++;
}
return blockers;
}

inline std::array<Bitboard, 64> BISHOP_MAGICS{};

void get_magic_numbers(bool is_bishop){
    std::mt19937_64
    const int shift = is_bishop ? 55 : 52;

    for(int sq = 0; sq < 64; sq++){
        Bitboard mask = is_bishop ? BISHOP_LINES[sq] : ROOK_LINES[sq];
        int num_bits = __builtin_popcountll(mask);
        int num_combos = 1 << numbits;

        // create all moves 
        std::array<uint64_t, 4096> blockers{};
        std::array<uint64_t, 4096> attacks{};

        for(int combo_id = 0; combo_id < num_combos; combo_id++){
            blockers[combo_id] = blocker_layout(combo_id, mask);
            attacks[i] = is_bishop ? calc_bishop_attacks_slow(sq,  blockers[combo_id]) : calc_rook_attacks_slow(sq,  blockers[combo_id]);        }
        
        while(true){
            uint64_t magic_int = rng() & rng() & rng();
            
            if(__builtin_popcountll((mask * magic_int) & 0xFF00000000000000ULL) < 6){
                continue;
            }

            std::array<Bitboard, 4096> used_table{};
            std::array<bool, 4096> occupied{};
             bool collision;

            for (int combo_id = 0; combo_id < num_combos; combo_id++) {
                uint64_t hash = (blockers[combo_id] * magic_int) >> 52;
                
                if(!occupied[hash]){
                    occupied[hash] == true;
                    used_table[hash] = attacks[combo_id];
                }
                else if(used_table[hash] != attacks[combo_id]){
                    collision = true
                    break;
                } 
            }

            if (!collision) {
                if (is_bishop) {
                    BISHOP_MAGICS[sq] = magic;
                    for (int i = 0; i < 512; i++) BISHOP_ATTACKS[sq][i] = used_table[i];
                } else {
                    ROOK_MAGICS[sq] = magic;
                    for (int i = 0; i < 4096; i++) ROOK_ATTACKS[sq][i] = used_table[i];
                }
                break;
            }
        }
    }
}

inline Bitboard get_rook_moves(int sq, Bitboard all_pieces){
    Bitboard blocker = allpieces * ROOK_LINES[sq];
    uint64_t hash = (blocker * ROOK_MAGICS[sq]) >> 52;
    return ROOK_ATTACK[sq][hash]; 
}

// BISHOP FUNCS
inline constexpr std::array<uint64_t, 64> BISHOP_LINES = [](){
    std::array<uint64_t, 64> table{};
    for(int sq = 0; sq < 64; sq++){
        Bitboard temp = 0ULL;
        int col = sq % 8;
        int row = sq / 8;             
        int top_l = sq - 9 * std::min(row, col);       
        int bot_l = sq + 7 * (7-std::min(row, col));
        int top_r = sq - 7 * std::min(row, 7 - col);
        int bot_r = sq + 9 * (7-std::min(row, 7 - col));

        for(int i = top_l +9 ; i < bot_r; i+=9){
            temp |= (1ULL << i);
        }
         for(int i = top_r + 7; i < bot_l; i+=7){
            temp |= (1ULL << i);
        }
        temp &= ~(1ULL << sq);
        table[sq] = temp;
}
    return table;
}();

inline constexpr std::array<std::array<uint64_t, 4096>, 64> BISHOP_ATTACK{}; 

Bitboard calc_bishop_attacks(int sq, Bitboard blocks){
    Bitboard attacks = 0ULL;
        int col = sq%8;
        int row = sq/8;
        
    for(int gr = 1; gr <= 7-col; gr++){
        Bitboard temp = (1ULL << (sq + gr));
        attacks |= temp;
        if(blocks & temp){break;}
    }
    for (int gl = 1; gl <= col; gl++) {
        Bitboard temp = 1ULL << (sq - gl);
        attacks |= temp;
        if (blocks & temp) break;
    }

    for (int gu = 1; gu <= 7 - row; gu++) {
        Bitboard temp = 1ULL << (sq + gu * 8);
        attacks |= temp;
        if (blocks & temp) break;
    }

    for (int gd = 1; gd <= row; gd++) {
        Bitboard temp = 1ULL << (sq - gd * 8);
        attacks |= temp;
        if (blocks & temp) break;
    }
    return attacks;
}

inline Bitboard get_rook_moves(int sq, Bitboard all_pieces){
    Bitboard blocker = allpieces * ROOK_LINES[sq];
    uint64_t hash = (blocker * ROOK_MAGICS[sq]) >> 52;
    return ROOK_ATTACK[sq][hash]; 
}