#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <wchar.h>
#include <stdarg.h>

static FILE* logf=0;
static wchar_t sd[MAX_PATH]=L"";
static wchar_t outdir[MAX_PATH]=L"";
static wchar_t status[256]=L"Pret";
static HWND window=0;
static bool busy=false;
static unsigned long copies=0, errors=0, bytesCopied=0;
static int exitTaps=0;
static DWORD backupConfirmTick=0;
static unsigned long lastUsbPoll=0;
static bool sdReady=false;
static const int MAX_DEPTH=16;
static const unsigned long MAX_FILES=6000;
static const unsigned long MAX_BYTES=300UL*1024UL*1024UL;

static void writeLog(const wchar_t* fmt, ...) {
 wchar_t msg[1024]; va_list ap; va_start(ap,fmt); _vsnwprintf(msg,1023,fmt,ap); va_end(ap); msg[1023]=0;
 if(logf){
  char ascii[2048];int j=0;
  for(int i=0;msg[i] && j<2045;i++){wchar_t c=msg[i];ascii[j++]=(c>=32 && c<127)?(char)c:'?';}
  ascii[j]=0;fprintf(logf,"%s\r\n",ascii);fflush(logf);
 }
}
static bool dirExists(const wchar_t* p){DWORD a=GetFileAttributes(p); return a!=0xFFFFFFFF && (a&FILE_ATTRIBUTE_DIRECTORY)!=0;}
static bool ensureDir(const wchar_t* p){return dirExists(p)||CreateDirectory(p,NULL)!=0;}
static void setStatus(const wchar_t* s){wcsncpy(status,s,255);status[255]=0;if(window)InvalidateRect(window,NULL,TRUE);writeLog(L"STATUS %s",status);}
static bool initSD(){
 const wchar_t* choices[]={L"\\SD",L"\\Hard Disk",L"\\Storage Card",L"\\SDMMC"};
 for(int i=0;i<4;i++){
  if(!dirExists(choices[i]))continue;
  wchar_t p[MAX_PATH];_snwprintf(p,MAX_PATH-1,L"%s\\NX404E_TEST",choices[i]);p[MAX_PATH-1]=0;
  if(!ensureDir(p))continue;
  wchar_t probe[MAX_PATH];_snwprintf(probe,MAX_PATH-1,L"%s\\writecheck.tmp",p);probe[MAX_PATH-1]=0;
  HANDLE h=CreateFile(probe,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
  if(h==INVALID_HANDLE_VALUE)continue;
  CloseHandle(h);DeleteFile(probe);
  wcscpy(sd,choices[i]);wcscpy(outdir,p);
  wchar_t path[MAX_PATH];_snwprintf(path,MAX_PATH-1,L"%s\\REPORT.txt",outdir);path[MAX_PATH-1]=0;
  logf=_wfopen(path,L"a+");return logf!=0;
 }
 return false;
}
static void registryTree(HKEY root,const wchar_t* keyName,int depth){
 if(depth>4)return;
 HKEY h; if(RegOpenKeyEx(root,keyName,0,KEY_READ,&h)!=ERROR_SUCCESS)return;
 DWORD i=0; wchar_t name[128];DWORD len=128;DWORD type;BYTE data[512];DWORD size;
 while(i<128 && RegEnumValue(h,i++,name,&len,NULL,&type,data,&(size=sizeof(data)))==ERROR_SUCCESS){
  if(type==REG_SZ || type==REG_EXPAND_SZ){((wchar_t*)data)[255]=0;writeLog(L"REG %s\\%s = %s",keyName,name,(wchar_t*)data);}
  else writeLog(L"REG %s\\%s type=%lu bytes=%lu",keyName,name,type,size);
  len=128;
 }
 i=0;len=128;
 while(i<128 && RegEnumKeyEx(h,i++,name,&len,NULL,NULL,NULL,NULL)==ERROR_SUCCESS){
  wchar_t sub[256];_snwprintf(sub,255,L"%s\\%s",keyName,name);sub[255]=0;
  registryTree(root,sub,depth+1);len=128;
 }
 RegCloseKey(h);
}
static void systemReport(){
 OSVERSIONINFO v;ZeroMemory(&v,sizeof(v));v.dwOSVersionInfoSize=sizeof(v);GetVersionEx(&v);
 SYSTEM_INFO si;GetSystemInfo(&si);
 MEMORYSTATUS m;ZeroMemory(&m,sizeof(m));m.dwLength=sizeof(m);GlobalMemoryStatus(&m);
 HDC dc=GetDC(NULL);int bpp=dc?GetDeviceCaps(dc,BITSPIXEL):0;if(dc)ReleaseDC(NULL,dc);
 writeLog(L"SYSTEM Windows CE %lu.%lu build %lu",v.dwMajorVersion,v.dwMinorVersion,v.dwBuildNumber);
 writeLog(L"SYSTEM CPU type=%lu arch=%u level=%u",si.dwProcessorType,si.wProcessorArchitecture,si.wProcessorLevel);
 writeLog(L"SYSTEM RAM total=%lu free=%lu load=%lu%%",m.dwTotalPhys,m.dwAvailPhys,m.dwMemoryLoad);
 writeLog(L"SYSTEM SCREEN %dx%d %dbpp",GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN),bpp);
 writeLog(L"SYSTEM SD=%s",sd);
 const wchar_t* vols[]={L"\\SD",L"\\Hard Disk",L"\\Storage Card",L"\\SDMMC",L"\\NandFlash",L"\\Windows",L"\\MediaBackUp",L"\\USB Disk"};
 for(int i=0;i<8;i++)writeLog(L"VOLUME %s exists=%d",vols[i],dirExists(vols[i]));
 writeLog(L"REGISTRY Drivers Active:");registryTree(HKEY_LOCAL_MACHINE,L"Drivers\\Active",0);
 writeLog(L"REGISTRY Drivers USB:");registryTree(HKEY_LOCAL_MACHINE,L"Drivers\\USB",0);
 writeLog(L"REGISTRY StorageManager:");registryTree(HKEY_LOCAL_MACHINE,L"System\\StorageManager",0);
}
static bool copyOne(const wchar_t* from,const wchar_t* to){
 HANDLE in=CreateFile(from,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
 if(in==INVALID_HANDLE_VALUE){errors++;writeLog(L"BACKUP ERROR open %s code=%lu",from,GetLastError());return false;}
 DWORD sz=GetFileSize(in,NULL);
 if(sz==0xFFFFFFFF || sz>32UL*1024UL*1024UL || copies>=MAX_FILES || bytesCopied+sz>MAX_BYTES){CloseHandle(in);writeLog(L"BACKUP SKIP limit %s size=%lu",from,sz);return false;}
 HANDLE o=CreateFile(to,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
 if(o==INVALID_HANDLE_VALUE){errors++;writeLog(L"BACKUP ERROR create %s code=%lu",to,GetLastError());CloseHandle(in);return false;}
 BYTE buf[16384];DWORD n=0,w=0;bool ok=true;DWORD sum=0;
 while(ReadFile(in,buf,sizeof(buf),&n,NULL)&&n){
  for(DWORD j=0;j<n;j++)sum=(sum*33)^buf[j];
  if(!WriteFile(o,buf,n,&w,NULL)||w!=n){ok=false;break;}
 }
 CloseHandle(o);CloseHandle(in);
 if(ok){copies++;bytesCopied+=sz;writeLog(L"BACKUP OK %s size=%lu checksum33=%08lx",from,sz,sum);}else{errors++;DeleteFile(to);writeLog(L"BACKUP ERROR write %s",to);}
 return ok;
}
static void copyTree(const wchar_t* source,const wchar_t* dest,int depth){
 if(depth>MAX_DEPTH||copies>=MAX_FILES||bytesCopied>=MAX_BYTES)return;
 if(!dirExists(source)){writeLog(L"BACKUP MISSING %s",source);return;}
 if(!ensureDir(dest)){writeLog(L"BACKUP DEST ERROR %s",dest);errors++;return;}
 wchar_t glob[MAX_PATH];_snwprintf(glob,MAX_PATH-1,L"%s\\*",source);glob[MAX_PATH-1]=0;
 WIN32_FIND_DATA fd;HANDLE find=FindFirstFile(glob,&fd);
 if(find==INVALID_HANDLE_VALUE)return;
 do{
  if(wcscmp(fd.cFileName,L".")==0||wcscmp(fd.cFileName,L"..")==0)continue;
  wchar_t from[MAX_PATH],to[MAX_PATH];
  if(wcslen(source)+wcslen(fd.cFileName)+2>=MAX_PATH || wcslen(dest)+wcslen(fd.cFileName)+2>=MAX_PATH){errors++;continue;}
  _snwprintf(from,MAX_PATH-1,L"%s\\%s",source,fd.cFileName);
  _snwprintf(to,MAX_PATH-1,L"%s\\%s",dest,fd.cFileName);
  from[MAX_PATH-1]=0;to[MAX_PATH-1]=0;
  if(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)copyTree(from,to,depth+1);
  else copyOne(from,to);
  if(copies>=MAX_FILES||bytesCopied>=MAX_BYTES)break;
 }while(FindNextFile(find,&fd));FindClose(find);
}
static bool enoughSpace(){
 ULARGE_INTEGER freeBytes,totalBytes,totalFree;
 if(!GetDiskFreeSpaceEx(sd,&freeBytes,&totalBytes,&totalFree)){
  writeLog(L"BACKUP DISK FREE UNKNOWN error=%lu",GetLastError());return false;
 }
 writeLog(L"BACKUP DISK FREE low=%lu high=%lu",freeBytes.LowPart,freeBytes.HighPart);
 return freeBytes.HighPart>0 || freeBytes.LowPart>100UL*1024UL*1024UL;
}
static void backup(){
 if(!sd[0] || !enoughSpace()){setStatus(L"Backup refuse: SD absente ou espace <100Mo");return;}
 busy=true;setStatus(L"Backup APP en cours...");
 wchar_t dst[MAX_PATH];_snwprintf(dst,MAX_PATH-1,L"%s\\BACKUP",outdir);dst[MAX_PATH-1]=0;ensureDir(dst);
 wchar_t app[MAX_PATH];_snwprintf(app,MAX_PATH-1,L"%s\\Application",dst);app[MAX_PATH-1]=0;
 copyTree(L"\\NandFlash\\Application",app,0);
 writeLog(L"BACKUP COMPLETE files=%lu bytes=%lu errors=%lu",copies,bytesCopied,errors);
 busy=false;setStatus(L"Backup termine: consulter REPORT.txt");
}
static void audioProbe(){
 UINT n=waveOutGetNumDevs();writeLog(L"AUDIO waveOut devices=%u",n);
 for(UINT i=0;i<n&&i<8;i++){WAVEOUTCAPS c;ZeroMemory(&c,sizeof(c));if(waveOutGetDevCaps(i,&c,sizeof(c))==MMSYSERR_NOERROR)writeLog(L"AUDIO OUT %u name=%s channels=%u formats=%lu",i,c.szPname,c.wChannels,c.dwFormats);}
 UINT mic=waveInGetNumDevs();writeLog(L"MIC waveIn devices=%u",mic);
 for(UINT i=0;i<mic&&i<8;i++){WAVEINCAPS c;ZeroMemory(&c,sizeof(c));if(waveInGetDevCaps(i,&c,sizeof(c))==MMSYSERR_NOERROR)writeLog(L"MIC IN %u name=%s channels=%u formats=%lu",i,c.szPname,c.wChannels,c.dwFormats);}
 setStatus(L"Audio/Micro: inventaire termine");
}
static void videoProbe(){
 const wchar_t* libs[]={L"libgstomxdecoder.dll",L"omx_core.dll",L"voVidDec.Dll",L"libgstddrawsink.dll"};
 for(int i=0;i<4;i++){
  wchar_t path[MAX_PATH];_snwprintf(path,MAX_PATH-1,L"\\NandFlash\\Application\\USB\\%s",libs[i]);path[MAX_PATH-1]=0;
  DWORD a=GetFileAttributes(path);writeLog(L"VIDEO COMPONENT %s exists=%d",path,a!=0xFFFFFFFF);
 }
 writeLog(L"VIDEO DECODE TEST NOT IMPLEMENTED; no FPS/H264 result available");
 setStatus(L"Video: inventaire seulement, pas de decodage");
}
static void usbSnapshot(){
 writeLog(L"USB SNAPSHOT tick=%lu",GetTickCount());
 registryTree(HKEY_LOCAL_MACHINE,L"Drivers\\Active",0);
 registryTree(HKEY_LOCAL_MACHINE,L"Drivers\\USB",0);
 writeLog(L"USB NOTE: registry inventory only. VID/PID, AOAP and Android Auto handshake NOT tested.");
}
static void dumpKnownFiles(){
 const wchar_t* paths[]={L"\\NandFlash\\Application\\Bin\\Main.exe",L"\\NandFlash\\Application\\Bin\\MainMenu.exe",L"\\NandFlash\\Application\\USB\\USB.exe",L"\\NandFlash\\Application\\Profile\\SP_SysSettings.ini"};
 for(int i=0;i<4;i++){
  WIN32_FIND_DATA f;HANDLE h=FindFirstFile(paths[i],&f);
  if(h!=INVALID_HANDLE_VALUE){writeLog(L"APP FILE %s bytes=%lu",paths[i],f.nFileSizeLow);FindClose(h);}
  else writeLog(L"APP FILE MISSING %s error=%lu",paths[i],GetLastError());
 }
}
static void fullAuto(){
 if(!sdReady){setStatus(L"SD non accessible: tests refuses");return;}
 setStatus(L"Tests automatiques en cours...");
 systemReport();dumpKnownFiles();usbSnapshot();videoProbe();audioProbe();
 writeLog(L"H264 FPS: NOT TESTED");
 writeLog(L"AOAP HANDSHAKE: NOT TESTED");
 writeLog(L"MIC RECORDING: NOT TESTED");
 writeLog(L"RAW OS DUMP: NOT TESTED");
 setStatus(L"Auto termine. Backup: touche en haut a droite");
}
static void launchIgo(){
 wchar_t p[MAX_PATH];_snwprintf(p,MAX_PATH-1,L"%s\\navigation\\navigation_IGO.exe",sd);p[MAX_PATH-1]=0;
 if(GetFileAttributes(p)==0xFFFFFFFF){writeLog(L"IGO NOT FOUND %s",p);setStatus(L"iGO absent (navigation_IGO.exe)");return;}
 STARTUPINFO st;PROCESS_INFORMATION pi;ZeroMemory(&st,sizeof(st));st.cb=sizeof(st);ZeroMemory(&pi,sizeof(pi));
 if(CreateProcess(p,NULL,NULL,NULL,FALSE,0,NULL,NULL,&st,&pi)){
  writeLog(L"IGO STARTED %s",p);CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
  setStatus(L"iGO lance");
 }else{writeLog(L"IGO FAILED %lu",GetLastError());setStatus(L"Erreur lancement iGO");}
}
static LRESULT CALLBACK wnd(HWND h,UINT msg,WPARAM w,LPARAM l){
 switch(msg){
 case WM_PAINT:{PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);HBRUSH b=CreateSolidBrush(RGB(14,25,33));FillRect(dc,&r,b);DeleteObject(b);
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(240,245,250));
  wchar_t text[1000];_snwprintf(text,999,L"NX404E DIAGNOSTIC v1.1\r\n%s\r\n\r\nTOUCH: appuyer partout pour journaliser\r\n\r\nHAUT GAUCHE : AUTO SYSTEME / USB / VIDEO / AUDIO\r\nHAUT DROITE : BACKUP APP (2 appuis)\r\nBAS GAUCHE : iGO original\r\nBAS DROITE : 5 appuis pour QUITTER\r\n\r\nResultats : NX404E_TEST\\REPORT.txt",status);text[999]=0;
  DrawText(dc,text,-1,&r,DT_CENTER|DT_VCENTER|DT_WORDBREAK);EndPaint(h,&ps);return 0;}
 case WM_LBUTTONDOWN:{int x=LOWORD(l),y=HIWORD(l);RECT r;GetClientRect(h,&r);
  writeLog(L"TOUCH DOWN x=%d y=%d tick=%lu",x,y,GetTickCount());
  if(busy)return 0;
  if(x>r.right*3/4&&y>r.bottom*3/4){if(++exitTaps>=5)PostMessage(h,WM_CLOSE,0,0);return 0;}
  exitTaps=0;
  if(y<r.bottom/2){if(x<r.right/2){fullAuto();}else {DWORD now=GetTickCount();if(backupConfirmTick && now-backupConfirmTick<5000){backupConfirmTick=0;backup();}else{backupConfirmTick=now;setStatus(L"BACKUP: toucher encore haut droite sous 5 sec");}}}
  else if(x<r.right/2){launchIgo();}
  return 0;}
 case WM_LBUTTONUP:writeLog(L"TOUCH UP x=%d y=%d",LOWORD(l),HIWORD(l));return 0;
 case WM_DEVICECHANGE:writeLog(L"USB DEVICECHANGE code=%lu tick=%lu",(DWORD)w,GetTickCount());usbSnapshot();return 0;
 case WM_TIMER: if(GetTickCount()-lastUsbPoll>=10000){lastUsbPoll=GetTickCount();usbSnapshot();}return 0;
 case WM_CLOSE:if(!busy)DestroyWindow(h);return 0;
 case WM_DESTROY:writeLog(L"EXIT CLEAN");if(logf){fclose(logf);logf=0;}PostQuitMessage(0);return 0;
 }
 return DefWindowProc(h,msg,w,l);
}
int WINAPI WinMain(HINSTANCE hi,HINSTANCE,LPWSTR,int){
 bool hasSD=initSD();sdReady=hasSD;if(hasSD){writeLog(L"==== NX404E DIAG V1.1 SESSION ====");systemReport();}
 WNDCLASS c;ZeroMemory(&c,sizeof(c));c.hInstance=hi;c.lpfnWndProc=wnd;c.lpszClassName=L"NX404E_DIAG_V02";RegisterClass(&c);
 window=CreateWindow(L"NX404E_DIAG_V02",L"NX404E DIAG",WS_POPUP|WS_VISIBLE,0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN),NULL,NULL,hi,NULL);
 if(!window)return 2;
 if(!hasSD)setStatus(L"ERREUR: aucune carte SD accessible en ecriture");
 ShowWindow(window,SW_SHOW);UpdateWindow(window);SetTimer(window,1,10000,NULL);
 MSG m;while(GetMessage(&m,NULL,0,0)){TranslateMessage(&m);DispatchMessage(&m);}return 0;
}
