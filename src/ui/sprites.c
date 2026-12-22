#include "ui.h"
#include <math.h>
#include "whale.inc"

enum { WHALE_W=26, WHALE_H=34 };

static Color pixel(int x,int y,int w,int h,int pose,double t,Color bg) {
    if (y<0 || y>=h) return bg;
    // 小窗口从同一张立绘按像素中心采样，保持头身比例。
    x=(int)floor((x+.5)*WHALE_W/w);
    y=(2*y+1)*WHALE_H/(2*h);
    // 发梢和鲸尾在人物两侧错拍摆动。
    if (y>WHALE_H*3/5 && y<WHALE_H*4/5 && (x<WHALE_W/4 || x>WHALE_W*3/4))
        x+=(int)round(sin(5*t+y*0.15)*WHALE_W/38.);
    if (x<0 || x>=WHALE_W) return bg;
    char c=whale34[y][x];
    if (c=='.') return bg;
    Color ink=palette[c-'A'];
    double eye=fabs((x+.5)/WHALE_W-(x<WHALE_W/2?.35:.61));
    double v=(y+.5)/WHALE_H;
    if (eye<.062 && v>.421 && v<.503 && (fmod(t,3.8)>3.64 || pose==HAPPY)) {
        double line=pose==HAPPY?.449+eye*.54:.467;
        ink=fabs(v-line)<.5/WHALE_H ? 0x14101b : 0xffe6dc;
    }
    if (pose==HURT) ink=blend(ink,0xff7992,.44);
    return ink;
}

void whale(int cx,int bottom,int height,double t,int pose) {
    if (height<=0) return;
    int h=height*2<WHALE_H ? height*2 : WHALE_H;
    int w=(WHALE_W*h+WHALE_H/2)/WHALE_H;
    int hop=(int)round((pose==DANCE?2:0.65)*fabs(sin(t*(pose==DANCE?6.28:2.1))));
    if (h==2*height && pose!=DANCE) hop=0;
    if (pose==DANCE) cx+=(int)round(2*sin(t*6.28));
    if (pose==HURT) cx+=(int)round(sin(t*60));
    for (int row=0;row<=h/2;row++) {
        int y=bottom-h/2+row;
        if (y<0 || y>=H) continue;
        for (int i=-1;i<=w;i++) {
            int x=cx-w/2+i;
            if (x<0 || x>=W) continue;
            Color bg=canvas[y*W+x].bg;
            int v=row*2-2+hop;
            Color upper=pixel(i,v,w,h,pose,t,bg);
            Color lower=pixel(i,v+1,w,h,pose,t,bg);
            if (upper!=bg || lower!=bg) put(x,y,0x2580,upper,lower);
        }
    }
}

void goblin(int cx,int y,Color color,int pose) {
    // 原图的两只手和脸同一行，耳朵与躯干共用五列。
    center(cx,y,color,"/\\,/\\");
    const char *face=pose==HURT?"(x.x)":pose==HAPPY?"(^o^)":"(o.o)";
    center(cx,y+1,color,"\\%s/",face);
    center(cx,y+2,color,"|___|");
    center(cx,y+3,color,"/ \\");
}
