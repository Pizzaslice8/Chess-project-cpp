#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#define MAX 0x7fffffff
#define MIN -0x80000000
#define HALF_MAX 0x2fffffff
#define HALF_MIN -0x2fffffff
#define SPACE_SIZE 0x800000
#define EMPTY_SEED 0xF507F230450691BU
#define ZOBRIST_WCS 0x7A44023D058C0AFU
#define ZOBRIST_WCL 0x1548865A66A407C4U
#define ZOBRIST_BCS 0xF397C2CD73E605DU
#define ZOBRIST_BCL 0xB9697CCBCD8311EU
#define ZOBRIST_WHITE_TO_MOVE 0xC2A427E56F8ED21U
#define ZOBRIST_BLACK_TO_MOVE 0x10115F7180C695A8U
#define BIT_COUNT(x) (__builtin_popcountll(x))
#define TRAILING_ZEROS(x) (__builtin_ctzll(x))
#define GET_X(square) ((square) % 8)
#define GET_Y(square) ((square) / 8)
#define DISTANCE_SQUARED(x1, y1, x2, y2) (((x2) - (x1)) * ((x2) - (x1)) - ((y2) - (y1)) * ((y2) - (y1)))
#define PARSE_SQUARE(alpha, numeric) (((numeric) - 49) * 8 + ((alpha) - 97))
#define COLOR(piece) (((piece) % 2) == 0)
#define MODIFIER(color) ((color) * 2 - 1)
#define ROOK_DX 1, 0, -1, 0
#define ROOK_DY 0, 1, 0, -1
#define BISHOP_DX 1, 1, -1, -1
#define BISHOP_DY -1, 1, 1, -1
#define FULL 18446744073709551615

/*
TO DO:

sortHistory()
update eval
move ordering
endgame checks
passed pawn check
simple checkmate algorithm
inside of evalDepth:
1. transposition table
2. null move pruning
3. principal variation
4. minimax and alpha-beta
5. store result in history table
6. return result
*/

const uint64_t u = 1U;

