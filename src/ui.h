#pragma once
constexpr TextPair pages[]={
 TextPair{L"常规",L"General"},
 TextPair{L"监控项目",L"Metrics"},
 TextPair{L"浮窗外观",L"Appearance"},
 TextPair{L"颜色与效果",L"Colors & effects"},
 TextPair{L"显示器与位置",L"Display setup"},
 TextPair{L"刷新频率",L"Refresh rate"},
 TextPair{L"游戏识别",L"Game detection"},
 TextPair{L"阈值与曲线",L"Alerts & graphs"},
 TextPair{L"快捷键",L"Hotkeys"},
 TextPair{L"性能与配置",L"Profiles & power"},
 TextPair{L"关于",L"About"}};
constexpr TextPair actions[]={
 TextPair{L"显示或隐藏",L"Show or hide"},
 TextPair{L"暂停或恢复",L"Pause or resume"},
 TextPair{L"鼠标穿透",L"Click-through"},
 TextPair{L"始终置顶",L"Always on top"},
 TextPair{L"锁定位置",L"Lock position"},
 TextPair{L"打开设置",L"Open settings"},
 TextPair{L"下个方案",L"Next profile"},
 TextPair{L"重置位置",L"Reset position"}};
void changeLanguage(bool english);
void action(int i);
void useProfile(int i);
void updatePower();
void setMonitor(S id);
void startMove();
S getText(HWND h){wchar_t b[1024]{};GetWindowTextW(h,b,1024);return b;}
void tell(S s){MessageBoxW(settings,s.c_str(),L"Rako’s Performance Monitor",MB_OK|MB_ICONINFORMATION);}
void transfer(bool save){
 wchar_t path[1024]=L"Rako.rako";OPENFILENAMEW o{sizeof(o)};o.hwndOwner=settings;o.lpstrFile=path;o.nMaxFile=1024;o.lpstrFilter=tr(L"Rako 配置文件\0*.rako\0\0",L"Rako settings\0*.rako\0\0");o.lpstrDefExt=L"rako";o.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
 if(save?GetSaveFileNameW(&o):GetOpenFileNameW(&o)){
  if(save){if(!db.save(path))tell(tr(L"写入失败，请检查文件权限。",L"Could not write the file. Check its permissions."));}
  else {if(!db.read(path))tell(tr(L"配置校验失败，已保留原有设置。",L"Invalid settings file. Your current settings were kept."));else useProfile(db.active);}
 }
}
void chooseExe(){
 wchar_t path[1024]{};OPENFILENAMEW o{sizeof(o)};o.hwndOwner=settings;o.lpstrFile=path;o.nMaxFile=1024;o.lpstrFilter=tr(L"程序\0*.exe\0\0",L"Applications\0*.exe\0\0");o.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
 if(GetOpenFileNameW(&o)){cfg()[L"target"]=fs::path(path).filename().wstring();apply();rebuild();}
}
struct Ui {
 int page=0,item=FPS,dpi=96;HWND nav{},list{},status{},editName{};bool filling=false,navEnglish=false;HWND language=nullptr;
 HFONT font{},title{},hintFont{},logo{};HBRUSH dark=CreateSolidBrush(RGB(21,31,39)),light=CreateSolidBrush(RGB(248,250,252));
 using Callback=function<void(HWND,int)>;
 map<int,Callback> callbacks;vector<HWND> children;vector<int> sequence;
 int px(int x)const{return MulDiv(x,dpi,96);}
 HFONT face(int size,int weight){return CreateFontW(-px(size),0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Microsoft YaHei UI");}
 void fonts(){font=face(14,400);title=face(22,700);hintFont=face(13,400);logo=face(23,700);}
 void dispose(){for(auto f:{font,title,hintFont,logo})if(f)DeleteObject(f);font=title=hintFont=logo=nullptr;}
 ~Ui(){DeleteObject(dark);DeleteObject(light);}
 HWND add(S type,S text,int x,int y,int w,int h,DWORD style=0,Callback cb={},DWORD ex=0){
  int id=int(children.size())+100;
  HWND a=CreateWindowExW(ex,type.c_str(),text.c_str(),WS_VISIBLE|WS_CHILD|style,px(x+188),px(y),px(w),px(h),settings,(HMENU)(INT_PTR)id,inst,0);
  SendMessageW(a,WM_SETFONT,(WPARAM)font,0);children.push_back(a);if(cb)callbacks[id]=std::move(cb);return a;
 }
 HWND label(S s,int x,int y,int w=510,int h=25){return add(L"STATIC",s,x,y,w,h,SS_NOPREFIX);}
 void note(S s,int y,int h=48){auto a=label(s,0,y,510,h);SendMessageW(a,WM_SETFONT,(WPARAM)hintFont,0);}
 HWND button(S text,int x,int y,int w,function<void()> run){return add(L"BUTTON",text,x,y,w,31,WS_TABSTOP|BS_PUSHBUTTON,[run](HWND,int code){if(code==BN_CLICKED)run();});}
 HWND check(S text,S key,int x,int y,int def=0,int w=242,function<void()> fn={}){
  auto h=add(L"BUTTON",text,x,y,w,26,BS_AUTOCHECKBOX|WS_TABSTOP,[=](HWND h,int code){if(code!=BN_CLICKED)return;if(fn)fn();else {cfg().set(key,Button_GetCheck(h)==BST_CHECKED);apply();}});
  Button_SetCheck(h,def==2||(!key.empty()&&cfg().ip(key,def))?BST_CHECKED:BST_UNCHECKED);
  return h;
 }
 void pointerOptions(int y){
  auto& c=cfg();
  auto pass=check(tr(L"鼠标穿透",L"Click-through"),L"",0,y,c.pass()?2:0,240,[]{action(2);});
  auto drag=check(tr(L"允许拖动",L"Allow dragging"),L"",262,y,c.drag()?2:0,240,[]{
   auto& c=cfg();if(c.pass())return;
   c.set(L"drag",!c.drag());
   if(c.drag())c.set(L"locked",0);
   apply();rebuild();
  });
  EnableWindow(pass,!c.drag());EnableWindow(drag,!c.pass());
 }
 void clockChoice(int x,int y,int w){
  S full=tr(L"24 小时",L"24-hour"),half=tr(L"12 小时",L"12-hour");
  choice(L"clockFormat",{full+L"   ·   14:05",full+L"   ·   14:05:09",half+L"   ·   2:05 PM",half+L"   ·   2:05:09 PM"},x,y,w);
 }
 HWND input(S k,S def,int x,int y,int w,bool autoApply=true){
  auto a=add(L"EDIT",k.empty()?def:cfg().str(k,def),x,y,w,27,WS_TABSTOP|ES_AUTOHSCROLL,[=](HWND h,int code){
   if(code!=EN_CHANGE||!autoApply||k.empty())return;S s=getText(h);if(s.empty())cfg().erase(k);else cfg()[k]=s;
   KillTimer(settings,5);SetTimer(settings,5,300,0);
  },WS_EX_CLIENTEDGE);SendMessageW(a,EM_SETLIMITTEXT,512,0);return a;
 }
 void field(S name,S k,S def,int x,int y,int w=243,int offset=122){label(name,x,y+4,offset);input(k,def,x+offset,y,w-offset);}
 HWND combo(vector<S> options,int chosen,int x,int y,int w,function<void(int)> fn){
  auto h=add(L"COMBOBOX",L"",x,y,w,300,CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL,[fn](HWND h,int code){if(code==CBN_SELCHANGE){int i=ComboBox_GetCurSel(h);if(i>=0)fn(i);}});
  for(auto& a:options)ComboBox_AddString(h,a.c_str());ComboBox_SetCurSel(h,chosen);return h;
 }
 void choice(S k,vector<S> options,int x,int y,int w,int def=0){
  combo(options,cfg().ip(k,def,0,(int)options.size()-1),x,y,w,[k](int i){cfg().set(k,i);apply();});
 }
 void color(S text,S k,U def,int x,int y){
  label(text,x,y+4,96);auto h=input(k,hexColor(def),x+96,y,106);
  button(L"…",x+205,y-2,36,[=]{
   static COLORREF custom[16]{};CHOOSECOLORW o{sizeof(o)};o.hwndOwner=settings;o.lpCustColors=custom;o.Flags=CC_FULLOPEN|CC_RGBINIT;
   U v=rgb(getText(h),def);o.rgbResult=RGB(v>>16,v>>8,v);
   if(ChooseColorW(&o))SetWindowTextW(h,hexColor(RGB(GetBValue(o.rgbResult),GetGValue(o.rgbResult),GetRValue(o.rgbResult))).c_str());
  });
 }
 void selectMetric(int y){
  vector<S> v;for(int i=0;i<N;i++)v.push_back(group(i)+L"   ·   "+metricName(i));
  combo(v,item,0,y,505,[this](int i){item=i;rebuild();});
 }
 void statusText(){
  if(!status)return;auto& v=engine.m[item].v;S s;
  if(!engine.m[item].on)s=tr(L"未采集",L"Monitoring off");else if(!v.reason.empty())s=v.explanation();else if(v.multi.size())s=num(v.multi.size())+tr(L" 个读数",L" readings");else s=formatValue(v,v.x,2)+L" "+v.unit;
  if(s!=getText(status))SetWindowTextW(status,s.c_str());
 }
 void move(int dir){
  auto p=find(sequence.begin(),sequence.end(),item);if(p==sequence.end()||(dir<0&&p==sequence.begin())||(dir>0&&p+1==sequence.end()))return;
  iter_swap(p,p+dir);S s;for(int i:sequence)s+=num(i)+L" ";cfg()[L"order"]=s;apply();rebuild();
 }
 void metrics(){
  sequence=orderOf(cfg());list=add(WC_LISTVIEWW,L"",0,72,269,413,WS_TABSTOP|LVS_REPORT|LVS_NOCOLUMNHEADER|LVS_SINGLESEL|LVS_SHOWSELALWAYS,{},WS_EX_CLIENTEDGE);
  ListView_SetExtendedListViewStyle(list,LVS_EX_CHECKBOXES|LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);
  LVCOLUMNW col{};col.mask=LVCF_WIDTH;col.cx=px(244);ListView_InsertColumn(list,0,&col);
  int sel=0;for(int j=0;j<N;j++){
   int i=sequence[j];S name=metricName(i);if(i==RPM)name+=L" RPM";
   LVITEMW l{};l.mask=LVIF_TEXT;l.iItem=j;l.pszText=name.data();ListView_InsertItem(list,&l);ListView_SetCheckState(list,j,cfg().ip(key(i)));if(item==i)sel=j;
  }
  ListView_SetItemState(list,sel,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);ListView_EnsureVisible(list,sel,FALSE);
  button(tr(L"上移",L"Up"),0,495,64,[this]{move(-1);});button(tr(L"下移",L"Down"),68,495,64,[this]{move(1);});
  button(tr(L"全选",L"All"),136,495,64,[]{for(int i=0;i<N;i++)cfg().set(key(i),1);apply();rebuild();});
  button(tr(L"全关",L"None"),204,495,64,[]{for(int i=0;i<N;i++)cfg().set(key(i),0);apply();rebuild();});
  label(group(item)+L"   /   "+metricName(item),284,76,226);
  status=label(L"",284,108,221,87);statusText();
  label(tr(L"显示简称",L"Custom label"),284,207,212);input(key(item,L"alias"),L"",284,235,217);
  if(item==WALLCLOCK){
   label(tr(L"本地时间格式",L"Local time format"),284,279,220);
   clockChoice(284,306,217);
   auto hint=label(tr(L"只在整分或整秒更新，不受全局采样频率影响。",L"Updates once per minute or second, independently of the sample rate."),284,350,221,80);
   SendMessageW(hint,WM_SETFONT,(WPARAM)hintFont,0);
   button(tr(L"时间颜色",L"Time color"),284,434,217,[this]{page=7;rebuild();});
  }else{
  label(tr(L"小数位数  0 – 4，留空自动",L"Decimals (0–4, blank for auto)"),284,279,220);input(key(item,L"digits"),L"",284,306,217);
  label(tr(L"单项采样间隔  (毫秒)",L"Sample interval (ms)"),284,352,215);input(key(item,L"rate"),L"",284,381,217);
  button(tr(L"阈值、颜色与曲线",L"Alerts, colors and graphs"),284,434,217,[this]{page=7;rebuild();});
  }
  label(tr(L"取消勾选即停止采集。",L"Uncheck to stop sampling."),284,497,222);
 }
 void fill(){
  if(!settings)return;filling=true;SendMessageW(settings,WM_SETREDRAW,FALSE,0);
  for(HWND h:children)DestroyWindow(h);children.clear();callbacks.clear();list=status=editName=nullptr;
  language=nullptr;
  if(!ListBox_GetCount(nav)||navEnglish!=db.english){
   navEnglish=db.english;
   ListBox_ResetContent(nav);
   for(auto& pageName:pages)ListBox_AddString(nav,pageName.get());
  }
  ListBox_SetCurSel(nav,page);
  auto a=label(pages[page].get(),0,21,310,40);SendMessageW(a,WM_SETFONT,(WPARAM)title,0);
  auto& c=cfg();auto current=db.list[db.active].displayName();
  add(L"STATIC",current,314,32,191,25,SS_RIGHT|SS_ENDELLIPSIS|SS_NOPREFIX);
  if(page==0){
   label(L"语言 / Language",0,73,154);
   language=combo({L"简体中文",L"English"},db.english,160,69,345,[](int i){changeLanguage(i==1);});
   check(tr(L"显示浮窗",L"Show overlay"),L"",0,110,visible?2:0,240,[]{action(0);});
   check(tr(L"暂停监控",L"Pause monitoring"),L"",262,110,paused?2:0,230,[]{action(1);});
   pointerOptions(146);
   check(tr(L"始终置顶",L"Always on top"),L"top",0,182,1);
   check(tr(L"隐藏后继续采集",L"Keep monitoring while hidden"),L"keep",262,182);
   check(tr(L"隐藏任务栏按钮",L"Hide taskbar button"),L"tool",0,218,1);check(tr(L"从 Alt + Tab 隐藏",L"Hide from Alt + Tab"),L"alt",262,218,1);
   label(tr(L"显卡",L"GPU"),0,265,94);vector<S> namesA{tr(L"自动选择 · 优先 NVIDIA",L"Auto · Prefer NVIDIA")},ids{L""};int idx=0;
   for(auto& d:adapters()){ids.push_back(d.name);namesA.push_back(d.name);if(c.str(L"adapter")==d.name)idx=(int)ids.size()-1;}
   combo(namesA,idx,96,261,409,[ids](int i){cfg()[L"adapter"]=ids[i];for(int j=GPU;j<=SHARED;j++)if(j<=DEC||j>=VRUSED)engine.invalidate(j);apply();});
   vector<S> drives;idx=0;for(wchar_t ch='A';ch<='Z';ch++){S d=S(1,ch)+L":";if(GetDriveTypeW((d+L"\\").c_str())==DRIVE_FIXED){if(c.str(L"disk",L"C:")==d)idx=(int)drives.size();drives.push_back(d);}}
   label(tr(L"本地卷",L"Drive"),0,305,94);combo(drives,idx,96,301,150,[drives](int i){cfg()[L"disk"]=drives[i];for(int j=READS;j<=FREEGB;j++)engine.invalidate(j);apply();});
   check(tr(L"登录时自动启动",L"Start at sign-in"),L"",262,301,startup()?2:0,230,[]{toggleStartup();});
   check(tr(L"仅监控 GPU 占用率时也优先使用 NVML",L"Prefer NVML even when only GPU usage is selected"),L"preferNV",0,341,0,500);
   check(tr(L"读取已有 LibreHardwareMonitor 的 CPU 传感器",L"Read CPU sensors from a running LibreHardwareMonitor instance"),L"bridge",0,375,0,500,[]{cfg().set(L"bridge",!cfg().ip(L"bridge"));for(int i=CTEMP;i<=CFAN;i++)engine.invalidate(i);apply();});
   note(tr(L"可选的本地 WMI 查询可能增加延迟。程序不会安装驱动或启动第三方软件。未公开的读数显示 N/A。",L"Local WMI queries can add latency. Rako never installs drivers or starts other apps. Unavailable readings show N/A."),411,64);
   check(tr(L"显示当前时间",L"Show local time"),key(WALLCLOCK),0,466);
   clockChoice(262,466,242);
   note(tr(L"双击托盘图标或重新打开 EXE 可返回设置。",L"Double-click the tray icon or run the EXE again to open settings."),510,34);
  }else if(page==1)metrics();
  else if(page==2){
   vector<S> t;for(auto& z:themes)t.push_back(z.name.get());t.push_back(tr(L"自定义",L"Custom"));
   label(tr(L"主题",L"Theme"),0,78);combo(t,c.ip(L"theme",0,0,6),120,73,384,[](int i){if(i<6)theme(i);else cfg().set(L"theme",6);apply();rebuild();});
   field(tr(L"字体",L"Font"),L"font",L"Microsoft YaHei UI",0,116,505);
   field(tr(L"字号 (DIP)",L"Font size (DIP)"),L"size",L"15",0,159);field(tr(L"全局小数位",L"Decimals"),L"digits",L"",262,159);
   check(tr(L"粗体",L"Bold"),L"bold",0,203);check(tr(L"等宽数字",L"Monospaced digits"),L"mono",262,203,1);
   check(tr(L"显示名称",L"Show labels"),L"labels",0,240,1);check(tr(L"显示单位",L"Show units"),L"units",262,240,1);
   choice(L"layout",{tr(L"纵向列表",L"Vertical list"),tr(L"多列排列",L"Multiple columns"),tr(L"横向紧凑",L"Compact row")},0,282,154);choice(L"align",{tr(L"数值左对齐",L"Align left"),tr(L"数值居中",L"Center values"),tr(L"数值右对齐",L"Align right")},168,282,158,2);
   field(tr(L"列数",L"Columns"),L"cols",L"2",345,282,158,73);
   field(tr(L"行间距",L"Row spacing"),L"gap",L"4",0,326);field(tr(L"列间距",L"Column gap"),L"gutter",L"20",262,326);
   field(tr(L"内边距",L"Padding"),L"pad",L"13",0,368);check(tr(L"按类型分组",L"Group by category"),L"group",262,368);
   check(tr(L"自动宽度",L"Auto width"),L"autoW",0,413,1);check(tr(L"自动高度",L"Auto height"),L"autoH",262,413,1);
   field(tr(L"固定单列宽",L"Column width"),L"width",L"236",0,456);field(tr(L"固定总高度",L"Fixed height"),L"height",L"320",262,456);
   note(tr(L"尺寸使用 96 DPI 逻辑像素。固定尺寸过小时会截断内容。",L"Sizes use 96 DPI units. Fixed sizes may clip content."),502);
  }else if(page==3){
   const wchar_t* labels[]={tr(L"背景",L"Background"),tr(L"名称",L"Labels"),tr(L"数值",L"Values"),tr(L"单位",L"Units"),tr(L"分隔线",L"Dividers"),tr(L"边框",L"Border")};
   for(int i=0;i<6;i++)color(labels[i],colorKeys[i],themes[0].colors[i],i%2*262,77+i/2*45);
   field(tr(L"背景不透明 %",L"BG opacity %"),L"alpha",L"82",0,221);field(tr(L"文字不透明 %",L"Text opacity %"),L"textAlpha",L"100",262,221);
   field(tr(L"整体不透明 %",L"Total opacity %"),L"opacity",L"100",0,267);field(tr(L"边框不透明 %",L"Border opacity %"),L"edgeAlpha",L"65",262,267);
   check(tr(L"圆角",L"Round corners"),L"round",0,320,1);check(tr(L"边框",L"Border"),L"border",262,320);
   check(tr(L"分隔线",L"Dividers"),L"lines",0,360);check(tr(L"分组标题",L"Group headings"),L"heads",262,360);
   check(tr(L"文字阴影",L"Text shadow"),L"shadow",0,400);check(tr(L"文字描边",L"Text outline"),L"stroke",262,400);
   check(tr(L"百分比进度条",L"Percentage bars"),L"bars",0,440);
   note(tr(L"可输入 #RRGGBB 或 12,34,56。描边及阴影需要额外绘制，建议在低刷新率下使用。",L"Enter #RRGGBB or 12,34,56. Outlines and shadows require extra drawing. Use a lower refresh rate for these effects."),486);
  }else if(page==4){
   vector<S> opts{tr(L"跟随当前主显示器",L"Follow the primary display")},ids{L""};int idx=0;for(auto& d:screens){ids.push_back(d.id);opts.push_back(d.title());if(d.id==c.str(L"screen"))idx=(int)ids.size()-1;}
   if(!idx&&!c.str(L"screen").empty()){idx=(int)ids.size();ids.push_back(c.str(L"screen"));opts.push_back(tr(L"已保存的显示器 · 离线",L"Saved display · Offline"));}
   combo(opts,idx,0,74,505,[ids](int i){setMonitor(ids[i]);});
   label(tr(L"断开时",L"If disconnected"),0,126);choice(L"fallback",{tr(L"临时显示在主屏",L"Use the primary display temporarily"),tr(L"暂时隐藏",L"Hide until reconnected"),tr(L"移到其他副屏",L"Move to another secondary display")},124,121,380);
   label(tr(L"定位方式",L"Position"),0,177);choice(L"anchor",{tr(L"左上",L"Top left"),tr(L"正上",L"Top center"),tr(L"右上",L"Top right"),tr(L"左侧中央",L"Middle left"),tr(L"屏幕中央",L"Center"),tr(L"右侧中央",L"Middle right"),tr(L"左下",L"Bottom left"),tr(L"正下",L"Bottom center"),tr(L"右下",L"Bottom right"),tr(L"自定义坐标",L"Custom coordinates")},124,172,380,2);
   field(tr(L"水平边距",L"X margin"),L"mx",L"20",0,225);field(tr(L"垂直边距",L"Y margin"),L"my",L"20",262,225);
   field(tr(L"自定义 X",L"Custom X"),L"x",L"20",0,270);field(tr(L"自定义 Y",L"Custom Y"),L"y",L"20",262,270);
   check(tr(L"避开任务栏",L"Avoid taskbar"),L"work",0,320,1);check(tr(L"锁定位置",L"Lock position"),L"locked",262,320,1);
   pointerOptions(362);
   button(tr(L"临时解锁并移动",L"Unlock and move"),0,412,240,startMove);button(tr(L"重置到主屏右上",L"Reset to top right of primary"),262,412,240,[]{action(7);});
   note(tr(L"穿透和拖动只能选一项。启用拖动会解锁位置。临时移动后自动恢复原设置。",L"Turn off click-through to enable dragging and unlock the position. A temporary move restores your previous settings on release."),474);
  }else if(page==5){
   vector<int> rates={10000,5000,2000,1000,500,333,250,200,100,67,50,33};vector<S> t;int idx=12;
   for(int i=0;i<12;i++){int r=rates[i];t.push_back(r>1000?tr(L"每 ",L"Every ")+num(r/1000)+tr(L" 秒",L" seconds"):num(int(round(1000./r)))+tr(L" 次 / 秒",L" Hz"));if(c.ip(L"ms",500,33,600000)==r)idx=i;}t.push_back(tr(L"自定义间隔",L"Custom interval"));
   label(tr(L"全局频率",L"Refresh rate"),0,81);combo(t,idx,122,76,383,[rates](int i){if(i<12){cfg().set(L"ms",rates[i]);apply();rebuild();}});
   field(tr(L"全局间隔 ms",L"Interval (ms)"),L"ms",L"500",0,133);
   label(tr(L"单项覆盖",L"Per-metric override"),0,207);selectMetric(244);
   if(item==WALLCLOCK){
    clockChoice(0,300,242);
    note(tr(L"当前时间按所选格式每分钟或每秒更新，无需设置采样间隔。",L"Local time updates once per minute or second according to the format you choose."),368,70);
   }else{
   field(tr(L"间隔 ms",L"Interval (ms)"),key(item,L"rate"),L"",0,300);
   button(tr(L"清除所有单项覆盖",L"Clear all overrides"),262,298,242,[]{for(int i=0;i<N;i++)cfg().erase(key(i,L"rate"));apply();rebuild();});
   note(tr(L"留空或 0 跟随全局，范围 33 – 600000 ms。高频刷新会增加开销。热传感器、功率、电池和 GPU 等有独立频率上限。",L"Leave blank or enter 0 to use the global rate. Range 33–600000 ms. Faster updates use more resources. Some sensors have rate limits."),368,70);
   }
   note(tr(L"帧事件独立采集。降低刷新率不会跳过帧样本。启用节能后最短间隔为 2 秒。",L"Frame capture runs independently of refresh rate. Battery Saver uses intervals of at least 2 seconds."),463);
  }
  else if(page==6){
   label(tr(L"目标 EXE 或 PID，留空自动识别",L"Target EXE or PID (leave blank for auto-detection)"),0,72);input(L"target",L"",0,104,330);button(tr(L"浏览程序…",L"Browse…"),343,102,162,chooseExe);
   vector<S> namesP={tr(L"从运行中的进程选择，按 EXE 名称保存",L"Select a running process to save its EXE name")};HANDLE h=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
   if(h!=INVALID_HANDLE_VALUE){PROCESSENTRY32W e{sizeof(e)};if(Process32FirstW(h,&e))do{if(e.th32ProcessID&&e.th32ProcessID!=GetCurrentProcessId())namesP.push_back(e.szExeFile);}while(Process32NextW(h,&e));CloseHandle(h);}
   sort(namesP.begin()+1,namesP.end());namesP.erase(unique(namesP.begin(),namesP.end()),namesP.end());
   combo(namesP,0,0,148,505,[namesP](int i){if(i){cfg()[L"target"]=namesP[i];apply();rebuild();}});
   check(tr(L"自动识别仅看主屏",L"Primary display only"),L"primary",0,193,1);check(tr(L"锁定到目标退出",L"Lock until the process exits"),L"lockgame",262,193,1);
   field(tr(L"白名单",L"Allow list"),L"white",L"",0,240,505);field(tr(L"排除名单",L"Exclude list"),L"black",L"",0,283,505);
   label(tr(L"无游戏时",L"No game"),0,337);choice(L"nogame",{tr(L"显示 N/A",L"Show N/A"),tr(L"隐藏帧率及游戏项目",L"Hide game metrics"),tr(L"隐藏整个浮窗",L"Hide the entire overlay")},122,332,383);
   label(tr(L"统计窗口",L"Time range"),0,385);vector<int> spans={5,10,30,60,0};auto it=find(spans.begin(),spans.end(),c.ip(L"span",10,0,60));
   combo({tr(L"5 秒",L"5 seconds"),tr(L"10 秒",L"10 seconds"),tr(L"30 秒",L"30 seconds"),tr(L"60 秒",L"60 seconds"),tr(L"本次监控会话 · Low 近似",L"Current session · Approximate lows")},int(it-spans.begin()),122,380,383,[spans](int j){cfg().set(L"span",spans[j]);apply();});
   note(tr(L"自动模式优先主屏无边框全屏程序。窗口游戏请填 EXE 或白名单。名单用英文分号分隔。只统计 DXGI / D3D9 应用提交，不能推算实际显示帧或插帧。",L"Auto-detection favors borderless fullscreen apps on the primary display. For windowed games, specify an EXE or use the allow list. Separate names with semicolons. FPS counts DXGI / D3D9 submissions only."),446,88);
  }else if(page==7){
   selectMetric(77);
   if(item==WALLCLOCK){
    color(tr(L"时间颜色",L"Time color"),key(item,L"color"),rgb(c.str(L"value"),themes[0].colors[2]),0,123);
    button(tr(L"跟随主题",L"Use theme color"),262,121,240,[this]{cfg().erase(key(item,L"color"));apply();rebuild();});
    note(tr(L"当前时间是文本，不使用阈值或历史曲线。",L"Local time is a text value. Thresholds and graphs do not apply."),177);
   }else{
   check(tr(L"启用阈值变色",L"Use threshold colors"),key(item,L"warn"),0,123);check(tr(L"低于或等于阈值变色",L"Trigger at or below thresholds"),key(item,L"below"),262,123);
   field(tr(L"警告阈值",L"Warning level"),key(item,L"yellow"),L"80",0,169);field(tr(L"危险阈值",L"Critical level"),key(item,L"red"),L"95",262,169);
   color(tr(L"正常",L"Normal"),key(item,L"color"),rgb(c.str(L"value"),themes[0].colors[2]),0,215);
   button(tr(L"跟随主题",L"Use theme color"),262,213,240,[this]{cfg().erase(key(item,L"color"));apply();rebuild();});
   color(tr(L"警告",L"Warning"),key(item,L"caution"),0xffc553,0,259);color(tr(L"危险",L"Critical"),key(item,L"danger"),0xff655e,262,259);
   check(tr(L"启用历史曲线",L"Show history graph"),key(item,L"graph"),0,320);color(tr(L"曲线",L"Graph"),key(item,L"curve"),0x58eddf,262,318);
   field(tr(L"高度",L"Height"),key(item,L"height"),L"24",0,368);field(tr(L"历史秒数",L"History (s)"),key(item,L"seconds"),L"60",262,368);
   field(tr(L"最多点数",L"Max points"),key(item,L"points"),L"120",0,412);
   note(tr(L"适用于数值项，最多 4096 点。曲线增加绘制和内存开销。低于阈值模式请将危险值设得比警告值小。",L"Graphs store up to 4096 points per reading and use extra memory and CPU. For low-value alerts, set the critical level below the warning level."),468,65);
   }
  }else if(page==8){
   for(int i=0;i<8;i++){
    label(actions[i].get(),0,80+43*i,177);
    HWND hot=add(HOTKEY_CLASSW,L"",183,76+43*i,314,29,WS_TABSTOP,[i](HWND h,int code){
     if(code==EN_CHANGE){cfg().set(key(i,L"hot"),(int)SendMessageW(h,HKM_GETHOTKEY,0,0));hotkeys(true);scheduleSave();}
    },WS_EX_CLIENTEDGE);
    SendMessageW(hot,HKM_SETHOTKEY,c.ip(key(i,L"hot"),0,0,65535),0);
   }
   button(tr(L"关闭全部快捷键",L"Disable all hotkeys"),0,438,200,[]{for(int i=0;i<8;i++)cfg().erase(key(i,L"hot"));hotkeys(false);scheduleSave();rebuild();});
   note(hotError.empty()?tr(L"在输入框内按组合键，按退格键清除。快捷键按配置方案保存。",L"Press a key combination in a field. Backspace clears it. Hotkeys are saved per profile."):hotError,490);
  }else if(page==9){
   vector<S> opts;for(auto& p:db.list)opts.push_back(p.displayName());combo(opts,db.active,0,73,505,useProfile);
   editName=input(L"",current,0,126,240,false);
   button(tr(L"另存为",L"Save as"),254,124,79,[this]{S n=getText(editName);if(n.empty()||db.list.size()>=32){tell(tr(L"请输入名称，最多 32 份配置。",L"Enter a name. You can have up to 32 profiles."));return;}Profile p{n,cfg()};p.cfg.set(L"userName",1);db.list.push_back(p);useProfile((int)db.list.size()-1);});
   button(tr(L"重命名",L"Rename"),338,124,82,[this]{S n=getText(editName);if(n.empty())return;if(n==db.list[db.active].displayName())return;db.list[db.active].name=n;cfg().set(L"userName",1);scheduleSave();rebuild();});
   button(tr(L"删除",L"Delete"),425,124,80,[]{if(db.list.size()>1&&MessageBoxW(settings,tr(L"删除当前配置？",L"Delete this profile?"),tr(L"确认",L"Confirm"),MB_YESNO)==IDYES){db.list.erase(db.list.begin()+db.active);useProfile(0);}});
   check(tr(L"节能限速 · 采样间隔至少 2 秒",L"Power saving · Sample at most once every 2 seconds"),L"eco",0,193,0,470);
   check(tr(L"电池供电时自动切到节能方案",L"Switch to a power-saving profile on battery"),L"",0,238,db.battery?2:0,470,[]{db.battery=!db.battery;updatePower();scheduleSave();});
   note(tr(L"自动切换使用首个勾选节能限速的方案。建议保留仅含 CPU、RAM 的电池预设，避免主动唤醒独显。",L"Rako uses the first profile with power saving enabled. To keep the dedicated GPU asleep, use only CPU and RAM in that profile."),282,68);
   button(tr(L"导入配置…",L"Import…"),0,370,158,[]{transfer(false);});button(tr(L"导出全部…",L"Export all…"),172,370,158,[]{transfer(true);});
   button(tr(L"恢复出厂设置",L"Restore defaults"),344,370,161,[]{if(MessageBoxW(settings,tr(L"恢复四个预设并替换全部方案？",L"Replace all profiles with the four built-in presets?"),tr(L"确认",L"Confirm"),MB_YESNO)==IDYES){db.reset();useProfile(1);}});
   note(tr(L"配置在本地自动保存。导入将替换所有方案，建议先导出备份。\r\n",L"Settings are saved locally. Importing replaces all profiles. Export a backup first.\r\n")+home.wstring(),438,93);
  }else{
   label(L"Rako’s Performance Monitor    /    1.2.0    x64",0,84);
   note(tr(L"离线运行   ·   Win32   ·   GDI+   ·   DirectX ETW   ·   NVIDIA NVML",L"Offline   ·   Win32   ·   GDI+   ·   DirectX ETW   ·   NVIDIA NVML"),128);
   note(tr(L"只读监控，不注入游戏。无游戏或硬件未公开相应传感器时显示 N/A。可在「监控项目」中选择对应行查看原因。",L"Read-only monitoring without game injection. N/A means no game or no sensor data. Select a row in Metrics for details."),194,74);
   note(tr(L"FPS 为最近一秒的应用提交速率。平均 FPS 为帧间隔总数除以总秒数。Low 为最慢一组帧间隔的平均值取倒数。详细口径与使用限制见随附说明。",L"FPS measures submissions over the last second. Average FPS divides the number of frame intervals by elapsed seconds. Lows use the reciprocal of the mean of the slowest intervals. See the guide for details."),289,90);
   note(tr(L"关闭设置后继续在托盘运行。右键托盘图标可暂停或完全退出。",L"Closing settings keeps Rako in the tray. Right-click its icon to pause or exit."),421);
  }
  filling=false;SendMessageW(settings,WM_SETREDRAW,TRUE,0);RedrawWindow(settings,0,0,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_ERASE);
 }
 void init(HWND h){
  settings=h;dpi=GetDpiForWindow(h);fonts();
  nav=CreateWindowExW(0,L"LISTBOX",0,WS_CHILD|WS_TABSTOP|WS_VISIBLE|LBS_NOTIFY|LBS_OWNERDRAWFIXED|LBS_HASSTRINGS|LBS_NOINTEGRALHEIGHT,px(10),px(83),px(139),px(449),h,(HMENU)10,inst,0);
  SendMessageW(nav,LB_SETITEMHEIGHT,0,px(39));fill();
 }
 void draw(HDC h,RECT r,S text,COLORREF color,HFONT f,HBRUSH bg){
  FillRect(h,&r,bg);auto o=SelectObject(h,f);SetBkMode(h,TRANSPARENT);SetTextColor(h,color);r.left+=px(15);DrawTextW(h,text.c_str(),-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);SelectObject(h,o);
 }
 LRESULT message(HWND h,UINT u,WPARAM w,LPARAM l){
  switch(u){
   case WM_CREATE:init(h);return 0;
   case WM_ERASEBKGND:{HDC dc=(HDC)w;RECT r;GetClientRect(h,&r);FillRect(dc,&r,light);r.right=px(160);FillRect(dc,&r,dark);
    draw(dc,{px(8),px(12),px(157),px(52)},L"RAKO",RGB(143,238,190),logo,dark);draw(dc,{px(9),px(46),px(159),px(68)},L"MONITOR   /   1.2",RGB(164,185,194),hintFont,dark);return 1;}
   case WM_DRAWITEM:{auto p=(DRAWITEMSTRUCT*)l;if(p->itemID>=size(pages))break;bool sel=p->itemState&ODS_SELECTED;
    HBRUSH b=sel?CreateSolidBrush(RGB(37,66,68)):dark;draw(p->hDC,p->rcItem,pages[p->itemID].get(),sel?RGB(162,247,210):RGB(209,220,229),font,b);if(sel)DeleteObject(b);return 1;}
   case WM_CTLCOLORLISTBOX:if((HWND)l==nav)return (LRESULT)dark;break;
   case WM_CTLCOLORSTATIC:SetBkMode((HDC)w,TRANSPARENT);SetTextColor((HDC)w,IsWindowEnabled((HWND)l)?RGB(34,50,63):GetSysColor(COLOR_GRAYTEXT));return (LRESULT)light;
   case WM_COMMAND:if(!filling){
    if(LOWORD(w)==10&&HIWORD(w)==LBN_SELCHANGE){page=ListBox_GetCurSel(nav);rebuild();}
    else if(callbacks.count(LOWORD(w))){auto fn=callbacks[LOWORD(w)];fn((HWND)l,HIWORD(w));}
    else if(LOWORD(w)==IDCANCEL)DestroyWindow(h);
   }return 0;
   case WM_NOTIFY:if(!filling&&list&&((NMHDR*)l)->hwndFrom==list&&((NMHDR*)l)->code==LVN_ITEMCHANGED){
    auto p=(NMLISTVIEW*)l;if(p->iItem<0||p->iItem>=N)break;int id=sequence[p->iItem];
    if((p->uNewState^p->uOldState)&LVIS_STATEIMAGEMASK){cfg().set(key(id),ListView_GetCheckState(list,p->iItem));apply();}
    if((p->uNewState&LVIS_SELECTED)&&id!=item){item=id;rebuild();}
   }return 0;
   case WM_TIMER:if(w==5){KillTimer(h,5);apply();}return 0;
   case refreshMsg:fill();return 0;
   case WM_DPICHANGED:{auto r=(RECT*)l;SetWindowPos(h,0,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
    dpi=HIWORD(w);dispose();fonts();MoveWindow(nav,px(10),px(83),px(139),px(449),TRUE);SendMessageW(nav,LB_SETITEMHEIGHT,0,px(39));rebuild();return 0;}
   case WM_CLOSE:apply();DestroyWindow(h);return 0;
   case WM_DESTROY:filling=true;callbacks.clear();children.clear();settings=list=status=nav=nullptr;dispose();return 0;
  }return DefWindowProcW(h,u,w,l);
 }
} ui;
void rebuild(){if(settings)PostMessageW(settings,refreshMsg,0,0);}
void openSettings(){
 if(!settings){
  DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
  int dpi=GetDpiForSystem();RECT r{0,0,MulDiv(724,dpi,96),MulDiv(552,dpi,96)};AdjustWindowRectExForDpi(&r,style,FALSE,0,dpi);
  RECT work;SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);int w=r.right-r.left,h=r.bottom-r.top;
  CreateWindowExW(WS_EX_CONTROLPARENT,L"RakoSettings",L"Rako’s Performance Monitor",style,max(0L,(work.right-w)/2),max(0L,(work.bottom-h)/2),w,h,0,0,inst,0);
 }
 ShowWindow(settings,SW_RESTORE);SetForegroundWindow(settings);
}
