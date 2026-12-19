#ifndef UNICODE
#define UNICODE
#endif
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <math.h>
#include <stdio.h>
#include <wchar.h>
#include "simulation.h"
#include "theorie.h"

enum { W=1160, H=738, MODEL, ARRIVAL, SERVICE, EXTRA, COUNT, RUN, STUDY, RESET };
enum { HOME, PAD, LIBRARY, QUIT };
#define BG RGB(11,18,29)
#define PANEL RGB(18,29,44)
#define BORDER RGB(40,57,76)
#define INSET RGB(12,22,35)
#define TEXTC RGB(237,244,251)
#define MUTED RGB(159,179,202)
#define MINT RGB(65,229,192)
#define FAINT RGB(23,62,66)
#define AMBER RGB(255,185,97)
#define BLUE RGB(122,183,255)
#define NONE CLR_INVALID

static Config settings[]={{MM1,8,10,1,0,100000,3101},{MMC,24,10,3,0,100000,3102},
                          {MM1K,12,10,1,8,100000,3103}};
static const wchar_t *models[]={L"M/M/1",L"M/M/c",L"M/M/1/K"};
static int model, focus=RUN, page, cursor, hover=-1, numZones, fresh;
static Config last;
static Bilan stats;
static Trace trace;
static Mesures theory;
static HWND window;
static HDC dc;
static HBITMAP frame;
static HANDLE experiment;
static wchar_t input[32], message[128], studyStatus[128];
static RECT view;
typedef struct {int x,y,w,h,id,action;} Zone;
static Zone zones[64];
#define P settings[model]

