#include <nds.h>
#include <fat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define MX 64
#define ML 2000
typedef struct { char name[20], note[28]; u8 group, day, sets, reps, fav, used; u16 kg, goal; } Ex; /* kg x10 */
typedef struct { u32 date; u8 ex, reps; u16 kg; } Set;
static struct { u32 magic; int n, rest; char goal[60]; Ex e[MX]; Set s[ML]; } d;
static PrintConsole top, bot;
static const char *G[7]={"Pecho","Espalda","Biceps","Triceps","Hombros","Piernas","Abdomen"};
static const char *D[7]={"Lunes","Martes","Miercoles","Jueves","Viernes","Sabado","Domingo"};
static int day, sel=-1, view, grp, reps=10, kg=200, left, running, alarmT, frame, fat, saveErr;

static u32 today(void){ time_t t=time(NULL); struct tm *m=localtime(&t);
  return (m->tm_year+1900)*10000+(m->tm_mon+1)*100+m->tm_mday; }
static void save(void){
  saveErr=1; if(!fat) return;
  FILE *f=fopen("/gymrat.tmp","wb"); if(!f) return;
  int ok=fwrite(&d,sizeof d,1,f)==1; if(fclose(f)||!ok) return;
  remove("/gymrat.dat"); saveErr=rename("/gymrat.tmp","/gymrat.dat")!=0; }
static void load(void){
  FILE *f=fat?fopen("/gymrat.dat","rb"):NULL; if(fat&&!f) f=fopen("/gymrat.tmp","rb");
  if(!f||fread(&d,sizeof d,1,f)!=1||d.magic!=0x47524731){ memset(&d,0,sizeof d); d.magic=0x47524731; d.rest=90; }
  if(f) fclose(f); }
static int doneSets(int i){ int c=0; for(int k=0;k<d.n;k++) c+=d.s[k].ex==i&&d.s[k].date==today(); return c; }
static void pick(int i){ sel=i; if(i>=0){ reps=d.e[i].reps; kg=d.e[i].kg; } }
static int list(int *out){ int c=0; for(int i=0;i<MX;i++)
  if(d.e[i].used && (view==1?d.e[i].group==grp:d.e[i].day==day)) out[c++]=i; return c; }

static void drawTop(void){
  static const char *A[5][2]={
   {"  o \n /|\\\n===== \n / \\","=====\n \\o/\n  | \n / \\"},
   {"  o \n /|\\\n  |  o=o\n / \\","  o o=o\n /|/\n  | \n / \\"},
   {"  o \n /|\\\n  | \n / \\","    \n  o \n /|\\\n _/\\_"},
   {"    \n    \n o___/\\\n====","    \n \\o \n  \\_/\\\n===="},
   {"  o \n /|\\\n  |\n / \\"," \\o/\n  | \n  |\n / \\"}};
  static const u8 art[7]={0,4,1,0,4,2,3};
  consoleSelect(&top); printf("\x1b[2J\x1b[36;1mGYM RAT GAMER\x1b[39m  %lu\n",(unsigned long)today());
  if(sel>=0){ Ex *e=&d.e[sel];
    printf("\n\x1b[33;1m%s%s\x1b[39m\n%s\n\n%s\n",e->name,e->fav?" *":"",G[e->group],A[art[e->group]][(frame/30)&1]);
    printf("\x1b[10;0HSerie %d/%d\nReps  %d\nPeso  %d.%d kg\nMeta  %d.%d kg\nNota: %s\n",doneSets(sel)+1,e->sets,reps,kg/10,kg%10,e->goal/10,e->goal%10,e->note);
  } else printf("\n\nElige o agrega un ejercicio\n");
  int c=0; long vol=0; for(int k=0;k<d.n;k++) if(d.s[k].date==today()){ c++; vol+=(long)d.s[k].reps*d.s[k].kg; }
  printf("\x1b[17;0H%sDESCANSO %02d:%02d %s\x1b[39m\n(config %d s: L/R)\n",alarmT?"\x1b[31;1m":"\x1b[32;1m",left/3600,(left/60)%60,alarmT?"A ENTRENAR!":running?"":"(pausa)",d.rest);
  printf("\nHoy: %d series, %ld kg\nObjetivo: %s",c,vol/10,d.goal);
  if(saveErr) printf("\x1b[23;0HNO SE GUARDO (revisa SD)"); }

