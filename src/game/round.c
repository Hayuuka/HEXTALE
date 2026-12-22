#include "game.h"
#include <stdlib.h>
#include <string.h>

// 保留原稿出题、大小判断、机会循环、命中统计和基础评分。扩展层负责输入与展示。
//游戏1：电脑产生 0-9 的数，用户猜，大了/小了提示，直到猜对
static void game1(Round *r) {
    int answer = rand() % 10;
    int guess;

    r->secret[0]=(char)('0'+answer);
    strcpy(r->shown,"_");
    char input[64];
    while(1){
        Move move=r->read(r,input);
        if (move==LEAVE) return;
        if (move==HINT) continue;
        guess=input[0]-'0';

        if (guess == answer){
            digitFeedback(r,guess,'=');
            int base=100-(r->turns-1)*10;
            finish(r,true,base>10?base:10);
            return;
        } else if(guess > answer){
            digitFeedback(r,guess,'>');
        } else{
            digitFeedback(r,guess,'<');
        }
    }
}

//游戏2：电脑生成三位互不重叠的十六进制数，用户最多猜 8 次
static void game2(Round *r) {
    const char hex[] = "0123456789ABCDEF";
    char answer[4];
    char input[64];
    int i,j,attempt;

    //生成三位互不重复的十六进制数
    for(i = 0; i < 3; i++){
        int dup;
        do{
            answer[i] = hex[rand() % 16];
            dup = 0;
            for(j = 0; j < i; j++){
                if(answer[j] == answer[i]){
                    dup = 1;
                }
            }
        }while(dup);
    }
    answer[3] = '\0';

    strcpy(r->secret,answer);
    strcpy(r->shown,"___");
    for (attempt = 1; attempt <= 8;) {
        char marks[]="---";
        int samePos = 0, sameNum = 0;
        int aUsed[3] = {0}, gUsed[3] = {0};

        Move move=r->read(r,input);
        if (move==LEAVE) return;
        if (move==HINT) {
            ++attempt;
            continue;
        }

        //统计：位置正确的个数、数字正确但位置不对的个数
        for(i = 0; i < 3; i++){

            if (input[i] == answer[i]) {
                samePos++;
                marks[i]='=';
                aUsed[i] = 1;
                gUsed[i] = 1;
            }
        }
        for(i = 0; i < 3; i++){
            if (gUsed[i]) continue;
            for (j = 0; j < 3; j++){
                if (!aUsed[j] && input[i] == answer[j]) {
                    aUsed[j] = 1;
                    sameNum++;
                    marks[i]='+';
                    break;
                }
            }
        }

        remember(r,input,marks,samePos,sameNum);
        //三个位全部猜对即获胜，按使用次数评分
        if(samePos == 3){
            int score = 100 - (attempt - 1) * 10;
            finish(r,true,score);
            return;
        }

        attempt++;
    }

    finish(r,false,0);
}

void playRound(Round *r) {
    r->start=time(NULL);
    r->hintLimit=r->game==DIGIT ? 1 : (r->stage==1 ? 2 : 1);
    if (r->game==DIGIT) game1(r);
    else game2(r);
}
