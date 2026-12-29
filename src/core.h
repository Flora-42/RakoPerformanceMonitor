#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#include <winsock2.h>
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <commdlg.h>
#include <shcore.h>
#include <shellscalingapi.h>
#include <objidl.h>
#include <gdiplus.h>
#include <dxgi1_2.h>
#include <evntrace.h>
#include <evntcons.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <powrprof.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <netioapi.h>
#include <wbemidl.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <winioctl.h>
#include <dwmapi.h>
#include <algorithm>
#include <array>
#include <vector>
#include <deque>
#include <memory>
#include <map>
#include <string>
#include <cmath>
#include <functional>
#include <numeric>
#include <mutex>
#include <thread>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <set>
using namespace std;
namespace fs=std::filesystem;
using S=wstring;
using U=unsigned;
using Tick=ULONGLONG;
constexpr double GiB=1073741824.;
Tick now(){return GetTickCount64();}
S num(auto i){return to_wstring(i);}
S fmt(const wchar_t* f,...){wchar_t b[1024]{};va_list a;va_start(a,f);_vsnwprintf_s(b,_TRUNCATE,f,a);va_end(a);return b;}
S lower(S s){CharLowerBuffW(s.data(),(DWORD)s.size());return s;}
S wide(const string& s,UINT cp=CP_UTF8){int n=MultiByteToWideChar(cp,0,s.data(),(int)s.size(),0,0);S w(n,0);MultiByteToWideChar(cp,0,s.data(),(int)s.size(),w.data(),n);return w;}
string utf(const S& s){int n=WideCharToMultiByte(CP_UTF8,0,s.data(),(int)s.size(),0,0,0,0);string b(n,0);WideCharToMultiByte(CP_UTF8,0,s.data(),(int)s.size(),b.data(),n,0,0);return b;}
enum Id {FPS,AVG,HI,LO,L1,L01,FT,FTAVG,JITTER,GAME,PID,
 CPU,LOGICAL,CORE,MHZ,COREMHZ,CTEMP,CORESENS,PKGTEMP,CPOWER,PKGW,CFAN,CMODEL,
 GPU,GTEMP,HOT,MTEMP,POWER,LIMIT,GCLK,MCLK,RPM,FAN,GMODEL,ENC,DEC,
 RAMUSED,RAMTOTAL,RAMFREE,RAMP,RAM,COMMIT,
 VRUSED,VRTOTAL,VRFREE,VRP,VRAM,SHARED,
 READS,WRITES,ACTIVE,DTEMP,FREEGB,
 UP,DOWN,NET,BAT,RATE,STATUS,AC,LEFTMIN,SELFCPU,SELFMEM,UPTIME,WALLCLOCK,N};
// Select translations when drawing so a language change never resets a sampler.
bool englishUI();
const wchar_t* tr(const wchar_t* zh,const wchar_t* en){return englishUI()?en:zh;}
struct TextPair {
 const wchar_t *zh=nullptr,*en=nullptr;
 const wchar_t* get()const{return tr(zh,en);}
 bool empty()const{return !zh;}
};
constexpr TextPair metricNames[]={
 {L"FPS",L"FPS"},{L"平均 FPS",L"Avg FPS"},{L"最高 FPS",L"Max FPS"},{L"最低 FPS",L"Min FPS"},{L"1% Low",L"1% Low"},{L"0.1% Low",L"0.1% Low"},{L"帧时间",L"Frame time"},{L"平均帧时间",L"Avg frame time"},{L"帧时间波动",L"Frame time SD"},{L"游戏进程",L"Game process"},{L"进程 PID",L"Process ID"},
 {L"CPU",L"CPU"},{L"逻辑处理器",L"Logical CPUs"},{L"物理核心",L"CPU cores"},{L"CPU 频率",L"CPU clock"},{L"各核频率",L"Core clocks"},{L"CPU 温度",L"CPU temp"},{L"各核温度",L"Core temps"},{L"CPU 封装温度",L"CPU package temp"},{L"CPU 功耗",L"CPU power"},{L"CPU 封装功耗",L"CPU package power"},{L"CPU 风扇",L"CPU fan"},{L"CPU 型号",L"CPU model"},
 {L"GPU",L"GPU"},{L"GPU 温度",L"GPU temp"},{L"GPU 热点",L"GPU hotspot"},{L"显存温度",L"VRAM temp"},{L"GPU 功耗",L"GPU power"},{L"功耗上限",L"Power limit"},{L"核心频率",L"Core clock"},{L"显存频率",L"Memory clock"},{L"GPU 风扇",L"GPU fan"},{L"风扇比例",L"Fan speed"},{L"GPU 型号",L"GPU model"},{L"视频编码",L"Video encode"},{L"视频解码",L"Video decode"},
 {L"已用 RAM",L"RAM used"},{L"总 RAM",L"Total RAM"},{L"可用 RAM",L"Free RAM"},{L"RAM 占用率",L"RAM usage"},{L"RAM",L"RAM"},{L"已提交",L"Committed"},
 {L"已用 VRAM",L"VRAM used"},{L"总 VRAM",L"Total VRAM"},{L"可用 VRAM",L"Free VRAM"},{L"显存占用率",L"VRAM usage"},{L"VRAM",L"VRAM"},{L"共享显存",L"Shared GPU memory"},
 {L"磁盘读取",L"Disk read"},{L"磁盘写入",L"Disk write"},{L"磁盘活动",L"Disk activity"},{L"磁盘温度",L"Disk temp"},{L"磁盘剩余",L"Disk free"},
 {L"上传",L"Upload"},{L"下载",L"Download"},{L"网络适配器",L"Adapter"},{L"电池",L"Battery"},{L"充放电",L"Battery power"},{L"供电状态",L"Power source"},{L"外接电源",L"AC power"},{L"剩余续航",L"Time left"},{L"自身 CPU",L"App CPU"},{L"自身内存",L"App memory"},{L"运行时间",L"Uptime"},{L"当前时间",L"Local time"}};
