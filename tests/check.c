#include "ui/ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(test) do { if (!(test)) {fprintf(stderr,"failed at %d: %s\n",__LINE__,#test); exit(1);} } while (0)
static int winAt, hints;
static Move scripted(Round *r,char input[64]) {
    const char *s=r->secret;
    if (r->game==HEX) {
        CHECK(strlen(s)==3 && s[0]!=s[1] && s[0]!=s[2] && s[1]!=s[2]);
    }
    if (r->hints<hints) {
        CHECK(useHint(r));
        return HINT;
    }
    if (r->turns+1==winAt) strcpy(input,s);
    else if (r->game==DIGIT) strcpy(input,s[0]=='9'?"0":"9");
    else {
        input[0]=s[0]; input[1]=s[0]; input[2]=s[1]; input[3]=0;
    }
    return GUESS;
}

static Round simulate(int game,int goal,int tips) {
    Round r={.game=game,.stage=1,.read=scripted};
    winAt=goal;
    hints=tips;
    playRound(&r);
    CHECK(r.finished);
    return r;
}

static void rules(void) {
    char lower[]="af0", invalid[]="0G0";
    CHECK(validGuess(HEX,lower) && !strcmp(lower,"AF0"));
    CHECK(!validGuess(HEX,invalid) && !validGuess(HEX,"01") && !validGuess(DIGIT,"10"));
    CHECK(!validGuess(DIGIT," ") && validGuess(DIGIT,"0"));
    for (int n=0;n<100;n++) {
        Round r=simulate(HEX,8,0);
        CHECK(r.base==30 && r.won && r.turns==8 && r.count==8 && r.repeats==6);
        CHECK(!strcmp(r.marks[0],"=-+") && r.positions[0]==1 && r.misplaced[0]==1);
        CHECK(!strcmp(r.marks[7],"==="));
        const char *alphabet=DIGITS;
        CHECK(!r.excluded[strchr(alphabet,r.secret[0])-alphabet]);
    }
    Round a=simulate(HEX,1,0),b=simulate(HEX,9,0),c=simulate(HEX,3,2);
    CHECK(a.base==100 && a.ace && a.noHelp);
    CHECK(!b.won && b.turns==8 && b.points==0);
    CHECK(c.won && c.base==80 && c.count==1 && c.number[0]==3);
    CHECK(!useHint(&c) && c.turns==3);
    Round d=simulate(DIGIT,13,1);
    CHECK(d.won && d.turns==13 && d.count==12 && d.repeats==10);
    Round sample={.game=HEX};
    remember(&sample,"125","=+-",1,1);
    CHECK(sample.excluded[5] && !sample.excluded[2]);
    Player p={.points=88,.turns=3}, q={.points=88,.turns=5};
    CHECK(comparePlayers(&p,&q)>0 && comparePlayers(&q,&p)<0 && comparePlayers(&q,&q)==0);
}

static void files(void) {
    Board board;
    const char *path="check-game.tmp";
    remove(path);
    CHECK(readBoard(&board,path) && !board.count);
    FILE *f=fopen(path,"w");
    CHECK(f);
    fclose(f);
    CHECK(readBoard(&board,path) && !board.count);
    Player p={.name="玩家"};
    for (int i=1;i<=7;i++) {
        p.points=i;
        CHECK(saveScore(path,&p));
    }
    CHECK(readBoard(&board,path) && board.count==5);
    CHECK(board.row[0].points==7 && board.row[4].points==3 && !strcmp(board.row[3].name,p.name));
    CHECK(!saveScore("check-game.tmp/missing",&p));
    remove(path);
}

static void dumpFrame(const char *file) {
    FILE *f=fopen(file,"wb");
    CHECK(f);
    fprintf(f,"%d %d\n",W,H);
    for (int i=0;i<W*H;i++) fprintf(f,"%d %06x %06x\n",canvas[i].ch,canvas[i].fg,canvas[i].bg);
    fclose(f);
}

