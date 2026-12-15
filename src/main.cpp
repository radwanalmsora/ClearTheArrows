#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <d2d1.h>
#include <dwrite.h>
#include <xinput.h>
#include <string>
#include <cstdio>
#include <cmath>
#include <ctime>
#include <algorithm>
#if __has_include(<XGameRuntime.h>)
#include <XGameRuntime.h>
#define HAS_GDK 1
#endif
#include "logic.h"
#ifdef _MSC_VER
#pragma comment(lib,"d2d1")
#pragma comment(lib,"dwrite")
#pragma comment(lib,"user32")
#pragma comment(lib,"advapi32")
#pragma comment(lib,"xinput9_1_0")
#endif
using D2D1::Point2F; using D2D1::RectF; using D2D1::ColorF;
struct Save { int level=1,coins=60,hint=3,bomb=1,themes=1,theme=0,day=0; } s;
std::string path(){ const char*p=getenv("LOCALAPPDATA"); return std::string(p?p:".")+"\\ClearTheArrows.sav"; }
void store(){ if(FILE*f=fopen(path().c_str(),"wb")){fwrite(&s,sizeof s,1,f);fclose(f);} }
void load(){ if(FILE*f=fopen(path().c_str(),"rb")){Save t; if(fread(&t,sizeof t,1,f)==1)s=t; fclose(f);} }

const unsigned BG[4]={0xEFF0F2,0xFBF3E4,0xE6F6EE,0xFCECEF};
const unsigned PAL[4][5]={{0x12A8F0,0xF02FB0,0xF5A300,0x8B2CF0,0x1446E0},{0xD9480F,0x0B7285,0x9C36B5,0x5C940D,0xC2255C},
 {0x087F5B,0x1971C2,0x6741D9,0xE67700,0xC92A2A},{0xD6336C,0x7048E8,0x0C8599,0xE8590C,0x364FC7}};
const wchar_t*NAMES[4]={L"Classic",L"Cream",L"Mint",L"Rose"};
enum {PLAY,SHOP,WIN,MENU,PRIVACY} screen=MENU, from=MENU;
int won=0;
Level lv(1); int hearts=3,hinted=-1,flying=-1,bad=-1; float flyT=0,badT=0,now=0; bool bombMode=false;
D2D1_POINT_2F cur{800,450}; bool pad=false;
ID2D1Factory*fac; IDWriteFactory*dw; ID2D1HwndRenderTarget*rt; ID2D1SolidColorBrush*br; ID2D1StrokeStyle*cap;
float scale=1,ox=0,oy=0;

void start(){ lv=Level(s.level); hearts=3; hinted=flying=bad=-1; bombMode=false; screen=PLAY; store(); }
void color(unsigned c,float a=1){ br->SetColor(ColorF(c,a)); }
void text(const std::wstring&t,float x,float y,float w,float size,unsigned c=0x3A2A20){
  IDWriteTextFormat*f; dw->CreateTextFormat(L"Segoe UI",0,DWRITE_FONT_WEIGHT_BOLD,DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,size,L"en-us",&f);
  f->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER); f->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
  color(c); rt->DrawText(t.c_str(),(UINT32)t.size(),f,RectF(x,y,x+w,y+size*2),br); f->Release(); }
void line(D2D1_POINT_2F a,D2D1_POINT_2F b,unsigned c,float w,float al=1){ color(c,al); rt->DrawLine(a,b,br,w,cap); }
void dot(D2D1_POINT_2F p,float r,unsigned c,float al=1){ color(c,al); rt->FillEllipse(D2D1::Ellipse(p,r,r),br); }
float cellR(){ return 390.f/(lv.R*1.75f+1); }
D2D1_POINT_2F pos(Cell c){ float z=cellR(); return Point2F(620+z*1.732f*(c.first+c.second*.5f),450+z*1.5f*c.second); }

