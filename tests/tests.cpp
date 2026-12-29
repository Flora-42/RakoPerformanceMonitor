#define RAKO_TEST
#include "../src/core.h"
#include <d3d11.h>
#include "../src/main.cpp"
ofstream logFile;
int failures=0;
void logLine(S s){logFile<<utf(s)<<endl;}
void test(bool value,S what){logLine((value?L"PASS ":L"FAIL ")+what);if(!value)failures++;}
void dispatchTest(){MSG m;while(PeekMessageW(&m,0,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}}
void spin(int ms){Tick until=now()+ms;do{dispatchTest();Sleep(10);}while(now()<until);}
S value(int i){auto& v=engine.m[i].v;return v.multi.size()?num(v.multi.size())+L" items "+fmt(L"%.1f",v.multi[0]):formatValue(v,v.x,3)+L" "+v.unit+L" "+v.explanation();}
void bitmap(HDC dc,int w,int h,S path){
 BITMAPINFO b{};b.bmiHeader={sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};void* p=nullptr;
 HDC mem=CreateCompatibleDC(dc);auto bm=CreateDIBSection(mem,&b,DIB_RGB_COLORS,&p,0,0);auto old=SelectObject(mem,bm);
 BitBlt(mem,0,0,w,h,dc,0,0,SRCCOPY);
 BITMAPFILEHEADER f{0x4d42,DWORD(54+w*h*4),0,0,54};ofstream file(fs::path(path),ios::binary);file.write((char*)&f,14);file.write((char*)&b.bmiHeader,40);file.write((char*)p,w*h*4);
 SelectObject(mem,old);DeleteObject(bm);DeleteDC(mem);
}
void capture(){
 auto h=settings;RECT r;GetClientRect(h,&r);auto dc=GetDC(h),mem=CreateCompatibleDC(dc);auto b=CreateCompatibleBitmap(dc,r.right,r.bottom);auto o=SelectObject(mem,b);
 PrintWindow(h,mem,PW_CLIENTONLY|2);bitmap(mem,r.right,r.bottom,(db.english?L"build/en":L"build/page")+num(ui.page)+L".bmp");SelectObject(mem,o);DeleteObject(b);DeleteDC(mem);ReleaseDC(h,dc);
}
int present(int seconds=0,int mode=0){
 HWND h=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,L"STATIC",L"Rako DirectX test",WS_POPUP,5,5,106,60,0,0,GetModuleHandleW(0),0);
 ShowWindow(h,SW_SHOWNOACTIVATE);
 DXGI_SWAP_CHAIN_DESC d{};d.BufferDesc.Width=106;d.BufferDesc.Height=60;d.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;d.SampleDesc.Count=1;d.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;d.BufferCount=2;d.OutputWindow=h;d.Windowed=TRUE;d.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
 IDXGISwapChain* sc;ID3D11Device* dev;ID3D11DeviceContext* ctx;
 if(FAILED(D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&d,&sc,&dev,nullptr,&ctx)))return 3;
 ID3D11Texture2D* tex=nullptr;ID3D11RenderTargetView* view=nullptr;
 sc->GetBuffer(0,IID_PPV_ARGS(&tex));dev->CreateRenderTargetView(tex,nullptr,&view);
 float color[]={.04f,.1f,.14f,1.f};Tick t=now();int count=0;
 Stats sample;sample.init(511,60);LARGE_INTEGER f{},stamp{};QueryPerformanceFrequency(&f);
 while(now()-t<(seconds?seconds*1000+3500:5500)){dispatchTest();ctx->ClearRenderTargetView(view,color);if(SUCCEEDED(sc->Present(0,0))){count++;if(seconds&&now()-t>=3000){QueryPerformanceCounter(&stamp);sample.add(stamp.QuadPart/double(f.QuadPart));}}Sleep(seconds?7:15);}
 if(seconds){
  ofstream result("build/d3d.csv",ios::app);result<<char('A'+mode)<<","<<sample.q.size()<<","<<sample.get(AVG)<<","<<sample.get(L1)<<","<<sample.get(L01)<<","<<sample.get(JITTER)<<endl;
 }
 view->Release();tex->Release();sc->Release();ctx->Release();dev->Release();DestroyWindow(h);return count;
}
S desktopName;
PROCESS_INFORMATION spawn(fs::path p,S arg){
 PROCESS_INFORMATION pi{};STARTUPINFOW si{sizeof(si)};S cmd=L"\""+p.wstring()+L"\" "+arg;
 if(!desktopName.empty())si.lpDesktop=desktopName.data();
 CreateProcessW(p.c_str(),cmd.data(),0,0,FALSE,CREATE_NO_WINDOW,0,0,&si,&pi);if(pi.hThread)CloseHandle(pi.hThread);return pi;
}
DWORD handles(HANDLE h){DWORD n=0;GetProcessHandleCount(h,&n);return n;}
DWORD gdi(HANDLE h){return GetGuiResources(h,GR_GDIOBJECTS);}
void verifyLanguages(){
 auto config=fs::absolute(L"build/language.rako");
 string old="0 0\n[Old\non11=1\n";
 ofstream(config,ios::binary)<<"RAKO1 "<<Store::check(old)<<"\n"<<old;
 Store prior;test(prior.read(config)&&!prior.english&&prior.list[0].cfg.ip(key(CPU)),L"legacy profile defaults to Chinese");
 db.reset();cfg().set(key(CPU,L"graph"),1);cfg()[key(CPU,L"alias")]=L"My CPU";
 apply(false);spin(700);openSettings();spin(100);capture();
 auto select=[&](int i){
  HWND combo=ui.language;
  ComboBox_SetCurSel(combo,i);
  SendMessageW(settings,WM_COMMAND,MAKEWPARAM(GetDlgCtrlID(combo),CBN_SELCHANGE),(LPARAM)combo);
 };
 test(!db.english&&getText(ui.children.front())==L"常规",L"default language");
 auto* q=engine.m[CPU].history.get();auto ticks=counts.ticks;auto start=counts.etw;
 select(1);
 test(q&&q==engine.m[CPU].history.get()&&counts.ticks==ticks&&counts.etw==start,L"no sampler restart or history loss");
 spin(90);
 test(db.english&&getText(ui.children.front())==L"General"&&ComboBox_GetCurSel(ui.language)==1,L"English selected from settings");
 test(db.list[1].displayName()==L"Balanced"&&cfg().str(key(CPU,L"alias"))==L"My CPU",L"preset names translated and user labels preserved");
 test(engine.m[CTEMP].v.explanation().starts_with(L"No reliable"),L"cached sensor availability text translated");
 bool all=true;
 for(int i=0;i<N;i++)for(auto ch:S(metricName(i)))if(ch>=0x4e00&&ch<=0x9fff)all=false;
 test(all,L"all 65 English metric names");
 bool labels=false,custom=false;for(auto& l:canvas.prev){if(l.name==L"GPU temp")labels=true;if(l.name==L"My CPU")custom=true;}
 test(labels&&custom,L"overlay refreshed immediately");
 cfg().erase(key(CPU,L"alias"));cfg().erase(key(CPU,L"graph"));apply(false);
 spin(100);if(canvas.dc)bitmap(canvas.dc,canvas.w,canvas.h,L"build/en-overlay.bmp");
 for(int j=0;j<11;j++){
  ui.page=j;ui.fill();spin(45);capture();
  wchar_t nav[100]{};ListBox_GetText(ui.nav,j,nav);
  test(S(nav)==pages[j].en&&getText(ui.children.front())==nav,L"English page "+S(nav));
  for(auto h:ui.children){
   wchar_t cls[50]{};GetClassNameW(h,cls,50);S text=getText(h);
   if(text.empty()||(S(cls)!=L"Static"&&S(cls)!=L"Button"))continue;
   HDC dc=GetDC(h);auto font=SelectObject(dc,(HFONT)SendMessageW(h,WM_GETFONT,0,0));RECT r{};GetClientRect(h,&r);
   int width=r.right,height=r.bottom;
   if(S(cls)==L"Button")width-=GetWindowLongW(h,GWL_STYLE)&BS_AUTOCHECKBOX?20:5;
   r.right=width;DrawTextW(dc,text.c_str(),-1,&r,DT_CALCRECT|DT_NOPREFIX|DT_WORDBREAK);
   if(r.bottom>height||r.right>width)logLine(L"Check layout "+num(j)+L" "+text);
   SelectObject(dc,font);ReleaseDC(h,dc);
  }
 }
 flushSettings();Store saved;test(saved.read(home)&&saved.english,L"language persisted");
 useProfile(0);spin(50);test(englishUI()&&db.list[db.active].displayName()==L"Ultra Light",L"language is global across profiles");
 ui.page=0;ui.fill();select(0);spin(80);
 test(!englishUI()&&getText(ui.children.front())==L"常规"&&ComboBox_GetCurSel(ui.language)==0,L"switch back to Chinese");
 DestroyWindow(settings);shutdown();logLine(L"failures "+num(failures));
}
void verify(){
 Stats z;z.init(511,10);for(int j=0;j<=1000;j++)z.add(10+j*.01);
 test(abs(z.get(FPS)-100)<.01&&abs(z.get(L1)-100)<.01&&abs(z.get(L01)-100)<.01&&abs(z.get(FTAVG)-10)<.01,L"rolling statistics");
 z.init(511,0);for(int j=0;j<=2000;j++)z.add(10+j*.02);
 test(z.q.size()<=52&&abs(z.get(L01)-50)<.01&&abs(z.get(AVG)-50)<.01,L"session bounded histogram");
 z.init(1,60);for(int j=0;j<40000;j++)z.add(100+j*.004);test(z.q.size()<=251&&z.bins.empty()&&!z.count,L"FPS-only history bounded at one second");
 db.reset();db.list[1].cfg[L"font"]=L"微软雅黑";test(db.save(home)&&db.read(home)&&cfg()[L"font"]==L"微软雅黑",L"round trip UTF8");
 ofstream(home)<<"broken";test(db.load(home)&&db.active==1&&db.list.size()==4,L"corrupt recovery");
 bool backup=false;for(auto& f:fs::directory_iterator(home.parent_path()))if(f.path().wstring().find(L"check.rako.bad-")!=S::npos)backup=true;test(backup,L"backup original");
 for(auto& s:screens)logLine(s.title()+fmt(L" (%d,%d)",s.rect.left,s.rect.top));
 for(auto& a:adapters())logLine(a.name+L" "+a.luid);
 cfg()=preset(1);apply(false);spin(1200);
 logLine(L"Auto candidate "+engine.game.name);if(canvas.dc)bitmap(canvas.dc,canvas.w,canvas.h,L"build/overlay.bmp");
 auto flags=GetWindowLongPtrW(overlay,GWL_EXSTYLE);
 test((flags&WS_EX_TOPMOST)&&(flags&WS_EX_NOACTIVATE)&&(flags&WS_EX_TRANSPARENT)&&IsWindowVisible(overlay),L"overlay styles, visible");
 for(auto& s:screens){
  cfg()[L"screen"]=s.id;for(int k=0;k<10;k++){cfg().set(L"anchor",k);positionOverlay();RECT r{};GetWindowRect(overlay,&r);
   if(r.left<s.work.left||r.right>s.work.right||r.top<s.work.top||r.bottom>s.work.bottom)failures++;}
  logLine(L"anchors 0-9 DPI "+num(canvas.dpi)+L" failures so far "+num(failures));
 }
 cfg()[L"screen"]=L"offline";cfg().set(L"fallback",1);positionOverlay();test(!IsWindowVisible(overlay),L"missing monitor hides");cfg().set(L"fallback",0);positionOverlay();test(IsWindowVisible(overlay)&&cfg().str(L"screen")==L"offline",L"fallback preserves physical id");
 cfg()=preset(1);cfg().set(L"alpha",0);apply(false);bool ink=false,empty=false;
 for(int j=0;j<canvas.w*canvas.h;j++){auto pixel=((U*)canvas.pixels)[j];ink|=(pixel>>24)>230;empty|=(pixel>>24)==0;}
 test(ink&&empty,L"transparent background and opaque text");
 cfg().clear();apply(false);
 for(int i=0;i<N;i++){
  cfg().set(key(i),1);engine.configure(true);engine.tick(now());int enabled=0;for(auto& a:engine.m)enabled+=a.on;
  if(enabled!=1||!engine.m[i].on)failures++;
  cfg().clear();engine.configure(true);if(engine.active||engine.gpu.lib||engine.game.bits||engine.game.frames.session||engine.game.hook||engine.disk.q||engine.m[i].history||engine.wait(now()))failures++;
 }
 logLine(L"individual toggles "+num(N)+L" cumulative failures "+num(failures));
 cfg().set(key(CPU),1);cfg().set(key(CPU,L"graph"),1);cfg().set(key(CPU,L"warn"),1);
 apply(false);spin(650);test(engine.m[CPU].history&&counts.warn,L"history and threshold enabled");
 int temp=counts.cpuSensor,gpu=counts.nv,tw=counts.warn,scans=counts.targets;
 cfg().erase(key(CPU,L"graph"));cfg().erase(key(CPU,L"warn"));apply(false);spin(625);
 test(!engine.m[CPU].history&&tw==counts.warn&&gpu==counts.nv&&temp==counts.cpuSensor&&scans==counts.targets,L"disabled history freed, no color checks, NVML calls, CPU extension or game scanning");
 paused=true;apply(false);int t=counts.ticks;spin(1100);test(t==counts.ticks&&!engine.active,L"pause timer stopped");paused=false;
 cfg().clear();for(int j=CPU;j<N;j++)cfg().set(key(j),1);apply(false);spin(2100);for(int j=CPU;j<N;j++)logLine(num(j)+L" "+metricName(j)+L" = "+value(j));
 cfg().clear();cfg().set(key(GPU),1);apply(false);spin(1200);logLine(L"GPU Windows "+value(GPU));test(!engine.gpu.lib&&isfinite(engine.m[GPU].v.x),L"GPU-only uses Windows, no NVML");
 for(auto& a:adapters())if(a.vendor==0x8086){cfg()[L"adapter"]=a.name;engine.invalidate(GPU);apply(false);spin(1100);logLine(L"Intel GPU "+value(GPU));}
 cfg().clear();cfg().set(key(CTEMP),1);cfg().set(L"bridge",1);apply(false);logLine(L"optional CPU provider "+value(CTEMP));
 cfg().clear();cfg().set(key(GPU),1);cfg().set(key(GTEMP),1);cfg().set(key(POWER),1);apply(false);auto prev=engine.gpu.lib;cfg().erase(key(GTEMP));apply(false);test(prev&&prev==engine.gpu.lib,L"NVML shared retained");cfg().clear();apply(false);test(!engine.gpu.lib,L"NVML unloaded");
 auto child=spawn(fs::absolute(L"build/tests.exe"),L"present");cfg()[L"target"]=num(child.dwProcessId);for(int i=0;i<CPU;i++)cfg().set(key(i),1);
 apply(false);spin(4200);for(int j=0;j<CPU;j++)logLine(S(metricName(j))+L" = "+value(j));
 test(engine.game.pid==child.dwProcessId&&engine.game.frames.session&&engine.m[FPS].v.x>1&&engine.m[L1].v.x>0,L"real D3D11 DXGI child, FPS and Low");
 WaitForSingleObject(child.hProcess,8000);DWORD sent=0;GetExitCodeProcess(child.hProcess,&sent);CloseHandle(child.hProcess);logLine(L"child presents "+num(sent));
 engine.game.next=0;pump();test(!engine.game.pid&&!engine.game.frames.session&&!engine.game.frames.worker.joinable(),L"target exit releases ETW and consumer");
 cfg()=preset(1);apply(false);spin(250);
 openSettings();spin(150);for(int j=0;j<11;j++){ui.page=j;ui.fill();spin(45);if(j==0||j==1||j==3||j==4||j==7)capture();}
 DestroyWindow(settings);dispatchTest();auto proc=GetCurrentProcess();auto h=handles(proc),g=gdi(proc);
 for(int k=0;k<6;k++){openSettings();for(int j=0;j<11;j++){ui.page=j;ui.fill();dispatchTest();}DestroyWindow(settings);dispatchTest();}
 spin(350);logLine(fmt(L"settings cycle handles %u -> %u GDI %u -> %u",h,handles(proc),g,gdi(proc)));
 test(gdi(proc)<=g+3&&handles(proc)<=h+6,L"settings lifetime");
 cfg().set(key(0,L"hot"),MAKEWORD(VK_F11,HOTKEYF_CONTROL|HOTKEYF_ALT));hotkeys(false);test(hotError.empty(),L"hotkey registration");
 cfg().set(key(1,L"hot"),MAKEWORD(VK_F11,HOTKEYF_CONTROL|HOTKEYF_ALT));hotkeys(false);test(!hotError.empty(),L"hotkey conflict");
 cfg().clear();cfg().set(key(CORE),1);cfg().set(key(CORE,L"graph"),1);apply(false);spin(1100);
 test(engine.m[CORE].series.size()==size_t(engine.cpu.n)&&!engine.m[CORE].series.empty(),L"core histories");
 cfg().clear();apply(false);test(engine.m[CORE].series.empty(),L"core histories freed");
 logLine(fmt(L"counts nv=%d cpuSensor=%d game=%d ticks=%d warn=%d draws=%d etw=%d",counts.nv,counts.cpuSensor,counts.targets,counts.ticks,counts.warn,counts.draw,counts.etw));
 shutdown();test(!engine.active&&!engine.gpu.lib&&!canvas.dc&&!engine.game.hook&&!engine.game.frames.session,L"shutdown");
 logLine(L"failures "+num(failures));
}
#include "overlay-tests.h"
bool scenes=false;
int bench(int secs,int first,int last);
int wmain(int argc,wchar_t** argv){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 S cmd=argc>1?argv[1]:L"verify";if(cmd==L"present")return present();
 if(cmd==L"rival")return rivalWindow();
 if(argc>2&&S(argv[2])==L"isolated"){
  // Never switch the user's input desktop or interact with their applications.
  desktopName=L"RakoTest-"+num(GetCurrentProcessId());
  auto desktop=CreateDesktopW(desktopName.c_str(),nullptr,nullptr,0,GENERIC_ALL,nullptr);
  if(!desktop||!SetThreadDesktop(desktop))return 4;
 }
 if(cmd==L"scene"&&argc>=4)return present(_wtoi(argv[2]),_wtoi(argv[3]));
 scenes=cmd==L"scenes";
 if(scenes||cmd==L"bench")return bench(argc>2?_wtoi(argv[2]):10,argc>3?_wtoi(argv[3]):0,argc>4?_wtoi(argv[4]):9);
 CoInitializeEx(0,COINIT_APARTMENTTHREADED);Gdiplus::GdiplusStartupInput in;ULONG_PTR token;Gdiplus::GdiplusStartup(&token,&in,0);
 bool languages=cmd==L"languages",v2=cmd==L"v2",clockOnly=cmd==L"clock";
 logFile.open(clockOnly?"build/clock.log":v2?"build/v2.log":languages?"build/language.log":"build/check.log");home=fs::absolute(v2?L"build/v2.rako":languages?L"build/language.rako":L"build/check.rako");windowsInit();
 if(clockOnly)measureClock();else if(v2)verifyOverlay();else if(languages)verifyLanguages();else verify();
 Gdiplus::GdiplusShutdown(token);CoUninitialize();return failures?1:0;
}
#include "bench.h"
