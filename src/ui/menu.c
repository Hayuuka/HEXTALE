#include "ui.h"
#include <windows.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

enum { EFFECTS_BUTTON=90, MUSIC_BUTTON=91 };

void audioButtons(int right,int y) {
    button(EFFECTS_BUTTON,right-12,y,12,muted()?"F2 音效 关":"F2 音效 开",false);
    if (musicAvailable())
        button(MUSIC_BUTTON,right-25,y,12,musicMuted()?"F3 音乐 关":"F3 音乐 开",false);
}

bool handleAudio(Event e) {
    int id=e.key==CLICK ? hit(e.x,e.y) : -1;
    if (e.key==SOUND_KEY || id==EFFECTS_BUTTON) mute();
    else if (e.key==MUSIC_KEY || id==MUSIC_BUTTON) toggleMusic();
    else return false;
    return true;
}

void backdrop(double t) {
    beginFrame(BG);
    for (int i=0;i<W*H/38;i++) {
        int x=(i*431+i*i%91)%W,y=(i*137+i*i%103)%H;
        if (abs(x-W/2)<38 && abs(y-H/2)<11) continue;
        put(x,y,i%7?'.':'+',blend(NAVY,RULE,.5+.48*sin(t*1.5+i)),BG);
    }
    label(2,0,GREY,"HEXTALE  /  " VERSION);
    audioButtons(W-2,0);
}

static int navigate(Event e,int *choice,int n) {
    if (e.key==ESC || e.key==QUIT) return 0;
    if (handleAudio(e)) return -1;
    int old=*choice;
    if (e.key==CLICK || e.key==HOVER) {
        int id=hit(e.x,e.y);
        if (id>=1 && id<=n) {
            *choice=id;
            if (e.key==CLICK) return id;
        }
    }
    if (e.key=='m' || e.key=='M') mute();
    if (e.key==UP || e.key==LEFT) *choice=(*choice+n-2)%n+1;
    if (e.key==DOWN || e.key==RIGHT || e.key==9) *choice=*choice%n+1;
    if (e.key==ENTER || e.key==' ') return *choice;
    if (e.key>='1' && e.key<'1'+n) return e.key-'0';
    if (old!=*choice) sound(TAP);
    return -1;
}

void homeFrame(int selected,double t) {
    backdrop(t);
    int cx=W/2,y=(H-24)/2;
    logo(cx,y+2,1,4);
    center(cx,y+8,ICE,"D E E P   S E A     /     深 海 破 译");
    const char *names[]={"1   0-9 猜数字","2   三位十六进制密码破译","R   排行榜","H   游戏帮助","0   退出游戏"};
    for (int i=0;i<5;i++) {
        int row=y+11+2*i;
        button(i+1,cx-16,row,32,names[i],selected==i+1);
        if (selected==i+1) label(cx-19,row,RED,"♥");
    }
    if (W>=90) {
        int top=y+8;
        int rows=H-2-top;
        if (W<96 && rows>15) rows=15;
        if (rows>17) rows=17;
        whale((cx-20)/2,top+rows-1,rows,t,NORMAL);
        goblin(cx+30,y+14+(int)(sin(t*3)>.75),LIME,NORMAL);
    }
    center(cx,H-1,GREY,"↑ ↓ 选择    ENTER 确认    鼠标点击    ESC 返回");
}

