#pragma once
struct MonitorCounter{
 PDH_HQUERY q{};PDH_HCOUNTER h{};vector<BYTE> data;
 MonitorCounter(const wchar_t* path){if(!PdhOpenQueryW(0,0,&q)&&!PdhAddEnglishCounterW(q,path,0,&h))PdhCollectQueryData(q);}
 ~MonitorCounter(){if(q)PdhCloseQuery(q);}
 double read(DWORD pid,bool rate){
  if(!h||PdhCollectQueryData(q))return NAN;
  DWORD n=0,len=(DWORD)data.size();auto get=[&]{return PdhGetFormattedCounterArrayW(h,PDH_FMT_DOUBLE|PDH_FMT_NOCAP100,&len,&n,(PDH_FMT_COUNTERVALUE_ITEM_W*)data.data());};
  auto r=get();if(r==PDH_MORE_DATA){data.resize(len);r=get();}if(r)return NAN;
  auto v=(PDH_FMT_COUNTERVALUE_ITEM_W*)data.data();S match=L"pid_"+num(pid)+L"_";double result=NAN;
  for(DWORD i=0;i<n;i++){auto& a=v[i];if(a.FmtValue.CStatus>1||!S(a.szName).starts_with(match))continue;
   if(isnan(result))result=0;if(rate)result=max(a.FmtValue.doubleValue,result);else result+=a.FmtValue.doubleValue/1048576.;}
  return result;
 }
};
uint64_t cpuTime(HANDLE h){FILETIME a,b,c,d;if(!GetProcessTimes(h,&a,&b,&c,&d))return 0;return ticks(c)+ticks(d);}
DWORD threads(DWORD id){
 HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);DWORD count=0;
 if(snap!=INVALID_HANDLE_VALUE){PROCESSENTRY32W e{sizeof(e)};if(Process32FirstW(snap,&e))do{if(e.th32ProcessID==id)count=e.cntThreads;}while(Process32NextW(snap,&e));CloseHandle(snap);}return count;
}
HWND ownWindow(DWORD pid){
 HWND h=FindWindowW(L"RakoMonitorHost",L"Rako");DWORD p=0;if(h)GetWindowThreadProcessId(h,&p);return pid==p?h:nullptr;
}
int bench(int secs,int first,int last){
 fs::path dir=fs::absolute(L"build/lab");fs::create_directories(dir);fs::path app=dir/L"RakoPerformanceMonitor.exe";
 if(auto win=FindWindowW(L"RakoMonitorHost",L"Rako")){
  DWORD id=0;GetWindowThreadProcessId(win,&id);HANDLE ph=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,id);
  wchar_t b[1024];DWORD n=1024;if(!ph||!QueryFullProcessImageNameW(ph,0,b,&n)||fs::path(b)!=app)return 3;
  PostMessageW(win,WM_CLOSE,0,0);if(WaitForSingleObject(ph,8000)!=WAIT_OBJECT_0)return 8;CloseHandle(ph);
 }
 fs::copy_file(L"release/RakoPerformanceMonitor.exe",app,fs::copy_options::overwrite_existing);
 string name=string(scenes?"dx-":"")+to_string(secs)+"s-"+to_string(first);
 ofstream csv("build/bench-"+name+".csv"),raw("build/detail-"+name+".csv");
 csv<<"mode,seconds,startup_ms,CPU_avg_pct,CPU_peak_pct,WS_MiB,PrivateWS_MiB,Commit_MiB,GPU_avg_pct,VRAM_MiB,Threads,Handles,GDI,readBytes,writeBytes,HostCPU_avg_pct,HostCPU_peak_pct,exit"<<endl;
 raw<<"mode,t_ms,cpu,working_set,private_ws,commit,gpu,vram,handles,gdi,host_cpu"<<endl;
 for(int k=first;k<=last;k++){
  Store s;auto& c=s.list[1].cfg;c.clear();
  if(k==1){c=preset(1);c.set(L"paused",1);}
  if(k==2)c.set(key(CPU),1);if(k==3)c.set(key(GPU),1);if(k==4)c.set(key(FPS),1);
  if(k==5)c=preset(0);if(k==6||k==8||k==9)c=preset(1);
  if(k==7){for(int i=0;i<N;i++)c.set(key(i),1);c.set(L"layout",1);c.set(L"cols",4);}
  if(k==8)c.set(L"ms",33);
  if(k==9){for(int i:{CPU,GPU,GTEMP,POWER,RAM,VRAM}){c.set(key(i,L"graph"),1);c.set(key(i,L"warn"),1);}c.set(L"bars",1);c.set(L"shadow",1);c.set(L"stroke",1);}
  PROCESS_INFORMATION scene{};
  if(scenes){if(k!=0&&k!=4&&k!=5&&k!=6)continue;
   scene=spawn(fs::absolute(L"build/tests.exe"),L"scene "+num(secs)+L" "+num(k));if(!scene.hProcess)return 9;c[L"target"]=num(scene.dwProcessId);Sleep(500);}
  if(!s.save(dir/L"Rako.rako"))return 4;
  Tick start=now();PROCESS_INFORMATION pi{};if(k){pi=spawn(app,L"/login");if(!pi.hProcess)return 5;for(int i=0;i<500&&!ownWindow(pi.dwProcessId);i++)Sleep(10);
  if(HWND root=ownWindow(pi.dwProcessId)){DWORD_PTR result;SendMessageTimeoutW(root,WM_NULL,0,0,SMTO_BLOCK,15000,&result);}}
  Tick elapsed=now()-start;HANDLE h=pi.hProcess;DWORD pid=pi.dwProcessId;
  if(k&&!ownWindow(pid))return 6;
  Sleep(1800);
  MonitorCounter gpu(L"\\GPU Engine(*)\\Utilization Percentage"),mem(L"\\GPU Process Memory(*)\\Dedicated Usage");
  IO_COUNTERS io{},end{};if(k)GetProcessIoCounters(h,&io);
  Tick t=now(),lastT=t;uint64_t a=k?cpuTime(h):0,prev=a;double peak=0,ws=0,pr=0,com=0,ga=0,ma=0,hostAvg=0,hostPeak=0;int gn=0,mn=0;
  FILETIME idle,kt,ut;GetSystemTimes(&idle,&kt,&ut);Delta busy;busy.calc(ticks(idle),ticks(kt)+ticks(ut));
  DWORD hd=0,gd=0;
  for(int i=0;i<secs;i++){
   Sleep(1000);auto b=k?cpuTime(h):0;Tick tm=now();double cpu=(b-prev)*.01/(tm-lastT)/GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);prev=b;lastT=tm;peak=max(peak,cpu);
   GetSystemTimes(&idle,&kt,&ut);double host=100-busy.calc(ticks(idle),ticks(kt)+ticks(ut));hostAvg+=host;hostPeak=max(hostPeak,host);
   struct Info{PROCESS_MEMORY_COUNTERS_EX base;SIZE_T privateWS;ULONG64 shared;}p{};p.base.cb=sizeof(p);if(k&&!GetProcessMemoryInfo(h,(PPROCESS_MEMORY_COUNTERS)&p,sizeof(p)))return 7;
   double x=gpu.read(pid,true),y=mem.read(pid,false);if(isfinite(x)){ga+=x;gn++;}if(isfinite(y)){ma+=y;mn++;}
   double w=p.base.WorkingSetSize/1048576.,r=p.privateWS/1048576.,m=p.base.PrivateUsage/1048576.;
   ws+=w;pr+=r;com+=m;if(k){hd=handles(h);gd=gdi(h);}
   raw<<char('A'+k)<<","<<tm-t<<","<<cpu<<","<<w<<","<<r<<","<<m<<","<<x<<","<<y<<","<<hd<<","<<gd<<","<<host<<endl;
  }
  if(k)GetProcessIoCounters(h,&end);
  double avg=(prev-a)*.01/(lastT-t)/GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
  csv<<char('A'+k)<<","<<(lastT-t)/1000.<<","<<elapsed<<","<<avg<<","<<peak<<","<<ws/secs<<","<<pr/secs<<","<<com/secs<<","<<(gn?ga/gn:NAN)<<","<<(mn?ma/mn:NAN)<<","<<(k?threads(pid):0)<<","<<hd<<","<<gd<<","<<end.ReadTransferCount-io.ReadTransferCount<<","<<end.WriteTransferCount-io.WriteTransferCount<<","<<hostAvg/secs<<","<<hostPeak;
  if(k){if(HWND window=ownWindow(pid))PostMessageW(window,WM_CLOSE,0,0);if(WaitForSingleObject(h,8000)!=WAIT_OBJECT_0)return 8;DWORD code;GetExitCodeProcess(h,&code);csv<<","<<code;CloseHandle(h);}csv<<endl;
  if(scenes){WaitForSingleObject(scene.hProcess,8000);CloseHandle(scene.hProcess);}
 }
 return 0;
}
