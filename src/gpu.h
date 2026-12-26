#pragma once
struct Adapter{S name,luid;U vendor,index;double dedicated;};
vector<Adapter> adapters(){
 vector<Adapter> list;IDXGIFactory1* f=nullptr;
 if(SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&f)))){
  IDXGIAdapter1* a;
  U nv=0;
  for(U i=0;f->EnumAdapters1(i,&a)==S_OK;++i){
   DXGI_ADAPTER_DESC1 d{};
   if(SUCCEEDED(a->GetDesc1(&d))&&!(d.Flags&DXGI_ADAPTER_FLAG_SOFTWARE)){
    S lid=fmt(L"luid_0x%08x_0x%08x",d.AdapterLuid.HighPart,d.AdapterLuid.LowPart);
    list.push_back({d.Description,lid,d.VendorId,d.VendorId==0x10de?nv++:0,d.DedicatedVideoMemory/GiB});
   }a->Release();
  }f->Release();
 }
 stable_sort(list.begin(),list.end(),[](auto& a,auto& b){return (a.vendor==0x10de)>(b.vendor==0x10de);});return list;
}
struct Pdh {
 PDH_HQUERY q=nullptr;PDH_HCOUNTER h=nullptr;vector<BYTE> buf;bool primed=false;
 void close(){if(q)PdhCloseQuery(q);q=nullptr;h=nullptr;primed=false;vector<BYTE>().swap(buf);}
 ~Pdh(){close();}
 double get(S path,const S& luid,S kind={}){
  if(!q&&(PdhOpenQueryW(nullptr,0,&q)||PdhAddEnglishCounterW(q,path.c_str(),0,&h))){close();return NAN;}
  if(PdhCollectQueryData(q))return NAN;
  if(!primed&&!kind.empty()){primed=true;return NAN;}
  DWORD bytes=(DWORD)buf.size(),n=0;auto fetch=[&]{return PdhGetFormattedCounterArrayW(h,PDH_FMT_DOUBLE|PDH_FMT_NOCAP100,&bytes,&n,(PDH_FMT_COUNTERVALUE_ITEM_W*)buf.data());};
  auto r=fetch();if(r==PDH_MORE_DATA&&bytes<16777216){buf.resize(bytes);r=fetch();}if(r)return NAN;
  auto p=(PDH_FMT_COUNTERVALUE_ITEM_W*)buf.data();map<S,double> sums;double val=NAN;
  for(U i=0;i<n;i++){
   S name=lower(p[i].szName);auto pos=name.find(luid);if(pos==S::npos||p[i].FmtValue.CStatus>1)continue;
   double x=p[i].FmtValue.doubleValue;
   if(kind.empty())return x/GiB;
   if(kind!=L"*"&&name.find(kind)==S::npos)continue;
   auto z=sums[name.substr(pos)]+=x;if(isnan(val)||z>val)val=z;
  }return isfinite(val)?clamp(val,0.,100.):NAN;
 }
};
struct Gpu {
 HMODULE lib=nullptr;using Dev=void*;Dev dev=nullptr;bool init=false,opened=false,tried=false;
 Adapter a{};S choice;Pdh shared,dedicated,engine;
 using Fn=int(__cdecl*)(void);
 template<class... Args> int call(const char* name,Args... args){
  COUNT(nv);auto fn=(int(__cdecl*)(Args...))GetProcAddress(lib,name);return fn?fn(args...):-1;
 }
 void release(){if(init)call("nvmlShutdown");if(lib)FreeLibrary(lib);lib=nullptr;dev=nullptr;tried=init=false;}
 void close(){release();shared.close();dedicated.close();engine.close();opened=false;a={};}
 ~Gpu(){close();}
 void configure(bool on,bool needNv,bool sh,bool mem,bool eng){
  S id=cfg().str(L"adapter");if(opened&&(!on||choice!=id))close();
  if(!sh)shared.close();if(!mem)dedicated.close();if(!eng)engine.close();
  if(!on)return;
  if(!opened){
   choice=id;opened=true;for(auto& d:adapters())if(id.empty()||d.name==id){a=d;break;}
  }
  if(!needNv){if(tried)release();return;}
  if(tried||a.vendor!=0x10de)return;
  tried=true;lib=LoadLibraryExW(L"nvml.dll",0,LOAD_LIBRARY_SEARCH_SYSTEM32);
  if(!lib||call("nvmlInit_v2"))return;init=true;
  U n=0;if(call("nvmlDeviceGetCount_v2",&n))return;
  for(U i=0;i<n;i++){Dev d=nullptr;if(call("nvmlDeviceGetHandleByIndex_v2",i,&d))continue;
   char luid[8]{};U mask=0;
   if(!call("nvmlDeviceGetLuid",d,luid,&mask)){
    LUID l;memcpy(&l,luid,8);if(fmt(L"luid_0x%08x_0x%08x",l.HighPart,l.LowPart)!=a.luid)continue;
   }else if(n!=1)continue;
   dev=d;engine.close();dedicated.close();break;
  }
 }
 struct Memory{uint64_t total,free,used;};
 void sample(auto due,auto val){
  bool readMem=false;double used=NAN,total=NAN,avail=NAN;double load=NAN;
  for(int i=GPU;i<=SHARED;i++)if((i<=DEC||i>=VRUSED)&&due(i)){
   auto& v=val(i);if(a.name.empty()){v.no(TextPair{L"找不到已选显卡，请重新选择",L"Selected GPU not found. Select another GPU."});continue;}
   if(i==GMODEL){v.label(a.name);continue;}
   if(i==SHARED){double z=shared.get(L"\\GPU Adapter Memory(*)\\Shared Usage",a.luid);if(isfinite(z))v.put(z,L"GiB");else v.no(TextPair{L"Windows 未公开共享显存计数器",L"Windows shared GPU memory counter unavailable."});continue;}
   if(i>=VRUSED){
    if(!readMem){readMem=true;Memory m{};
     if(dev&&!call("nvmlDeviceGetMemoryInfo",dev,&m)){total=m.total/GiB;used=m.used/GiB;avail=m.free/GiB;}
     else if(a.dedicated>0){total=a.dedicated;if(i!=VRTOTAL||due(VRUSED)||due(VRFREE)||due(VRP)||due(VRAM))used=dedicated.get(L"\\GPU Adapter Memory(*)\\Dedicated Usage",a.luid);avail=total-used;}
    }
    if(!(total>0)||(i!=VRTOTAL&&!isfinite(used))){v.no(TextPair{L"独立显存计数器不可用",L"Dedicated GPU memory counter unavailable."});continue;}
    if(i==VRP)v.put(100*used/total,L"%");else{v.put(i==VRTOTAL?total:i==VRFREE?avail:used,L"GiB");if(i==VRAM)v.text=fmt(L" / %.1f",total);}continue;
   }
   if(!dev&&(i==GPU||i==ENC||i==DEC)){
    if(i==GPU){load=engine.get(L"\\GPU Engine(*)\\Utilization Percentage",a.luid,L"*");}
    else {v.no(TextPair{L"编码和解码统计需要 NVML",L"Video encode and decode metrics require NVML."});continue;}
    if(isfinite(load))v.put(load,L"%");else v.no(TextPair{L"等待 Windows GPU 引擎计数器",L"Waiting for Windows GPU engine counters."});continue;
   }
   if(!dev){v.no(TextPair{L"需要 NVIDIA 显卡及可用的 NVML 驱动",L"Requires an NVIDIA GPU and a driver with NVML support."});continue;}
   U x=0,y=0;int r=-1;S unit=L"%";double scale=1;
   switch(i){
    case GPU:{U util[2]{};r=call("nvmlDeviceGetUtilizationRates",dev,util);x=util[0];break;}
    case GTEMP:r=call("nvmlDeviceGetTemperature",dev,0,&x);unit=L"°C";break;
    case HOT:v.no(TextPair{L"当前 NVML 接口未提供可靠热点读数",L"NVML does not provide a reliable hotspot reading."});continue;
    case MTEMP:{
     struct Field{U id,scope;long long stamp,latency;int type,status;uint64_t data;} field{82};
     r=call("nvmlDeviceGetFieldValues",dev,1,&field);if(!r){if(field.status||field.type!=1)r=-1;else x=(U)field.data;}unit=L"°C";break;}
    case POWER:case LIMIT:r=call(i==POWER?"nvmlDeviceGetPowerUsage":"nvmlDeviceGetPowerManagementLimit",dev,&x);unit=L"W";scale=.001;break;
    case GCLK:case MCLK:r=call("nvmlDeviceGetClockInfo",dev,i==GCLK?0:2,&x);unit=L"MHz";break;
    case RPM:{U info[3]={0x100000c,0,0};r=call("nvmlDeviceGetFanSpeedRPM",dev,info);x=info[2];unit=L"RPM";break;}
    case FAN:r=call("nvmlDeviceGetFanSpeed",dev,&x);break;
    case ENC:case DEC:r=call(i==ENC?"nvmlDeviceGetEncoderUtilization":"nvmlDeviceGetDecoderUtilization",dev,&x,&y);break;
   }
   if(r)v.no(TextPair{L"驱动或硬件未提供该项，NVML ",L"Unsupported by this GPU or driver. NVML code "},num(r));else v.put(x*scale,unit);
  }
 }
};
