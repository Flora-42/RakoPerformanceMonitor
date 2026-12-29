#pragma once
#include "topmost.h"
constexpr UINT trayMsg=WM_APP+30,showMsg=WM_APP+31;
UINT explorerMsg;
bool tempMove=false,suspended=false,pending=false,closing=false,saveOK=true;
int beforeBattery=-1;
HICON icon{};
const wchar_t* runKey=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
const wchar_t* runValue=L"RakoPerformanceMonitor";
bool startup(){
 wchar_t data[2048];DWORD size=sizeof(data);return RegGetValueW(HKEY_CURRENT_USER,runKey,runValue,RRF_RT_REG_SZ,0,data,&size)==ERROR_SUCCESS&&S(data).find(exe.wstring())!=S::npos;
}
void toggleStartup(){
 bool on=startup();S value=L"\""+exe.wstring()+L"\" /login";
 auto result=on?RegDeleteKeyValueW(HKEY_CURRENT_USER,runKey,runValue):RegSetKeyValueW(HKEY_CURRENT_USER,runKey,runValue,REG_SZ,value.c_str(),(DWORD)(value.size()+1)*2);
 if(result)tell(tr(L"无法更改当前用户启动项，系统代码 ",L"Could not change startup settings. Windows error ")+num(result));rebuild();
}
void tray(DWORD op,S notice=L""){
 NOTIFYICONDATAW n{sizeof(n)};n.hWnd=owner;n.uID=1;n.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;n.uCallbackMessage=trayMsg;n.hIcon=icon;
 wcscpy_s(n.szTip,paused?tr(L"Rako’s Performance Monitor · 已暂停",L"Rako’s Performance Monitor · Paused"):L"Rako’s Performance Monitor");
 if(!notice.empty()){n.uFlags|=NIF_INFO;wcscpy_s(n.szInfoTitle,L"Rako’s Performance Monitor");wcsncpy_s(n.szInfo,notice.c_str(),_TRUNCATE);}
 if(!Shell_NotifyIconW(op,&n)&&op==NIM_ADD)SetTimer(owner,6,5000,0);
}
void scheduleSave(){if(!closing){pending=true;SetTimer(owner,2,550,0);}}
void flushSettings(){
 KillTimer(owner,2);if(!pending)return;pending=false;
 int actual=db.active;if(beforeBattery>=0&&beforeBattery<(int)db.list.size())db.active=beforeBattery;
 bool ok=saveOK&&db.save(home);db.active=actual;if(!ok)tray(NIM_MODIFY,tr(L"配置无法写入，检查目录权限或导出备份。",L"Could not save settings. Check folder permissions or export a backup."));
}
void hotkeys(bool notify){
 hotError.clear();for(int i=0;i<8;i++)UnregisterHotKey(owner,40+i);
 for(int i=0;i<8;i++){
  int hot=cfg().ip(key(i,L"hot"),0,0,65535);if(!LOBYTE(hot))continue;
  int f=HIBYTE(hot);U mod=MOD_NOREPEAT|(f&HOTKEYF_CONTROL?MOD_CONTROL:0)|(f&HOTKEYF_ALT?MOD_ALT:0)|(f&HOTKEYF_SHIFT?MOD_SHIFT:0);
  if(!RegisterHotKey(owner,40+i,mod,LOBYTE(hot)))hotError+=S(actions[i].get())+tr(L" 快捷键冲突，请重新设置。",L" has a shortcut conflict. Choose another key combination. ");
 }
 if(notify&&!hotError.empty())tray(NIM_MODIFY,hotError);
}
void syncTopmost(){
 topGuard.watch(!closing&&!suspended&&cfg().ip(L"top",1)&&IsWindowVisible(overlay));
}
void pump(){
 KillTimer(owner,1);
 if(engine.tick(now())){if(visible)render();if(settings)ui.statusText();}
 // Catch missed events on a sampling wake, never create a periodic polling timer.
 if(topGuard.enabled&&!topGuard.pending&&now()-topGuard.lastCheck>=5000)topGuard.check();
 int wait=engine.wait(now());if(wait&&!suspended)SetTimer(owner,1,wait,0);
}
void apply(bool save){
 if(!overlay||closing)return;
 auto& c=cfg();c.normalizePointer();keep=c.ip(L"keep");
 if(save)scheduleSave();
 bool pass=c.pass()&&!tempMove,tool=c.ip(L"tool",1),alt=c.ip(L"alt",1);
 LONG_PTR flags=WS_EX_LAYERED|WS_EX_NOACTIVATE|(pass?WS_EX_TRANSPARENT:0)|(alt?WS_EX_TOOLWINDOW:0)|(!tool?WS_EX_APPWINDOW:0);
 LONG_PTR old=GetWindowLongPtrW(overlay,GWL_EXSTYLE);bool top=c.ip(L"top",1);
 if(!top)topGuard.watch(false);
 if((old&~WS_EX_TOPMOST)!=flags)SetWindowLongPtrW(overlay,GWL_EXSTYLE,flags|(old&WS_EX_TOPMOST));
 if(!!(old&WS_EX_TOPMOST)!=top)SetWindowPos(overlay,top?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOOWNERZORDER);
 engine.configure(!paused&&!suspended&&(visible||keep));
 canvas.force=true;pump();if(canvas.force)render();topGuard.request();
 if(settings)ui.statusText();
}
void activate(int i){
 if(i<0||i>=(int)db.list.size())return;
 engine.configure(false);db.active=i;visible=cfg().ip(L"visible",1);paused=cfg().ip(L"paused");tempMove=false;
 hotkeys(true);apply();tray(NIM_MODIFY);rebuild();
}
void useProfile(int i){beforeBattery=-1;activate(i);}
void updatePower(){
 SYSTEM_POWER_STATUS p{};if(!GetSystemPowerStatus(&p))return;
 if(db.battery&&p.ACLineStatus==0&&beforeBattery<0){
  for(int i=0;i<(int)db.list.size();i++)if(db.list[i].cfg.ip(L"eco")){beforeBattery=db.active;activate(i);break;}
 }else if(beforeBattery>=0&&(!db.battery||p.ACLineStatus==1)){int i=beforeBattery;beforeBattery=-1;activate(i);}
}
void setMonitor(S id){cfg()[L"screen"]=id;apply();rebuild();}
void action(int i){
 auto& c=cfg();
 switch(i){
 case 0:visible=!visible;c.set(L"visible",visible);break;
 case 1:paused=!paused;c.set(L"paused",paused);tray(NIM_MODIFY);break;
 case 2:if(c.drag())return;c.set(L"pass",!c.pass());break;
 case 3:c.set(L"top",!c.ip(L"top",1));break;
 case 4:c.set(L"locked",!c.ip(L"locked",1));break;
 case 5:openSettings();return;
 case 6:useProfile((db.active+1)%(int)db.list.size());return;
 case 7:c.erase(L"screen");c.erase(L"anchor");c.erase(L"mx");c.erase(L"my");c.set(L"visible",visible=true);break;
 }
 apply();rebuild();
}
void startMove(){tempMove=true;if(!visible)cfg().set(L"visible",visible=true);SetTimer(owner,4,20000,0);apply();tray(NIM_MODIFY,tr(L"请在 20 秒内拖动浮窗，松开鼠标后恢复原状态。",L"Drag the overlay within 20 seconds. Release to restore the previous settings."));}
void changeLanguage(bool english){
 if(db.english==english)return;
 db.english=english;
 scheduleSave();
 if(!hotError.empty())hotkeys(false);
 tray(NIM_MODIFY);
 positionOverlay();
 rebuild();
}
void menu(){
 auto& c=cfg();HMENU root=CreatePopupMenu(),mon=CreatePopupMenu(),profiles=CreatePopupMenu();
 auto add=[&](int id,S label,bool check=false){AppendMenuW(root,MF_STRING|(check?MF_CHECKED:0),id,label.c_str());};
 auto sep=[&]{AppendMenuW(root,MF_SEPARATOR,0,0);};
 add(6,tr(L"打开设置…",L"Open settings…"));SetMenuDefaultItem(root,6,FALSE);sep();add(1,visible?tr(L"隐藏浮窗",L"Hide overlay"):tr(L"显示浮窗",L"Show overlay"));
 add(20,tr(L"隐藏并暂停采集",L"Hide and pause"));add(21,tr(L"隐藏但继续监控",L"Hide and keep monitoring"));add(2,paused?tr(L"恢复监控",L"Resume monitoring"):tr(L"暂停监控",L"Pause monitoring"));sep();
 add(4,tr(L"始终置顶",L"Always on top"),c.ip(L"top",1));add(3,tr(L"鼠标穿透",L"Click-through"),c.pass());
 if(c.drag())EnableMenuItem(root,3,MF_BYCOMMAND|MF_GRAYED);
 add(5,tr(L"锁定位置",L"Lock position"),c.ip(L"locked",1));add(22,tr(L"临时移动浮窗",L"Move overlay temporarily"));
 AppendMenuW(mon,MF_STRING|(c.str(L"screen").empty()?MF_CHECKED:0),99,tr(L"跟随主显示器",L"Follow primary display"));
 for(int i=0;i<(int)screens.size();i++)AppendMenuW(mon,MF_STRING|(screens[i].id==c.str(L"screen")?MF_CHECKED:0),100+i,screens[i].title().c_str());
 for(int i=0;i<(int)db.list.size();i++)AppendMenuW(profiles,MF_STRING|(db.active==i?MF_CHECKED:0),200+i,db.list[i].displayName().c_str());
 AppendMenuW(root,MF_POPUP,(UINT_PTR)mon,tr(L"选择显示器",L"Select display"));AppendMenuW(root,MF_POPUP,(UINT_PTR)profiles,tr(L"切换配置方案",L"Switch profile"));sep();
 HMENU languages=CreatePopupMenu();
 AppendMenuW(languages,MF_STRING,25,L"简体中文");
 AppendMenuW(languages,MF_STRING,26,L"English");
 CheckMenuRadioItem(languages,25,26,db.english?26:25,MF_BYCOMMAND);
 AppendMenuW(root,MF_POPUP,(UINT_PTR)languages,L"语言 / Language");
 add(23,tr(L"登录时自动启动",L"Start at sign-in"),startup());add(24,tr(L"退出",L"Exit"));
 POINT p;GetCursorPos(&p);SetForegroundWindow(owner);int id=TrackPopupMenu(root,TPM_RETURNCMD|TPM_RIGHTBUTTON|TPM_NONOTIFY,p.x,p.y,0,owner,0);
 PostMessageW(owner,WM_NULL,0,0);DestroyMenu(root);
 if(!id)return;if(id<10)action(id-1);
 else if(id==20||id==21){c.set(L"keep",id==21);c.set(L"visible",visible=false);if(id==21)c.set(L"paused",paused=false);apply();rebuild();}
 else if(id==22)startMove();else if(id==23)toggleStartup();else if(id==24)PostMessageW(owner,WM_CLOSE,0,0);
 else if(id==25||id==26)changeLanguage(id==26);
 else if(id==99)setMonitor(L"");else if(id>=200)useProfile(id-200);else if(id>=100&&id<100+(int)screens.size())setMonitor(screens[id-100].id);
}
LRESULT CALLBACK overlayProc(HWND h,UINT u,WPARAM w,LPARAM l){
 switch(u){
  case WM_WINDOWPOSCHANGED:
   if(!(reinterpret_cast<WINDOWPOS*>(l)->flags&SWP_NOZORDER))topGuard.request();
   break;
  case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
  case WM_NCHITTEST:return cfg().pass()&&!tempMove?HTTRANSPARENT:HTCLIENT;
  case WM_LBUTTONDOWN:if(tempMove||(!cfg().ip(L"locked",1)&&cfg().drag())){
   editing=true;SetCapture(h);SetPropW(h,L"offset",(HANDLE)(INT_PTR)l);}return 0;
  case WM_MOUSEMOVE:if(editing&&GetCapture()==h){auto a=(LPARAM)GetPropW(h,L"offset");POINT p;GetCursorPos(&p);
   SetWindowPos(h,0,p.x-GET_X_LPARAM(a),p.y-GET_Y_LPARAM(a),0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);}return 0;
  case WM_LBUTTONUP:case WM_CAPTURECHANGED:if(editing){
   editing=false;RemovePropW(h,L"offset");if(GetCapture()==h)ReleaseCapture();
   RECT r;GetWindowRect(h,&r);auto mon=MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST);MONITORINFOEXW info{};info.cbSize=sizeof(info);GetMonitorInfoW(mon,&info);
   for(auto& s:screens)if(s.dev==info.szDevice){auto& c=cfg();RECT base=c.ip(L"work",1)?s.work:s.rect;c[L"screen"]=s.id;c.set(L"anchor",9);
    c.set(L"x",MulDiv(r.left-base.left,96,s.dpi));c.set(L"y",MulDiv(r.top-base.top,96,s.dpi));break;}
   KillTimer(owner,4);tempMove=false;apply();rebuild();}return 0;
  case WM_DPICHANGED:if(!editing&&owner)SetTimer(owner,3,250,0);return 0;
  case WM_CLOSE:if(visible)action(0);return 0;
 }
 return DefWindowProcW(h,u,w,l);
}
void shutdown(){
 if(closing)return;closing=true;topGuard.watch(false);flushSettings();engine.configure(false);
 for(int i=0;i<8;i++)UnregisterHotKey(owner,40+i);
 tray(NIM_DELETE);if(settings)DestroyWindow(settings);if(overlay)DestroyWindow(overlay);overlay=nullptr;canvas.free();
}
LRESULT CALLBACK mainProc(HWND h,UINT u,WPARAM w,LPARAM l){
 if(explorerMsg&&u==explorerMsg){tray(NIM_ADD);topGuard.request();return 0;}
 switch(u){
 case WM_TIMER:
  if(w==1)pump();
  else if(w==topGuard.timer)topGuard.check();
  else if(w==2)flushSettings();
  else if(w==3){KillTimer(h,3);displays();engine.gpu.close();for(int i=GPU;i<=SHARED;i++)if(i<=DEC||i>=VRUSED)engine.invalidate(i);apply(false);rebuild();}
  else if(w==4&&!editing){KillTimer(h,4);tempMove=false;apply(false);}
  else if(w==6){KillTimer(h,6);tray(NIM_ADD);}
  return 0;
 case WM_TIMECHANGE:
  if(engine.m[WALLCLOCK].on){engine.m[WALLCLOCK].due=0;pump();}return 0;
 case WM_DISPLAYCHANGE:case WM_SETTINGCHANGE:
  if(engine.m[WALLCLOCK].on)engine.m[WALLCLOCK].due=0;
  SetTimer(h,3,700,0);return 0;
 case WM_POWERBROADCAST:
  if(w==PBT_APMSUSPEND){suspended=true;topGuard.watch(false);engine.configure(false);KillTimer(h,1);}
  if(w==PBT_APMRESUMEAUTOMATIC||w==PBT_APMRESUMESUSPEND){suspended=false;engine.m[WALLCLOCK].due=0;SetTimer(h,3,900,0);}
  if(w==PBT_APMPOWERSTATUSCHANGE)updatePower();return TRUE;
 case WM_HOTKEY:action((int)w-40);return 0;
 case showMsg:openSettings();return 0;
 case gameMsg:if(engine.game.bits){engine.game.next=0;pump();}return 0;
 case trayMsg:if(l==WM_RBUTTONUP||l==WM_CONTEXTMENU)menu();if(l==WM_LBUTTONDBLCLK)openSettings();return 0;
 case WM_QUERYENDSESSION:flushSettings();return TRUE;
 case WM_ENDSESSION:if(w)shutdown();return 0;
 case WM_CLOSE:shutdown();DestroyWindow(h);return 0;
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,u,w,l);
}
LRESULT CALLBACK settingsProc(HWND h,UINT u,WPARAM w,LPARAM l){return ui.message(h,u,w,l);}
void windowsInit(){
 inst=GetModuleHandleW(0);icon=LoadIconW(inst,MAKEINTRESOURCEW(101));if(!icon)icon=LoadIconW(nullptr,IDI_APPLICATION);
 INITCOMMONCONTROLSEX controls{sizeof(controls),ICC_WIN95_CLASSES};InitCommonControlsEx(&controls);
 auto reg=[](LPCWSTR n,WNDPROC proc){WNDCLASSEXW c{sizeof(c)};c.lpfnWndProc=proc;c.hInstance=inst;c.hIcon=c.hIconSm=icon;c.hCursor=LoadCursorW(0,IDC_ARROW);c.lpszClassName=n;RegisterClassExW(&c);};
 reg(L"RakoSettings",settingsProc);reg(L"RakoPanel",overlayProc);reg(L"RakoMonitorHost",mainProc);
 owner=CreateWindowW(L"RakoMonitorHost",L"Rako",WS_POPUP,0,0,0,0,0,0,inst,0);
 overlay=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_LAYERED|WS_EX_TRANSPARENT,L"RakoPanel",L"Rako Monitor",WS_POPUP,0,0,1,1,0,0,inst,0);
 explorerMsg=RegisterWindowMessageW(L"TaskbarCreated");displays();
}
#ifndef RAKO_TEST
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR arg,int){
 SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 HANDLE single=CreateMutexW(0,TRUE,L"Local\\RakoMonitor_9AD721");bool login=lower(arg)==L"/login";
 if(!single||GetLastError()==ERROR_ALREADY_EXISTS){
  if(!login)for(int i=0;i<25;i++){if(auto h=FindWindowW(L"RakoMonitorHost",L"Rako")){DWORD id;GetWindowThreadProcessId(h,&id);AllowSetForegroundWindow(id);PostMessageW(h,showMsg,0,0);break;}Sleep(80);}return 0;
 }
 CoInitializeEx(0,COINIT_APARTMENTTHREADED);Gdiplus::GdiplusStartupInput in;ULONG_PTR token;Gdiplus::GdiplusStartup(&token,&in,0);
 wchar_t path[32768]{};GetModuleFileNameW(0,path,32768);exe=path;home=exe.parent_path()/L"Rako.rako";
 error_code ec;
 if(!fs::exists(home,ec)&&_waccess(exe.parent_path().c_str(),2)!=0){SHGetFolderPathW(0,CSIDL_LOCAL_APPDATA,0,0,path);home=fs::path(path)/L"Rako.rako";}
 bool fresh=!fs::exists(home,ec);saveOK=db.load(home);if(!saveOK&&!fs::exists(home,ec)){SHGetFolderPathW(0,CSIDL_LOCAL_APPDATA,0,0,path);home=fs::path(path)/L"Rako.rako";saveOK=db.load(home);}
 windowsInit();if(!owner||!overlay)return 1;
 if(fresh&&screens.size()>1){for(auto& p:db.list)p.cfg[L"screen"]=screens[1].id;scheduleSave();}
 tray(NIM_ADD);visible=cfg().ip(L"visible",1);paused=cfg().ip(L"paused");hotkeys(true);updatePower();apply(false);
 if(!saveOK)tray(NIM_MODIFY,tr(L"无法保存配置，请检查文件夹写入权限。",L"Could not save settings. Check folder permissions."));
 MSG m;while(GetMessageW(&m,0,0,0)>0){if(settings&&IsDialogMessageW(settings,&m))continue;TranslateMessage(&m);DispatchMessageW(&m);}
 shutdown();Gdiplus::GdiplusShutdown(token);CoUninitialize();ReleaseMutex(single);CloseHandle(single);return 0;
}
#endif
