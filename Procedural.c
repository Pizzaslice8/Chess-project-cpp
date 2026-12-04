#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <ctype.h>
#include <inttypes.h>

#define RIGHT_BITS_ONLY 0x7fffffffULL
#define LEFT_BITS_ONLY 0xffffffff80000000ULL
#define BASE_LEFT_BIT 0x80000000LL
#define COLOR(p) ((p) % 2 == 1)
#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#define TRAILING_ZEROS(x) (((x) == 0) ? (64) : (__builtin_ctzll(x)))
#define POPCOUNT(x) (__builtin_popcountll(x))

const char escape = 27;

typedef enum {
    PV,
    CUT,
    ALL
} NodeType;
typedef enum {
    BLOCKED,
    PASSED,
    CANDIDATE,
    HELPER
} PasserType;

uint64_t empty, whiteToMove, blackToMove, zobristWCS, zobristWCL, zobristBCS, zobristBCL, nodes = 0ULL;
uint64_t zobrist[64][13];

//moves

int movesStorage[102][218];
int movesStorageQ[5][218];
int legalMoveList[218];
int tacticalMoves[218];
int64_t movesWithScores[218];
int64_t tacticalMovesWithScores[218];
uint64_t absolutePinRestrictions[64];

//references

int getX[] = {
    1, 2, 3, 4, 5, 6, 7, 8,
    1, 2, 3, 4, 5, 6, 7, 8,
    1, 2, 3, 4, 5, 6, 7, 8,
    1, 2, 3, 4, 5, 6, 7, 8,
    1, 2, 3, 4, 5, 6, 7, 8,
    1, 2, 3, 4, 5, 6, 7, 8,
    1, 2, 3, 4, 5, 6, 7, 8,
    1, 2, 3, 4, 5, 6, 7, 8
};
int getY[] = {
    1, 1, 1, 1, 1, 1, 1, 1,
    2, 2, 2, 2, 2, 2, 2, 2,
    3, 3, 3, 3, 3, 3, 3, 3,
    4, 4, 4, 4, 4, 4, 4, 4,
    5, 5, 5, 5, 5, 5, 5, 5,
    6, 6, 6, 6, 6, 6, 6, 6,
    7, 7, 7, 7, 7, 7, 7, 7,
    8, 8, 8, 8, 8, 8, 8, 8
};
int materialWorth[] = {0, 0, 0, 90, -90, 50, -50, 30, -30, 30, -30, 10, -10};
uint64_t whitePassedPawnChecks[64];
uint64_t blackPassedPawnChecks[64];
int quadrant[] = {
    3, 3, 3, 3, 4, 4, 4, 4,
    3, 3, 3, 3, 4, 4, 4, 4,
    3, 3, 3, 3, 4, 4, 4, 4,
    3, 3, 3, 3, 4, 4, 4, 4,
    2, 2, 2, 2, 1, 1, 1, 1,
    2, 2, 2, 2, 1, 1, 1, 1,
    2, 2, 2, 2, 1, 1, 1, 1,
    2, 2, 2, 2, 1, 1, 1, 1
};
uint64_t quadrantref[] = {0xf0f0f0f0ULL, 0xf0f0f0fULL, 0xf0f0f0f00000000ULL, 0xf0f0f0f000000000ULL};
float distanceToCenter[] = {
    4.94975f, 4.30116f, 3.80789f, 3.53553f, 3.53553f, 3.80789f, 4.30116f, 4.94975f, 
    4.30116f, 3.53553f, 2.91548f, 2.54951f, 2.54951f, 2.91548f, 3.53553f, 4.30116f, 
    3.80789f, 2.91548f, 2.12132f, 1.58114f, 1.58114f, 2.12132f, 2.91548f, 3.80789f, 
    3.53553f, 2.54951f, 1.58114f, 0.70711f, 0.70711f, 1.58114f, 2.54951f, 3.53553f, 
    3.53553f, 2.54951f, 1.58114f, 0.70711f, 0.70711f, 1.58114f, 2.54951f, 3.53553f, 
    3.80789f, 2.91548f, 2.12132f, 1.58114f, 1.58114f, 2.12132f, 2.91548f, 3.80789f, 
    4.30116f, 3.53553f, 2.91548f, 2.54951f, 2.54951f, 2.91548f, 3.53553f, 4.30116f, 
    4.94975f, 4.30116f, 3.80789f, 3.53553f, 3.53553f, 3.80789f, 4.30116f, 4.94975f
};
float safetyMultipliers[64][64][13];
int translateSquare[64][8];
uint64_t rankref[] = {
    0xffULL,
    0xff00ULL,
    0xff0000ULL,
    0xff000000ULL,
    0xff00000000ULL,
    0xff0000000000ULL,
    0xff000000000000ULL,
    0xff00000000000000ULL
};
uint64_t fileref[] = {
    0x1010101010100ULL,
    0x2020202020200ULL,
    0x4040404040400ULL,
    0x8080808080800ULL,
    0x10101010101000ULL,
    0x20202020202000ULL,
    0x40404040404000ULL,
    0x80808080808000ULL
};
int knightBonus[] = {
    -12, -10, -8,  -8, -8, -8, -10, -12,
    -10, -10, -8,  -5, -5, -8, -10, -10,
    -5,   0,   5,   5,  5,  5,  0,  -5,
    -2,   0,   5,   5,  5,  5,  0,  -2,
    0,    2,   8,  10, 10, 10,  2,   0,
    -5,   0,   5,   8,  8,  5,  0,  -5,
    -8,  -8,  -5,  -5, -5, -5, -8,  -8,
    -12, -5,  -5,  -5, -5, -5, -5,  -12 
};
uint64_t whiteHoleRef[65536];
uint64_t blackHoleRef[65536];
uint64_t expandTemplate[65536];
uint64_t rookRelevant[65536];
uint64_t bishopRelevant[65536];
int bishopDx[] = {1, 1, -1, -1};
int bishopDy[] = {-1, 1, -1, 1};
int rookDx[] = {1, 0, -1, 0};
int rookDy[] = {0, 1, 0, -1};

//bitboards

uint64_t **bishopAttacks;
uint64_t **rookAttacks;

//position data

int position[7];
uint64_t currentZobrist;
uint64_t pieceBoard[12];
int mailbox[64];
int maxDepth;

//move ordering heuristics

bool killerMoves[4096];
int history[4096];
int historyStored = 0;

//transposition table

bool transpositionOccupied[8388608];
uint64_t zobristStorage[8388608];
uint32_t dataStorage[8388608];

//metrics

int pieceActivity[64];
int material[64];
int centralControl[64];
int kingSafety[64];
int space[64];
int rooksSeventh[64];
int outposts[64];
int undoStack[102][7][64];
uint64_t undoStackActivePieces[102];
int undoDeep = 0;

//misc.

uint64_t pieceSquares = 0ULL;
uint64_t whitePieceSquares = 0ULL;
uint64_t blackPieceSquares = 0ULL;
uint64_t friendlyPieceSquares = 0ULL;
uint64_t enemyPieceSquares = 0ULL;
uint64_t opposingAttackMap = 0ULL;
float passedPawnsCurrentScore = 0.0f;
float currentEndgamePercent = 0.0f;
uint64_t currentActivePieces = 0ULL;

//non-magic bitboards

uint64_t whitePawnVision[] = {
    0x200ULL, 0x500ULL, 0xa00ULL, 0x1400ULL, 0x2800ULL, 0x5000ULL, 0xa000ULL, 0x4000ULL, 0x20000ULL, 0x50000ULL, 0xa0000ULL, 0x140000ULL,
    0x280000ULL, 0x500000ULL, 0xa00000ULL, 0x400000ULL, 0x2000000ULL, 0x5000000ULL, 0xa000000ULL, 0x14000000ULL, 0x28000000ULL,
    0x50000000ULL, 0xa0000000ULL, 0x40000000ULL, 0x200000000ULL, 0x500000000ULL, 0xa00000000ULL, 0x1400000000ULL, 0x2800000000ULL,
    0x5000000000ULL, 0xa000000000ULL, 0x4000000000ULL, 0x20000000000ULL, 0x50000000000ULL, 0xa0000000000ULL, 0x140000000000ULL,
    0x280000000000ULL, 0x500000000000ULL, 0xa00000000000ULL, 0x400000000000ULL, 0x2000000000000ULL, 0x5000000000000ULL,
    0xa000000000000ULL, 0x14000000000000ULL, 0x28000000000000ULL, 0x50000000000000ULL, 0xa0000000000000ULL, 0x40000000000000ULL,
    0x200000000000000ULL, 0x500000000000000ULL, 0xa00000000000000ULL, 0x1400000000000000ULL, 0x2800000000000000ULL,
    0x5000000000000000ULL, 0xa000000000000000ULL, 0x4000000000000000ULL, 0ULL, 0ULL, 0ULL, 0ULL, 0ULL, 0ULL, 0ULL, 0ULL
};
uint64_t blackPawnVision[] = {
    0ULL, 0ULL, 0ULL, 0ULL, 0ULL, 0ULL, 0ULL, 0ULL, 0x2ULL, 0x5ULL, 0xaULL, 0x14ULL, 0x28ULL, 0x50ULL, 0xa0ULL, 0x40ULL, 0x200ULL, 0x500ULL,
    0xa00ULL, 0x1400ULL, 0x2800ULL, 0x5000ULL, 0xa000ULL, 0x4000ULL, 0x20000ULL, 0x50000ULL, 0xa0000ULL, 0x140000ULL, 0x280000ULL,
    0x500000ULL, 0xa00000ULL, 0x400000ULL, 0x2000000ULL, 0x5000000ULL, 0xa000000ULL, 0x14000000ULL, 0x28000000ULL, 0x50000000ULL,
    0xa0000000ULL, 0x40000000ULL, 0x200000000ULL, 0x500000000ULL, 0xa00000000ULL, 0x1400000000ULL, 0x2800000000ULL, 0x5000000000ULL,
    0xa000000000ULL, 0x4000000000ULL, 0x20000000000ULL, 0x50000000000ULL, 0xa0000000000ULL, 0x140000000000ULL, 0x280000000000ULL,
    0x500000000000ULL, 0xa00000000000ULL, 0x400000000000ULL, 0x2000000000000ULL, 0x5000000000000ULL, 0xa000000000000ULL,
    0x14000000000000ULL, 0x28000000000000ULL, 0x50000000000000ULL, 0xa0000000000000ULL, 0x40000000000000ULL
};
uint64_t knightVision[] = {
    0x20400ULL, 0x50800ULL, 0xa1100ULL, 0x142200ULL, 0x284400ULL, 0x508800ULL, 0xa01000ULL, 0x402000ULL, 0x2040004ULL, 0x5080008ULL,
    0xa110011ULL, 0x14220022ULL, 0x28440044ULL, 0x50880088ULL, 0xa0100010ULL, 0x40200020ULL, 0x204000402ULL, 0x508000805ULL,
    0xa1100110aULL, 0x1422002214ULL, 0x2844004428ULL, 0x5088008850ULL, 0xa0100010a0ULL, 0x4020002040ULL, 0x20400040200ULL,
    0x50800080500ULL, 0xa1100110a00ULL, 0x142200221400ULL, 0x284400442800ULL, 0x508800885000ULL, 0xa0100010a000ULL, 0x402000204000ULL,
    0x2040004020000ULL, 0x5080008050000ULL, 0xa1100110a0000ULL, 0x14220022140000ULL, 0x28440044280000ULL, 0x50880088500000ULL,
    0xa0100010a00000ULL, 0x40200020400000ULL, 0x204000402000000ULL, 0x508000805000000ULL, 0xa1100110a000000ULL, 0x1422002214000000ULL,
    0x2844004428000000ULL, 0x5088008850000000ULL, 0xa0100010a0000000ULL, 0x4020002040000000ULL, 0x400040200000000ULL,
    0x800080500000000ULL, 0x1100110a00000000ULL, 0x2200221400000000ULL, 0x4400442800000000ULL, 0x8800885000000000ULL,
    0x100010a000000000ULL, 0x2000204000000000ULL, 0x4020000000000ULL, 0x8050000000000ULL, 0x110a0000000000ULL, 0x22140000000000ULL,
    0x44280000000000ULL, 0x88500000000000ULL, 0x10a00000000000ULL, 0x20400000000000ULL
};
uint64_t kingVision[] = {
    0x302ULL, 0x705ULL, 0xe0aULL, 0x1c14ULL, 0x3828ULL, 0x7050ULL, 0xe0a0ULL, 0xc040ULL, 0x30203ULL, 0x70507ULL, 0xe0a0eULL, 0x1c141cULL,
    0x382838ULL, 0x705070ULL, 0xe0a0e0ULL, 0xc040c0ULL, 0x3020300ULL, 0x7050700ULL, 0xe0a0e00ULL, 0x1c141c00ULL, 0x38283800ULL,
    0x70507000ULL, 0xe0a0e000ULL, 0xc040c000ULL, 0x302030000ULL, 0x705070000ULL, 0xe0a0e0000ULL, 0x1c141c0000ULL, 0x3828380000ULL,
    0x7050700000ULL, 0xe0a0e00000ULL, 0xc040c00000ULL, 0x30203000000ULL, 0x70507000000ULL, 0xe0a0e000000ULL, 0x1c141c000000ULL,
    0x382838000000ULL, 0x705070000000ULL, 0xe0a0e0000000ULL, 0xc040c0000000ULL, 0x3020300000000ULL, 0x7050700000000ULL,
    0xe0a0e00000000ULL, 0x1c141c00000000ULL, 0x38283800000000ULL, 0x70507000000000ULL, 0xe0a0e000000000ULL, 0xc040c000000000ULL,
    0x302030000000000ULL, 0x705070000000000ULL, 0xe0a0e0000000000ULL, 0x1c141c0000000000ULL, 0x3828380000000000ULL,
    0x7050700000000000ULL, 0xe0a0e00000000000ULL, 0xc040c00000000000ULL, 0x203000000000000ULL, 0x507000000000000ULL,
    0xa0e000000000000ULL, 0x141c000000000000ULL, 0x2838000000000000ULL, 0x5070000000000000ULL, 0xa0e0000000000000ULL,
    0x40c0000000000000ULL
};

//magic bitboards

