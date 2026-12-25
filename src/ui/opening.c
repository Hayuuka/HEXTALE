#include "ui.h"
#include <math.h>

static double ramp(double t) {
    if (t<=0) return 0;
    if (t>=1) return 1;
    return t*t*(3-2*t);
}

// 每个字符的上下半块各显示一个像素，缩小时取覆盖范围内的平均色。
static Color sample(const unsigned char *rgb,int x,int y,int w,int h) {
    int left=x*192/w,right=(x+1)*192/w;
    int top=y*192/h,bottom=(y+1)*192/h;
    unsigned r=0,g=0,b=0;
    for (int j=top;j<bottom;j++) for (int i=left;i<right;i++) {
        const unsigned char *p=rgb+3*(j*192+i);
        r+=p[0]; g+=p[1]; b+=p[2];
    }
    unsigned n=(right-left)*(bottom-top);
    return ((r/n)<<16)|((g/n)<<8)|(b/n);
}

void photo(int id,int left,int top,int width,int rows,double light,double flash) {
    const unsigned char *rgb=imageData(id);
    if (!rgb || width<=0 || rows<=0 || width>192 || rows>96) return;
    for (int y=0;y<rows;y++) for (int x=0;x<width;x++) {
        Color pair[2];
        for (int i=0;i<2;i++) {
            Color c=sample(rgb,x,y*2+i,width,rows*2);
            double highlight=((c>>8)&255)/160.;
            pair[i]=scale(blend(c,0xffefd8,highlight*flash),light);
        }
        put(left+x,top+y,0x2580,pair[0],pair[1]);
    }
}

static void portrait(double t,double light) {
    int rows=H-4;
    if (rows>(W-24)/2) rows=(W-24)/2;
    if (rows>60) rows=60;
    if (rows<2) return;
    int top=(H-rows)/2;
    int left=(W-2*rows-22)/2;
    double flash=ramp((t-3.1)/.13)*ramp((3.72-t)/.49);
    photo(LOGO_IMAGE,left+22,top,rows*2,rows,light,flash);
    int x=left+2, y=top+rows/2;
    int gap=rows>=26?4:3;
    Color ivory=0xfff4df;
    label(x,top+1,scale(0x887e6b,light),"“");
    label(x,y-gap,scale(ivory,light*ramp((t-.85)/.48)),"天 才 就 是");
    label(x,y,scale(ivory,light*ramp((t-1.42)/.48)),"1%% 的 灵 感");
    label(x,y+gap,scale(ivory,light*ramp((t-2.0)/.48)),"加 99%% 的 token");
    label(x+3,top+rows-2,scale(0xcabda6,light*ramp((t-2.6)/.48)),"──  xqc");
}

void openingFrame(double t) {
    beginFrame(0);
    if (t<7.6) {
        portrait(t,ramp((t-.50)/.78)*ramp((7.6-t)/.86));
    } else if (t<10.9) {
        double light=ramp((t-7.6)/.62)*ramp((10.9-t)/.73);
        Color ink=scale(0xffeed3,light);
        int x=W/2,y=H/2;
        box(x-17,y-3,35,7,ink);
        center(x,y-1,ink,"██   ██    ▄████▄    ▄█████");
        center(x,y,ink,  "  ███      ██  ██    ██    ");
        center(x,y+1,ink,"██   ██    ▀█████▄   ▀█████");
        for (int i=0;i<W*H;i++) canvas[i].bg=0;
    } else {
        double light=ramp((t-11)/.82)*ramp((16.45-t)/1.18);
        center(W/2,H/2-3,scale(0xaaa090,light),"powered by");
        center(W/2,H/2,scale(0xffbc53,light),"9 9 %%    T O K E N");
        center(W/2,H/2+3,scale(0xece1cf,light),"1%%  的灵感    /    99%%  的 token");
    }
}