static_assert(size(metricNames)==N);
const wchar_t* metricName(int id){return metricNames[id].get();}
S group(int i){return i<CPU?tr(L"游戏",L"Game"):i<GPU?L"CPU":i<RAMUSED?L"GPU":i<VRUSED?L"RAM":i<READS?L"VRAM":i<UP?tr(L"磁盘",L"Disk"):i<BAT?tr(L"网络",L"Network"):i<SELFCPU?tr(L"电池",L"Battery"):i<WALLCLOCK?tr(L"程序",L"App"):tr(L"时钟",L"Clock");}
using Dict=map<S,S,less<>>;
struct Config:Dict {
 S str(const S& k,S def=L"")const{auto p=find(k);return p==end()?def:p->second;}
 int ip(const S& k,int d=0,int l=0,int h=1)const{auto p=find(k);return p==end()?d:clamp(_wtoi(p->second.c_str()),l,h);}
 double real(const S& k,double d=0)const{auto p=find(k);if(p==end())return d;double v=_wtof(p->second.c_str());return isfinite(v)?clamp(v,-1e8,1e8):d;}
 void set(const S& k,int a){(*this)[k]=num(a);}
 bool pass()const{return ip(L"pass",1);}
 bool drag()const{return !pass()&&ip(L"drag");}
 void normalizePointer(){
  // Legacy profiles implicitly allowed dragging when unlocked and interactive.
  if(!contains(L"drag"))set(L"drag",!pass()&&!ip(L"locked",1));
  else if(pass()&&ip(L"drag"))set(L"drag",0);
 }
};
S key(int i,S s=L"on"){return s+num(i);}
vector<int> defaultOrder(){vector<int> v={FPS,L1,GPU,GTEMP,POWER,CPU,CTEMP,RAM,VRAM,FT,WALLCLOCK};for(int i=0;i<N;i++)if(find(v.begin(),v.end(),i)==v.end())v.push_back(i);return v;}
vector<int> orderOf(const Config& c){wistringstream is(c.str(L"order"));vector<int> v;int x;while(is>>x&&x>=0&&x<N&&find(v.begin(),v.end(),x)==v.end())v.push_back(x);if(v.size()==WALLCLOCK&&find(v.begin(),v.end(),WALLCLOCK)==v.end())v.push_back(WALLCLOCK);
 return v.size()==N?v:defaultOrder();}