uint64_t bishopMagics[] = {
    0x0002020202020200ULL, 0x0002020202020000ULL, 0x0004010202000000ULL, 0x0004040080000000ULL,
    0x0001104000000000ULL, 0x0000821040000000ULL, 0x0000410410400000ULL, 0x0000104104104000ULL,
    0x0000040404040400ULL, 0x0000020202020200ULL, 0x0000040102020000ULL, 0x0000040400800000ULL,
    0x0000011040000000ULL, 0x0000008210400000ULL, 0x0000004104104000ULL, 0x0000002082082000ULL,
    0x0004000808080800ULL, 0x0002000404040400ULL, 0x0001000202020200ULL, 0x0000800802004000ULL,
    0x0000800400A00000ULL, 0x0000200100884000ULL, 0x0000400082082000ULL, 0x0000200041041000ULL,
    0x0002080010101000ULL, 0x0001040008080800ULL, 0x0000208004010400ULL, 0x0000404004010200ULL,
    0x0000840000802000ULL, 0x0000404002011000ULL, 0x0000808001041000ULL, 0x0000404000820800ULL,
    0x0001041000202000ULL, 0x0000820800101000ULL, 0x0000104400080800ULL, 0x0000020080080080ULL,
    0x0000404040040100ULL, 0x0000808100020100ULL, 0x0001010100020800ULL, 0x0000808080010400ULL,
    0x0000820820004000ULL, 0x0000410410002000ULL, 0x0000082088001000ULL, 0x0000002011000800ULL,
    0x0000080100400400ULL, 0x0001010101000200ULL, 0x0002020202000400ULL, 0x0001010101000200ULL,
    0x0000410410400000ULL, 0x0000208208200000ULL, 0x0000002084100000ULL, 0x0000000020880000ULL,
    0x0000001002020000ULL, 0x0000040408020000ULL, 0x0004040404040000ULL, 0x0002020202020000ULL,
    0x0000104104104000ULL, 0x0000002082082000ULL, 0x0000000020841000ULL, 0x0000000000208800ULL,
    0x0000000010020200ULL, 0x0000000404080200ULL, 0x0000040404040400ULL, 0x0002020202020200ULL
};
uint64_t rookMagics[] = {
    0x0080001020400080ULL, 0x0040001000200040ULL, 0x0080081000200080ULL, 0x0080040800100080ULL,
    0x0080020400080080ULL, 0x0080010200040080ULL, 0x0080008001000200ULL, 0x0080002040800100ULL,
    0x0000800020400080ULL, 0x0000400020005000ULL, 0x0000801000200080ULL, 0x0000800800100080ULL,
    0x0000800400080080ULL, 0x0000800200040080ULL, 0x0000800100020080ULL, 0x0000800040800100ULL,
    0x0000208000400080ULL, 0x0000404000201000ULL, 0x0000808010002000ULL, 0x0000808008001000ULL,
    0x0000808004000800ULL, 0x0000808002000400ULL, 0x0000010100020004ULL, 0x0000020000408104ULL,
    0x0000208080004000ULL, 0x0000200040005000ULL, 0x0000100080200080ULL, 0x0000080080100080ULL,
    0x0000040080080080ULL, 0x0000020080040080ULL, 0x0000010080800200ULL, 0x0000800080004100ULL,
    0x0000204000800080ULL, 0x0000200040401000ULL, 0x0000100080802000ULL, 0x0000080080801000ULL,
    0x0000040080800800ULL, 0x0000020080800400ULL, 0x0000020001010004ULL, 0x0000800040800100ULL,
    0x0000204000808000ULL, 0x0000200040008080ULL, 0x0000100020008080ULL, 0x0000080010008080ULL,
    0x0000040008008080ULL, 0x0000020004008080ULL, 0x0000010002008080ULL, 0x0000004081020004ULL,
    0x0000204000800080ULL, 0x0000200040008080ULL, 0x0000100020008080ULL, 0x0000080010008080ULL,
    0x0000040008008080ULL, 0x0000020004008080ULL, 0x0000800100020080ULL, 0x0000800041000080ULL,
    0x00FFFCDDFCED714AULL, 0x007FFCDDFCED714AULL, 0x003FFFCDFFD88096ULL, 0x0000040810002101ULL,
    0x0001000204080011ULL, 0x0001000204000801ULL, 0x0001000082000401ULL, 0x0001FFFAABFAD1A2ULL
};
int bishopShifts[] = {
    58, 59, 59, 59, 59, 59, 59, 58,
    59, 59, 59, 59, 59, 59, 59, 59,
    59, 59, 57, 57, 57, 57, 59, 59,
    59, 59, 57, 55, 55, 57, 59, 59,
    59, 59, 57, 55, 55, 57, 59, 59,
    59, 59, 57, 57, 57, 57, 59, 59,
    59, 59, 59, 59, 59, 59, 59, 59,
    58, 59, 59, 59, 59, 59, 59, 58
};
int rookShifts[] = {
    52, 53, 53, 53, 53, 53, 53, 52,
    53, 54, 54, 54, 54, 54, 54, 53,
    53, 54, 54, 54, 54, 54, 54, 53,
    53, 54, 54, 54, 54, 54, 54, 53,
    53, 54, 54, 54, 54, 54, 54, 53,
    53, 54, 54, 54, 54, 54, 54, 53,
    53, 54, 54, 54, 54, 54, 54, 53,
    52, 53, 53, 53, 53, 53, 53, 52
};
void freeEverything(void) {
    for (int i = 0; i < 64; i++) {
        free(rookAttacks[i]);
        rookAttacks[i] = NULL;
        free(bishopAttacks[i]);
        bishopAttacks[i] = NULL;
    }
    free(rookAttacks);
    rookAttacks = NULL;
    free(bishopAttacks);
    bishopAttacks = NULL;
}
uint64_t randomLong(void) {
    return (((uint64_t)(rand())) << 48) | (((uint64_t)(rand())) << 32) | (((uint64_t)(rand())) << 16) | ((uint64_t)(rand()));
}
int compareLongs(const void *a, const void *b) {
    int64_t arg1 = *(const int64_t *)a;
    int64_t arg2 = *(const int64_t *)b;

    if (arg1 < arg2) return -1;
    if (arg1 > arg2) return 1;
    return 0;
}
uint64_t getNanos(void) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}
uint64_t relevantRookMask(int square) {
    uint64_t mask = 0ULL;
    int x = square % 8;
    int y = square / 8;
    for (int direction = 0; direction < 4; direction++) {
        int currentX = x;
        int currentY = y;
        while (true) {
            int nextX = currentX + rookDx[direction];
            int nextY = currentY + rookDy[direction];
            if (nextX < 0 || nextX >= 8 || nextY < 0 || nextY >= 8) break;
            // The final square on each ray is not relevant to the hash.
            if (currentX != x || currentY != y) mask |= 1ULL << (currentX + 8 * currentY);
            currentX = nextX;
            currentY = nextY;
        }
    }
    return mask;
}
uint64_t relevantBishopMask(int square) {
    uint64_t mask = 0ULL;
    int x = square % 8;
    int y = square / 8;
    for (int direction = 0; direction < 4; direction++) {
        int currentX = x;
        int currentY = y;
        while (true) {
            int nextX = currentX + bishopDx[direction];
            int nextY = currentY + bishopDy[direction];
            if (nextX < 0 || nextX >= 8 || nextY < 0 || nextY >= 8) break;
            // The final square on each ray is not relevant to the hash.
            if (currentX != x || currentY != y) mask |= 1ULL << (currentX + 8 * currentY);
            currentX = nextX;
            currentY = nextY;
        }
    }
    return mask;
}
uint64_t fillWithRook(int square, uint64_t pieces) {
    uint64_t output = 1ULL << square;
    for (int i = 0; i < 4; i++) {
        int currentX = square % 8 + rookDx[i];
        int currentY = square / 8 + rookDy[i];
        while (currentX >= 0 && currentX < 8 && currentY >= 0 && currentY < 8) {
            uint64_t addition = 1ULL << (currentX + 8 * currentY);
            output |= addition;
            if ((addition & pieces) != 0) break;
            currentX += rookDx[i];
            currentY += rookDy[i];
        }
    }
    return output & ~(1ULL << square);
}
uint64_t fillWithBishop(int square, uint64_t pieces) {
    uint64_t output = 1ULL << square;
    for (int i = 0; i < 4; i++) {
        int currentX = square % 8 + bishopDx[i];
        int currentY = square / 8 + bishopDy[i];
        while (currentX >= 0 && currentX < 8 && currentY >= 0 && currentY < 8) {
            uint64_t addition = 1ULL << (currentX + 8 * currentY);
            output |= addition;
            if ((addition & pieces) != 0) break;
            currentX += bishopDx[i];
            currentY += bishopDy[i];
        }
    }
    return output & ~(1ULL << square);
}
uint64_t buildCheckRay(int checkOrigin, int piece) {
    int king = TRAILING_ZEROS(pieceBoard[1 - position[0]]);
    int deltaX = 0, deltaY = 0;
    switch (piece) {
        case 3: case 4:
            if (getX[king] == getX[checkOrigin-1] || getY[king] == getY[checkOrigin-1])
            return buildCheckRay(checkOrigin, piece + 2); //rook
            else return buildCheckRay(checkOrigin, piece + 4); //bishop
        case 5: case 6:
            if (getX[king] == getX[checkOrigin-1]) {
                if (getY[king] > getY[checkOrigin-1]) deltaY = -1;
                else if (getY[king] < getY[checkOrigin-1]) deltaY = 1;
            } else if (getY[king] == getY[checkOrigin-1]) {
                if (getX[king] > getX[checkOrigin-1]) deltaX = -1;
                else if (getX[king] < getX[checkOrigin-1]) deltaX = 1;
            }
            break;
        case 7: case 8:
            if (getX[king] > getX[checkOrigin-1]) {
                if (getY[king] > getY[checkOrigin-1]) {deltaX = -1; deltaY = -1;}
                else if (getY[king] < getY[checkOrigin-1]) {deltaX = -1; deltaY = 1;}
            } else if (getX[king] < getX[checkOrigin-1]) {
                if (getY[king] > getY[checkOrigin-1]) {deltaX = 1; deltaY = -1;}
                else if (getY[king] < getY[checkOrigin-1]) {deltaX = 1; deltaY = 1;}
            }
            break;
        case 9: case 10: case 11: case 12: return (1ULL << (checkOrigin - 1));
        default: break;
    }
    uint64_t output = 0ULL;
    int square = king + 1;
    while (square != checkOrigin) {
        square += 8 * deltaY + deltaX;
        output |= (1ULL << (square-1));
    }
    return output;
}
int occupancyIndexRook(int squareid, uint64_t occupancy) {
    return (int) (((occupancy & rookRelevant[squareid]) * rookMagics[squareid]) >> rookShifts[squareid]);
}
int occupancyIndexBishop(int squareid, uint64_t occupancy) {
    return (int) (((occupancy & bishopRelevant[squareid]) * bishopMagics[squareid]) >> bishopShifts[squareid]);
}
uint64_t expand(uint64_t occupancy, uint64_t mask) {
    uint64_t m0 = mask;
    uint64_t mk = ~mask << 1;
    for (int i = 0; i < 6; i++) {
        uint64_t mp = mk ^ (mk << 1);
        mp ^= mp << 2;
        mp ^= mp << 4;
        mp ^= mp << 8;
        mp ^= mp << 16;
        mp ^= mp << 32;
        uint64_t mv = mp & mask;
        expandTemplate[i] = mv;
        mask = (mask ^ mv) | (mv >> (1 << i));
        mk &= ~mp;
    }
    for (int i = 5; i >= 0; i--) {
        uint64_t mv = expandTemplate[i];
        uint64_t t = occupancy << (1 << i);
        occupancy = (occupancy & ~mv) | (t & mv);
    }
    return occupancy & m0;
}
uint64_t getBitboard(int square, uint64_t allPieces, int piece) {
    switch (piece) {
        case 1: case 2: return kingVision[square];
        case 3: return getBitboard(square, allPieces, 5) | getBitboard(square, allPieces, 7);
        case 4: return getBitboard(square, allPieces, 6) | getBitboard(square, allPieces, 8);
        case 5: case 6: return rookAttacks[square][occupancyIndexRook(square, allPieces)];
        case 7: case 8: return bishopAttacks[square][occupancyIndexBishop(square, allPieces)];
        case 9: case 10: return knightVision[square];
        case 11: return whitePawnVision[square];
        case 12: return blackPawnVision[square];
        default: return 0ULL; //placeholder
    }
}
uint64_t getCompositeBitboard(uint64_t squares, uint64_t allPieces) {
    uint64_t output = 0ULL;
    while (squares != 0) {
        int squareid = TRAILING_ZEROS(squares);
        output |= getBitboard(squareid, allPieces, mailbox[squareid]);
        squares &= (squares - 1);
    }
    return output;
}
int translate(int square, int x, int y) {
    if (getX[square-1] + x > 8 || getX[square-1] + x < 1) {
        return 0;
    }
    if (getY[square-1] + y > 8 || getY[square-1] + y < 1) {
        return 0;
    }
    return square + x + 8 * y;
}
char getChar(int piece) {
    switch (piece) {
        case 1: return 'K';
        case 2: return 'k';
        case 3: return 'Q';
        case 4: return 'q';
        case 5: return 'R';
        case 6: return 'r';
        case 7: return 'B';
        case 8: return 'b';
        case 9: return 'N';
        case 10: return 'n';
        case 11: return 'P';
        case 12: return 'p';
        default: return '0';
    }
}
int getId(char piece) {
    switch (piece) {
        case 'K': return 1;
        case 'k': return 2;
        case 'Q': return 3;
        case 'q': return 4;
        case 'R': return 5;
        case 'r': return 6;
        case 'B': return 7;
        case 'b': return 8;
        case 'N': return 9;
        case 'n': return 10;
        case 'P': return 11;
        case 'p': return 12;
        default: return 0;
    }
}
bool piecePresent(int piece, int square) {
    if (square == 0) return false;
    return (pieceBoard[piece-1] & (1ULL << (square-1))) != 0;
}
int extractStart(int compressed) {
    return (compressed >> 6) + 1;
}
int extractEnd(int compressed) {
    return (compressed & 0x3f) + 1;
}
uint32_t compressTranspositionData(int eval, int move, int depth, int bound) {
    /*
    Eval: 14 bits
    Move: 12 bits
    Depth: 4 bits (max 15)
    Bound: 2 bits
    Total: 32 bits
    */
    return (uint32_t) ((bound + 1) | ((depth & 15) << 2) | (move << 6) | ((eval + 8192) << 18));
}
int extractTranspositionData(uint32_t compressedData, int what) {
    switch (what) {
        case 0: return ((int) (compressedData >> 18)) - 8192;
        case 1: return ((int) (compressedData >> 6)) & 4095;
        case 2: return ((int) (compressedData >> 2)) & 15;
        case 3: return ((int) (compressedData & 3)) - 1;
    }
    return 0;
}
void storeQuietMove(int move, int depth) {
    int moveStart = extractStart(move) - 1;
    int moveEnd = extractEnd(move) - 1;
    int requiredIndex = (moveStart << 6) | moveEnd;
    killerMoves[requiredIndex] = true;
    history[requiredIndex] = MIN(history[requiredIndex] + 1, 500); //store history
}
void store(int evaluation, int bestMove, int depth, int bound) {
    int index = (int)(currentZobrist & 8388607);
    int depthNow = extractTranspositionData(dataStorage[index], 2);
    if (depth >= depthNow) {
        zobristStorage[index] = currentZobrist;
        dataStorage[index] = compressTranspositionData(evaluation, bestMove, depth, bound);
        transpositionOccupied[index] = true;
    }
}
int getTranspositionIndex() {
    int index = (int)(currentZobrist & 8388607);
    if (transpositionOccupied[index] && currentZobrist == zobristStorage[index]) return index;
    return -1;
}
int compress(int start, int end) {
    //only takes up 12 bits
    return ((start - 1) << 6) | (end - 1);
}
int bishopPairBonus(bool tactical) {
    int whiteBishops = POPCOUNT(pieceBoard[6]);
    int blackBishops = POPCOUNT(pieceBoard[7]);
    int whiteBonus = (whiteBishops >= 2 && tactical) ? 2 : (whiteBishops >= 2 && !tactical) ? 1 : 0;
    int blackBonus = (blackBishops >= 2 && tactical) ? -2 : (blackBishops >= 2 && !tactical) ? -1 : 0;
    return whiteBonus + blackBonus;
}
int activePieces() {
    //test if both sides have a lot of really active pieces
    //if true, then currentCount gives priority to piece activity, king safety, bishop pair, active rooks,
    //if not, give priority to space, outposts
    int reallyActive = 0;
    uint64_t whitePieces = whitePieceSquares;
    uint64_t blackPieces = blackPieceSquares;
    while (whitePieces != 0) {
        if (pieceActivity[TRAILING_ZEROS(whitePieces)] >= 8) reallyActive++;
        whitePieces &= (whitePieces-1);
    }
    while (blackPieces != 0) {
        if (pieceActivity[TRAILING_ZEROS(blackPieces)] <= -8) reallyActive++;
        blackPieces &= (blackPieces-1);
    }
    return reallyActive;
}
int currentCount() {
    for (int i = 0; i < 64; i++) kingSafety[i] = 0;
    int whiteKingSquare = TRAILING_ZEROS(pieceBoard[0]);
    int blackKingSquare = TRAILING_ZEROS(pieceBoard[1]);
    float whiteKingDistance = distanceToCenter[whiteKingSquare];
    float blackKingDistance = distanceToCenter[blackKingSquare];
    float whiteKingActivity = 2 * (10 - whiteKingDistance * 1.7f) * currentEndgamePercent;
    float blackKingActivity = -2 * (10 - blackKingDistance * 1.7f) * currentEndgamePercent;
    float whiteKingSafety = 2 * (10 - whiteKingDistance * 1.7f) * (1 - currentEndgamePercent);
    float blackKingSafety = -2 * (10 - blackKingDistance * 1.7f) * (1 - currentEndgamePercent);
    uint64_t blackPiecesClose = blackPieceSquares & quadrantref[quadrant[whiteKingSquare]-1];
    uint64_t whitePiecesClose = whitePieceSquares & quadrantref[quadrant[blackKingSquare]-1];
    //only include super close pieces
    while (blackPiecesClose != 0) {
        int squareid = TRAILING_ZEROS(blackPiecesClose);
        int newPiece = mailbox[squareid];
        uint64_t thatPieceVision = getBitboard(squareid, pieceSquares, newPiece);
        while (thatPieceVision != 0) {
            int squareSeen = TRAILING_ZEROS(thatPieceVision);
            //factor in how far away squareSeen is to the king and how powerful the seeing piece is
            whiteKingSafety -= safetyMultipliers[whiteKingSquare][squareSeen][newPiece];
            thatPieceVision &= (thatPieceVision - 1);
        }
        blackPiecesClose &= (blackPiecesClose - 1);
    }
    while (whitePiecesClose != 0) {
        int squareid = TRAILING_ZEROS(whitePiecesClose);
        int newPiece = mailbox[squareid];
        uint64_t thatPieceVision = getBitboard(squareid, pieceSquares, newPiece);
        while (thatPieceVision != 0) {
            int squareSeen = TRAILING_ZEROS(thatPieceVision);
            //factor in how far away squareSeen is to the king and how powerful the seeing piece is
            blackKingSafety += safetyMultipliers[blackKingSquare][squareSeen][newPiece];
            thatPieceVision &= (thatPieceVision - 1);
        }
        whitePiecesClose &= (whitePiecesClose - 1);
    }
    kingSafety[whiteKingSquare] = round(whiteKingActivity + whiteKingSafety);
    kingSafety[blackKingSquare] = round(blackKingActivity + blackKingSafety);       
    int outputTactical = 0;
    int outputNontactical = 0;
    int materialDifferential = 0;
    float activePiecesModifier = MIN(POPCOUNT(currentActivePieces), 4) / 4.0f;
    for (int i = 0; i < 64; i++) {
        outputTactical += pieceActivity[i] + centralControl[i]
        + kingSafety[i] + rooksSeventh[i] + (space[i] + outposts[i]) / 3;
        outputNontactical += centralControl[i] + space[i] + outposts[i]
        + (pieceActivity[i] + kingSafety[i] + rooksSeventh[i]) / 3;
        materialDifferential += material[i];
    }
    int tacticalOutput = outputTactical + ((position[0] == 1) ? 1 : -1) + bishopPairBonus(true);
    int nontacticalOutput = outputNontactical + ((position[0] == 1) ? 1 : -1) + bishopPairBonus(false);
    //material matters more in the endgame
    float materialModifier = 1 + currentEndgamePercent;
    if ((pieceBoard[2] | pieceBoard[3] | pieceBoard[4] | pieceBoard[5]) == 0) {
        if ((pieceBoard[6] | pieceBoard[7] | pieceBoard[8] | pieceBoard[9]) == 0) {
            //pawn endgame, any material advantage is practically decisive
            materialModifier = 5;
        }
        //minor piece endgame, any material advantage is very important
        materialModifier = 3;
    }
    float subtotal = activePiecesModifier * tacticalOutput
    + (1 - activePiecesModifier) * nontacticalOutput+ materialDifferential * materialModifier;
    /* Pawn structure considerations:
    - central isolated pawn: penalty 0.2, if the square in front is occupied by a knight, penalty 0.5
    - doubled pawns: penalty 0.3
    - tripled pawns (or more): penalty 0.7
    - central pawn duo: reward 0.6
    */
    for (int i = 0; i < 8; i++) {
        int whitePawnStack = POPCOUNT(pieceBoard[10] & fileref[i]);
        int blackPawnStack = POPCOUNT(pieceBoard[11] & fileref[i]);
        if (whitePawnStack == 2) subtotal -= 3;
        else if (whitePawnStack >= 3) subtotal -= 7;
        if (blackPawnStack == 2) subtotal += 3;
        else if (blackPawnStack >= 3) subtotal += 7;
    }
    uint64_t whitePawnsToConsider = pieceBoard[10] & 0x3c3c3c3c0000ULL;
    uint64_t blackPawnsToConsider = pieceBoard[11] & 0x3c3c3c3c0000ULL;
    while (whitePawnsToConsider != 0) {
        int square = TRAILING_ZEROS(whitePawnsToConsider) + 1;
        int file = getX[square-1];
        //will NEVER throw array index out of bounds exception because only central files are considered
        if ((pieceBoard[10] & fileref[file]) == 0 && (pieceBoard[10] & fileref[file-2]) == 0) {
            if ((pieceBoard[9] & (1ULL << (square + 7))) == 0) subtotal -= 5;
            else subtotal -= 2;
        }
        whitePawnsToConsider &= (whitePawnsToConsider - 1);
    }
    while (blackPawnsToConsider != 0) {
        int square = TRAILING_ZEROS(blackPawnsToConsider) + 1;
        int file = getX[square-1];
        if ((pieceBoard[11] & fileref[file]) == 0 && (pieceBoard[11] & fileref[file-2]) == 0) {
            if ((pieceBoard[8] & (1ULL << (square - 9))) == 0) subtotal += 5;
            else subtotal += 2;
        }
        blackPawnsToConsider &= (blackPawnsToConsider - 1);
    }
    if ((pieceBoard[10] & (1ULL << 27)) != 0 && (pieceBoard[10] & (1ULL << 28)) != 0) subtotal += 6;
    if ((pieceBoard[11] & (1ULL << 35)) != 0 && (pieceBoard[11] & (1ULL << 36)) != 0) subtotal -= 6;
    return round(subtotal + passedPawnsCurrentScore);
}
uint64_t getWhiteHoles(uint64_t whitePawns) {
    //en passant doesn't affect holes
    uint64_t whiteHoles = 0ULL;
    //third rank holes
    if ((whitePawns & 0x200ULL) == 0) whiteHoles |= 0x10000ULL;
    if ((whitePawns & 0x500ULL) == 0) whiteHoles |= 0x20000ULL;
    if ((whitePawns & 0xa00ULL) == 0) whiteHoles |= 0x40000ULL;
    if ((whitePawns & 0x1400ULL) == 0) whiteHoles |= 0x80000ULL;
    if ((whitePawns & 0x2800ULL) == 0) whiteHoles |= 0x100000ULL;
    if ((whitePawns & 0x5000ULL) == 0) whiteHoles |= 0x200000ULL;
    if ((whitePawns & 0xa000ULL) == 0) whiteHoles |= 0x400000ULL;
    if ((whitePawns & 0x4000ULL) == 0) whiteHoles |= 0x800000ULL;
    //fourth rank holes
    if ((whitePawns & 0x20200ULL) == 0) whiteHoles |= 0x1000000ULL;
    //pawn on b2 still has the POTENTIAL to control a4, even if it doesn't right now
    //a hole is a square that can't ever be controlled by a pawn without pawn-captures
    if ((whitePawns & 0x50500ULL) == 0) whiteHoles |= 0x2000000ULL;
    if ((whitePawns & 0xa0a00ULL) == 0) whiteHoles |= 0x4000000ULL;
    if ((whitePawns & 0x1414000ULL) == 0) whiteHoles |= 0x8000000ULL;
    if ((whitePawns & 0x2828000ULL) == 0) whiteHoles |= 0x10000000ULL;
    if ((whitePawns & 0x5050000ULL) == 0) whiteHoles |= 0x20000000ULL;
    if ((whitePawns & 0xa0a0000ULL) == 0) whiteHoles |= 0x40000000ULL;
    if ((whitePawns & 0x4040000ULL) == 0) whiteHoles |= 0x80000000ULL;
    return whiteHoles;
}
uint64_t getBlackHoles(uint64_t blackPawns) {
    uint64_t blackHoles = 0ULL;
    //third rank holes
    if ((blackPawns & 0x2000000000000ULL) == 0) blackHoles |= 0x10000000000ULL;
    if ((blackPawns & 0x5000000000000ULL) == 0) blackHoles |= 0x20000000000ULL;
    if ((blackPawns & 0xa000000000000ULL) == 0) blackHoles |= 0x40000000000ULL;
    if ((blackPawns & 0x14000000000000ULL) == 0) blackHoles |= 0x80000000000ULL;
    if ((blackPawns & 0x28000000000000ULL) == 0) blackHoles |= 0x100000000000ULL;
    if ((blackPawns & 0x50000000000000ULL) == 0) blackHoles |= 0x200000000000ULL;
    if ((blackPawns & 0xa0000000000000ULL) == 0) blackHoles |= 0x400000000000ULL;
    if ((blackPawns & 0x40000000000000ULL) == 0) blackHoles |= 0x800000000000ULL;
    //fourth rank holes
    if ((blackPawns & 0x2020000000000ULL) == 0) blackHoles |= 0x100000000ULL;
    if ((blackPawns & 0x5050000000000ULL) == 0) blackHoles |= 0x200000000ULL;
    if ((blackPawns & 0xa0a0000000000ULL) == 0) blackHoles |= 0x400000000ULL;
    if ((blackPawns & 0x141400000000000ULL) == 0) blackHoles |= 0x800000000ULL;
    if ((blackPawns & 0x282800000000000ULL) == 0) blackHoles |= 0x1000000000ULL;
    if ((blackPawns & 0x505000000000000ULL) == 0) blackHoles |= 0x2000000000ULL;
    if ((blackPawns & 0xa0a000000000000ULL) == 0) blackHoles |= 0x4000000000ULL;
    if ((blackPawns & 0x404000000000000ULL) == 0) blackHoles |= 0x8000000000ULL;
    return blackHoles;
}
bool inCheck() {
    int kingSquare = TRAILING_ZEROS(pieceBoard[1 - position[0]]);
    if (position[0] == 1) {
        if ((getBitboard(kingSquare, pieceSquares, 6) & (pieceBoard[5] | pieceBoard[3])) != 0) return true;
        if ((getBitboard(kingSquare, pieceSquares, 8) & (pieceBoard[7] | pieceBoard[3])) != 0) return true;
        if ((getBitboard(kingSquare, pieceSquares, 10) & pieceBoard[9]) != 0) return true;
        if ((getBitboard(kingSquare, pieceSquares, 11) & pieceBoard[11]) != 0) return true;
    } else {
        if ((getBitboard(kingSquare, pieceSquares, 5) & (pieceBoard[4] | pieceBoard[2])) != 0) return true;
        if ((getBitboard(kingSquare, pieceSquares, 7) & (pieceBoard[6] | pieceBoard[2])) != 0) return true;
        if ((getBitboard(kingSquare, pieceSquares, 9) & pieceBoard[8]) != 0) return true;
        if ((getBitboard(kingSquare, pieceSquares, 12) & pieceBoard[10]) != 0) return true;
    }
    return false;
}
uint64_t checkPieces() {
    //returns checking pieces
    uint64_t output = 0ULL;
    uint64_t opposingPieces = enemyPieceSquares;
    uint64_t kingBit = pieceBoard[1 - position[0]];
    while (opposingPieces != 0) {
        int squareid = TRAILING_ZEROS(opposingPieces);
        if ((getBitboard(squareid, pieceSquares, mailbox[squareid]) & kingBit) != 0) output |= (opposingPieces & (-opposingPieces));
        opposingPieces &= (opposingPieces - 1);
    }
    return output;
}
void update(int square) {
    pieceActivity[square-1] = 0;
    material[square-1] = 0;
    centralControl[square-1] = 0;
    space[square-1] = 0;
    rooksSeventh[square-1] = 0;
    outposts[square-1] = 0;
    int piece = mailbox[square-1];
    if (piece == 0) return;
    int modifier = (piece % 2 == 1) ? 1 : -1;
    uint64_t controlledByEnemyPawns = (piece % 2 == 1) ? getCompositeBitboard(pieceBoard[11], 0ULL) : getCompositeBitboard(pieceBoard[10], 0ULL);
    uint64_t pieceVision = getBitboard(square-1, pieceSquares, piece);
    if ((pieceVision & (1ULL << 27)) != 0 && piece != 1 && piece != 2)
    centralControl[square-1] = centralControl[square-1] + modifier;
    if ((pieceVision & (1ULL << 28)) != 0 && piece != 1 && piece != 2)
    centralControl[square-1] = centralControl[square-1] + modifier;
    if ((pieceVision & (1ULL << 35)) != 0 && piece != 1 && piece != 2)
    centralControl[square-1] = centralControl[square-1] + modifier;
    if ((pieceVision & (1ULL << 36)) != 0 && piece != 1 && piece != 2)
    centralControl[square-1] = centralControl[square-1] + modifier;
    material[square-1] = materialWorth[piece];
    int equivalentY = 9 - getY[square-1];
    int equivalent = getX[square-1] + 8 * (equivalentY - 1);
    int addition;
    switch (piece) {
        case 3:
        case 4:
            pieceActivity[square-1] = modifier * (POPCOUNT(pieceVision & (~controlledByEnemyPawns)) / 2);
            break;
        case 5:
            pieceActivity[square-1] = modifier * POPCOUNT(pieceVision & (~controlledByEnemyPawns));
            if (getY[square-1] == 7) rooksSeventh[square-1] = 15;
            if (getY[square-1] == 6 || getY[square-1] == 8) rooksSeventh[square-1] = 5;
            break;
        case 6:
            pieceActivity[square-1] = modifier * POPCOUNT(pieceVision & (~controlledByEnemyPawns));
            if (getY[square-1] == 2) rooksSeventh[square-1] = -15;
            if (getY[square-1] == 3 || getY[square-1] == 1) rooksSeventh[square-1] = -5;
            break;
        case 7:
            pieceActivity[square-1] = modifier * POPCOUNT(pieceVision & (~controlledByEnemyPawns));
            if ((square == 36 || square == 37) && ((1ULL << (square - 1))
            & blackHoleRef[(int)((pieceBoard[11] & 0xffff0000000000ULL) >> 40)]) != 0) {
                if (piecePresent(11, translateSquare[square-1][7])
                || piecePresent(11, translateSquare[square-1][5]))
                outposts[square-1] = (getX[square-1] >= 3 && getX[square-1] <= 6) ? 4 : 2;
            }
            break;
        case 8:
            pieceActivity[square-1] = modifier * POPCOUNT(pieceVision & (~controlledByEnemyPawns));
            if ((square == 28 || square == 29) && ((1ULL << (square - 1))
            & whiteHoleRef[(int)((pieceBoard[10] & 0xffff00ULL) >> 8)]) != 0) {
                if (piecePresent(12, translateSquare[square-1][1])
                || piecePresent(12, translateSquare[square-1][3]))
                outposts[square-1] = (getX[square-1] >= 3 && getX[square-1] <= 6) ? -4 : -2;
            }
            break;
        case 9:
            pieceActivity[square-1] = modifier * knightBonus[square-1];
            if (((1ULL << (square - 1)) & blackHoleRef[(int)((pieceBoard[11] & 0xffff0000000000ULL) >> 40)]) != 0) {
                if (piecePresent(11, translateSquare[square-1][7])
                || piecePresent(11, translateSquare[square-1][5]))
                outposts[square-1] = (getX[square-1] >= 3 && getX[square-1] <= 6) ? 10 : 5;
                else outposts[square-1] = (getX[square-1] >= 3 && getX[square-1] <= 6) ? 5 : 3;
            }
            break;
        case 10:
            pieceActivity[square-1] = modifier * knightBonus[equivalent-1];
            if (((1ULL << (square - 1)) & whiteHoleRef[(int)((pieceBoard[10] & 0xffff00ULL) >> 8)]) != 0) {
                if (piecePresent(12, translateSquare[square-1][1])
                || piecePresent(12, translateSquare[square-1][3]))
                outposts[square-1] = (getX[square-1] >= 3 && getX[square-1] <= 6) ? -10 : -5;
                else outposts[square-1] = (getX[square-1] >= 3 && getX[square-1] <= 6) ? -5 : -3;
            }
            break;
        case 11:
            addition = getY[square-1] * getY[square-1];
            if (currentEndgamePercent > 0.9) {
                //outside passed pawns are super valuable in the endgame
                if (getX[square-1] == 3 || getX[square-1] == 6) space[square-1] = round(addition / 12.0f);
                else if (getX[square-1] == 4 || getX[square-1] == 5) space[square-1] = round(addition / 7.0f);
                else space[square-1] = round(addition / 4.0f);
            } else {
                //central space is more valuable in the middlegame
                if (getX[square-1] == 3 || getX[square-1] == 6) space[square-1] = round(addition / 4.0f);
                else if (getX[square-1] == 4 || getX[square-1] == 5) space[square-1] = round(addition / 7.0f);
                else space[square-1] = round(addition / 12.0f);
            }
            break;
        case 12:
            addition = -1 * (9 - getY[square-1]) * (9 - getY[square-1]);
            if (currentEndgamePercent > 0.9) {
                //outside passed pawns are super valuable in the endgame
                if (getX[square-1] == 3 || getX[square-1] == 6) space[square-1] = round(addition / 12.0f);
                else if (getX[square-1] == 4 || getX[square-1] == 5) space[square-1] = round(addition / 7.0f);
                else space[square-1] = round(addition / 4.0f);
            } else {
                //central space is more valuable in the middlegame
                if (getX[square-1] == 3 || getX[square-1] == 6) space[square-1] = round(addition / 4.0f);
                else if (getX[square-1] == 4 || getX[square-1] == 5) space[square-1] = round(addition / 7.0f);
                else space[square-1] = round(addition / 12.0f);
            }
            break;
        default: break;
    }
    if ((piece % 2 == 1) ? (pieceActivity[square-1] >= 8) : (pieceActivity[square-1] <= -8))
    currentActivePieces |= 1ULL << (square - 1);
    else currentActivePieces &= ~(1ULL << (square - 1));
}
void updateEvaluation(uint64_t squares) {
    while (squares != 0) {
        update(TRAILING_ZEROS(squares) + 1);
        squares &= (squares - 1);
    }
}
void updateEndgamePercent() {
    int endgameScore = 0;
    endgameScore += POPCOUNT(pieceBoard[2] | pieceBoard[3]) * 400; //queens
    endgameScore += POPCOUNT(pieceBoard[4] | pieceBoard[5]) * 200; //rooks
    endgameScore += POPCOUNT(pieceBoard[6] | pieceBoard[7] | pieceBoard[8] | pieceBoard[9]) * 50; //bishops and knights
    currentEndgamePercent = 1.0f - MIN(1000.0f, endgameScore) / 1000.0f;
}
PasserType pawnPassed(int square, bool original) {
    if (COLOR(mailbox[square-1])) {
        uint64_t blockers = pieceBoard[11] & whitePassedPawnChecks[square-1];
        if (blockers == 0) return PASSED;
        uint64_t helpers = 0L;
        if (getX[square-1] != 1) helpers |= pieceBoard[10] & fileref[getX[square-1]-2];
        if (getX[square-1] != 8) helpers |= pieceBoard[10] & fileref[getX[square-1]];
        bool blockedDirectly = false;
        if (POPCOUNT(helpers) > POPCOUNT(blockers)) {
            while (blockers != 0) {
                int blockerSquare = TRAILING_ZEROS(blockers) + 1;
                if (getX[blockerSquare-1] == getX[square-1]) {
                    blockedDirectly = true;
                    break;
                }
                blockers &= (blockers - 1);
            }
            return CANDIDATE;
        }
        if (original) {
            if (getX[square-1] != 1) {
                uint64_t left = pieceBoard[10] & fileref[getX[square-1]-2];
                while (left != 0) {
                    PasserType leftType = pawnPassed(TRAILING_ZEROS(left) + 1, false);
                    if (leftType == PASSED || leftType == CANDIDATE) return HELPER;
                    left &= (left - 1);
                }
            }
            if (getX[square-1] != 8) {
                uint64_t right = pieceBoard[10] & fileref[getX[square-1]];
                while (right != 0) {
                    PasserType rightType = pawnPassed(TRAILING_ZEROS(right) + 1, false);
                    if (rightType == PASSED || rightType == CANDIDATE) return HELPER;
                    right &= (right - 1);
                }
            }
        }
    } else {
        uint64_t blockers = pieceBoard[10] & blackPassedPawnChecks[square-1];
        if (blockers == 0) return PASSED;
        uint64_t helpers = 0L;
        if (getX[square-1] != 1) helpers |= pieceBoard[11] & fileref[getX[square-1]-2];
        if (getX[square-1] != 8) helpers |= pieceBoard[11] & fileref[getX[square-1]];
        bool blockedDirectly = false;
        if (POPCOUNT(helpers) > POPCOUNT(blockers)) {
            while (blockers != 0) {
                int blockerSquare = TRAILING_ZEROS(blockers) + 1;
                if (getX[blockerSquare-1] == getX[square-1]) break;
                blockers &= (blockers - 1);
            }
            return CANDIDATE;
        }
        if (original) {
            if (getX[square-1] != 1) {
                uint64_t left = pieceBoard[11] & fileref[getX[square-1]-2];
                while (left != 0) {
                    PasserType leftType = pawnPassed(TRAILING_ZEROS(left) + 1, false);
                    if (leftType == PASSED || leftType == CANDIDATE) return HELPER;
                    left &= (left - 1);
                }
            }
            if (getX[square-1] != 8) {
                uint64_t right = pieceBoard[11] & fileref[getX[square-1]];
                while (right != 0) {
                    PasserType rightType = pawnPassed(TRAILING_ZEROS(right) + 1, false);
                    if (rightType == PASSED || rightType == CANDIDATE) return HELPER;
                    right &= (right - 1);
                }
            }
        }
    }
    return BLOCKED;
}
void updatePassedPawns() {
    passedPawnsCurrentScore = 0.0f;
    uint64_t whitePawns = pieceBoard[10], blackPawns = pieceBoard[11];
    while (whitePawns != 0) {
        int square = TRAILING_ZEROS(whitePawns) + 1;
        PasserType type = pawnPassed(square, true);
        if (type == PASSED) passedPawnsCurrentScore += 0.5f * getY[square-1] * getY[square-1] * currentEndgamePercent;
        if (type == CANDIDATE) passedPawnsCurrentScore += 0.3f * getY[square-1] * getY[square-1] * currentEndgamePercent;
        if (type == HELPER) passedPawnsCurrentScore += 0.2f * getY[square-1] * getY[square-1] * currentEndgamePercent;
        whitePawns &= (whitePawns - 1);
    }
    while (blackPawns != 0) {
        int square = TRAILING_ZEROS(blackPawns) + 1;
        PasserType type = pawnPassed(square, true);
        if (type == PASSED) passedPawnsCurrentScore -= 0.5f * (9 - getY[square-1]) * (9 - getY[square-1]) * currentEndgamePercent;
        if (type == CANDIDATE) passedPawnsCurrentScore -= 0.3f * (9 - getY[square-1]) * (9 - getY[square-1]) * currentEndgamePercent;
        if (type == HELPER) passedPawnsCurrentScore -= 0.2f * (9 - getY[square-1]) * (9 - getY[square-1]) * currentEndgamePercent;
        blackPawns &= (blackPawns - 1);
    }
}
uint64_t occupiedSquares(bool color) {
    return (color ? (
        pieceBoard[0] | pieceBoard[2] | pieceBoard[4] | pieceBoard[6] | pieceBoard[8] | pieceBoard[10]
    ) : (
        pieceBoard[1] | pieceBoard[3] | pieceBoard[5] | pieceBoard[7] | pieceBoard[9] | pieceBoard[11]
    ));
}
bool isEmpty(int square) {
    return (pieceSquares & (1ULL << (square-1))) == 0;
}
int sizeOfKingBox(int checkmateMode) {
    if ((checkmateMode > 0) != (position[0] == 1)) return 0;
    int enemyKing = TRAILING_ZEROS(pieceBoard[1-position[0]]);
    uint64_t heavyPieces = (checkmateMode > 0) ? (pieceBoard[2] | pieceBoard[4]) : (pieceBoard[3] | pieceBoard[5]);
    uint64_t controlledBits = 0ULL;
    uint64_t heavyCopy = heavyPieces;
    while (heavyCopy != 0) {
        controlledBits |= getBitboard(TRAILING_ZEROS(heavyCopy), pieceSquares, 5);
        heavyCopy &= (heavyCopy-1);
    }
    int currentX, currentY, currentSquare, sizeX = 1, sizeY = 1;
    uint64_t currentBit;
    int kingX = getX[enemyKing]-1;
    int kingY = getY[enemyKing]-1;
    for (int i = 0; i < 4; i++) {
        currentX = kingX;
        currentY = kingY;
        currentSquare = currentY * 8 + currentX;
        currentBit = 1ULL << currentSquare;
        while (currentX >= 0 && currentX < 8 && currentY >= 0 && currentY < 8 && (currentBit & controlledBits) == 0) {
            if (currentSquare != enemyKing) {
                if (i % 2 == 0) sizeX++;
                else sizeY++;
            }
            currentX += rookDx[i];
            currentY += rookDy[i];
            currentSquare = currentY * 8 + currentX;
            currentBit = 1ULL << currentSquare;
        }
    }
    return sizeX * sizeY;
}
uint64_t legalMovesBasic(int square) {
    uint64_t output = 0ULL;
    int piece = mailbox[square-1];
    bool color = COLOR(piece);
    if (piece == 11) {
        //pawn
        int candidate = translateSquare[square-1][1];
        int occupied = (candidate == 0) ? 0 : mailbox[candidate-1];
        if (candidate != 0 && occupied != 0 && COLOR(occupied) != color && occupied != 2) {
            output |= (1ULL << (candidate-1));
        }
        candidate = translateSquare[square-1][3];
        occupied = (candidate == 0) ? 0 : mailbox[candidate-1];
        if (candidate != 0 && occupied != 0 && COLOR(occupied) != color && occupied != 2) {
            output |= (1ULL << (candidate-1));
        }
        candidate = translateSquare[square-1][2];
        occupied = (candidate == 0) ? 0 : mailbox[candidate-1];
        if (candidate != 0 && occupied == 0) {
            output |= (1ULL << (candidate-1));
            candidate = translateSquare[candidate-1][2];
            occupied = (candidate == 0) ? 0 : mailbox[candidate-1];
            if (candidate != 0 && occupied == 0 && square > 8 && square <= 16) {
                output |= (1ULL << (candidate-1));
            }
        }
        if (position[5] != 0 && (pieceSquares & (1ULL << (position[5]-1))) == 0 &&
                (position[5] == translateSquare[square-1][1] || position[5] == translateSquare[square-1][3])) {
            output |= (1ULL << (position[5]-1));
        }
    } else if (piece == 12) {
        //pawn
        int candidate = translateSquare[square-1][7];
        int occupied = (candidate == 0) ? 0 : mailbox[candidate-1];
        if (candidate != 0 && occupied != 0 && COLOR(occupied) != color && occupied != 1) {
            output |= (1ULL << (candidate-1));
        }
        candidate = translateSquare[square-1][5];
        occupied = (candidate == 0) ? 0 : mailbox[candidate-1];
        if (candidate != 0 && occupied != 0 && COLOR(occupied) != color && occupied != 1) {
            output |= (1ULL << (candidate-1));
        }
        candidate = translateSquare[square-1][6];
        occupied = (candidate == 0) ? 0 : mailbox[candidate-1];
        if (candidate != 0 && occupied == 0) {
            output |= (1ULL << (candidate-1));
            candidate = translateSquare[candidate-1][6];
            occupied = (candidate == 0) ? 0 : mailbox[candidate-1];
            if (occupied == 0 && square > 48 && square <= 56) {
                output |= (1ULL << (candidate-1));
            }
        }
        if (position[5] != 0 && (pieceSquares & (1ULL << (position[5]-1))) == 0 &&
                (position[5] == translateSquare[square-1][7] || position[5] == translateSquare[square-1][5])) {
            output |= (1ULL << (position[5]-1));
        }
    } else {
        uint64_t squares = getBitboard(square-1, pieceSquares, piece);
        while (squares != 0) {
            int p = mailbox[TRAILING_ZEROS(squares)];
            if (p == 0 || (COLOR(p) != color && p != 1 && p != 2)) {
                output |= squares & (-squares);
            }
            squares &= (squares-1);
        }
    }
    if (!inCheck() && (piece == 1 || piece == 2)) {
        if (square == 5) {
            if (position[1] == 1 && ((pieceBoard[4] & (1ULL << 7)) != 0) && isEmpty(6) && isEmpty(7)) {
                if ((opposingAttackMap & 32ULL) == 0 && (opposingAttackMap & 64ULL) == 0)
                output |= (1ULL << 6);
            }
            if (position[2] == 1 && ((pieceBoard[4] & 1ULL) != 0) && isEmpty(4) && isEmpty(3) && isEmpty(2)) {   
                if ((opposingAttackMap & 8ULL) == 0 && (opposingAttackMap & 4ULL) == 0)
                output |= 4ULL;
            }
        }
        if (square == 61) {
            if (position[3] == 1 && ((pieceBoard[5] & (1ULL << 63)) != 0) && isEmpty(62) && isEmpty(63)) {
                if ((opposingAttackMap & (1ULL << 61)) == 0 && (opposingAttackMap & (1ULL << 62)) == 0)
                output |= (1ULL << 62);
            }
            if (position[4] == 1 && ((pieceBoard[5] & (1ULL << 56)) != 0) && isEmpty(60) && isEmpty(59) && isEmpty(58)) {
                if ((opposingAttackMap & (1ULL << 59)) == 0 && (opposingAttackMap & (1ULL << 58)) == 0)
                output |= (1ULL << 58);
            }
        }
    }
    return output;
}
bool isTacticalMove(int move) {
    int start = extractStart(move);
    int end = extractEnd(move);
    int piece = mailbox[start-1];
    return !isEmpty(end) || ((piece == 11 || piece == 12) && end == position[5])
    || (piece == 11 && end >= 57) || (piece == 12 && end <= 8);
}
void makeMove(int move) {
    memmove(undoStack[undoDeep][0], pieceActivity, 64 * sizeof(int));
    memmove(undoStack[undoDeep][1], material, 64 * sizeof(int));
    memmove(undoStack[undoDeep][2], centralControl, 64 * sizeof(int));
    memmove(undoStack[undoDeep][3], kingSafety, 64 * sizeof(int));
    memmove(undoStack[undoDeep][4], space, 64 * sizeof(int));
    memmove(undoStack[undoDeep][5], rooksSeventh, 64 * sizeof(int));
    memmove(undoStack[undoDeep][6], outposts, 64 * sizeof(int));
    undoStackActivePieces[undoDeep] = currentActivePieces;
    undoDeep++;
    int start = extractStart(move);
    int end = extractEnd(move);
    int piece = mailbox[start-1];
    int captured = mailbox[end-1];
    int epSquare = position[5];
    bool tacticalMove = isTacticalMove(move);
    bool pawnStructureChanged = piece == 11 || piece == 12 || captured == 11 || captured == 12;
    if (position[5] != 0 && piece != 11 && piece != 12) {
        currentZobrist ^= zobrist[position[5]-1][12];
        position[5] = 0;
    }
    position[6]++;
    if (captured != 0) {
        position[6] = 0;
        if (end == 1 && captured == 5 && position[2] != 0) {
            position[2] = 0;
            currentZobrist ^= zobristWCL;
        }
        if (end == 8 && captured == 5 && position[1] != 0) {
            position[1] = 0;
            currentZobrist ^= zobristWCS;
        }
        if (end == 57 && captured == 6 && position[4] != 0) {
            position[4] = 0;
            currentZobrist ^= zobristBCL;
        }
        if (end == 64 && captured == 6 && position[3] != 0) {
            position[3] = 0;
            currentZobrist ^= zobristBCS;
        }
        pieceBoard[captured-1] ^= (1ULL << (end - 1));
        currentZobrist ^= zobrist[end-1][captured-1];
    }
    pieceBoard[piece-1] |= (1ULL << (end - 1));
    pieceBoard[piece-1] ^= (1ULL << (start - 1));
    mailbox[end-1] = piece;
    mailbox[start-1] = 0;
    currentZobrist ^= zobrist[start-1][piece-1];
    currentZobrist ^= zobrist[end-1][piece-1];
    switch (piece) {
        case 1:
            if (position[1] != 0) {
                position[1] = 0;
                currentZobrist ^= zobristWCS;
            }
            if (position[2] != 0) {
                position[2] = 0;
                currentZobrist ^= zobristWCL;
            }
            if (start == 5 && end == 3) {
                //white castle long
                pieceBoard[4] |= (1ULL << 3);
                pieceBoard[4] ^= 1ULL;
                mailbox[3] = 5;
                mailbox[0] = 0;
                currentZobrist ^= zobrist[3][4];
                currentZobrist ^= zobrist[0][4];
            }
            if (start == 5 && end == 7) {
                //white castle short
                pieceBoard[4] |= (1ULL << 5);
                pieceBoard[4] ^= (1ULL << 7);
                mailbox[5] = 5;
                mailbox[7] = 0;
                currentZobrist ^= zobrist[5][4];
                currentZobrist ^= zobrist[7][4];
            }
            break;
        case 2:
            if (position[3] != 0) {
                position[3] = 0;
                currentZobrist ^= zobristBCS;
            }
            if (position[4] != 0) {
                position[4] = 0;
                currentZobrist ^= zobristBCL;
            }
            if (start == 61 && end == 59) {
                //black castle long
                pieceBoard[5] |= (1ULL << 59);
                pieceBoard[5] ^= (1ULL << 56);
                mailbox[59] = 6;
                mailbox[56] = 0;
                currentZobrist ^= zobrist[59][5];
                currentZobrist ^= zobrist[56][5];
            }
            if (start == 61 && end == 63) {
                //black castle short
                pieceBoard[5] |= (1ULL << 61);
                pieceBoard[5] ^= (1ULL << 63);
                mailbox[61] = 6;
                mailbox[63] = 0;
                currentZobrist ^= zobrist[61][5];
                currentZobrist ^= zobrist[63][5];
            }
            break;
        case 5:
            if (start == 1 && position[2] != 0) {
                //a1
                position[2] = 0;
                currentZobrist ^= zobristWCL;
            } else if (start == 8 && position[1] != 0) {
                //h1
                position[1] = 0;
                currentZobrist ^= zobristWCS;
            }
            break;
        case 6:
            if (start == 57 && position[4] != 0) {
                //a8
                position[4] = 0;
                currentZobrist ^= zobristBCL;
            } else if (start == 64 && position[3] != 0) {
                //h8
                position[3] = 0;
                currentZobrist ^= zobristBCS;
            }
            break;
        case 11:
            //white pawn
            //worry about en passant and promotion, assume all promotions go to queens
            if (end == position[5]) {
                //en passant!
                int squareid = translateSquare[end-1][6] - 1;
                pieceBoard[11] ^= (1ULL << squareid);
                mailbox[squareid] = 0;
                currentZobrist ^= zobrist[squareid][11];
            }
            if (position[5] != 0) {
                currentZobrist ^= zobrist[position[5]-1][12];
                position[5] = 0;
            }
            if (start > 8 && start <= 16 && end > 24 && end <= 32) {
                //pawn move 2 squares, check for en passant
                if (piecePresent(12, translateSquare[end-1][0]) || piecePresent(12, translateSquare[end-1][4])) {
                    position[5] = translateSquare[start-1][2];
                    currentZobrist ^= zobrist[position[5]-1][12];
                }
            }
            if (start > 48 && start <= 56) {
                //promotion
                pieceBoard[10] ^= (1ULL << (end - 1));
                pieceBoard[2] |= (1ULL << (end - 1));
                mailbox[end-1] = 3;
                currentZobrist ^= zobrist[end-1][10];
                currentZobrist ^= zobrist[end-1][2];
            }
            position[6] = 0;
            break;
        case 12:
            //black pawn
            if (end == position[5]) {
                //en passant!
                int squareid = translateSquare[end-1][2] - 1;
                pieceBoard[10] ^= (1ULL << squareid);
                mailbox[squareid] = 0;
                currentZobrist ^= zobrist[squareid][10];
            }
            if (position[5] != 0) {
                currentZobrist ^= zobrist[position[5]-1][12];
                position[5] = 0;
            }
            if (start > 48 && start <= 56 && end > 32 && end <= 40) {
                //pawn move 2 squares, check for en passant
                if (piecePresent(11, translateSquare[end-1][0]) || piecePresent(11, translateSquare[end-1][4])) {
                    position[5] = translateSquare[start-1][6];
                    currentZobrist ^= zobrist[position[5]-1][12];
                }
            }
            if (start > 8 && start <= 16) {
                //promotion
                pieceBoard[11] ^= (1ULL << (end - 1));
                pieceBoard[3] |= (1ULL << (end - 1));
                mailbox[end-1] = 4;
                currentZobrist ^= zobrist[end-1][11];
                currentZobrist ^= zobrist[end-1][3];
            }
            position[6] = 0;
            break;
        default:
            break;
    }
    position[0] = 1 - position[0];
    currentZobrist ^= whiteToMove;
    currentZobrist ^= blackToMove;
    whitePieceSquares = occupiedSquares(true);
    blackPieceSquares = occupiedSquares(false);
    friendlyPieceSquares = occupiedSquares(position[0] == 1);
    enemyPieceSquares = occupiedSquares(position[0] == 0);
    pieceSquares = whitePieceSquares | blackPieceSquares;
    uint64_t worthUpdatingHorizontal = 0ULL;
    uint64_t worthUpdatingDiagonal = 0ULL;
    if (pawnStructureChanged) {
        uint64_t criticalSquares = 0ULL;
        int startX = getX[start-1];
        int endX = getX[end-1];
        if (piece == 11) {
            if (startX != 1) criticalSquares |= 1ULL << (start + 6);
            if (startX != 8) criticalSquares |= 1ULL << (start + 8);
        }
        if (piece == 11 || captured == 11) {
            if (endX != 1) criticalSquares |= 1ULL << (end + 6);
            if (endX != 8) criticalSquares |= 1ULL << (end + 8);
        }
        if (piece == 12) {
            if (startX != 1) criticalSquares |= 1ULL << (start - 10);
            if (startX != 8) criticalSquares |= 1ULL << (start - 8);
        }
        if (piece == 12 || captured == 12) {
            if (endX != 1) criticalSquares |= 1ULL << (end - 10);
            if (endX != 8) criticalSquares |= 1ULL << (end - 8);
        }
        if (end == epSquare) {
            if (piece == 11) {
                //knight's distance from the end square, so -15 and -17 for white, +15 and +17 for black
                if (endX != 1) criticalSquares |= 1ULL << (end - 18);
                if (endX != 8) criticalSquares |= 1ULL << (end - 16);
                worthUpdatingHorizontal |= getBitboard(end - 9, pieceSquares, 5);
                worthUpdatingDiagonal |= getBitboard(end - 9, pieceSquares, 7);
            }
            if (piece == 12) {
                if (endX != 1) criticalSquares |= 1ULL << (end + 14);
                if (endX != 8) criticalSquares |= 1ULL << (end + 16);
                worthUpdatingHorizontal |= getBitboard(end + 7, pieceSquares, 5);
                worthUpdatingDiagonal |= getBitboard(end + 7, pieceSquares, 7);
            }
        }
        updateEvaluation(criticalSquares & (pieceBoard[6] | pieceBoard[7] | pieceBoard[8] | pieceBoard[9]));
        while (criticalSquares != 0) {
            int criticalSquare = TRAILING_ZEROS(criticalSquares);
            worthUpdatingHorizontal |= getBitboard(criticalSquare, pieceSquares, 5);
            worthUpdatingDiagonal |= getBitboard(criticalSquare, pieceSquares, 7);
            criticalSquares &= (criticalSquares - 1);
        }
    }
    update(start);
    update(end);
    if (start == 5 && end == 3) {
        update(1);
        update(4);
        worthUpdatingHorizontal |= getBitboard(0, pieceSquares, 5);
        worthUpdatingHorizontal |= getBitboard(3, pieceSquares, 5);
        worthUpdatingDiagonal |= getBitboard(0, pieceSquares, 7);
        worthUpdatingDiagonal |= getBitboard(3, pieceSquares, 7);
    }
    if (start == 5 && end == 7) {
        update(6);
        update(8);
        worthUpdatingHorizontal |= getBitboard(5, pieceSquares, 5);
        worthUpdatingHorizontal |= getBitboard(7, pieceSquares, 5);
        worthUpdatingDiagonal |= getBitboard(5, pieceSquares, 7);
        worthUpdatingDiagonal |= getBitboard(7, pieceSquares, 7);
    }
    if (start == 61 && end == 59) {
        update(57);
        update(60);
        worthUpdatingHorizontal |= getBitboard(56, pieceSquares, 5);
        worthUpdatingHorizontal |= getBitboard(59, pieceSquares, 5);
        worthUpdatingDiagonal |= getBitboard(56, pieceSquares, 7);
        worthUpdatingDiagonal |= getBitboard(59, pieceSquares, 7);
    }
    if (start == 61 && end == 63) {
        update(62);
        update(64);
        worthUpdatingHorizontal |= getBitboard(61, pieceSquares, 5);
        worthUpdatingHorizontal |= getBitboard(63, pieceSquares, 5);
        worthUpdatingDiagonal |= getBitboard(61, pieceSquares, 7);
        worthUpdatingDiagonal |= getBitboard(63, pieceSquares, 7);
    }
    worthUpdatingHorizontal |= getBitboard(start - 1, pieceSquares, 5);
    worthUpdatingHorizontal |= getBitboard(end - 1, pieceSquares, 5);
    worthUpdatingDiagonal |= getBitboard(start - 1, pieceSquares, 7);
    worthUpdatingDiagonal |= getBitboard(end - 1, pieceSquares, 7);
    updateEvaluation(worthUpdatingHorizontal & (pieceBoard[2] | pieceBoard[3] | pieceBoard[4] | pieceBoard[5]));
    updateEvaluation(worthUpdatingDiagonal & (pieceBoard[2] | pieceBoard[3] | pieceBoard[6] | pieceBoard[7]));
    if (tacticalMove) {
        updateEvaluation(pieceBoard[10] | pieceBoard[11]);
        updateEndgamePercent();
    }
    if (pawnStructureChanged) {
        updateEvaluation(pieceBoard[10] | pieceBoard[11]);
        updatePassedPawns();
    }
}
void undoMove(int move, int movedPiece, int captured, bool wcsBefore, bool wclBefore,
bool bcsBefore, bool bclBefore, int enPassantSquareBefore, int halfmoveBefore, uint64_t zobristBefore) {
    undoDeep--;
    memmove(pieceActivity, undoStack[undoDeep][0], 64 * sizeof(int));
    memmove(material, undoStack[undoDeep][1], 64 * sizeof(int));
    memmove(centralControl, undoStack[undoDeep][2], 64 * sizeof(int));
    memmove(kingSafety, undoStack[undoDeep][3], 64 * sizeof(int));
    memmove(space, undoStack[undoDeep][4], 64 * sizeof(int));
    memmove(rooksSeventh, undoStack[undoDeep][5], 64 * sizeof(int));
    memmove(outposts, undoStack[undoDeep][6], 64 * sizeof(int));
    currentActivePieces = undoStackActivePieces[undoDeep];
    int start = extractStart(move);
    int end = extractEnd(move);
    int pieceAfter = mailbox[end-1];
    bool enPassantCapture = end == enPassantSquareBefore && (movedPiece == 11 || movedPiece == 12);
    bool promotion = (movedPiece == 11 && end >= 57) || (movedPiece == 12 && end <= 8);
    bool tacticalMove = captured != 0 || enPassantCapture || promotion;
    bool pawnStructureChanged = movedPiece == 11 || movedPiece == 12 || captured == 11 || captured == 12;
    position[0] = 1 - position[0];
    position[5] = enPassantSquareBefore;
    position[6] = halfmoveBefore;
    if (enPassantCapture) {
        if (movedPiece == 11) {
            pieceBoard[11] |= (1ULL << (end - 9));
            mailbox[end-9] = 12;
        } else {
            pieceBoard[10] |= (1ULL << (end + 7));
            mailbox[end+7] = 11;
        }
    }
    pieceBoard[pieceAfter-1] ^= (1ULL << (end - 1));
    pieceBoard[movedPiece-1] |= (1ULL << (start - 1));
    mailbox[end-1] = 0;
    mailbox[start-1] = movedPiece;
    if (position[1] == 0 && wcsBefore) {
        position[1] = 1;
    }
    if (position[2] == 0 && wclBefore) {
        position[2] = 1;
    }
    if (position[3] == 0 && bcsBefore) {
        position[3] = 1;
    }
    if (position[4] == 0 && bclBefore) {
        position[4] = 1;
    }
    if (captured != 0) {
        pieceBoard[captured-1] |= (1ULL << (end - 1));
        mailbox[end-1] = captured;
    }
    if (movedPiece == 1 && start == 5) {
        if (end == 7) {
            pieceBoard[4] |= 128ULL;
            pieceBoard[4] ^= 32ULL;
            mailbox[5] = 0;
            mailbox[7] = 5;
        }
        if (end == 3) {
            pieceBoard[4] |= 1ULL;
            pieceBoard[4] ^= 8ULL;
            mailbox[3] = 0;
            mailbox[0] = 5;
        }
    }
    if (movedPiece == 2 && start == 61) {
        if (end == 63) {
            pieceBoard[5] |= (1ULL << 63);
            pieceBoard[5] ^= (1ULL << 61);
            mailbox[61] = 0;
            mailbox[63] = 6;
        }
        if (end == 59) {
            pieceBoard[5] |= (1ULL << 56);
            pieceBoard[5] ^= (1ULL << 59);
            mailbox[59] = 0;
            mailbox[56] = 6;
        }
    }
    whitePieceSquares = occupiedSquares(true);
    blackPieceSquares = occupiedSquares(false);
    friendlyPieceSquares = occupiedSquares(position[0] == 1);
    enemyPieceSquares = occupiedSquares(position[0] == 0);
    pieceSquares = whitePieceSquares | blackPieceSquares;
    currentZobrist = zobristBefore;
    if (tacticalMove) {
        updateEndgamePercent();
    }
    if (pawnStructureChanged) {
        updatePassedPawns();
    }
}
uint64_t legalMoves(int square, uint64_t checkingPieces) {
    int piece = mailbox[square-1];
    int checkStatus = POPCOUNT(checkingPieces);
    if (checkStatus > 1) {
        if (piece != 1 && piece != 2) return 0ULL;
        opposingAttackMap = getCompositeBitboard(enemyPieceSquares, pieceSquares);
        return getBitboard(square-1, pieceSquares, piece) & (~opposingAttackMap);
    }
    uint64_t basic;
    if (piece == 1 || piece == 2) {
        pieceSquares ^= (1ULL << (square - 1));
        opposingAttackMap = getCompositeBitboard(enemyPieceSquares, pieceSquares);
        pieceSquares |= (1ULL << (square - 1));
        basic = legalMovesBasic(square);
        return basic & (~opposingAttackMap);
    }
    int origin = TRAILING_ZEROS(checkingPieces);
    basic = legalMovesBasic(square);
    uint64_t out = basic & absolutePinRestrictions[square-1];
    if (checkStatus == 1) out &= buildCheckRay(origin + 1, mailbox[origin]);
    if (position[5] != 0 && (basic & (1ULL << (position[5]-1))) != 0) {
        //dealing with the "en passant bug"
        //for example rnb1kbnr/ppp1pppp/8/2KpPq2/8/8/PPPP1PPP/RNBQ1BNR w kq - 0 1
        if (piece == 11) {
            pieceBoard[10] ^= 1ULL << (square-1);
            pieceBoard[10] |= 1ULL << (position[5]-1);
            pieceBoard[11] ^= 1ULL << (position[5]-9);
            mailbox[square-1] = 0;
            mailbox[position[5]-1] = 11;
            mailbox[position[5]-9] = 0;
            if (inCheck()) out &= (~(1ULL << (position[5]-1)));
            else out |= 1ULL << (position[5]-1);
            pieceBoard[10] |= 1ULL << (square-1);
            pieceBoard[10] ^= 1ULL << (position[5]-1);
            pieceBoard[11] |= 1ULL << (position[5]-9);
            mailbox[square-1] = 11;
            mailbox[position[5]-1] = 0;
            mailbox[position[5]-9] = 12;
        }
        if (piece == 12) {
            pieceBoard[11] ^= 1ULL << (square-1);
            pieceBoard[11] |= 1ULL << (position[5]-1);
            pieceBoard[10] ^= 1ULL << (position[5]+7);
            mailbox[square-1] = 0;
            mailbox[position[5]-1] = 12;
            mailbox[position[5]+7] = 0;
            if (inCheck()) out &= (~(1ULL << (position[5]-1)));
            else out |= 1ULL << (position[5]-1);
            pieceBoard[11] |= 1ULL << (square-1);
            pieceBoard[11] ^= 1ULL << (position[5]-1);
            pieceBoard[10] |= 1ULL << (position[5]+7);
            mailbox[square-1] = 12;
            mailbox[position[5]-1] = 0;
            mailbox[position[5]+7] = 11;
        }
    }
    return out;
}
int calculateScore(int move) {
    int start = extractStart(move);
    int end = extractEnd(move);
    int piece = mailbox[start-1];
    bool pieceColor = COLOR(piece);
    int pieceModifier = 10; //helps prioritize certain pieces over others
    switch (piece) {
        case 1: case 2: pieceModifier = 7; break;
        case 3: case 4: pieceModifier = 8; break;
        case 7: case 8: case 9: case 10: pieceModifier = 12; break;
        case 11: case 12: pieceModifier = 9; break;
    }
    int captured = mailbox[end-1];
    bool capture = captured != 0 || ((piece == 11 || piece == 12) && end == position[5]);
    bool promotion = (piece == 11 && end >= 57) || (piece == 12 && end <= 8);
    //capture/promotion
    if (capture || promotion) {
        int difference = 0;
        if (capture) {
            //most valuable victim, least valuable attacker
            int victimWorth = (captured == 0) ? 10 : abs(materialWorth[captured]);
            difference += (piece == 1 || piece == 2) ? 0 : 100 + victimWorth - abs(materialWorth[piece]);
        }
        if (promotion) {
            difference += 180;
        }
        //max of difference is 360, for "pawn takes queen promotes to queen"
        return INT32_MAX - 361 + difference;
    }
    int neededIndex = ((start - 1) << 6) | (end - 1);
    //killer moves heuristic
    if (killerMoves[neededIndex]) return INT32_MAX - 362;
    //history heuristic
    int timesAppeared = history[neededIndex];
    if (timesAppeared != 0) return (INT32_MAX - 373) + timesAppeared;
    //quiet moves not principal or in killer moves or in history,
    //counting up from 0 as opposed to counting down from 2147483647
    int cumulative = 0;
    //reward center-seeking moves
    float startProximity = distanceToCenter[start-1];
    float endProximity = distanceToCenter[end-1];
    int centerGain = round(startProximity - endProximity);
    if (piece != 1 && piece != 2) cumulative += centerGain;
    //reward forward moves
    cumulative += (pieceColor) ? getY[end-1] - getY[start-1] : getY[start-1] - getY[end-1];
    if (piece == 11 || piece == 12) {
        //reward pawn moves close to promotion
        bool farAdvanced = (pieceColor) ? getY[end-1] >= 6 : getY[end-1] <= 3;
        if (farAdvanced) cumulative += 20;
    }
    if (piece == 5 || piece == 6) {
        if (getY[end-1] == ((pieceColor) ? 7 : 2)) cumulative += 25;
        if (getY[end-1] == ((pieceColor) ? 8 : 1) || getY[end-1] == ((pieceColor) ? 6 : 3)) cumulative += 10;
    }
    return cumulative * pieceModifier;
}
int generateTacticalMoves() {
    uint64_t squares = friendlyPieceSquares;
    uint64_t friendlyPieces = squares & (~(pieceBoard[0] | pieceBoard[1]));
    uint64_t enemyPieces = enemyPieceSquares;
    uint64_t check = checkPieces();
    for (int i = 0; i < 64; i++) absolutePinRestrictions[i] = -1ULL;
    if (check == 0) {
        uint64_t enemyPiecesCopy = enemyPieces;
        while (enemyPiecesCopy != 0) {
            int pieceSquare = TRAILING_ZEROS(enemyPiecesCopy);
            int pieceid = mailbox[pieceSquare];
            uint64_t fullVisionPotential = getBitboard(pieceSquare, enemyPieces, pieceid);
            if (mailbox[pieceSquare] >= 3 && mailbox[pieceSquare] <= 8) {
                uint64_t intercepting = fullVisionPotential & friendlyPieces;
                if (POPCOUNT(intercepting) == 1)
                absolutePinRestrictions[TRAILING_ZEROS(intercepting)] = (fullVisionPotential
                | (1ULL << pieceSquare)) & (~(pieceBoard[0] | pieceBoard[1]));
            }
            enemyPiecesCopy &= (enemyPiecesCopy - 1);
        }
    }
    int quantity = 0;
    while (squares != 0) {
        int square = TRAILING_ZEROS(squares);
        uint64_t allMoves = legalMoves(square+1, check);
        while (allMoves != 0) {
            int candidate = compress(square+1, TRAILING_ZEROS(allMoves)+1);
            if (isTacticalMove(candidate)) tacticalMoves[quantity++] = candidate;
            allMoves &= (allMoves - 1);
        }
        squares &= (squares - 1);
    }
    return quantity;
}
int generateMoves() {
    uint64_t squares = friendlyPieceSquares;
    uint64_t friendlyPieces = squares & (~(pieceBoard[0] | pieceBoard[1]));
    uint64_t enemyPieces = enemyPieceSquares;
    uint64_t check = checkPieces();
    for (int i = 0; i < 64; i++) absolutePinRestrictions[i] = -1ULL;
    if (check == 0) {
        uint64_t enemyPiecesCopy = enemyPieces;
        while (enemyPiecesCopy != 0) {
            int pieceSquare = TRAILING_ZEROS(enemyPiecesCopy);
            int pieceid = mailbox[pieceSquare];
            uint64_t fullVisionPotential = getBitboard(pieceSquare, enemyPieces, pieceid);
            if (mailbox[pieceSquare] >= 3 && mailbox[pieceSquare] <= 8) {
                uint64_t intercepting = fullVisionPotential & friendlyPieces;
                if (POPCOUNT(intercepting) == 1)
                absolutePinRestrictions[TRAILING_ZEROS(intercepting)] = (fullVisionPotential
                | (1ULL << pieceSquare)) & (~(pieceBoard[0] | pieceBoard[1]));
            }
            enemyPiecesCopy &= (enemyPiecesCopy - 1);
        }
    }
    int quantity = 0;
    while (squares != 0) {
        int square = TRAILING_ZEROS(squares);
        uint64_t allMoves = legalMoves(square+1, check);
        while (allMoves != 0) {
            legalMoveList[quantity++] = compress(square+1, TRAILING_ZEROS(allMoves)+1);
            allMoves &= (allMoves - 1);
        }
        squares &= (squares - 1);
    }
    return quantity;
}
void sortMoves(int quantity) {
    int t = getTranspositionIndex();
    int hashedMove = (t == -1) ? 0 : extractTranspositionData(dataStorage[t], 1);
    for (int j = 0; j < quantity; j++) {
        if (t >= 0 && hashedMove == legalMoveList[j]) {
            movesWithScores[j] = -0x8000000000000000LL | (hashedMove & 0xffffffffLL);
            continue;
        }
        int score = calculateScore(legalMoveList[j]);
        movesWithScores[j] = (((int64_t) (~score)) << 32) | (legalMoveList[j] & 0xffffffffLL);
    }
    //Insertion sort is not faster than qsort, I tried
    qsort(movesWithScores, quantity, sizeof(int64_t), compareLongs);
    for (int j = 0; j < quantity; j++) legalMoveList[j] = (int) movesWithScores[j];
}
void sortTacticalMoves(int quantity) {
    for (int i = 0; i < quantity; i++) {
        int move = tacticalMoves[i];
        int start = extractStart(move);
        int end = extractEnd(move);
        int piece = mailbox[start-1];
        int captured = mailbox[end-1];
        int materialGain = (captured == 0) ? 0 : abs(materialWorth[captured]);
        materialGain -= (piece == 1 || piece == 2) ? 180 : abs(materialWorth[piece]);
        if ((piece == 11 && end >= 57) || (piece == 12 && end <= 8)) materialGain += 80;
        materialGain += 180;
        tacticalMovesWithScores[i] = (((int64_t) (~materialGain)) << 32) | (move & 0xffffffffL);
    }
    qsort(tacticalMovesWithScores, quantity, sizeof(int64_t), compareLongs);
    for (int i = 0; i < quantity; i++) tacticalMoves[i] = (int) tacticalMovesWithScores[i];
}
bool sufficientMaterial() {
    int whiteKnights = POPCOUNT(pieceBoard[8]), blackKnights = POPCOUNT(pieceBoard[9]),
    whitePieces = POPCOUNT(whitePieceSquares ^ pieceBoard[0]), blackPieces = POPCOUNT(blackPieceSquares ^ pieceBoard[1]);
    if ((pieceBoard[2] | pieceBoard[3] | pieceBoard[4] | pieceBoard[5] | pieceBoard[10] | pieceBoard[11]) != 0) return true;
    if (whitePieces == 2 && whiteKnights < 2) return true;
    if (blackPieces == 2 && blackKnights < 2) return true;
    return false;
}
bool pawnEndgame() {
    //if true, zugzwang may happen at some point -> cancel the null move prune
    return (pieceBoard[2] | pieceBoard[3] | pieceBoard[4] | pieceBoard[5]
    | pieceBoard[6] | pieceBoard[7] | pieceBoard[8] | pieceBoard[9]) == 0;
}
int simpleCheckmate() {
    /*
    0 = no, 1 = ladder - white, 2 = white with queen, 3 = white with rook,
    -1 = ladder - black, -2 = black with queen, -3 = black with rook
    */
    int whiteQueens = POPCOUNT(pieceBoard[2]), whiteRooks = POPCOUNT(pieceBoard[4]),
    blackQueens = POPCOUNT(pieceBoard[3]), blackRooks = POPCOUNT(pieceBoard[5]);
    int whiteHeavyPieces = whiteQueens + whiteRooks, blackHeavyPieces = blackQueens + blackRooks;
    if ((pieceBoard[6] | pieceBoard[7] | pieceBoard[8]
    | pieceBoard[9] | pieceBoard[10] | pieceBoard[11]) != 0) return 0;
    if (whiteHeavyPieces > 0 && blackHeavyPieces > 0) return 0;
    if (whiteHeavyPieces > 1) return 1;
    if (blackHeavyPieces > 1) return -1;
    if (whiteQueens == 1) return 2;
    if (whiteRooks == 1) return 3;
    if (blackQueens == 1) return -2;
    if (blackRooks == 1) return -3;
    return 0;
}
int evalQ(int alpha, int beta, int depth) {
    int checkmateMode = simpleCheckmate();
    if (checkmateMode != 0) {
        return (checkmateMode > 0)
            ? (4000 - sizeOfKingBox(checkmateMode))
            : (-4000 + sizeOfKingBox(checkmateMode));
    } //the smaller the box, the better
    nodes++;
    bool maximizing = position[0] == 1;
    bool checked = inCheck();
    int best = currentCount();
    if (!checked) {
        if (maximizing) {
            if (best >= beta) return best;
            alpha = MAX(alpha, best);
        } else {
            if (best <= alpha) return best;
            beta = MIN(beta, best);
        }
    }
    if (depth >= 5) return best;
    //if checked, consider all legal moves, if not, only consider tactical moves
    int quantity;
    if (checked) {
        quantity = generateMoves();
        sortMoves(quantity);
        memmove(movesStorageQ[depth], legalMoveList, quantity * sizeof(int));
        for (int i = 0; i < quantity; i++) {
            if (movesStorageQ[depth][i] == 0) break;
            int move = movesStorageQ[depth][i];
            int movedPiece = mailbox[extractStart(move) - 1];
            int captured = mailbox[extractEnd(move) - 1];
            bool wcsBefore = position[1] == 1;
            bool wclBefore = position[2] == 1;
            bool bcsBefore = position[3] == 1;
            bool bclBefore = position[4] == 1;
            int enPassantSquareBefore = position[5];
            int halfmoveBefore = position[6];
            uint64_t zobristBefore = currentZobrist;
            makeMove(move);
            int potential;
            potential = evalQ(alpha, beta, depth + 1);
            undoMove(move, movedPiece, captured, wcsBefore, wclBefore, bcsBefore,
            bclBefore, enPassantSquareBefore, halfmoveBefore, zobristBefore);
            if (maximizing) {
                best = MAX(best, potential);
                alpha = MAX(alpha, best);
            } else {
                best = MIN(best, potential);
                beta = MIN(beta, best);
            }
            if (alpha >= beta) break;
        }
    } else {
        quantity = generateTacticalMoves();
        sortTacticalMoves(quantity);
        memmove(movesStorageQ[depth], tacticalMoves, quantity * sizeof(int));
        for (int i = 0; i < quantity; i++) {
            if (movesStorageQ[depth][i] == 0) break;
            int move = movesStorageQ[depth][i];
            int movedPiece = mailbox[extractStart(move) - 1];
            int captured = mailbox[extractEnd(move) - 1];
            //delta pruning, prune if current score + material worth + a margin is still unable to raise alpha
            if (extractEnd(move) == position[5] && (movedPiece == 11 || movedPiece == 12)) {
                if (maximizing ? (best + 20 > alpha) : (best - 20 > beta)) continue;
            } else {
                if (maximizing
                ? (best + abs(materialWorth[captured]) + 10 < alpha)
                : (best - abs(materialWorth[captured]) - 10 > beta)) continue;
            }
            bool wcsBefore = position[1] == 1;
            bool wclBefore = position[2] == 1;
            bool bcsBefore = position[3] == 1;
            bool bclBefore = position[4] == 1;
            int enPassantSquareBefore = position[5];
            int halfmoveBefore = position[6];
            uint64_t zobristBefore = currentZobrist;
            makeMove(move);
            int potential;
            potential = evalQ(alpha, beta, depth + 1);
            undoMove(move, movedPiece, captured, wcsBefore, wclBefore, bcsBefore,
            bclBefore, enPassantSquareBefore, halfmoveBefore, zobristBefore);
            if (maximizing) {
                best = MAX(best, potential);
                alpha = MAX(alpha, best);
            } else {
                best = MIN(best, potential);
                beta = MIN(beta, best);
            }
            if (alpha >= beta) break;
        }
    }
    return best;
}
NodeType nodeSequence(NodeType nodeType) {
    if (nodeType == CUT) return ALL;
    if (nodeType == ALL) return CUT;
    return PV;
}
int64_t evalDepth(int depth, int alpha, int beta, int64_t previousResult, NodeType nodeType) {
    if (depth == maxDepth) {
        for (int i = 0; i < 4096; i++) killerMoves[i] = false;
    }
    if (previousResult != BASE_LEFT_BIT && depth == maxDepth) {
        //aspiration window
        int evalOnly = (int)(previousResult >> 32);
        int lower = (evalOnly > -8192) ? evalOnly - 50 : -8192;
        //in case previousResult[0] is less than 50 away from -8192
        int higher = (evalOnly < 8191) ? evalOnly + 50 : 8191;
        //in case previousResult[0] is less than 50 away from 8191
        int64_t shallowSearch = evalDepth(depth, lower, higher, BASE_LEFT_BIT, nodeType);
        if ((shallowSearch >> 32) < higher && (shallowSearch >> 32) > lower) return shallowSearch;
    }
    int alphaOriginal = alpha;
    int betaOriginal = beta;
    int bound = 0;
    int t = getTranspositionIndex();
    if (t != -1) {
        if (extractTranspositionData(dataStorage[t], 2) >= depth) {
            int eval = extractTranspositionData(dataStorage[t], 0);
            int move = extractTranspositionData(dataStorage[t], 1);
            int boundFound = extractTranspositionData(dataStorage[t], 3);
            if (boundFound == 0) return (((int64_t)eval) << 32) | (move & RIGHT_BITS_ONLY);
            if (boundFound == -1) {
                if (eval >= beta) return (((int64_t)eval) << 32) | (move & RIGHT_BITS_ONLY);
                alpha = MAX(alpha, eval);
            }
            if (boundFound == 1) {
                if (eval <= alpha) return (((int64_t)eval) << 32) | (move & RIGHT_BITS_ONLY);
                beta = MIN(beta, eval);
            }
            if (alpha >= beta) {
                if (!isTacticalMove(move)) storeQuietMove(move, depth);
                return (((int64_t)eval) << 32) | (move & RIGHT_BITS_ONLY);
            }
        }
    }
    nodes++;
    bool maximizing = position[0] == 1;
    bool alphaBetaReduced = maximizing ? beta < 8191 : alpha > -8192;
    bool checked = inCheck();
    if (depth > 2 && alphaBetaReduced && !pawnEndgame()
    && !checked && depth < maxDepth && POPCOUNT(currentActivePieces) > 2) { //don't want to do this at the root node
        //null move pruning, pass the move and if the position is stil really good, return beta
        int64_t evalPass;
        int enPassantSquare = position[5];
        position[0] = 1 - position[0]; //make a null move
        position[5] = 0;
        currentZobrist ^= whiteToMove;
        currentZobrist ^= blackToMove;
        if (enPassantSquare != 0) currentZobrist ^= zobrist[enPassantSquare-1][12];
        int nullDepth = depth - 3;
        evalPass = maximizing
        ? evalDepth(nullDepth, beta - 1, beta, BASE_LEFT_BIT, CUT)
        : evalDepth(nullDepth, alpha, alpha + 1, BASE_LEFT_BIT, CUT);
        position[0] = 1 - position[0]; //restore original position
        position[5] = enPassantSquare;
        currentZobrist ^= whiteToMove;
        currentZobrist ^= blackToMove;
        if (enPassantSquare != 0) currentZobrist ^= zobrist[enPassantSquare-1][12];
        if (maximizing ? (evalPass >> 32) >= beta : (evalPass >> 32) <= alpha) {
            return ((int64_t)(maximizing ? beta : alpha)) << 32;
        }
    }
    int staticEval = currentCount();
    if ((depth == 2 || depth == 3) && alphaBetaReduced && !checked && nodeType != PV && depth < maxDepth) {
        //reverse futility pruning, return beta if static evaluation is so much higher than beta
        if (maximizing) {
            if (staticEval - 10 > beta) return ((int64_t) beta) << 32;
        } else {
            if (staticEval + 10 < alpha) return ((int64_t) alpha) << 32;
        }
    }
    if (depth == 0) return ((int64_t)evalQ(alpha, beta, 0)) << 32;
    //razoring, drop to quiescence search if static evaluation is so much lower than alpha
    if (depth == 1 && alphaBetaReduced && !checked && nodeType == ALL && depth < maxDepth) {
        if (maximizing) {
            if (staticEval + 10 < alpha) return ((int64_t)evalQ(alpha, beta, 0)) << 32;
        } else {
            if (staticEval - 10 > beta) return ((int64_t)evalQ(alpha, beta, 0)) << 32;
        }
    }
    int quantity = generateMoves();
    if (quantity == 0) {
        if (checked) return (position[0] == 1) ? (-4000LL << 32) : (4000LL << 32);
        return 0;
    }
    sortMoves(quantity);
    memmove(movesStorage[depth - 1], legalMoveList, quantity * sizeof(int));
    int evaluation = maximizing ? -8192 : 8191;
    int bestMove = 0;
    bool zeroWindow = beta - alpha == 1;
    int crushingMoves = 0;
    for (int i = 0; i < quantity; i++) {
        if (movesStorage[depth - 1][i] == 0) break;
        int move = movesStorage[depth - 1][i];
        int movedPiece = mailbox[extractStart(move) - 1];
        int captured = mailbox[extractEnd(move) - 1];
        bool wcsBefore = position[1] == 1;
        bool wclBefore = position[2] == 1;
        bool bcsBefore = position[3] == 1;
        bool bclBefore = position[4] == 1;
        int enPassantSquareBefore = position[5];
        int halfmoveBefore = position[6];
        uint64_t zobristBefore = currentZobrist;
        makeMove(move);
        staticEval = currentCount();
        //futility pruning, prune if static evaluation is so much lower than alpha
        if (depth == 1 && alphaBetaReduced && !checked && nodeType == ALL && depth < maxDepth) {
            if (maximizing) {
                if (staticEval + 10 < alpha) {
                    undoMove(move, movedPiece, captured, wcsBefore, wclBefore, bcsBefore,
                    bclBefore, enPassantSquareBefore, halfmoveBefore, zobristBefore);
                    continue;
                }
            } else {
                if (staticEval - 10 > beta) {
                    undoMove(move, movedPiece, captured, wcsBefore, wclBefore, bcsBefore,
                    bclBefore, enPassantSquareBefore, halfmoveBefore, zobristBefore);
                    continue;
                }
            }
        }
        //extended futility pruning, prune if static evaluation is a ton less than alpha
        if (depth == 2 && alphaBetaReduced && !checked && nodeType == ALL && depth < maxDepth) {
            if (maximizing) {
                if (staticEval + 20 < alpha) {
                    undoMove(move, movedPiece, captured, wcsBefore, wclBefore, bcsBefore,
                    bclBefore, enPassantSquareBefore, halfmoveBefore, zobristBefore);
                    continue;
                }
            } else {
                if (staticEval - 20 > beta) {
                    undoMove(move, movedPiece, captured, wcsBefore, wclBefore, bcsBefore,
                    bclBefore, enPassantSquareBefore, halfmoveBefore, zobristBefore);
                    continue;
                }
            }
        }
        //multi-cut, search the first 5 moves at super shallow depth, if 2 or more beat beta, return beta
        if (zeroWindow && i < 5 && depth > 3) {
            int shallow = (int)(evalDepth(depth - 3, alpha, beta, BASE_LEFT_BIT, CUT) >> 32);
            if (nodeType != PV) {
                if (maximizing) {
                    if (shallow > beta) {
                        if (++crushingMoves == 2) {
                            undoMove(move, movedPiece, captured, wcsBefore, wclBefore, bcsBefore,
                            bclBefore, enPassantSquareBefore, halfmoveBefore, zobristBefore);
                            return ((int64_t) beta) << 32;
                        }
                    }
                } else {
                    if (shallow < alpha) {
                        if (++crushingMoves == 2) {
                            undoMove(move, movedPiece, captured, wcsBefore, wclBefore, bcsBefore,
                            bclBefore, enPassantSquareBefore, halfmoveBefore, zobristBefore);
                            return ((int64_t) alpha) << 32;
                        }
                    }
                }
            }
        }
        int potential;
        //principal variation search, search the first move fully, then search subsequent moves with zero window and do a full search if it performs well
        if (i == 0) {
            potential = (int)(evalDepth(depth - 1, alpha, beta, BASE_LEFT_BIT, nodeSequence(nodeType)) >> 32);
        } else {
            if (!isTacticalMove(move) && !checked && depth >= 4) {
                //late move reductions, near leaf nodes, search at depth - 2 first, and if it performs well search at depth - 1
                if (maximizing) {
                    int trial = (int)(evalDepth(depth - 3, alpha, alpha + 1, BASE_LEFT_BIT, CUT) >> 32);
                    potential = (trial > alpha) ? (int)(evalDepth(depth - 1, alpha, beta, BASE_LEFT_BIT, CUT) >> 32) : trial;
                } else {
                    int trial = (int)(evalDepth(depth - 3, beta - 1, beta, BASE_LEFT_BIT, CUT) >> 32);
                    potential = (trial < beta) ? (int)(evalDepth(depth - 1, alpha, beta, BASE_LEFT_BIT, CUT) >> 32) : trial;
                }
            } else {
                if (zeroWindow) {
                    // alpha + 1 = beta, so second search does the exact same thing
                    if (maximizing) potential = (int)(evalDepth(depth - 1, alpha, beta, BASE_LEFT_BIT, CUT) >> 32);
                    else potential = (int)(evalDepth(depth - 1, alpha, beta, BASE_LEFT_BIT, CUT) >> 32);
                } else {
                    if (maximizing) {
                        int trial = (int)(evalDepth(depth - 1, alpha, alpha + 1, BASE_LEFT_BIT, CUT) >> 32);
                        potential = (trial > alpha) ? (int)(evalDepth(depth - 1, alpha, beta, BASE_LEFT_BIT, PV) >> 32) : trial;
                    } else {
                        int trial = (int)(evalDepth(depth - 1, beta - 1, beta, BASE_LEFT_BIT, CUT) >> 32);
                        potential = (trial < beta) ? (int)(evalDepth(depth - 1, alpha, beta, BASE_LEFT_BIT, PV) >> 32) : trial;
                    }
                }
            }
        }
        undoMove(move, movedPiece, captured, wcsBefore, wclBefore, bcsBefore,
        bclBefore, enPassantSquareBefore, halfmoveBefore, zobristBefore);
        if (maximizing) {
            if (potential > evaluation) {
                evaluation = potential;
                bestMove = movesStorage[depth - 1][i];
            }
            alpha = MAX(alpha, evaluation);
        } else {
            if (potential < evaluation) {
                evaluation = potential;
                bestMove = movesStorage[depth - 1][i];
            }
            beta = MIN(beta, evaluation);
        }
        if (alpha >= beta) {
            if (!isTacticalMove(movesStorage[depth - 1][i]))
            storeQuietMove(movesStorage[depth - 1][i], depth);
            break;
        }
    }
    bound = evaluation <= alphaOriginal ? 1 : evaluation >= betaOriginal ? -1 : 0;
    store(evaluation, bestMove, depth, bound);
    return (((int64_t) evaluation) << 32) | bestMove;
}

