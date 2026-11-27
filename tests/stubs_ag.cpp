// Compile-check stubs for Antigravity modules (NOT shipped).
#include "../src/ui.h"
namespace yomi {
const wchar_t* T(const char* k){ static std::wstring b; b.assign(k,k+strlen(k)); return b.c_str(); }
std::vector<ModInfo> ScanMods(const GameDef&){return {};}
ImporterStatus GetImporterStatus(const GameDef&){return {};}
static LRESULT CALLBACK P(HWND h,UINT m,WPARAM w,LPARAM l){return DefWindowProcW(h,m,w,l);}
void RegisterPageClasses(HINSTANCE hi){WNDCLASSW wc={};wc.lpfnWndProc=P;wc.hInstance=hi;wc.lpszClassName=L"StubPage";RegisterClassW(&wc);}
HWND CreateGamePage(HWND p){return CreateWindowW(L"StubPage",L"",WS_CHILD,0,0,1,1,p,0,0,0);}
void GamePage_SetGame(HWND,int){}
HWND CreateSettingsPage(HWND p){return CreateWindowW(L"StubPage",L"",WS_CHILD,0,0,1,1,p,0,0,0);}
void ShowLogViewer(HWND){} void ShowProjectsDialog(HWND){}
}
