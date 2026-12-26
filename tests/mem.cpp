#include "../src/core.h"
#include "../src/gpu.h"
void show(const char* name){struct Info{PROCESS_MEMORY_COUNTERS_EX base;SIZE_T pr;ULONG64 shared;}m{};GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&m,sizeof(m));printf("%s WS %.2f private %.2f\n",name,m.base.WorkingSetSize/1048576.,m.pr/1048576.);}
int main(){
 show("start");{Gpu tmp;tmp.configure(true,false,false,false,true);show("dxgi");Value v;for(int i=0;i<4;i++){tmp.sample([](int i){return i==GPU;},[&](int)->Value&{return v;});Sleep(400);printf("load %.2f ",v.x);show("pdh");}}Gpu g;g.lib=LoadLibraryExW(L"nvml.dll",0,LOAD_LIBRARY_SEARCH_SYSTEM32);show("load");
 g.init=!g.call("nvmlInit_v2");show("init");g.call("nvmlDeviceGetHandleByIndex_v2",0,&g.dev);U z[2];g.call("nvmlDeviceGetUtilizationRates",g.dev,z);show("read");
 g.release();show("release");auto a=adapters();show("dxgi");g.configure(true,true,false,false,true);show("both");g.close();show("closed");
}
