#pragma once
#include "game/game.h"
#include "platform/platform.h"
#include <stdint.h>

typedef uint32_t Color;
enum { BG=0x060915, WHITE=0xf4f5ff, GREY=0x9caace, BLUE=0x4d6bfe, ICE=0x76daff,
       GOLD=0xffac41, YELLOW=0xffef76, RED=0xff486b, LIME=0xa6ff00, INK=0x101431,
       NAVY=0x111a37, RULE=0x3e558b };
typedef struct { unsigned short ch; Color fg,bg; } Cell;
extern int W,H;
extern Cell *canvas;
void resizeCanvas(int width,int height);
void beginFrame(Color bg);
void put(int x,int y,int ch,Color fg,Color bg);
int columns(const char *s);
void label(int x,int y,Color fg,const char *fmt,...);
void center(int x,int y,Color fg,const char *fmt,...);
void box(int x,int y,int w,int h,Color color);
void button(int id,int x,int y,int width,const char *name,bool selected);
int hit(int x,int y);
Color blend(Color a,Color b,double t);
Color scale(Color a,double t);
const char *encode(size_t *size);
void present(void);
bool ready(void);
enum { NORMAL, HURT, HAPPY, DANCE };
void whale(int cx,int bottom,int height,double t,int pose);
void goblin(int cx,int y,Color color,int pose);
void logo(int cx,int y,int scale,double t);
void introFrame(double t);
void photo(int id,int left,int top,int width,int rows,double light,double flash);
void openingFrame(double t);
#define OPENING_SECONDS 10.9
void intro(void);
void backdrop(double t);
void audioButtons(int right,int y);
bool handleAudio(Event e);
void homeFrame(int selected,double t);
int home(void);
int modeMenu(int game);
bool nickname(Player *player,int index);
int dialog(const char *title,const char *detail,const char *yes,const char *no);
void manual(bool table);
void rankings(void);
void results(const Player *players,bool versus,bool failedSave);
Move readMove(Round *r,char input[64]);
void battleFrame(const Round *r,const char *input,int selection,double t,double elapsed);
bool endRound(const Round *r);
void runGame(int game,bool versus);
#define SCORE_PATH(game) ((game)==DIGIT?"digit.dat":"hex.dat")
#define VERSION "v1.0.0"
