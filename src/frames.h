#pragma once
// Frame timestamps stay on the ETW QPC clock. Statistics never depend on paint cadence.
struct Stats {
 struct Sample{double end,ms;};
 deque<Sample> q;
 vector<uint64_t> bins;
 uint64_t count=0; double total=0,squares=0,best=INFINITY,worst=0,last=0,dt=NAN,span=10;
 U bits=0; uint64_t chain=0;
 bool has(int i)const{return (bits&(1u<<i))!=0;}
 bool rolling()const{return bits&((1<<AVG)|(1<<HI)|(1<<LO)|(1<<L1)|(1<<L01)|(1<<FTAVG)|(1<<JITTER));}
 void init(U b,double w){*this=Stats{};bits=b;span=w;if(!w&&(has(L1)||has(L01)))bins.resize(65537);}
 void add(double t,uint64_t sc=1){
  if(chain&&chain!=sc&&t-last<2)return;
  if(chain!=sc){chain=sc;last=0;}
  double m=(t-last)*1000;if(last&&m<=0)return;
  bool valid=last!=0;last=t;if(!valid)return;
  if(has(FT))dt=m;
  if(has(FPS)||(span&&rolling())){
   q.push_back({t,m});double cutoff=t-max(has(FPS)?1.:0.,rolling()?span:0.);
   while(q.size()>120000||q.front().end<cutoff)q.pop_front();
  }
  if(span||!rolling())return;
  count++;if(has(AVG)||has(FTAVG)||has(JITTER))total+=m;
  if(has(JITTER))squares+=m*m;
  if(has(HI))best=min(m,best);if(has(LO))worst=max(m,worst);
  if(!bins.empty())bins[min<size_t>(65536,size_t(m*20+.5))]++;
 }
 double get(int id)const{
  if(id==FT)return dt;
  bool window=id==FPS||span>0;
  uint64_t n=window?q.size():count;
  if(!n)return NAN;
  if(window&&q.size()==120000&&last-q.front().end<(id==FPS?1:span))return NAN;
  if(id==FPS){
   double sum=0;int k=0;
   for(auto it=q.rbegin();it!=q.rend()&&last-it->end<1;it++){sum+=it->ms;k++;}
   return k&&sum>0?k*1000./sum:NAN;
  }
  if(id==L1||id==L01){
   int den=id==L1?100:1000;if(n<den)return NAN;auto k=(n+den-1)/den;double sum=0;
   if(window){vector<double> a;a.reserve(n);for(auto& e:q)a.push_back(e.ms);nth_element(a.begin(),a.begin()+k,a.end(),greater<>());sum=accumulate(a.begin(),a.begin()+k,0.);}
   else{if(bins.back())return NAN;auto left=k;for(int j=65535;j>=0&&left;j--){auto m=min(left,bins[j]);left-=m;sum+=m*(j*.05);}}
   return sum>0?1000.*k/sum:NAN;
  }
  double x=total,y=squares,mi=best,ma=worst;
  if(window)for(auto& e:q){if(id==LO)ma=max(ma,e.ms);else if(id==HI)mi=min(mi,e.ms);else{x+=e.ms;if(id==JITTER)y+=e.ms*e.ms;}}
  if(id==LO)return 1000/ma;if(id==HI)return 1000/mi;
  double mean=x/n;return id==AVG?1000/mean:id==JITTER?sqrt(max(0.,y/n-mean*mean)):mean;
 }
};
struct Frames {
 static constexpr GUID dxgi={0xca11c036,0x0102,0x4a2d,{0xa6,0xad,0xf0,0x3c,0xfe,0xd5,0xd3,0xc9}};
 static constexpr GUID d9={0x783aca0a,0x790e,0x4d7f,{0x84,0x51,0xaa,0x85,0x05,0x11,0xc6,0xb9}};
 struct Props{EVENT_TRACE_PROPERTIES p;wchar_t tail[256];} props{};
 TRACEHANDLE session=0,consumer=INVALID_PROCESSTRACE_HANDLE;S tag;thread worker;mutex mx;unique_ptr<Stats> stats;
 DWORD pid=0;ULONG error=0;double hz=0;atomic<bool> finished=false;
 static void WINAPI event(EVENT_RECORD* r){
  auto& h=r->EventHeader;auto f=(Frames*)r->UserContext;if(h.ProcessId!=f->pid)return;
  int id=h.EventDescriptor.Id;
  if(!((h.ProviderId==dxgi&&(id==42||id==55))||(h.ProviderId==d9&&id==1)))return;
  uint64_t chain=0;if(r->UserDataLength>=8)memcpy(&chain,r->UserData,8);
  if(id==42&&r->UserDataLength>=12&&(((BYTE*)r->UserData)[8]&1))return; // DXGI_PRESENT_TEST
  lock_guard lock(f->mx);f->stats->add(h.TimeStamp.QuadPart/f->hz,chain);
 }
 void stop(){
  if(session){ControlTraceW(session,nullptr,&props.p,EVENT_TRACE_CONTROL_STOP);session=0;}
  if(consumer!=INVALID_PROCESSTRACE_HANDLE)CloseTrace(consumer);
  if(worker.joinable())worker.join();
  consumer=INVALID_PROCESSTRACE_HANDLE;stats.reset();pid=0;
 }
 ~Frames(){stop();}
 void start(DWORD process,U bits,int span){
  stop();pid=process;stats=make_unique<Stats>();stats->init(bits,span);
  LARGE_INTEGER f;QueryPerformanceFrequency(&f);hz=double(f.QuadPart);
  tag=L"Rako.Present."+num(GetCurrentProcessId());props={};auto& p=props.p;
  p.Wnode.BufferSize=sizeof(props);p.Wnode.Flags=WNODE_FLAG_TRACED_GUID;p.Wnode.ClientContext=1;
  p.LogFileMode=EVENT_TRACE_REAL_TIME_MODE|EVENT_TRACE_NO_PER_PROCESSOR_BUFFERING;p.LoggerNameOffset=sizeof(p);
  p.BufferSize=16;p.MinimumBuffers=3;p.MaximumBuffers=16;p.FlushTimer=1;
  error=StartTraceW(&session,tag.c_str(),&p);if(error){session=0;stop();return;}
  COUNT(etw);
  ENABLE_TRACE_PARAMETERS pars{};pars.Version=ENABLE_TRACE_PARAMETERS_VERSION_2;
  EVENT_FILTER_DESCRIPTOR filter{(ULONGLONG)&pid,sizeof(pid),EVENT_FILTER_TYPE_PID};pars.EnableFilterDesc=&filter;pars.FilterDescCount=1;
  auto enable=[&](const GUID& g){return EnableTraceEx2(session,&g,EVENT_CONTROL_CODE_ENABLE_PROVIDER,TRACE_LEVEL_VERBOSE,2,0,0,&pars);};
  auto a=enable(dxgi),b=enable(d9);if(a&&b){error=a;stop();return;}
  EVENT_TRACE_LOGFILEW l{};l.LoggerName=tag.data();l.ProcessTraceMode=PROCESS_TRACE_MODE_EVENT_RECORD|PROCESS_TRACE_MODE_REAL_TIME|PROCESS_TRACE_MODE_RAW_TIMESTAMP;
  l.EventRecordCallback=event;l.Context=this;consumer=OpenTraceW(&l);
  if(consumer==INVALID_PROCESSTRACE_HANDLE){error=GetLastError();stop();return;}
  finished=false;
  try{worker=thread([this]{TRACEHANDLE h=consumer;ProcessTrace(&h,1,nullptr,nullptr);finished=true;});}
  catch(...){error=ERROR_NOT_ENOUGH_MEMORY;stop();}
 }
 void sample(int i,Value& v){
  if(error||!session||finished){if(error==5)v.no(TextPair{L"ETW 权限不足，需要 Performance Log Users 权限",L"ETW access denied. Performance Log Users permissions required."});else v.no(TextPair{L"ETW 不可用，系统代码 ",L"ETW unavailable. Windows error "},num(error));return;}
  LARGE_INTEGER t;QueryPerformanceCounter(&t);lock_guard lock(mx);
  if(t.QuadPart/hz-stats->last>2.5){v.no(TextPair{L"等待 DirectX Present 事件，请检查目标或渲染接口",L"Waiting for DirectX Present events. Check the target and graphics API."});return;}
  double x=stats->get(i);if(!isfinite(x))v.no(TextPair{L"等待足够样本，或样本超出统计范围",L"Waiting for more samples or values are out of range."});else v.put(x,i>=FT?L"ms":L"FPS");
 }
};
S processName(DWORD p){
 HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,p);if(!h)return {};
 wchar_t b[1024];DWORD n=1024;S s;if(QueryFullProcessImageNameW(h,0,b,&n))s=fs::path(b).filename().wstring();CloseHandle(h);return s;
}
bool containsName(S list,S s){for(auto& n:split(lower(list)))if(n==lower(s))return true;return false;}
const S excluded=L"dwm.exe;explorer.exe;chrome.exe;msedge.exe;firefox.exe;opera.exe;brave.exe;qq.exe;wechat.exe;weixin.exe;vlc.exe;potplayermini64.exe;mpc-hc64.exe;mpv.exe;wmplayer.exe;telegram.exe;discord.exe;steam.exe;steamwebhelper.exe;applicationframehost.exe;shellexperiencehost.exe;searchhost.exe;systemsettings.exe;windowsTerminal.exe;code.exe;codex.exe;taskmgr.exe;msedgewebview2.exe;notepad.exe;ms-teams.exe;obs64.exe;nvidia overlay.exe;lockapp.exe;devenv.exe;powerpnt.exe;winword.exe;excel.exe";
struct Target {
 DWORD pid=0;S name;HANDLE handle=nullptr;Tick next=0;HWINEVENTHOOK hook=nullptr;
 U bits=0;int span=10;S signature;Frames frames;
 static void CALLBACK foreground(HWINEVENTHOOK,DWORD,HWND,LONG,LONG,DWORD,DWORD){PostMessageW(owner,gameMsg,0,0);}
 void clear(){frames.stop();if(handle)CloseHandle(handle);handle=nullptr;pid=0;name.clear();}
 void reset(){clear();if(hook)UnhookWinEvent(hook);hook=nullptr;next=0;signature.clear();bits=0;}
 ~Target(){reset();}
 void configure(U mask){
  auto& c=cfg();int w=c.ip(L"span",10,0,60);
  S sig=c.str(L"target")+L"|"+c.str(L"white")+L"|"+c.str(L"black")+L"|"+c.str(L"primary",L"1")+L"|"+c.str(L"lockgame",L"1");
  if(!mask){if(bits)reset();return;}
  if(sig!=signature){reset();signature=sig;hook=SetWinEventHook(EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_FOREGROUND,nullptr,foreground,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);}
  if(mask!=bits||w!=span){bits=mask;span=w;frames.stop();if(pid&&(bits&511))frames.start(pid,bits,span);}
 }
 DWORD looking=0;
 bool candidate(HWND h){
  if(!h||!IsWindowVisible(h)||IsIconic(h)||GetWindow(h,GW_OWNER))return false;
  DWORD p=0;GetWindowThreadProcessId(h,&p);if(!p||p==GetCurrentProcessId())return false;
  auto& c=cfg();auto mon=MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST);MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(mon,&mi);
  if(c.ip(L"primary",1)&&!(mi.dwFlags&MONITORINFOF_PRIMARY))return false;
  RECT r{};GetClientRect(h,&r);int w=mi.rcMonitor.right-mi.rcMonitor.left,b=mi.rcMonitor.bottom-mi.rcMonitor.top;
  S white=c.str(L"white");
  if(white.empty()){
   auto ex=GetWindowLongPtrW(h,GWL_EXSTYLE);
   if(ex&(WS_EX_TOOLWINDOW|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE))return false;
   wchar_t cls[128]{};GetClassNameW(h,cls,128);
   if(S(cls).starts_with(L"Chrome_WidgetWin")||S(cls)==L"WorkerW"||S(cls)==L"Progman"||S(cls)==L"Windows.UI.Core.CoreWindow")return false;
  }
  if(white.empty()&&(r.right<w*.99||r.bottom<b*.99||(GetWindowLongW(h,GWL_STYLE)&WS_CAPTION)==WS_CAPTION))return false;
  DWORD cloaked=0;DwmGetWindowAttribute(h,DWMWA_CLOAKED,&cloaked,sizeof(cloaked));if(cloaked)return false;
  S n=processName(p);if(n.empty()||containsName(excluded,n)||containsName(c.str(L"black"),n)||(!white.empty()&&!containsName(white,n)))return false;
  looking=p;return true;
 }
 bool detect(Tick t){
  if(!bits||t<next)return false;COUNT(targets);next=t+3000;
  bool changed=false;
  if(pid&&WaitForSingleObject(handle,0)!=WAIT_TIMEOUT){clear();changed=true;}
  if(pid&&cfg().ip(L"lockgame",1))return changed;
  S manual=cfg().str(L"target");looking=0;
  if(!manual.empty()){
   if(pid)return changed;
   HANDLE h=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);PROCESSENTRY32W e{sizeof(e)};
   if(h!=INVALID_HANDLE_VALUE){if(Process32FirstW(h,&e))do{if(lower(e.szExeFile)==lower(manual)||num(e.th32ProcessID)==manual){looking=e.th32ProcessID;break;}}while(Process32NextW(h,&e));CloseHandle(h);}
  }else if(!candidate(GetForegroundWindow())&&!pid)EnumWindows([](HWND h,LPARAM l)->BOOL{return !((Target*)l)->candidate(h);},(LPARAM)this);
  if(!looking||pid==looking||looking==GetCurrentProcessId())return changed;
  S n=processName(looking);if(n.empty()||containsName(cfg().str(L"black"),n)||lower(n)==L"dwm.exe")return changed;
  auto h=OpenProcess(SYNCHRONIZE,FALSE,looking);if(!h)return changed;
  clear();pid=looking;handle=h;name=n;if(bits&511)frames.start(pid,bits,span);return true;
 }
};
