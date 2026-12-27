// Pointora (imleç değiştirici) - tek dosyalık yerel Windows programı.
// Arka planda çalışmaz: imleç dosyalarını üretir, Windows'a tanıtır, kapanabilir.
#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <shlobj.h>
#include <objidl.h>
#include <dwmapi.h>
#include <algorithm>
#include <string>
#include <vector>
#include <cmath>
#include <cwchar>
using std::min; using std::max;
#include <gdiplus.h>
using namespace Gdiplus;
typedef std::vector<BYTE> Bytes;

// ---------------------------------------------------------------- roller
enum Role { ARROW, HELP, WORKING, WAITING, CROSS, IBEAM, PEN, NO, NS, WE, NWSE, NESW, ALL, UP, HAND, PIN, PERSON, ROLE_N };
struct RoleInfo { const wchar_t *reg, *aero; float hx, hy; };
static const RoleInfo ROLES[ROLE_N] = {
  {L"Arrow",L"aero_arrow.cur",0,0},{L"Help",L"aero_helpsel.cur",0,0},{L"AppStarting",L"aero_working.ani",0,0},
  {L"Wait",L"aero_busy.ani",16,16},{L"Crosshair",L"",16,16},{L"IBeam",L"",16,16},{L"NWPen",L"aero_pen.cur",2.5f,2.5f},
  {L"No",L"aero_unavail.cur",16,16},{L"SizeNS",L"aero_ns.cur",16,16},{L"SizeWE",L"aero_ew.cur",16,16},
  {L"SizeNWSE",L"aero_nwse.cur",16,16},{L"SizeNESW",L"aero_nesw.cur",16,16},{L"SizeAll",L"aero_move.cur",16,16},
  {L"UpArrow",L"aero_up.cur",16,2},{L"Hand",L"aero_link.cur",12,2.5f},{L"Pin",L"aero_pin.cur",0,0},{L"Person",L"aero_person.cur",0,0}};

enum Shape { CLASSIC, ROUND, PLANE, PIXEL, SLIM, DROP, SHAPE_N };
enum Anim { STILL, PULSE, FLOW, RAINBOW, SHINE, ANIM_N };   // ok hareketi; kareleri .ani dosyasından Windows oynatır
enum Cat { SADE, RENKLI, HAREKETLI, BENIM, CAT_N };
struct Style { const wchar_t *name; int shape; DWORD c1, c2, edge; bool glow; int cat, anim; };   // 0xRRGGBB
static const Style PRESETS[] = {   // sıra kayıtlı seçimde kullanılır: yeni stili sona ekle
  {L"Gece",       CLASSIC, 0x16181D,0x16181D,0xFFFFFF,false,SADE},
  {L"Kar",        ROUND,   0xFFFFFF,0xFFFFFF,0x23262E,false,SADE},
  {L"Lav",        PLANE,   0xFFC21A,0xF0280F,0x3A0B06,false,RENKLI},
  {L"Okyanus",    ROUND,   0x35E0D0,0x1457E6,0xFFFFFF,false,RENKLI},
  {L"Neon",       PLANE,   0x0B1020,0x0B1020,0x2BF5FF,true ,RENKLI},
  {L"Menekşe",    CLASSIC, 0xFF7AC8,0x6A2BE8,0xFFFFFF,false,RENKLI},
  {L"Orman",      ROUND,   0xA6E34B,0x12804A,0x0C2B1B,false,RENKLI},
  {L"Piksel",     PIXEL,   0xFFFFFF,0xFFFFFF,0x111111,false,SADE},
  {L"Kömür",      ROUND,   0x2B2F38,0x2B2F38,0xFFFFFF,false,SADE},
  {L"İnce",       SLIM,    0xFFFFFF,0xFFFFFF,0x111318,false,SADE},
  {L"Damla",      DROP,    0x16181D,0x16181D,0xFFFFFF,false,SADE},
  {L"Kum",        PLANE,   0xF6EAD0,0xD9BE8A,0x4A3B22,false,SADE},
  {L"Gümüş",      CLASSIC, 0xFFFFFF,0x9AA3B1,0x2A2E37,false,SADE},
  {L"Gün Batımı", DROP,    0xFFB347,0xE8336D,0xFFFFFF,false,RENKLI},
  {L"Buz",        SLIM,    0xE6FBFF,0x3FA9F0,0x0E3557,false,RENKLI},
  {L"Şeker",      PIXEL,   0xFF9AD5,0x7C5CFF,0x2A1240,false,RENKLI},
  {L"Gökkuşağı",  ROUND,   0xFF4D4D,0x5B6CFF,0xFFFFFF,false,HAREKETLI,RAINBOW},
  {L"Nabız",      PLANE,   0x14161F,0x14161F,0xFF3D6E,true ,HAREKETLI,PULSE},
  {L"Aurora",     CLASSIC, 0x3DF5B0,0x7A3CFF,0x0B1030,false,HAREKETLI,FLOW},
  {L"Altın",      ROUND,   0xFFD257,0xC07F0C,0x4A2F05,false,HAREKETLI,SHINE},
  {L"Kor",        PLANE,   0xFFD21F,0xE3260B,0x2E0A04,false,HAREKETLI,FLOW},
  {L"Elektrik",   CLASSIC, 0xF2FAFF,0xBFE3FF,0x2E8BFF,true ,HAREKETLI,PULSE},
  {L"Krom",       DROP,    0xC9D0DB,0x707A8C,0x20242D,false,HAREKETLI,SHINE},
  {L"Disko",      PIXEL,   0xFF4D4D,0x5B6CFF,0x111111,false,HAREKETLI,RAINBOW}};
static const int PRESET_N = sizeof PRESETS/sizeof *PRESETS;
// ---- dil: program İngilizce açılır, Türkçe programın içinden seçilir ve hatırlanır
static int lang=0;   // 0 İngilizce, 1 Türkçe
static const wchar_t* tr(const wchar_t *en, const wchar_t *t) { return lang?t:en; }
static std::wstring fill(const wchar_t *t, const std::wstring &n) { std::wstring s=t; size_t i=s.find(L"%s"); return i==s.npos?s:s.replace(i,2,n); }   // %s yerine ad
static const wchar_t *LANG_NAMES[2] = {L"English",L"Türkçe"};
static const wchar_t *PRESET_EN[] = {   // PRESETS ile aynı sırada
  L"Night",L"Snow",L"Lava",L"Ocean",L"Neon",L"Violet",L"Forest",L"Pixel",L"Charcoal",L"Slim",L"Drop",L"Sand",L"Silver",L"Sunset",L"Ice",L"Candy",
  L"Rainbow",L"Pulse",L"Aurora",L"Gold",L"Ember",L"Electric",L"Chrome",L"Disco"};
static_assert(sizeof PRESET_EN/sizeof *PRESET_EN==sizeof PRESETS/sizeof *PRESETS,"her stilin Ingilizce adi olmali");
static const wchar_t *CAT_NAMES[2][CAT_N] = {{L"Simple",L"Colorful",L"Animated",L"Mine"},{L"Sade",L"Renkli",L"Hareketli",L"Benim"}};
static const wchar_t *ANIM_NAMES[2][ANIM_N] = {{L"None",L"Pulse",L"Flow",L"Rainbow",L"Shine"},{L"Yok",L"Nabız",L"Akış",L"Gökkuşağı",L"Işık geçişi"}};
static const wchar_t *SHAPE_NAMES[2][SHAPE_N] = {{L"Classic",L"Round",L"Wing",L"Pixel",L"Slim",L"Drop"},{L"Klasik",L"Yuvarlak",L"Kanat",L"Piksel",L"İnce",L"Damla"}};
static const int SIZES[4] = {32,48,64,96};
static const wchar_t *SIZE_NAMES[2][4] = {{L"Small",L"Medium",L"Large",L"Huge"},{L"Küçük",L"Orta",L"Büyük",L"Dev"}};
static const int FRAMES = 12, ARROW_FRAMES = 16;
static int frameCount(int role, const Style &s) { return role==WAITING||role==WORKING?FRAMES:role==ARROW&&s.anim?ARROW_FRAMES:1; }

static Color rgb(DWORD c, BYTE a=255) { return Color(a,(c>>16)&255,(c>>8)&255,c&255); }
static DWORD lerp(DWORD a, DWORD b, float t) { DWORD o=0; for(int sh:{16,8,0}){ int x=(a>>sh)&255,y=(b>>sh)&255; o|=(DWORD)(BYTE)(x+(y-x)*t)<<sh; } return o; }
static float frac(float x) { return x-floorf(x); }
static float beat(float ph) { return .5f-.5f*cosf(ph*6.2831853f); }
// Dolgunun t noktasındaki (0 sol üst, 1 sağ alt) rengi; ph: döngünün neresinde (0..1), 0 ve 1 aynı kare
static DWORD tone(const Style &s, float t, float ph) {
  if(s.anim==FLOW) { DWORD b=s.c1==s.c2?lerp(s.c1,s.edge,.55f):s.c2; return lerp(s.c1,b,1-fabsf(1-2*frac(t-ph))); }
  if(s.anim==RAINBOW) { float h=frac(t*.6f-ph)*6; auto ch=[&](float k){ float d=fabsf(frac((h+k)/6)*6-3)-1; return (DWORD)(70+185*max(0.f,min(1.f,d))); }; return ch(0)<<16|ch(4)<<8|ch(2); }
  DWORD c=lerp(s.c1,s.c2,t);
  if(s.anim==SHINE) { float d=(t-(ph*2.6f-.4f))/.13f; return lerp(c,0xFFFFFF,.9f*expf(-d*d)); }   // bant geçer, sonra dinlenir
  if(s.anim==PULSE&&s.shape==PIXEL) return lerp(c,s.edge,.6f*beat(ph));
  return c;
}
static void setTones(LinearGradientBrush &b, const Style &s, float ph) {
  if(!s.anim) return; const int N=33; Color c[N]; REAL p[N]; for(int i=0;i<N;i++){ p[i]=i/(REAL)(N-1); c[i]=rgb(tone(s,p[i],ph)); } b.SetInterpolationColors(c,p,N);
}

