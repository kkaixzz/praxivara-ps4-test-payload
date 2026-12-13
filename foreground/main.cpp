// A regular foreground application. No raw bootstrap, injection, jailbreak code,
// privilege changes, listener, controller takeover, or console-to-network writes.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <orbis/libkernel.h>
#include <orbis/Pad.h>
#include <orbis/_types/sysmodule.h>
#if defined(PX_STATVFS) && __has_include(<sys/statvfs.h>)
#include <sys/statvfs.h>
#define PX_HAVE_SPACE 1
#endif
#include "display.hpp"
#include "menu.hpp"

// Known SDK imports have typed fallbacks if a named export is not visible.
// Foreground-user and NetCtl queries are optional: never call a missing export.
extern "C" int loadInternal(uint32_t) asm("sceSysmoduleLoadModuleInternal");
extern "C" int initUser(const void *) asm("sceUserServiceInitialize");
extern "C" int initialUser(int *) asm("sceUserServiceGetInitialUser");
using QueryUser=int(*)(int*);
static int logfd=-1, pad=-1; static bool padInitialized=false, modulesTried=false, netReady=false;
static char statusLine[190]="Ready";
static const char *const options[]={"System info","Test notification","Write test file","Exit"};
static const char *const LOG="/data/praxivara-launcher.log", *const MARK="/data/praxivara-launcher-test.txt";
static const uint64_t SECOND=1000000, DWELL=8*SECOND, RETRY=30*SECOND;

