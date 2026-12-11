#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>

static FILE* g_log = 0;
static wchar_t g_logPath[MAX_PATH] = L"";
static int g_exitTaps = 0;

static void Log(const wchar_t* fmt, ...) {
    wchar_t buf[512];
    va_list ap; va_start(ap, fmt);
    _vsnwprintf(buf, 511, fmt, ap); buf[511]=0; va_end(ap);
    if (g_log) { fwprintf(g_log, L"%s\r\n", buf); fflush(g_log); }
}

static void OpenLog() {
    const wchar_t* paths[] = {L"\\SD\\NX404E_DIAG.txt", L"\\Hard Disk\\NX404E_DIAG.txt", L"\\Storage Card\\NX404E_DIAG.txt"};
    for (int i=0;i<3;i++) {
        g_log = _wfopen(paths[i], L"a+");
        if (g_log) { wcscpy(g_logPath, paths[i]); return; }
    }
}

static void SystemReport() {
    OSVERSIONINFO vi; ZeroMemory(&vi,sizeof(vi)); vi.dwOSVersionInfoSize=sizeof(vi); GetVersionEx(&vi);
    SYSTEM_INFO si; ZeroMemory(&si,sizeof(si)); GetSystemInfo(&si);
    MEMORYSTATUS ms; ZeroMemory(&ms,sizeof(ms)); ms.dwLength=sizeof(ms); GlobalMemoryStatus(&ms);
    Log(L"NX404E DIAG v0.1");
    Log(L"Windows CE %lu.%lu build %lu",vi.dwMajorVersion,vi.dwMinorVersion,vi.dwBuildNumber);
    Log(L"CPU type=%lu arch=%u level=%u rev=%u",si.dwProcessorType,si.wProcessorArchitecture,si.wProcessorLevel,si.wProcessorRevision);
    Log(L"RAM total=%lu free=%lu load=%lu%%",ms.dwTotalPhys,ms.dwAvailPhys,ms.dwMemoryLoad);
    Log(L"Screen %dx%d",GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN));
    Log(L"Log path=%s",g_logPath);
}

static LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch(m) {
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc=BeginPaint(h,&ps); RECT r; GetClientRect(h,&r);
        HBRUSH b=CreateSolidBrush(RGB(10,20,28)); FillRect(dc,&r,b); DeleteObject(b);
        SetBkMode(dc,TRANSPARENT); SetTextColor(dc,RGB(240,245,250));
        const wchar_t* text=L"NX404E DIAGNOSTIC v0.1\r\n\r\nEXECUTION SD: OK\r\n\r\nTouchez l'ecran: les coordonnees sont ecrites dans NX404E_DIAG.txt.\r\n\r\nPour quitter: 5 appuis dans le coin inferieur droit.";
        DrawText(dc,text,-1,&r,DT_CENTER|DT_VCENTER|DT_WORDBREAK);
        EndPaint(h,&ps); return 0; }
    case WM_LBUTTONDOWN: {
        int x=LOWORD(l), y=HIWORD(l); RECT r; GetClientRect(h,&r);
        Log(L"TOUCH DOWN x=%d y=%d tick=%lu",x,y,GetTickCount());
        if (x>r.right-120 && y>r.bottom-120) ++g_exitTaps; else g_exitTaps=0;
        if (g_exitTaps>=5) PostMessage(h,WM_CLOSE,0,0);
        return 0; }
    case WM_LBUTTONUP: Log(L"TOUCH UP x=%d y=%d tick=%lu",LOWORD(l),HIWORD(l),GetTickCount()); return 0;
    case WM_DEVICECHANGE: Log(L"DEVICECHANGE code=%lu tick=%lu",(DWORD)w,GetTickCount()); return 0;
    case WM_CLOSE: DestroyWindow(h); return 0;
    case WM_DESTROY: Log(L"EXIT CLEAN"); if(g_log){fclose(g_log);g_log=0;} PostQuitMessage(0); return 0;
    }
    return DefWindowProc(h,m,w,l);
}

int WINAPI WinMain(HINSTANCE hi,HINSTANCE,LPWSTR,int) {
    OpenLog(); SystemReport();
    WNDCLASS wc; ZeroMemory(&wc,sizeof(wc)); wc.lpfnWndProc=Proc; wc.hInstance=hi; wc.lpszClassName=L"NX404E_DIAG"; wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    RegisterClass(&wc);
    HWND h=CreateWindow(L"NX404E_DIAG",L"NX404E Diagnostic",WS_VISIBLE|WS_POPUP,0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN),NULL,NULL,hi,NULL);
    if(!h){Log(L"CreateWindow failed %lu",GetLastError()); return 2;}
    ShowWindow(h,SW_SHOW); UpdateWindow(h);
    MSG msg; while(GetMessage(&msg,NULL,0,0)){TranslateMessage(&msg);DispatchMessage(&msg);} return 0;
}
