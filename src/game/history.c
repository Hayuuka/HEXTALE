#include "game.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

bool validGuess(int game, char *s) {
    if (game == DIGIT) return strlen(s)==1 && s[0]>='0' && s[0]<='9';
    if (strlen(s)!=3) return false;
    for (int i=0; i<3; ++i) {
        s[i]=(char)toupper((unsigned char)s[i]);
        if (!strchr(DIGITS,s[i])) return false;
    }
    return true;
}

bool useHint(Round *r) {
    if (r->hints>=r->hintLimit) {
        strcpy(r->message,"提示已用完，继续猜吧。");
        return false;
    }
    int i=r->hints++;
    ++r->turns;
    r->shown[i]=r->secret[i];
    snprintf(r->message,sizeof r->message,"第 %d 位是 %c，已扣 1 次机会。请完整输入答案。",i+1,r->shown[i]);
    return true;
}

// 一位数不限次数，界面只保留最近八次，查重仍覆盖整局。
void remember(Round *r, const char *input, const char *marks, int right, int near) {
    bool repeat=false;
    if (r->game==DIGIT) {
        int n=input[0]-'0';
        repeat=r->seenDigit[n];
        r->seenDigit[n]=true;
    } else {
        for (int j=0;j<r->count;j++)
            if (!strcmp(r->guesses[j],input)) repeat=true;
        // 重复字符可能仅有一个副本命中。只有全部未命中才能整字排除。
        for (int j=0;j<3;j++) {
            bool found=false;
            for (int k=0;k<3;k++)
                if (input[k]==input[j] && marks[k]!='-') found=true;
            const char *alphabet=DIGITS;
            if (!found) r->excluded[strchr(alphabet,input[j])-alphabet]=true;
        }
    }
    r->repeats+=repeat;
    int i=r->count++%CAP;
    r->number[i]=++r->turns;
    r->duplicate[i]=repeat;
    r->positions[i]=right;
    r->misplaced[i]=near;
    strcpy(r->guesses[i],input);
    strcpy(r->marks[i],marks);
    snprintf(r->message,sizeof r->message,"%s命中 %d 位，错位 %d 位。",repeat?"重复猜测，仍扣一次。 ":"",right,near);
}

void digitFeedback(Round *r, int guess, char relation) {
    char input[]={(char)('0'+guess),0}, mark[]={relation,0};
    remember(r,input,mark,relation=='=',0);
    for (int n=0;n<10;n++)
        if ((relation=='>' && n>=guess) || (relation=='<' && n<=guess)) r->excluded[n]=true;
    snprintf(r->message,sizeof r->message,"%s%s",r->duplicate[(r->count-1)%CAP]?"重复了，计入次数。 ":"",
        relation=='>'?"大了！试试更小的数。":relation=='<'?"小了！试试更大的数。":"猜对了！");
}
