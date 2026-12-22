#include "ui/ui.h"
#include <stdlib.h>
#include <stdio.h>

int main(void) {
    if (!openScreen()) {
        fputs("Please run HEXTALE inside Windows Terminal.\n",stderr);
        return 1;
    }
    srand((unsigned)time(NULL));
    intro();
    while (!quitting()) {
        playMusic(MUSIC_MENU);
        int action=home();
        if (!action) break;
        if (action==3) rankings();
        else if (action==4) manual(false);
        else {
            int mode=modeMenu(action);
            if (mode) {
                playMusic(mode==2 ? MUSIC_VERSUS : MUSIC_CAMPAIGN);
                runGame(action,mode==2);
            }
        }
    }
    stopMusic();
    stopAudio();
    closeScreen();
    resizeCanvas(0,0);
    return 0;
}
