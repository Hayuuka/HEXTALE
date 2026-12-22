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
        int action=home();
        if (!action) break;
        if (action==3) rankings();
        else if (action==4) manual(false);
        else {
            int mode=modeMenu(action);
            if (mode) runGame(action,mode==2);
        }
    }
    stopAudio();
    closeScreen();
    resizeCanvas(0,0);
    return 0;
}