void display() {
    char output[64] = {0};
    for (int i = 0; i < 12; i++) {
        uint64_t bitboardCopy = pieceBoard[i];
        while (bitboardCopy != 0) {
            output[TRAILING_ZEROS(bitboardCopy)] = getChar(i+1);
            bitboardCopy &= (bitboardCopy-1);
        }
    }
    for (int i = 7; i >= 0; i--) {
        for (int j = 0; j < 8; j++) {
            if (output[i * 8 + j] == 0) printf("  ");
            else printf("%c ", output[i * 8 + j]);
        }
        printf("\n");
    }
}
void displayStats() {
    int materialCount = 0, pieceActivityCount = 0, centralControlCount = 0,
    kingSafetyCount = 0, spaceCount = 0, rookCount = 0, outpostsCount = 0;
    for (int s = 0; s < 64; s++) {
        materialCount += material[s];
        pieceActivityCount += pieceActivity[s];
        centralControlCount += centralControl[s];
        kingSafetyCount += kingSafety[s];
        spaceCount += space[s];
        rookCount += rooksSeventh[s];
        outpostsCount += outposts[s];
    }
    printf("Current zobrist hash: %" PRIu64 "\n", currentZobrist);
    if (inCheck()) printf("In check? yes\nLegal moves: ");
    else printf("In check? no\nLegal moves: ");
    int quantity = generateMoves();
    for (int i = 0; i < quantity; i++) {
        int start = extractStart(legalMoveList[i]);
        int end = extractEnd(legalMoveList[i]);
        int x1 = getX[start-1];
        int y1 = getY[start-1];
        int x2 = getX[end-1];
        int y2 = getY[end-1];
        printf("%c%d%c%d, ", ((char)(x1 + 96)), y1, ((char)(x2 + 96)), y2);
    }
    sortMoves(quantity);
    printf("\nAfter move ordering: ");
    for (int i = 0; i < quantity; i++) {
        int start = extractStart(legalMoveList[i]);
        int end = extractEnd(legalMoveList[i]);
        int x1 = getX[start-1];
        int y1 = getY[start-1];
        int x2 = getX[end-1];
        int y2 = getY[end-1];
        printf("%c%d%c%d, ", ((char)(x1 + 96)), y1, ((char)(x2 + 96)), y2);
    }
    if (simpleCheckmate() == 0) printf("\nCheckmate algorithm activated? no\n");
    else printf("\nCheckmate algorithm activated? yes\n");
    printf("Material count: %d\n", materialCount);
    printf("Piece activity differential: %d\n", pieceActivityCount);
    printf("Central control differential: %d\n", centralControlCount);
    printf("King safety differential: %d\n", kingSafetyCount);
    printf("Space differential: %d\n", spaceCount);
    printf("Advanced rook differential: %d\n", rookCount);
    printf("Outposts: %d\n", outpostsCount);
    int active = POPCOUNT(currentActivePieces);
    printf("Number of really active pieces: %d\n", active);
    printf("Endgame multiplier: %f\n", currentEndgamePercent);
    float staticEval = currentCount() / 10.0f;
    printf("Static evaluation: %f\n", staticEval);
}
int main() {
    printf("Initializing...");
    srand(0x23C92E2A);
    rookAttacks = (uint64_t **)malloc(64 * sizeof(*rookAttacks));
    if (rookAttacks == NULL) return 1;
    bishopAttacks = (uint64_t **)malloc(64 * sizeof(*bishopAttacks));
    if (bishopAttacks == NULL) {
        free(rookAttacks);
        rookAttacks = NULL;
        return 1;
    }
    for (int i = 0; i < 64; i++) {
        int rookSize = 1 << (64 - rookShifts[i]);
        rookAttacks[i] = (uint64_t *)malloc(rookSize * sizeof(uint64_t));
        if (rookAttacks[i] == NULL) {
            for (int j = 0; j < i; j++) {
                free(rookAttacks[j]);
                rookAttacks[j] = NULL;
            }
            free(rookAttacks);
            rookAttacks = NULL;
            return 1;
        }
    }
    for (int i = 0; i < 64; i++) {
        int bishopSize = 1 << (64 - bishopShifts[i]);
        bishopAttacks[i] = (uint64_t *)malloc(bishopSize * sizeof(uint64_t));
        if (bishopAttacks[i] == NULL) {
            for (int j = 0; j < 64; j++) {
                free(rookAttacks[j]);
                rookAttacks[j] = NULL;
            }
            free(rookAttacks);
            rookAttacks = NULL;
            for (int j = 0; j < i; j++) {
                free(bishopAttacks[j]);
                bishopAttacks[j] = NULL;
            }
            free(bishopAttacks);
            bishopAttacks = NULL;
            return 1;
        }
    }
    for (int i = 0; i < 64; i++) {
        rookRelevant[i] = relevantRookMask(i);
        bishopRelevant[i] = relevantBishopMask(i);
        int rookSubsets = 1 << POPCOUNT(rookRelevant[i]);
        for (int subset = 0; subset < rookSubsets; subset++) {
            uint64_t blockers = expand(subset, rookRelevant[i]);
            int index = (int) ((blockers * rookMagics[i]) >> rookShifts[i]);
            rookAttacks[i][index] = fillWithRook(i, blockers);
        }
        int bishopSubsets = 1 << POPCOUNT(bishopRelevant[i]);
        for (int subset = 0; subset < bishopSubsets; subset++) {
            uint64_t blockers = expand(subset, bishopRelevant[i]);
            int index = (int) ((blockers * bishopMagics[i]) >> bishopShifts[i]);
            bishopAttacks[i][index] = fillWithBishop(i, blockers);
        }
        for (int j = 0; j < 64; j++) {
            int x1 = getX[i];
            int y1 = getY[i];
            int x2 = getX[j];
            int y2 = getY[j];
            float hypotenuse = (float) hypot(x2 - x1, y2 - y1);
            for (int k = 0; k < 13; k++)
            safetyMultipliers[i][j][k] = (i == j || hypotenuse > 3) ? 0.0f : abs(materialWorth[k]) * 0.1f / hypotenuse;
        }
        translateSquare[i][0] = translate(i+1, 1, 0);
        translateSquare[i][1] = translate(i+1, 1, 1);
        translateSquare[i][2] = translate(i+1, 0, 1);
        translateSquare[i][3] = translate(i+1, -1, 1);
        translateSquare[i][4] = translate(i+1, -1, 0);
        translateSquare[i][5] = translate(i+1, -1, -1);
        translateSquare[i][6] = translate(i+1, 0, -1);
        translateSquare[i][7] = translate(i+1, 1, -1);
        for (int j = 0; j < 13; j++) zobrist[i][j] = randomLong();
    }
    empty = randomLong();
    whiteToMove = randomLong();
    blackToMove = randomLong();
    zobristWCS = randomLong();
    zobristWCL = randomLong();
    zobristBCS = randomLong();
    zobristBCL = randomLong();
    currentZobrist = empty;
    uint64_t whiteMask, blackMask;
    for (int i = 0; i < 65536; i++) {
        whiteMask = ((uint64_t) (i)) << 8;
        blackMask = ((uint64_t) (i)) << 40;
        whiteHoleRef[i] = getWhiteHoles(whiteMask);
        blackHoleRef[i] = getBlackHoles(blackMask);
    }
    for (int i = 0; i < 64; i++) {
        if (getX[i] == 1) {
            int currentY = getY[i];
            while (currentY < 8) {
                int currentSquareId = ((++currentY) - 1) * 8;
                whitePassedPawnChecks[i] |= (1L << currentSquareId);
                whitePassedPawnChecks[i] |= (1L << (currentSquareId + 1));
            }
            currentY = getY[i];
            while (currentY > 1) {
                int currentSquareId = ((--currentY) - 1) * 8;
                blackPassedPawnChecks[i] |= (1L << currentSquareId);
                blackPassedPawnChecks[i] |= (1L << (currentSquareId + 1));
            }
        } else if (getX[i] == 8) {
            int currentY = getY[i];
            while (currentY < 8) {
                int currentSquareId = ((++currentY) - 1) * 8 + 7;
                whitePassedPawnChecks[i] |= (1L << currentSquareId);
                whitePassedPawnChecks[i] |= (1L << (currentSquareId - 1));
            }
            currentY = getY[i];
            while (currentY > 1) {
                int currentSquareId = ((--currentY) - 1) * 8 + 7;
                blackPassedPawnChecks[i] |= (1L << currentSquareId);
                blackPassedPawnChecks[i] |= (1L << (currentSquareId - 1));
            }
        } else {
            int currentY = getY[i];
            while (currentY < 8) {
                int currentSquareId = ((++currentY) - 1) * 8 + (getX[i] - 1);
                whitePassedPawnChecks[i] |= (1L << currentSquareId);
                whitePassedPawnChecks[i] |= (1L << (currentSquareId - 1));
                whitePassedPawnChecks[i] |= (1L << (currentSquareId + 1));
            }
            currentY = getY[i];
            while (currentY > 1) {
                int currentSquareId = ((--currentY) - 1) * 8 + (getX[i] - 1);
                blackPassedPawnChecks[i] |= (1L << currentSquareId);
                blackPassedPawnChecks[i] |= (1L << (currentSquareId - 1));
                blackPassedPawnChecks[i] |= (1L << (currentSquareId + 1));
            }
        }
    }
    printf("done\nFEN: ");
    char fen[256];
    if (fgets(fen, sizeof fen, stdin) == NULL) {
        fprintf(stderr, "Failed to read FEN input.\n");
        freeEverything();
        return 1;
    }
    int i = 0, element = 1, row = 8, column = 1;
    char current = fen[i];
    do {
        if (current == ' ') {
            element++;
            current = fen[++i];
            continue;
        }
        if (current == '\0') {
            current = fen[++i];
            continue;
        }
        switch (element) {
            case 1:
                if (current == '/') {
                    row--;
                    column = 1;
                } else if (isdigit((unsigned char)current)) {
                    column += (int)(current - '0');
                } else {
                    int id = getId(current);
                    if (id == 0) {
                        fprintf(stderr, "Invalid FEN element 1");
                        freeEverything();
                        return 1;
                    }
                    int square = (row - 1) * 8 + column;
                    mailbox[square-1] = id;
                    pieceBoard[id-1] |= (1ULL << (square-1));
                    currentZobrist ^= zobrist[square-1][id-1];
                    column++;
                }
                break;
            case 2:
                if (current == 'w') {
                    position[0] = 1;
                    currentZobrist ^= whiteToMove;
                } else if (current == 'b') {
                    position[0] = 0;
                    currentZobrist ^= blackToMove;
                } else {
                    fprintf(stderr, "Invalid FEN element 2");
                    freeEverything();
                    return 1;
                }
                break;
            case 3:
                switch (current) {
                    case '-': break;
                    case 'K': position[1] = 1; currentZobrist ^= zobristWCS; break;
                    case 'Q': position[2] = 1; currentZobrist ^= zobristWCL; break;
                    case 'k': position[3] = 1; currentZobrist ^= zobristBCS; break;
                    case 'q': position[4] = 1; currentZobrist ^= zobristBCL; break;
                    default: fprintf(stderr, "Invalid FEN element 3"); freeEverything(); return 1;
                }
                break;
            case 4:
                switch (current) {
                    case '-': break;
                    case 'a': case 'b': case 'c': case 'd':
                    case 'e': case 'f': case 'g': case 'h':
                        position[5] = (int)(current - '`');
                        current = fen[++i];
                        if (current == '3') position[5] += 16;
                        else if (current == '6') position[5] += 40;
                        else {
                            fprintf(stderr, "Invalid FEN element 4");
                            freeEverything();
                            return 1;
                        }
                        currentZobrist ^= zobrist[position[5]-1][12];
                        break;
                    default: fprintf(stderr, "Invalid FEN element 4"); freeEverything(); return 1;
                }
                break;
            case 5:
                if (!isdigit((unsigned char)current)) {
                    fprintf(stderr, "Invalid FEN element 5");
                    freeEverything();
                    return 1;
                }
                if (fen[i+1] == ' ') position[6] = (int)(current - '0');
                else {
                    position[6] = (int)(current - '0');
                    position[6] *= 10;
                    current = fen[++i];
                    if (fen[i+1] == ' ') position[6] += (int)(current - '0');
                    else {
                        //triple digit halfmove counter means the game is already over
                        fprintf(stderr, "Game already over by 50 move rule");
                        freeEverything();
                        return 1;
                    } 
                }
                break;
            default: break;
        }
        current = fen[++i];
    } while (current != '\0');
    whitePieceSquares = occupiedSquares(true);
    blackPieceSquares = occupiedSquares(false);
    friendlyPieceSquares = occupiedSquares(position[0] == 1);
    enemyPieceSquares = occupiedSquares(position[0] == 0);
    pieceSquares = whitePieceSquares | blackPieceSquares;
    updateEvaluation(pieceSquares);
    updateEndgamePercent();
    updatePassedPawns();
    for (int j = 0; j < 64; j++) absolutePinRestrictions[j] = -1ULL;
    int showStats = 0;
    printf("Show stats? ");
    scanf("%d", &showStats);
    if (showStats) {
        display();
        displayStats();
    }
    if (!sufficientMaterial()) {
        fprintf(stderr, "Game already over by insufficient material");
        freeEverything();
        return 1;
    }
    int quantity = generateMoves();
    if (quantity == 0) {
        fprintf(stderr, "Game already over");
        freeEverything();
        return 1;
    }
    printf("Depth: ");
    scanf("%d", &maxDepth);
    int64_t lastCompleted = BASE_LEFT_BIT;
    while (maxDepth > 100) {
        printf("Can't go beyond that. Depth: ");
        scanf("%d", &maxDepth);
    }
    if (maxDepth >= 0) {
        for (int j = 0; j <= maxDepth; j++){
            printf("Running at depth: %d\n", j);
            printf("Calculating...\n");
            uint64_t start = getNanos();
            nodes = 0ULL;
            lastCompleted = evalDepth(j, -8192, 8191, lastCompleted, PV);
            float timeTaken = (getNanos() - start) / 1000000000.0f;
            int raw = (int)(lastCompleted >> 32);
            float rawEval = raw;
            float evaluation = rawEval / 10.0f; // convert decipawns (1/10 pawn) to pawns
            if (evaluation > 800 || evaluation < -800) {
                printf("%c[33m", escape);
                printf("Evaluation: %f", evaluation);
                printf("%c[0m", escape);
                printf("\n");
            }
            else printf("Evaluation: %f\n", evaluation);
            int bestMove = (int)(lastCompleted & 0xffffffffL);
            int moveStart = extractStart(bestMove);
            int moveEnd = extractEnd(bestMove);
            int x1 = getX[moveStart-1];
            int y1 = getY[moveStart-1];
            int x2 = getX[moveEnd-1];
            int y2 = getY[moveEnd-1];
            printf("Best move: %c%d%c%d\n", ((char)(x1 + 96)), y1, ((char)(x2 + 96)), y2);
            printf("in %f seconds\n", timeTaken);
            printf("Total nodes searched: %" PRIu64 "\n", nodes);
            printf("Nodes per second: %f\n\n", (nodes / timeTaken));
        }
    }
    freeEverything();
    return 0;
}