// ---------------------------------------------------------------- çizim (32x32 birimlik alan)
struct Part { GraphicsPath *p; bool line; float w; };   // w: çizgi kalınlığı ya da köşe yuvarlama
struct Parts : std::vector<Part> {
  GraphicsPath* poly(std::vector<PointF> pts, float round=0) {
    auto *g=new GraphicsPath(FillModeWinding); g->AddPolygon(pts.data(),(INT)pts.size()); push_back({g,false,round}); return g; }
  GraphicsPath* rrect(float x,float y,float w,float h,float r) {
    auto *g=new GraphicsPath(FillModeWinding); float d=2*r;
    g->AddArc(x,y,d,d,180,90); g->AddArc(x+w-d,y,d,d,270,90); g->AddArc(x+w-d,y+h-d,d,d,0,90); g->AddArc(x,y+h-d,d,d,90,90);
    g->CloseFigure(); push_back({g,false,0}); return g; }
  GraphicsPath* line(std::vector<PointF> pts, float w) {
    auto *g=new GraphicsPath(); g->AddLines(pts.data(),(INT)pts.size()); push_back({g,true,w}); return g; }
  GraphicsPath* arc(float cx,float cy,float r,float a,float s,float w) {
    auto *g=new GraphicsPath(); if(s>=360) g->AddEllipse(cx-r,cy-r,2*r,2*r); else g->AddArc(cx-r,cy-r,2*r,2*r,a,s); push_back({g,true,w}); return g; }
  ~Parts(){ for(auto &x:*this) delete x.p; }
};

static const char *PIXEL_ARROW[] = {"B","BB","BFB","BFFB","BFFFB","BFFFFB","BFFFFFB","BFFFFFFB","BFFFFBBBB","BFBFFB","BB.BFFB","B..BFFB","....BB"};

static void addArrow(Parts &ps, int shape, float k) {
  size_t n=ps.size();
  if(shape==CLASSIC) ps.poly({{3,2.5f},{3,25},{8.4f,19.9f},{12.2f,28.4f},{16,26.7f},{12.3f,18.4f},{19.6f,18.2f}});
  else if(shape==ROUND) ps.poly({{4.5f,4.2f},{4.5f,24},{10.3f,18.6f},{18.6f,18.2f}},3.f);
  else if(shape==SLIM) ps.poly({{3,2.5f},{5.2f,27.5f},{10.6f,19.4f},{20.2f,17.6f}},.6f);
  else if(shape==DROP) { auto *g=new GraphicsPath(FillModeWinding); g->AddLine(3.f,3.f,16.64f,6.78f); g->AddArc(6.5f,6.5f,16.f,16.f,-74.5f,239.f); g->CloseFigure(); ps.push_back({g,false,.6f}); }
  else ps.poly({{3,3},{10,26},{14.2f,14.2f},{26,10}},0.8f);
  Matrix m; m.Scale(k,k); ps[n].p->Transform(&m); ps[n].w*=k;
}
static void rotateLast(Parts &ps, float deg) { Matrix m; m.RotateAt(deg,PointF(16,16)); ps.back().p->Transform(&m); }
static void addDouble(Parts &ps, float deg, float head=6) {
  ps.poly({{16,3},{16+head,9.5f},{17.7f,9.5f},{17.7f,22.5f},{16+head,22.5f},{16,29},{16-head,22.5f},{14.3f,22.5f},{14.3f,9.5f},{16-head,9.5f}},0.6f);
  rotateLast(ps,deg);
}

static void paintParts(Graphics &g, Parts &ps, const Style &s, float o, float ph=0) {
  LinearGradientBrush fill(PointF(0,0),PointF(28,30),rgb(s.c1),rgb(s.c2)); fill.SetWrapMode(WrapModeTileFlipXY); setTones(fill,s,ph);
  auto stroke=[&](Part &x, const Brush *b, float w){ Pen pen(b,w); pen.SetLineJoin(LineJoinRound); pen.SetStartCap(LineCapRound); pen.SetEndCap(LineCapRound); g.DrawPath(&pen,x.p); };
  float k=s.anim==PULSE?beat(ph):-1; BYTE ga=k<0?26:(BYTE)(8+46*k); float gw=k<0?1.1f:.7f+.6f*k;   // nabızda parıltı büyüyüp küçülür
  if(s.glow||k>=0) for(int i=5;i>=1;i--) { SolidBrush b(rgb(s.edge,ga)); for(auto &x:ps) stroke(x,&b,x.w+2*o+i*gw); }
  SolidBrush edge(rgb(s.edge));
  for(auto &x:ps) stroke(x,&edge,x.w+2*o);
  for(auto &x:ps) { if(x.w>0) stroke(x,&fill,x.w); if(!x.line) g.FillPath(&fill,x.p); }
}

static void drawVector(Graphics &g, int role, const Style &s, int frame, float ph) {
  float o = 1.35f; Parts ps; const float K=.74f;
  bool px = s.shape==PIXEL;
  auto arrow=[&](float k){ if(!px) addArrow(ps,s.shape,k); };
  float spin = frame*360.f/FRAMES;
  switch(role) {
    case ARROW: arrow(1); break;
    case HELP: arrow(K); { auto*p=ps.arc(23.5f,16.5f,3.6f,180,225,2.4f); p->AddLine(23.5f,21.5f,23.5f,23.f); ps.line({{23.5f,27.6f},{23.5f,27.7f}},2.8f);} break;
    case PIN: arrow(K); { auto*p=ps.arc(23.5f,18.5f,3.6f,150,240,1.2f); p->AddLine(23.5f,28.f,23.5f,28.f); p->CloseFigure(); ps.back().line=false; } break;
    case PERSON: arrow(K); ps.arc(23.5f,16.8f,2.2f,0,360,1.f); ps.back().line=false; { auto*p=ps.arc(23.5f,27.5f,4.8f,180,180,.8f); p->CloseFigure(); ps.back().line=false; } break;
    case WORKING: arrow(K); break;
    case CROSS: ps.line({{16,4},{16,28}},1.8f); ps.line({{4,16},{28,16}},1.8f); break;
    case IBEAM: ps.line({{16,7},{16,25}},1.9f); ps.line({{11.5f,5},{14.4f,5.3f},{16,7},{17.6f,5.3f},{20.5f,5}},1.9f); ps.line({{11.5f,27},{14.4f,26.7f},{16,25},{17.6f,26.7f},{20.5f,27}},1.9f); break;
    case PEN: ps.poly({{3,3},{10.5f,5.6f},{27.5f,22.6f},{22.6f,27.5f},{5.6f,10.5f}},.8f); break;
    case NO: ps.arc(16,16,10.5f,0,360,3.2f); ps.line({{8.8f,8.8f},{23.2f,23.2f}},3.2f); break;
    case NS: addDouble(ps,0); break;
    case WE: addDouble(ps,90); break;
    case NWSE: addDouble(ps,-45); break;
    case NESW: addDouble(ps,45); break;
    case ALL: addDouble(ps,0,4.6f); addDouble(ps,90,4.6f); break;
    case UP: ps.poly({{16,3},{23,11},{18.2f,11},{18.2f,28},{13.8f,28},{13.8f,11},{9,11}},.8f); break;
    case HAND:
      ps.rrect(9.9f,3.5f,4.4f,18,2.2f); ps.rrect(14.2f,10.4f,4.2f,12,2.1f); ps.rrect(18.2f,11.4f,4,12,2); ps.rrect(22,12.8f,3.7f,11,1.85f);
      ps.rrect(9.9f,16.5f,15.8f,12,5); ps.line({{6.7f,17.6f},{11.8f,23.6f}},4.2f); break;
  }
  if(role==WAITING||role==WORKING) {
    float cx=role==WAITING?16:23, cy=role==WAITING?16:22.5f, r=role==WAITING?10.f:5.f, w=role==WAITING?3.8f:2.6f;
    Parts ring; ring.arc(cx,cy,r,0,360,w);
    if(!ps.empty()) paintParts(g,ps,s,o,ph);
    // yol: kenar rengi; dönen yay: dolgu rengi
    auto mix=[&](int sh){ int a=(s.edge>>sh)&255,b=(s.c2>>sh)&255; return (DWORD)(a+(b-a)*35/100)<<sh; };
    Style t=s; t.anim=STILL; t.c1=t.c2=mix(16)|mix(8)|mix(0); paintParts(g,ring,t,o);
    LinearGradientBrush f(PointF(0,0),PointF(28,30),rgb(s.c1),rgb(s.c2)); f.SetWrapMode(WrapModeTileFlipXY);
    Pen fp(&f,w); fp.SetStartCap(LineCapRound); fp.SetEndCap(LineCapRound); g.DrawArc(&fp,cx-r,cy-r,2*r,2*r,spin-90,110);
    return;
  }
  paintParts(g,ps,s,o,ph);
  if(role==HAND) { Pen p(rgb(s.edge),px?1.34f:1.1f); if(!px){p.SetStartCap(LineCapRound);p.SetEndCap(LineCapRound);} for(float x:{14.3f,18.3f,22.1f}) g.DrawLine(&p,x,14.5f,x,19.5f); }
}