Config preset(int n){
 Config c;c.set(L"drag",0);c.set(L"ms",n==0?1000:n==2?2000:500);
 auto o=defaultOrder();for(int i=0;i<(n==0?3:n==2?2:10);i++)c[key(n==0?int(array{FPS,GPU,CPU}[i]):n==2?int(array{CPU,RAM}[i]):o[i])]=L"1";
 c.set(L"eco",n==2);return c;
}
constexpr TextPair builtins[]={TextPair{L"极致轻量",L"Ultra Light"},TextPair{L"均衡",L"Balanced"},TextPair{L"电池节能",L"Battery Saver"},TextPair{L"自定义",L"Custom"}};
struct Profile{
 S name;Config cfg;
 S displayName()const{
  if(!cfg.ip(L"userName"))for(auto& label:builtins)if(name==label.zh)return label.get();
  return name;
 }
};
struct Store{
 vector<Profile> list;int active=1; bool battery=false,english=false;
 Store(){reset();}
 void reset(){list.clear();for(int i=0;i<4;i++)list.push_back({builtins[i].zh,preset(i)});active=1;battery=false;}
 static U check(const string& s){U a=2166136261u;for(unsigned char c:s)a=(a^c)*16777619u;return a;}
 bool save(fs::path p){
  string b=to_string(active)+" "+to_string(battery)+(english?" en\n":" zh\n");for(auto& a:list){b+="["+utf(a.name)+"\n";for(auto& [k,v]:a.cfg)b+=utf(k)+"="+utf(v)+"\n";}
  auto t=p;t+=L".tmp";ofstream f(t,ios::binary);f<<"RAKO1 "<<check(b)<<"\n"<<b;f.close();
  return f&&MoveFileExW(t.c_str(),p.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
 }
 bool read(fs::path p){
  ifstream f(p,ios::binary|ios::ate);if(!f||f.tellg()>2*1024*1024||f.tellg()<10)return false;f.seekg(0);
  string h;getline(f,h);string b((istreambuf_iterator<char>(f)),{});if(h!="RAKO1 "+to_string(check(b)))return false;
  istringstream is(b);int a;bool bat;if(!(is>>a>>bat))return false;getline(is,h);
  // Legacy RAKO1 files have no language token. The default remains Simplified Chinese.
  if(!h.empty()&&h!=" en"&&h!=" zh")return false;
  bool useEnglish=h==" en";vector<Profile> v;
  while(getline(is,h)){if(h.empty()||h.size()>8192||h.find_first_of("\r\0",0,2)!=string::npos)return false;
   if(h[0]=='['){if(v.size()>=32||h.size()==1)return false;v.push_back({wide(h.substr(1)),{}});}
   else {auto j=h.find('=');if(v.empty()||!j||j==string::npos||j>60)return false;v.back().cfg[wide(h.substr(0,j))]=wide(h.substr(j+1));}}
  if(a<0||a>=(int)v.size())return false;for(auto& profile:v)profile.cfg.normalizePointer();list=move(v);active=a;battery=bat;english=useEnglish;return true;
 }
 bool load(fs::path p){if(read(p))return true;error_code ec;if(fs::exists(p,ec)){fs::path q=p;q+=L".bad-"+num(now());fs::copy_file(p,q,ec);if(ec)return false;}reset();return save(p);}
} db;
bool englishUI(){return db.english;}
Config& cfg(){return db.list[db.active].cfg;}
struct Value {
 double x=NAN;S text,unit;vector<double> multi;
 TextPair reason{},state{};
 void no(TextPair why,S code={}){*this={};reason=why;text=move(code);}
 S explanation()const{return reason.empty()?S{}:reason.get()+text;}
 void label(TextPair label){*this={};state=label;}
 void put(double a,S u=L""){*this={a,{},move(u)};}
 void label(S s){*this={NAN,move(s)};}
};
struct TracePoint{Tick t;double x;};
struct Item{
 bool on=false,graph=false,warn=false;
 int interval=0,failures=0,seconds=30,cap=120;
 Tick due=0;Value v;unique_ptr<deque<TracePoint>> history;
 vector<deque<TracePoint>> series;
 void forget(){history.reset();vector<deque<TracePoint>>().swap(series);}
 void record(Tick t){
  if(!graph)return;
  auto append=[&](auto& q,double x){
   while(!q.empty()&&t-q.front().t>seconds*1000ull)q.pop_front();
   if(isfinite(x)){while(q.size()>=size_t(cap))q.pop_front();q.push_back({t,x});}
  };
  if(v.multi.empty()){
   if(!history&&isfinite(v.x))history=make_unique<deque<TracePoint>>();
   if(history)append(*history,v.x);
  }else{
   series.resize(v.multi.size());for(size_t i=0;i<v.multi.size();i++)append(series[i],v.multi[i]);
  }
 }
};
#ifdef RAKO_TEST
struct Counts{int nv=0,cpuSensor=0,targets=0,ticks=0,warn=0,draw=0,etw=0,clockReads=0,probes=0,raises=0;} counts;
#define COUNT(k) (++counts.k)
#else
#define COUNT(k) ((void)0)
#endif
Tick launched=now();
HWND owner,overlay,settings;
HINSTANCE inst;
fs::path home,exe;
bool paused=false,visible=true,keep=false,editing=false;
constexpr UINT dirtyMsg=WM_APP+11,refreshMsg=WM_APP+12,gameMsg=WM_APP+13;
void syncTopmost();
void apply(bool save=true);
void rebuild();
void openSettings();
void scheduleSave();
void positionOverlay();
void render();
void toggleStartup();
bool startup();
void hotkeys(bool notify);
S hotError;
vector<S> split(S s,wchar_t sep=L';'){wistringstream is(s);vector<S> a;while(getline(is,s,sep))if(!s.empty())a.push_back(s);return a;}
