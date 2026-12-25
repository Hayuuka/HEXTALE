#include "platform.h"
#include <windows.h>
#include <mmsystem.h>
#include <stdint.h>
#include <string.h>

// 8 位单声道方波。音符首尾留出短包络，点击时不阻塞绘制。
typedef struct {
    char riff[4]; uint32_t length; char wave[8]; uint32_t fmt;
    uint16_t pcm, channels; uint32_t rate, bytes;
    uint16_t align, bits; char data[4]; uint32_t size;
    unsigned char samples[24000];
} Wave;
static Wave wave={{'R','I','F','F'},0,{'W','A','V','E','f','m','t',' '},16,1,1,24000,24000,1,8,{'d','a','t','a'},0,{0}};
static bool silent;

static void *resource(int id,DWORD minimum) {
    HRSRC res=FindResourceW(NULL,MAKEINTRESOURCEW(id),MAKEINTRESOURCEW(10));
    if (!res || SizeofResource(NULL,res)<minimum) return NULL;
    return LockResource(LoadResource(NULL,res));
}

const unsigned char *imageData(int id) {
    return resource(id,192*192*3);
}

void playClip(int id) {
    const void *data=resource(id,44);
    if (!silent && data) PlaySoundA(data,NULL,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
}

void stopAudio(void) { PlaySoundA(NULL,NULL,0); }
bool muted(void) {return silent;}
void mute(void) {silent=!silent; if (silent) stopAudio(); else sound(TAP);}

void sound(int effect) {
    static const int notes[][9]={
        {740},{523,784},{185,123},{523,659,784,1047,1319},
        {392,330,247,165},{392,523,659,784,659,784,1047,1319},{880,1175}
    };
    static const int durations[]={36,65,88,102,135,118,90};
    if (silent) return;
    stopAudio();
    int n=durations[effect]*24;
    int pos=0;
    for (int j=0;notes[effect][j];j++) {
        for (int i=0;i<n;i++) {
            int fade=i<n-i ? i : n-i;
            int amp=fade<120 ? 16*fade/120 : 16;
            wave.samples[pos++]=(unsigned char)(128+((i*notes[effect][j]/12000)%2?amp:-amp));
        }
    }
    wave.size=(uint32_t)pos;
    wave.length=36+wave.size;
    PlaySoundA((LPCSTR)&wave,NULL,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
}