typedef struct { u8 x,y,w; const char *t; } Btn;
static const Btn B[]={{0,11,7,"KG -"},{8,11,7,"KG +"},{16,11,7,"REP -"},{24,11,7,"REP +"},
 {0,14,15,"REGISTRAR"},{16,14,15,"FINALIZAR"},{0,17,10,"INICIAR"},{11,17,10,"PAUSA"},{22,17,9,"REINIC"},
 {0,20,10,"+EJERC"},{11,20,10,"STATS"},{22,20,9,"GRUPOS"},
 {0,22,6,"META"},{7,22,6,"NOTA"},{14,22,5,"FAV"},{20,22,5,"OBJ"},{26,22,5,"DEL"}};
static void at(int x,int y){ printf("\x1b[%d;%dH",y,x); }
static void drawBot(void){
  int ix[MX]; consoleSelect(&bot); printf("\x1b[2J");
  if(view==2){ printf("\x1b[36mESTADISTICAS\x1b[39m\n");
    if(sel>=0){ int mx=0; for(int k=0;k<d.n;k++) if(d.s[k].ex==sel&&d.s[k].kg>mx) mx=d.s[k].kg;
      printf("%s: max %d.%d kg\n",d.e[sel].name,mx/10,mx%10);
      for(int k=d.n-1,c=0;k>=0&&c<5;k--) if(d.s[k].ex==sel){ printf(" %lu %dx%d.%d\n",(unsigned long)d.s[k].date,d.s[k].reps,d.s[k].kg/10,d.s[k].kg%10); c++; } }
    printf("\nHISTORIAL\n");
    for(int k=d.n-1,n=0;k>=0&&n<7;n++){ u32 f=d.s[k].date; int c=0; long v=0; for(;k>=0&&d.s[k].date==f;k--){c++; v+=(long)d.s[k].reps*d.s[k].kg;}
      printf(" %lu %d series %ld kg\n",(unsigned long)f,c,v/10); }
    printf("\nFavoritos:"); for(int i=0;i<MX;i++) if(d.e[i].used&&d.e[i].fav) printf(" %s,",d.e[i].name);
    at(0,22); printf("[ VOLVER (B) ]"); return; }
  if(view==1) printf("< %s >  (toca aqui)",G[grp]);
  else { for(int i=0;i<7;i++){ at(i*4+1,1); printf("%s%c\x1b[39m",i==day?"\x1b[33;1m":"",("LMXJVSD")[i]); } at(0,2); printf("%s",D[day]); }
  int n=list(ix), p=0; for(int i=0;i<n;i++) if(ix[i]==sel) p=i;
  for(int r=0,i=p/6*6;r<6&&i<n;r++,i++){ at(0,4+r); printf("%c%-19s %d/%d",ix[i]==sel?'>':' ',d.e[ix[i]].name,doneSets(ix[i]),d.e[ix[i]].sets); }
  if(view==1){ at(0,22); printf("[ VOLVER (B) ]"); return; }
  for(int i=0;i<17;i++){ at(B[i].x,B[i].y); printf("\x1b[36m[%s]\x1b[39m",B[i].t); } }

static void ask(const char *q,char *out,int max){
  int len=0; out[0]=0; consoleSelect(&bot); keyboardShow();
  while(pmMainLoop()){ printf("\x1b[2J%s\n\n> %s_\n\n(Enter = aceptar)",q,out);
    int c=-1; while(c<0&&pmMainLoop()){ swiWaitForVBlank(); c=keyboardUpdate(); }
    if(c<0||c=='\n') break;
    if(c=='\b'){ if(len) out[--len]=0; } else if(c>=32&&c<127&&len<max-1){ out[len++]=c; out[len]=0; } }
  keyboardHide(); }
static int num(const char *q,int def){ char b[8]; ask(q,b,8); return b[0]?(int)(atof(b)*10+.5):def; }
static int clamp(int v,int a,int b){ return v<a?a:v>b?b:v; }

static void add(void){
  int i=0; while(i<MX&&d.e[i].used) i++; if(i==MX) return;
  for(int k=0;k<d.n;k++) if(d.s[k].ex==i) d.s[k].ex=255; /* historial de ejercicio borrado */
  Ex e={0}; ask("Nombre del ejercicio",e.name,sizeof e.name); if(!e.name[0]) return;
  e.group=clamp(num("Grupo: 1 Pecho 2 Espalda\n3 Biceps 4 Triceps 5 Hombros\n6 Piernas 7 Abdomen",10)/10,1,7)-1;
  e.sets=clamp(num("Series (3)",30)/10,1,20); e.reps=clamp(num("Repeticiones (10)",100)/10,1,100);
  e.kg=clamp(num("Peso en kg (20)",200),0,9999); ask("Notas (opcional)",e.note,sizeof e.note);
  e.day=day; e.used=1; d.e[i]=e; pick(i); save(); }

