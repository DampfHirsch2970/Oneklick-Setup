#define UNICODE
#define _UNICODE
#include <windows.h>
#include <tlhelp32.h>
#include <shellapi.h>
#include <shlobj.h>
#include <wchar.h>
#define LIMIT 64
#define PAGE 5
#define TITLE L"Stream Overlay Autostart"
#define KEY L"Software\\Oneklick\\StreamOverlay"
#define N 1024
#include <commdlg.h>
#include <shlwapi.h>
#include <stdlib.h>
#include <string.h>
typedef struct {WCHAR name[81],file[N];DWORD admin;} Entry;
typedef struct {DWORD version,count;WCHAR twitch[26];Entry rows[LIMIT];} Profile;
static Profile cfg;
static WCHAR defaults[2][N],channelURL[160];
static HWND win,tw,controls[PAGE][7],previous,next,add;
static HFONT heading,body;
static HBRUSH bg;
static BOOL editing,updating;
static int i,errors,first;
static const WCHAR *status[LIMIT+1];
static int total(void){return cfg.count+(cfg.twitch[0]!=0);}
static void info(LPCWSTR msg){MessageBoxW(win,msg,TITLE,MB_OK|MB_ICONINFORMATION);}
static BOOL valid(const WCHAR *s){
 if(wcslen(s)>25)return FALSE;
 for(;*s;s++)if(!((*s>=L'a'&&*s<=L'z')||(*s>=L'A'&&*s<=L'Z')||(*s>=L'0'&&*s<=L'9')||*s==L'_'))return FALSE;
 return TRUE;
}
static BOOL exists(LPCWSTR s){
 if(!s[0]||PathIsRelativeW(s)||_wcsicmp(PathFindExtensionW(s),L".exe"))return FALSE;
 DWORD a=GetFileAttributesW(s);
 return a!=INVALID_FILE_ATTRIBUTES && !(a&FILE_ATTRIBUTE_DIRECTORY);
}
static void suggest(Entry *a){
 if(!a->name[0]&&a->file[0]){
  WCHAR t[N];wcscpy(t,PathFindFileNameW(a->file));PathRemoveExtensionW(t);
  lstrcpynW(a->name,t,81);
 }
}
static void autoName(Entry *a){
 if(a->name[0]||!a->file[0])return;
 LPCWSTR f=PathFindFileNameW(a->file);
 if(!_wcsicmp(f,L"obs64.exe")||!_wcsicmp(f,L"obs32.exe"))wcscpy(a->name,L"OBS Studio");
 else if(!_wcsicmp(f,L"veadotube-mini.exe"))wcscpy(a->name,L"veadotube mini");
 else if(!_wcsnicmp(f,L"YouTube-Music-",14))wcscpy(a->name,L"YouTube Music");
 else suggest(a);
}
static BOOL loadConfig(void){
 WCHAR root[MAX_PATH]={0};
 SHGetFolderPathW(NULL,CSIDL_PROGRAM_FILES,NULL,0,root);
 swprintf(defaults[0],N,L"%ls\\obs-studio\\bin\\64bit\\obs64.exe",root);
 swprintf(defaults[1],N,L"%ls\\Songify\\Songify.exe",root);
 DWORD n=sizeof cfg;
 LONG rc=RegGetValueW(HKEY_CURRENT_USER,KEY,L"ProgramListV2",RRF_RT_REG_BINARY,NULL,&cfg,&n);
 if(rc==ERROR_SUCCESS && n==sizeof cfg && cfg.version==2 && cfg.count<=LIMIT){
  cfg.twitch[25]=0;
  BOOL ok=valid(cfg.twitch);
  for(unsigned j=0;j<cfg.count;j++){
   Entry *a=&cfg.rows[j];a->name[80]=0;a->file[N-1]=0;
   if(!exists(a->file)||!a->name[0])ok=FALSE;
  }
  return ok&&total()>0;
 }
 memset(&cfg,0,sizeof cfg);cfg.version=2;
 // Import old local choices once, always show them before starting.
 LPCWSTR old[]={L"OBS Studio",L"Songify",L"veadotube mini",L"YouTube Music"};
 DWORD flags=0;n=sizeof flags;
 RegGetValueW(HKEY_CURRENT_USER,KEY,L"Admin",RRF_RT_REG_DWORD,NULL,&flags,&n);
 for(int j=0;j<4;j++){
  Entry *a=&cfg.rows[cfg.count];n=sizeof a->file;
  if(!RegGetValueW(HKEY_CURRENT_USER,KEY,old[j],RRF_RT_REG_SZ,NULL,a->file,&n)&&a->file[0]){
   wcscpy(a->name,old[j]);a->admin=j<2&&((flags>>j)&1);cfg.count++;
  }else memset(a,0,sizeof *a);
 }
 n=sizeof cfg.twitch;
 if(RegGetValueW(HKEY_CURRENT_USER,KEY,L"Twitch Stream-Manager",RRF_RT_REG_SZ,NULL,cfg.twitch,&n))cfg.twitch[0]=0;
 if(!cfg.count&&!cfg.twitch[0]){
  cfg.count=1;wcscpy(cfg.rows[0].name,L"OBS Studio");
  if(exists(defaults[0]))wcscpy(cfg.rows[0].file,defaults[0]);
 }
 return FALSE;
}
static HWND control(LPCWSTR kind,LPCWSTR txt,DWORD flags,int x,int y,int width,int id){
 HWND c=CreateWindowExW(0,kind,txt,WS_VISIBLE|WS_CHILD|WS_TABSTOP|flags,x,y,width,30,win,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
 SendMessageW(c,WM_SETFONT,(WPARAM)body,TRUE);return c;
}
static void readPage(void){
 for(int j=0;j<PAGE&&first+j<(int)cfg.count;j++){
  Entry *a=&cfg.rows[first+j];
  GetWindowTextW(controls[j][0],a->name,81);
  GetWindowTextW(controls[j][1],a->file,N);
  a->admin=SendMessageW(controls[j][3],BM_GETCHECK,0,0)==BST_CHECKED;
 }
}
static void display(void){
 updating=TRUE;
 for(int j=0;j<PAGE;j++){
  int ix=first+j;HWND *c=controls[j];
  for(int m=0;m<7;m++)ShowWindow(c[m],ix<(int)cfg.count?SW_SHOW:SW_HIDE);
  if(ix>=(int)cfg.count)continue;
  Entry *a=&cfg.rows[ix];
  SetWindowTextW(c[0],a->name);SetWindowTextW(c[1],a->file);
  SendMessageW(c[3],BM_SETCHECK,a->admin?BST_CHECKED:BST_UNCHECKED,0);
  EnableWindow(c[4],ix>0);EnableWindow(c[5],ix+1<(int)cfg.count);
 }
 EnableWindow(previous,first>0);EnableWindow(next,first+PAGE<(int)cfg.count);
 EnableWindow(add,cfg.count<LIMIT);
 updating=FALSE;InvalidateRect(win,NULL,FALSE);
}
static void editor(void){
 editing=TRUE;
 for(int j=0;j<PAGE;j++){
  int y=110+44*j,id=100+j*10;HWND *c=controls[j];
  c[0]=control(L"EDIT",L"",WS_BORDER|ES_AUTOHSCROLL,50,y,180,id);
  c[1]=control(L"EDIT",L"",WS_BORDER|ES_AUTOHSCROLL,240,y,314,id+1);
  SendMessageW(c[0],EM_SETLIMITTEXT,80,0);SendMessageW(c[1],EM_SETLIMITTEXT,N-1,0);
  c[2]=control(L"BUTTON",L"Wählen",0,560,y,75,id+2);
  c[3]=control(L"BUTTON",L"Admin",BS_AUTOCHECKBOX,648,y,75,id+3);
  c[4]=control(L"BUTTON",L"↑",0,726,y,35,id+4);
  c[5]=control(L"BUTTON",L"↓",0,764,y,35,id+5);
  c[6]=control(L"BUTTON",L"Entfernen",0,806,y,99,id+6);
 }
 add=control(L"BUTTON",L"+ Programm hinzufügen",0,50,335,219,300);
 previous=control(L"BUTTON",L"Zurück",0,726,335,85,301);
 next=control(L"BUTTON",L"Weiter",0,820,335,85,302);
 tw=control(L"EDIT",cfg.twitch,WS_BORDER|ES_AUTOHSCROLL,240,390,314,303);
 SendMessageW(tw,EM_SETLIMITTEXT,25,0);
 control(L"BUTTON",L"Nur speichern",0,524,454,154,304);
 control(L"BUTTON",L"Speichern und starten",BS_DEFPUSHBUTTON,690,454,215,305);
 display();
}
static void choose(int j){
 WCHAR file[N]={0};
 OPENFILENAMEW of={.lStructSize=sizeof of,.hwndOwner=win,.lpstrFilter=L"Programme (*.exe)\0*.exe\0\0",.lpstrFile=file,.nMaxFile=N,.lpstrTitle=L"Programm auswählen",.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST};
 if(GetOpenFileNameW(&of)){
  readPage();
  Entry *a=&cfg.rows[first+j],old=*a;
  old.name[0]=0;autoName(&old);
  BOOL rename=!a->name[0]||!wcscmp(a->name,old.name)||(!a->file[0]&&!wcscmp(a->name,L"OBS Studio"));
  SetWindowTextW(controls[j][1],file);readPage();
  if(rename){a->name[0]=0;autoName(a);SetWindowTextW(controls[j][0],a->name);}
 }
}
static void start(void){
 editing=FALSE;
 SetWindowPos(win,HWND_TOPMOST,(GetSystemMetrics(0)-610)/2,(GetSystemMetrics(1)-404)/2,610,404,SWP_SHOWWINDOW);
 InvalidateRect(win,NULL,TRUE);SetTimer(win,1,400,NULL);
}
static void save(BOOL run){
 readPage(); GetWindowTextW(tw,cfg.twitch,26);
 if(!valid(cfg.twitch)){info(L"Bitte nur den Twitch-Namen ohne Link oder @ eingeben.");return;}
 for(unsigned j=0;j<cfg.count;j++){
  Entry *a=&cfg.rows[j];PathUnquoteSpacesW(a->file);StrTrimW(a->name,L" \t");
  if(!a->file[0]&&(!a->name[0]||!wcscmp(a->name,L"OBS Studio")))continue;
  if(!exists(a->file)){
   first=j/PAGE*PAGE;display();SetFocus(controls[j%PAGE][1]);info(L"Bitte für die markierte Zeile eine vorhandene EXE wählen oder die Zeile entfernen.");return;
  }
  autoName(a);
 }
 unsigned used=0;
 for(unsigned j=0;j<cfg.count;j++)if(cfg.rows[j].file[0])cfg.rows[used++]=cfg.rows[j];
 cfg.count=used;memset(cfg.rows+used,0,(LIMIT-used)*sizeof(Entry));first=0;display();
 if(!total()&&run){info(L"Bitte ein Programm oder einen Twitch-Namen hinzufügen.");return;}
 HKEY k;
 if(RegCreateKeyExW(HKEY_CURRENT_USER,KEY,0,NULL,0,KEY_WRITE,NULL,&k,NULL)!=ERROR_SUCCESS){info(L"Speichern fehlgeschlagen.");return;}
 LONG rc=RegSetValueExW(k,L"ProgramListV2",0,REG_BINARY,(BYTE*)&cfg,sizeof cfg);RegCloseKey(k);
 if(rc!=ERROR_SUCCESS){info(L"Speichern fehlgeschlagen.");return;}
 if(!run){DestroyWindow(win);return;}
 editing=FALSE;HWND c;while((c=GetWindow(win,GW_CHILD)))DestroyWindow(c);
 start();
}
static void command(int id,int event){
 if(updating)return;
 if(id>=100&&id<150){
  int row=(id-100)/10,k=id%10,ix=first+row;
  if(ix>=(int)cfg.count)return;
  if(k==1&&event==EN_CHANGE){SendMessageW(controls[row][3],BM_SETCHECK,BST_UNCHECKED,0);return;}
  if(event!=BN_CLICKED||k<2||k==3)return;
  if(k==2){choose(row);return;}
  readPage();
  if(k==6){
   memmove(&cfg.rows[ix],&cfg.rows[ix+1],(cfg.count-ix-1)*sizeof(Entry));
   cfg.count--;memset(&cfg.rows[cfg.count],0,sizeof(Entry));
   if(first&&first>=(int)cfg.count)first-=PAGE;
  }else if(k==4||k==5){
   int dest=ix+(k==4?-1:1);if(dest<0||dest>=(int)cfg.count)return;
   Entry temp=cfg.rows[dest];cfg.rows[dest]=cfg.rows[ix];cfg.rows[ix]=temp;first=dest/PAGE*PAGE;
  }
  display();return;
 }
 if(event!=BN_CLICKED)return;
 if(id==304||id==305){save(id==305);return;}
 readPage();
 if(id==300&&cfg.count<LIMIT){first=cfg.count/PAGE*PAGE;memset(&cfg.rows[cfg.count],0,sizeof(Entry));cfg.count++;}
 if(id==301&&first>0)first-=PAGE;
 if(id==302&&first+PAGE<(int)cfg.count)first+=PAGE;
 display();
 if(id==300)SetFocus(controls[(cfg.count-1)%PAGE][0]);
}
static BOOL running(const WCHAR *name){
 HANDLE h=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
 if(h==INVALID_HANDLE_VALUE)return FALSE;
 PROCESSENTRY32W p={.dwSize=sizeof p}; BOOL yes=FALSE;
 if(Process32FirstW(h,&p))do{if(!_wcsicmp(name,p.szExeFile)){yes=TRUE;break;}}while(Process32NextW(h,&p));
 CloseHandle(h);return yes;
}
static BOOL launch(const WCHAR *verb,const WCHAR *file,const WCHAR *args,const WCHAR *dir){
 SHELLEXECUTEINFOW se={.cbSize=sizeof se,.hwnd=win,.fMask=SEE_MASK_FLAG_NO_UI|SEE_MASK_NOASYNC,.lpVerb=verb,.lpFile=file,.lpParameters=args,.lpDirectory=dir,.nShow=SW_SHOWNORMAL};
 return ShellExecuteExW(&se);
}
static HANDLE task;
static BOOL runAdminTask(int appId){
 WCHAR app[MAX_PATH+32]; if(!GetSystemDirectoryW(app,MAX_PATH))return FALSE;
 wcscat(app,L"\\schtasks.exe");
 WCHAR cmd[160]=L"schtasks.exe /Run /TN \"\\Oneklick_OBS\"";
 if(appId==1)wcscpy(cmd,L"schtasks.exe /Run /TN \"\\Oneklick_Songify\"");
 STARTUPINFOW si={.cb=sizeof si};PROCESS_INFORMATION pi={0};
 if(!CreateProcessW(app,cmd,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&si,&pi))return FALSE;
 task=pi.hProcess; CloseHandle(pi.hThread);return TRUE;
}
static void fail(const WCHAR *msg){status[i]=msg;errors++;}
static void tick(void){
 KillTimer(win,1);
 if(i>=total()){DestroyWindow(win);return;}
 int wait=3000;
 Entry *a=i<(int)cfg.count?&cfg.rows[i]:NULL;
 int taskIndex=a&&a->admin?(!_wcsicmp(a->file,defaults[0])?0:!_wcsicmp(a->file,defaults[1])?1:-1):-1;
 if(!a){
  swprintf(channelURL,160,L"https://dashboard.twitch.tv/u/%ls/stream-manager",cfg.twitch);
  const WCHAR *url=channelURL;
  WCHAR cd[MAX_PATH],chrome[512];BOOL opened=FALSE;
  int roots[]={CSIDL_PROGRAM_FILES,CSIDL_PROGRAM_FILESX86,CSIDL_LOCAL_APPDATA};
  for(int j=0;j<3&&!opened;j++)if(SUCCEEDED(SHGetFolderPathW(NULL,roots[j],NULL,0,cd))){
   swprintf(chrome,512,L"%ls\\Google\\Chrome\\Application\\chrome.exe",cd);
   if(GetFileAttributesW(chrome)!=INVALID_FILE_ATTRIBUTES)opened=launch(L"open",chrome,url,NULL);
  }
  if(opened||launch(L"open",url,NULL,NULL))status[i]=L"Browser angefordert";else fail(L"Browser nicht gestartet");
 }else if(taskIndex>=0 && !task && !running(PathFindFileNameW(a->file)) && runAdminTask(taskIndex)){
  status[i]=L"Prüfe Aufgabe ...";InvalidateRect(win,NULL,FALSE);SetTimer(win,1,200,NULL);return;
 }else{
  BOOL queued=FALSE;
  if(task){
   DWORD rc=1;if(WaitForSingleObject(task,0)==WAIT_TIMEOUT){SetTimer(win,1,200,NULL);return;}
   GetExitCodeProcess(task,&rc);CloseHandle(task);task=NULL;queued=rc==0;
  }
  if(queued)status[i]=L"Auftrag angenommen";
  else if(running(PathFindFileNameW(a->file))||(!_wcsnicmp(PathFindFileNameW(a->file),L"YouTube-Music-",14)&&running(L"YouTube Music.exe"))){status[i]=L"Läuft bereits";wait=150;}
  else{
   WCHAR dir[N];wcscpy(dir,a->file);PathRemoveFileSpecW(dir);
   if(!exists(a->file))fail(L"Datei fehlt");
   else if(launch(a->admin?L"runas":L"open",a->file,NULL,dir))status[i]=L"Start angefordert";
   else fail(GetLastError()==ERROR_CANCELLED?L"Abgebrochen":L"Start fehlgeschlagen");
  }
 }
 i++;InvalidateRect(win,NULL,FALSE);
 if(i<total()||!errors)SetTimer(win,1,wait,NULL);
}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_COMMAND&&editing){command(LOWORD(w),HIWORD(w));return 0;}
 if(m==WM_CTLCOLORSTATIC){SetTextColor((HDC)w,RGB(242,246,255));SetBkColor((HDC)w,RGB(16,25,48));return (LRESULT)bg;}
 if(m==WM_TIMER){tick();return 0;}
 if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
 if(m==WM_PAINT){
  PAINTSTRUCT p;HDC dc=BeginPaint(h,&p);FillRect(dc,&p.rcPaint,bg);SetBkMode(dc,TRANSPARENT);
  HGDIOBJ old=SelectObject(dc,heading);SetTextColor(dc,RGB(81,229,255));
  TextOutW(dc,24,13,TITLE,wcslen(TITLE));
  SelectObject(dc,body);
  if(editing){
   SetTextColor(dc,RGB(222,235,249));
   #define LABEL(x,y,t) TextOutW(dc,x,y,t,wcslen(t))
   LABEL(24,46,L"Eine Zeile pro App. Ohne eigenen Namen wird der Dateiname verwendet.");
   SetTextColor(dc,RGB(127,208,228));LABEL(50,82,L"Anzeigename");LABEL(240,82,L"Programmdatei (.exe)");LABEL(648,82,L"Optionen");
   SetTextColor(dc,RGB(226,233,249));
   WCHAR count[70];
   for(int j=0;j<PAGE&&first+j<(int)cfg.count;j++){swprintf(count,70,L"%02d",first+j+1);LABEL(18,114+j*44,count);}
   swprintf(count,70,L"Seite %d von %d",first/PAGE+1,cfg.count?(cfg.count+PAGE-1)/PAGE:1);LABEL(568,340,count);
   LABEL(50,395,L"Twitch (optional)");LABEL(565,395,L"Kanalname ohne @");
   LABEL(24,459,L"Ändern über Einstellungen.bat oder Umschalt beim Öffnen.");
   SelectObject(dc,old);EndPaint(h,&p);return 0;
  }
  int top=i>6?i-6:0;
  for(int j=top;j<total()&&j<top+7;j++){
   int y=59+(j-top)*34;
   LPCWSTR name=j<(int)cfg.count?cfg.rows[j].name:L"Twitch Stream-Manager";
   RECT r={24,y,331,y+32};
   SetTextColor(dc,RGB(230,241,255));DrawTextW(dc,name,-1,&r,DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
   SetTextColor(dc,j<i?RGB(111,224,234):RGB(170,185,211));
   LPCWSTR state=status[j]?status[j]:L"Wartet";LABEL(340,y,state);
  }
  LPCWSTR foot=i<total()?L"Fenster schließen stoppt weitere Starts.":errors?L"Fehler beim Start. Zum Bearbeiten Einstellungen.bat öffnen.":L"Fertig. Das Fenster schließt sich gleich.";
  SetTextColor(dc,RGB(255,191,117));TextOutW(dc,24,316,foot,wcslen(foot));
  SelectObject(dc,old);EndPaint(h,&p);return 0;
 }
 return DefWindowProcW(h,m,w,l);
}
int WINAPI WinMain(HINSTANCE inst,HINSTANCE prev,LPSTR args,int show){
 HANDLE mutex=CreateMutexW(NULL,FALSE,L"Local\\Oneklick");
 if(!mutex||GetLastError()==ERROR_ALREADY_EXISTS)return 0;
 if(IsUserAnAdmin()){MessageBoxW(NULL,L"Bitte normal per Doppelklick starten. Adminrechte pro App auswählen.",L"Oneklick",MB_OK);return 0;}
 bg=CreateSolidBrush(RGB(16,25,48));
 heading=CreateFontW(-28,0,0,0,700,0,0,0,1,0,0,5,0,L"Segoe UI");
 body=CreateFontW(-16,0,0,0,400,0,0,0,1,0,0,5,0,L"Segoe UI");
 WNDCLASSW cls={.lpfnWndProc=proc,.hInstance=inst,.lpszClassName=L"OneklickWindow",.hCursor=LoadCursor(NULL,IDC_ARROW),.hbrBackground=bg};
 RegisterClassW(&cls);
 win=CreateWindowExW(WS_EX_TOPMOST,cls.lpszClassName,TITLE,WS_CAPTION|WS_SYSMENU|WS_CLIPCHILDREN,(GetSystemMetrics(0)-944)/2,(GetSystemMetrics(1)-556)/2,944,556,NULL,NULL,inst,NULL);
 if(!win)return 1;
 if(!loadConfig()||(GetAsyncKeyState(VK_SHIFT)&0x8000)||!_stricmp(args,"/setup"))editor();else start();
 ShowWindow(win,SW_SHOW);UpdateWindow(win);
 MSG msg;while(GetMessageW(&msg,NULL,0,0)>0){if(editing&&IsDialogMessageW(win,&msg))continue;TranslateMessage(&msg);DispatchMessageW(&msg);}return 0;
}
