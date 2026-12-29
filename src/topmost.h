#pragma once
// A topmost window can still be covered by another window in the same band.
// All callbacks run on our message thread, outside the other processes.
struct TopmostGuard {
 static constexpr UINT_PTR timer=7;
 static constexpr DWORD events[]={EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_MOVESIZEEND,
  EVENT_SYSTEM_MINIMIZEEND,EVENT_OBJECT_SHOW,EVENT_OBJECT_REORDER};
 HWINEVENTHOOK hooks[size(events)]{};
 bool enabled=false,pending=false,raising=false;
 Tick lastRaise=0,lastCheck=0;
 static void CALLBACK event(HWINEVENTHOOK,DWORD,HWND,LONG,LONG,DWORD,DWORD);
 void watch(bool on){
  if(on==enabled)return;
  enabled=on;
  if(!on){
   for(auto& hook:hooks)if(hook){UnhookWinEvent(hook);hook=nullptr;}
   KillTimer(owner,timer);pending=false;lastRaise=lastCheck=0;
   return;
  }
  for(size_t i=0;i<size(events);i++)
   hooks[i]=SetWinEventHook(events[i],events[i],nullptr,event,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
  request();
 }
 void request(){
  if(!enabled||pending||raising)return;
  // Coalesce bursts without postponing a pending check. Back off if another app
  // repeatedly moves itself to the front.
  Tick elapsed=now()-lastRaise;
  UINT delay=lastRaise&&elapsed<1000?UINT(1000-elapsed):80;
  pending=SetTimer(owner,timer,max(80u,delay),nullptr)!=0;
 }
 bool covered()const{
  if(!(GetWindowLongPtrW(overlay,GWL_EXSTYLE)&WS_EX_TOPMOST))return true;
  RECT panel{};
  if(!GetWindowRect(overlay,&panel))return false;
  HWND other=overlay;
  // Bound traversal in case the order changes while we inspect it.
  for(int n=0;n<128&&(other=GetWindow(other,GW_HWNDPREV));n++){
   RECT r{},overlap{};
   if(!IsWindowVisible(other)||IsIconic(other)||!GetWindowRect(other,&r)||!IntersectRect(&overlap,&panel,&r))continue;
   DWORD pid=0;GetWindowThreadProcessId(other,&pid);
   if(pid==GetCurrentProcessId())continue;
   wchar_t cls[64]{};GetClassNameW(other,cls,64);
   if(!wcscmp(cls,L"#32768")||!wcscmp(cls,TOOLTIPS_CLASSW)||!wcscmp(cls,L"Shell_TrayWnd")||!wcscmp(cls,L"Shell_SecondaryTrayWnd"))continue;
   DWORD cloaked=0;
   if(SUCCEEDED(DwmGetWindowAttribute(other,DWMWA_CLOAKED,&cloaked,sizeof(cloaked)))&&cloaked)continue;
   return true;
  }
  return false;
 }
 void check(){
  KillTimer(owner,timer);pending=false;
  if(!enabled||!IsWindowVisible(overlay)||editing)return;
  COUNT(probes);lastCheck=now();
  if(!covered())return;
  raising=true;lastRaise=lastCheck;
  constexpr UINT flags=SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOOWNERZORDER;
  bool promote=!(GetWindowLongPtrW(overlay,GWL_EXSTYLE)&WS_EX_TOPMOST);
  if(SetWindowPos(overlay,HWND_TOPMOST,0,0,0,0,flags)){
   COUNT(raises);
   // First promotion may only change bands, leaving a pinned peer above us.
   if(promote&&covered())SetWindowPos(overlay,HWND_TOPMOST,0,0,0,0,flags);
  }
  raising=false;
 }
} topGuard;
void CALLBACK TopmostGuard::event(HWINEVENTHOOK,DWORD type,HWND h,LONG object,LONG child,DWORD,DWORD){
 if(!topGuard.enabled||topGuard.pending||child!=CHILDID_SELF)return;
 if(type==EVENT_OBJECT_REORDER){
  if(object!=OBJID_WINDOW&&!(object==OBJID_CLIENT&&h==GetDesktopWindow()))return;
 }else if(type==EVENT_OBJECT_SHOW){
  if(object!=OBJID_WINDOW||!h||(GetWindowLongPtrW(h,GWL_STYLE)&WS_CHILD))return;
 }
 topGuard.request();
}
