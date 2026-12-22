#include "ui.h"
#include <math.h>
#include "whale.inc"

typedef struct { int w,h; const char *const *rows; } Sprite;
static const Sprite sizes[]={
    {16,20,whale20},{26,34,whale34},{40,52,whale52},{54,72,whale72}
};

static Color pixel(const Sprite *s,int x,int y,int pose,double t,Color bg) {
    if (y<0 || y>=s->h) return bg;
    // 发梢和鲸尾在人物两侧错拍摆动。
    if (y>s->h*3/5 && y<s->h*4/5 && (x<s->w/4 || x>s->w*3/4))
        x+=(int)round(sin(5*t+y*0.15)*s->w/38.);
    if (x<0 || x>=s->w) return bg;
    char c=s->rows[y][x];
    if (c=='.') return bg;
    Color ink=palette[c-'A'];
    double eye=fabs((x+.5)/s->w-.35);
    if (x>=s->w/2) eye=fabs((x+.5)/s->w-.61);
    double v=(y+.5)/s->h;
    if (eye<.062 && v>.421 && v<.503 && (fmod(t,3.8)>3.64 || pose==HAPPY)) {
        double line=pose==HAPPY?.449+eye*.54:.467;
        ink=fabs(v-line)<.5/s->h ? 0x14101b : 0xffe6dc;
    }
    if (pose==HURT) ink=blend(ink,0xff7992,.44);
    return ink;
}

void whale(int cx,int bottom,int height,double t,int pose) {
    const Sprite *s=&sizes[0];
    for (int i=1;i<4;i++) if (sizes[i].h<=height*2) s=&sizes[i];
    int hop=(int)round((pose==DANCE?2:0.65)*fabs(sin(t*(pose==DANCE?6.28:2.1))));
    if (s->h==2*height && pose!=DANCE) hop=0;
    if (pose==DANCE) cx+=(int)round(2*sin(t*6.28));
    if (pose==HURT) cx+=(int)round(sin(t*60));
    for (int row=0;row<=s->h/2;row++) {
        int y=bottom-s->h/2+row;
        if (y<0 || y>=H) continue;
        for (int i=-1;i<=s->w;i++) {
            int x=cx-s->w/2+i;
            if (x<0 || x>=W) continue;
            Color bg=canvas[y*W+x].bg;
            int v=row*2-2+hop;
            Color upper=pixel(s,i,v,pose,t,bg);
            Color lower=pixel(s,i,v+1,pose,t,bg);
            if (upper!=bg || lower!=bg) put(x,y,0x2580,upper,lower);
        }
    }
}

void goblin(int cx,int y,Color color,int pose) {
    // 五列躯干，耳朵、眼睛和腿均以中间一列为对称轴。
    center(cx,y,color,"/\\ /\\");
    center(cx,y+1,color,"%s",pose==HURT?"(x.x)":pose==HAPPY?"(^o^)":"(o.o)");
    center(cx,y+2,color,"%s",pose==HAPPY?"\\|___|/":"|___|");
    center(cx,y+3,color,"/ \\");
}