static const wchar_t *fmt(const wchar_t *format,...) {
    static wchar_t buf[16][160];
    static unsigned i;
    wchar_t *out=buf[i++%16];
    va_list args;
    va_start(args,format);
    vswprintf(out,160,format,args);
    va_end(args);
    return out;
}
static void zone(int x,int y,int w,int h,int id,int action) {
    zones[numZones++]=(Zone){x,y,w,h,id,action};
}
static void rect(int x,int y,int w,int h,int radius,COLORREF bg,COLORREF edge) {
    HBRUSH brush=CreateSolidBrush(bg);
    HPEN pen=CreatePen(PS_SOLID,2,edge==NONE?bg:edge);
    HGDIOBJ ob=SelectObject(dc,brush),op=SelectObject(dc,pen);
    RoundRect(dc,x*2,y*2,(x+w)*2,(y+h)*2,radius*4,radius*4);
    SelectObject(dc,ob);SelectObject(dc,op);
    DeleteObject(brush);DeleteObject(pen);
}
static void line(int x,int y,int endX,int endY,int width,COLORREF color) {
    HPEN pen=CreatePen(PS_SOLID,width*2,color);
    HGDIOBJ prev=SelectObject(dc,pen);
    MoveToEx(dc,2*x,2*y,NULL);LineTo(dc,2*endX,2*endY);
    SelectObject(dc,prev);DeleteObject(pen);
}
static void label(int x,int y,int size,int weight,COLORREF color,int align,const wchar_t *text) {
    HFONT font=CreateFontW(-2*size,0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,
        ANTIALIASED_QUALITY,0,weight==500?L"Consolas":L"Segoe UI");
    HGDIOBJ prev=SelectObject(dc,font);
    SetTextColor(dc,color);SetTextAlign(dc,align|TA_TOP);
    TextOutW(dc,2*x,2*y,text,(int)wcslen(text));
    SelectObject(dc,prev);DeleteObject(font);
}
#define left(x,y,s,w,c,t) label(x,y,s,w,c,TA_LEFT,t)
#define mid(x,y,s,w,c,t) label(x,y,s,w,c,TA_CENTER,t)
#define right(x,y,s,w,c,t) label(x,y,s,w,c,TA_RIGHT,t)
static const wchar_t *group(int n) {
    if(n>=1000000) return fmt(L"%d %03d %03d",n/1000000,n/1000%1000,n%1000);
    if(n>=1000) return fmt(L"%d %03d",n/1000,n%1000);
    return fmt(L"%d",n);
}
static int dirty(void) {
    return last.modele!=P.modele || last.lambda!=P.lambda || last.mu!=P.mu ||
           last.k!=P.k || last.c!=P.c || last.n!=P.n;
}
static void run(void) {
    if(!valide(P)) { focus=ARRIVAL;return; }
    Bilan b;
    Trace sample;
    if(!simuler_trace(P,&b,&sample)) {wcscpy(message,L"Échec du calcul. Vérifiez les valeurs.");return;}
    stats=b;trace=sample;last=P;theory=theorie(P);
    wcscpy(message,L"Simulation terminée");
}
static void button(int x,int y,int w,int h,int id,const wchar_t *title,int primary) {
    int active=(page?cursor:focus)==id;
    COLORREF fill=primary?MINT:active?FAINT:hover==id?BORDER:INSET;
    rect(x,y,w,h,8,fill,active?MINT:BORDER);
    if(primary && active) rect(x+4,y+4,w-8,h-8,6,MINT,RGB(29,169,145));
    mid(x+w/2,y+h/2-11,16,600,primary?BG:active?MINT:TEXTC,title);
    zone(x,y,w,h,id,0);
}
static const wchar_t *fieldName(int id) {
    if(id==ARRIVAL) return L"Arrivées  λ";
    if(id==SERVICE) return L"Service  μ";
    if(id==COUNT) return L"Volume  N";
    return model==MMC?L"Serveurs  c":L"Capacité  K";
}
static double value(int id) {
    if(id==ARRIVAL) return P.lambda;
    if(id==SERVICE) return P.mu;
    if(id==COUNT) return P.n;
    return model==MMC?P.c:P.k;
}
static int maximum(int id) {
    if(id==EXTRA) return model==MMC?256:1000000;
    return id==COUNT?1000000:99999;
}
static void setValue(int id,double v) {
    if(id==ARRIVAL) P.lambda=v;
    else if(id==SERVICE) P.mu=v;
    else if(id==COUNT) P.n=(int)v;
    else if(model==MMC) P.c=(int)v;
    else P.k=(int)v;
}
static void field(int id,int y) {
    int active=focus==id;
    left(46,y+9,16,600,active?MINT:TEXTC,fieldName(id));
    rect(182,y,184,42,7,active?FAINT:INSET,active?MINT:hover==id?MUTED:BORDER);
    for(int sign=-1;sign<=1;sign+=2) {
        int x=274+sign*73;
        line(x-6,y+21,x+6,y+21,2,MINT);
        if(sign>0) line(x,y+15,x,y+27,2,MINT);
        zone(x-19,y,38,42,id,sign);
    }
    const wchar_t *display=id<=SERVICE?fmt(L"%.9g/s",value(id)):group((int)value(id));
    mid(274,y+13,wcslen(display)>11?13:16,500,TEXTC,display);
    zone(220,y,108,42,id,0);
}
static void controls(void) {
    rect(24,96,364,564,14,PANEL,BORDER);
    left(46,114,20,650,TEXTC,L"Configuration");
    left(46,158,13,700,MUTED,L"MODÈLE DE FILE");
    rect(46,183,320,46,8,INSET,focus==MODEL?MINT:BORDER);
    for(int i=0;i<3;i++) {
        int x=50+104*i;
        if(i==model) rect(x,187,104,38,6,FAINT,NONE);
        mid(x+52,195,16,700,i==model?MINT:MUTED,models[i]);
        zone(x,183,104,46,MODEL,i);
    }
    field(ARRIVAL,250);field(SERVICE,307);
    if(model!=MM1) field(EXTRA,364);
    else {
        left(46,375,16,600,MUTED,L"Serveurs  c");
        right(364,375,15,400,MUTED,L"1  ·  capacité infinie");
    }
    field(COUNT,421);
    double load=P.lambda/P.mu/P.c;
    int ok=valide(P);
    left(46,482,14,600,ok?MUTED:AMBER,ok?L"Charge offerte par serveur":L"Instable : λ doit être < c × μ");
    right(365,482,15,500,ok?TEXTC:AMBER,fmt(L"%.3g %%",100*load));
    rect(46,510,320,5,2,BORDER,NONE);
    rect(46,510,(int)fmax(2,320*fmin(1,load)),5,2,load>=1?AMBER:MINT,NONE);
    button(46,536,320,50,RUN,L"▶    Lancer la simulation",1);
    button(46,600,177,40,STUDY,L"Études et fichiers",0);
    button(233,600,133,40,RESET,L"Réinitialiser",0);
}
static void plot(void) {
    rect(406,96,730,269,14,PANEL,BORDER);
    left(430,114,20,650,TEXTC,L"Population du système");
    right(1112,119,14,400,MUTED,fmt(L"Début du cycle   ·   %d événements",trace.taille));
    int top=4,base=319,x0=468,width=632,height=144;
    for(int i=0;i<trace.taille;i++) if(trace.population[i]>top) top=trace.population[i];
    top=(top+3)/4*4;
    double end=trace.date[trace.taille-1];
    for(int i=0;i<=4;i++) {
        int y=base-height*i/4;
        line(x0,y,x0+width,y,1,BORDER);
        right(x0-12,y-7,14,500,MUTED,fmt(L"%d",top*i/4));
    }
    for(int i=0;i<=5;i++) {
        int x=x0+width*i/5;
        line(x,base-height,x,base,1,BORDER);
        mid(x,330,13,500,MUTED,fmt(L"%.3g s",end*i/5));
    }
    for(int pass=0;pass<2;pass++) {
        int x=x0,y=base;
        for(int i=0;i<trace.taille;i++) {
            int nx=x0+(int)round(width*trace.date[i]/end);
            int ny=base-height*trace.population[i]/top;
            if(!pass) {
                if(nx>x && ny<base) rect(x,ny,nx-x,base-ny,0,RGB(20,68,73),NONE);
            } else {
                line(x,y,x,ny,2,MINT);line(x,ny,nx,ny,2,MINT);
            }
            x=nx;y=ny;
        }
    }
}
static void results(void) {
    rect(406,381,730,279,14,PANEL,BORDER);
    left(430,398,20,650,TEXTC,L"Mesures");
    right(1112,403,15,600,MUTED,fmt(L"%ls    /    %ls servis    /    %ls refusés",
          models[last.modele],group(stats.servis),group(stats.refuses)));
    const wchar_t *name[]={L"Population moyenne",L"Séjour moyen (s)",L"Attente moyenne (s)",L"Blocage",L"Utilisation"};
    Mesures m=stats.valeurs,t=theory;
    double a[]={m.x,m.s,m.w,m.pb,m.utilisation},b[]={t.x,t.s,t.w,t.pb,t.utilisation};
    left(430,442,13,700,MUTED,L"INDICATEUR");
    right(789,442,13,700,MINT,L"SIMULATION");
    right(941,442,13,700,BLUE,L"THÉORIE");
    right(1112,442,13,700,MUTED,L"ÉCART ABS.");
    for(int i=0;i<5;i++) {
        int y=474+35*i;
        line(430,y-7,1112,y-7,1,BORDER);
        left(430,y,16,400,TEXTC,name[i]);
        right(789,y+2,17,500,MINT,fmt(a[i]>=1e6 || (a[i]>0 && a[i]<0.00001)?L"%.5g":L"%.5f",a[i]));
        right(941,y+2,17,500,BLUE,fmt(b[i]>=1e6 || (b[i]>0 && b[i]<0.00001)?L"%.5g":L"%.5f",b[i]));
        right(1112,y+2,17,500,TEXTC,fmt(L"%.5g",fabs(a[i]-b[i])));
    }
}
static const wchar_t *keys[]={L"7",L"8",L"9",L"4",L"5",L"6",L"1",L"2",L"3",L",",L"0",L"Effacer",L"Annuler",L"Valider"};
static const wchar_t *library[]={L"Recalculer les trois CSV",L"Ouvrir les résultats",L"Courbe de convergence",
 L"Population selon la charge",L"Séjour selon la charge",L"Lire le rapport PDF",L"Retour au simulateur"};
