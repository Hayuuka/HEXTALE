#include "ui/ui.h"
#include <stdio.h>

static bool versusMode(int game,Player *players) {
    for (int i=0;i<2;i++) {
        char title[100];
        snprintf(title,sizeof title,"PLAYER %d    /    %s",i+1,players[i].name);
        if (!dialog(title,"交给当前玩家，确认后开始计时。","准备好了","返回")) return false;
        Round r={.game=game,.versus=true,.active=i,.stage=1,.players=players,.read=readMove};
        playRound(&r);
        if (!r.finished || !endRound(&r)) return false;
        accumulate(&players[i],&r);
    }
    return true;
}

static bool campaign(int game,Player *player) {
    int coin=1;
    for (int stage=1;stage<=3;) {
        Round r={.game=game,.stage=stage,.coins=coin,.players=player,.read=readMove};
        playRound(&r);
        if (!r.finished) return false;
        accumulate(player,&r);
        if (!endRound(&r)) break;
        if (r.won) ++stage;
        else if (coin && dialog("深海救援","使用复活币，重新挑战本关？","复活","结算")) --coin;
        else break;
    }
    return true;
}

void runGame(int game,bool versus) {
    Player players[2]={0};
    for (int i=0;i<1+versus;i++) if (!nickname(&players[i],i+1)) return;
    bool complete=versus?versusMode(game,players):campaign(game,players);
    if (!complete || quitting()) return;
    bool failed=false;
    for (int i=0;i<1+versus;i++)
        if (!saveScore(SCORE_PATH(game),&players[i])) failed=true;
    results(players,versus,failed);
}
