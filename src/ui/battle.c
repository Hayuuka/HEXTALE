#include "ui.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <ctype.h>

static void history(const Round *r,int x,int y) {
    label(x,y,GREY,"回合   猜测    标记     反馈");
    int first=r->count>CAP?r->count-CAP:0;
    for (int j=first;j<r->count;j++) {
        int i=j%CAP, row=y+1+j-first;
        label(x,row,GREY,"%02d",r->number[i]);
        label(x+7,row,WHITE,"%s",r->guesses[i]);
        for (int k=0;r->marks[i][k];k++) {
            char m=r->marks[i][k];
            label(x+15+2*k,row,m=='='?LIME:m=='+'?GOLD:ICE,"%c",m);
        }
        if (r->game==HEX)
            label(x+24,row,WHITE,"%d 对 %d 移",r->positions[i],r->misplaced[i]);
        else label(x+24,row,WHITE,"%s",r->marks[i][0]=='='?"正确":r->marks[i][0]=='>'?"大了":"小了");
        if (r->duplicate[i]) label(x+34,row,RED,"重复");
    }
    if (!r->count) label(x,y+4,RULE,"  *  等待首次猜测");
    char out[17]={0};
    int pos=0;
    for (int i=0;i<16;i++) if (r->excluded[i]) out[pos++]=DIGITS[i];
    label(x,y+10,ICE,"排除 %-16s   提示位 %s",pos?out:"-",r->shown);
}

static void scene(const Round *r,int cx,int top,int height,double t,int pose) {
    if (!r->versus) {
        int available=height-1;
        int padding=available>17 ? (available-17)/2 : 0;
        whale(cx,top+height-2-padding,available,t,pose);
        center(cx,top+height-1,ICE,"鲸鱼娘   /   %s",r->stage==1?"浅海":r->stage==2?"暮海":"海沟");
        return;
    }
    int y=top+height/2-3;
    for (int i=0;i<2;i++) {
        int x=cx+(i?8:-8);
        bool active=r->active==i;
        Color c=scale(i?ICE:LIME,active?1:.56);
        int hop=active && sin(4*t)>.6;
        center(x,y-2,c,"P%d",i+1);
        goblin(x,y-hop,c,active?pose:NORMAL);
        center(x,y+5,c,"%s",r->players[i].name);
        if (active) center(x,y+6,GOLD,"行动中");
        if (height>=15 && r->game==HEX) {
            char hp[]="........";
            for (int j=0;j<CAP-(active?r->turns:0);j++) hp[j]='#';
            if (active || i>r->active) center(x,y+8,c,"[%s]",hp);
            else center(x,y+8,GREY,"已完成");
        }
    }
    center(cx,y+2,GREY,"VS");
}

static void drawBattle(const Round *r,const char *input,int selection,double t,int pose) {
    beginFrame(BG);
    int w=W>=96?94:76;
    int x=(W-w)/2, h=H>40?40:H, y=(H-h)/2;
    int split=x+w-43,b=y+h;
    label(x+1,y,ICE,"%s  /  %s",r->game==DIGIT?"01  猜数字":"02  十六进制",r->versus?"本地对战":"闯关模式");
    if (r->versus) label(x+w-25,y,GOLD,"PLAYER %d    /    1 局",r->active+1);
    else label(x+w-31,y,GOLD,"STAGE 0%d/03   复活币 %d   %03d",r->stage,r->coins,r->players[0].points);
    box(x,y+2,w,h-10,WHITE);
    for (int row=y+3;row<b-9;row++) put(split,row,0x2502,RULE,BG);
    scene(r,(x+split)/2,y+3,h-12,t,pose);
    history(r,split+2,y+3+(h-24)/2);
    int left=CAP-r->turns;
    char bar[]="........";
    if (r->game==HEX) {
        for (int i=0;i<left;i++) bar[i]='#';
        label(x+1,b-8,left>2?LIME:RED,"HP [%s] %d/8",bar,left);
    } else label(x+1,b-8,LIME,"已用 %d 次   不限次数",r->turns);
    label(x+27,b-8,WHITE,"HINT %d/%d",r->hintLimit-r->hints,r->hintLimit);
    label(x+43,b-8,GREY,"重复 %d",r->repeats);
    int sec=r->finished?r->seconds:(int)difftime(time(NULL),r->start)-r->paused;
    label(x+w-14,b-8,ICE,"%02d:%02d",sec/60,sec%60);
    if (r->finished) {
        label(x+1,b-6,r->won?LIME:RED,"%s    答案 %s    基础 %d 分    综合 %d 分",
              r->won?"猜对了！":"机会已用完",r->secret,r->base,r->points);
        if (*r->message) label(x+1,b-4,GREY,"%s",r->message);
        button(1,W/2-11,b-2,22,"继续   ENTER",true);
        return;
    }
    label(x+1,b-6,WHITE,"* %s",*r->message?r->message:r->game==DIGIT?"猜猜藏起来的数字，范围是 0 到 9。":"输入三位密码。= 同位，+ 错位，- 未匹配。");
    label(x+1,b-4,RED,"♥");
    label(x+4,b-4,YELLOW,"%s  >  %s%s",r->players[r->active].name,input,sin(6*t)>0?"_":" ");
    button(90,x+w-17,b-4,15,muted()?"F2 声音 关":"F2 声音 开",false);
    const char *names[]={"猜测","提示","图鉴","帮助","返回"};
    for (int i=0;i<5;i++) button(i+1,x+1+i*(w/5),b-2,w/5-2,names[i],selection==i+1);
}

