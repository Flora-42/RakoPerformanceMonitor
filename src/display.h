#pragma once
struct Screen {S id,name,dev;RECT rect,work;int dpi;bool main;
 S title()const{return name+fmt(L"   %d × %d   %d%%",rect.right-rect.left,rect.bottom-rect.top,MulDiv(dpi,100,96))+(main?tr(L"   主屏",L"   Primary"):L"");}
};
vector<Screen> screens;
void displays(){
 screens.clear();
 EnumDisplayMonitors(0,0,[](HMONITOR m,HDC,LPRECT,LPARAM)->BOOL{
  MONITORINFOEXW mi{};mi.cbSize=sizeof(mi);if(!GetMonitorInfoW(m,&mi))return TRUE;
  DISPLAY_DEVICEW d{sizeof(d)};EnumDisplayDevicesW(mi.szDevice,0,&d,EDD_GET_DEVICE_INTERFACE_NAME);
  S dev=mi.szDevice,name=d.DeviceString,id=d.DeviceID;if(id.empty())id=dev;
  UINT x=96,y=96;GetDpiForMonitor(m,MDT_EFFECTIVE_DPI,&x,&y);
  screens.push_back({id,dev.substr(min<size_t>(11,dev.size()))+L" · "+name,dev,mi.rcMonitor,mi.rcWork,(int)x,(mi.dwFlags&1)!=0});return TRUE;
 },0);
 if(screens.empty())screens.push_back({L"",tr(L"主屏",L"Primary"),L"",{0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN)},{0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN)},96,true});
 stable_sort(screens.begin(),screens.end(),[](auto& a,auto& b){return a.main>b.main;});
}
Screen* selected(){
 auto id=cfg().str(L"screen");if(id.empty())return &screens.front();
 for(auto& s:screens)if(s.id==id)return &s;
 int policy=cfg().ip(L"fallback",0,0,2);
 if(policy==1)return nullptr;if(policy==2&&screens.size()>1)return &screens[1];return &screens.front();
}
POINT locate(const Screen& s,int w,int h){
 auto& c=cfg();RECT r=c.ip(L"work",1)?s.work:s.rect;int anchor=c.ip(L"anchor",2,0,9),a=anchor%3,b=anchor/3;
 auto px=[&](S k,int def){return MulDiv(c.ip(k,def,-32000,32000),s.dpi,96);};
 int mx=px(L"mx",20),my=px(L"my",20);
 int x=anchor==9?r.left+px(L"x",20):a==0?r.left+mx:a==1?(r.left+r.right-w)/2+mx:r.right-w-mx;
 int y=anchor==9?r.top+px(L"y",20):b==0?r.top+my:b==1?(r.top+r.bottom-h)/2+my:r.bottom-h-my;
 return {clamp<LONG>(x,r.left,max(r.left,r.right-w)),clamp<LONG>(y,r.top,max(r.top,r.bottom-h))};
}
U rgb(S s,U def){
 if(s.empty())return def;
 int r,g,b;if(swscanf_s(s.c_str(),L"%d,%d,%d",&r,&g,&b)==3&&U(r|g|b)<=255)return (r<<16)|(g<<8)|b;
 if(s.front()==L'#')s.erase(0,1);
 if(s.size()!=6||s.find_first_not_of(L"0123456789ABCDEFabcdef")!=S::npos)return def;
 return wcstoul(s.c_str(),nullptr,16);
}
S hexColor(U v){return fmt(L"#%06X",v);}
const wchar_t* colorKeys[]={L"bg",L"label",L"value",L"unit",L"line",L"edge"};
struct Theme {TextPair name;U colors[6];int alpha;};
Theme themes[]={
 {TextPair{L"NVIDIA 风格",L"NVIDIA style"},{0x101412,0xd5ded5,0xa6ee48,0xc6d2c6,0x455242,0x76b900},82},
 {TextPair{L"透明白字",L"White on transparent"},{0,0xffffff,0xffffff,0xffffff,0xffffff,0xffffff},0},
 {TextPair{L"透明黑字",L"Black on transparent"},{0xffffff,0,0,0,0,0},0},
 {TextPair{L"深色半透明",L"Translucent dark"},{0x10151f,0xc4cddd,0xffffff,0xafbbd1,0x586175,0x8999bc},83},
 {TextPair{L"浅色半透明",L"Translucent light"},{0xffffff,0x434b58,0x111928,0x576579,0xc1c9d6,0x677286},85},
 {TextPair{L"简洁科技",L"Tech"},{0x071827,0x9bc6d5,0x58eddf,0x93bacc,0x285267,0x47b5c4},88}};
