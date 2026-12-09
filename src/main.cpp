#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commctrl.h>
#include <string>
#include <sstream>
#include <iomanip>
#include <vector>
#include "modules/RamScanner.h"
#include "modules/StartupScanner.h"
#include "modules/DriverScanner.h"
#include "modules/TempScanner.h"
#include "modules/Repair.h"
#include "modules/AdviceEngine.h"
#include "modules/HistoryStore.h"

namespace {
constexpr int ID_SCAN=1001, ID_EMPTY_BIN=1002, ID_CLEAN_TEMP=1003;
constexpr int ID_DISABLE_STARTUP=1004, ID_RESTORE_STARTUP=1005, ID_SHOW_HISTORY=1006, ID_TABS=1100;
HWND g_tabs=nullptr, g_scanButton=nullptr, g_status=nullptr;
HWND g_diagnosticPage=nullptr, g_actionsPage=nullptr, g_assistantPage=nullptr;
HWND g_report=nullptr, g_actionResult=nullptr, g_advice=nullptr, g_history=nullptr, g_startupName=nullptr;
HFONT g_font=nullptr;

std::wstring FormatGB(unsigned long long bytes) {
 std::wostringstream s; s<<std::fixed<<std::setprecision(2)<<static_cast<double>(bytes)/(1024.0*1024.0*1024.0)<<L" Go"; return s.str();
}
std::wstring GetDiskInformation() {
 wchar_t path[MAX_PATH]={}; UINT n=GetWindowsDirectoryW(path,MAX_PATH);
 if(!n||n>=MAX_PATH) return L"Impossible de trouver le disque Windows.";
 std::wstring root(path,3); ULARGE_INTEGER avail={},total={},free={};
 if(!GetDiskFreeSpaceExW(root.c_str(),&avail,&total,&free)) return L"Impossible de lire les informations du disque.";
 auto used=total.QuadPart-free.QuadPart; double p=total.QuadPart?static_cast<double>(used)/total.QuadPart*100.0:0.0;
 std::wostringstream o; o<<L"Disque Windows : "<<root<<L"\r\nEspace total : "<<FormatGB(total.QuadPart)<<L"\r\nEspace utilise : "<<FormatGB(used)<<L"\r\nEspace libre : "<<FormatGB(free.QuadPart)<<L"\r\nOccupation : "<<std::fixed<<std::setprecision(1)<<p<<L" %\r\n";
 if(p>=95)o<<L"\r\nAttention : ton disque est presque plein."; else if(p>=85)o<<L"\r\nTon disque commence a manquer de place."; else o<<L"\r\nTon espace disque semble correct."; return o.str();
}
void Font(HWND h){if(h&&g_font)SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(g_font),TRUE);}
HWND Label(HWND p,const wchar_t*t,int x,int y,int w,int h){HWND c=CreateWindowW(L"STATIC",t,WS_CHILD|WS_VISIBLE,x,y,w,h,p,nullptr,nullptr,nullptr);Font(c);return c;}
HWND Edit(HWND p,int x,int y,int w,int h){HWND c=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",WS_CHILD|WS_VISIBLE|WS_VSCROLL|ES_LEFT|ES_MULTILINE|ES_AUTOVSCROLL|ES_READONLY|ES_WANTRETURN,x,y,w,h,p,nullptr,nullptr,nullptr);Font(c);return c;}
HWND Button(HWND p,const wchar_t*t,int id,int x,int y,int w,int h){HWND c=CreateWindowW(L"BUTTON",t,WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,x,y,w,h,p,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),nullptr,nullptr);Font(c);return c;}
void SelectPage(int n){ShowWindow(g_diagnosticPage,n==0?SW_SHOW:SW_HIDE);ShowWindow(g_actionsPage,n==1?SW_SHOW:SW_HIDE);ShowWindow(g_assistantPage,n==2?SW_SHOW:SW_HIDE);}
void Scan() {
 SetWindowTextW(g_status,L"Analyse en cours..."); EnableWindow(g_scanButton,FALSE);
 auto disk=GetDiskInformation(); auto ram=FixBot::GetRamInformation(); auto proc=FixBot::GetTopMemoryProcesses(8);
 auto startup=FixBot::GetStartupPrograms(); auto drivers=FixBot::GetDriverInformation(); auto temp=FixBot::GetTemporaryFilesInformation();
 std::wstring report=L"===== DISQUE =====\r\n"+disk+L"\r\n\r\n===== MEMOIRE RAM =====\r\n"+ram+
 L"\r\n\r\n===== PROCESSUS LES PLUS GOURMANDS =====\r\n"+proc+L"\r\n\r\n===== PROGRAMMES AU DEMARRAGE =====\r\n"+startup+
 L"\r\n\r\n===== PERIPHERIQUES ET PILOTES =====\r\n"+drivers+L"\r\n\r\n===== FICHIERS TEMPORAIRES =====\r\n"+temp;
 auto advice=FixBot::GetLocalAdvice(disk,ram,proc,startup,drivers,temp);
 SetWindowTextW(g_report,report.c_str()); SetWindowTextW(g_advice,advice.c_str());
 std::wstring summary=L"Disque : "+disk+L" | RAM : "+ram+L" | Processus : "+proc+L" | Demarrage : "+startup+L" | Pilotes : "+drivers+L" | Temporaires : "+temp+L" | Conseils : "+advice;
 bool saved=FixBot::SaveHistoryEntry(L"Analyse",summary);
 SetWindowTextW(g_status,saved?L"Analyse terminee. Consulte les onglets Diagnostic et Assistant.":L"Analyse terminee, mais historique non enregistre.");
 EnableWindow(g_scanButton,TRUE);
}
void StartupAction(HWND hwnd,bool disable) {
 int n=GetWindowTextLengthW(g_startupName); if(n<=0){MessageBoxW(hwnd,L"Saisis le nom exact de l'entree affichee dans le diagnostic.",L"FixBot",MB_OK|MB_ICONINFORMATION);return;}
 std::vector<wchar_t>b(static_cast<std::size_t>(n)+1);GetWindowTextW(g_startupName,b.data(),n+1);std::wstring name(b.data());
 int answer=MessageBoxW(hwnd,disable?L"FixBot va sauvegarder puis retirer cette entree du demarrage automatique du profil Windows actuel. Continuer ?":L"FixBot va restaurer cette entree depuis sa sauvegarde. Continuer ?",disable?L"Confirmer la desactivation":L"Confirmer la restauration",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2);
 if(answer!=IDYES)return;
 auto result=disable?FixBot::DisableCurrentUserStartupEntry(name):FixBot::RestoreCurrentUserStartupEntry(name);
 FixBot::SaveHistoryEntry(disable?L"Desactivation demarrage":L"Restauration demarrage",name+L" : "+result);SetWindowTextW(g_actionResult,result.c_str());
}
LRESULT CALLBACK PageProcedure(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
 if(msg==WM_COMMAND || msg==WM_NOTIFY) {
  SendMessageW(GetParent(hwnd),msg,wp,lp);
  return 0;
 }
 return DefWindowProcW(hwnd,msg,wp,lp);
}
LRESULT CALLBACK WndProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
 switch(msg) {
 case WM_CREATE: {
  g_font=static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
  Label(hwnd,L"FixBot - Assistant PC",24,16,500,30);g_scanButton=Button(hwnd,L"Scanner mon PC",ID_SCAN,24,48,150,34);
  g_status=Label(hwnd,L"FixBot est pret. Lance une analyse pour commencer.",190,56,740,24);
  g_tabs=CreateWindowW(WC_TABCONTROLW,L"",WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS,20,92,940,620,hwnd,reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_TABS)),GetModuleHandleW(nullptr),nullptr);Font(g_tabs);
  TCITEMW ti={};ti.mask=TCIF_TEXT;wchar_t a[]=L"Diagnostic",b[]=L"Reparations",c[]=L"Conseils et historique";ti.pszText=a;TabCtrl_InsertItem(g_tabs,0,&ti);ti.pszText=b;TabCtrl_InsertItem(g_tabs,1,&ti);ti.pszText=c;TabCtrl_InsertItem(g_tabs,2,&ti);
  g_diagnosticPage=CreateWindowW(L"FixBotPage",L"",WS_CHILD|WS_VISIBLE,34,128,910,565,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
  g_actionsPage=CreateWindowW(L"FixBotPage",L"",WS_CHILD,34,128,910,565,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
  g_assistantPage=CreateWindowW(L"FixBotPage",L"",WS_CHILD,34,128,910,565,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
  g_report=Edit(g_diagnosticPage,8,8,890,540);
  Label(g_actionsPage,L"Actions disponibles - lis les avertissements et confirme chaque operation.",8,8,880,28);
  Button(g_actionsPage,L"Vider la Corbeille",ID_EMPTY_BIN,8,48,190,36);
  Button(g_actionsPage,L"Nettoyer les anciens fichiers temporaires",ID_CLEAN_TEMP,210,48,330,36);
  Label(g_actionsPage,L"Recopie le nom exact du programme depuis l'onglet Diagnostic :",8,105,880,24);
  g_startupName=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,8,135,400,28,g_actionsPage,nullptr,nullptr,nullptr);Font(g_startupName);
  Button(g_actionsPage,L"Desactiver",ID_DISABLE_STARTUP,425,132,125,34);Button(g_actionsPage,L"Restaurer",ID_RESTORE_STARTUP,560,132,125,34);
  Label(g_actionsPage,L"Resultat de la derniere action :",8,185,400,24);g_actionResult=Edit(g_actionsPage,8,212,890,330);
  Label(g_assistantPage,L"Conseils generes localement apres le scan :",8,8,880,24);g_advice=Edit(g_assistantPage,8,35,890,220);
  Button(g_assistantPage,L"Afficher l'historique local",ID_SHOW_HISTORY,8,270,230,36);Label(g_assistantPage,L"Historique recent :",8,318,400,24);g_history=Edit(g_assistantPage,8,345,890,195);
  SelectPage(0);return 0;
 }
 case WM_NOTIFY: {auto*h=reinterpret_cast<NMHDR*>(lp);if(h->idFrom==ID_TABS&&h->code==TCN_SELCHANGE){SelectPage(TabCtrl_GetCurSel(g_tabs));return 0;}break;}
 case WM_COMMAND:
  switch(LOWORD(wp)){
  case ID_SCAN:Scan();return 0;
  case ID_SHOW_HISTORY:{auto s=FixBot::GetHistoryInformation(25);SetWindowTextW(g_history,s.c_str());return 0;}
  case ID_DISABLE_STARTUP:StartupAction(hwnd,true);return 0;
  case ID_RESTORE_STARTUP:StartupAction(hwnd,false);return 0;
  case ID_CLEAN_TEMP:{int r=MessageBoxW(hwnd,L"FixBot va supprimer les fichiers des dossiers temporaires utilisateur et Windows modifies il y a au moins sept jours. Les dossiers et liens/jonctions seront conserves. Certains fichiers anciens peuvent encore etre necessaires a une application.\r\n\r\nContinuer ?",L"Confirmer le nettoyage temporaire",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2);if(r==IDYES){auto s=FixBot::CleanOldTemporaryFiles();FixBot::SaveHistoryEntry(L"Nettoyage temporaire",s);SetWindowTextW(g_actionResult,s.c_str());}return 0;}
  case ID_EMPTY_BIN:{int r=MessageBoxW(hwnd,L"Cette action va vider la Corbeille Windows. Les elements ne pourront plus etre restaures depuis la Corbeille.\r\n\r\nContinuer ?",L"Confirmer le vidage de la Corbeille",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2);if(r==IDYES){auto s=FixBot::EmptyRecycleBin();FixBot::SaveHistoryEntry(L"Corbeille",s);SetWindowTextW(g_actionResult,s.c_str());}return 0;}
  }break;
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(hwnd,msg,wp,lp);
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show) {
 INITCOMMONCONTROLSEX cc={};cc.dwSize=sizeof(cc);cc.dwICC=ICC_TAB_CLASSES;InitCommonControlsEx(&cc);
 constexpr wchar_t PAGE_CLASS[]=L"FixBotPage";
 WNDCLASSEXW pageClass={};pageClass.cbSize=sizeof(pageClass);pageClass.lpfnWndProc=PageProcedure;pageClass.hInstance=instance;pageClass.lpszClassName=PAGE_CLASS;pageClass.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);
 if(!RegisterClassExW(&pageClass)){MessageBoxW(nullptr,L"Impossible de creer les onglets FixBot.",L"Erreur",MB_OK|MB_ICONERROR);return 1;}
 constexpr wchar_t CLASS_NAME[]=L"FixBotWindow";WNDCLASSEXW wc={};wc.cbSize=sizeof(wc);wc.lpfnWndProc=WndProc;wc.hInstance=instance;wc.lpszClassName=CLASS_NAME;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);
 if(!RegisterClassExW(&wc)){MessageBoxW(nullptr,L"Impossible de creer la fenetre FixBot.",L"Erreur",MB_OK|MB_ICONERROR);return 1;}
 HWND hwnd=CreateWindowExW(0,CLASS_NAME,L"FixBot - Assistant PC",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1000,780,nullptr,nullptr,instance,nullptr);
 if(!hwnd){MessageBoxW(nullptr,L"Impossible de demarrer FixBot.",L"Erreur",MB_OK|MB_ICONERROR);return 1;}
 ShowWindow(hwnd,show);UpdateWindow(hwnd);MSG m={};while(GetMessageW(&m,nullptr,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}return static_cast<int>(m.wParam);
}