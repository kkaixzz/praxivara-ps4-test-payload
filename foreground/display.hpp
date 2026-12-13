#pragma once
#define SDL_MAIN_HANDLED
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
#include <string.h>
// Original tiny 3x5 display font. No font files, filesystem lookup, or TTF startup.
namespace ui {
static SDL_Window *win;
static SDL_Renderer *r;
static const char chars[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789./:-?+_()";
static const char *const glyphs[]={"25755","65656","34443","65556","74647","74644","34553","55755","72227","11152","55655","44447","57755","57775","25552","65644","25573","65655","34216","72222","55557","55552","55775","55255","55222","71247","75557","26227","71247","71217","55711","74617","74657","71111","75757","75717","00002","11244","02020","00700","61202","02720","00007","24442","21112"};
static_assert(sizeof(chars)-1==sizeof(glyphs)/sizeof(*glyphs),"font table");
static void color(int r0,int g,int b){SDL_SetRenderDrawColor(r,r0,g,b,255);}
static void box(int x,int y,int w,int h){SDL_Rect a={x,y,w,h};SDL_RenderFillRect(r,&a);}
static void text(int x,int y,int s,const char *p){int left=x;for(;*p;++p){if(*p=='\n'){x=left;y+=s*7;continue;}char c=*p;if(c>='a'&&c<='z')c-=32;const char *q=strchr(chars,c);if(q){const char *rows=glyphs[q-chars];for(int j=0;j<5;j++)for(int i=0;i<3;i++)if((rows[j]-'0')&(4>>i))box(x+i*s,y+j*s,s,s);}x+=4*s;}}
static void draw(const char *const *items,int count,int sel,bool demo,unsigned seconds,const char *status){
    color(16,24,40);SDL_RenderClear(r);color(94,218,194);box(44,36,6,34);color(246,248,251);text(66,38,6,"Praxivara Launcher");
    for(int i=0;i<count;i++){int y=104+58*i;if(i==sel){color(29,87,93);box(45,y-10,858,48);color(94,218,194);box(45,y-10,6,48);}color(244,247,251);text(72,y,4,items[i]);}
    color(148,228,213);text(50,347,3,status);color(205,215,230);char buf[96];if(demo){snprintf(buf,sizeof(buf),"No controller - highlighted action in %us",seconds);text(50,455,3,buf);text(50,483,2,"Reconnect a controller or close the application from Home.");}else{text(50,455,3,"Up / Down: move     Cross: select     Circle: exit");}
    SDL_RenderPresent(r);
}
}
