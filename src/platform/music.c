#include "platform.h"
#include <windows.h>
#include <mmsystem.h>

// 独立于 PlaySound 的音效通道。PCM 直接引用 EXE 内的只读资源。
static HWAVEOUT device;
static WAVEHDR buffer;
static int current;
static bool paused;

bool musicAvailable(void) { return device!=NULL; }
bool musicMuted(void) { return paused; }

void toggleMusic(void) {
    if (!device) return;
    MMRESULT result=paused ? waveOutRestart(device) : waveOutPause(device);
    if (result==MMSYSERR_NOERROR) paused=!paused;
}

void stopMusic(void) {
    if (!device) return;
    waveOutReset(device);
    if (buffer.dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(device,&buffer,sizeof buffer);
    waveOutClose(device);
    device=NULL;
    current=0;
}

void playMusic(int track) {
    if (current==track) return;
    stopMusic();
    HRSRC res=FindResourceW(NULL,MAKEINTRESOURCEW(track),MAKEINTRESOURCEW(10));
    if (!res) return;
    HGLOBAL data=LoadResource(NULL,res);
    if (!data) return;
    const WAVEFORMATEX format={WAVE_FORMAT_PCM,2,44100,44100*4,4,16,0};
    HWAVEOUT output;
    if (waveOutOpen(&output,WAVE_MAPPER,&format,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR) return;
    device=output;
    buffer=(WAVEHDR){
        .lpData=LockResource(data), .dwBufferLength=SizeofResource(NULL,res),
        .dwFlags=WHDR_BEGINLOOP|WHDR_ENDLOOP, .dwLoops=INFINITE
    };
    // 静音跨场景保留，先暂停再排队，避免切歌时漏出一小段声音。
    if ((paused && waveOutPause(device)!=MMSYSERR_NOERROR) ||
        waveOutPrepareHeader(device,&buffer,sizeof buffer)!=MMSYSERR_NOERROR ||
        waveOutWrite(device,&buffer,sizeof buffer)!=MMSYSERR_NOERROR) {
        stopMusic();
        return;
    }
    current=track;
}
