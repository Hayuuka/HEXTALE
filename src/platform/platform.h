#pragma once
#include <stdbool.h>
#include <stddef.h>
#include "music_ids.h"

enum { IDLE=0, ENTER=13, BACKSPACE=8, ESC=27, UP=256, DOWN, LEFT, RIGHT, CLICK, HOVER, RESIZE, QUIT, OTHER, SOUND_KEY, MUSIC_KEY };
typedef struct { int key, x, y; unsigned short ch; } Event;
bool openScreen(void);
void closeScreen(void);
void dimensions(int *w, int *h);
void output(const char *data, size_t length);
Event pollEvent(int waitMs);
double now(void);
bool quitting(void);
enum { TAP, ACCEPT, WRONG, CLEAR, FAIL, START, TIP };
void sound(int effect);
void mute(void);
bool muted(void);
void stopAudio(void);
const unsigned char *imageData(int id);
void playClip(int id);
void playMusic(int track);
void stopMusic(void);
void toggleMusic(void);
bool musicMuted(void);
bool musicAvailable(void);
