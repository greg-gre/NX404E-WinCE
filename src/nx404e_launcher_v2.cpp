#include <windows.h>
#include <wchar.h>
#include <stdio.h>

static wchar_t dir[MAX_PATH], logpath[MAX_PATH];
static HWND info;
static void logline(const wchar_t *s){
 HANDLE f=CreateFileW(logpath,GENERIC_WRITE,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
 if(f==INVALID_HANDLE_VALUE)return;
 SetFilePointer(f,0,NULL,FILE_END);
 char line[1024];int j=0;
 for(int i=0;s[i] && j<1000;i++){unsigned int c=s[i];line[j++]=(c>=32 && c<127)?(char)c:'?';}
 line[j++]='\r';line[j++]='\n';DWORD n;WriteFile(f,line,j,&n,NULL);FlushFileBuffers(f);CloseHandle(f);
}
static void report(const wchar_t *s){SetWindowTextW(info,s);logline(s);}
static void details(const wchar_t *path){
 wchar_t msg[600];DWORD a=GetFileAttributesW(path);
 if(a==INVALID_FILE_ATTRIBUTES){wsprintfW(msg,L"MISSING %s (error %lu)",path,GetLastError());logline(msg);return;}
 HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
 if(f==INVALID_HANDLE_VALUE){wsprintfW(msg,L"FOUND %s; OPEN error %lu",path,GetLastError());logline(msg);return;}
 DWORD size=GetFileSize(f,NULL);CloseHandle(f);
 wsprintfW(msg,L"FOUND %s; bytes=%lu",path,size);logline(msg);
}
static void test(const wchar_t *file){
 wchar_t path[MAX_PATH],dll[MAX_PATH],msg[650];
 if(wcslen(dir)+wcslen(file)+2>=MAX_PATH){report(L"Path too long");return;}
 wcscpy(path,dir);wcscat(path,L"\\");wcscat(path,file);
 wcscpy(dll,dir);wcscat(dll,L"\\adb_driver.dll");
 logline(L"=== NEW TEST ===");details(path);details(dll);
 if(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES){report(L"Executable missing; see log");return;}
 STARTUPINFOW si;PROCESS_INFORMATION pi;BOOL ok=FALSE;DWORD error=0;
 for(int variant=1;variant<=3;variant++){
  ZeroMemory(&si,sizeof(si));ZeroMemory(&pi,sizeof(pi));si.cb=sizeof(si);
  wchar_t cmd[MAX_PATH+4];wcscpy(cmd,L"\"");wcscat(cmd,path);wcscat(cmd,L"\"");
  // Variant 1: executable path only. 2: command line only. 3: path and working directory.
  LPCWSTR app=(variant==2)?NULL:path;
  LPWSTR args=(variant==2)?cmd:NULL;
  LPCWSTR cwd=(variant==3)?dir:NULL;
  wsprintfW(msg,L"CreateProcess variant %d, app=%s, cwd=%s",variant,app?L"absolute":L"NULL",cwd?L"launcher-dir":L"NULL");logline(msg);
  SetLastError(0);
  ok=CreateProcessW(app,args,NULL,NULL,FALSE,0,NULL,cwd,&si,&pi);
  error=ok?0:GetLastError();
  wsprintfW(msg,L"variant=%d success=%d error=%lu",variant,(int)ok,error);logline(msg);
  if(ok){CloseHandle(pi.hThread);CloseHandle(pi.hProcess);break;}
 }
 if(ok)report(L"Process created. Check its screen; see log.");
 else{wsprintfW(msg,L"All variants failed. Last error %lu",error);report(msg);}
}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 switch(m){
 case WM_CREATE:
  CreateWindowW(L"BUTTON",L"1. Diagnostic ZCarlink",WS_VISIBLE|WS_CHILD|BS_PUSHBUTTON,35,65,720,80,h,(HMENU)101,NULL,NULL);
  CreateWindowW(L"BUTTON",L"2. Projection USB",WS_VISIBLE|WS_CHILD|BS_PUSHBUTTON,35,165,720,80,h,(HMENU)102,NULL,NULL);
  CreateWindowW(L"BUTTON",L"3. Quitter",WS_VISIBLE|WS_CHILD|BS_PUSHBUTTON,35,265,720,70,h,(HMENU)103,NULL,NULL);
  info=CreateWindowW(L"STATIC",L"V2 log enabled",WS_VISIBLE|WS_CHILD,35,360,730,55,h,NULL,NULL,NULL);return 0;
 case WM_COMMAND:
  if(LOWORD(w)==101)test(L"ZCarlink_Check.exe");
  if(LOWORD(w)==102)test(L"ZCarlink_USB.exe");
  if(LOWORD(w)==103)DestroyWindow(h);
  return 0;
 case WM_DESTROY:logline(L"Launcher closed");PostQuitMessage(0);return 0;
 }return DefWindowProcW(h,m,w,l);
}
int WINAPI WinMain(HINSTANCE hi,HINSTANCE,LPWSTR,int){
 wchar_t self[MAX_PATH];if(!GetModuleFileNameW(NULL,self,MAX_PATH))return 1;
 wchar_t *s=wcsrchr(self,L'\\');if(!s)return 2;*s=0;wcscpy(dir,self);
 if(wcslen(dir)+30>=MAX_PATH)return 3;
 wcscpy(logpath,dir);wcscat(logpath,L"\\NX404E_ZCarlink_LOG.txt");
 logline(L"=== NX404E ZCarlink launcher V2 started ===");logline(dir);
 WNDCLASSW wc;ZeroMemory(&wc,sizeof(wc));wc.lpfnWndProc=proc;wc.hInstance=hi;wc.lpszClassName=L"NX404EZV2";wc.hbrBackground=(HBRUSH)GetStockObject(WHITE_BRUSH);
 if(!RegisterClassW(&wc))return 4;
 HWND h=CreateWindowW(wc.lpszClassName,L"NX404E ZCarlink V2",WS_VISIBLE|WS_CAPTION|WS_SYSMENU,0,0,800,480,NULL,NULL,hi,NULL);
 if(!h)return 5;ShowWindow(h,SW_SHOW);UpdateWindow(h);
 MSG msg;while(GetMessageW(&msg,NULL,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return 0;
}
