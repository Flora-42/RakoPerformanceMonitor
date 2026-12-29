#pragma once
constexpr UINT raiseRival=WM_APP+82;
LRESULT CALLBACK rivalProc(HWND h,UINT u,WPARAM w,LPARAM l){
 if(u==raiseRival){
  // A first promotion can leave the window behind an existing topmost peer.
  // Promote while hidden, then explicitly raise and show like a pinned app.
  if(!IsWindowVisible(h))SetWindowPos(h,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
  return SetWindowPos(h,HWND_TOPMOST,(int)w,(int)l,60,32,SWP_NOACTIVATE|SWP_SHOWWINDOW);
 }
 if(u==WM_TIMER||u==WM_CLOSE){DestroyWindow(h);return 0;}
 if(u==WM_DESTROY){PostQuitMessage(0);return 0;}
 return DefWindowProcW(h,u,w,l);
}
int rivalWindow(){
 WNDCLASSW cls{};cls.lpfnWndProc=rivalProc;cls.hInstance=GetModuleHandleW(nullptr);cls.lpszClassName=L"RakoTestRival";
 RegisterClassW(&cls);
 auto h=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,cls.lpszClassName,num(GetCurrentProcessId()).c_str(),
   WS_POPUP,0,0,1,1,nullptr,nullptr,cls.hInstance,nullptr);
 if(!h)return 2;
 SetTimer(h,1,14000,nullptr);
 MSG m;while(GetMessageW(&m,nullptr,0,0)>0)DispatchMessageW(&m);
 return 0;
}
bool abovePanel(HWND rival){
 HWND h=overlay;
 for(int n=0;n<128&&(h=GetWindow(h,GW_HWNDPREV));n++)if(h==rival)return true;
 return false;
}
void verifyTopmost(){
 spin(180);
 auto child=spawn(fs::absolute(L"build/tests.exe"),L"rival");
 HWND rival=nullptr;
 for(int i=0;i<80&&!rival;i++){spin(25);rival=FindWindowW(L"RakoTestRival",num(child.dwProcessId).c_str());}
 DWORD pid=0;if(rival)GetWindowThreadProcessId(rival,&pid);
 test(rival&&pid==child.dwProcessId,L"independent non-activating window created");
 if(rival&&pid==child.dwProcessId){
  RECT r{};GetWindowRect(overlay,&r);
  HWND focus=GetForegroundWindow();int reads=counts.clockReads;
  auto report=[&](S when){
   RECT b{};GetWindowRect(rival,&b);
   logLine(when+fmt(L" t=%llu panel=%d,%d %08x rival=%d,%d %08x visible=%d above=%d covered=%d probes=%d raises=%d pending=%d",
    now(),r.left,r.top,GetWindowLongW(overlay,GWL_EXSTYLE),b.left,b.top,GetWindowLongW(rival,GWL_EXSTYLE),IsWindowVisible(rival),abovePanel(rival),topGuard.covered(),counts.probes,counts.raises,topGuard.pending));
  };
  report(L"initial");
  SendMessageW(rival,raiseRival,r.left,r.top);report(L"shown");
  test(abovePanel(rival)&&(GetWindowLongPtrW(overlay,GWL_EXSTYLE)&WS_EX_TOPMOST),L"reproduce occlusion with topmost flag intact");
  spin(450);report(L"wait");
  test(!abovePanel(rival)&&counts.raises==1,L"recover after topmost window appears");
  SendMessageW(rival,raiseRival,r.left,r.top);
  test(abovePanel(rival),L"visible rival moved to front again");
  report(L"reordered");spin(1250);report(L"wait");
  test(!abovePanel(rival)&&counts.raises==2,L"recover from reordering without showing or activating");
  test(focus==GetForegroundWindow()&&focus!=overlay,L"overlay did not take focus");
  test(counts.clockReads-reads<=1,L"restacking does not force clock sampling");
  int raises=counts.raises;
  SendMessageW(rival,raiseRival,r.left-90,r.top);
  spin(1150);
  test(abovePanel(rival)&&counts.raises==raises,L"leave nonintersecting window alone");
  SendMessageW(rival,raiseRival,r.left,r.top);
  SetWindowPos(overlay,HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
  spin(240);
  test(!abovePanel(rival)&&(GetWindowLongPtrW(overlay,GWL_EXSTYLE)&WS_EX_TOPMOST)!=0,L"recover after topmost flag removed externally");
  SendMessageW(rival,raiseRival,r.left,r.top);
  action(3);spin(1200);
  test(!topGuard.enabled&&!topGuard.pending&&abovePanel(rival)&&!(GetWindowLongPtrW(overlay,GWL_EXSTYLE)&WS_EX_TOPMOST),L"disable cancels pending recovery");
  action(3);spin(180);
  test(topGuard.enabled&&!abovePanel(rival),L"enable restores topmost");
  PostMessageW(rival,WM_CLOSE,0,0);
 }
 if(child.hProcess){WaitForSingleObject(child.hProcess,1000);CloseHandle(child.hProcess);}
 action(0);
 test(!topGuard.enabled&&!topGuard.pending&&!IsWindowVisible(overlay)&&!engine.active,L"hidden stops monitoring and topmost checks");
 action(0);
 test(topGuard.enabled&&engine.active,L"show resumes checks");
}
void verifyClock(){
 SYSTEMTIME t{};t.wMinute=7;t.wSecond=9;t.wMilliseconds=120;
 test(clockText(t,0)==L"00:07"&&clockText(t,3)==L"12:07:09 AM",L"midnight");
 t.wHour=12;test(clockText(t,2)==L"12:07 PM",L"noon");
 t.wHour=23;test(clockText(t,1)==L"23:07:09"&&clockText(t,3)==L"11:07:09 PM",L"24 and 12-hour clocks");
 test(nextClockDelay(t,false)==50880&&nextClockDelay(t,true)==880,L"minute and second alignment");
 t.wSecond=59;t.wMilliseconds=999;test(nextClockDelay(t,false)==1,L"minute rollover");
 auto& c=cfg();c.clear();c.set(L"ms",33);c.set(key(WALLCLOCK),1);c.set(key(WALLCLOCK,L"rate"),33);
 c.set(key(WALLCLOCK,L"graph"),1);c.set(key(WALLCLOCK,L"warn"),1);
 apply(false);
 auto& a=engine.m[WALLCLOCK];
 test(a.interval==60000&&!a.graph&&!a.warn&&counts.clockReads==1&&a.v.text.size()==5&&canvas.prev.size()==1,L"clock-only, default minute format");
 int wait=engine.wait(now());
 test(wait>0&&wait<=60016&&!engine.tick(a.due-1)&&counts.clockReads==1,L"no early read even at fast global rate");
 test(!engine.game.bits&&!engine.game.hook&&!engine.gpu.lib&&!engine.disk.q&&!counts.nv&&!counts.cpuSensor&&!counts.targets,L"no hardware or game work");
 SendMessageW(owner,WM_TIMECHANGE,0,0);
 test(counts.clockReads==2,L"system time change refreshes immediately");
}
void verifyPointer(){
 auto& c=cfg();
 auto control=[](S caption)->HWND{for(auto h:ui.children)if(getText(h)==caption)return h;return nullptr;};
 auto click=[&](S caption){SendMessageW(control(caption),BM_CLICK,0,0);dispatchTest();};
 openSettings();spin(70);
 test(c.pass()&&!c.drag()&&!IsWindowEnabled(control(L"允许拖动"))&&Button_GetCheck(control(L"鼠标穿透"))==BST_CHECKED,L"click-through on, drag disabled by default");
 click(L"显示当前时间");
 test(!engine.active&&!IsWindowVisible(overlay),L"General can turn off the last metric");
 click(L"显示当前时间");
 test(engine.m[WALLCLOCK].on&&IsWindowVisible(overlay),L"General re-enables clock");
 click(L"鼠标穿透");
 test(!c.pass()&&!c.drag()&&IsWindowEnabled(control(L"允许拖动")),L"both off allowed");
 click(L"允许拖动");
 test(c.drag()&&!c.ip(L"locked",1)&&!IsWindowEnabled(control(L"鼠标穿透"))&&!(GetWindowLongPtrW(overlay,GWL_EXSTYLE)&WS_EX_TRANSPARENT),L"drag unlocks position and disables click-through");
 SendMessageW(owner,WM_HOTKEY,42,0);
 test(c.drag()&&!c.pass(),L"shortcut cannot override drag mode");
 ui.page=4;ui.fill();
 test(!IsWindowEnabled(control(L"鼠标穿透"))&&Button_GetCheck(control(L"允许拖动"))==BST_CHECKED,L"display setup synchronized");
 click(L"允许拖动");click(L"鼠标穿透");
 test(c.pass()&&!c.drag()&&SendMessageW(overlay,WM_NCHITTEST,0,0)==HTTRANSPARENT,L"restored click-through");
 startMove();
 test(tempMove&&c.pass()&&!c.drag()&&SendMessageW(overlay,WM_NCHITTEST,0,0)==HTCLIENT,L"temporary move overrides hit testing only");
 SendMessageW(owner,WM_TIMER,4,0);
 test(!tempMove&&SendMessageW(overlay,WM_NCHITTEST,0,0)==HTTRANSPARENT,L"temporary move restores previous mode");
 ui.page=1;ui.item=WALLCLOCK;ui.fill();capture();
 HWND picker=FindWindowExW(settings,0,L"COMBOBOX",nullptr);
 ComboBox_SetCurSel(picker,3);SendMessageW(settings,WM_COMMAND,MAKEWPARAM(GetDlgCtrlID(picker),CBN_SELCHANGE),(LPARAM)picker);
 auto& a=engine.m[WALLCLOCK];int before=counts.clockReads;spin(1150);
 test(a.interval==1000&&a.v.text.size()>=10&&counts.clockReads>before&&counts.clockReads<=before+2,L"seconds format follows real timer");
 changeLanguage(true);dispatchTest();capture();
 test(S(metricName(WALLCLOCK))==L"Local time"&&getText(ui.status).find(a.v.text)!=S::npos,L"English clock preview");
 DestroyWindow(settings);dispatchTest();
 paused=true;apply(false);before=counts.clockReads;SendMessageW(owner,WM_TIMECHANGE,0,0);
 test(!engine.active&&!engine.wait(now())&&counts.clockReads==before,L"pause stops clock");
 paused=false;c.set(key(WALLCLOCK),0);apply(false);
 test(!engine.active&&!engine.wait(now())&&!topGuard.enabled,L"last metric disabled releases timers and hooks");
}
void verifyOverlay(){
 db.reset();
 for(auto& p:db.list)test(p.cfg.pass()&&!p.cfg.drag()&&!p.cfg.ip(key(WALLCLOCK)),L"preset defaults "+p.name);
 Store legacy;auto& first=legacy.list[0].cfg;first.set(L"pass",1);first.set(L"drag",1);
 auto& second=legacy.list[1].cfg;second.erase(L"drag");second.set(L"locked",0);second.set(L"pass",0);
 for(int i=UPTIME;i>=0;i--)second[L"order"]+=num(i)+L" ";
 test(legacy.save(home)&&legacy.read(home)&&!legacy.list[0].cfg.ip(L"drag")&&legacy.list[1].cfg.drag(),L"migrate conflicting and implicit legacy modes");
 auto order=orderOf(legacy.list[1].cfg);
 test(order.size()==N&&order.front()==UPTIME&&order[UPTIME]==0&&order.back()==WALLCLOCK,L"preserve custom metric order from v1.1");
 verifyClock();verifyTopmost();verifyPointer();shutdown();
 test(!topGuard.enabled&&!topGuard.pending&&!engine.active,L"shutdown cleanup");
 logLine(L"failures "+num(failures));
}
void measureClock(){
 auto cpuTime=[](){
  FILETIME start{},end{},kernel{},user{};
  GetProcessTimes(GetCurrentProcess(),&start,&end,&kernel,&user);
  return ticks(kernel)+ticks(user);
 };
 auto& c=cfg();c.clear();c.set(key(WALLCLOCK),1);c.set(L"ms",33);
 for(int seconds:{0,1}){
  c.set(L"clockFormat",seconds);apply(false);spin(250);
  counts={};
  Tick begin=now(),duration=seconds?11000:61000;
  auto cpu=cpuTime();
  // Sleep on the actual message queue. No test spin loop or periodic test timer.
  while(now()-begin<duration){
   auto elapsed=now()-begin;
   if(elapsed>=duration)break;
   MsgWaitForMultipleObjectsEx(0,nullptr,DWORD(duration-elapsed),QS_ALLINPUT,MWMO_INPUTAVAILABLE);
   dispatchTest();
  }
  double used=(cpuTime()-cpu)/10000.;
  logLine(fmt(L"format=%s elapsed=%llu ms processCPU=%.2f ms ticks=%d reads=%d draws=%d checks=%d raises=%d",
    seconds?L"HH:mm:ss":L"HH:mm",now()-begin,used,counts.ticks,counts.clockReads,counts.draw,counts.probes,counts.raises));
  test(counts.clockReads>=(seconds?10:1)&&counts.clockReads<=(seconds?12:2)&&counts.draw<=counts.clockReads,L"clock cadence");
  test(!counts.targets&&!counts.nv&&!counts.etw&&!counts.warn&&!counts.cpuSensor,L"no sensor, game or threshold activity");
 }
 shutdown();logLine(L"failures "+num(failures));
}