static Bitmap* render(int role, Style s, int size, int frame=0) {
  bool moves=role==ARROW||role==WORKING; float ph=moves?frame/(float)frameCount(role,s):0;
  if(!moves&&s.anim!=RAINBOW) s.anim=STILL;          // yalnızca ok hareket eder; gökkuşağı renkleri hepsinde kalır
  auto *bmp=new Bitmap(size,size,PixelFormat32bppARGB); Graphics g(bmp); g.Clear(Color(0,0,0,0));
  if(s.shape!=PIXEL) { g.SetSmoothingMode(SmoothingModeAntiAlias8x8); g.SetPixelOffsetMode(PixelOffsetModeHalf); g.ScaleTransform(size/32.f,size/32.f); drawVector(g,role,s,frame,ph); return bmp; }
  // piksel stil: küçük ızgaraya çiz, kenar yumuşatmadan büyüt
  const int N=role==ARROW?16:24; Bitmap small(N,N,PixelFormat32bppARGB);
  { Graphics q(&small); q.Clear(Color(0,0,0,0)); q.SetSmoothingMode(SmoothingModeNone); q.SetPixelOffsetMode(PixelOffsetModeHalf); q.ScaleTransform(N/32.f,N/32.f);
    drawVector(q,role,s,frame,ph); }
  if(role==ARROW||role==HELP||role==WORKING||role==PIN||role==PERSON) {
    if(s.glow) for(int y=0;y<15;y++) for(int x=0;x<11;x++) {          // okun çevresine iki kademe hale
      int d=9; for(int v=0;v<13;v++) for(int u=0;PIXEL_ARROW[v][u];u++) if(PIXEL_ARROW[v][u]!='.') d=min(d,abs(x-u)+abs(y-v));
      Color c; small.GetPixel(x,y,&c); float k=s.anim==PULSE?.2f+.8f*beat(ph):1; if(d&&d<=2&&!c.GetA()) small.SetPixel(x,y,rgb(s.edge,(BYTE)((d==1?130:55)*k))); }
    for(int y=0;y<13;y++) for(int x=0;PIXEL_ARROW[y][x];x++) { char c=PIXEL_ARROW[y][x]; if(c=='.') continue;
      small.SetPixel(x,y,rgb(c=='B'?s.edge:tone(s,min(1.f,(x+y)/18.f),ph))); } }
  g.SetInterpolationMode(InterpolationModeNearestNeighbor); g.SetPixelOffsetMode(PixelOffsetModeHalf);
  g.DrawImage(&small,Rect(0,0,size,size),0,0,N,N,UnitPixel); return bmp;
}
static PointF hotspot(int role, const Style &s) {
  const RoleInfo &r=ROLES[role]; if(r.hx>0) return PointF(r.hx,r.hy);
  if(s.shape==PIXEL) return PointF(.5f,.5f);
  float k=role==ARROW?1.f:.74f; return s.shape==PLANE||s.shape==DROP?PointF(2.4f*k,2.4f*k):s.shape==ROUND?PointF(3.1f*k,3.1f*k):PointF(2.5f*k,1.7f*k);
}

// ---------------------------------------------------------------- .cur / .ani üretimi
static void put(Bytes &b, const void *p, size_t n) { auto *c=(const BYTE*)p; b.insert(b.end(),c,c+n); }
static void p16(Bytes &b, WORD v){ put(b,&v,2); } static void p32(Bytes &b, DWORD v){ put(b,&v,4); }
struct Img { int size,hx,hy; Bytes px; };
static Img toImg(Bitmap *bmp, PointF hot32) {
  int n=bmp->GetWidth(); Img im{n,min(n-1,(int)(hot32.X*n/32)),min(n-1,(int)(hot32.Y*n/32)),Bytes(n*n*4)};
  BitmapData d; Rect r(0,0,n,n); bmp->LockBits(&r,ImageLockModeRead,PixelFormat32bppARGB,&d);
  for(int y=0;y<n;y++) memcpy(&im.px[y*n*4],(BYTE*)d.Scan0+y*d.Stride,n*4);
  bmp->UnlockBits(&d); return im;
}
static Bytes curFile(const std::vector<Img> &v) {
  Bytes b; p16(b,0); p16(b,2); p16(b,(WORD)v.size()); DWORD off=6+16*(DWORD)v.size();
  for(auto &i:v){ DWORD sz=40+i.size*i.size*4+((i.size+31)/32*4)*i.size; b.push_back((BYTE)i.size); b.push_back((BYTE)i.size); b.push_back(0); b.push_back(0); p16(b,i.hx); p16(b,i.hy); p32(b,sz); p32(b,off); off+=sz; }
  for(auto &i:v){ int n=i.size, mr=(n+31)/32*4; BITMAPINFOHEADER h={40,n,n*2,1,32,BI_RGB,(DWORD)(n*n*4+mr*n)}; put(b,&h,40);
    for(int y=n-1;y>=0;y--) put(b,&i.px[y*n*4],n*4);
    for(int y=n-1;y>=0;y--){ Bytes m(mr); for(int x=0;x<n;x++) if(!i.px[(y*n+x)*4+3]) m[x/8]|=0x80>>(x%8); put(b,m.data(),mr); } }
  return b;
}
static Bytes makeCur(int role, const Style &s, int frame, std::vector<int> sizes) {
  std::vector<Img> v; for(int n:sizes){ Bitmap *b=render(role,s,n,frame); v.push_back(toImg(b,hotspot(role,s))); delete b; } return curFile(v);
}
static Bytes makeAni(int role, const Style &s, std::vector<int> sizes={32,48,64,96}) {
  const int N=frameCount(role,s); Bytes fr; put(fr,"fram",4);
  for(int f=0;f<N;f++){ Bytes c=makeCur(role,s,f,sizes); put(fr,"icon",4); p32(fr,(DWORD)c.size()); put(fr,c.data(),c.size()); if(c.size()&1) fr.push_back(0); }
  Bytes b; put(b,"RIFF",4); p32(b,(DWORD)(4+8+36+8+fr.size())); put(b,"ACON",4); put(b,"anih",4); p32(b,36);
  for(DWORD v:std::vector<DWORD>{36,(DWORD)N,(DWORD)N,0,0,0,0,(DWORD)(role==ARROW?6:5),1}) p32(b,v);
  put(b,"LIST",4); p32(b,(DWORD)fr.size()); put(b,fr.data(),fr.size()); return b;
}
static bool writeFile(const std::wstring &path, const Bytes &b) {
  HANDLE h=CreateFileW(path.c_str(),GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0); if(h==INVALID_HANDLE_VALUE) return false;
  DWORD w=0; bool ok=WriteFile(h,b.data(),(DWORD)b.size(),&w,0)&&w==b.size(); CloseHandle(h); return ok;
}