const int rookDx[] = {1, 0, -1, 0};
const int rookDy[] = {0, 1, 0, -1};
const int bishopDx[] = {1, 1, -1, -1};
const int bishopDy[] = {-1, 1, 1, -1};
const int knightBonus[] = {
    -12, -10, -8, -8, -8, -8, -10, -12, -10, -10, -8, -5, -5, -8, -10, -10,
    -5, 0, 5, 5, 5, 5, 0, -5, -2, 0, 5, 5, 5, 5, 0, -2, 0, 2, 8, 10, 10, 10, 2, 0,
    -5, 0, 5, 8, 8, 5, 0, -5, -8, -8, -5, -5, -5, -5, -8, -8, -12, -5, -5, -5,
    -5, -5, -5, -12
};
const uint64_t whitePawnVision[] = {
0x200U, 0x500U, 0xa00U, 0x1400U, 0x2800U, 0x5000U, 0xa000U, 0x4000U, 0x20000U, 0x50000U, 0xa0000U, 0x140000U,
0x280000U, 0x500000U, 0xa00000U, 0x400000U, 0x2000000U, 0x5000000U, 0xa000000U, 0x14000000U, 0x28000000U,
0x50000000U, 0xa0000000U, 0x40000000U, 0x200000000U, 0x500000000U, 0xa00000000U, 0x1400000000U, 0x2800000000U,
0x5000000000U, 0xa000000000U, 0x4000000000U, 0x20000000000U, 0x50000000000U, 0xa0000000000U, 0x140000000000U,
0x280000000000U, 0x500000000000U, 0xa00000000000U, 0x400000000000U, 0x2000000000000U, 0x5000000000000U,
0xa000000000000U, 0x14000000000000U, 0x28000000000000U, 0x50000000000000U, 0xa0000000000000U, 0x40000000000000U,
0x200000000000000U, 0x500000000000000U, 0xa00000000000000U, 0x1400000000000000U, 0x2800000000000000U,
0x5000000000000000U, 0xa000000000000000U, 0x4000000000000000U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U
};
const uint64_t blackPawnVision[] = {
0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0x2U, 0x5U, 0xaU, 0x14U, 0x28U, 0x50U, 0xa0U, 0x40U, 0x200U, 0x500U,
0xa00U, 0x1400U, 0x2800U, 0x5000U, 0xa000U, 0x4000U, 0x20000U, 0x50000U, 0xa0000U, 0x140000U, 0x280000U,
0x500000U, 0xa00000U, 0x400000U, 0x2000000U, 0x5000000U, 0xa000000U, 0x14000000U, 0x28000000U, 0x50000000U,
0xa0000000U, 0x40000000U, 0x200000000U, 0x500000000U, 0xa00000000U, 0x1400000000U, 0x2800000000U, 0x5000000000U,
0xa000000000U, 0x4000000000U, 0x20000000000U, 0x50000000000U, 0xa0000000000U, 0x140000000000U, 0x280000000000U,
0x500000000000U, 0xa00000000000U, 0x400000000000U, 0x2000000000000U, 0x5000000000000U, 0xa000000000000U,
0x14000000000000U, 0x28000000000000U, 0x50000000000000U, 0xa0000000000000U, 0x40000000000000U
};
const uint64_t kingVision[] = {
0x302U, 0x705U, 0xe0aU, 0x1c14U, 0x3828U, 0x7050U, 0xe0a0U, 0xc040U, 0x30203U, 0x70507U, 0xe0a0eU, 0x1c141cU,
0x382838U, 0x705070U, 0xe0a0e0U, 0xc040c0U, 0x3020300U, 0x7050700U, 0xe0a0e00U, 0x1c141c00U, 0x38283800U,
0x70507000U, 0xe0a0e000U, 0xc040c000U, 0x302030000U, 0x705070000U, 0xe0a0e0000U, 0x1c141c0000U, 0x3828380000U,
0x7050700000U, 0xe0a0e00000U, 0xc040c00000U, 0x30203000000U, 0x70507000000U, 0xe0a0e000000U, 0x1c141c000000U,
0x382838000000U, 0x705070000000U, 0xe0a0e0000000U, 0xc040c0000000U, 0x3020300000000U, 0x7050700000000U,
0xe0a0e00000000U, 0x1c141c00000000U, 0x38283800000000U, 0x70507000000000U, 0xe0a0e000000000U, 0xc040c000000000U,
0x302030000000000U, 0x705070000000000U, 0xe0a0e0000000000U, 0x1c141c0000000000U, 0x3828380000000000U,
0x7050700000000000U, 0xe0a0e00000000000U, 0xc040c00000000000U, 0x203000000000000U, 0x507000000000000U,
0xa0e000000000000U, 0x141c000000000000U, 0x2838000000000000U, 0x5070000000000000U, 0xa0e0000000000000U,
0x40c0000000000000U
};
const uint64_t knightVision[] = {
0x20400U, 0x50800U, 0xa1100U, 0x142200U, 0x284400U, 0x508800U, 0xa01000U, 0x402000U, 0x2040004U, 0x5080008U,
0xa110011U, 0x14220022U, 0x28440044U, 0x50880088U, 0xa0100010U, 0x40200020U, 0x204000402U, 0x508000805U,
0xa1100110aU, 0x1422002214U, 0x2844004428U, 0x5088008850U, 0xa0100010a0U, 0x4020002040U, 0x20400040200U,
0x50800080500U, 0xa1100110a00U, 0x142200221400U, 0x284400442800U, 0x508800885000U, 0xa0100010a000U, 0x402000204000U,
0x2040004020000U, 0x5080008050000U, 0xa1100110a0000U, 0x14220022140000U, 0x28440044280000U, 0x50880088500000U,
0xa0100010a00000U, 0x40200020400000U, 0x204000402000000U, 0x508000805000000U, 0xa1100110a000000U, 0x1422002214000000U,
0x2844004428000000U, 0x5088008850000000U, 0xa0100010a0000000U, 0x4020002040000000U, 0x400040200000000U,
0x800080500000000U, 0x1100110a00000000U, 0x2200221400000000U, 0x4400442800000000U, 0x8800885000000000U,
0x100010a000000000U, 0x2000204000000000U, 0x4020000000000U, 0x8050000000000U, 0x110a0000000000U, 0x22140000000000U,
0x44280000000000U, 0x88500000000000U, 0x10a00000000000U, 0x20400000000000U
};
const uint64_t bishopVision[] = {
0x8040201008040200U, 0x80402010080500U, 0x804020110a00U, 0x8041221400U, 0x182442800U, 0x10204885000U,
0x102040810a000U, 0x102040810204000U, 0x4020100804020002U, 0x8040201008050005U, 0x804020110a000aU, 0x804122140014U,
0x18244280028U, 0x1020488500050U, 0x102040810a000a0U, 0x204081020400040U, 0x2010080402000204U, 0x4020100805000508U,
0x804020110a000a11U, 0x80412214001422U, 0x1824428002844U, 0x102048850005088U, 0x2040810a000a010U, 0x408102040004020U,
0x1008040200020408U, 0x2010080500050810U, 0x4020110a000a1120U, 0x8041221400142241U, 0x182442800284482U,
0x204885000508804U, 0x40810a000a01008U, 0x810204000402010U, 0x804020002040810U, 0x1008050005081020U,
0x20110a000a112040U, 0x4122140014224180U, 0x8244280028448201U, 0x488500050880402U, 0x810a000a0100804U,
0x1020400040201008U, 0x402000204081020U, 0x805000508102040U, 0x110a000a11204080U, 0x2214001422418000U,
0x4428002844820100U, 0x8850005088040201U, 0x10a000a010080402U, 0x2040004020100804U, 0x200020408102040U,
0x500050810204080U, 0xa000a1120408000U, 0x1400142241800000U, 0x2800284482010000U, 0x5000508804020100U,
0xa000a01008040201U, 0x4000402010080402U, 0x2040810204080U, 0x5081020408000U, 0xa112040800000U, 0x14224180000000U,
0x28448201000000U, 0x50880402010000U, 0xa0100804020100U, 0x40201008040201U
};
const uint64_t rookVision[] = {
0x1010101010101feU, 0x2020202020202fdU, 0x4040404040404fbU, 0x8080808080808f7U, 0x10101010101010efU,
0x20202020202020dfU, 0x40404040404040bfU, 0x808080808080807fU, 0x10101010101fe01U, 0x20202020202fd02U,
0x40404040404fb04U, 0x80808080808f708U, 0x101010101010ef10U, 0x202020202020df20U, 0x404040404040bf40U,
0x8080808080807f80U, 0x101010101fe0101U, 0x202020202fd0202U, 0x404040404fb0404U, 0x808080808f70808U,
0x1010101010ef1010U, 0x2020202020df2020U, 0x4040404040bf4040U, 0x80808080807f8080U, 0x1010101fe010101U,
0x2020202fd020202U, 0x4040404fb040404U, 0x8080808f7080808U, 0x10101010ef101010U, 0x20202020df202020U,
0x40404040bf404040U, 0x808080807f808080U, 0x10101fe01010101U, 0x20202fd02020202U, 0x40404fb04040404U,
0x80808f708080808U, 0x101010ef10101010U, 0x202020df20202020U, 0x404040bf40404040U, 0x8080807f80808080U,
0x101fe0101010101U, 0x202fd0202020202U, 0x404fb0404040404U, 0x808f70808080808U, 0x1010ef1010101010U,
0x2020df2020202020U, 0x4040bf4040404040U, 0x80807f8080808080U, 0x1fe010101010101U, 0x2fd020202020202U,
0x4fb040404040404U, 0x8f7080808080808U, 0x10ef101010101010U, 0x20df202020202020U, 0x40bf404040404040U,
0x807f808080808080U, 0xfe01010101010101U, 0xfd02020202020202U, 0xfb04040404040404U, 0xf708080808080808U,
0xef10101010101010U, 0xdf20202020202020U, 0xbf40404040404040U, 0x7f80808080808080U
};
uint64_t* rookAttacks[64], *bishopAttacks[64];
typedef struct {
    int start;
    int end;
} Move;
typedef struct {
    uint64_t zobrist;
    int eval;
    Move move;
    int depth;
    int bound;
} Info;
typedef struct {
    int toMove;
    int wcs;
    int wcl;
    int bcs;
    int bcl;
    int epSquare;
    int halfmove;
} PositionData;
typedef struct {
    int total;
    int material;
    int pieceActivity;
    int centralControl;
    int kingSafety;
    int space;
    int advancedRooks;
    int outposts;
} MetricTotals;
typedef struct {
    int total[64];
    int material[64];
    int pieceActivity[64];
    int centralControl[64];
    int kingSafety[64];
    int space[64];
    int advancedRooks[64];
    int outposts[64];
} Metrics;
typedef struct {
    int eval;
    Move bestMove;
    int special; //0 = normal, -1 = aspiration window, 1 = time exceeded
} Output;
uint64_t zobrist[64][13];
uint64_t zobristStorage[SPACE_SIZE];
Info storage[SPACE_SIZE];
int maxDepth, slot = 0, undoDeep = 0, historyStored = 0;
int64_t limit = 0, nodes = 0;
PositionData posData;
uint64_t pieceBoard[12];
int mailbox[64];
Metrics metrics;
MetricTotals metricTotals;
uint64_t currentZobrist = EMPTY_SEED;
uint64_t undoStackPieces[50][12];
int undoStackData[50][7];
int killerMoves[50];
int history[500][10];
struct timespec generator;
int64_t nanos(void) {
    if (timespec_get(&generator, TIME_UTC) == 0) {
        printf("whoops, int64_t nanos(void)");
        return -9e18;
    }
    return generator.tv_nsec;
}
uint64_t largeRand(void) {
    return ((uint64_t)rand() << 48) | ((uint64_t)rand() << 32) | ((uint64_t)rand() << 16) | (uint64_t)rand(); 
}
int materialWorth(int pieceid) {
    switch (pieceid) {
        case 2: return 90;
        case 3: return -90;
        case 4: return 50;
        case 5: return -50;
        case 6: case 8: return 30;
        case 7: case 9: return -30;
        case 10: return 10;
        case 11: return -10;
        default: return 0;
    }
}
uint64_t fill(int square, uint64_t pieces, int pieceType) {
    int dx[4];
    int dy[4];
    if (pieceType == 4 || pieceType == 5) {
        dx[0] = rookDx[0];
        dy[0] = rookDy[0];
        dx[1] = rookDx[1];
        dy[1] = rookDy[1];
        dx[2] = rookDx[2];
        dy[2] = rookDy[2];
        dx[3] = rookDx[3];
        dy[3] = rookDy[3];
    }
    else {
        dx[0] = bishopDx[0];
        dy[0] = bishopDy[0];
        dx[1] = bishopDx[1];
        dy[1] = bishopDy[1];
        dx[2] = bishopDx[2];
        dy[2] = bishopDy[2];
        dx[3] = bishopDx[3];
        dy[3] = bishopDy[3];
    }
    uint64_t output = u << square;
    for (int i = 0; i < 4; i++) {
        int currentX = GET_X(square) + dx[i];
        int currentY = GET_Y(square) + dy[i];
        while (currentX >= 0 && currentX < 8 && currentY >= 0 && currentY < 8) {
            uint64_t addition = 1L << (currentX + 8 * currentY);
            output |= addition;
            if ((addition & pieces) != 0) break;
            currentX += dx[i];
            currentY += dy[i];
        }
    }
    return output;
}
int occupancyIndex(uint64_t occupancy, uint64_t mask) {
    int index = 0, bitIndex = 0;
    while (mask != 0) {
        uint64_t bit = mask & (-mask);
        if ((occupancy & bit) != 0) index |= 1 << bitIndex;
        mask ^= bit;
        bitIndex++;
    }
    return index;
}
uint64_t getBitboard(int square, uint64_t pieces, int piece) {
    switch (piece) {
        case 0: case 1: return kingVision[square];
        case 2: case 3: return (getBitboard(square, pieces, 4) | getBitboard(square, pieces, 6));
        case 4: case 5: return rookAttacks[square][occupancyIndex(pieces, rookVision[square])];
        case 6: case 7: return bishopAttacks[square][occupancyIndex(pieces, bishopVision[square])];
        case 8: case 9: return knightVision[square];
        case 10: return whitePawnVision[square];
        case 11: return blackPawnVision[square];
        default: return 0U;
    }
}
int countNonzeros(int* array, int size) {
    //COULD BE NULL
    if (array == NULL) return 0;
    int count = 0;
    for (int i = 0; i < size; i++) {
        if (array[i] != 0) count++;
    }
    return count;
}
int translate(int square, int x, int y) {
    int squareX = GET_X(square);
    int squareY = GET_Y(square);
    squareX += x;
    squareY += y;
    if (squareX < 0 || squareX >= 8 || squareY < 0 || squareY >= 8) return -1;
    return 8 * squareY + squareX;
}
int compress(Move move) {
    return (move.end << 4) + move.start;
}
Move extract(int compressed) {
    Move output;
    output.start = compressed % 64;
    output.end = compressed / 64;
    return output;
}
int* getHistory(void) {
    if (historyStored == 0) return NULL;
    size_t sizeNeeded = (size_t)(historyStored);
    int* out = (int*)malloc(sizeNeeded * sizeof(int));
    if (out == NULL) {
        printf("HEAP IS FULL");
        exit(1);
    }
    for (size_t i = 0; i < sizeNeeded; i++) {
        out[i] = history[(int)(i)][0];
    }
    return out;
}
void storeQuietMove(Move move, int depth) {
    int compressed = compress(move);
    for (int i = 0; i < 50; i++) {
        if (killerMoves[i] == 0) {
            killerMoves[i] = compressed;
            break;
        }
    }
    //store history
    int index = -1;
    for (int i = 0; i < historyStored; i++) {
        if (history[i][0] == compressed) {
            index = i;
            break;
        }
    }
    if (index == -1) {
        history[historyStored][0] = compressed;
        historyStored++;
    } else {
        int where = countNonzeros(&(history[index][0]), 10);
        if (where != 10) {
            history[index][where] = compressed;
        }
    }
}
int store(int evaluation, Move bestMove, int depth, int bound) {
    if (slot >= SPACE_SIZE) {
        printf("Out of space...");
        return 1;
    }
    storage[slot].zobrist = currentZobrist;
    storage[slot].eval = evaluation;
    storage[slot].move = bestMove;
    storage[slot].depth = depth;
    storage[slot++].bound = bound;
    return 0;
}
Info* getInfo(void) {
    static Info out;
    for (int i = 0; i < slot; i++) {
        if (currentZobrist == storage[i].zobrist) {
            out.zobrist = currentZobrist;
            out.eval = storage[i].eval;
            out.move = storage[i].move;
            out.depth = storage[i].depth;
            out.bound = storage[i].bound;
            return &out;
        }
    }
    return NULL;
}
int activePieces(void) {
    int activePieces = 0;
    for (int i = 0; i < 64; i++) {
        if (metrics.pieceActivity[i] > 8) activePieces++;
    }
    return activePieces;
}
uint64_t occupiedSquares(int color) {
    if (color == 2) return occupiedSquares(1) | occupiedSquares(0);
    if (color) return pieceBoard[0] | pieceBoard[2] | pieceBoard[4] | pieceBoard[6] | pieceBoard[8] | pieceBoard[10];
    return pieceBoard[1] | pieceBoard[3] | pieceBoard[5] | pieceBoard[7] | pieceBoard[9] | pieceBoard[11];
}
int isEmpty(int square) {
    return (occupiedSquares(2) & (u << square)) == 0;
}
int piecePresent(int square, int pieceid) {
    return (pieceBoard[pieceid] & (u << square)) != 0;
}
int kingSquare(int color) {
    return TRAILING_ZEROS(pieceBoard[1-color]);
}
int sizeOfKingBox(int checkmateMode) {
    if ((checkmateMode > 0) != posData.toMove) return 0;
    int enemyKing = kingSquare(1 - posData.toMove);
    uint64_t heavyPieces = (checkmateMode > 0) ? (pieceBoard[2] | pieceBoard[4]) : (pieceBoard[3] | pieceBoard[5]);
    uint64_t controlledBits = 0U;
    uint64_t heavyCopy = heavyPieces;
    while (heavyCopy != 0) {
        controlledBits |= getBitboard(TRAILING_ZEROS(heavyCopy), occupiedSquares(2), mailbox[TRAILING_ZEROS(heavyCopy)]);
        heavyCopy &= (heavyCopy - 1);
    }
    int currentX, currentY, currentSquare, sizeX = 1, sizeY = 1;
    uint64_t currentBit;
    int kingX = GET_X(enemyKing);
    int kingY = GET_Y(enemyKing);
    for (int i = 0; i < 4; i++) {
        currentX = kingX;
        currentY = kingY;
        currentSquare = currentY * 8 + currentX;
        currentBit = u << currentSquare;
        while (currentX >= 0 && currentX < 8 && currentY >= 0 && currentY < 8 && (currentBit & controlledBits) == 0) {
            if (currentSquare != enemyKing) {
                if (i % 2 == 0) sizeX++;
                else sizeY++;
            }
            currentX += rookDx[i];
            currentY += rookDy[i];
            currentSquare = currentY * 8 + currentX;
            currentBit = 1L << currentSquare;
        }
    }
    return sizeX * sizeY;
}
int isTacticalMove(Move move) {
    int piece = mailbox[move.start];
    if (move.end == posData.epSquare && (piece == 10 || piece == 11)) return 1;
    if (piece == 10 && move.end >= 56) return 1;
    if (piece == 11 && move.end < 8) return 1;
    return !isEmpty(move.end);
}
int sufficientMaterial(void) {
    if (pieceBoard[2] | pieceBoard[3] | pieceBoard[4] | pieceBoard[5] | pieceBoard[10] | pieceBoard[11] == 0) {
        if ((pieceBoard[6] | pieceBoard[8]) != 0 && (pieceBoard[7] | pieceBoard[9]) != 0) return 1;
        if (BIT_COUNT(pieceBoard[6] | pieceBoard[8]) > 2 && pieceBoard[6] != 0) return 1;
        if (BIT_COUNT(pieceBoard[7] | pieceBoard[9]) > 2 && pieceBoard[7] != 0) return 1;
        return 0;
    }
    return 1;
}
double percentEndgame(void) {
    int endgameScore = 0; //the higher, the less of an endgame it is, above 1000 it's a middlegame
    endgameScore += BIT_COUNT(pieceBoard[2] | pieceBoard[3]) * 400; //queens
    endgameScore += BIT_COUNT(pieceBoard[4] | pieceBoard[5]) * 200; //rooks
    endgameScore += BIT_COUNT(pieceBoard[6] | pieceBoard[7] | pieceBoard[8] | pieceBoard[9]) * 50; //bishops and knights
    double output = 1.0 - (endgameScore / 1000.0);
    return (output < 0) ? 0.0 : output;
}
int pawnEndgame(void) {
    //if true, zugzwang may happen at some point -> cancel the null move prune
    return (pieceBoard[2] | pieceBoard[3] | pieceBoard[4] | pieceBoard[5] | pieceBoard[6] | pieceBoard[7] | pieceBoard[8] | pieceBoard[9]) == 0;
}
int simpleCheckmate(void) {
    //0 = no, 1 = ladder - white, 2 = white with queen, 3 = white with rook, -1 = ladder - black, -2 = black with queen, -3 = black with rook
    if ((pieceBoard[6] | pieceBoard[7] | pieceBoard[8] | pieceBoard[9] | pieceBoard[10] | pieceBoard[11]) != 0) return 0;
    int whiteQueens = BIT_COUNT(pieceBoard[2]);
    int blackQueens = BIT_COUNT(pieceBoard[3]);
    int whiteRooks = BIT_COUNT(pieceBoard[4]);
    int blackRooks = BIT_COUNT(pieceBoard[5]);
    int whiteHeavyPieces = whiteQueens + whiteRooks;
    int blackHeavyPieces = blackQueens + blackRooks;
    if (whiteHeavyPieces > 0 && blackHeavyPieces > 0) return 0;
    if (whiteHeavyPieces > 1) return 1;
    if (blackHeavyPieces > 1) return -1;
    if (whiteQueens > 0) return 2;
    if (blackQueens > 0) return -2;
    if (whiteRooks > 0) return 3;
    if (blackRooks > 0) return -3;
    return 0;
}
char (*parseSquareId(int squareid) )[3] {
    static char out[3];
    out[0] = GET_X(squareid) + 97;
    out[1] = GET_Y(squareid) + 49;
    out[2] = '\0';
    return &out;
}
void update(uint64_t squares) {
    if (BIT_COUNT(squares) > 1) {
        uint64_t squaresCopy = squares;
        while (squaresCopy != 0) {
            update(squaresCopy & (-squaresCopy));
            squaresCopy &= (squaresCopy - 1);
        }
    } else if (BIT_COUNT(squares) == 1) {
        int square = TRAILING_ZEROS(squares);
        int piece = mailbox[square];
        if (piece == -1) return;
        int color = COLOR(piece);
        metrics.material[square] = materialWorth(piece);
        int modifier = color ? 1 : -1;
        int sameColorPawn = color ? 10 : 11;
        uint64_t pieceVision = getBitboard(square, occupiedSquares(2), piece);
        if ((pieceVision & (u << 27)) != 0 && piece != 0 && piece != 1) metrics.centralControl[square] += modifier;
        if ((pieceVision & (u << 28)) != 0 && piece != 0 && piece != 1) metrics.centralControl[square] += modifier;
        if ((pieceVision & (u << 35)) != 0 && piece != 0 && piece != 1) metrics.centralControl[square] += modifier;
        if ((pieceVision & (u << 36)) != 0 && piece != 0 && piece != 1) metrics.centralControl[square] += modifier;
        if (piece == 0 || piece == 1) {
            double endgameMod = percentEndgame();
            double kingDistance = DISTANCE_SQUARED(GET_X(square), GET_Y(square), 4.5, 4.5);
            metrics.pieceActivity[square] = round(modifier * (10 - kingDistance * 1.7) * endgameMod);
            int pawnShield = 0;
            if (piecePresent(sameColorPawn, translate(square, 0, modifier))) pawnShield += 10;
            if (piecePresent(sameColorPawn, translate(square, 1, modifier))) pawnShield += 5;
            if (piecePresent(sameColorPawn, translate(square, -1, modifier))) pawnShield += 5;
            metrics.kingSafety[square] = round(modifier * pawnShield * (1 - endgameMod));
        }
        if (piece == 2 || piece == 3) metrics.pieceActivity[square] = modifier * BIT_COUNT(pieceVision) / 2;
        if (piece == 4 || piece == 5) metrics.pieceActivity[square] = modifier * BIT_COUNT(pieceVision);
        if (piece == 8 || piece == 9) {
            int equivalentY = 7 - GET_Y(square);
            int equivalent = GET_X(square) + 8 * equivalentY;
            metrics.pieceActivity[square] = modifier * knightBonus[(piece == 8) ? square : equivalent];
            if (GET_Y(square) == ((piece == 9) ? 4 : 3) || GET_Y(square) == ((piece == 9) ? 5 : 2)) {
                
            } else {

            }
        }
        if (piece == 4) {
            if (GET_Y(square) == 6) metrics.advancedRooks[square] = 15;
            if (GET_Y(square) == 5 || GET_Y(square) == 7) metrics.advancedRooks[square] = 5;
        }
        if (piece == 5) {
            if (GET_Y(square) == 1) metrics.advancedRooks[square] = -15;
            if (GET_Y(square) == 2 || GET_Y(square) == 0) metrics.advancedRooks[square] = -5;
        }
        if (piece == 6 || piece == 7) {

        }
        if (piece == 11 || piece == 12) {

        }
    }
}
int getId(char piece) {
    switch (piece) {
        case 'K': return 0;
        case 'k': return 1;
        case 'Q': return 2;
        case 'q': return 3;
        case 'R': return 4;
        case 'r': return 5;
        case 'B': return 6;
        case 'b': return 7;
        case 'N': return 8;
        case 'n': return 9;
        case 'P': return 10;
        case 'p': return 11;
        default: return -1;
    }
}
char getDisplay(int pieceid) {
    switch (pieceid) {
        case -1: return ' ';
        case 0: return 'K';
        case 1: return 'k';
        case 2: return 'Q';
        case 3: return 'q';
        case 4: return 'R';
        case 5: return 'r';
        case 6: return 'B';
        case 7: return 'b';
        case 8: return 'N';
        case 9: return 'n';
        case 10: return 'P';
        case 11: return 'p';
        default: return '\0';
    }
}
uint64_t legalMovesBasic(int square) {
    uint64_t output = 0U;
    int piece = mailbox[square];
    if (piece == 10) {
        int candidate = translate(square, 1, 1);
        if (candidate != -1 && !isEmpty(candidate) && COLOR(mailbox[candidate]) != COLOR(piece)) output |= (u << candidate);
        candidate = translate(square, -1, 1);
        if (posData.epSquare == candidate && isEmpty(posData.epSquare)) output |= (u << posData.epSquare);
        if (candidate != -1 && !isEmpty(candidate) && COLOR(mailbox[candidate]) != COLOR(piece)) output |= (u << candidate);
        if (posData.epSquare == candidate && isEmpty(posData.epSquare)) output |= (u << posData.epSquare);
        candidate = translate(square, 0, 1);
        if (candidate != -1 && isEmpty(candidate)) {
            output |= (u << candidate);
            candidate = translate(square, 0, 2);
            if (candidate != -1 && isEmpty(candidate) && GET_Y(square) == 1) output |= (u << candidate);
        }
    } else if (piece == 11) {
        int candidate = translate(square, 1, -1);
        if (candidate != -1 && !isEmpty(candidate) && COLOR(mailbox[candidate]) != COLOR(piece)) output |= (u << candidate);
        candidate = translate(square, -1, -1);
        if (candidate != -1 && !isEmpty(candidate) && COLOR(mailbox[candidate]) != COLOR(piece)) output |= (u << candidate);
        candidate = translate(square, 0, -1);
        if (candidate != -1 && isEmpty(candidate)) {
            output |= (u << candidate);
            candidate = translate(square, 0, -2);
            if (candidate != -1 && isEmpty(candidate) && GET_Y(square) == 6) output |= (u << candidate);
        }
        if (posData.epSquare == square && isEmpty(posData.epSquare)) output |= (u << posData.epSquare);
    } else {
        uint64_t squares = getBitboard(square, occupiedSquares(2), piece);
        while (squares != 0) {
            int p = mailbox[TRAILING_ZEROS(squares)];
            if (p == -1 || COLOR(p) != COLOR(piece) && p != 0 && p != 1) {
                output |= (squares & (-squares));
            }
            squares &= (squares - 1);
        }
    }
    return output;
}
int inCheck(void) {
    int king = TRAILING_ZEROS(pieceBoard[posData.toMove ? 0 : 1]);
    uint64_t attackMap = 0U;
    uint64_t occupied = occupiedSquares(posData.toMove ? 0 : 1);
    while (occupied != 0) {
        attackMap |= getBitboard(TRAILING_ZEROS(occupied), occupiedSquares(2), mailbox[TRAILING_ZEROS(occupied)]);
        occupied &= (occupied - 1);
    }
    return (attackMap & (u << king)) != 0;
}
void makeMove(Move move) {
    memcpy(undoStackPieces[undoDeep], pieceBoard, sizeof(pieceBoard));
    memcpy(undoStackData[undoDeep++], &posData, sizeof(PositionData));
    int piece = mailbox[move.start];
    int captured = mailbox[move.end];
    if (piece != 10 && piece != 11 && posData.epSquare != -1) {
        currentZobrist ^= zobrist[posData.epSquare][12];
        posData.epSquare = -1;
    }
    posData.halfmove++;
    if (captured != -1) {
        posData.halfmove = 0;
        if (move.end == 0 && captured == 4) {
            posData.wcl = 0;
            currentZobrist ^= ZOBRIST_WCL;
        }
        if (move.end == 7 && captured == 4) {
            posData.wcs = 0;
            currentZobrist ^= ZOBRIST_WCS;
        }
        if (move.end == 56 && captured == 5) {
            posData.bcl = 0;
            currentZobrist ^= ZOBRIST_BCL;
        }
        if (move.end == 63 && captured == 5) {
            posData.bcs = 0;
            currentZobrist ^= ZOBRIST_BCS;
        }
        pieceBoard[captured] ^= (u << move.end);
        currentZobrist ^= zobrist[move.end][12];
    }
    pieceBoard[piece] |= (1L << move.end);
    pieceBoard[piece] ^= (1L << move.start);
    mailbox[move.end] = piece;
    mailbox[move.start] = 0;
    currentZobrist ^= zobrist[move.start][piece];
    currentZobrist ^= zobrist[move.end][piece];
    switch (piece) {
        case 0:
            if (posData.wcs) {
                posData.wcs = 0;
                currentZobrist ^= ZOBRIST_WCS;
            }
            if (posData.wcl) {
                posData.wcl = 0;
                currentZobrist ^= ZOBRIST_WCL;
            }
            if (move.end == 2) {
                pieceBoard[4] |= 8U;
                pieceBoard[4] ^= 1U;
                mailbox[3] = 4;
                mailbox[0] = -1;
                currentZobrist ^= zobrist[0][4];
                currentZobrist ^= zobrist[3][4];
            }
            if (move.end == 6) {
                pieceBoard[4] |= 32U;
                pieceBoard[4] ^= 128U;
                mailbox[5] = 4;
                mailbox[7] = -1;
                currentZobrist ^= zobrist[7][4];
                currentZobrist ^= zobrist[5][4];
            }
            break;
        case 1:
            if (posData.bcs) {
                posData.bcs = 0;
                currentZobrist ^= ZOBRIST_BCS;
            }
            if (posData.bcl) {
                posData.bcl = 0;
                currentZobrist ^= ZOBRIST_BCL;
            }
            if (move.end == 58) {
                pieceBoard[5] |= (u << 59);
                pieceBoard[5] ^= (u << 56);
                mailbox[59] = 5;
                mailbox[56] = -1;
                currentZobrist ^= zobrist[56][5];
                currentZobrist ^= zobrist[59][5];
            }
            break;
        case 4:
            if (move.start == 0 && posData.wcl) {
                posData.wcl = 0;
                currentZobrist ^= ZOBRIST_WCL;
            }
            if (move.start == 7 && posData.wcs) {
                posData.wcs = 0;
                currentZobrist ^= ZOBRIST_WCS;
            }
            break;
        case 5:
            if (move.start == 56 && posData.bcl) {
                posData.bcl = 0;
                currentZobrist ^= ZOBRIST_BCL;
            }
            if (move.start == 63 && posData.bcs) {
                posData.bcs = 0;
                currentZobrist ^= ZOBRIST_BCS;
            }
            break;
        case 10:
            if (move.end == posData.epSquare) {
                int squareid = translate(move.end, 0, -1);
                pieceBoard[11] ^= (u << squareid);
                mailbox[squareid] = -1;
                currentZobrist ^= zobrist[squareid][11];
            }
            if (posData.epSquare != -1) {
                currentZobrist ^= zobrist[posData.epSquare][12];
                posData.epSquare = -1;
            }
            if (GET_Y(move.end) - GET_Y(move.start) == 2) {
                if (mailbox[translate(move.end, 1, 0)] == 11 || mailbox[translate(move.end, -1, 0)] == 11) {
                    posData.epSquare = translate(move.start, 0, 1);
                    currentZobrist ^= zobrist[posData.epSquare][12];
                }
            }
            if (GET_Y(move.end) == 7) {
                pieceBoard[10] ^= (u << move.end);
                pieceBoard[2] |= (u << move.end);
                mailbox[move.end] = 2;
                currentZobrist ^= zobrist[move.end][10];
                currentZobrist ^= zobrist[move.end][2];
            }
            posData.halfmove = 0;
        case 11:
            if (move.end == posData.epSquare) {
                int squareid = translate(move.end, 0, 1);
                pieceBoard[10] ^= (u << squareid);
                mailbox[squareid] = -1;
                currentZobrist ^= zobrist[squareid][10];
            }
            if (posData.epSquare != -1) {
                currentZobrist ^= zobrist[posData.epSquare][12];
                posData.epSquare = -1;
            }
            if (GET_Y(move.end) - GET_Y(move.start) == -2) {
                if (mailbox[translate(move.end, 1, 0)] == 10 || mailbox[translate(move.end, -1, 0)] == 10) {
                    posData.epSquare = translate(move.start, 0, -1);
                    currentZobrist ^= zobrist[posData.epSquare][12];
                }
            }
            if (GET_Y(move.end) == 0) {
                pieceBoard[11] ^= (u << move.end);
                pieceBoard[3] |= (u << move.end);
                mailbox[move.end] = 3;
                currentZobrist ^= zobrist[move.end][11];
                currentZobrist ^= zobrist[move.end][3];
            }
            posData.halfmove = 0;
    }
    posData.toMove = 1 - posData.toMove;
}
void restore(void) {
    undoDeep--;
    memcpy(pieceBoard, undoStackPieces[undoDeep], sizeof(undoStackPieces[undoDeep]));
    memcpy(&posData, undoStackData[undoDeep], sizeof(undoStackData[undoDeep]));
    currentZobrist = EMPTY_SEED;
    memset(mailbox, -1, sizeof(mailbox));
    for (int i = 0; i < 12; i++) {
        uint64_t bitboardCopy = pieceBoard[i];
        while (bitboardCopy != 0) {
            int square = TRAILING_ZEROS(bitboardCopy);
            mailbox[square] = i;
            currentZobrist ^= zobrist[square][i];
            bitboardCopy &= (bitboardCopy - 1);
        }
    }
    currentZobrist ^= posData.toMove ? ZOBRIST_WHITE_TO_MOVE : ZOBRIST_BLACK_TO_MOVE;
    if (posData.wcs) currentZobrist ^= ZOBRIST_WCS;
    if (posData.wcl) currentZobrist ^= ZOBRIST_WCL;
    if (posData.bcs) currentZobrist ^= ZOBRIST_BCS;
    if (posData.bcl) currentZobrist ^= ZOBRIST_BCL;
    if (posData.epSquare != -1) currentZobrist ^= zobrist[posData.epSquare][12];
}
uint64_t legalMoves(int square) {
    long basic = legalMovesBasic(square);
    long basicCopy = basic;
    while (basicCopy != 0) {
        Move candidate = {square, TRAILING_ZEROS(basicCopy)};
        makeMove(candidate);
        posData.toMove = 1 - posData.toMove;
        if (inCheck()) basic ^= (basicCopy & (-basicCopy));
        posData.toMove = 1 - posData.toMove;
        restore();
        basicCopy &= (basicCopy - 1);
    }
    int allowed;
    if (!inCheck()) {
        if (square == 4) {
            if (posData.wcs && isEmpty(5) && isEmpty(6) && piecePresent(7, 4)) {
                allowed = 1;
                pieceBoard[0] = 32U;
                if (inCheck()) allowed = 0;
                pieceBoard[0] = 64U;
                if (inCheck()) allowed = 0;
                pieceBoard[0] = 16U;
                if (allowed) basic |= 64U;
            }
            if (posData.wcl && isEmpty(3) && isEmpty(2) && isEmpty(1) && piecePresent(0, 4)) {
                allowed = 1;
                pieceBoard[0] = 8U;
                if (inCheck()) allowed = 0;
                pieceBoard[0] = 4U;
                if (inCheck()) allowed = 0;
                pieceBoard[0] = 16U;
                if (allowed) basic |= 4U;
            }
        }
        if (square == 60) {
            if (posData.bcs && isEmpty(61) && isEmpty(62) && piecePresent(63, 5)) {
                allowed = 1;
                pieceBoard[1] = (u << 61);
                if (inCheck()) allowed = 0;
                pieceBoard[1] = (u << 62);
                if (inCheck()) allowed = 0;
                pieceBoard[1] = (u << 60);
                if (allowed) basic |= (u << 62);
            }
            if (posData.bcl && isEmpty(59) && isEmpty(58) && isEmpty(57) && piecePresent(56, 5)) {
                allowed = 1;
                pieceBoard[1] = (u << 59);
                if (inCheck()) allowed = 0;
                pieceBoard[1] = (u << 58);
                if (inCheck()) allowed = 0;
                pieceBoard[1] = (u << 60);
                if (allowed) basic |= (u << 58);
            }
        }
    }
    return basic;
}
uint64_t (*generateMoves(void) )[64] {
    static uint64_t output[64];
    uint64_t occupied = occupiedSquares(posData.toMove);
    for (int i = 0; i < 64; i++) {
        if ((occupied & (u << i)) != 0) output[i] = legalMoves(i);
        else output[i] = 0;
    }
    return &output;
}
void display(void) {
    for (int i = 7; i >= 0; i--) {
        for (int j = 0; j < 8; j++) {
            char display = getDisplay(mailbox[i * 8 + j]);
            printf("%c ", display);
        }
        printf("\n");
    }
}
void displayStats(void) {
    printf("Current zobrist hash: %llu\n", currentZobrist);
    printf("In check? %s\n", inCheck() ? "yes" : "no");
    printf("Legal moves: ");
    uint64_t (*moves)[64] = generateMoves();
    for (int i = 0; i < 64; i++) {
        uint64_t moveSet = (*moves)[i];
        char (*temp)[3] = parseSquareId(i);
        char start[3];
        start[0] = (*temp)[0];
        start[1] = (*temp)[1];
        start[2] = '\0';
        while (moveSet != 0) {
            char (*end)[3] = parseSquareId(TRAILING_ZEROS(moveSet));
            printf("%s%s, ", start, *end);
            moveSet &= (moveSet - 1);
        }
    }
    printf("\n");
    printf("Material count: %d\n", metricTotals.material);
    printf("Piece activity differential: %d\n", metricTotals.pieceActivity);
    printf("Central control differential: %d\n", metricTotals.centralControl);
    printf("King safety differential: %d\n", metricTotals.kingSafety);
    printf("Space differential: %d\n", metricTotals.space);
    printf("Advanced rook differential: %d\n", metricTotals.advancedRooks);
    printf("Outposts: %d\n", metricTotals.outposts);
    printf("Number of really active pieces: 0\n");
}
void initializeSliderAttacks(int square, uint64_t mask, int pieceType) {
    int spaceNeeded = 1 << BIT_COUNT(mask); //placeholder
    if (pieceType == 4 || pieceType == 5) {
        if (rookAttacks[square] == NULL) rookAttacks[square] = (uint64_t*)malloc(spaceNeeded * sizeof(uint64_t));
        else rookAttacks[square] = (uint64_t*)realloc(rookAttacks[square], sizeof(rookAttacks[square]) + spaceNeeded * sizeof(uint64_t));
        if (rookAttacks[square] == NULL) {
            printf("HEAP IS FULL");
            exit(1);
        }
    } else {
        if (bishopAttacks[square] == NULL) bishopAttacks[square] = (uint64_t*)malloc(spaceNeeded * sizeof(uint64_t));
        else bishopAttacks[square] = (uint64_t*)realloc(bishopAttacks[square], sizeof(bishopAttacks[square]) + spaceNeeded * sizeof(uint64_t));
        if (bishopAttacks[square] == NULL) {
            printf("HEAP IS FULL");
            exit(1);
        }
    }
    for (int index = 0; index < spaceNeeded; index++) {
        uint64_t occupancy = 0U;
        uint64_t remainingMask = mask;
        int bitIndex = 0;
        while (remainingMask != 0) {
            uint64_t bit = remainingMask & (-remainingMask);
            if ((index & (1 << bitIndex)) != 0) occupancy |= bit;
            remainingMask ^= bit;
            bitIndex++;
        }
        if (pieceType == 4 || pieceType == 5) rookAttacks[square][index] = fill(square, occupancy, pieceType);
        else bishopAttacks[square][index] = fill(square, occupancy, pieceType);
    }
}
int gameStatus(void) {
    int numberOfMoves = 0;
    uint64_t pieces = occupiedSquares(posData.toMove);
    while (pieces != 0) {
        numberOfMoves += BIT_COUNT(legalMoves(TRAILING_ZEROS(pieces)));
        pieces &= (pieces - 1);
    }
    if (numberOfMoves > 0) {
        if (!sufficientMaterial() || posData.halfmove > 100) return 3;
    }
    if (inCheck()) return (posData.toMove ? 2 : 1);
    return 3;
}
int evalQ(int alpha, int beta) {
    for (int i = 0; i < 64; i++) metricTotals.total += metrics.total[i];
    return metricTotals.total;
}
Output evalDepth(int depth, int alpha, int beta, int stop) {
    Move bestMove = {-1, -1};
    Output out = {(posData.toMove ? -2147483648 : 2147483647), bestMove, -1};
    if (!stop) {
        switch (gameStatus()) {
            case 1: 
                out.eval = 2147483647;
                return out;
            case 2: 
                out.eval = -2147483648;
                return out;
            case 3: return out;
        }
        int64_t start = nanos();
        nodes++;
        int alphaOriginal = alpha;
        int betaOriginal = beta;
        int bound = 0;
        uint64_t (*moves)[64] = generateMoves();
        for (int i = 0; i < 64; i++) {
            uint64_t moveSet = (*moves)[i];
            if (moveSet == 0) continue;
            while (moveSet != 0) {
                Move individual = {i, TRAILING_ZEROS(moveSet)};
                int nodeInCheck = inCheck();
                int reduce = depth > 2 && !isTacticalMove(individual) && !nodeInCheck;
                makeMove(individual);
                int potential;
                if (!posData.toMove) {
                    Output trial = evalDepth(depth - 1, alpha, alpha+1, 0);
                    if (trial.eval > alpha) potential = (evalDepth(depth - 1, alpha, beta, 0)).eval;
                    else potential = trial.eval;
                } else {
                    Output trial = evalDepth(depth - 1, beta-1, beta, 0);
                    if (trial.eval < beta) potential = (evalDepth(depth - 1, alpha, beta, 0)).eval;
                    else potential = trial.eval;
                }
                restore();
                if (posData.toMove) {
                    if (potential > out.eval) {
                        out.eval = potential;
                        bestMove.start = individual.start;
                        bestMove.end = individual.end;
                    }
                    if (out.eval > alpha) alpha = out.eval;
                } else {
                    if (potential < out.eval) {
                        out.eval = potential;
                        bestMove.start = individual.start;
                        bestMove.end = individual.end;
                    }
                    if (out.eval < beta) beta = out.eval;
                }
                if (alpha >= beta) {
                    if (!isTacticalMove(individual)) storeQuietMove(individual, depth);
                    break;
                }
            }
        }
        int64_t end = nanos();
        if (end - start > limit) stop = 1;
    }
    out.bestMove = bestMove;
    return out;
}
int initialize(void) {
    srand(427469740);
    for (int i = 0; i < 64; i++) {
        metricTotals.total += metrics.total[i];
        metricTotals.material += metrics.material[i];
        metricTotals.pieceActivity += metrics.pieceActivity[i];
        metricTotals.centralControl += metrics.centralControl[i];
        metricTotals.kingSafety += metrics.kingSafety[i];
        metricTotals.space += metrics.space[i];
        metricTotals.advancedRooks += metrics.advancedRooks[i];
        metricTotals.outposts += metrics.outposts[i];
        for (int j = 0; j < 13; j++) zobrist[i][j] = largeRand();
        mailbox[i] = -1;
        initializeSliderAttacks(i, rookVision[i], 4); // Rook
        initializeSliderAttacks(i, bishopVision[i], 6); // Bishop
    }
    return 0;
}
int main() {
    printf("Initializing... ");
    if (initialize()) {
        printf("failed");
        return 1;
    }
    printf("done\n");
    printf("FEN: ");
    char fen[100];
    fgets(fen, sizeof(fen), stdin);
    int elementNumber = 1, row = 7, column = 0;
    for (int i = 0; i < 100; i++) {
        if (fen[i] == ' ') {
            if (elementNumber == 1 && row != 0) {
                printf("Invalid FEN board: row %d", row);
                return 1;
            }
            elementNumber++;
            continue;
        }
        if (fen[i] == '/') {
            if (column != 8 || elementNumber != 1) {
                printf("Invalid FEN board: row %d", row);
                return 1;
            }
            row--;
            column = 0;
            continue;
        }
        int digit;
        switch (elementNumber) {
            case 1:
                int pieceid = getId(fen[i]);
                digit = fen[i] - 48;
                if (digit > 0 && digit <= 8) {
                    column += digit;
                } else {
                    mailbox[row * 8 + column] = pieceid;
                    pieceBoard[pieceid] |= (u << (row * 8 + column));
                    currentZobrist ^= zobrist[row * 8 + column][pieceid];
                    column++;
                }
                break;
            case 2:
                if (fen[i] == 'w') {
                    posData.toMove = 1;
                    currentZobrist ^= ZOBRIST_WHITE_TO_MOVE;
                } else if (fen[i] == 'b') {
                    posData.toMove = 0;
                    currentZobrist ^= ZOBRIST_BLACK_TO_MOVE;
                } else {
                    printf("Invalid FEN element 2");
                    return 1;
                }
                break;
            case 3:
                switch (fen[i]) {
                    case '-': break;
                    case 'K':
                        posData.wcs = 1;
                        currentZobrist ^= ZOBRIST_WCS;
                        break;
                    case 'Q':
                        posData.wcl = 1;
                        currentZobrist ^= ZOBRIST_WCL;
                        break;
                    case 'k':
                        posData.bcs = 1;
                        currentZobrist ^= ZOBRIST_BCS;
                        break;
                    case 'q':
                        posData.bcl = 1;
                        currentZobrist ^= ZOBRIST_BCL;
                        break;
                    default:
                        printf("Invalid FEN element 3");
                        return 1;
                }
                break;
            case 4:
                digit = fen[i] - 48;
                if (digit >= 0 && digit < 8) {
                    posData.epSquare += 8 * (digit - 1);
                } else if (digit >= 48 && digit < 56) {
                    posData.epSquare += (digit - 49);
                } else if (fen[i] != '-') {
                    printf("Invalid FEN element 4");
                    return 1;
                }
                break;
            case 5:
                posData.halfmove = (int) (fen[i] - 48);
                break;
            case 6: break;
            default:
                printf("Invalid FEN sequence");
                return 1;
        }
    }
    if (posData.epSquare != 0) currentZobrist ^= zobrist[posData.epSquare][12];
    printf("Depth (number of full moves): ");
    scanf("%d", &maxDepth);
    maxDepth *= 2;
    printf("Time limit: ");
    scanf("%d", &limit);
    limit *= 1e9;
    display();
    displayStats();
    if (maxDepth > 0) {
        for (int depth = 1; depth <= maxDepth; depth++) {
            printf("Running at depth: %d\n", depth);
            printf("Calculating...\n");
            int64_t start = nanos();
            Output previous = evalDepth(depth, MIN, MAX, 0);
            int64_t end = nanos();
            double secondsTaken = (start - end) / 1000000000.0;
            double nps = nodes / secondsTaken;
            double evalOut = (previous).eval / 10.0;
            char (*bestStart)[3] = parseSquareId(previous.bestMove.start);
            char (*bestEnd)[3] = parseSquareId(previous.bestMove.end);
            if (previous.special == 1) {
                printf("Search time exceeded at depth %d\n", depth);
                printf("Evaluation: %lf\n", evalOut);
                printf("Best move: %s%s\n", *bestStart, *bestEnd);
                for (int i = 0; i < 64; i++) {
                    if (rookAttacks[i] != NULL) free(rookAttacks[i]);
                    if (bishopAttacks[i] != NULL) free(bishopAttacks[i]);
                    rookAttacks[i] = NULL;
                    bishopAttacks[i] = NULL;
                }
                return 0;
            }
            printf("Evaluation: %lf\n", evalOut);
            printf("Best move: %s%s\n", *bestStart, *bestEnd);
            printf("Nodes per second: %lf\n", nps);
            printf("in %lf seconds\n\n", secondsTaken);
        }
    }
    for (int i = 0; i < 64; i++) {
        if (rookAttacks[i] != NULL) free(rookAttacks[i]);
        if (bishopAttacks[i] != NULL) free(bishopAttacks[i]);
        rookAttacks[i] = NULL;
        bishopAttacks[i] = NULL;
    }
    return 0;
}