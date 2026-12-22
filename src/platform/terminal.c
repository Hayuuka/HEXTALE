#include "platform.h"
#include <windows.h>
#include <stdlib.h>

static HANDLE in, out;
static DWORD inMode, outMode;
static UINT oldCP;
static volatile LONG active, stop;
static LARGE_INTEGER freq;
static int left, top;

double now(void) {
    LARGE_INTEGER tick;
    QueryPerformanceCounter(&tick);
    return (double)tick.QuadPart/(double)freq.QuadPart;
}

void output(const char *data, size_t n) {
    DWORD sent;
    while (n) {
        if (!WriteFile(out,data,(DWORD)n,&sent,NULL) || !sent) {
            InterlockedExchange(&stop,1);
            return;
        }
        n-=sent;
        data+=sent;
    }
}

#define EMIT(s) output(s,sizeof(s)-1)
void closeScreen(void) {
    if (!InterlockedExchange(&active,0)) return;
    EMIT("\x1b[?7h\x1b[0m\x1b[?25h\x1b[?1049l");
    SetConsoleMode(in,inMode);
    SetConsoleMode(out,outMode);
    SetConsoleOutputCP(oldCP);
}

static BOOL WINAPI onControl(DWORD event) {
    InterlockedExchange(&stop,1);
    if (event!=CTRL_C_EVENT && event!=CTRL_BREAK_EVENT) closeScreen();
    return TRUE;
}

static LONG WINAPI onError(EXCEPTION_POINTERS *info) {
    (void)info;
    closeScreen();
    return EXCEPTION_CONTINUE_SEARCH;
}

bool openScreen(void) {
    in=GetStdHandle(STD_INPUT_HANDLE);
    out=GetStdHandle(STD_OUTPUT_HANDLE);
    if (!GetConsoleMode(in,&inMode) || !GetConsoleMode(out,&outMode)) return false;
    QueryPerformanceFrequency(&freq);
    oldCP=GetConsoleOutputCP();
    if (!SetConsoleMode(out,outMode|ENABLE_VIRTUAL_TERMINAL_PROCESSING|ENABLE_PROCESSED_OUTPUT|DISABLE_NEWLINE_AUTO_RETURN)) return false;
    DWORD mode=(inMode|ENABLE_EXTENDED_FLAGS|ENABLE_MOUSE_INPUT|ENABLE_WINDOW_INPUT|ENABLE_PROCESSED_INPUT)
        & ~(ENABLE_QUICK_EDIT_MODE|ENABLE_LINE_INPUT|ENABLE_ECHO_INPUT|ENABLE_VIRTUAL_TERMINAL_INPUT);
    if (!SetConsoleMode(in,mode) || !SetConsoleOutputCP(CP_UTF8)) {
        SetConsoleMode(in,inMode);
        SetConsoleMode(out,outMode);
        return false;
    }
    InterlockedExchange(&active,1);
    atexit(closeScreen);
    SetConsoleCtrlHandler(onControl,TRUE);
    SetUnhandledExceptionFilter(onError);
    EMIT("\x1b[?1049h\x1b[?7l\x1b[?25l\x1b[2J\x1b[H");
    return true;
}

bool quitting(void) { return stop!=0; }

void dimensions(int *w, int *h) {
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(out,&info)) {
        InterlockedExchange(&stop,1);
        *w=80; *h=25;
        return;
    }
    left=info.srWindow.Left;
    top=info.srWindow.Top;
    *w=info.srWindow.Right-left+1;
    *h=info.srWindow.Bottom-top+1;
}

Event pollEvent(int waitMs) {
    static Event previous;
    static int repeats;
    if (repeats>0 && !stop) { --repeats; return previous; }
    double end=now()+waitMs/1000.;
    for (;;) {
        if (stop) return (Event){.key=QUIT};
        DWORD n;
        INPUT_RECORD rec;
        DWORD state=WaitForSingleObject(in,(DWORD)waitMs);
        if (state==WAIT_TIMEOUT) return (Event){0};
        if (state!=WAIT_OBJECT_0 || !ReadConsoleInputW(in,&rec,1,&n)) {
            InterlockedExchange(&stop,1);
            return (Event){.key=QUIT};
        }
        if (rec.EventType==WINDOW_BUFFER_SIZE_EVENT) return (Event){.key=RESIZE};
        if (rec.EventType==KEY_EVENT && rec.Event.KeyEvent.bKeyDown) {
            KEY_EVENT_RECORD k=rec.Event.KeyEvent;
            int code=k.uChar.UnicodeChar;
            switch (k.wVirtualKeyCode) {
                case VK_F2: code=SOUND_KEY; break;
                case VK_F3: code=MUSIC_KEY; break;
                case VK_UP: code=UP; break;
                case VK_DOWN: code=DOWN; break;
                case VK_LEFT: code=LEFT; break;
                case VK_RIGHT: code=RIGHT; break;
                default: if (!code || code>=128) code=OTHER;
            }
            previous=(Event){.key=code,.ch=k.uChar.UnicodeChar};
            repeats=k.wRepeatCount-1;
            return previous;
        }
        if (rec.EventType==MOUSE_EVENT) {
            MOUSE_EVENT_RECORD m=rec.Event.MouseEvent;
            int type=(m.dwEventFlags==0 && (m.dwButtonState&1)) ? CLICK : HOVER;
            return (Event){type,m.dwMousePosition.X-left,m.dwMousePosition.Y-top,0};
        }
        double remaining=end-now();
        if (remaining<=0) return (Event){0};
        waitMs=(int)(remaining*1000.+0.99);
    }
}