// ---------------------------------------------------------------- Windows ayarı
static const wchar_t *K_CUR=L"Control Panel\\Cursors", *K_APP=L"Software\\Pointora", *K_BAK=L"Software\\Pointora\\Yedek", *K_OLD=L"Software\\CustomCursorApp", *K_ACC=L"Software\\Microsoft\\Accessibility";
static std::wstring localDir(const wchar_t *name) { wchar_t p[MAX_PATH]; if(FAILED(SHGetFolderPathW(0,CSIDL_LOCAL_APPDATA,0,0,p))) return L""; return std::wstring(p)+L"\\"+name; }
static std::wstring dataDir() { std::wstring d=localDir(L"Pointora"); if(!d.empty()) CreateDirectoryW(d.c_str(),0); return d; }
static DWORD getDword(const wchar_t *key, const wchar_t *name, DWORD def) { DWORD v=0,n=4; return RegGetValueW(HKEY_CURRENT_USER,key,name,RRF_RT_REG_DWORD,0,&v,&n)==0?v:def; }
static bool setStr(const wchar_t *name, const std::wstring &v, DWORD type=REG_EXPAND_SZ) { return RegSetKeyValueW(HKEY_CURRENT_USER,K_CUR,name,type,v.c_str(),(DWORD)(v.size()+1)*2)==0; }
static void setDword(const wchar_t *key, const wchar_t *name, DWORD v) { RegSetKeyValueW(HKEY_CURRENT_USER,key,name,REG_DWORD,&v,4); }
static bool oursActive() { wchar_t v[1024]=L""; DWORD n=sizeof v; RegGetValueW(HKEY_CURRENT_USER,K_CUR,L"Arrow",RRF_RT_REG_SZ|RRF_RT_REG_EXPAND_SZ|RRF_NOEXPAND,0,v,&n); return wcsstr(v,L"\\Pointora\\")||wcsstr(v,L"\\CustomCursorApp\\"); }   // ikincisi: taşınamamış eski ad
static bool migrate(const std::wstring &from, const std::wstring &to) {   // programın eski adı CustomCursorApp'ydi: kayıtları ve imleç dosyalarını yeni ada taşır; imleç yolu değiştiyse true
  HKEY o,n; if(!RegOpenKeyExW(HKEY_CURRENT_USER,K_OLD,0,KEY_READ,&o)) { DWORD d=0; LONG e=RegCreateKeyExW(HKEY_CURRENT_USER,K_APP,0,0,0,KEY_ALL_ACCESS,0,&n,&d);
    if(!e) { bool yeni=d==REG_CREATED_NEW_KEY; if(yeni) e=RegCopyTreeW(o,0,n); RegCloseKey(n); if(yeni) RegDeleteTreeW(HKEY_CURRENT_USER,e?K_APP:K_OLD); }   // kopya eksikse eskisi kalır
    RegCloseKey(o); }
  if(from.empty()||to.empty()) return false; RemoveDirectoryW(to.c_str()); if(!MoveFileW(from.c_str(),to.c_str())) return false;   // yalnızca boş klasörü siler
  std::vector<std::pair<const wchar_t*,std::wstring>> done; bool ok=true; std::wstring pre=from+L"\\";
  for(auto &r:ROLES) { wchar_t v[1024]=L""; DWORD l=sizeof v; if(RegGetValueW(HKEY_CURRENT_USER,K_CUR,r.reg,RRF_RT_REG_SZ|RRF_RT_REG_EXPAND_SZ|RRF_NOEXPAND,0,v,&l)||_wcsnicmp(v,pre.c_str(),pre.size())) continue;
    if(!setStr(r.reg,to+L"\\"+(v+pre.size()))) { ok=false; break; } done.push_back({r.reg,v}); }
  if(!ok) { for(auto &d:done) setStr(d.first,d.second); MoveFileW(to.c_str(),from.c_str()); return false; }
  if(!done.empty()) setStr(L"",L"Pointora",REG_SZ); return !done.empty();
}
static bool haveBackup() { HKEY h; if(RegOpenKeyExW(HKEY_CURRENT_USER,K_BAK,0,KEY_READ,&h)) return false; RegCloseKey(h); return true; }
static bool backup() {
  if(oursActive()) return true;                       // kendi imlecimizi yedeklemeyelim
  RegDeleteTreeW(HKEY_CURRENT_USER,K_BAK);
  HKEY a=0,b=0; LONG e=RegOpenKeyExW(HKEY_CURRENT_USER,K_CUR,0,KEY_READ,&a);
  if(!e) e=RegCreateKeyExW(HKEY_CURRENT_USER,K_BAK,0,0,0,KEY_ALL_ACCESS,0,&b,0);
  if(!e) e=RegCopyTreeW(a,0,b); if(a) RegCloseKey(a); if(b) RegCloseKey(b); return e==0;
}
static void activate(int size) {
  setDword(K_CUR,L"CursorBaseSize",size); setDword(K_ACC,L"CursorSize",max(1,(size-32)/16+1));
  SystemParametersInfoW(0x2029,0,(PVOID)(INT_PTR)size,SPIF_UPDATEINIFILE);   // imleç boyutu (Windows 10/11)
  SystemParametersInfoW(SPI_SETCURSORS,0,0,SPIF_UPDATEINIFILE|SPIF_SENDCHANGE);
}
static bool imageToCur(const std::wstring &src, Bytes &out) {
  Bitmap im(src.c_str()); if(im.GetLastStatus()!=Ok||!im.GetWidth()||!im.GetHeight()) return false;
  std::vector<Img> v;
  for(int n:{32,40,48,64,80,96,128}) { Bitmap b(n,n,PixelFormat32bppARGB); { Graphics g(&b); g.Clear(Color(0,0,0,0)); g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.SetPixelOffsetMode(PixelOffsetModeHalf);
      float k=min(n/(float)im.GetWidth(),n/(float)im.GetHeight()); g.DrawImage(&im,RectF(0,0,im.GetWidth()*k,im.GetHeight()*k),0,0,(REAL)im.GetWidth(),(REAL)im.GetHeight(),UnitPixel); }
    Img i=toImg(&b,PointF(0,0)); int best=1<<30;       // tıklama noktası: sol üste en yakın dolu piksel
    for(int y=0;y<n;y++) for(int x=0;x<n;x++) if(i.px[(y*n+x)*4+3]>100&&x+y<best){best=x+y;i.hx=x;i.hy=y;}
    v.push_back(i); }
  out=curFile(v); return true;
}
static const wchar_t* applyStyle(const Style &s, int size, const std::wstring &own) {   // hata metni ya da 0
  std::wstring dir=dataDir(); if(dir.empty()) return tr(L"Could not open the app folder.",L"Kayıt klasörü açılamadı.");
  std::wstring files[ROLE_N];
  for(int r=0;r<ROLE_N;r++) {
    bool ani=frameCount(r,s)>1; files[r]=dir+L"\\"+ROLES[r].reg+(ani?L".ani":L".cur");
    if(r==ARROW&&!own.empty()) {
      std::wstring ext=own.substr(min(own.size(),own.find_last_of(L'.')));
      if(!_wcsicmp(ext.c_str(),L".cur")||!_wcsicmp(ext.c_str(),L".ani")) {
        HCURSOR t=(HCURSOR)LoadImageW(0,own.c_str(),IMAGE_CURSOR,0,0,LR_LOADFROMFILE); if(!t) return tr(L"This file is not a valid cursor.",L"Bu dosya geçerli bir imleç değil."); DestroyCursor(t);
        files[r]=dir+L"\\Kendi"+ext; if(_wcsicmp(own.c_str(),files[r].c_str())&&!CopyFileW(own.c_str(),files[r].c_str(),FALSE)) return tr(L"Could not copy the file.",L"Dosya kopyalanamadı.");
      } else { Bytes b; if(!imageToCur(own,b)) return tr(L"Could not open this image.",L"Bu resim açılamadı."); files[r]=dir+L"\\Kendi.cur"; if(!writeFile(files[r],b)) return tr(L"Could not write the cursor file.",L"İmleç dosyası yazılamadı."); }
      continue;
    }
    if(!writeFile(files[r],ani?makeAni(r,s):makeCur(r,s,0,{32,40,48,64,80,96,128}))) return tr(L"Could not write the cursor files.",L"İmleç dosyaları yazılamadı.");
  }
  if(!backup()) return tr(L"Could not back up your current cursor, so nothing was changed.",L"Şimdiki imlecin yedeği alınamadı, hiçbir şey değiştirilmedi.");
  bool ok=true; for(int r=0;r<ROLE_N;r++) ok&=setStr(ROLES[r].reg,files[r]);
  if(ok&&own.empty()) DeleteFileW((dir+(s.anim?L"\\Arrow.cur":L"\\Arrow.ani")).c_str());   // öteki türden kalan eski ok
  setStr(L"",L"Pointora",REG_SZ); setDword(K_CUR,L"Scheme Source",1);
  activate(size); return ok?0:tr(L"Some cursors could not be set.",L"Bazı imleçler ayarlanamadı.");
}
static void applyDefault() {
  backup(); for(auto &r:ROLES) setStr(r.reg,*r.aero?std::wstring(L"%SystemRoot%\\cursors\\")+r.aero:L"");
  setStr(L"",L"Windows Default",REG_SZ); setDword(K_CUR,L"Scheme Source",2); activate(32);
}
static bool restore() {
  if(!haveBackup()) return false; HKEY a,b; if(RegOpenKeyExW(HKEY_CURRENT_USER,K_BAK,0,KEY_READ,&a)) return false;
  if(RegOpenKeyExW(HKEY_CURRENT_USER,K_CUR,0,KEY_ALL_ACCESS,&b)) { RegCloseKey(a); return false; }
  for(auto &r:ROLES) RegDeleteValueW(b,r.reg); RegDeleteValueW(b,L""); RegDeleteValueW(b,L"Scheme Source");
  LONG e=RegCopyTreeW(a,0,b); RegCloseKey(a); RegCloseKey(b); activate(getDword(K_BAK,L"CursorBaseSize",32)); return e==0;
}

// ---------------------------------------------------------------- kullanıcının kaydettiği stiller (kayıt defteri: değer adı = stil adı)
static const wchar_t *K_STY=L"Software\\Pointora\\Stiller";
struct Saved { std::wstring name; Style s; }; static std::vector<Saved> mine;
static const int NAME_MAX=24;
static bool sameName(const std::wstring &a, const std::wstring &b) { return CompareStringOrdinal(a.c_str(),-1,b.c_str(),-1,TRUE)==CSTR_EQUAL; }
static void loadMine() {
  mine.clear(); HKEY h; if(RegOpenKeyExW(HKEY_CURRENT_USER,K_STY,0,KEY_READ,&h)) return;
  for(DWORD i=0;;i++) { wchar_t n[256]; DWORD nl=256,v[7],sz=sizeof v,ty; LONG e=RegEnumValueW(h,i,n,&nl,0,&ty,(BYTE*)v,&sz); if(e==ERROR_NO_MORE_ITEMS) break;
    if(e||ty!=REG_BINARY||sz!=sizeof v||!nl||v[0]!=1||v[1]>=SHAPE_N||v[6]>=ANIM_N) continue;      // bozuk kaydı atla
    mine.push_back({n,{0,(int)v[1],v[2]&0xFFFFFF,v[3]&0xFFFFFF,v[4]&0xFFFFFF,v[5]!=0,BENIM,(int)v[6]}}); }
  RegCloseKey(h); std::sort(mine.begin(),mine.end(),[](const Saved &a,const Saved &b){ return CompareStringEx(L"tr-TR",LINGUISTIC_IGNORECASE,a.name.c_str(),-1,b.name.c_str(),-1,0,0,0)==CSTR_LESS_THAN; });
}
static int findMine(const std::wstring &n) { for(size_t i=0;i<mine.size();i++) if(sameName(mine[i].name,n)) return (int)i; return -1; }
static bool saveMine(const std::wstring &n, const Style &s) {
  int old=findMine(n); if(old>=0) RegDeleteKeyValueW(HKEY_CURRENT_USER,K_STY,mine[old].name.c_str());
  DWORD v[7]={1,(DWORD)s.shape,s.c1,s.c2,s.edge,s.glow,(DWORD)s.anim}; bool ok=RegSetKeyValueW(HKEY_CURRENT_USER,K_STY,n.c_str(),REG_BINARY,v,sizeof v)==0; loadMine(); return ok;
}
static bool deleteMine(const std::wstring &n) { bool ok=RegDeleteKeyValueW(HKEY_CURRENT_USER,K_STY,n.c_str())==0; loadMine(); return ok; }

