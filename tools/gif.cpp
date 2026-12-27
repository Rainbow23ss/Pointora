// README'deki GIF'in kareleri: hareketli stiller, programın kendi çizimiyle, alt alta tek PNG'de. gif.py bunu GIF'e çevirir. Windows ayarlarına dokunmaz.
#define WinMain AppMain
#include "../imlec.cpp"
#undef WinMain
int main() {
  GdiplusStartupInput in; ULONG_PTR t; GdiplusStartup(&t,&in,0); S=M=1; T=DARK; lang=0;
  std::vector<int> v; for(int i=0;i<PRESET_N;i++) if(PRESETS[i].anim) v.push_back(i);
  const int cols=4, w=188, h=150, ad=32, ara=12, W0=cols*(w+ara)+ara, H0=(((int)v.size()+cols-1)/cols)*(h+ad+ara)+ara; Status st;
  Bitmap b(W0,H0*ARROW_FRAMES,PixelFormat32bppARGB);
  { Graphics g(&b); g.Clear(rgb(T.bg)); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetPixelOffsetMode(PixelOffsetModeHalf); g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    for(int f=0;f<ARROW_FRAMES;f++) for(size_t i=0;i<v.size();i++) { const Style &s=PRESETS[v[i]]; float x=(float)(ara+(i%cols)*(w+ara)), y=(float)(f*H0+ara+(i/cols)*(h+ad+ara));
      RectF r(x,y,(float)w,(float)(h+ad)); GraphicsPath p; rr(p,r,10); SolidBrush face(rgb(T.btn)); g.FillPath(&face,&p);
      { GraphicsState q=g.Save(); g.SetClip(&p); split(g,RectF(x,y,(float)w,(float)h),0); g.Restore(q); }
      const int px=128; int cx=(int)x+w/2-px/2+12, cy=(int)y+h/2-px/2+6;
      if(s.shape==PIXEL) { Bitmap *c=render(ARROW,s,px,f); g.DrawImage(c,cx,cy,px,px); delete c; }
      else { GraphicsState q=g.Save(); g.TranslateTransform((float)cx,(float)cy); g.ScaleTransform(px/32.f,px/32.f); drawVector(g,ARROW,s,f,f/(float)ARROW_FRAMES); g.Restore(q); }
      text(g,nameOf(v[i]).c_str(),RectF(x,y+h,(float)w,(float)ad),15,T.ink,true); } }
  CLSID png; CLSIDFromString(L"{557CF406-1A04-11D3-9A73-0000F81EF32E}",&png); st=b.Save(L"build/gif.png",&png,(const EncoderParameters*)0); return st==Ok?0:1;
}
