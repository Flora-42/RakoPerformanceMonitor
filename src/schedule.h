#pragma once
// Sample local civil time only at a displayed boundary, using the existing scheduler.
S clockText(const SYSTEMTIME& st,int format){
 int hour=st.wHour;
 S text=format>=2?fmt(L"%d:%02d",(hour+11)%12+1,st.wMinute):fmt(L"%02d:%02d",hour,st.wMinute);
 if(format&1)text+=fmt(L":%02d",st.wSecond);
 if(format>=2)text+=hour>=12?L" PM":L" AM";
 return text;
}
int nextClockDelay(const SYSTEMTIME& st,bool seconds){
 return (seconds?1000:60000-st.wSecond*1000)-st.wMilliseconds;
}
struct Engine {
 int clockFormat=-1;
 Items m;Cpu cpu;Gpu gpu;Disk disk;Network network;Target game;bool active=false;
 bool has(int first,int last=-1)const{for(int i=first;i<=max(last,first);i++)if(m[i].on)return true;return false;}
 void configure(bool run){
  auto& c=cfg();U bits=0;active=false;
  for(int i=0;i<N;i++){
   auto& a=m[i];if(!run||!c.ip(key(i))){a=Item{};continue;}
   active=a.on=true;
   if(i==WALLCLOCK){
    int format=c.ip(L"clockFormat",0,0,3);
    if(format!=clockFormat){a.due=0;clockFormat=format;}
    a.interval=(format&1)?1000:60000;
    continue;
   }
   int period=c.ip(key(i,L"rate"),0,0,600000);if(!period)period=c.ip(L"ms",500,33,600000);
   if(i>=CTEMP&&i<=CFAN)period=max(period,1500);
   if(i==DTEMP)period=max(period,5000);
   if(i==GTEMP||i==MTEMP||i==POWER||i==RPM||i==FAN||i==LIMIT||(i>=BAT&&i<=LEFTMIN))period=max(period,500);
   if(i==GPU||i==GCLK||i==MCLK)period=max(period,100);
   if(c.ip(L"eco"))period=max(2000,period);
   if(a.interval!=period){a.due=0;a.interval=period;}
   if(i<CPU)bits|=1u<<i;
   a.warn=c.ip(key(i,L"warn"));a.graph=c.ip(key(i,L"graph"))&&i!=GAME&&i!=PID&&i!=CMODEL&&i!=GMODEL&&i!=NET&&i!=STATUS&&i!=AC;
   if(!a.graph)a.forget();else {a.cap=c.ip(key(i,L"points"),120,2,4096);a.seconds=c.ip(key(i,L"seconds"),60,1,86400);}
  }
  auto on=[this](int a,int b=-1){return has(a,b);};
  bool changed=game.bits!=bits||game.span!=c.ip(L"span",10,0,60);
  DWORD before=game.pid;game.configure(bits);if(changed||before!=game.pid)for(int i=0;i<CPU;i++)invalidate(i);
  cpu.configure(on);
  bool priorNv=gpu.dev!=nullptr;
  gpu.configure(has(GPU,DEC)||has(VRUSED,SHARED),has(GTEMP,FAN)||has(ENC,DEC)||has(VRUSED,VRAM)||(has(GPU)&&c.ip(L"preferNV")),has(SHARED),has(VRUSED,VRAM),has(GPU));
  if(priorNv!=(gpu.dev!=nullptr))invalidate(GPU);
  disk.configure(on);if(!has(UP))network.up={};if(!has(DOWN))network.down={};if(!has(UP,NET))network={};
 }
 void invalidate(int i){m[i].due=0;m[i].failures=0;m[i].v={};m[i].forget();}
 bool tick(Tick t){
  if(!active)return false;COUNT(ticks);
  bool change=game.detect(t);
  if(change)for(int i=0;i<CPU;i++)invalidate(i);
  auto& clock=m[WALLCLOCK];
  if(clock.on&&clock.due<=t){
   SYSTEMTIME local{};GetLocalTime(&local);COUNT(clockReads);
   // GetTickCount64 can step just before the civil-time boundary. Allow one
   // system tick so we don't wake twice, then realign from local time every time.
   clock.due=now()+nextClockDelay(local,clockFormat&1)+16;
   auto text=clockText(local,clockFormat);
   if(clock.v.text!=text){clock.v.label(move(text));change=true;}
  }
  Mask d{};bool any=false;
  for(int i=0;i<N;i++)if(i!=WALLCLOCK&&m[i].on&&m[i].due<=t+3){
   any=d[i]=true;m[i].v.no(TextPair{L"等待采样，或系统未提供数据",L"Waiting for data or no reading available."});
   if(i<CPU){auto& v=m[i].v;
    if(!game.pid)v.no(TextPair{L"等待游戏，窗口模式可手动指定 EXE",L"Waiting for a game. For windowed games, specify the EXE."});
    else if(i==GAME)v.label(game.name);else if(i==PID)v.label(num(game.pid));else game.frames.sample(i,v);
   }
  }
  if(!any)return change;
  cpu.sample(d,m);basic(d,m);
  gpu.sample([&](int i){return d[i];},[&](int i)->Value&{return m[i].v;});
  disk.sample(d,m);network.sample(d,m,t);
  for(int i=0;i<N;i++)if(d[i]){
   auto& a=m[i];int ms=a.interval;
   if(i<CPU&&!game.pid)ms=3000;
   else if(i==GMODEL||i==CMODEL||i==GAME||i==PID)ms=3600000;
   else if(!a.v.reason.empty()&&i>=CPU&&++a.failures>=3)ms=max(ms,30000);
   else if(!a.v.reason.empty()&&((i>=CTEMP&&i<=CFAN)||(i>=GPU&&i<=DEC&&i!=GPU)||i==DTEMP||i==SHARED||i>=BAT&&i<=LEFTMIN))ms=max(ms,30000);
   if(a.v.reason.empty())a.failures=0;a.due=t+ms;a.record(t);
  }
  return true;
 }
 int wait(Tick t)const{
  if(!active)return 0;Tick nearest=game.bits?game.next:t+3600000;
  for(auto& a:m)if(a.on)nearest=min(nearest,a.due);
  return nearest<=t?15:(int)max<Tick>(15,nearest-t);
 }
} engine;