// ---------------------------------------------------------------- pencere
static HWND W; static float S=1, M=1;   // S: arayüz ölçeği, M: Windows'un ekrana çizdiği imlecin 32 piksele oranı
static const int MINE=1000;            // sel: hazır stil sırası, MINE+i kayıtlı stil, -1 hiçbiri
static int sel=0, sizeIx=0, hot=-1, tab=0, page=0; static Style cur=PRESETS[0];
static const wchar_t* idle() { return tr(L"Your cursor stays after you close the app. Nothing runs in the background.",L"Program kapanınca imleç kalır. Arka planda hiçbir şey çalışmaz."); }
static std::wstring status=idle(); static bool bad=false;
static HCURSOR tryCur[4]; static const int TRY_ROLES[4]={ARROW,HAND,IBEAM,WAITING}; static const wchar_t *TRY_NAMES[2][4]={{L"Normal",L"Link",L"Text",L"Busy"},{L"Normal",L"Bağlantı",L"Yazı",L"Meşgul"}};
static const int CW=960, CH=600, SLOTS=8;
enum { B_CARD=0, B_FILL=20, B_EDGE, B_FILL2, B_GLOW, B_SIZE=30, B_APPLY=40, B_OWN, B_RESTORE, B_DEFAULT, B_SAVE, B_TRY=50, B_STAGE=54, B_TAB=60, B_PREV=68, B_NEXT, B_ANIM=70, B_DEL=80, B_SHAPE=90, B_LANG=100 };
struct Btn { int id; RectF r; }; static std::vector<Btn> btns;
static int foc=-1; static bool kbd=false;   // klavye odağı; çerçevesi yalnızca klavye kullanılırken çizilir
struct Theme { DWORD bg, panel, btn, ink, mute, line, hov, acc, accHot, accText, err, night; };   // night: önizlemelerin koyu yarısı
static const Theme LIGHT={0xF4F5F2,0xFBFBF9,0xFFFFFF,0x1C1F26,0x5D636E,0xD5D8D3,0x8E95A3,0x2447D8,0x1A36AE,0x2447D8,0xB3261E,0x2A2E37}, DARK={0x15171B,0x1D2025,0x292D35,0xECEEF2,0xA3AAB7,0x3B414C,0x717A8B,0x3F62F0,0x5273FA,0x9DB0FF,0xFF9389,0x0C0D10};
static Theme T=LIGHT;
static const RectF STAGE(268,52,400,372);

