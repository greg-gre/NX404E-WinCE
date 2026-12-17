#include <windows.h>
#include <wchar.h>

static HWND g_status = NULL;
static wchar_t g_dir[MAX_PATH];
static void status(const wchar_t *s) { if(g_status) SetWindowTextW(g_status,s); }
static bool start(const wchar_t *name) {
 wchar_t path[MAX_PATH], cmd[MAX_PATH];
 if(wcslen(g_dir)+wcslen(name)+2 >= MAX_PATH) {status(L"Chemin trop long");return false;}
 wcscpy(path,g_dir); wcscat(path,L"\\"); wcscat(path,name);
 DWORD attr=GetFileAttributesW(path);
 if(attr==0xFFFFFFFF || (attr&FILE_ATTRIBUTE_DIRECTORY)){status(L"Fichier absent sur SD");return false;}
 wcscpy(cmd,L"\"");wcscat(cmd,path);wcscat(cmd,L"\"");
 STARTUPINFOW si; PROCESS_INFORMATION pi;
 ZeroMemory(&si,sizeof(si));ZeroMemory(&pi,sizeof(pi));si.cb=sizeof(si);
 if(!CreateProcessW(path,cmd,NULL,NULL,FALSE,0,NULL,g_dir,&si,&pi)) {
  wchar_t s[128]; wsprintfW(s,L"Echec lancement, code %lu",GetLastError());status(s);return false;
 }
 CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
 status(L"Programme lance. Revenir ici pour un autre test.");return true;
}
static LRESULT CALLBACK wnd(HWND h,UINT m,WPARAM w,LPARAM l){
 switch(m){
 case WM_CREATE:
  CreateWindowW(L"BUTTON",L"1. Diagnostic ZCarlink",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,35,75,720,75,h,(HMENU)101,NULL,NULL);
  CreateWindowW(L"BUTTON",L"2. Projection USB",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,35,165,720,75,h,(HMENU)102,NULL,NULL);
  CreateWindowW(L"BUTTON",L"3. Quitter",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,35,255,720,75,h,(HMENU)103,NULL,NULL);
  g_status=CreateWindowW(L"STATIC",L"Test sur carte SD de copie uniquement",WS_CHILD|WS_VISIBLE,35,355,730,65,h,NULL,NULL,NULL);
  return 0;
 case WM_COMMAND:
  switch(LOWORD(w)){
  case 101:start(L"ZCarlink_Check.exe");break;
  case 102:start(L"ZCarlink_USB.exe");break;
  case 103:DestroyWindow(h);break;
  }return 0;
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }return DefWindowProcW(h,m,w,l);
}
int WINAPI WinMain(HINSTANCE hi,HINSTANCE,LPWSTR,int){
 wchar_t self[MAX_PATH]; if(!GetModuleFileNameW(NULL,self,MAX_PATH))return 1;
 wchar_t *slash=wcsrchr(self,L'\\'); if(!slash)return 2;*slash=0;wcscpy(g_dir,self);
 WNDCLASSW wc;ZeroMemory(&wc,sizeof(wc));wc.lpfnWndProc=wnd;wc.hInstance=hi;wc.lpszClassName=L"NX404EZLauncher";wc.hbrBackground=(HBRUSH)GetStockObject(WHITE_BRUSH);
 if(!RegisterClassW(&wc))return 3;
 HWND h=CreateWindowW(wc.lpszClassName,L"NX404E - ZCarlink test",WS_VISIBLE|WS_CAPTION|WS_SYSMENU,0,0,800,480,NULL,NULL,hi,NULL);
 if(!h)return 4;ShowWindow(h,SW_SHOW);UpdateWindow(h);
 MSG msg;while(GetMessageW(&msg,NULL,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return 0;
}