static void act(int b){
  if(b==0) kg=clamp(kg-25,0,9999); if(b==1) kg=clamp(kg+25,0,9999);
  if(b==2) reps=clamp(reps-1,1,100); if(b==3) reps=clamp(reps+1,1,100);
  if(b==6){ if(!left) left=d.rest*60; running=1; alarmT=0; }
  if(b==7) running=0;
  if(b==8){ left=d.rest*60; running=alarmT=0; }
  if(b==9) add(); if(b==10) view=2; if(b==11) view=1;
  if(b==15){ ask("Tu objetivo de entrenamiento",d.goal,sizeof d.goal); save(); }
  if(sel<0) return;
  Ex *e=&d.e[sel];
  if(b==4){ if(d.n==ML){ memmove(d.s,d.s+1,(ML-1)*sizeof(Set)); d.n--; }
    d.s[d.n++]=(Set){today(),sel,reps,kg}; e->kg=kg; e->reps=reps; save(); left=d.rest*60; running=1; alarmT=0; }
  if(b==5){ int ix[MX],n=list(ix); for(int i=0;i<n;i++) if(ix[i]==sel){ pick(ix[(i+1)%n]); break; } running=left=0; }
  if(b==12){ e->goal=clamp(num("Meta de fuerza (kg)",e->goal),0,9999); save(); }
  if(b==13){ ask("Nota personal",e->note,sizeof e->note); save(); }
  if(b==14){ e->fav^=1; save(); }
  if(b==16){ char c[4]; ask("Escribe SI para borrar",c,4); if(!strcasecmp(c,"si")){ e->used=0; pick(-1); save(); } } }

int main(void){
  videoSetMode(MODE_0_2D); videoSetModeSub(MODE_0_2D); vramSetBankA(VRAM_A_MAIN_BG); vramSetBankC(VRAM_C_SUB_BG);
  consoleInit(&top,0,BgType_Text4bpp,BgSize_T_256x256,22,3,true,true);
  consoleInit(&bot,0,BgType_Text4bpp,BgSize_T_256x256,22,3,false,true);
  keyboardDemoInit(); keyboardHide();
  fat=fatInitDefault(); load(); saveErr=!fat; left=d.rest*60;
  time_t t=time(NULL); day=(localtime(&t)->tm_wday+6)%7;
  int dirty=1;
  while(pmMainLoop()){
    swiWaitForVBlank(); scanKeys(); int k=keysDown(); frame++;
    if(running&&left>0&&!--left){ running=0; alarmT=360; }
    if(alarmT){ alarmT--; setBrightness(3,(alarmT/20)&1?10:0); }
    if(k){ dirty=1;
      int ix[MX],n=list(ix),p=-1; for(int i=0;i<n;i++) if(ix[i]==sel) p=i;
      if((k&KEY_DOWN)&&n) pick(ix[(p+1)%n]); if((k&KEY_UP)&&n) pick(ix[p>0?p-1:n-1]);
      if(k&(KEY_L|KEY_R)){ d.rest=clamp(d.rest+(k&KEY_R?15:-15),15,600); if(!running) left=d.rest*60; save(); }
      if(k&KEY_B) view=0;
      if(view==0){
        if(k&KEY_LEFT){ day=(day+6)%7; pick(-1); } if(k&KEY_RIGHT){ day=(day+1)%7; pick(-1); }
        if(k&KEY_A) act(4); if(k&KEY_X) act(running?7:6); if(k&KEY_Y) act(5); }
      if(k&KEY_TOUCH){ touchPosition tp; touchRead(&tp); int x=tp.px/8,y=tp.py/8;
        if(view&&y>=21) view=0;
        else if(view==1&&y<3) grp=(grp+1)%7;
        else if(view==0&&y<3){ day=clamp(x/4,0,6); pick(-1); }
        else if(view<2&&y>=4&&y<10){ n=list(ix); p=0; for(int i=0;i<n;i++) if(ix[i]==sel) p=i; int i=p/6*6+y-4; if(i<n) pick(ix[i]); }
        else if(view==0) for(int i=0;i<17;i++) if(x>=B[i].x&&x<B[i].x+B[i].w&&y>=B[i].y&&y<B[i].y+(i<12?2:1)+(i>=12)){ act(i); break; } }
      drawBot(); }
    if(dirty||frame%30==0){ if(dirty) drawBot(); drawTop(); dirty=0; } }
  return 0; }
