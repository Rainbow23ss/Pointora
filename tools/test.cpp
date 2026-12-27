// Hızlı denetim: stiller, tıklama noktası, .ani yapısı, kayıtlı stiller. İmleç ayarlarına dokunmaz; kayıt için ayrı bir deneme anahtarı kullanır ve siler.
#define WinMain AppMain
#include "../imlec.cpp"
#undef WinMain
#include <cstdio>
static int bad_=0; static void ok(bool c, const char *n) { if(!c){ bad_++; printf("HATA  %s\n",n); } }
static DWORD at(const Bytes &b, size_t o) { DWORD v; memcpy(&v,&b[o],4); return v; }
static bool same(const Style &a, const Style &b) { return a.shape==b.shape&&a.c1==b.c1&&a.c2==b.c2&&a.edge==b.edge&&a.glow==b.glow&&a.anim==b.anim; }
int main() {
  GdiplusStartupInput in; ULONG_PTR t; GdiplusStartup(&t,&in,0); char m[200];
  K_APP=L"Software\\PointoraTest"; K_STY=L"Software\\PointoraTest\\Stiller"; const wchar_t *gercek=K_CUR; RegDeleteTreeW(HKEY_CURRENT_USER,K_APP);
  // kategoriler
  int cnt[CAT_N]={}; for(auto &p:PRESETS) cnt[p.cat]++; ok(PRESET_N==24,"24 stil"); for(int i=0;i<BENIM;i++) ok(cnt[i]==SLOTS,"kategori basina 8 stil");
  for(int i=0;i<PRESET_N;i++) for(int j=0;j<i;j++) ok(wcscmp(PRESETS[i].name,PRESETS[j].name)!=0,"stil adi tekrari");
  for(int i=0;i<PRESET_N;i++) ok((PRESETS[i].cat==HAREKETLI)==(PRESETS[i].anim!=STILL),"hareketli stiller kendi kategorisinde");
  // tiklama noktasi: her sekilde okun ucunda, dolu pikselde
  for(int i=0;i<PRESET_N;i++) for(int role:{ARROW,HELP,WORKING}) for(int n:{32,48,64,96}) { Bitmap *b=render(role,PRESETS[i],n); Img im=toImg(b,hotspot(role,PRESETS[i])); delete b; int best=9999;
    for(int y=0;y<n;y++) for(int x=0;x<n;x++) if(im.px[(y*n+x)*4+3]>200) best=min(best,x+y);
    sprintf(m,"tiklama noktasi: stil %d rol %d boyut %d (%d,%d) uc=%d",i,role,n,im.hx,im.hy,best); ok(im.px[(im.hy*n+im.hx)*4+3]>120&&abs(im.hx+im.hy-best)<=max(2,n/12),m); }
  // duzenleyici: her sekil x parilti secimi gorunur bir sey degistirir, tiklama noktasi dolu pikselde kalir
  for(int sh=0;sh<SHAPE_N;sh++) for(int k=0;k<ANIM_N;k++) { Style a=PRESETS[0],b; a.shape=sh; a.anim=k; b=a; b.glow=true; sprintf(m,"parilti: sekil %d hareket %d",sh,k); ok(k==PULSE&&sh!=PIXEL||makeCur(ARROW,a,4,{32})!=makeCur(ARROW,b,4,{32}),m); ok(makeCur(HAND,a,0,{32})!=makeCur(HAND,b,0,{32}),m);
    for(int n:{32,48,64,96}) { Bitmap *q=render(ARROW,b,n); Img im=toImg(q,hotspot(ARROW,b)); delete q; ok(im.px[(im.hy*n+im.hx)*4+3]>120,m); } }
  // yerlesim: dugmeler pencerenin icinde ve ust uste degil
  for(lang=0;lang<2;lang++) for(tab=0;tab<BENIM;tab++) { layout(); for(size_t i=0;i<btns.size();i++) { RectF a=btns[i].r; sprintf(m,"dugme %d pencere disinda",btns[i].id); ok(a.X>=0&&a.Y>=0&&a.GetRight()<=CW&&a.GetBottom()<=CH,m);
    for(size_t j=0;j<i;j++) { RectF c=btns[j].r; c.Inflate(-.5f,-.5f); sprintf(m,"dugme %d ile %d ust uste",btns[i].id,btns[j].id); ok(!a.IntersectsWith(c),m); } } }
  // dil: iki dilde de yazilar dugmelere sigar, eksik ad yok
  { Bitmap bb(8,8,PixelFormat32bppARGB); Graphics g(&bb); auto en=[&](const wchar_t *t,float px,bool kalin){ return text(g,t,RectF(0,0,2000,40),px,0,kalin,StringAlignmentNear); };
    auto sig=[&](int id,const wchar_t *t,float px,bool kalin,float bosluk){ for(auto &b:btns) if(b.id==id) { float w=en(t,px,kalin); sprintf(m,"dil %d: dugme %d yazisi sigmiyor (%.0f > %.0f)",lang,id,w,b.r.Width-bosluk); ok(*t&&w<=b.r.Width-bosluk,m); } };
    for(lang=0;lang<2;lang++) { tab=0; layout(); for(int i=0;i<CAT_N;i++) sig(B_TAB+i,CAT_NAMES[lang][i],13,true,0); for(int i=0;i<ANIM_N;i++) sig(B_ANIM+i,ANIM_NAMES[lang][i],12.5f,true,0); for(int i=0;i<SHAPE_N;i++) sig(B_SHAPE+i,SHAPE_NAMES[lang][i],12.5f,false,25); for(int i=0;i<4;i++) sig(B_SIZE+i,SIZE_NAMES[lang][i],12.5f,true,0);
      for(int i=0;i<2;i++) sig(B_LANG+i,LANG_NAMES[i],12.5f,true,0); sig(B_RESTORE,tr(L"Previous cursor",L"Önceki imlece dön"),13,false,4); sig(B_DEFAULT,tr(L"Windows cursor",L"Windows imleci"),13,false,4); for(int i=0;i<PRESET_N;i++) sig(B_CARD,(nameOf(i)+L" •").c_str(),13,true,6); }
    lang=0; for(int i=0;i<PRESET_N;i++) for(int j=0;j<i;j++) ok(nameOf(i)!=nameOf(j),"Ingilizce stil adi tekrari"); }
  // dil: ilk acilis Ingilizce, secim hatirlanir
  lang=1; loadState(); ok(lang==0&&status.find(L"Your cursor")==0,"kayit yokken Ingilizce acilir"); click(B_LANG+1); ok(lang==1&&nameOf(0)==L"Gece","Turkce secilir"); lang=0; loadState(); ok(lang==1&&status.find(L"Program")==0,"Turkce hatirlanir"); click(B_LANG); lang=1; loadState(); ok(lang==0&&nameOf(0)==L"Night","Ingilizceye donulur");
  tab=0; layout();
  // tema: yazilar iki temada da okunur (WCAG 4,5:1)
  auto lum=[](DWORD c){ double v=0,k[]={.2126,.7152,.0722}; for(int i=0;i<3;i++){ double x=((c>>(16-8*i))&255)/255.0; v+=k[i]*(x<=.03928?x/12.92:pow((x+.055)/1.055,2.4)); } return v; };
  auto con=[&](DWORD a,DWORD b){ double x=lum(a),y=lum(b); return (max(x,y)+.05)/(min(x,y)+.05); };
  for(const Theme &q:{LIGHT,DARK}) { for(DWORD z:{q.bg,q.panel,q.btn}) for(DWORD y:{q.ink,q.mute,q.accText,q.err}) { sprintf(m,"kontrast %06lX / %06lX = %.2f",y,z,con(y,z)); ok(con(y,z)>=4.5,m); } sprintf(m,"dugme yazisi %.2f",con(0xFFFFFF,q.acc)); ok(con(0xFFFFFF,q.acc)>=4.5,m); }
  // klavye: Tab butun gruplari dolasir ve basa doner, ok tuslari grup icinde secer
  sel=0; cur=PRESETS[0]; foc=-1; std::vector<int> gez; for(int i=0;i<13;i++) { key(VK_TAB,false); gez.push_back(foc); } int ilk=gez[0]; key(VK_TAB,false); ok(foc==ilk&&ilk==B_TAB,"Tab basa doner"); for(int id:{B_CARD,B_SHAPE,B_FILL,B_GLOW,B_ANIM,B_SIZE,B_SAVE,B_OWN,B_LANG,B_RESTORE,B_DEFAULT,B_APPLY}) ok(std::find(gez.begin(),gez.end(),id)!=gez.end(),"Tab her gruba ugrar");
  key(VK_TAB,true); ok(foc==B_APPLY,"Shift+Tab geri gider");
  foc=B_CARD; key(VK_RIGHT,false); ok(sel==1&&foc==1,"sag ok sonraki stil"); key(VK_DOWN,false); ok(foc==3&&sel==slotItem(3),"asagi ok bir satir iner"); int once_=sel; foc=6; sel=slotItem(6); key(VK_DOWN,false); ok(foc==6,"alt sinirda kalir"); (void)once_;
  foc=B_SHAPE+CLASSIC; cur=PRESETS[0]; sel=0; key(VK_RIGHT,false); ok(cur.shape==ROUND&&changed(),"ok sekli klavyeyle, degistirildi isareti"); foc=B_CARD; key(VK_SPACE,false); ok(changed(),"bosluk secili karttaki degisikligi silmez"); click(B_CARD); ok(!changed(),"karta tiklamak ilk haline dondurur");
  foc=B_GLOW; kbd=true; key(VK_SPACE,false); ok(cur.glow,"bosluk pariltiyi acar"); foc=B_SIZE; key(VK_LEFT,false); ok(sizeIx==3,"boyut sarar"); foc=B_TAB; key(VK_RIGHT,false); ok(tab==RENKLI&&foc==B_TAB+1,"sekme"); foc=B_FILL; key(VK_RIGHT,false); ok(foc==B_FILL2,"renk dugmeleri arasinda gezer"); foc=B_LANG; key(VK_RIGHT,false); ok(lang==1&&foc==B_LANG+1,"dil klavyeyle"); key(VK_RIGHT,false); ok(lang==0,"dil geri doner");
  sel=0; sizeIx=0; cur=PRESETS[0]; tab=0; page=0; foc=-1; kbd=false; layout();
  // hareket: kareler farkli, dongu dikissiz, .ani boyutlari tutarli
  for(int i=0;i<PRESET_N;i++) for(int r:{ARROW,WAITING,WORKING}) { const Style &s=PRESETS[i]; if(frameCount(r,s)<2) continue; Bytes a=makeAni(r,s,{32}); sprintf(m,"ani yapisi: stil %d rol %d",i,r);
    ok(at(a,4)+8==a.size()&&at(a,24)==(DWORD)frameCount(r,s)&&at(a,60)+64==a.size(),m);
    HCURSOR c=(HCURSOR)CreateIconFromResourceEx(a.data(),(DWORD)a.size(),FALSE,0x00030000,32,32,0); ok(c!=0,"Windows .ani'yi bellekten aciyor"); if(c) DestroyCursor(c); }
  for(int k=1;k<ANIM_N;k++) for(int sh=0;sh<SHAPE_N;sh++) { Style s=PRESETS[0]; s.shape=sh; s.anim=k; Bytes a=makeCur(ARROW,s,0,{32}),b=makeCur(ARROW,s,5,{32}); sprintf(m,"tek renkli stilde de hareket gorunur: hareket %d sekil %d",k,sh); ok(a!=b,m); }
  for(auto &p:PRESETS) for(float x:{0.f,.3f,.9f}) { DWORD a=tone(p,x,0),b=tone(p,x,1); for(int q:{0,8,16}) ok(abs((int)((a>>q)&255)-(int)((b>>q)&255))<=3,"dongu dikissiz"); }
  // kayitli stiller
  Style s=PRESETS[4]; s.c1=s.c2=0xFFFF00; s.edge=0x8000FF; s.anim=SHINE; loadMine(); ok(mine.empty(),"basta bos");
  ok(saveMine(L"Şimşek",s)&&mine.size()==1&&mine[0].name==L"Şimşek"&&same(mine[0].s,s),"kaydet ve oku");
  s.anim=FLOW; ok(saveMine(L"şimşek",s)&&mine.size()==1&&mine[0].name==L"şimşek"&&same(mine[0].s,s),"ayni ad ustune yazar"); if(bad_) printf("  kayit sayisi %d, ad kodu %04X\n",(int)mine.size(),mine.empty()?0:mine[0].name[0]);
  for(const wchar_t *n:{L"Çilek",L"Deniz",L"Ada",L"a\\b",L"Iğdır",L"İnci",L"Zil",L"Boş",L"Can"}) saveMine(n,s); ok(mine.size()==10&&mine[0].name==L"a\\b"||mine[0].name==L"Ada","siralama");
  tab=BENIM; page=0; ok(pages()==2&&slotItem(7)>=MINE,"sayfalama"); layout(); sel=slotItem(7); foc=7; key(VK_RIGHT,false); ok(page==1&&foc==0&&sel==slotItem(0),"ok tusu sonraki sayfaya gecer"); key(VK_LEFT,false); ok(page==0&&foc==7,"geri doner");
  for(size_t i=0;i<btns.size();i++) for(size_t j=0;j<i;j++) { int x=btns[i].id,y=btns[j].id; if(y>=B_DEL&&y<B_DEL+SLOTS&&x==y-B_DEL) continue; RectF c=btns[j].r; c.Inflate(-.5f,-.5f); sprintf(m,"sayfali duzende %d ile %d ust uste",x,y); ok(!btns[i].r.IntersectsWith(c),m); } page=1; ok(slotItem(1)>=MINE&&slotItem(2)==-1,"ikinci sayfa"); page=9; layout(); ok(page==1,"sayfa sinirlanir");
  sel=MINE+findMine(L"Zil"); sizeIx=2; cur=s; cur.edge=0x123456; saveState(); sel=0; sizeIx=0; cur=PRESETS[0]; saveMine(L"Aaa",s); loadState(); ok(nameOf(sel)==L"Zil"&&sizeIx==2&&cur.edge==0x123456&&cur.anim==FLOW&&tab==BENIM&&page==1,"secim ada gore geri gelir");
  ok(deleteMine(L"Zil")&&findMine(L"Zil")<0,"sil"); loadState(); ok(sel==-1&&cur.edge==0x123456,"silinen secim: gorunum kalir");
  DWORD bozuk[7]={1,99,0,0,0,0,0}; size_t once=mine.size(); RegSetKeyValueW(HKEY_CURRENT_USER,K_STY,L"Bozuk",REG_BINARY,bozuk,sizeof bozuk); loadMine(); ok(mine.size()==once,"bozuk kayit atlanir");
  DWORD eski[5]={4,1,0xFFFF00,0xFFFF00,0x8000FF}; RegSetKeyValueW(HKEY_CURRENT_USER,K_APP,L"Secim",REG_BINARY,eski,sizeof eski); loadState(); ok(sel==4&&sizeIx==1&&cur.c1==0xFFFF00&&cur.shape==PLANE&&cur.glow&&!cur.anim&&tab==RENKLI,"eski surumun kaydi okunur");
  // eski addan tasima: gercek imlec ayari yerine deneme anahtari ve gecici klasor kullanir
  { const wchar_t *kok=L"Software\\PointoraTest2"; RegDeleteTreeW(HKEY_CURRENT_USER,kok); K_CUR=L"Software\\PointoraTest2\\Cursors"; K_OLD=L"Software\\PointoraTest2\\Eski"; K_APP=L"Software\\PointoraTest2\\Yeni"; K_STY=L"Software\\PointoraTest2\\Yeni\\Stiller";
    wchar_t tp[MAX_PATH]; GetTempPathW(MAX_PATH,tp); std::wstring k=std::wstring(tp)+L"cca_test_"+std::to_wstring(GetCurrentProcessId()),a=k+L"_eski",b=k+L"_yeni";
    auto var=[](const wchar_t *key){ HKEY h; if(RegOpenKeyExW(HKEY_CURRENT_USER,key,0,KEY_READ,&h)) return false; RegCloseKey(h); return true; };
    auto str=[](const wchar_t *name){ wchar_t v[1024]=L""; DWORD n=sizeof v; RegGetValueW(HKEY_CURRENT_USER,K_CUR,name,RRF_RT_REG_SZ|RRF_RT_REG_EXPAND_SZ|RRF_NOEXPAND,0,v,&n); return std::wstring(v); };
    ok(!migrate(a,b)&&!var(K_APP),"tasinacak sey yoksa dokunmaz");
    auto kur=[&]{ setDword(K_OLD,L"Secim",7); setDword(L"Software\\PointoraTest2\\Eski\\Yedek",L"CursorBaseSize",48); setDword(L"Software\\PointoraTest2\\Eski\\Stiller",L"Ad",3); CreateDirectoryW(a.c_str(),0); writeFile(a+L"\\Arrow.ani",Bytes(5,1)); setStr(L"Arrow",a+L"\\Arrow.ani"); setStr(L"Hand",L"%SystemRoot%\\cursors\\aero_link.cur"); };
    kur(); CreateDirectoryW(b.c_str(),0); ok(migrate(a,b),"tasir"); ok(!var(K_OLD)&&getDword(K_APP,L"Secim",0)==7&&getDword(L"Software\\PointoraTest2\\Yeni\\Yedek",L"CursorBaseSize",0)==48&&getDword(K_STY,L"Ad",0)==3,"secim, yedek ve stiller yeni adda");
    ok(str(L"Arrow")==b+L"\\Arrow.ani"&&GetFileAttributesW(str(L"Arrow").c_str())!=INVALID_FILE_ATTRIBUTES&&GetFileAttributesW(a.c_str())==INVALID_FILE_ATTRIBUTES,"imlec yolu yeni klasorde"); ok(str(L"Hand")==L"%SystemRoot%\\cursors\\aero_link.cur"&&str(L"")==L"Pointora","baska imlece dokunmaz"); ok(!migrate(a,b),"ikinci acilista bir sey yapmaz");
    setDword(K_APP,L"Secim",9); kur(); ok(!migrate(a,b)&&getDword(K_APP,L"Secim",0)==9&&var(K_OLD)&&str(L"Arrow")==a+L"\\Arrow.ani","yeni kayit varsa ustune yazmaz");
    for(auto &d:{a,b}) { DeleteFileW((d+L"\\Arrow.ani").c_str()); RemoveDirectoryW(d.c_str()); } RegDeleteTreeW(HKEY_CURRENT_USER,kok); K_CUR=gercek; K_APP=L"Software\\PointoraTest"; }
  RegDeleteTreeW(HKEY_CURRENT_USER,K_APP); printf(bad_?"%d hata\n":"Tamam: butun denetimler gecti\n",bad_); return bad_!=0;
}
