#pragma once
#include <stdbool.h>
#include <time.h>

enum { DIGIT=1, HEX=2, CAP=8, TOP=5, NAME_SIZE=48 };
typedef struct Round Round;
typedef enum { LEAVE, GUESS, HINT } Move;
typedef Move (*Reader)(Round *, char input[64]);

typedef struct {
    char name[NAME_SIZE];
    int points, turns, seconds, stages, hints, repeats;
    bool ace, noHelp, fast;
} Player;

struct Round {
    int game, stage, coins;
    bool versus, finished, won;
    Player *players;
    int active;
    Reader read;
    time_t start;
    int paused;
    char secret[4], shown[4];
    int turns, count, hintLimit, hints, repeats;
    char guesses[CAP][4], marks[CAP][4];
    int positions[CAP], misplaced[CAP], number[CAP];
    bool duplicate[CAP], seenDigit[10], excluded[16];
    char message[160];
    int base, points, seconds;
    bool ace, fast, noHelp;
};
#define DIGITS "0123456789ABCDEF"
void playRound(Round *r);
bool validGuess(int game, char *input);
bool useHint(Round *r);
void remember(Round *r, const char *input, const char *marks, int right, int near);
void digitFeedback(Round *r, int guess, char relation);
void finish(Round *r, bool won, int base);
void accumulate(Player *p, const Round *r);
const char *rankName(const Player *p);
int comparePlayers(const Player *a, const Player *b);
typedef struct {Player row[TOP]; int count;} Board;
bool readBoard(Board *b, const char *path);
bool saveScore(const char *path, const Player *p);