static int popup(const char *s){OrbisNotificationRequest n={};n.type=NotificationRequest;n.targetId=-1;n.useIconImageUri=1;snprintf(n.iconUri,sizeof n.iconUri,"cxml://psnotification/tex_icon_system");snprintf(n.message,sizeof n.message,"%s",s);return sceKernelSendNotificationRequest(0,&n,sizeof n,0);}
static int writeAll(int fd,const char *s,size_t n){while(n){ssize_t k=write(fd,s,n);if(k<0&&errno==EINTR)continue;if(k<=0)return k<0?errno:EIO;s+=k;n-=(size_t)k;}return 0;}
static void line(const char *fmt,...){if(logfd<0)return;char b[500];int n=snprintf(b,sizeof b,"[%llu ms] ",(unsigned long long)(sceKernelGetProcessTime()/1000));va_list a;va_start(a,fmt);vsnprintf(b+n,sizeof(b)-n-2,fmt,a);va_end(a);strcat(b,"\n");int e=writeAll(logfd,b,strlen(b));if(e){close(logfd);logfd=-1;snprintf(statusLine,sizeof statusLine,"Write log failed: %d",e);popup(statusLine);}}
static void say(const char *s){snprintf(statusLine,sizeof statusLine,"%s",s);int rc=popup(s);line("notification rc=0x%08x: %s",(unsigned)rc,s);if(rc<0)snprintf(statusLine,sizeof statusLine,"Notification failed: 0x%08x",(unsigned)rc);}
static int step(const char *what,int rc){line("%s => %d (0x%08x)",what,rc,(unsigned)rc);if(rc<0){char b[160];snprintf(b,sizeof b,"%s: 0x%08x",what,(unsigned)rc);say(b);}return rc;}
static int module(const char *name,uint32_t id){line("Loading %s",name);return step(name,loadInternal(id));}
// Use only the process's own loaded SDK modules and public symbol names. Pass
// at most the array element count, and clamp the returned count before indexing.
template<class F> static F symbol(const char *name,F fallback){OrbisKernelModule h[256]={};size_t count=0;int rc=sceKernelGetModuleList(h,256,&count);if(rc>=0){if(count>256)count=256;for(size_t i=0;i<count;i++){void *p=nullptr;if(h[i]&&sceKernelDlsym(h[i],name,&p)==0&&p){line("Resolved %s by name",name);return reinterpret_cast<F>(p);}}}line("%s: %s (module list rc=0x%08x)",name,fallback?"using SDK import":"export unavailable",(unsigned)rc);return fallback;}
static decltype(&scePadReadState) readPad=nullptr;static decltype(&scePadClose) closePad=nullptr;
static int openPad(){
    if(!modulesTried){module("load UserService",ORBIS_SYSMODULE_INTERNAL_USER_SERVICE);module("load Pad",ORBIS_SYSMODULE_INTERNAL_PAD);modulesTried=true;line("Initializing UserService");step("sceUserServiceInitialize",initUser(nullptr));}
    int id=-1;auto fg=symbol<QueryUser>("sceUserServiceGetForegroundUser",nullptr);line("Looking up foreground user");int rc=step("foreground user",fg?fg(&id):-ENOSYS);
    if(rc<0||id<0){id=-1;auto initial=symbol<QueryUser>("sceUserServiceGetInitialUser",initialUser);line("Looking up initial user");rc=step("initial user",initial(&id));}line("Selected user ID: %d",id);if(rc<0||id<0){if(rc>=0)step("invalid user ID",-EINVAL);return -1;}
    if(!padInitialized){auto init=symbol("scePadInit",&scePadInit);line("Initializing pad");int p=step("scePadInit",init());padInitialized=p>=0;}
    auto op=symbol("scePadOpen",&scePadOpen);readPad=symbol("scePadReadState",&scePadReadState);closePad=symbol("scePadClose",&scePadClose);line("Opening standard controller for user %d",id);return step("scePadOpen",op(id,ORBIS_PAD_PORT_TYPE_STANDARD,0,nullptr));
}
static void closeController(){if(pad>=0&&closePad)step("scePadClose",closePad(pad));pad=-1;}
static void systemInfo(){OrbisKernelSwVersion v={};v.Size=sizeof v;char fw[36]="unavailable",ip[24]="unavailable",space[32]="not available";
    if(step("firmware query",sceKernelGetSystemSwVersion(&v))>=0){v.VersionString[sizeof(v.VersionString)-1]=0;if(v.VersionString[0])snprintf(fw,sizeof fw,"%s",v.VersionString);else snprintf(fw,sizeof fw,"0x%08x",(unsigned)v.Version);}
    if(!netReady){int m=module("load NetCtl",ORBIS_SYSMODULE_INTERNAL_NETCTL);if(m>=0){auto f=symbol<int(*)()>("sceNetCtlInit",nullptr);if(f)step("sceNetCtlInit",f());netReady=true;}}
    if(netReady){auto f=symbol<int(*)(int,void*)>("sceNetCtlGetInfo",nullptr);alignas(16) unsigned char data[512]={};if(step("local IP query",f?f(14,data):-ENOSYS)>=0){data[15]=0;if(data[0]&&strspn((char*)data,"0123456789.")==strlen((char*)data))snprintf(ip,sizeof ip,"%.15s",(char*)data);}}
#ifdef PX_HAVE_SPACE
    struct statvfs fs={};if(statvfs("/data",&fs)==0){unsigned long long unit=fs.f_frsize?fs.f_frsize:fs.f_bsize;if(unit)snprintf(space,sizeof space,"%.0f MiB",(double)fs.f_bavail*unit/1048576.0);}else step("/data free space",-errno);
#endif
    char b[150];snprintf(b,sizeof b,"Firmware: %s\nLocal IP: %s\n/data free: %s",fw,ip,space);say(b);
}
static void marker(){const char msg[]="Test from praxivara\n";int fd=open(MARK,O_WRONLY|O_CREAT|O_EXCL,0644);if(fd<0){if(errno==EEXIST)say("Test file already exists - left unchanged");else step("create test file",-errno);return;}int e=writeAll(fd,msg,sizeof msg-1);if(close(fd)<0&&!e)e=errno;if(e)step("write test file",-e);else say("Wrote /data/praxivara-launcher-test.txt");}
static bool runItem(int i){line("Selected %s",options[i]);switch(i){case Menu::Info:systemInfo();break;case Menu::Notify:say("Test from praxivara");break;case Menu::Marker:marker();break;case Menu::Exit:return false;}return true;}
static void sdlFail(const char *name){char b[140];snprintf(b,sizeof b,"%s: -1 %.85s",name,SDL_GetError());say(b);}
static bool beginVideo(){SDL_SetMainReady();line("Initializing SDL video");int v=SDL_Init(SDL_INIT_VIDEO);line("SDL_Init rc=%d",v);if(v!=0){sdlFail("SDL video");return false;}ui::win=SDL_CreateWindow("Praxivara Launcher",SDL_WINDOWPOS_UNDEFINED,SDL_WINDOWPOS_UNDEFINED,1920,1080,SDL_WINDOW_SHOWN);line("SDL_CreateWindow %s",ui::win?"OK":"failed");if(!ui::win){sdlFail("Create window");return false;}ui::r=SDL_CreateRenderer(ui::win,-1,SDL_RENDERER_SOFTWARE);line("SDL_CreateRenderer %s",ui::r?"OK":"failed");if(!ui::r){sdlFail("Create renderer");return false;}int rc=SDL_RenderSetLogicalSize(ui::r,960,540);line("logical size rc=%d",rc);if(rc){sdlFail("Logical size");return false;}return true;}
static void highlight(const Menu &m,bool video){line("Highlight: %s",options[m.selected]);if(!video){char b[96];snprintf(b,sizeof b,"Praxivara Launcher: %s",options[m.selected]);int rc=popup(b);line("Menu popup rc=0x%08x",(unsigned)rc);}}
int main(){
    int first=popup("Praxivara Launcher starting"); // First application action, before logging, video or pad.
    logfd=open(LOG,O_WRONLY|O_CREAT|O_APPEND,0644);if(logfd<0){int e=errno;step("open /data/praxivara-launcher.log",-e);}line("--- Praxivara Launcher 1.2 ---");step("startup popup",first);
    Menu menu;bool video=beginVideo(),running=true,demo=false,firstRead=true;pad=openPad();uint32_t last=0;uint64_t now=sceKernelGetProcessTime(),deadline=now+DWELL,retry=now+RETRY;
    auto fallback=[&](){if(!demo){demo=true;menu.beginDemo();deadline=sceKernelGetProcessTime()+DWELL;say("Controller unavailable - timed menu, 8 seconds per item");highlight(menu,video);}};
    if(pad<0)fallback();else highlight(menu,video);
    while(running){now=sceKernelGetProcessTime();if(video){SDL_Event e;while(SDL_PollEvent(&e))if(e.type==SDL_QUIT){line("System requested exit");running=false;}}if(!running)break;
        if(pad<0&&now>=retry){retry=now+RETRY;pad=openPad();firstRead=true;last=0;}
        if(pad>=0){OrbisPadData data={};int rc=readPad(pad,&data);if(firstRead||rc<0)step("scePadReadState",rc);firstRead=false;
            if(rc<0){closeController();retry=now+RETRY;fallback();}else if(!data.connected){if(!demo)step("pad disconnected",-ENODEV);last=0;fallback();}else{if(demo){demo=false;say("Controller ready");highlight(menu,video);}uint32_t pressed=data.buttons&~last;last=data.buttons;
                for(unsigned j=0;j<32;j++)if(pressed&(1u<<j)){const char *name=(1u<<j)==ORBIS_PAD_BUTTON_UP?"Up":(1u<<j)==ORBIS_PAD_BUTTON_DOWN?"Down":(1u<<j)==ORBIS_PAD_BUTTON_CROSS?"Cross":(1u<<j)==ORBIS_PAD_BUTTON_CIRCLE?"Circle":"other";line("Button %s mask=0x%08x",name,1u<<j);}
                if(pressed&ORBIS_PAD_BUTTON_CIRCLE){line("Circle: exit requested");running=false;}else if(pressed&ORBIS_PAD_BUTTON_UP){menu.move(-1);highlight(menu,video);}else if(pressed&ORBIS_PAD_BUTTON_DOWN){menu.move(1);highlight(menu,video);}else if(pressed&ORBIS_PAD_BUTTON_CROSS)running=runItem(menu.selected);
            }}
        if(running&&demo&&now>=deadline){line("Timed action");runItem(menu.selected);menu.advanceDemo();deadline=sceKernelGetProcessTime()+DWELL;highlight(menu,video);}
        if(running&&video){unsigned left=deadline>now?(unsigned)((deadline-now+SECOND-1)/SECOND):0;ui::draw(options,Menu::Count,menu.selected,demo,left,statusLine);}sceKernelUsleep(33000);
    }
    line("Exit requested; cleaning up");closeController();if(ui::r)SDL_DestroyRenderer(ui::r);if(ui::win)SDL_DestroyWindow(ui::win);SDL_Quit();say("Praxivara Launcher closed");line("Exit complete");if(logfd>=0)close(logfd);return 0;
}
