#include "ui.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>

int W,H;
Cell *canvas;
static char *stream;
typedef struct {int id,x,y,w;} Region;
static Region regions[48];
static int count;

void resizeCanvas(int width,int height) {
    if (W==width && H==height) return;
    free(canvas);
    free(stream);
    canvas=NULL; stream=NULL;
    W=width; H=height;
    if (W*H==0) return;
    canvas=malloc((size_t)W*H*sizeof(Cell));
    stream=malloc((size_t)W*H*56+64);
    if (!canvas || !stream) exit(1);
}

void beginFrame(Color bg) {
    count=0;
    for (int i=0;i<W*H;i++) canvas[i]=(Cell){' ',WHITE,bg};
}

static int widthOf(int c) {
    return (c>=0x2e80 && c<=0xa4cf) || (c>=0xac00 && c<=0xd7af)
        || (c>=0xf900 && c<=0xfaff) || (c>=0xff01 && c<=0xff60) ? 2 : 1;
}

void put(int x,int y,int ch,Color fg,Color bg) {
    int w=widthOf(ch);
    if (x<0 || x+w>W || y<0 || y>=H) return;
    Cell *p=&canvas[y*W+x];
    *p=(Cell){(unsigned short)ch,fg,bg};
    if (w==2) p[1]=(Cell){0,fg,bg};
}

int columns(const char *s) {
    WCHAR buf[512];
    int n=MultiByteToWideChar(CP_UTF8,0,s,-1,buf,512);
    int w=0;
    for (int i=0;i<n-1;i++) w+=widthOf(buf[i]);
    return w;
}

static void writeText(int x,int y,Color fg,const char *text) {
    if (y<0 || y>=H) return;
    WCHAR buf[512];
    int n=MultiByteToWideChar(CP_UTF8,0,text,-1,buf,512);
    for (int i=0;i<n-1 && x<W;i++) {
        if (x>=0) put(x,y,buf[i],fg,canvas[y*W+x].bg);
        x+=widthOf(buf[i]);
    }
}

void label(int x,int y,Color fg,const char *fmt,...) {
    char text[1024];
    va_list args;
    va_start(args,fmt);
    vsnprintf(text,sizeof text,fmt,args);
    va_end(args);
    writeText(x,y,fg,text);
}

void center(int x,int y,Color fg,const char *fmt,...) {
    char text[1024];
    va_list args;
    va_start(args,fmt);
    vsnprintf(text,sizeof text,fmt,args);
    va_end(args);
    writeText(x-columns(text)/2,y,fg,text);
}

void box(int x,int y,int w,int h,Color color) {
    for (int i=1;i<w-1;i++) {
        put(x+i,y,0x2500,color,BG);
        put(x+i,y+h-1,0x2500,color,BG);
    }
    for (int i=1;i<h-1;i++) {
        put(x,y+i,0x2502,color,BG);
        put(x+w-1,y+i,0x2502,color,BG);
    }
    put(x,y,0x250c,color,BG); put(x+w-1,y,0x2510,color,BG);
    put(x,y+h-1,0x2514,color,BG); put(x+w-1,y+h-1,0x2518,color,BG);
}

void button(int id,int x,int y,int w,const char *text,bool active) {
    regions[count++]=(Region){id,x,y,w};
    for (int i=0;i<w;i++) put(x+i,y,' ',WHITE,active?GOLD:NAVY);
    center(x+w/2,y,active?INK:WHITE,"%s",text);
    if (active) put(x,y,0x25b6,INK,GOLD);
}

int hit(int x,int y) {
    for (int i=0;i<count;i++) {
        Region b=regions[i];
        if (y==b.y && x>=b.x && x<b.x+b.w) return b.id;
    }
    return -1;
}

Color blend(Color a,Color b,double t) {
    if (t<=0) return a;
    if (t>=1) return b;
    Color c=0;
    for (int shift=0;shift<=16;shift+=8)
        c|=(Color)(((a>>shift)&255)*(1-t)+((b>>shift)&255)*t)<<shift;
    return c;
}
Color scale(Color a,double t) {return blend(0,a,t);}

static char *component(char *p,unsigned n) {
    *p++=';';
    if (n>=100) *p++=(char)('0'+n/100);
    if (n>=10) *p++=(char)('0'+n/10%10);
    *p++=(char)('0'+n%10);
    return p;
}

static char *ansiColor(char *p,Color c,char layer) {
    *p++=27; *p++='['; *p++=layer; *p++='8'; *p++=';'; *p++='2';
    p=component(p,c>>16);
    p=component(p,(c>>8)&255);
    p=component(p,c&255);
    *p++='m';
    return p;
}

// 帧内合并相同颜色的区段。每行从绝对坐标开始，防止中文字体差异造成跨行偏移。
const char *encode(size_t *size) {
    char *p=stream;
    Color fg=0xffffffff,bg=0xffffffff;
    memcpy(p,"\x1b[H",3); p+=3;
    for (int y=0;y<H;y++) {
        if (y) p+=sprintf(p,"\x1b[%d;1H",y+1);
        for (int x=0;x<W;x++) {
            Cell c=canvas[y*W+x];
            int a=c.ch;
            if (!a) continue;
            if (c.bg!=bg) p=ansiColor(p,bg=c.bg,'4');
            if (a!=' ' && c.fg!=fg) p=ansiColor(p,fg=c.fg,'3');
            if (a<128) *p++=(char)a;
            else {
                if (a>=2048) {
                    *p++=(char)(224|(a>>12));
                    *p++=(char)(128|((a>>6)&63));
                } else *p++=(char)(192|(a>>6));
                *p++=(char)(128|(a&63));
            }
        }
    }
    *size=(size_t)(p-stream);
    return stream;
}

void present(void) {
    size_t size;
    const char *data=encode(&size);
    output(data,size);
}

bool ready(void) {
    int w,h;
    dimensions(&w,&h);
    resizeCanvas(w,h);
    if (w>=78 && h>=24) return true;
    beginFrame(BG);
    center(W/2,H/2,WHITE,"请放大终端至 78 x 24   [Esc] 返回");
    present();
    return false;
}
