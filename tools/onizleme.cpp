// Bütün stillerin 17 imlecini, ardından hareketli okların karelerini tek PNG'ye çizer. Windows ayarlarına dokunmaz.
#define WinMain AppMain
#include "../imlec.cpp"
#undef WinMain
int main(int argc, char **argv) {
  GdiplusStartupInput in; ULONG_PTR t; GdiplusStartup(&t,&in,0);
  std::vector<int> moving; for(int i=0;i<PRESET_N;i++) if(PRESETS[i].anim) moving.push_back(i);
  const int C=64, N=48, rows=PRESET_N+(int)moving.size(); Bitmap b(ROLE_N*C,rows*C,PixelFormat32bppARGB); Status st;
  { Graphics g(&b); g.Clear(rgb(0xFFFFFF));
    auto cell=[&](int x,int y,int role,const Style &s,int frame) {
      SolidBrush q(rgb((x+y)&1?0x2A2E37:0xE9EBE6)); g.FillRectangle(&q,x*C,y*C,C,C);
      Bitmap *c=render(role,s,N,frame); g.DrawImage(c,x*C+(C-N)/2,y*C+(C-N)/2,N,N); delete c; };
    for(int y=0;y<PRESET_N;y++) for(int x=0;x<ROLE_N;x++) cell(x,y,x,PRESETS[y],x==ARROW?4:2);
    for(int y=0;y<(int)moving.size();y++) for(int f=0;f<ARROW_FRAMES;f++) cell(f,PRESET_N+y,ARROW,PRESETS[moving[y]],f); }
  wchar_t out[MAX_PATH]; MultiByteToWideChar(CP_ACP,0,argc>1?argv[1]:"onizleme.png",-1,out,MAX_PATH);
  CLSID png; CLSIDFromString(L"{557CF406-1A04-11D3-9A73-0000F81EF32E}",&png);
  st=b.Save(out,&png,(const EncoderParameters*)0); return st==Ok?0:1;
}