void drawArrow(int i,float shift,float shake){
  Arrow&A=lv.a[i]; std::vector<Cell> p=A.c; while(p.size()<A.c.size()+30) p.push_back(Level::add(p.back(),A.d));
  auto at=[&](float u){ int k=std::min((int)u,(int)p.size()-2); float f=u-k; auto a=pos(p[k]),b=pos(p[k+1]); return Point2F(a.x+(b.x-a.x)*f+shake,a.y+(b.y-a.y)*f); };
  float end=shift+A.c.size()-1, z=cellR(); unsigned c=i==bad?0xFF2233:PAL[s.theme][i%5];
  for(float u=shift;u<end-.01f;){ float v=std::min(end,std::floor(u)+1); float t=(v-shift)/(end-shift);  // comet: thin tail, thick head
    line(at(u),at(v),c,z*.8f,i==hinted?.3f+.3f*std::sin(now*8):.12f); line(at(u),at(v),c,z*(.14f+.22f*t)); u=v; }
  auto h=at(end), b=at(end-.3f); float dx=h.x-b.x,dy=h.y-b.y,n=std::sqrt(dx*dx+dy*dy); dx/=n; dy/=n;
  auto tip=Point2F(h.x+dx*z*.55f,h.y+dy*z*.55f);
  for(float side:{-1.f,1.f}) line(tip,Point2F(h.x-dx*z*.1f-dy*side*z*.45f,h.y-dy*z*.1f+dx*side*z*.45f),c,z*.24f);
  dot(h,z*.2f,0xFFFFFF);
}
void art(float cx,float cy,float r){  // 10 drawings x 10 colour sets = a different picture per level
  const unsigned M[10]={0xF08C00,0x1C7ED6,0xE64980,0xE03131,0x7048E8,0x2F9E44,0xA0522D,0x0CA678,0xD9480F,0x5C7CFA};
  const unsigned S[10]={0xBDE0FE,0xFFE8A3,0xD3F9D8,0xFFD6E0,0xE5DBFF,0xC5F6FA,0xFFE3C2,0xE9ECEF,0xFFF3BF,0xD0EBFF};
  int k=(s.level-1)%10, v=(s.level-1)/10; unsigned m=M[(k+v)%10], n=M[(k+v+4)%10], d=0x2B2B2B, w=0xFFFFFF;
  auto P=[&](float x,float y){ return Point2F(cx+x*r,cy+y*r); };
  auto E=[&](float x,float y,float a,float b,unsigned c){ color(c); rt->FillEllipse(D2D1::Ellipse(P(x,y),a*r,b*r),br); };
  auto Q=[&](float x,float y,float x2,float y2,unsigned c){ color(c); rt->FillRectangle(RectF(cx+x*r,cy+y*r,cx+x2*r,cy+y2*r),br); };
  auto T=[&](float x1,float y1,float x2,float y2,float x3,float y3,unsigned c){ ID2D1PathGeometry*g; fac->CreatePathGeometry(&g); ID2D1GeometrySink*q; g->Open(&q);
    q->BeginFigure(P(x1,y1),D2D1_FIGURE_BEGIN_FILLED); q->AddLine(P(x2,y2)); q->AddLine(P(x3,y3)); q->EndFigure(D2D1_FIGURE_END_CLOSED); q->Close();
    color(c); rt->FillGeometry(g,br); q->Release(); g->Release(); };
  E(0,0,1,1,S[v]);
  switch(k){
  case 0: T(-.6f,-.1f,-.5f,-.75f,-.1f,-.4f,m); T(.6f,-.1f,.5f,-.75f,.1f,-.4f,m); E(0,.08f,.62f,.55f,m);
    E(-.24f,-.04f,.1f,.14f,d); E(.24f,-.04f,.1f,.14f,d); T(-.08f,.18f,.08f,.18f,0,.27f,d); E(0,.42f,.18f,.08f,w); break;
  case 1: T(.3f,0,.8f,-.4f,.8f,.4f,n); E(-.1f,0,.58f,.4f,m); T(-.2f,-.35f,.2f,-.65f,.25f,-.3f,n); E(-.4f,-.08f,.11f,.11f,w); E(-.42f,-.08f,.05f,.05f,d); break;
  case 2: Q(-.04f,0,.04f,.8f,0x2F9E44); E(.22f,.5f,.22f,.09f,0x40C057); for(int i=0;i<8;i++) E(.36f*std::cos(i*.785f),-.2f+.36f*std::sin(i*.785f),.2f,.2f,m); E(0,-.2f,.24f,.24f,0xFFD43B); break;
  case 3: Q(-.5f,-.1f,.5f,.65f,m); T(-.68f,-.1f,0,-.72f,.68f,-.1f,n); Q(-.13f,.25f,.13f,.65f,d); Q(-.4f,.08f,-.2f,.28f,w); Q(.2f,.08f,.4f,.28f,w); break;
  case 4: E(0,.62f,.85f,.18f,0x339AF0); Q(-.03f,-.7f,.03f,.3f,d); T(.06f,-.68f,.06f,.2f,.62f,.2f,m); T(-.06f,-.5f,-.06f,.2f,-.5f,.2f,w); T(-.7f,.3f,-.4f,.62f,-.4f,.3f,n); Q(-.4f,.3f,.4f,.62f,n); T(.7f,.3f,.4f,.62f,.4f,.3f,n); break;
  case 5: Q(-.1f,.2f,.1f,.75f,0x8B5A2B); T(-.6f,.35f,0,-.3f,.6f,.35f,0x2B8A3E); T(-.5f,0,0,-.55f,.5f,0,0x37B24D); T(-.4f,-.3f,0,-.8f,.4f,-.3f,0x51CF66); E(-.18f,.14f,.07f,.07f,m); E(.2f,-.1f,.07f,.07f,n); break;
  case 6: T(-.55f,-.3f,-.45f,-.75f,-.1f,-.45f,m); T(.55f,-.3f,.45f,-.75f,.1f,-.45f,m); E(0,.05f,.56f,.68f,m); E(0,.35f,.34f,.32f,w);
    E(-.23f,-.2f,.22f,.22f,w); E(.23f,-.2f,.22f,.22f,w); E(-.23f,-.2f,.09f,.09f,d); E(.23f,-.2f,.09f,.09f,d); T(-.09f,-.03f,.09f,-.03f,0,.14f,0xFAB005); break;
  case 7: E(-.36f,-.24f,.38f,.34f,m); E(.36f,-.24f,.38f,.34f,m); E(-.3f,.32f,.28f,.26f,n); E(.3f,.32f,.28f,.26f,n); E(0,.02f,.08f,.5f,d); E(-.38f,-.26f,.12f,.12f,w); E(.38f,-.26f,.12f,.12f,w); break;
  case 8: E(-.2f,.12f,.42f,.55f,m); E(.2f,.12f,.42f,.55f,m); Q(-.03f,-.68f,.04f,-.32f,0x8B5A2B); E(.22f,-.55f,.2f,.1f,0x40C057); E(-.3f,-.08f,.09f,.15f,w); break;
  default: E(.45f,-.45f,.18f,.18f,0xFFD43B); T(-.85f,.5f,-.25f,-.45f,.35f,.5f,m); T(-.2f,.5f,.35f,-.2f,.85f,.5f,n); T(-.43f,-.17f,-.25f,-.45f,-.07f,-.17f,w); Q(-.85f,.5f,.85f,.65f,0x37B24D);
  }
}
struct Btn { D2D1_RECT_F r; std::wstring t; int id; };
std::vector<Btn> buttons(){
  std::vector<Btn> b; auto add=[&](float x,float y,float w,std::wstring t,int id){ b.push_back({RectF(x,y,x+w,y+84),t,id}); };
  if(screen==MENU){ add(600,520,400,L"Play  -  Level "+std::to_wstring(s.level),7); add(600,620,400,L"Gift Store",4); add(600,720,400,L"Privacy Policy",8); }
  if(screen==PRIVACY) add(640,720,320,L"Back",9);
  if(screen==PLAY){ add(1200,700,320,L"Main Menu",9); add(1200,260,320,L"Hint  x"+std::to_wstring(s.hint),1); add(1200,370,320,(bombMode?L"Pick a comet":L"Bomb  x"+std::to_wstring(s.bomb)),2);
    add(1200,480,320,L"Restart",3); add(1200,590,320,L"Store",4); }
  if(screen==WIN) add(640,760,320,s.level<100?L"Next level":L"Play again",5);
  if(screen==SHOP){ add(300,190,480,L"Hint  -  30",10); add(820,190,480,L"Extra heart (this level)  -  50",11);
    add(300,300,480,L"Bomb  -  80",12); add(820,300,480,s.day==int(time(0)/86400)?L"Gift: come back tomorrow":L"Free daily gift",13);
    for(int k=0;k<4;k++) add(300+k%2*520,450+k/2*110,480,NAMES[k]+std::wstring(s.theme==k?L"  (on)":s.themes>>k&1?L"  (owned)":L"  -  200"),20+k);
    add(640,720,320,L"Back",6); }
  return b;
}
bool pay(int n){ if(s.coins<n) return false; s.coins-=n; return true; }
void press(int id){
  if(id==1&&s.hint&&hinted<0) for(int i=0;i<(int)lv.a.size();i++) if(!lv.a[i].gone&&lv.clear(i)){hinted=i;s.hint--;break;}
  if(id==2) bombMode=!bombMode&&s.bomb>0;
  if(id==3) start(); if(id==4){ from=screen; screen=SHOP; } if(id==6) screen=from;
  if(id==7) screen=PLAY; if(id==8) screen=PRIVACY; if(id==9) screen=MENU;
  if(id==5){ s.level=s.level%100+1; start(); }
  if(id==10&&pay(30)) s.hint++; if(id==11&&pay(50)) hearts++; if(id==12&&pay(80)) s.bomb++;
  if(id==13&&s.day!=int(time(0)/86400)){ s.day=int(time(0)/86400); s.coins+=40; s.hint++; }
  if(id>=20){ int k=id-20; if(!(s.themes>>k&1)&&pay(200)) s.themes|=1<<k; if(s.themes>>k&1) s.theme=k; }
  store();
}
void click(D2D1_POINT_2F m){
  if(flying>=0) return;
  for(auto&b:buttons()) if(m.x>b.r.left&&m.x<b.r.right&&m.y>b.r.top&&m.y<b.r.bottom){ press(b.id); return; }
  if(screen!=PLAY) return;
  int best=-1; float bd=cellR()*cellR();
  for(auto&o:lv.occ){ auto p=pos(o.first); float d=(p.x-m.x)*(p.x-m.x)+(p.y-m.y)*(p.y-m.y); if(d<bd){bd=d;best=o.second;} }
  if(best<0) return;
  if(bombMode||lv.clear(best)){ if(bombMode){s.bomb--;bombMode=false;} lv.remove(best); flying=best; flyT=0; hinted=-1; store(); }
  else { bad=best; badT=.4f; if(--hearts<=0) start(); }
}
void frame(float dt){
  now+=dt; if(badT>0&&(badT-=dt)<=0) bad=-1;
  if(flying>=0&&(flyT+=dt)>.6f){ flying=-1; if(!lv.left()){ won=20+5*hearts; s.coins+=won; screen=WIN; store(); } }
  XINPUT_STATE x{}; static bool wasA=false;
  if(!XInputGetState(0,&x)){ auto&g=x.Gamepad;
    auto axis=[](int v){ return std::abs(v)<8000?0.f:v/32768.f; };
    float dx=axis(g.sThumbLX)+!!(g.wButtons&XINPUT_GAMEPAD_DPAD_RIGHT)-!!(g.wButtons&XINPUT_GAMEPAD_DPAD_LEFT);
    float dy=-axis(g.sThumbLY)+!!(g.wButtons&XINPUT_GAMEPAD_DPAD_DOWN)-!!(g.wButtons&XINPUT_GAMEPAD_DPAD_UP);
    if(dx||dy) pad=true;
    cur.x=std::clamp(cur.x+dx*700*dt,0.f,1600.f); cur.y=std::clamp(cur.y+dy*700*dt,0.f,900.f);
    bool A=g.wButtons&XINPUT_GAMEPAD_A; if(A&&!wasA){pad=true;click(cur);} wasA=A; }
  RECT rc; GetClientRect(rt->GetHwnd(),&rc); float W=rc.right,H=rc.bottom;
  rt->Resize(D2D1::SizeU(rc.right,rc.bottom)); scale=std::min(W/1600,H/900); ox=(W-1600*scale)/2; oy=(H-900*scale)/2;
  rt->BeginDraw(); rt->SetTransform(D2D1::Matrix3x2F::Scale(scale,scale)*D2D1::Matrix3x2F::Translation(ox,oy));
  rt->Clear(ColorF(BG[s.theme]));
    text(L"LEVEL "+std::to_wstring(s.level),40,20,300,40); text(L"Coins "+std::to_wstring(s.coins),1220,20,340,40,0x9A5B00);
  if(screen==PLAY){
    for(int k=0;k<hearts;k++) dot(Point2F(560.f+k*50,35),16,0xFF5DA2);
    art(620,450,cellR()*lv.R*1.6f);
    float cover=lv.left()/(float)lv.a.size();
    for(int q=-lv.R;q<=lv.R;q++) for(int r=-lv.R;r<=lv.R;r++) if(lv.in({q,r})) dot(pos({q,r}),cellR(),0xFFFFFF,lv.occ.count({q,r})?1.f:cover);
    for(int q=-lv.R;q<=lv.R;q++) for(int r=-lv.R;r<=lv.R;r++) if(lv.in({q,r})) dot(pos({q,r}),3,0x000000,.12f);
    for(int i=0;i<(int)lv.a.size();i++) if(!lv.a[i].gone) drawArrow(i,0,i==bad?std::sin(now*60)*6:0);
    if(flying>=0) drawArrow(flying,flyT*flyT*70,0);
  }
  if(screen==WIN){ text(L"Picture revealed!",400,60,800,52); art(800,450,290); }
  if(screen==SHOP) text(L"GIFT STORE",500,70,600,56);
  if(screen==WIN) text(L"+"+std::to_wstring(won)+L" coins",600,130,400,34,0x9A5B00);
  if(screen==MENU){ for(int i=0;i<6;i++){ auto at=[&](int k){ float a=6.2832f*i/6+k*.09f+now*.4f, r=25+k*9.f; return Point2F(800+r*std::cos(a),230+r*std::sin(a)); };
      for(int k=0;k<12;k++) line(at(k),at(k+1),PAL[s.theme][i%5],4+k*1.6f); dot(at(12),17,PAL[s.theme][i%5]); dot(at(12),5,0xFFFFFF); }
    text(L"CLEAR THE ARROWS",300,385,1000,72);
    text(L"Developer: Radwan Almsora   |   retwan.tech@gmail.com",300,830,1000,22); }
  if(screen==PRIVACY){ const wchar_t*P[]={L"Clear the Arrows does not collect, store on servers, or share any personal data.",
      L"Your level, coins, items and themes are saved only on your device.",
      L"The game has no ads, no analytics, no accounts and no real-money purchases.",
      L"Microsoft Store and Gaming Services follow Microsoft's own privacy statement.",
      L"Deleting the file ClearTheArrows.sav in %LOCALAPPDATA% erases your progress.",
      L"Developer: Radwan Almsora   -   Contact: retwan.tech@gmail.com"};
    text(L"Privacy Policy",300,80,1000,52); for(int i=0;i<6;i++) text(P[i],50,210+i*75.f,1500,28); }
  for(auto&b:buttons()){ color(0xFFFFFF); rt->FillRoundedRectangle(D2D1::RoundedRect(b.r,24,24),br);
    color(PAL[s.theme][0]); rt->DrawRoundedRectangle(D2D1::RoundedRect(b.r,24,24),br,3); text(b.t,b.r.left,b.r.top+12,b.r.right-b.r.left,30); }
  if(pad){ dot(cur,14,0xFFFFFF,.8f); dot(cur,6,0x000000); }
  rt->EndDraw();
}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
  if(m==WM_LBUTTONDOWN){ pad=false; click(Point2F((GET_X_LPARAM(l)-ox)/scale,(GET_Y_LPARAM(l)-oy)/scale)); return 0; }
  if(m==WM_DESTROY){ PostQuitMessage(0); return 0; }
  return DefWindowProcW(h,m,w,l);
}
int WINAPI WinMain(HINSTANCE hi,HINSTANCE,LPSTR,int){
#ifdef HAS_GDK
  bool gdk=SUCCEEDED(XGameRuntimeInitialize());  // the offline game still runs if this fails
#endif
  SetProcessDPIAware();
  WNDCLASSW wc{}; wc.lpfnWndProc=proc; wc.hInstance=hi; wc.lpszClassName=L"cta"; wc.hCursor=LoadCursor(0,IDC_ARROW); RegisterClassW(&wc);
  HWND h=CreateWindowW(L"cta",L"Clear the Arrows",WS_OVERLAPPEDWINDOW|WS_VISIBLE,0,0,1280,760,0,0,hi,0); ShowWindow(h,SW_MAXIMIZE);
  D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,&fac);
  DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),(IUnknown**)&dw);
  auto props=D2D1::RenderTargetProperties(); props.dpiX=props.dpiY=96;
  if(FAILED(fac->CreateHwndRenderTarget(props,D2D1::HwndRenderTargetProperties(h,D2D1::SizeU(1280,720)),&rt))) return 1;
  rt->CreateSolidColorBrush(ColorF(0xFFFFFF),&br);
  fac->CreateStrokeStyle(D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND,D2D1_CAP_STYLE_ROUND),0,0,&cap);
  load(); start(); screen=MENU;
  MSG msg{}; ULONGLONG last=GetTickCount64();
  while(msg.message!=WM_QUIT){
    if(PeekMessageW(&msg,0,0,0,PM_REMOVE)){ TranslateMessage(&msg); DispatchMessageW(&msg); continue; }
    ULONGLONG t=GetTickCount64(); frame(std::min((t-last)/1000.f,.05f)); last=t; Sleep(1);
  }
#ifdef HAS_GDK
  if(gdk) XGameRuntimeUninitialize();
#endif
  return 0;
}