static void dialog(void) {
    numZones=0;
    if(page==PAD) {
        rect(356,99,448,540,14,PANEL,BORDER);
        left(384,126,22,650,TEXTC,fieldName(focus));
        right(775,133,14,400,MUTED,fmt(L"Maximum  %d",maximum(focus)));
        rect(384,175,392,62,8,INSET,BORDER);
        right(758,189,29,500,fresh?MUTED:TEXTC,input[0]?input:L"0");
        for(int i=0;i<12;i++) {
            if(i==9 && focus>=EXTRA) continue;
            button(384+134*(i%3),255+64*(i/3),124,54,i,keys[i],0);
        }
        mid(580,520,15,400,AMBER,message);
        for(int i=12;i<=13;i++) button(384+202*(i-12),557,190,54,i,keys[i],i==13);
    } else if(page==LIBRARY) {
        rect(302,94,556,562,14,PANEL,BORDER);
        left(334,120,23,650,TEXTC,L"Études et fichiers");
        left(334,162,15,400,MUTED,L"Scénarios de référence  •  Convergence, charge et serveur web");
        for(int i=0;i<7;i++)
            button(334,202+55*i,492,45,i,!i && experiment?L"Calcul des études en cours…":library[i],0);
        mid(580,606,15,400,MINT,studyStatus);
    } else {
        rect(335,248,490,215,16,PANEL,BORDER);
        mid(580,283,23,650,TEXTC,L"Quitter le simulateur ?");
        mid(580,329,16,400,MUTED,L"Les réglages de cette session seront perdus.");
        button(365,380,206,50,0,L"Continuer",0);
        button(589,380,206,50,1,L"Quitter",0);
    }
}
static void paint(void) {
    numZones=0;
    rect(0,0,W,H,0,BG,NONE);
    rect(0,0,W,75,0,PANEL,NONE);
    rect(26,16,44,44,10,FAINT,NONE);
    int points[][2]={{32,39},{39,39},{44,27},{51,49},{56,36},{63,36}};
    for(int i=1;i<6;i++) line(points[i-1][0],points[i-1][1],points[i][0],points[i][1],3,MINT);
    left(84,17,27,700,TEXTC,L"FileLab");
    line(198,23,198,53,1,BORDER);
    left(218,26,17,600,MUTED,L"Simulateur de files d’attente");
    COLORREF color=dirty()?AMBER:MINT;
    right(1110,27,15,600,color,dirty()?L"Paramètres modifiés   ·   Relancer pour actualiser":
          experiment?L"Études en cours…":page?L"Système prêt":message);
    rect(1123,34,9,9,5,color,NONE);
    if(page) dialog();
    else {controls();plot();results();}
    line(24,682,1136,682,1,BORDER);
    const wchar_t *shortcuts[]={L"↑  ↓",L"←  →",L"Entrée",L"Échap"};
    const wchar_t *actions[]={L"Naviguer",page?L"Naviguer":L"Ajuster",L"Valider",page?L"Retour":L"Quitter"};
    for(int i=0;i<4;i++) {
        int x=24+i*191;
        rect(x,696,66,29,6,PANEL,BORDER);
        mid(x+33,700,15,600,TEXTC,shortcuts[i]);
        left(x+77,700,15,400,MUTED,actions[i]);
    }
    right(1135,702,14,500,MUTED,L"FIFO   /   ÉVÉNEMENTS DISCRETS");
}
static void changePage(int next,int selection) {
    page=next;cursor=selection;hover=-1;
    message[0]=0;
    if(!next) wcscpy(message,L"Simulation terminée");
}
static void padClick(int i) {
    if(i==12) {changePage(HOME,0);return;}
    if(i==13) {
        double v=wcstod(input,NULL);
        if(v<=0 || v>maximum(focus)) {
            wcscpy(message,L"Valeur hors limites. Saisir un nombre positif.");
            fresh=1;return;
        }
        setValue(focus,v);changePage(HOME,0);return;
    }
    if(i==9 && focus>=EXTRA) return;
    if(fresh && i!=11) input[0]=0;
    fresh=0;message[0]=0;
    size_t len=wcslen(input);
    if(i==11) {if(len) input[len-1]=0;return;}
    if(len>=10) return;
    if(i==9) {
        if(!wcschr(input,L'.')) wcscat(input,len?L".":L"0.");
    } else wcscat(input,keys[i]);
}
static void studyClick(int i) {
    if(i==6) {changePage(HOME,0);return;}
    if(!i) {
        if(experiment) return;
        STARTUPINFOW si={0};si.cb=sizeof si;
        PROCESS_INFORMATION pi={0};
        wchar_t command[]=L"simulateur-cli.exe --etude";
        if(CreateProcessW(L".\\simulateur-cli.exe",command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&si,&pi)) {
            CloseHandle(pi.hThread);
            experiment=pi.hProcess;
            SetTimer(window,1,250,NULL);
            wcscpy(studyStatus,L"Génération des CSV…");
        } else wcscpy(studyStatus,L"Impossible de démarrer le module d’études.");
        return;
    }
    const wchar_t *paths[]={NULL,L"resultats",L"courbes\\convergence.png",L"courbes\\population.png",
                            L"courbes\\sejour.png",L"rapport.pdf"};
    if((INT_PTR)ShellExecuteW(window,L"open",paths[i],NULL,NULL,SW_SHOW)<=32)
        wcscpy(studyStatus,L"Fichier ou application de lecture indisponible.");
}
static void activate(int id,int action) {
    if(page) {
        cursor=id;
        if(page==PAD) padClick(id);
        else if(page==LIBRARY) studyClick(id);
        else if(id==0) changePage(HOME,0);
        else DestroyWindow(window);
        return;
    }
    focus=id;
    if(id==MODEL) model=action;
    else if(id==RUN) run();
    else if(id==STUDY) changePage(LIBRARY,0);
    else if(id==RESET) {
        P=(Config){model,model==MMC?24:model==MM1K?12:8,10,model==MMC?3:1,
                   model==MM1K?8:0,100000,3101+model};
        focus=RUN;run();
    } else if(!action) {
        changePage(PAD,13);fresh=1;
        swprintf(input,32,L"%.10g",value(id));
    } else {
        double v=value(id);
        if(id==COUNT) {
            int steps[]={1,10,100,1000,10000,100000,1000000};
            for(int i=0;i<7;i++) {
                int n=steps[action>0?i:6-i];
                if((n-v)*action>0) {v=n;break;}
            }
        } else v=fmax(id<=SERVICE?0.1:1,v+action);
        setValue(id,fmin(maximum(id),v));
    }
}
static void key(int k) {
    int dir=(k==VK_UP || k==VK_LEFT)?-1:1;
    int vertical=k==VK_UP || k==VK_DOWN;
    if(k==VK_ESCAPE) { changePage(page?HOME:QUIT,0);return; }
    if(k==VK_RETURN) {
        if(!page && focus==MODEL) focus=ARRIVAL;
        else activate(page?cursor:focus,0);
        return;
    }
    if(!vertical && k!=VK_LEFT && k!=VK_RIGHT) return;
    if(page==LIBRARY) cursor=(cursor+7+dir)%7;
    else if(page==QUIT) cursor=1-cursor;
    else if(page==PAD) {
        do {
            if(!vertical) cursor=(cursor+14+dir)%14;
            else if(cursor>=12) cursor=(dir>0?0:9)+(cursor==13?2:0);
            else if(cursor>=9 && dir>0) cursor=cursor==9?12:13;
            else if(cursor<3 && dir<0) cursor=cursor==0?12:13;
            else cursor+=3*dir;
        } while(cursor==9 && focus>=EXTRA);
    } else if(vertical) {
        do { focus=MODEL+(focus-MODEL+8+dir)%8; } while(focus==EXTRA && model==MM1);
    } else if(focus==MODEL) model=(model+3+dir)%3;
    else if(focus<=COUNT) activate(focus,dir);
    else if(focus==RESET || focus==STUDY) focus=focus==RESET?STUDY:RESET;
}
static int hit(LPARAM lp) {
    if(!view.right || !view.bottom) return -1;
    int x=(GET_X_LPARAM(lp)-view.left)*W/(view.right-view.left);
    int y=(GET_Y_LPARAM(lp)-view.top)*H/(view.bottom-view.top);
    for(int i=0;i<numZones;i++) {
        Zone z=zones[i];
        if(x>=z.x && x<z.x+z.w && y>=z.y && y<z.y+z.h) return i;
    }
    return -1;
}
static LRESULT CALLBACK proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_GETMINMAXINFO:
        ((MINMAXINFO*)lp)->ptMinTrackSize=(POINT){760,520};return 0;
    case WM_ERASEBKGND:return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC out=BeginPaint(hwnd,&ps);
        RECT r;GetClientRect(hwnd,&r);
        double ratio=fmin((double)r.right/W,(double)r.bottom/H);
        int w=(int)(W*ratio),h=(int)(H*ratio);
        int x=(r.right-w)/2,y=(r.bottom-h)/2;
        view=(RECT){x,y,x+w,y+h};
        paint();
        HBRUSH bg=CreateSolidBrush(BG);
        RECT margin[]={{0,0,x,r.bottom},{x+w,0,r.right,r.bottom},{x,0,x+w,y},{x,y+h,x+w,r.bottom}};
        for(int i=0;i<4;i++) FillRect(out,&margin[i],bg);
        DeleteObject(bg);
        SetStretchBltMode(out,HALFTONE);SetBrushOrgEx(out,0,0,NULL);
        StretchBlt(out,x,y,w,h,dc,0,0,2*W,2*H,SRCCOPY);
        EndPaint(hwnd,&ps);return 0;
    }
    case WM_MOUSEMOVE: {
        int i=hit(lp),id=i<0?-1:zones[i].id;
        SetCursor(LoadCursor(NULL,i<0?IDC_ARROW:IDC_HAND));
        if(hover==id) return 0;
        hover=id;break;
    }
    case WM_LBUTTONDOWN: {
        int i=hit(lp);
        if(i>=0) activate(zones[i].id,zones[i].action);
        break;
    }
    case WM_KEYDOWN:
        if((wp==VK_RETURN || wp==VK_ESCAPE) && (lp&(1L<<30))) return 0;
        key((int)wp);break;
    case WM_TIMER: {
        DWORD result=0;
        if(!experiment || WaitForSingleObject(experiment,0)!=WAIT_OBJECT_0) return 0;
        GetExitCodeProcess(experiment,&result);CloseHandle(experiment);experiment=NULL;
        KillTimer(hwnd,1);
        wcscpy(studyStatus,result?L"Échec de l’écriture. Vérifiez le dossier resultats.":L"Étude terminée   ·   Trois fichiers CSV enregistrés");
        break;
    }
    case WM_CLOSE:changePage(QUIT,0);break;
    case WM_DESTROY:
        if(experiment) CloseHandle(experiment);
        PostQuitMessage(0);return 0;
    default:return DefWindowProc(hwnd,msg,wp,lp);
    }
    InvalidateRect(hwnd,NULL,FALSE);
    return 0;
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE prev,PWSTR args,int show) {
    (void)prev;(void)args;
    SetProcessDPIAware();
    wchar_t path[MAX_PATH];
    if(GetModuleFileName(NULL,path,MAX_PATH)<MAX_PATH && wcsrchr(path,L'\\')) {
        *wcsrchr(path,L'\\')=0;
        SetCurrentDirectory(path);
    }
    WNDCLASS wc={0};
    wc.hInstance=instance;wc.lpfnWndProc=proc;wc.lpszClassName=L"FileLab";
    wc.hIcon=LoadIcon(instance,MAKEINTRESOURCE(1));
    wc.style=CS_HREDRAW|CS_VREDRAW;
    if(!RegisterClass(&wc)) return 1;
    HDC screen=GetDC(NULL);
    dc=CreateCompatibleDC(screen);frame=CreateCompatibleBitmap(screen,W*2,H*2);
    ReleaseDC(NULL,screen);
    HGDIOBJ original=SelectObject(dc,frame);
    SetBkMode(dc,TRANSPARENT);
    run();
    RECT area;SystemParametersInfo(SPI_GETWORKAREA,0,&area,0);
    double s=fmin(1.35,fmin((area.right-area.left-60.0)/W,(area.bottom-area.top-80.0)/H));
    RECT r={0,0,(int)(W*s),(int)(H*s)};
    AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
    int width=r.right-r.left,height=r.bottom-r.top;
    window=CreateWindow(wc.lpszClassName,L"FileLab  ·  Simulateur de files d’attente",
        WS_OVERLAPPEDWINDOW,(area.left+area.right-width)/2,(area.top+area.bottom-height)/2,
        width,height,NULL,NULL,instance,NULL);
    if(!window) return 1;
    ShowWindow(window,show);UpdateWindow(window);
    MSG msg;
    while(GetMessage(&msg,NULL,0,0)>0) {
        TranslateMessage(&msg);DispatchMessage(&msg);
    }
    SelectObject(dc,original);DeleteObject(frame);DeleteDC(dc);
    return 0;
}
