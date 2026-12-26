#pragma once
#include <wbemidl.h>
using Mask=array<bool,N>;
using Items=array<Item,N>;
uint64_t ticks(FILETIME f){return (uint64_t(f.dwHighDateTime)<<32)|f.dwLowDateTime;}
struct Delta{
 uint64_t x=0,y=0;
 double calc(uint64_t a,uint64_t b,double scale=100.){
  double d=y&&b>y&&a>=x?double(a-x)*scale/(b-y):NAN;x=a;y=b;return d;
 }
};
// Optional bridge to an already-running local LibreHardwareMonitor provider.
struct CpuExtra {
 IWbemServices* svc=nullptr;bool tried=false;
 void close(){if(svc)svc->Release();svc=nullptr;tried=false;}
 ~CpuExtra(){close();}
 bool connect(){
  if(tried)return svc!=nullptr;tried=true;
  IWbemLocator* loc=nullptr;if(FAILED(CoCreateInstance(CLSID_WbemLocator,0,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&loc))))return false;
  auto ns=SysAllocString(L"ROOT\\LibreHardwareMonitor");auto hr=loc->ConnectServer(ns,0,0,0,WBEM_FLAG_CONNECT_USE_MAX_WAIT,0,0,&svc);SysFreeString(ns);loc->Release();return SUCCEEDED(hr);
 }
 void sample(Mask& due,Items& items){
  S where;for(int i=CTEMP;i<=CFAN;i++)if(due[i]){
   items[i].v.no(TextPair{L"系统无可靠读数，可选用已运行的 LibreHardwareMonitor，见常规页",L"No reliable reading. For an existing LibreHardwareMonitor instance, see General."});
   S cond= i==CFAN?L"(SensorType='Fan' AND Name LIKE '%CPU%')":i==CORESENS?L"(SensorType='Temperature' AND Name LIKE 'CPU Core #%')":
    i==CTEMP?L"(SensorType='Temperature' AND (Name='Core Average' OR Name='CPU Core' OR Name='CPU (Tctl/Tdie)'))":
    i==PKGTEMP?L"(SensorType='Temperature' AND Name='CPU Package')":
    i==CPOWER?L"(SensorType='Power' AND Name='CPU Cores')":L"(SensorType='Power' AND Name='CPU Package')";
   where+=(where.empty()?L"":L" OR ")+cond;
  }
  if(where.empty()||!cfg().ip(L"bridge")||!connect())return;
  COUNT(cpuSensor);
  auto lang=SysAllocString(L"WQL"),sql=SysAllocString((L"SELECT Name,Value,SensorType FROM Sensor WHERE "+where).c_str());
  IEnumWbemClassObject* it=nullptr;auto hr=svc->ExecQuery(lang,sql,WBEM_FLAG_FORWARD_ONLY|WBEM_FLAG_RETURN_IMMEDIATELY,0,&it);SysFreeString(sql);SysFreeString(lang);
  if(FAILED(hr))return;
  IWbemClassObject* obj;ULONG n;map<int,double> cores;
  while(it->Next(100,1,&obj,&n)==S_OK&&n){
   VARIANT a{},b{},c{};obj->Get(L"Name",0,&a,0,0);obj->Get(L"Value",0,&b,0,0);obj->Get(L"SensorType",0,&c,0,0);
   if(a.vt==VT_BSTR&&c.vt==VT_BSTR&&(b.vt==VT_R4||b.vt==VT_R8)){
    S name=a.bstrVal,type=c.bstrVal;double z=b.vt==VT_R4?b.fltVal:b.dblVal;
    int i=type==L"Fan"?CFAN:type==L"Power"?(name==L"CPU Package"?PKGW:CPOWER):name==L"CPU Package"?PKGTEMP:name.starts_with(L"CPU Core #")?CORESENS:CTEMP;
    if(due[i]){if(i==CORESENS){if(iswdigit(name.back()))cores[_wtoi(name.c_str()+10)]=z;}
     else items[i].v.put(z,i==CFAN?L"RPM":i>=CPOWER?L"W":L"°C");}
   }
   VariantClear(&a);VariantClear(&b);VariantClear(&c);obj->Release();
  }it->Release();
  if(!cores.empty()){auto& v=items[CORESENS].v;v={};v.unit=L"°C";for(auto& p:cores)v.multi.push_back(p.second);}
 }
};
struct Cpu {
 Delta total,self;CpuExtra extra;
 struct Perf{LARGE_INTEGER idle,kernel,user,dpc,intr;ULONG count;};
 struct Power {ULONG number,max,current,limit,maxIdle,idle;};
 vector<Perf> perf;vector<Power> clock;vector<Delta> last;vector<vector<int>> groups;
 int n=GetActiveProcessorCount(0);
 void topology(){
  if(!groups.empty())return;
  DWORD bytes=0;GetLogicalProcessorInformationEx(RelationProcessorCore,nullptr,&bytes);vector<BYTE> buf(bytes);
  if(!GetLogicalProcessorInformationEx(RelationProcessorCore,(PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)buf.data(),&bytes))return;
  for(DWORD i=0;i<bytes;){auto p=(PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)&buf[i];vector<int> g;
   for(int j=0;j<p->Processor.GroupCount;j++){auto& mask=p->Processor.GroupMask[j];if(mask.Group==0)for(int k=0;k<n;k++)if(mask.Mask&(1ull<<k))g.push_back(k);}
   if(!g.empty())groups.push_back(move(g));i+=p->Size;}
 }
 void configure(auto on){
  if(!on(CPU))total={};if(!on(SELFCPU))self={};
  if(!on(LOGICAL)&&!on(CORE)){vector<Delta>().swap(last);vector<Perf>().swap(perf);}
  if(!on(CORE)&&!on(COREMHZ))vector<vector<int>>().swap(groups);
  if(!on(MHZ)&&!on(COREMHZ))vector<Power>().swap(clock);
  if(!on(CTEMP,CFAN)||!cfg().ip(L"bridge"))extra.close();
 }
 void sample(Mask& d,Items& it){
  FILETIME a,b,c,e;
  if(d[CPU]&&GetSystemTimes(&a,&b,&c))it[CPU].v.put(clamp(100-total.calc(ticks(a),ticks(b)+ticks(c)),0.,100.),L"%");
  if(d[SELFCPU]&&GetProcessTimes(GetCurrentProcess(),&a,&b,&c,&e))it[SELFCPU].v.put(self.calc(ticks(c)+ticks(e),now()*10000ull*n),L"%");
  if(d[SELFMEM]){PROCESS_MEMORY_COUNTERS p{};if(GetProcessMemoryInfo(GetCurrentProcess(),&p,sizeof(p)))it[SELFMEM].v.put(p.WorkingSetSize/1048576.,L"MiB");}
  if(d[UPTIME])it[UPTIME].v.put((now()-launched)/1000.,L"s");
  if(d[CMODEL]){wchar_t s[256]{};DWORD l=sizeof(s);if(!RegGetValueW(HKEY_LOCAL_MACHINE,L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",L"ProcessorNameString",RRF_RT_REG_SZ,nullptr,s,&l))it[CMODEL].v.label(s);}
  auto perCore=[&](int i,const vector<double>& data,S unit){topology();auto& v=it[i].v;v={};v.unit=unit;
   for(auto& g:groups){double sum=0;for(int j:g)sum+=data[j];v.multi.push_back(sum/g.size());}};
  if(d[CORE]||d[LOGICAL]){
   using Query=LONG(WINAPI*)(int,void*,ULONG,ULONG*);auto fn=(Query)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtQuerySystemInformation");
   perf.resize(n);last.resize(n);
   if(fn&&fn(8,perf.data(),n*sizeof(Perf),0)>=0){
    vector<double> data(n);for(int j=0;j<n;j++){auto& p=perf[j];data[j]=clamp(100-last[j].calc(p.idle.QuadPart,p.kernel.QuadPart+p.user.QuadPart),0.,100.);}
    if(d[CORE])perCore(CORE,data,L"%");if(d[LOGICAL]){auto& v=it[LOGICAL].v;v={};v.multi=move(data);v.unit=L"%";}
   }
  }
  if(d[MHZ]||d[COREMHZ]){
   clock.resize(n);if(!CallNtPowerInformation(ProcessorInformation,nullptr,0,clock.data(),n*sizeof(Power))){
    vector<double> data;for(auto& p:clock)data.push_back(p.current?double(p.current):NAN);
    if(d[MHZ])it[MHZ].v.put(accumulate(data.begin(),data.end(),0.)/n,L"MHz");
    if(d[COREMHZ])perCore(COREMHZ,data,L"MHz");
   }
  }
  extra.sample(d,it);
 }
};
struct Disk {
 PDH_HQUERY q=nullptr;PDH_HCOUNTER counters[3]{};S drive,signature;
 void close(){if(q)PdhCloseQuery(q);q=nullptr;signature.clear();for(auto& h:counters)h=nullptr;}
 ~Disk(){close();}
 void configure(auto on){
  S id=cfg().str(L"disk",L"C:");S sig=id;for(int i=0;i<3;i++)if(on(READS+i))sig+=num(i);
  if(sig==signature)return;close();drive=id;signature=sig;
  if(!on(READS,ACTIVE)||id.size()!=2||id[1]!=L':'||!iswalpha(id[0]))return;
  if(PdhOpenQueryW(0,0,&q))return;
  const wchar_t* what[]={L"Disk Read Bytes/sec",L"Disk Write Bytes/sec",L"% Idle Time"};
  for(int i=0;i<3;i++)if(on(READS+i))PdhAddEnglishCounterW(q,(L"\\LogicalDisk("+drive+L")\\"+what[i]).c_str(),0,&counters[i]);
 }
 void sample(Mask& d,Items& it){
  if((d[READS]||d[WRITES]||d[ACTIVE])&&q&&!PdhCollectQueryData(q))for(int i=0;i<3;i++)if(d[READS+i]&&counters[i]){
   PDH_FMT_COUNTERVALUE v{};if(!PdhGetFormattedCounterValue(counters[i],PDH_FMT_DOUBLE|PDH_FMT_NOCAP100,nullptr,&v)&&v.CStatus<=1){
    if(i==2)it[ACTIVE].v.put(clamp(100-v.doubleValue,0.,100.),L"%");else it[READS+i].v.put(v.doubleValue/1048576,L"MiB/s");}}
  if(!d[DTEMP]&&!d[FREEGB])return;
  if(drive.size()!=2||drive[1]!=L':'||!iswalpha(drive[0])||GetDriveTypeW((drive+L"\\").c_str())!=DRIVE_FIXED)return;
  if(d[FREEGB]){ULARGE_INTEGER x;if(GetDiskFreeSpaceExW((drive+L"\\").c_str(),0,0,&x))it[FREEGB].v.put(x.QuadPart/GiB,L"GiB");}
  if(d[DTEMP]){
   auto& v=it[DTEMP].v;v.no(TextPair{L"卷未公开存储温度，或当前权限不足",L"Drive temperature unavailable or access denied."});
   auto h=CreateFileW((L"\\\\.\\"+drive).c_str(),0,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,0,0);
   if(h!=INVALID_HANDLE_VALUE){
    STORAGE_PROPERTY_QUERY query{StorageDeviceTemperatureProperty,PropertyStandardQuery};alignas(8) BYTE data[2048]{};DWORD got;
    if(DeviceIoControl(h,IOCTL_STORAGE_QUERY_PROPERTY,&query,sizeof(query),data,sizeof(data),&got,0)&&got>=sizeof(STORAGE_TEMPERATURE_DATA_DESCRIPTOR)){
     auto p=(STORAGE_TEMPERATURE_DATA_DESCRIPTOR*)data;if(p->InfoCount&&p->TemperatureInfo[0].Temperature!=SHRT_MIN)v.put(p->TemperatureInfo[0].Temperature,L"°C");
    }CloseHandle(h);
   }
  }
 }
};
struct Network {
 Delta up,down;uint64_t id=0;
 void sample(Mask& d,Items& it,Tick t){
  if(!d[UP]&&!d[DOWN]&&!d[NET])return;
  MIB_IF_TABLE2* table=nullptr;if(GetIfTable2Ex(MibIfTableNormal,&table))return;
  MIB_IF_ROW2* best=nullptr;
  for(U i=0;i<table->NumEntries;i++){auto& a=table->Table[i];if(a.OperStatus!=IfOperStatusUp||!a.InterfaceAndOperStatusFlags.HardwareInterface||a.Type==IF_TYPE_SOFTWARE_LOOPBACK)continue;
   if(!best||a.InOctets+a.OutOctets>best->InOctets+best->OutOctets)best=&a;}
  if(best){
   if(id!=best->InterfaceLuid.Value){up=down={};id=best->InterfaceLuid.Value;}
   if(d[NET])it[NET].v.label(best->Alias);if(d[UP])it[UP].v.put(up.calc(best->OutOctets,t,1000./1024),L"KiB/s");if(d[DOWN])it[DOWN].v.put(down.calc(best->InOctets,t,1000./1024),L"KiB/s");
  }FreeMibTable(table);
 }
};
void basic(Mask& d,Items& it){
 MEMORYSTATUSEX m{sizeof(m)};
 if((d[RAMUSED]||d[RAMTOTAL]||d[RAMFREE]||d[RAMP]||d[RAM])&&GlobalMemoryStatusEx(&m)){
  double total=m.ullTotalPhys/GiB,avail=m.ullAvailPhys/GiB;
  if(d[RAMUSED])it[RAMUSED].v.put(total-avail,L"GiB");if(d[RAMTOTAL])it[RAMTOTAL].v.put(total,L"GiB");if(d[RAMFREE])it[RAMFREE].v.put(avail,L"GiB");
  if(d[RAMP])it[RAMP].v.put((total-avail)*100/total,L"%");
  if(d[RAM]){it[RAM].v.put(total-avail,L"GiB");it[RAM].v.text=fmt(L" / %.1f",total);}
 }
 if(d[COMMIT]){PERFORMANCE_INFORMATION p{sizeof(p)};if(GetPerformanceInfo(&p,sizeof(p)))it[COMMIT].v.put(p.CommitTotal*p.PageSize/GiB,L"GiB");}
 SYSTEM_POWER_STATUS p{};
 if((d[BAT]||d[AC]||d[STATUS]||d[LEFTMIN])&&GetSystemPowerStatus(&p)){
  if(d[AC]&&p.ACLineStatus!=255)it[AC].v.label(p.ACLineStatus?TextPair{L"已接入",L"Connected"}:TextPair{L"未接入",L"Disconnected"});
  if(d[BAT]&&p.BatteryLifePercent<=100)it[BAT].v.put(p.BatteryLifePercent,L"%");
  if(d[STATUS]&&p.BatteryFlag!=255&&p.ACLineStatus!=255)it[STATUS].v.label(p.BatteryFlag&8?TextPair{L"充电中",L"Charging"}:p.ACLineStatus?TextPair{L"交流供电",L"AC power"}:TextPair{L"电池供电",L"On battery"});
  if(d[LEFTMIN]&&p.BatteryLifeTime!=DWORD(-1))it[LEFTMIN].v.put(p.BatteryLifeTime/60.,L"min");
 }
 if(d[RATE]){SYSTEM_BATTERY_STATE s{};if(!CallNtPowerInformation(SystemBatteryState,0,0,&s,sizeof(s))&&s.BatteryPresent&&s.Rate!=0x80000000u&&s.Rate!=0xffffffffu)it[RATE].v.put((s.Discharging?-1:1)*abs(double((LONG)s.Rate))/1000,L"W");}
}
