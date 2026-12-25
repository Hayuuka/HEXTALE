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

// 5 × 9 点阵保留小写字母的高度和 y 的下伸部。
static void signature(Color ink) {
    static const unsigned char letters[][9]={
        {17,17,17,31,17,17,17,0,0}, // H
        {0,0,14,1,15,17,15,0,0},   // a
        {0,0,17,17,17,17,15,1,14}, // y
        {0,0,17,17,17,17,15,0,0},  // u
        {16,16,18,20,24,20,18,0,0} // k
    };
    const int word[]={0,1,2,3,3,4,1}; // Hayuuka
    int x=W/2-20,y=H/2-2;
    box(x-5,y-2,51,9,ink);
    for (int i=0;i<7;i++) {
        const unsigned char *rows=letters[word[i]];
        for (int r=0;r<9;r+=2) for (int c=0;c<5;c++) {
            int bit=16>>c;
            Color top=(rows[r]&bit)?ink:0;
            Color bottom=(r<8 && (rows[r+1]&bit))?ink:0;
            put(x+i*6+c,y+r/2,0x2580,top,bottom);
        }
    }
}

void openingFrame(double t) {
    beginFrame(0);
    if (t<7.6) {
        portrait(t,ramp((t-.50)/.78)*ramp((7.6-t)/.86));
    } else if (t<OPENING_SECONDS) {
        double light=ramp((t-7.6)/.62)*ramp((OPENING_SECONDS-t)/.73);
        signature(scale(0xffeed3,light));
        for (int i=0;i<W*H;i++) if (canvas[i].ch!=0x2580) canvas[i].bg=0;
    }
}