static int choose(int game) {
    int selected=1;
    double warning=0;
    while (!quitting()) {
        if (ready()) {
            if (!game) homeFrame(selected,now());
            else {
                backdrop(now());
                int x=W/2,y=H/2;
                box(x-30,y-8,60,16,WHITE);
                center(x,y-6,ICE,"%s",game==DIGIT?"01   /   0-9 猜数字":"02   /   三位十六进制密码破译");
                center(x,y-4,WHITE,"选择游戏模式");
                button(1,x-16,y-1,32,"1   闯关模式",selected==1);
                button(2,x-16,y+2,32,"2   本地双人",selected==2);
                button(3,x-16,y+5,32,"0   返回",selected==3);
                center(x,H-1,GREY,"三关累计得分    /    双人轮流挑战");
            }
            if (warning>now()) center(W/2,H-3,RED,"请选择屏幕上的选项");
            present();
        }
        Event e=pollEvent(55);
        if (e.key=='0') return 0;
        if (!game && (e.key=='r'||e.key=='R')) return 3;
        if (!game && (e.key=='h'||e.key=='H')) return 4;
        int n=game?3:5;
        int id=(e.key>='3' && e.key<='9') ? -1 : navigate(e,&selected,n);
        if (id>=0) {sound(ACCEPT); return id==n?0:id;}
        if (e.ch>=33 && e.key!='m' && e.key!='M') warning=now()+1.3;
    }
    return 0;
}
int home(void) {return choose(0);}
int modeMenu(int game) {return choose(game);}

int dialog(const char *title,const char *detail,const char *yes,const char *no) {
    int choice=1;
    while (!quitting()) {
        if (ready()) {
            backdrop(now());
            int x=W/2,y=H/2;
            box(x-36,y-6,72,13,WHITE);
            center(x,y-4,ICE,"%s",title);
            center(x,y-1,WHITE,"%s",detail);
            button(1,x-(no?24:11),y+3,22,yes,choice==1);
            if (no) button(2,x+2,y+3,22,no,choice==2);
            present();
        }
        int id=navigate(pollEvent(80),&choice,no?2:1);
        if (id>=0) return id==1;
    }
    return 0;
}

bool nickname(Player *player,int index) {
    WCHAR name[16]={0};
    int len=0;
    while (!quitting()) {
        char utf8[NAME_SIZE];
        WideCharToMultiByte(CP_UTF8,0,name,-1,utf8,sizeof utf8,NULL,NULL);
        if (ready()) {
            backdrop(now());
            int x=W/2,y=H/2;
            box(x-29,y-7,58,15,WHITE);
            center(x,y-5,ICE,"PLAYER %d   /   输入昵称",index);
            center(x,y-2,GREY,"最多 12 列，直接确认可使用默认昵称");
            center(x,y+1,YELLOW,"%s_",utf8);
            button(1,x-20,y+4,18,"确认",true);
            button(2,x+2,y+4,18,"返回",false);
            present();
        }
        Event e=pollEvent(100);
        if (handleAudio(e)) continue;
        int id=e.key==CLICK?hit(e.x,e.y):-1;
        if (e.key==ESC || id==2) break;
        if (e.key==ENTER || id==1) {
            if (*utf8) strcpy(player->name,utf8);
            else snprintf(player->name,NAME_SIZE,"P%d",index);
            return true;
        }
        if (e.key==BACKSPACE && len) name[--len]=0;
        else if ((e.ch>=33 && e.ch<=126) || (e.ch>=0x4e00 && e.ch<=0x9fff)) {
            if (columns(utf8)+(e.ch>127?2:1)<=12) name[len++]=e.ch;
        }
    }
    return false;
}

void manual(bool table) {
    static const char *help[]={
        "01   输入一个 0-9 数字，按大了或小了继续猜，不限次数。",
        "02   密码是三个互不重复的十六进制字符，包括前导 0。",
        "     有 8 次机会。= 位置正确，+ 位置错误，- 未匹配。",
        "     输入可有重复字符。先匹配同位，再逐一匹配错位。",
        "HINT    揭示一位，花费一次机会。仍需输入完整答案。",
        "HELP    打开帮助。TABLE 查看进制表。两者都会暂停计时。",
        "WHALE   查看彩蛋。ESC 返回。F2 切换音效，F3 切换音乐。",
        "重复猜测计入次数。格式错误不扣机会，也不写入历史。",
        "闯关共三关，失败可用一枚复活币重试。双人各玩一局。",
        "总分高者获胜，同分时次数少者胜，两项都相同则平局。",
        "综合分 = 基础分 + 余次×2 + 速度分 - 提示×8 - 重复×5",
        "速度分从 30 逐秒扣至 0。游戏一没有余次加分。"
    };
    int choice=1;
    while (!quitting()) {
        if (ready()) {
            backdrop(now());
            int x=W/2,y=H/2-10;
            box(x-37,y,74,21,WHITE);
            center(x,y+1,ICE,"%s",table?"HEX    DEC    BINARY":"航行手册   /   HELP");
            if (table) for (int i=0;i<16;i++)
                center(x,y+i+2,i%2?WHITE:GREY,"%X      %2d      %d%d%d%d",i,i,i>>3,(i>>2)&1,(i>>1)&1,i&1);
            else for (int i=0;i<12;i++)
                label(x-33,y+4+i,i==4||i==5||i==6?GOLD:WHITE,"%s",help[i]);
            button(1,x-19,y+19,18,"返回",choice==1);
            button(2,x+1,y+19,18,table?"HELP":"TABLE",choice==2);
            present();
        }
        int id=navigate(pollEvent(100),&choice,2);
        if (id==0 || id==1) break;
        if (id==2) {table=!table; choice=1;}
    }
}

