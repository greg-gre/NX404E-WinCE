#include <windows.h>
#include <stdio.h>
#include <wchar.h>

static FILE* log_file = NULL;
static void logline(const char* s) { if(log_file) { fprintf(log_file,"%s\r\n",s); fflush(log_file); } }
static void inspect(const wchar_t* path, const char* label) {
  WIN32_FIND_DATAW fd;
  HANDLE h=FindFirstFileW(path,&fd);
  if(h==INVALID_HANDLE_VALUE) { if(log_file) fprintf(log_file,"[FILE] %s absent error=%lu\r\n",label,(unsigned long)GetLastError()); }
  else { if(log_file) fprintf(log_file,"[FILE] %s present bytes=%lu\r\n",label,(unsigned long)fd.nFileSizeLow); FindClose(h); }
  if(log_file) fflush(log_file);
}
int WINAPI WinMain(HINSTANCE h,HINSTANCE p,LPWSTR cmd,int show) {
  wchar_t module[MAX_PATH]={0};
  GetModuleFileNameW(NULL,module,MAX_PATH);
  wchar_t* slash=wcsrchr(module,L'\\');
  if(!slash) { MessageBoxW(NULL,L"Chemin SD introuvable",L"NX404E",MB_OK); return 2; }
  *(slash+1)=0;
  wchar_t path[MAX_PATH];
  swprintf(path,L"%sNX404E_SAFE_DIAG.log",module);
  // WinCE C runtime accepts ANSI paths more consistently than wide fopen in some CeGCC builds.
  char logpath[MAX_PATH]={0};
  if(!WideCharToMultiByte(CP_ACP,0,path,-1,logpath,MAX_PATH,NULL,NULL)) return 3;
  log_file=fopen(logpath,"ab");
  if(!log_file) { MessageBoxW(NULL,L"Impossible d'ecrire le journal sur la SD",L"NX404E",MB_OK); return 4; }
  logline("[START] NX404E read-only diagnostic v0.1");
  SYSTEM_INFO si; GetSystemInfo(&si);
  fprintf(log_file,"[SYSTEM] processor_arch=%u processor_type=%lu\r\n",(unsigned)si.wProcessorArchitecture,(unsigned long)si.dwProcessorType);
  MEMORYSTATUS ms; memset(&ms,0,sizeof(ms)); ms.dwLength=sizeof(ms); GlobalMemoryStatus(&ms);
  fprintf(log_file,"[MEMORY] total=%lu free=%lu\r\n",(unsigned long)ms.dwTotalPhys,(unsigned long)ms.dwAvailPhys);
  HDC dc=GetDC(NULL);
  if(dc) { fprintf(log_file,"[DISPLAY] width=%d height=%d bits=%d\r\n",GetDeviceCaps(dc,HORZRES),GetDeviceCaps(dc,VERTRES),GetDeviceCaps(dc,BITSPIXEL)); ReleaseDC(NULL,dc); }
  const wchar_t* names[]={L"ZCarlink_Check.exe",L"ZCarlink_USB.exe",L"adb_driver.dll"};
  const char* labels[]={"ZCarlink_Check.exe","ZCarlink_USB.exe","adb_driver.dll"};
  for(int i=0;i<3;i++) { swprintf(path,L"%s%s",module,names[i]); inspect(path,labels[i]); }
  logline("[ADB] SKIPPED - no driver loading, no phone access");
  logline("[PROJECTION] SKIPPED - source and Android service not validated");
  logline("[END] completed"); fclose(log_file);
  MessageBoxW(NULL,L"Diagnostic termine. Voir NX404E_SAFE_DIAG.log sur la SD.",L"NX404E",MB_OK);
  return 0;
}