static bool lastWasGuess(const Round *r) {
    return r->count && r->number[(r->count-1)%CAP]==r->turns;
}

// elapsed 从本次操作完成时开始，包含最后一次猜测直接进入结算的情况。
void battleFrame(const Round *r,const char *input,int selection,double t,double elapsed) {
    bool guessed=lastWasGuess(r);
    int pose=NORMAL;
    if (r->versus) {
        if (r->finished) pose=r->won?HAPPY:HURT;
        else if (guessed && elapsed<.32) pose=HURT;
    } else if (guessed && (r->finished || elapsed<.8)) {
        pose=r->won?HURT:HAPPY;
    }
    // 命中后短暂抖动，停在受伤的结算画面。
    if (!r->versus && pose==HURT) t=elapsed<.35?elapsed:0;
    drawBattle(r,input,selection,t,pose);

    // 仅闯关猜错时给整帧染红一次。背景比文字更红，保留输入和反馈的可读性。
    const double duration=.18;
    if (!r->versus && guessed && !r->won && elapsed<duration) {
        double fade=1-elapsed/duration;
        for (int i=0;i<W*H;i++) {
            // ▀ 的前景和背景分别表示上下两个像素，染色强度必须一致。
            double strength=canvas[i].ch==0x2580 ? .62 : .30;
            canvas[i].bg=blend(canvas[i].bg,0xff1025,.62*fade);
            canvas[i].fg=blend(canvas[i].fg,0xff1025,strength*fade);
        }
    }
}

static bool command(Round *r,int id) {
    time_t start=time(NULL);
    bool leave=false;
    if (id==3 || id==4) manual(id==3);
    if (id==5) leave=dialog("离开本局？","未结束的挑战不会写入排行榜。","离开","继续猜");
    if (id==6) dialog("W H A L E","海面报告   <°)))><    发现一只在写 C 的鲸鱼！","回到海底",NULL);
    r->paused+=(int)difftime(time(NULL),start);
    return leave;
}

Move readMove(Round *r,char input[64]) {
    int selected=1, len=0;
    input[0]=0;
    if (lastWasGuess(r)) sound(WRONG);
    double start=now();
    while (!quitting()) {
        double t=now();
        if (ready()) {
            battleFrame(r,input,selected,t,t-start);
            present();
        }
        Event e=pollEvent(t-start<.2?25:55);
        int id=-1;
        if (e.key==HOVER || e.key==CLICK) {
            int target=hit(e.x,e.y);
            if (target==90 && e.key==CLICK) { mute(); continue; }
            if (target>0 && target<=5) selected=target;
            if (e.key==CLICK) id=target;
        } else if (e.key==ESC) id=5;
        else if (e.key==LEFT || e.key==UP) selected=(selected+3)%5+1;
        else if (e.key==RIGHT || e.key==DOWN || e.key==9) selected=selected%5+1;
        else if (e.key==ENTER) id=len?1:selected;
        else if (e.key==BACKSPACE && len) input[--len]=0;
        else if (e.key==SOUND_KEY) mute();
        else if (e.ch>=32) {
            selected=1;
            if (len<32) {
                input[len++]=e.ch<127?(char)toupper(e.ch):'?';
                input[len]=0;
            }
        }
        if (id==1) {
            if (!strcmp(input,"HINT")) id=2;
            else if (!strcmp(input,"TABLE")) id=3;
            else if (!strcmp(input,"HELP")) id=4;
            else if (!strcmp(input,"WHALE")) id=6;
            else if (validGuess(r->game,input)) return GUESS;
            else {
                strcpy(r->message,r->game==DIGIT?"请输入单个 0-9 数字。不消耗机会。":"请输入三个 0-9 或 A-F 字符。不消耗机会。");
                sound(WRONG);
            }
            len=0;
            input[0]=0;
        }
        if (id==2) {
            if (useHint(r)) {sound(TIP); return HINT;}
            sound(WRONG);
        }
        if (id>=3 && command(r,id)) return LEAVE;
        if (id>0) selected=1;
    }
    return LEAVE;
}

bool endRound(const Round *r) {
    sound(r->won?CLEAR:FAIL);
    double start=now();
    while (!quitting()) {
        double t=now();
        if (ready()) {
            battleFrame(r,"",1,t,t-start);
            present();
        }
        Event e=pollEvent(t-start<.4?25:80);
        if (e.key==ENTER || e.key==' ' || (e.key==CLICK && hit(e.x,e.y)==1)) return true;
        if (e.key==ESC) return false;
    }
    return false;
}
