#include "../src/core.h"
int wmain(int argc,wchar_t** argv){
 if(FindWindowW(L"RakoMonitorHost",L"Rako"))return 2;
 S desktopName;
 if(argc>1&&S(argv[1])==L"isolated"){
  desktopName=L"RakoSmoke-"+num(GetCurrentProcessId());
  auto desktop=CreateDesktopW(desktopName.c_str(),nullptr,nullptr,0,GENERIC_ALL,nullptr);
  if(!desktop||!SetThreadDesktop(desktop))return 4;
 }
 auto dir=fs::absolute(L"build/smoke-"+num(now()));fs::create_directories(dir);
 auto app=dir/L"RakoPerformanceMonitor.exe";fs::copy_file(L"release/RakoPerformanceMonitor.exe",app);
 ofstream log("build/smoke.log");int fail=0;
 auto test=[&](bool result,const char* name){if(!result)fail++;log<<(result?"PASS ":"FAIL ")<<name<<endl;};
 auto launch=[&](S args=L""){
  PROCESS_INFORMATION pi{};STARTUPINFOW si{sizeof(si)};S cmd=L"\""+app.wstring()+L"\" "+args;
  if(!desktopName.empty())si.lpDesktop=desktopName.data();
  if(!CreateProcessW(app.c_str(),cmd.data(),0,0,FALSE,0,0,0,&si,&pi))return pi;
  CloseHandle(pi.hThread);return pi;
 };
 auto find=[](DWORD id,LPCWSTR cls,int ms=2000)->HWND{
  for(int j=0;j<=ms/20;j++){HWND h=FindWindowW(cls,0);DWORD pid=0;if(h)GetWindowThreadProcessId(h,&pid);if(h&&pid==id)return h;Sleep(20);}return nullptr;
 };
 auto waitChild=[](HWND parent,LPCWSTR cls,LPCWSTR text=nullptr)->HWND{
  if(!parent)return nullptr;
  for(int attempt=0;attempt<150;attempt++){
   HWND child=FindWindowExW(parent,nullptr,cls,text);
   if(child&&IsWindowVisible(child))return child;
   Sleep(20);
  }
  return nullptr;
 };
 auto config=dir/L"Rako.rako";Store db;
 for(int i=0;i<3;i++){
  auto pi=launch(i?L"/login":L"");HWND h=find(pi.dwProcessId,L"RakoMonitorHost");
  if(!h)return 3;Sleep(850);auto ov=find(pi.dwProcessId,L"RakoPanel");
  test(ov&&IsWindowVisible(ov)&&!find(pi.dwProcessId,L"RakoSettings",0),"visible without opening settings");
  test(db.read(config),"read persisted configuration");
  if(!i){
   test(!db.list[db.active].cfg.str(L"screen").empty(),"automatic second monitor");
   auto second=launch();test(WaitForSingleObject(second.hProcess,3000)==WAIT_OBJECT_0,"duplicate exits");CloseHandle(second.hProcess);
   auto dlg=find(pi.dwProcessId,L"RakoSettings");test(dlg!=nullptr,"second launch opens settings");
   if(dlg){
    HWND lang=waitChild(dlg,L"ComboBox");
    test(lang&&SendMessageW(lang,CB_GETCOUNT,0,0)==2&&SendMessageW(lang,CB_GETCURSEL,0,0)==0,"two languages, Simplified Chinese default");
    if(lang){
     SendMessageW(lang,CB_SETCURSEL,1,0);
     SendMessageW(dlg,WM_COMMAND,MAKEWPARAM(GetDlgCtrlID(lang),CBN_SELCHANGE),(LPARAM)lang);
     Sleep(200);
     test(waitChild(dlg,L"Static",L"General")!=nullptr,"English immediately visible");
     auto clockButton=waitChild(dlg,L"Button",L"Show local time");
     test(clockButton&&Button_GetCheck(clockButton)==BST_UNCHECKED,"clock opt-in");
     if(clockButton)SendMessageW(clockButton,BM_CLICK,0,0);
    }
    SendMessageW(dlg,WM_CLOSE,0,0);
   }
   Sleep(100);PostMessageW(h,WM_APP+30,1,WM_LBUTTONDBLCLK);dlg=find(pi.dwProcessId,L"RakoSettings");
   test(dlg!=nullptr,"tray double click callback");if(dlg)SendMessageW(dlg,WM_CLOSE,0,0);
   SendMessageW(h,WM_HOTKEY,43,0);SendMessageW(h,WM_HOTKEY,42,0);
   test((GetWindowLongPtrW(ov,GWL_EXSTYLE)&(WS_EX_TOPMOST|WS_EX_TRANSPARENT))==0,"toggle topmost and passthrough off");
   SendMessageW(h,WM_HOTKEY,40,0);test(!IsWindowVisible(ov),"hide overlay");SendMessageW(h,WM_HOTKEY,40,0);test(IsWindowVisible(ov),"show overlay");
  }else if(i==1){
   test(db.english,"English retained on disk after restart");
   test(db.list[db.active].cfg.ip(key(WALLCLOCK)),"clock retained on disk after restart");
   PostMessageW(h,WM_APP+30,1,WM_LBUTTONDBLCLK);
   HWND dlg=find(pi.dwProcessId,L"RakoSettings");
   Sleep(150);
   test(dlg&&waitChild(dlg,L"Static",L"General"),"English settings after restart");
   if(dlg)SendMessageW(dlg,WM_CLOSE,0,0);
   test((GetWindowLongPtrW(ov,GWL_EXSTYLE)&(WS_EX_TOPMOST|WS_EX_TRANSPARENT))==0,"restored after restart");
   SendMessageW(h,WM_POWERBROADCAST,PBT_APMSUSPEND,0);Sleep(150);SendMessageW(h,WM_POWERBROADCAST,PBT_APMRESUMEAUTOMATIC,0);Sleep(1250);
   test(IsWindowVisible(ov),"simulated resume message");
  }else{
   bool found=false;for(auto& p:fs::directory_iterator(dir))if(p.path().wstring().find(L".bad-")!=S::npos)found=true;
   test(found&&db.active==1&&db.list.size()==4,"backup and recover damaged config on restart");
  }
  PostMessageW(h,WM_CLOSE,0,0);test(WaitForSingleObject(pi.hProcess,5000)==WAIT_OBJECT_0,"exit and release instance");CloseHandle(pi.hProcess);
  if(i==1)ofstream(config)<<"bad";
 }
 return fail;
}