static std::vector<int> items() { std::vector<int> v; if(tab==BENIM) for(size_t i=0;i<mine.size();i++) v.push_back(MINE+(int)i); else for(int i=0;i<PRESET_N;i++) if(PRESETS[i].cat==tab) v.push_back(i); return v; }
static const Style& styleOf(int id) { return id>=MINE?mine[id-MINE].s:PRESETS[id]; }
static std::wstring nameOf(int id) { return id<0?tr(L"Custom",L"Özel"):id>=MINE?mine[id-MINE].name:tr(PRESET_EN[id],PRESETS[id].name); }
static bool changed() { if(sel<0) return false; const Style &o=styleOf(sel); return o.shape!=cur.shape||o.c1!=cur.c1||o.c2!=cur.c2||o.edge!=cur.edge||o.glow!=cur.glow||o.anim!=cur.anim; }
static int slotItem(int slot) { auto v=items(); size_t i=page*SLOTS+slot; return i<v.size()?v[i]:-1; }
static int pages() { return max(1,((int)items().size()+SLOTS-1)/SLOTS); }
static void showSel() { if(sel<0) return; tab=sel>=MINE?(int)BENIM:PRESETS[sel].cat; auto v=items(); page=(int)(std::find(v.begin(),v.end(),sel)-v.begin())/SLOTS; }
static void layout() {   // sol: stiller, orta: önizleme, sağ: ayarlar, alt: işlemler
  btns.clear(); page=max(0,min(page,pages()-1)); bool many=pages()>1; float x=16, ch=many?103.f:111.f;
  for(int i=0;i<CAT_N;i++) { static const float w[2][CAT_N]={{52,64,70,50},{48,56,74,58}}; btns.push_back({B_TAB+i,RectF(x,14,w[lang][i],30)}); x+=w[lang][i]; }
  for(int i=0;i<SLOTS&&slotItem(i)>=0;i++) { RectF r(16+(i%2)*123.f,54+(i/2)*(ch+8),113,ch);
    if(tab==BENIM) btns.push_back({B_DEL+i,RectF(r.GetRight()-26,r.Y+4,22,22)}); btns.push_back({B_CARD+i,r}); }   // sil düğmesi kartın üstünde: önce o bulunmalı
  if(many) { btns.push_back({B_PREV,RectF(74,500,34,26)}); btns.push_back({B_NEXT,RectF(160,500,34,26)}); }
  btns.push_back({B_STAGE,STAGE}); for(int i=0;i<4;i++) btns.push_back({B_TRY+i,RectF(280+i*96.f,434,88,92)});
  for(int i=0;i<SHAPE_N;i++) btns.push_back({B_SHAPE+i,RectF(684+(i%3)*89.f,36+(i/3)*40.f,82,34)});
  { int c[]={B_FILL,B_FILL2,B_EDGE}; for(int i=0;i<3;i++) btns.push_back({c[i],RectF(684+i*89.f,144,82,34)}); }
  btns.push_back({B_GLOW,RectF(684,186,260,32)});
  for(int i=0;i<ANIM_N;i++) btns.push_back({B_ANIM+i,RectF(684+(i%3)*89.f,252+(i/3)*40.f,82,34)});
  for(int i=0;i<4;i++) btns.push_back({B_SIZE+i,RectF(684+i*66.75f,360,59.75f,34)});
  btns.push_back({B_SAVE,RectF(684,406,260,34)}); btns.push_back({B_OWN,RectF(684,448,260,34)});
  for(int i=0;i<2;i++) btns.push_back({B_LANG+i,RectF(773+i*89.f,494,82,30)});
  btns.push_back({B_RESTORE,RectF(16,547,140,42)}); btns.push_back({B_DEFAULT,RectF(164,547,120,42)}); btns.push_back({B_APPLY,RectF(684,547,260,42)});
}
static void rebuildTry() {
  int n=max(16,(int)(SIZES[sizeIx]*M+.5f));
  for(int i=0;i<4;i++) { if(tryCur[i]) DestroyCursor(tryCur[i]); tryCur[i]=0;
    if(frameCount(TRY_ROLES[i],cur)>1) { Bytes a=makeAni(TRY_ROLES[i],cur,{n}); tryCur[i]=(HCURSOR)CreateIconFromResourceEx(a.data(),(DWORD)a.size(),FALSE,0x00030000,n,n,LR_DEFAULTCOLOR); if(tryCur[i]) continue; }   // hareketi Windows oynatır
    Bitmap *b=render(TRY_ROLES[i],cur,n); Img im=toImg(b,hotspot(TRY_ROLES[i],cur)); HBITMAP c=0; 
    BITMAPINFO bi={}; bi.bmiHeader={40,n,-n,1,32,BI_RGB}; void *bits; c=CreateDIBSection(0,&bi,DIB_RGB_COLORS,&bits,0,0); memcpy(bits,im.px.data(),im.px.size());
    Bytes z(((n+15)/16)*2*n); HBITMAP m=CreateBitmap(n,n,1,1,z.data()); ICONINFO ii={FALSE,(DWORD)im.hx,(DWORD)im.hy,m,c}; tryCur[i]=CreateIconIndirect(&ii);
    DeleteObject(c); DeleteObject(m); delete b; }
}
static void rr(GraphicsPath &p, RectF r, float d) { d*=2; p.AddArc(r.X,r.Y,d,d,180,90); p.AddArc(r.GetRight()-d,r.Y,d,d,270,90); p.AddArc(r.GetRight()-d,r.GetBottom()-d,d,d,0,90); p.AddArc(r.X,r.GetBottom()-d,d,d,90,90); p.CloseFigure(); }
static float text(Graphics &g, const wchar_t *t, RectF r, float px, DWORD c, bool bold=false, StringAlignment a=StringAlignmentCenter, bool wrap=false) {   // yazının genişliğini döndürür
  FontFamily seg(L"Segoe UI"), *f=seg.IsAvailable()?&seg:0; Font fn(f?f:FontFamily::GenericSansSerif(),px,bold?FontStyleBold:FontStyleRegular,UnitPixel);
  StringFormat sf; sf.SetAlignment(a); sf.SetLineAlignment(StringAlignmentCenter); if(!wrap) sf.SetFormatFlags(StringFormatFlagsNoWrap); sf.SetTrimming(StringTrimmingEllipsisCharacter); SolidBrush b(rgb(c)); g.DrawString(t,-1,&fn,r,&sf,&b);
  RectF m; g.MeasureString(t,-1,&fn,r,&sf,&m); return m.Width;
}
static void drawCur(Graphics &g, int role, const Style &s, float cx, float cy, float px) {   // px: ekran pikseli; birebir, keskin
  int n=(int)(px+.5f); Bitmap *b=render(role,s,n,role==ARROW?4:2); GraphicsState st=g.Save(); g.ResetTransform(); g.DrawImage(b,(INT)(cx*S-n/2.f),(INT)(cy*S-n/2.f),n,n); g.Restore(st); delete b;
}
static void drawBig(Graphics &g, const Style &s, float cx, float cy, float px) {   // büyütülmüş ok: parıltı bitmap kenarında kesilmesin diye doğrudan çizilir
  if(s.shape==PIXEL) { drawCur(g,ARROW,s,cx,cy,px); return; }
  GraphicsState st=g.Save(); g.ResetTransform(); g.SetSmoothingMode(SmoothingModeAntiAlias8x8); g.TranslateTransform(cx*S-px/2,cy*S-px/2); g.ScaleTransform(px/32,px/32); drawVector(g,ARROW,s,4,.25f); g.Restore(st);
}
static void split(Graphics &g, RectF r, float d) {   // yarısı açık, yarısı koyu zemin: imleç ikisinde de görünmeli
  SolidBrush light(rgb(0xE9EBE6)), dark(rgb(T.night)); GraphicsState st=g.Save(); if(d>0) { GraphicsPath p; rr(p,r,d); g.SetClip(&p,CombineModeIntersect); }
  g.FillRectangle(&light,r.X,r.Y,r.Width/2,r.Height); g.FillRectangle(&dark,r.X+r.Width/2,r.Y,r.Width/2,r.Height); g.Restore(st);
}
static void paint(Graphics &g) {
  g.Clear(rgb(T.bg)); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetPixelOffsetMode(PixelOffsetModeHalf); g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit); g.ScaleTransform(S,S);
  const StringAlignment L=StringAlignmentNear; SolidBrush panel(rgb(T.panel)), face(rgb(T.btn)), acc(rgb(T.acc)); Pen line(rgb(T.line),1), hov(rgb(T.hov),1), accp(rgb(T.accText),2.5f);
  g.FillRectangle(&panel,0.f,0.f,268.f,536.f); g.FillRectangle(&panel,668.f,0.f,292.f,536.f); g.FillRectangle(&panel,0.f,536.f,960.f,64.f);
  g.DrawLine(&line,267.5f,0.f,267.5f,536.f); g.DrawLine(&line,668.5f,0.f,668.5f,536.f); g.DrawLine(&line,0.f,536.5f,960.f,536.5f);
  // başlık: seçili stil
  bool ch=changed(); float nw=text(g,nameOf(sel).c_str(),RectF(281,6,ch?270.f:374.f,26),18,T.ink,true,L);
  if(ch) { RectF q(281+nw+4,11,78,18); GraphicsPath p; rr(p,q,9); Pen a(rgb(T.accText),1); g.DrawPath(&a,&p); text(g,tr(L"modified",L"değiştirildi"),RectF(q.X,q.Y-1,q.Width,q.Height),11.5f,T.accText); }
  text(g,ch?tr(L"Click its card again to undo your changes.",L"Baştaki haline dönmek için kartına yeniden tıkla."):tr(L"Move your cursor over the area below to try it.",L"Denemek için imleci aşağıdaki alana getir."),RectF(281,29,376,18),12.5f,T.mute,false,L);
  // büyük önizleme ve gerçek boyut
  split(g,STAGE,0); { float big=168*S; if(cur.shape==PIXEL) big=16*floorf(big/16); drawBig(g,cur,480,204,big); }
  drawCur(g,ARROW,cur,330,350,SIZES[sizeIx]*M); text(g,tr(L"Actual size",L"Gerçek boyut"),RectF(280,402,120,18),12,0x4B515C,false,L);
  for(auto &t:std::vector<std::pair<const wchar_t*,float>>{{tr(L"Arrow shape",L"Ok şekli"),13},{tr(L"Colors",L"Renkler"),121},{tr(L"Arrow animation",L"Okun hareketi"),229},{tr(L"Size",L"Boyut"),337},{tr(L"Language",L"Dil"),499}}) text(g,t.first,RectF(682,t.second,260,20),13,T.ink,true,L);
  if(items().empty()) { text(g,tr(L"You have no saved styles yet.",L"Henüz kaydettiğin bir stil yok."),RectF(16,190,236,24),13.5f,T.ink,true); text(g,tr(L"Pick a style, adjust its shape and colors on the right, then press “Save style…”.",L"Bir stil seç, sağdan şeklini ve renklerini ayarla, sonra “Stili kaydet…”e bas."),RectF(26,214,216,58),12.5f,T.mute,false,StringAlignmentCenter,true); }
  if(pages()>1) { wchar_t n[32]; swprintf(n,32,L"%d / %d",page+1,pages()); text(g,n,RectF(108,500,52,26),12.5f,T.mute); }
  auto button=[&](const Btn &b, bool on, const wchar_t *t, float px=13) { GraphicsPath q; rr(q,b.r,7); g.FillPath(on?&acc:&face,&q); if(!on) g.DrawPath(hot==b.id?&hov:&line,&q); if(*t) text(g,t,b.r,px,on?0xFFFFFF:T.ink,on); };
  for(auto &b:btns) {
    RectF r=b.r; bool h=hot==b.id; GraphicsPath p; rr(p,r,8);
    if(b.id<SLOTS) {
      int it=slotItem(b.id); bool on=sel==it; const Style &s=on?cur:styleOf(it); float ih=r.Height-28;
      g.FillPath(&face,&p); { GraphicsState st=g.Save(); g.SetClip(&p); split(g,RectF(r.X,r.Y,r.Width,ih),0); g.Restore(st); }
      drawBig(g,s,r.X+r.Width/2+4,r.Y+ih/2+2,56*S); text(g,(nameOf(it)+(on&&ch?L" •":L"")).c_str(),RectF(r.X+3,r.Y+ih,r.Width-6,27),13,T.ink,on);
      g.DrawPath(on?&accp:h?&hov:&line,&p);
      if(tab==BENIM&&(h||hot==B_DEL+b.id||kbd&&foc==b.id)) { RectF q(r.GetRight()-26,r.Y+4,22,22); bool dh=hot==B_DEL+b.id; SolidBrush red(rgb(0xB3261E)); g.FillEllipse(dh?&red:&face,q); if(!dh) g.DrawEllipse(&hov,q);
        Pen x(rgb(dh?0xFFFFFF:T.ink),1.6f); g.DrawLine(&x,q.X+7.5f,q.Y+7.5f,q.X+14.5f,q.Y+14.5f); g.DrawLine(&x,q.X+14.5f,q.Y+7.5f,q.X+7.5f,q.Y+14.5f); }
    } else if(b.id==B_STAGE||b.id>=B_DEL&&b.id<B_DEL+SLOTS) {        // yukarıda çizildi
    } else if(b.id>=B_TAB&&b.id<B_TAB+CAT_N) {
      bool on=b.id-B_TAB==tab; text(g,CAT_NAMES[lang][b.id-B_TAB],r,13,on?T.accText:h?T.ink:T.mute,on); SolidBrush u(rgb(on?T.accText:T.line)); g.FillRectangle(&u,r.X,r.GetBottom()-(on?2.5f:1.f),r.Width,on?2.5f:1.f);
    } else if(b.id==B_PREV||b.id==B_NEXT) {
      bool can=b.id==B_PREV?page>0:page+1<pages(); button(b,false,L""); text(g,b.id==B_PREV?L"‹":L"›",RectF(r.X,r.Y-2,r.Width,r.Height),17,can?T.ink:T.line,true);
    } else if(b.id>=B_ANIM&&b.id<B_ANIM+ANIM_N) { button(b,b.id-B_ANIM==cur.anim,ANIM_NAMES[lang][b.id-B_ANIM],12.5f);
    } else if(b.id>=B_SHAPE&&b.id<B_SHAPE+SHAPE_N) {
      int i=b.id-B_SHAPE; bool on=i==cur.shape; button(b,on,L""); DWORD c=on?0xFFFFFF:T.ink; Style ic={0,i,c,c,on?T.acc:T.btn};
      drawCur(g,ARROW,ic,r.X+17,r.Y+18,i==PIXEL?16*max(1.f,floorf(1.4f*S+.25f)):22*S); text(g,SHAPE_NAMES[lang][i],RectF(r.X+25,r.Y,r.Width-26,r.Height),12.5f,c,false,L);
    } else if(b.id==B_GLOW) {
      text(g,tr(L"Glow",L"Parıltı"),RectF(r.X-2,r.Y,120,r.Height),13,T.ink,true,L); text(g,cur.glow?tr(L"On",L"Açık"):tr(L"Off",L"Kapalı"),RectF(r.X+130,r.Y,84,r.Height),12.5f,T.mute,false,StringAlignmentFar);
      GraphicsPath k; rr(k,RectF(r.GetRight()-38,r.Y+6,37,20),10); g.FillPath(cur.glow?&acc:&face,&k); if(!cur.glow||h) g.DrawPath(&hov,&k); SolidBrush d(rgb(cur.glow?0xFFFFFF:T.hov)); g.FillEllipse(&d,cur.glow?r.GetRight()-18:r.GetRight()-34.f,r.Y+9,14.f,14.f);
    } else if(b.id==B_FILL||b.id==B_FILL2||b.id==B_EDGE) {
      button(b,false,L""); RectF q(r.X+10,r.Y+8.5f,17,17); SolidBrush c(rgb(b.id==B_FILL?cur.c1:b.id==B_FILL2?cur.c2:cur.edge)); g.FillEllipse(&c,q); g.DrawEllipse(&hov,q);
      text(g,b.id==B_FILL?tr(L"Top",L"Üst"):b.id==B_FILL2?tr(L"Bottom",L"Alt"):tr(L"Edge",L"Kenar"),RectF(r.X+31,r.Y,r.Width-32,r.Height),13,T.ink,false,L);
    } else if(b.id>=B_SIZE&&b.id<B_SIZE+4) { button(b,b.id-B_SIZE==sizeIx,SIZE_NAMES[lang][b.id-B_SIZE],12.5f);
    } else if(b.id>=B_LANG&&b.id<B_LANG+2) { button(b,b.id-B_LANG==lang,LANG_NAMES[b.id-B_LANG],12.5f);
    } else if(b.id>=B_TRY&&b.id<B_TRY+4) {
      int i=b.id-B_TRY; split(g,RectF(r.X,r.Y,r.Width,66),8); drawCur(g,TRY_ROLES[i],cur,r.X+r.Width/2,r.Y+33,min(SIZES[sizeIx]*M,60*S)); text(g,TRY_NAMES[lang][i],RectF(r.X,r.Y+68,r.Width,22),12.5f,T.mute);
    } else if(b.id==B_APPLY) { SolidBrush d(rgb(h?T.accHot:T.acc)); g.FillPath(&d,&p); text(g,tr(L"Apply",L"Uygula"),r,15,0xFFFFFF,true);
    } else button(b,false,b.id==B_OWN?tr(L"Use my own file…",L"Kendi dosyam…"):b.id==B_RESTORE?tr(L"Previous cursor",L"Önceki imlece dön"):b.id==B_SAVE?tr(L"Save style…",L"Stili kaydet…"):tr(L"Windows cursor",L"Windows imleci"));
    if(kbd&&foc==b.id) { RectF q=r; q.Inflate(3,3); GraphicsPath f; rr(f,q,10); Pen o(rgb(T.ink),2); g.DrawPath(&o,&f); }
  }
  text(g,status.c_str(),RectF(298,543,374,50),12.5f,bad?T.err:T.mute,false,L,true);
}
static void redraw() { if(W) InvalidateRect(W,0,FALSE); }
static void loadTheme() {   // Windows'un açık/koyu uygulama ayarına uyar
  bool d=getDword(L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",L"AppsUseLightTheme",1)==0; T=d?DARK:LIGHT;
  if(W) { BOOL v=d; DwmSetWindowAttribute(W,20,&v,sizeof v); redraw(); }    // 20: koyu başlık çubuğu
}
static void say(const std::wstring &t, bool err=false) { status=t; bad=err; redraw(); }
static void saveState() {
  DWORD v[8]={(DWORD)sel,(DWORD)sizeIx,cur.c1,cur.c2,cur.edge,(DWORD)cur.anim,(DWORD)cur.shape,cur.glow}; RegSetKeyValueW(HKEY_CURRENT_USER,K_APP,L"Secim",REG_BINARY,v,sizeof v);
  std::wstring n=sel>=MINE?nameOf(sel):L""; RegSetKeyValueW(HKEY_CURRENT_USER,K_APP,L"SecimAdi",REG_SZ,n.c_str(),(DWORD)(n.size()+1)*2);
}
static void loadState() {
  lang=getDword(K_APP,L"Dil",0)==1; status=idle(); loadMine(); DWORD v[8],n=sizeof v; if(RegGetValueW(HKEY_CURRENT_USER,K_APP,L"Secim",RRF_RT_REG_BINARY,0,v,&n)||v[1]>=4) return;
  if(n==20) { if(v[0]>=8) return; v[5]=STILL; v[6]=PRESETS[v[0]].shape; v[7]=PRESETS[v[0]].glow; }      // eski sürümün kaydı
  else if(n!=sizeof v||v[5]>=ANIM_N||v[6]>=SHAPE_N) return;
  if((int)v[0]>=MINE) { wchar_t a[256]=L""; DWORD l=sizeof a; RegGetValueW(HKEY_CURRENT_USER,K_APP,L"SecimAdi",RRF_RT_REG_SZ,0,a,&l); int i=findMine(a); sel=i<0?-1:MINE+i; }
  else sel=(int)v[0]>=0&&(int)v[0]<PRESET_N?(int)v[0]:-1;
  sizeIx=v[1]; cur={0,(int)v[6],v[2]&0xFFFFFF,v[3]&0xFFFFFF,v[4]&0xFFFFFF,v[7]!=0,0,(int)v[5]}; showSel();
}
static bool pick(DWORD &c) {
  static COLORREF cust[16]; auto sw=[](DWORD x){ return ((x&255)<<16)|(x&0xFF00)|((x>>16)&255); };
  cust[0]=sw(cur.c1); cust[1]=sw(cur.c2); cust[2]=sw(cur.edge);   // stilin renkleri tek tıkla yeniden seçilebilsin
  CHOOSECOLORW cc={sizeof cc}; cc.hwndOwner=W; cc.rgbResult=sw(c); cc.lpCustColors=cust; cc.Flags=CC_FULLOPEN|CC_RGBINIT; if(!ChooseColorW(&cc)) return false; c=sw(cc.rgbResult); return true;
}
// Ad soran küçük pencere; şablon bellekte kurulur
static INT_PTR CALLBACK nameProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  auto read=[&]{ wchar_t t[64]=L""; GetDlgItemTextW(h,100,t,64); std::wstring s=t; size_t a=s.find_first_not_of(L" \t"); return a==std::wstring::npos?std::wstring():s.substr(a,s.find_last_not_of(L" \t")-a+1); };
  if(m==WM_INITDIALOG) { SetWindowLongPtrW(h,DWLP_USER,l); SendDlgItemMessageW(h,100,EM_LIMITTEXT,NAME_MAX,0); SetDlgItemTextW(h,100,((std::wstring*)l)->c_str()); SendDlgItemMessageW(h,100,EM_SETSEL,0,-1); EnableWindow(GetDlgItem(h,IDOK),!read().empty()); SetFocus(GetDlgItem(h,100)); return FALSE; }
  if(m==WM_COMMAND&&LOWORD(w)==100&&HIWORD(w)==EN_CHANGE) { EnableWindow(GetDlgItem(h,IDOK),!read().empty()); return TRUE; }
  if(m==WM_COMMAND&&LOWORD(w)==IDCANCEL) { EndDialog(h,0); return TRUE; }
  if(m==WM_COMMAND&&LOWORD(w)==IDOK) { std::wstring n=read(); if(n.empty()) return TRUE; int i=findMine(n);
    if(i>=0&&MessageBoxW(h,fill(tr(L"You already have a style named “%s”. Replace it?",L"“%s” adında bir stilin var. Yenisiyle değiştirilsin mi?"),mine[i].name).c_str(),tr(L"Save style",L"Stili kaydet"),MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES) return TRUE;
    *(std::wstring*)GetWindowLongPtrW(h,DWLP_USER)=n; EndDialog(h,1); return TRUE; }
  return FALSE;
}
static bool askName(std::wstring &name) {
  std::vector<WORD> t; auto d=[&](DWORD v){ t.push_back(LOWORD(v)); t.push_back(HIWORD(v)); }; auto str=[&](const wchar_t *s){ do t.push_back(*s); while(*s++); };
  auto item=[&](DWORD st,int x,int y,int w,int h,int id,WORD cls,const wchar_t *s){ if(t.size()&1) t.push_back(0); d(st|WS_CHILD|WS_VISIBLE); d(0); for(int v:{x,y,w,h,id}) t.push_back((WORD)v); t.push_back(0xFFFF); t.push_back(cls); str(s); t.push_back(0); };
  d(DS_SETFONT|DS_MODALFRAME|WS_POPUP|WS_CAPTION|WS_SYSMENU); d(0); for(int v:{4,60,60,190,66}) t.push_back((WORD)v); t.push_back(0); t.push_back(0); str(tr(L"Save style",L"Stili kaydet")); t.push_back(9); str(L"Segoe UI");
  item(SS_LEFT,8,8,174,10,101,0x82,tr(L"Name your style:",L"Stiline bir ad ver:")); item(WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,8,20,174,13,100,0x81,L"");
  item(BS_DEFPUSHBUTTON|WS_TABSTOP,78,45,50,14,IDOK,0x80,tr(L"Save",L"Kaydet")); item(BS_PUSHBUTTON|WS_TABSTOP,132,45,50,14,IDCANCEL,0x80,tr(L"Cancel",L"Vazgeç"));
  return DialogBoxIndirectParamW(GetModuleHandleW(0),(DLGTEMPLATE*)t.data(),W,nameProc,(LPARAM)&name)==1;
}
static void removeSaved(int id) {
  std::wstring n=nameOf(id); if(MessageBoxW(W,fill(tr(L"Delete the style “%s”? This cannot be undone.",L"“%s” stili silinsin mi? Bu geri alınamaz."),n).c_str(),tr(L"Delete style",L"Stili sil"),MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES) return;
  std::wstring s=sel>=MINE&&sel!=id?nameOf(sel):L""; bool was=sel>=MINE; bool ok=deleteMine(n); if(was) { int i=s.empty()?-1:findMine(s); sel=i<0?-1:MINE+i; }   // sıra kaydı: seçimi ada göre yeniden bul
  layout(); say(ok?fill(tr(L"Deleted “%s”.",L"“%s” silindi."),n):tr(L"Could not delete the style.",L"Stil silinemedi."),!ok);
}
static void doApply(const std::wstring &own) {
  if(W) SetCursor(LoadCursor(0,IDC_WAIT)); const wchar_t *e=applyStyle(cur,SIZES[sizeIx],own); saveState();
  say(e?e:own.empty()?fill(tr(L"%s cursor applied. You can close the app.",L"%s imleci uygulandı. Programı kapatabilirsin."),nameOf(sel)):tr(L"Your own cursor was applied. You can close the app.",L"Kendi imlecin uygulandı. Programı kapatabilirsin."),e!=0);
}
static void click(int id) {
  if(id<0) return;
  if(id<SLOTS) { int it=slotItem(id); if(it<0) return; sel=it; cur=styleOf(it); rebuildTry(); }
  else if(id>=B_TAB&&id<B_TAB+CAT_N) { tab=id-B_TAB; page=0; layout(); }
  else if(id==B_PREV||id==B_NEXT) { page+=id==B_PREV?-1:1; layout(); }
  else if(id>=B_ANIM&&id<B_ANIM+ANIM_N) { cur.anim=id-B_ANIM; rebuildTry(); if(cur.anim) say(tr(L"Move your cursor over the large preview to see the animation.",L"Hareketi görmek için imleci büyük önizlemenin üstüne getir.")); }
  else if(id>=B_DEL&&id<B_DEL+SLOTS) { int it=slotItem(id-B_DEL); if(it>=MINE) removeSaved(it); }
  else if(id==B_SAVE) { std::wstring n=sel>=MINE?nameOf(sel):L""; if(askName(n)) { bool ok=saveMine(n,cur); int i=findMine(n); if(ok&&i>=0) { sel=MINE+i; showSel(); layout(); say(fill(tr(L"Saved “%s”. You can find it in the “Mine” tab.",L"“%s” kaydedildi. “Benim” sekmesinde duruyor."),n)); } else say(tr(L"Could not save the style.",L"Stil kaydedilemedi."),true); } }
  else if(id==B_FILL||id==B_FILL2) { if(pick(id==B_FILL?cur.c1:cur.c2)) { rebuildTry(); if(cur.anim==RAINBOW) say(tr(L"The Rainbow animation uses its own colors. Your color will show when you pick another animation.",L"Gökkuşağı hareketi kendi renklerini kullanır. Seçtiğin renk, hareketi değiştirince görünür.")); } }
  else if(id==B_GLOW) { cur.glow=!cur.glow; rebuildTry(); if(cur.anim==PULSE&&!cur.glow&&cur.shape!=PIXEL) say(tr(L"The Pulse animation keeps the glow on the arrow; it is off for the other cursors.",L"Nabız hareketi okta parıltıyı sürdürür; diğer imleçlerde kapandı.")); }
  else if(id>=B_SHAPE&&id<B_SHAPE+SHAPE_N) { cur.shape=id-B_SHAPE; rebuildTry(); }
  else if(id==B_EDGE) { if(pick(cur.edge)) rebuildTry(); }
  else if(id>=B_SIZE&&id<B_SIZE+4) { sizeIx=id-B_SIZE; rebuildTry(); }
  else if(id==B_LANG||id==B_LANG+1) { lang=id-B_LANG; setDword(K_APP,L"Dil",lang); layout(); say(idle()); }
  else if(id==B_APPLY) doApply(L"");
  else if(id==B_OWN) { wchar_t f[2048]=L""; OPENFILENAMEW o={sizeof o}; o.hwndOwner=W; o.lpstrFilter=tr(L"Cursor or image (*.cur, *.ani, *.png)\0*.cur;*.ani;*.png\0",L"İmleç veya resim (*.cur, *.ani, *.png)\0*.cur;*.ani;*.png\0"); o.lpstrFile=f; o.nMaxFile=2048; o.lpstrTitle=tr(L"Choose a cursor file",L"İmleç dosyası seç"); o.Flags=OFN_FILEMUSTEXIST|OFN_HIDEREADONLY|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT; if(GetOpenFileNameW(&o)) doApply(f); }
  else if(id==B_RESTORE) { if(restore()) say(tr(L"Your previous cursor is back.",L"Önceki imlecin geri geldi.")); else say(tr(L"Nothing has been applied yet, so there is no cursor to go back to.",L"Henüz bir şey uygulanmadı, dönülecek imleç yok."),true); }
  else if(id==B_DEFAULT) { applyDefault(); say(tr(L"The Windows cursor is back.",L"Windows'un kendi imleci geri geldi.")); }
  redraw();
}
// ---- klavye: Tab gruplar arasında, ok tuşları grup içinde gezer
static bool exists(int id) { for(auto &b:btns) if(b.id==id) return true; return false; }
static std::vector<int> groupIds(int g) {
  auto run=[](int a,int n){ std::vector<int> v; for(int i=0;i<n;i++) if(exists(a+i)) v.push_back(a+i); return v; };
  switch(g) { case 0: return run(B_TAB,CAT_N); case 1: return run(B_CARD,SLOTS); case 2: return run(B_PREV,2); case 3: return run(B_SHAPE,SHAPE_N); case 4: return {B_FILL,B_FILL2,B_EDGE}; case 5: return {B_GLOW};
    case 6: return run(B_ANIM,ANIM_N); case 7: return run(B_SIZE,4); case 8: return {B_SAVE}; case 9: return {B_OWN}; case 10: return run(B_LANG,2); case 11: return {B_RESTORE}; case 12: return {B_DEFAULT}; case 13: return {B_APPLY}; }
  return {};
}
static const int GROUPS=14;
static int groupOf(int id) { for(int g=0;g<GROUPS;g++) for(int i:groupIds(g)) if(i==id) return g; return -1; }
static bool chooses(int g) { return g==0||g==1||g==3||g==6||g==7||g==10; }      // ok tuşu gezerken seçer
static int entryOf(int g) {   // gruba girince odaklanan düğme: seçili olan, yoksa ilki
  auto v=groupIds(g); if(v.empty()) return -1; int want=g==0?B_TAB+tab:g==3?B_SHAPE+cur.shape:g==6?B_ANIM+cur.anim:g==7?B_SIZE+sizeIx:g==10?B_LANG+lang:-1;
  if(g==1) for(int i:v) if(slotItem(i)==sel) want=i; return std::find(v.begin(),v.end(),want)!=v.end()?want:v[0];
}
static void key(WPARAM w, bool shift) {
  if(!exists(foc)) foc=-1; int g=groupOf(foc);
  if(w==VK_TAB) { int n=g<0?(shift?0:GROUPS-1):g; do n=(n+(shift?GROUPS-1:1))%GROUPS; while(entryOf(n)<0); foc=entryOf(n); kbd=true; redraw(); }
  else if(w>=VK_LEFT&&w<=VK_DOWN) {
    if(g<0||g!=1&&groupIds(g).size()<2) { g=1; foc=entryOf(1); if(foc<0) return; } kbd=true;
    int cols=g==1?2:g==3||g==6?3:1, d=w==VK_LEFT?-1:w==VK_RIGHT?1:w==VK_UP?-cols:cols; auto v=groupIds(g); int n=(int)v.size(), i=(int)(std::find(v.begin(),v.end(),foc)-v.begin());
    if(g==1) { auto all=items(); n=(int)all.size(); i=all[page*SLOTS+i]==sel?page*SLOTS+i:-1; }          // kartlar sayfalar boyunca tek liste; seçili değilse önce odaktakini seç
    int j=i<0?page*SLOTS+foc:i+d; if(j<0||j>=n) { if(abs(d)>1) { redraw(); return; } j=(j+n)%n; } if(j==i) { redraw(); return; }
    if(g==1) { page=j/SLOTS; layout(); foc=j%SLOTS; } else foc=v[j];
    if(chooses(g)) click(foc); redraw();
  }
  else if(w==VK_RETURN) { if(g<0||!kbd||chooses(g)) click(B_APPLY); else click(foc); }                  // seçim gruplarında Enter uygular
  else if(w==VK_SPACE) { if(g<0||!kbd) return; if(g==1&&slotItem(foc)==sel) return; click(foc); }       // seçili karta basmak değişiklikleri silerdi
  else if(w==VK_DELETE) { int it=tab==BENIM?(g==1?slotItem(foc):sel):-1; if(it>=MINE) { removeSaved(it); if(!exists(foc)) foc=entryOf(1); redraw(); } }
}
static int hit(LPARAM l) { PointF p(GET_X_LPARAM(l)/S,GET_Y_LPARAM(l)/S); for(auto &b:btns) if(b.r.Contains(p)) return b.id; return -1; }
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch(m) {
    case WM_PAINT: { PAINTSTRUCT ps; HDC dc=BeginPaint(h,&ps); RECT r; GetClientRect(h,&r); if(r.right&&r.bottom){ Bitmap b(r.right,r.bottom,PixelFormat32bppPARGB); { Graphics g(&b); paint(g); } Graphics o(dc); o.DrawImage(&b,0,0,r.right,r.bottom); } EndPaint(h,&ps); return 0; }
    case WM_ERASEBKGND: return 1;
    case WM_MOUSEMOVE: { int n=hit(l); if(n!=hot){ hot=n; InvalidateRect(h,0,FALSE); } TRACKMOUSEEVENT t={sizeof t,TME_LEAVE,h,0}; TrackMouseEvent(&t); return 0; }
    case WM_MOUSELEAVE: hot=-1; InvalidateRect(h,0,FALSE); return 0;
    case WM_SETCURSOR: if(LOWORD(l)==HTCLIENT){ POINT p; GetCursorPos(&p); ScreenToClient(h,&p); int n=hit(MAKELPARAM(p.x,p.y)); SetCursor(n==B_STAGE?tryCur[0]:n>=B_TRY&&n<B_TRY+4?tryCur[n-B_TRY]:LoadCursor(0,n>=0?IDC_HAND:IDC_ARROW)); return TRUE; } break;
    case WM_LBUTTONUP: { int n=hit(l); kbd=false; if(groupOf(n)>=0) foc=n; click(n); return 0; }
    case WM_KEYDOWN: if(w==VK_ESCAPE) DestroyWindow(h); else key(w,GetKeyState(VK_SHIFT)<0); return 0;
    case WM_SETTINGCHANGE: if(l&&!wcscmp((const wchar_t*)l,L"ImmersiveColorSet")) loadTheme(); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(h,m,w,l);
}
int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int show) {
  GdiplusStartupInput in; ULONG_PTR tok; GdiplusStartup(&tok,&in,0);
  HDC dc=GetDC(0); S=GetDeviceCaps(dc,LOGPIXELSX)/96.f; ReleaseDC(0,dc); M=GetSystemMetrics(SM_CXCURSOR)/32.f;
  RECT wa; SystemParametersInfoW(SPI_GETWORKAREA,0,&wa,0); S=min(S,min((wa.bottom-wa.top)/(CH+42.f),(wa.right-wa.left)/(CW+16.f)));   // pencere ekrana sığsın
  if(migrate(localDir(L"CustomCursorApp"),localDir(L"Pointora"))) SystemParametersInfoW(SPI_SETCURSORS,0,0,SPIF_UPDATEINIFILE|SPIF_SENDCHANGE);
  loadState(); layout(); rebuildTry();
  WNDCLASSW c={}; c.lpfnWndProc=proc; c.hInstance=hi; c.lpszClassName=L"Pointora"; c.hIcon=LoadIconW(hi,MAKEINTRESOURCEW(1)); RegisterClassW(&c);
  DWORD st=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX; RECT r={0,0,(LONG)(CW*S),(LONG)(CH*S)}; AdjustWindowRect(&r,st,FALSE); int ww=r.right-r.left, wh=r.bottom-r.top;
  W=CreateWindowW(c.lpszClassName,L"Pointora",st,wa.left+max(0L,(wa.right-wa.left-ww)/2),wa.top+max(0L,(wa.bottom-wa.top-wh)/2),ww,wh,0,0,hi,0);
  loadTheme(); ShowWindow(W,show); MSG m; while(GetMessageW(&m,0,0,0)>0){ TranslateMessage(&m); DispatchMessageW(&m); }
  return 0;
}