void theme(int i){auto& c=cfg();for(int j=0;j<6;j++)c[colorKeys[j]]=hexColor(themes[i].colors[j]);c.set(L"alpha",themes[i].alpha);c.set(L"theme",i);c.set(L"textAlpha",100);c.set(L"opacity",100);}
U valueColor(int i,double x,U normal){
 auto& c=cfg();normal=rgb(c.str(key(i,L"color")),normal);if(!engine.m[i].warn||!isfinite(x))return normal;
 COUNT(warn);bool low=c.ip(key(i,L"below"));double warn=c.real(key(i,L"yellow"),80),red=c.real(key(i,L"red"),95);
 if(low?x<=red:x>=red)return rgb(c.str(key(i,L"danger")),0xff655e);
 if(low?x<=warn:x>=warn)return rgb(c.str(key(i,L"caution")),0xffc553);return normal;
}
S formatValue(const Value& v,double x,int digits){
 if(!v.state.empty())return v.state.get();
 if(!isfinite(x))return !v.reason.empty()||v.text.empty()?L"N/A":v.text;
 return fmt(L"%.*f",digits,x)+v.text;
}
struct Line{
 int id;S name,text,unit;U color;int band;double x;int sub=-1;
 bool operator==(const Line& b)const{return id==b.id&&name==b.name&&text==b.text&&unit==b.unit&&color==b.color&&band==b.band;}
};
struct Canvas {
 HDC dc=nullptr;HBITMAP bitmap=nullptr;HGDIOBJ old=nullptr;void* pixels=nullptr;
 int w=0,h=0,dpi=0;vector<Line> prev;bool force=true;
 void free(){if(dc){SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);}dc=nullptr;w=h=0;prev.clear();force=true;}
 ~Canvas(){free();}
 bool resize(int x,int y){
  if(w==x&&h==y&&dc)return true;free();BITMAPINFO b{};b.bmiHeader={sizeof(BITMAPINFOHEADER),x,-y,1,32,BI_RGB};
  dc=CreateCompatibleDC(0);bitmap=CreateDIBSection(dc,&b,DIB_RGB_COLORS,&pixels,0,0);if(!bitmap||!dc){free();return false;}
  old=SelectObject(dc,bitmap);w=x;h=y;return true;
 }
 void paint(){
  using namespace Gdiplus;
  auto& c=cfg();auto s=selected();int hide=c.ip(L"nogame",0,0,2);
  if(!visible||!s||(!engine.game.pid&&engine.game.bits&&hide==2)){ShowWindow(overlay,SW_HIDE);free();return;}
  int scale=s->dpi;auto px=[&](int a){return MulDiv(a,scale,96);};
  int alpha=c.ip(L"textAlpha",100,0,100)*255/100;
  auto col=[&](int j){return rgb(c.str(colorKeys[j]),themes[0].colors[j]);};
  U val=col(2),lab=col(1),unit=col(3),divider=col(4),bg=col(0),border=col(5);
  bool grouped=c.ip(L"group"),heads=c.ip(L"heads"),graph=false;
  auto order=orderOf(c);if(grouped||heads)stable_sort(order.begin(),order.end(),[](int i,int j){static int starts[]={0,CPU,GPU,RAMUSED,VRUSED,READS,UP,BAT,SELFCPU,WALLCLOCK};return upper_bound(begin(starts),end(starts),i)<upper_bound(begin(starts),end(starts),j);});
  vector<Line> lines;S last;
  for(int i:order){
   if(!c.ip(key(i))||(hide==1&&i<CPU&&!engine.game.pid))continue;
   auto& a=engine.m[i];auto& v=a.v;S name=c.ip(L"labels",1)?c.str(key(i,L"alias")):L"";if(name.empty()&&c.ip(L"labels",1))name=metricName(i);
   if(heads&&group(i)!=last){last=group(i);lines.push_back({-1,last,L"",L"",val,0,0});}
   int digits=c.ip(key(i,L"digits"),c.ip(L"digits",i>=FT&&i<=JITTER?2:(v.unit==L"GiB"||v.unit==L"MiB/s"||i==SELFCPU)?1:0,0,4),0,4);
   int band=a.graph?px(c.ip(key(i,L"height"),24,8,160)):0;graph|=a.graph;
   auto add=[&](S label,double x,int sub=-1){lines.push_back({i,label,formatValue(v,x,digits),c.ip(L"units",1)&&isfinite(x)?v.unit:L"",valueColor(i,x,val),band,x,sub});};
   if(v.multi.empty())add(name,v.x);else for(int j=0;j<(int)v.multi.size();j++)add(name+L" "+num(j),v.multi[j],j);
  }
  if(lines.empty()){ShowWindow(overlay,SW_HIDE);free();return;}
  if(!force&&!graph&&scale==dpi&&lines==prev&&IsWindowVisible(overlay))return;
  COUNT(draw);dpi=scale;
  int sz=px(c.ip(L"size",15,8,64)),pad=px(c.ip(L"pad",13,0,80)),gap=px(c.ip(L"gap",4,0,60)),gutter=px(c.ip(L"gutter",20,0,140));
  int layout=c.ip(L"layout",0,0,2);int cols=layout==1?c.ip(L"cols",2,1,12):layout==2?(int)lines.size():1;
  cols=min(cols,(int)lines.size());
  int lineH=int(ceil(sz*1.55))+gap;
  int maxw=s->rect.right-s->rect.left,maxh=s->rect.bottom-s->rect.top;
  int width=px(c.ip(L"width",236,48,4096));bool autoW=c.ip(L"autoW",1);
  if(autoW){
   width=px(236);for(auto& l:lines){
    int total=0;for(wchar_t ch:l.name+l.text+l.unit)total+=ch>255?100:63;
    width=max(width,sz*(total+130)/100+gutter+pad*2);
   }
   if(layout==2)cols=min(cols,max(1,maxw/width));
  }
  int rows=((int)lines.size()+cols-1)/cols;
  vector<int> tops(rows+1,pad);for(int r=0;r<rows;r++){
   int band=0;for(int k=r*cols;k<min((int)lines.size(),(r+1)*cols);k++)band=max(band,lines[k].band);
   tops[r+1]=tops[r]+lineH+band;
  }
  int height=c.ip(L"autoH",1)?tops.back()+pad-gap:px(c.ip(L"height",320,32,4096));
  if(!resize(clamp(width*cols,1,min(8192,maxw)),clamp(height,1,min(8192,maxh))))return;
  width=w/cols;
  {
   Bitmap surface(w,h,w*4,PixelFormat32bppPARGB,(BYTE*)pixels);Graphics g(&surface);
   g.Clear(Color(0,0,0,0));g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
   auto color=[](U v,int a){return Color((a<<24)|v);};
   GraphicsPath box;int radius=min({px(20),w-2,h-2});
   if(c.ip(L"round",1)&&radius>0){int r=radius;box.AddArc(1,1,r,r,180,90);box.AddArc(w-r-1,1,r,r,270,90);box.AddArc(w-r-1,h-r-1,r,r,0,90);box.AddArc(1,h-r-1,r,r,90,90);box.CloseFigure();}
   else box.AddRectangle(Gdiplus::Rect(0,0,w-1,h-1));
   SolidBrush back(color(bg,c.ip(L"alpha",82,0,100)*255/100));g.FillPath(&back,&box);
   if(c.ip(L"border")){Pen edge(color(border,c.ip(L"edgeAlpha",65,0,100)*255/100),1.f);g.DrawPath(&edge,&box);}
   S family=c.str(L"font",L"Microsoft YaHei UI");int style=c.ip(L"bold")?FontStyleBold:FontStyleRegular;
   Font normal(family.c_str(),(REAL)sz,style,UnitPixel),fallback(L"Microsoft YaHei UI",(REAL)sz,style,UnitPixel);
   Font digits(L"Consolas",sz*1.08f,style,UnitPixel);Font* main=normal.GetLastStatus()==Ok?&normal:&fallback;
   StringFormat sf(StringFormat::GenericTypographic());sf.SetFormatFlags(StringFormatFlagsNoWrap);sf.SetLineAlignment(StringAlignmentCenter);sf.SetTrimming(StringTrimmingEllipsisCharacter);
   auto measure=[&](S text,Font* f){RectF b;g.MeasureString(text.c_str(),-1,f,PointF(),&sf,&b);return int(ceil(b.Width))+2;};
   bool shadow=c.ip(L"shadow"),stroke=c.ip(L"stroke"),bars=c.ip(L"bars"),seps=c.ip(L"lines");
   auto draw=[&](S text,Font* f,U rgb,int x,int y,int len,StringAlignment align){
    if(text.empty()||len<=0)return;RectF r((REAL)x,(REAL)y,(REAL)len,(REAL)(lineH-gap));sf.SetAlignment(align);
    SolidBrush ink(color(rgb,alpha)),shade(color(0,alpha*3/4));
    if(stroke||shadow)for(auto p:{POINT{1,1},POINT{-1,0},POINT{0,-1},POINT{0,1},POINT{1,0}}){auto t=r;t.Offset((REAL)p.x,(REAL)p.y);g.DrawString(text.c_str(),-1,f,t,&sf,&shade);if(!stroke)break;}
    g.DrawString(text.c_str(),-1,f,r,&sf,&ink);
   };
   for(int j=0;j<(int)lines.size();j++){
    auto& l=lines[j];int row=j/cols,y=tops[row],x=j%cols*width+pad,end=(j%cols+1)*width-pad;if(y>=h)break;
    if(l.id<0){draw(l.name,main,val,x,y,end-x,StringAlignmentNear);continue;}
    if(seps&&row){Pen pen(color(divider,alpha/2));g.DrawLine(&pen,x,y-gap/2,end,y-gap/2);}
    int uw=l.unit.empty()?0:measure(l.unit,main)+px(4);Font* f=(l.id==WALLCLOCK||isfinite(l.x))&&c.ip(L"mono",1)?&digits:main;
    int vw=measure(l.text,f)+px(3),nw=l.name.empty()?0:measure(l.name,main);
    int align=c.ip(L"align",2,0,2),start=x+min(nw,(end-x)/2)+(nw?gutter:0);
    start=min(start,end-uw);int right=end-uw;
    if(align<2&&vw<right-start){if(align==1)start+=(right-start-vw)/2;right=start+vw;}
    draw(l.name,main,lab,x,y,max(0,min(nw,right-min(vw,(end-x)/2)-x-px(4))),StringAlignmentNear);
    draw(l.text,f,l.color,start,y,right-start,StringAlignmentFar);draw(l.unit,main,unit,right,y,uw,StringAlignmentFar);
    if(bars&&isfinite(l.x)&&engine.m[l.id].v.unit==L"%"){Pen pen(color(l.color,alpha),2);g.DrawLine(&pen,x,y+lineH-2,x+int((end-x)*clamp(l.x/100,0.,1.)),y+lineH-2);}
    if(l.band){
     auto& a=engine.m[l.id];
     if((l.sub<0&&!a.history)||l.sub>=(int)a.series.size())continue;
     auto& q=l.sub<0?*a.history:a.series[l.sub];if(q.size()<2)continue;
     double hi=0,lo=0;for(auto& p:q){hi=max(hi,p.x);lo=min(lo,p.x);}if(hi==lo)hi=lo+1;
     Pen pen(color(rgb(c.str(key(l.id,L"curve")),l.color),alpha),1.5f);
     PointF prevPoint;for(size_t i=0;i<q.size();i++){
      PointF pt(REAL(x+(end-x)*double(q[i].t-q.front().t)/max<Tick>(1,q.back().t-q.front().t)),REAL(y+lineH+2+(l.band-5)*((hi-q[i].x)/(hi-lo))));
      if(i)g.DrawLine(&pen,prevPoint,pt);prevPoint=pt;
     }
    }
   }
  }
  POINT pos=locate(*s,w,h),zero{};SIZE size{w,h};BLENDFUNCTION blend{AC_SRC_OVER,0,(BYTE)(c.ip(L"opacity",100,0,100)*255/100),AC_SRC_ALPHA};
  if(!editing)UpdateLayeredWindow(overlay,0,&pos,&size,dc,&zero,0,&blend,ULW_ALPHA);
  if(!IsWindowVisible(overlay))ShowWindow(overlay,SW_SHOWNOACTIVATE);
  prev=move(lines);force=false;
 }
} canvas;
void render(){canvas.paint();syncTopmost();}
void positionOverlay(){canvas.force=true;render();}