void rankings(void) {
    Board board[2];
    bool ok[2]={readBoard(&board[0],SCORE_PATH(DIGIT)),readBoard(&board[1],SCORE_PATH(HEX))};
    int choice=1;
    while (!quitting()) {
        if (ready()) {
            backdrop(now());
            int x=W/2-31;
            for (int g=0;g<2;g++) {
                int y=H/2-10+g*10;
                box(x,y,62,9,RULE);
                label(x+3,y,ICE," %s   /   TOP 5 ",g?"十六进制":"猜数字");
                label(x+4,y+1,GREY,"名次   昵称             分数     次数     秒数    通关");
                if (!board[g].count) center(W/2,y+4,GREY,"%s",ok[g]?"暂无记录":"读取文件失败");
                for (int j=0;j<board[g].count;j++) {
                    Player p=board[g].row[j];
                    label(x+5,y+2+j,WHITE,"%d     %s",j+1,p.name);
                    label(x+26,y+2+j,j?WHITE:GOLD,"%4d     %4d     %4d      %d",p.points,p.turns,p.seconds,p.stages);
                }
            }
            button(1,W/2-10,H/2+10,20,"返回",true);
            present();
        }
        if (navigate(pollEvent(100),&choice,1)>=0) break;
    }
}

void results(const Player *p,bool versus,bool failedSave) {
    int choice=1;
    while (!quitting()) {
        if (ready()) {
            backdrop(now());
            int x=W/2,y=H/2-9;
            int win=versus?comparePlayers(p,p+1):0;
            if (versus) {
                if (win) center(x,y,GOLD,"PLAYER %d 获胜    /    %s",win>0?1:2,p[win>0?0:1].name);
                else center(x,y,GOLD,"双方平局");
            } else center(x,y,GOLD,"闯关结算    /    通过 %d 关",p->stages);
            for (int i=0;i<1+versus;i++) {
                int c=versus?x-18+36*i:x;
                const Player *v=&p[i];
                box(c-17,y+2,34,14,WHITE);
                center(c,y+3,ICE,"%s   /   %s",v->name,rankName(v));
                center(c,y+5,YELLOW,"%d 分",v->points);
                center(c,y+7,WHITE,"%d 次     %d 秒",v->turns,v->seconds);
                center(c,y+8,GREY,"提示 %d    重复 %d",v->hints,v->repeats);
                center(c,y+10,v->ace?GOLD:RULE,"[ %c ] 一发命中",v->ace?'*':' ');
                center(c,y+11,v->fast?GOLD:RULE,"[ %c ] 十秒破译",v->fast?'*':' ');
                center(c,y+12,v->noHelp?GOLD:RULE,"[ %c ] 无提示通关",v->noHelp?'*':' ');
            }
            if (failedSave) center(x,y+16,RED,"排行榜写入失败，请检查目录权限。");
            button(1,x-11,y+18,22,"返回主菜单",true);
            present();
        }
        if (navigate(pollEvent(90),&choice,1)>=0) break;
    }
}
