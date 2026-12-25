#include "ui.h"
#include <math.h>
#include <wchar.h>

// H E X T A L E，每一行低五位按从左到右排列。
static const unsigned char glyph[7][5]={
    {17,17,31,17,17},{31,16,30,16,31},{17,10,4,10,17},{31,4,4,4,4},
    {14,17,31,17,17},{16,16,16,16,31},{31,16,30,16,31}
};
static const Color ribbon[]={0x5169ff,0x37cef9,0x6aefd4,0xffd478,0xff719d,0xaf74ff,0x5169ff};

static Color spectrum(double u) {
    double f=(u-floor(u))*6;
    int i=(int)f;
    return blend(ribbon[i],ribbon[i+1],f-i);
}

void logo(int cx,int y,int s,double t) {
    double settle=.62;
    for (int i=0;i<7;i++) {
        double a=t-.10-.055*i;
        if (a<0) continue;
        double v=a<settle?1-a/settle:0;
        int top=y-(int)round((y+5*s)*v*v*v);
        for (int j=0;j<5*s;j++) for (int k=0;k<10*s;k++) {
            if (!(glyph[i][j/s] & (16>>(k/(2*s))))) continue;
            int gap=W<82 ? 1 : 2*s;
            int x=cx-35*s-3*gap+i*(10*s+gap)+k;
            Color c=blend(spectrum(t*.32+x*.007+j*.035),BLUE,(t-2.4)/.9);
            if (a>=settle) c=blend(c,WHITE,1-(a-settle)/.14);
            put(x,top+j,0x2588,c,BG);
        }
    }
}

static void plasma(double t) {
    for (int y=0;y<H;y++) for (int x=0;x<W;x++) {
        double u=x*8./W,v=y*8./H;
        double wave=(sin(u+t*1.7)+sin(v-t*1.2)+sin((u+v)*.9+t)
            +sin(hypot(u-4,v-4)*1.8-2*t))*.25;
        Color band=blend(0x171d59,0x494bb2,.5+.5*wave);
        band=blend(band,0x0a808d,.25+.25*sin(wave*4+t));
        put(x,y,' ',WHITE,scale(band,.43+.13*wave));
    }
}

static void marquee(double t) {
    static const wchar_t msg[]=L"  +  HEXTALE   /   潜入深海，破译密码   +   " L"v1.0.0   /   任意键跳过   +   PRESS ANY KEY   ";
    int length=0;
    for (int i=0;msg[i];i++) length+=msg[i]>=0x2e80?2:1;
    int x=-((int)(20*t)%length);
    while (x<W) {
        for (int i=0;msg[i];i++) {
            put(x,H-2,msg[i],spectrum(.35*t+x*.012),BG);
            x+=msg[i]>=0x2e80?2:1;
        }
    }
}

void introFrame(double t) {
    beginFrame(BG);
    plasma(t);
    int s=W/82;
    if (s>(H-16)/5) s=(H-16)/5;
    if (s<1) s=1;
    int y=(H-5*s-15)/2;
    if (y>H/11) y=H/11;
    if (y<0) y=0;
    logo(W/2,y,s,t);
    int line=y+5*s+1;
    if (t>1.08) center(W/2,line,scale(WHITE,(t-1.08)/.42),"D E E P   /   " VERSION);
    if (t>=1.6) {
        whale(W/2,H-4,H-line-5,t,DANCE);
        for (int j=line+1;j<H-2 && t<2.1;j++) for (int i=0;i<W;i++) {
            Cell *c=&canvas[W*j+i];
            if (c->ch==0x2580) {
                c->fg=blend(0x151f42,c->fg,(t-1.6)*2);
                c->bg=blend(0x151f42,c->bg,(t-1.6)*2);
            }
        }
    }
    marquee(t);
    if (t>4.1) for (int i=0;i<W*H;i++) {
        double dim=(4.8-t)/.7;
        canvas[i].fg=scale(canvas[i].fg,dim);
        canvas[i].bg=scale(canvas[i].bg,dim);
    }
}

static void playScene(void (*frame)(double),double duration) {
    double start=now();
    while (!quitting()) {
        double tick=now(), t=tick-start;
        int w,h;
        dimensions(&w,&h);
        resizeCanvas(w,h);
        frame(t<duration?t:duration);
        present();
        if (t>=duration) break;
        double left;
        do {
            left=tick+1./30-now();
            Event e=pollEvent(left>0 ? (int)ceil(left*1000) : 0);
            if (e.key!=IDLE && e.key!=RESIZE && e.key!=HOVER) {
                stopAudio();
                return;
            }
        } while (left>0 && !quitting());
    }
}

void intro(void) {
    if (imageData(LOGO_IMAGE)) {
        playClip(LOGO_SOUND);
        playScene(openingFrame,OPENING_SECONDS);
        stopAudio();
    }
    if (quitting()) return;
    sound(START);
    playScene(introFrame,4.8);
}
