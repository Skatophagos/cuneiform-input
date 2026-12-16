/* Test host: window with a normal edit and a password edit. Commands by argv: "dump <class title>" prints texts. */
#include <windows.h>
#include <imm.h>
#include <stdio.h>
static HWND e1,e2;
/* stands in for an input method's window and answers the two questions ToneKey asks */
static LRESULT CALLBACK F(HWND w,UINT m,WPARAM a,LPARAM b){static int o,c;
  if(m==WM_IME_CONTROL){if(a==5)return o;if(a==1)return c;if(a==6){o=(int)b;return 0;}if(a==2){c=(int)b;return 0;}}
  return DefWindowProcW(w,m,a,b);}
static LRESULT CALLBACK P(HWND w,UINT m,WPARAM a,LPARAM b){
  if(m==WM_SETFOCUS){SetFocus(e1);return 0;}
  if(m==WM_APP+1){SetFocus(a?e2:e1);return 0;}
  if(m==WM_APP+2){HIMC c=ImmGetContext(e1); ImmSetOpenStatus(c,a!=0); ImmSetConversionStatus(c,a?IME_CMODE_NATIVE|0x400:0,0); ImmReleaseContext(e1,c); return 0;}
  if(m==WM_APP+3){SetWindowTextW(e1,L"");SetWindowTextW(e2,L"");return 0;}
  if(m==WM_DESTROY)PostQuitMessage(0);
  return DefWindowProcW(w,m,a,b);}
static BOOL CALLBACK D(HWND c,LPARAM l){wchar_t t[20000],k[64];char u[60000];(void)l;GetClassNameW(c,k,64);
  if(!wcsicmp(k,L"edit")){SendMessageW(c,WM_GETTEXT,20000,(LPARAM)t);WideCharToMultiByte(CP_UTF8,0,t,-1,u,60000,0,0);fputs(u,stdout);fputc('\n',stdout);}return TRUE;}
int wmain(int n,wchar_t**v){
  if(n>=3&&!wcscmp(v[1],L"dump")){HWND w=FindWindowW(NULL,v[2]);EnumChildWindows(w,D,0);return 0;}
  if(n>=5&&!wcscmp(v[1],L"msg")){HWND w=FindWindowW(NULL,v[2]);SendMessageW(w,WM_APP+_wtoi(v[3]),_wtoi(v[4]),0);return 0;}
  if(n>=3&&!wcscmp(v[1],L"ime")){HWND w=FindWindowW(NULL,v[2]);HWND e=FindWindowExW(w,0,L"EDIT",0);HWND i=0;while((i=FindWindowExW(0,i,L"FAKEIME",0)))if(GetWindowThreadProcessId(i,0)==GetWindowThreadProcessId(e,0))break;printf("imewnd %p open %d mode %d\n",(void*)i,(int)SendMessageW(i,WM_IME_CONTROL,5,0),(int)SendMessageW(i,WM_IME_CONTROL,1,0));return 0;}
  if(n>=5&&!wcscmp(v[1],L"setime")){HWND w=FindWindowW(NULL,v[2]);HWND i=0;while((i=FindWindowExW(0,i,L"FAKEIME",0)))if(GetWindowThreadProcessId(i,0)==GetWindowThreadProcessId(w,0))break;
    printf("set %d %d\n",(int)SendMessageW(i,WM_IME_CONTROL,6,_wtoi(v[3])),(int)SendMessageW(i,WM_IME_CONTROL,2,_wtoi(v[4])));return 0;}
  WNDCLASSW c={0};MSG m;c.lpfnWndProc=P;c.lpszClassName=L"TE";c.hbrBackground=GetStockObject(WHITE_BRUSH);RegisterClassW(&c);
  c.lpfnWndProc=F;c.lpszClassName=L"FAKEIME";RegisterClassW(&c);CreateWindowW(L"FAKEIME",0,WS_POPUP,0,0,1,1,0,0,0,0);
  HWND w=CreateWindowW(L"TE",v[1],WS_OVERLAPPEDWINDOW|WS_VISIBLE,600,100,620,500,0,0,0,0);
  e1=CreateWindowW(L"EDIT",L"",WS_CHILD|WS_VISIBLE|ES_MULTILINE|WS_BORDER,0,0,600,400,w,0,0,0);
  e2=CreateWindowW(L"EDIT",L"",WS_CHILD|WS_VISIBLE|ES_PASSWORD|WS_BORDER,0,410,600,30,w,0,0,0);SetFocus(e1);
  while(GetMessageW(&m,0,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}return 0;}