static void reactions(int save) {
    Player players[2]={{.name="Blue"},{.name="Mint"}};
    resizeCanvas(100,32);
    for (int game=DIGIT;game<=HEX;game++) {
        Round r={.game=game,.players=players,.stage=1,.coins=1,.hintLimit=1,.start=time(NULL)};
        strcpy(r.shown,game==DIGIT?"_":"___");
        strcpy(r.secret,game==DIGIT?"6":"1F2");
        battleFrame(&r,"",1,1.3,0);
        CHECK(canvas[0].bg==BG);
        if (game==DIGIT) digitFeedback(&r,3,'<');
        else remember(&r,"125","=+-",1,1);
        battleFrame(&r,"",1,1.3,0);
        Color peak=canvas[0].bg;
        CHECK((peak>>16)>140 && canvas[W*H-1].bg==peak);
        if (save && game==HEX) dumpFrame("flash.frame");
        battleFrame(&r,"",1,1.3,.09);
        CHECK(canvas[0].bg>BG && canvas[0].bg<peak);
        battleFrame(&r,"",1,1.3,.3);
        CHECK(canvas[0].bg==BG);
        // 100 × 32 的战斗画面中，笑眼顶点在第 11 行的第 23、30 列（从零计）。
        for (int x=23;x<=30;x+=7) {
            Cell *eye=&canvas[11*W+x];
            CHECK(eye->fg==0x14101b && eye->bg==0xffe6dc);
            CHECK(eye[-1].bg==0x14101b && eye[1].bg==0x14101b);
        }
        if (save && game==HEX) dumpFrame("smile.frame");
        r.versus=true;
        battleFrame(&r,"",1,1.3,0);
        CHECK(canvas[0].bg==BG);
        r.versus=false;
        CHECK(useHint(&r));
        battleFrame(&r,"",1,1.3,0);
        CHECK(canvas[0].bg==BG);
    }
    Round loss=simulate(HEX,9,0);
    loss.players=players;
    battleFrame(&loss,"",1,1.3,0);
    CHECK(canvas[0].bg!=BG);
    loss.versus=true;
    battleFrame(&loss,"",1,1.3,0);
    CHECK(canvas[0].bg==BG);
    Round win=simulate(HEX,1,0);
    win.players=players;
    battleFrame(&win,"",1,1.3,0);
    CHECK(canvas[0].bg==BG);
    CHECK(canvas[11*W+23].fg==blend(0x282b57,0xff7992,.44));
    if (save) dumpFrame("hurt.frame");
}

static void graphics(int save) {
    reactions(save);
    CHECK(columns("A海B")==4);
    resizeCanvas(11,4);
    for (int pose=NORMAL;pose<=HAPPY;pose++) {
        beginFrame(BG);
        goblin(5,0,LIME,pose);
        CHECK(canvas[3].ch=='/' && canvas[5].ch==',' && canvas[7].ch=='\\');
        CHECK(canvas[W+2].ch=='\\' && canvas[W+8].ch=='/');
        CHECK(canvas[2*W+3].ch=='|' && canvas[2*W+7].ch=='|');
        CHECK(canvas[3*W+4].ch=='/' && canvas[3*W+6].ch=='\\');
    }
    // 再大的终端也保留原始 26 × 34 立绘。
    resizeCanvas(48,30);
    beginFrame(BG);
    whale(24,26,17,0,NORMAL);
    Cell portrait[48*30];
    memcpy(portrait,canvas,sizeof portrait);
    beginFrame(BG);
    whale(24,26,27,0,NORMAL);
    for (int i=0;i<W*H;i++) {
        CHECK(canvas[i].ch==portrait[i].ch);
        CHECK(canvas[i].fg==portrait[i].fg && canvas[i].bg==portrait[i].bg);
    }
    int sizes[][2]={{78,24},{100,32},{120,40},{174,50}};
    for (int n=0;n<4;n++) {
        resizeCanvas(sizes[n][0],sizes[n][1]);
        if (imageData(LOGO_IMAGE)) {
            openingFrame(4.0);
            int pixels=0;
            for (int i=0;i<W*H;i++) if (canvas[i].ch==0x2580 && canvas[i].fg) pixels++;
            CHECK(pixels>250);
            if (save && n==1) dumpFrame("opening.frame");
            if (save && n==0) dumpFrame("compact.frame");
            openingFrame(8.8);
            CHECK(canvas[(H/2-2)*W+W/2-20].fg!=0);
            CHECK(canvas[(H/2+2)*W+W/2-7].fg!=0);
            if (save && n==1) dumpFrame("mark.frame");
            openingFrame(OPENING_SECONDS);
            for (int i=0;i<W*H;i++) CHECK(!canvas[i].bg && (canvas[i].ch==' ' || !canvas[i].fg));
        }
        introFrame(4.8);
        for (int i=0;i<W*H;i++) CHECK(!canvas[i].bg && !canvas[i].fg);
        introFrame(2.23);
        if (save && n==1) dumpFrame("intro.frame");
        size_t bytes;
        encode(&bytes);
        CHECK(bytes>0 && bytes<(size_t)W*H*56);
        homeFrame(2,1.4);
        CHECK(hit(W/2-16,(H-24)/2+13)==2 && hit(W/2+16,(H-24)/2+13)==-1);
        if (save && n==1) dumpFrame("home.frame");
        Player players[2]={{.name="Blue",.points=112},{.name="Mint"}};
        Round r={.game=HEX,.players=players,.stage=2,.coins=1,.hintLimit=1,.shown="___",.start=time(NULL)-18};
        remember(&r,"125","=+-",1,1);
        remember(&r,"1A8","=--",1,0);
        remember(&r,"12F","=++",1,2);
        battleFrame(&r,"1F",1,1.3,1.0);
        CHECK(hit((W-(W>=96?94:76))/2+2,(H>40?(H-40)/2+40:H)-2)==1);
        if (save && n<=2) dumpFrame(n==0?"small.frame":n==1?"battle.frame":"large.frame");
        r.versus=true;
        battleFrame(&r,"1F",1,1.3,1.0);
        if (save && n==1) dumpFrame("versus.frame");
    }
    resizeCanvas(0,0);
}
int main(int argc,char **argv) {
    rules();
    files();
    graphics(argc==2 && !strcmp(argv[1],"--frames"));
    puts("PASS  rules / history / score / storage / intro / hit regions");
    return 0;
}
