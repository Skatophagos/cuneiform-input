/* test helper: ctl.exe mode <0|1|2>   ctl.exe var <0..4>   - tells the running Ṭupšarru which way of typing / script to use */
#include <windows.h>
#include <stdlib.h>
#include <string.h>
int main(int n,char**v){HWND w=FindWindowA("TupsarruMain",0);if(!w||n<3)return 1;SendMessageA(w,WM_APP+10,!strcmp(v[1],"var"),atoi(v[2]));return 0;}
