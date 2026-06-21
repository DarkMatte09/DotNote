#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <fstream>
#include <string>
#include <sstream>
#include <stdio.h>

#pragma comment(lib, "dwmapi.lib")

#define WM_TRAYICON (WM_USER + 1)
#define ID_TRAYICON 1
#define ID_HOTKEY 1
#define ID_EDIT 101
#define IDM_EXIT 1001
#define IDI_MYICON 101

#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif

// Stato della Single Page Application
enum ViewState { VIEW_NOTE, VIEW_SETTINGS };
ViewState g_currentView = VIEW_NOTE;
bool g_isRecordingHotkey = false;
bool g_isHoveringGear = false;
bool g_isHoveringClose = false;

HWND g_hwndMain = NULL;
HWND g_hwndEdit = NULL;
NOTIFYICONDATA g_nid = {};

// Colori e Temi
bool g_isDarkMode = true;
HBRUSH g_hbrBackground = NULL;
HBRUSH g_hbrTitleBar = NULL;
COLORREF g_textColor = RGB(255, 255, 255);
COLORREF g_bgColor = RGB(30, 30, 30);
COLORREF g_titleBarColor = RGB(10, 10, 10);
COLORREF g_btnColor = RGB(50, 50, 50);

UINT g_hotkeyMod = MOD_CONTROL | MOD_ALT;
UINT g_hotkeyKey = 0x4E;

std::string g_notesPath;
std::string g_configPath;

std::string GetExePath() {
    char buffer[MAX_PATH];
    GetModuleFileNameA(NULL, buffer, MAX_PATH);
    std::string path(buffer);
    std::string::size_type pos = path.find_last_of("\\/");
    return path.substr(0, pos);
}

void LoadConfig() {
    char notesPathBuf[MAX_PATH];
    GetPrivateProfileStringA("Settings", "NotesPath", "", notesPathBuf, sizeof(notesPathBuf), g_configPath.c_str());
    
    if (strlen(notesPathBuf) == 0) {
        MessageBoxA(NULL, "Benvenuto in DotNote!\n\nPrima di iniziare, scegli dove salvare il tuo file degli appunti (es. Documenti, Desktop o una cartella Cloud come Dropbox).", "Primo Avvio \xE2\x9C\xA8", MB_OK | MB_ICONINFORMATION);
        
        OPENFILENAMEA ofn = {};
        char szFile[MAX_PATH] = "notes.txt";
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = NULL;
        ofn.lpstrFile = szFile;
        ofn.nMaxFile = sizeof(szFile);
        ofn.lpstrFilter = "Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
        ofn.nFilterIndex = 1;
        ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT;
        
        if (GetSaveFileNameA(&ofn)) {
            g_notesPath = szFile;
        } else {
            g_notesPath = GetExePath() + "\\notes.txt";
        }
        
        WritePrivateProfileStringA("Settings", "NotesPath", g_notesPath.c_str(), g_configPath.c_str());
    } else {
        g_notesPath = notesPathBuf;
    }

    char themeStr[32];
    GetPrivateProfileStringA("Settings", "Theme", "Dark", themeStr, sizeof(themeStr), g_configPath.c_str());
    std::string theme = themeStr;
    if (theme == "Light") {
        g_isDarkMode = false;
        g_bgColor = RGB(245, 245, 245);
        g_textColor = RGB(20, 20, 20);
        g_btnColor = RGB(220, 220, 220);
    } else {
        g_isDarkMode = true;
        g_bgColor = RGB(30, 30, 30);
        g_textColor = RGB(220, 220, 220);
        g_btnColor = RGB(60, 60, 60);
    }
    
    g_titleBarColor = RGB(10, 10, 10);
    
    g_hotkeyMod = GetPrivateProfileIntA("Settings", "HotkeyMod", MOD_CONTROL | MOD_ALT, g_configPath.c_str());
    g_hotkeyKey = GetPrivateProfileIntA("Settings", "HotkeyKey", 0x4E, g_configPath.c_str());
    
    if (g_hbrBackground) DeleteObject(g_hbrBackground);
    if (g_hbrTitleBar) DeleteObject(g_hbrTitleBar);
    
    g_hbrBackground = CreateSolidBrush(g_bgColor);
    g_hbrTitleBar = CreateSolidBrush(g_titleBarColor);
}

void SaveSettings() {
    WritePrivateProfileStringA("Settings", "Theme", g_isDarkMode ? "Dark" : "Light", g_configPath.c_str());
    char buf[16];
    snprintf(buf, sizeof(buf), "%u", g_hotkeyMod);
    WritePrivateProfileStringA("Settings", "HotkeyMod", buf, g_configPath.c_str());
    snprintf(buf, sizeof(buf), "%u", g_hotkeyKey);
    WritePrivateProfileStringA("Settings", "HotkeyKey", buf, g_configPath.c_str());
}

void UpdateHotkey(UINT mod, UINT key) {
    UnregisterHotKey(g_hwndMain, ID_HOTKEY);
    g_hotkeyMod = mod;
    g_hotkeyKey = key;
    RegisterHotKey(g_hwndMain, ID_HOTKEY, g_hotkeyMod, g_hotkeyKey);
    SaveSettings();
}

std::string GetHotkeyString() {
    std::string s = "";
    if (g_hotkeyMod & MOD_CONTROL) s += "Ctrl + ";
    if (g_hotkeyMod & MOD_ALT) s += "Alt + ";
    if (g_hotkeyMod & MOD_SHIFT) s += "Shift + ";
    if (g_hotkeyMod & MOD_WIN) s += "Win + ";
    
    char keyName[64];
    UINT scanCode = MapVirtualKeyA(g_hotkeyKey, MAPVK_VK_TO_VSC);
    if (GetKeyNameTextA(scanCode << 16, keyName, sizeof(keyName))) {
        s += keyName;
    } else {
        s += (char)g_hotkeyKey;
    }
    return s;
}

void LoadNotes() {
    std::ifstream file(g_notesPath);
    if (file.is_open()) {
        std::stringstream buffer;
        buffer << file.rdbuf();
        SetWindowTextA(g_hwndEdit, buffer.str().c_str());
        file.close();
    }
}

void SaveNotes() {
    int length = GetWindowTextLengthA(g_hwndEdit);
    char* buffer = new char[length + 1];
    GetWindowTextA(g_hwndEdit, buffer, length + 1);
    std::ofstream file(g_notesPath);
    if (file.is_open()) {
        file << buffer;
        file.close();
    }
    delete[] buffer;
}

void ToggleWindow() {
    if (IsWindowVisible(g_hwndMain)) {
        ShowWindow(g_hwndMain, SW_HIDE);
        SaveNotes();
    } else {
        LoadConfig(); 
        InvalidateRect(g_hwndMain, NULL, TRUE); 
        ShowWindow(g_hwndMain, SW_SHOW);
        SetForegroundWindow(g_hwndMain);
        if (g_currentView == VIEW_NOTE) SetFocus(g_hwndEdit);
    }
}

void SetupTrayIcon(HWND hwnd) {
    g_nid.cbSize = sizeof(NOTIFYICONDATA);
    g_nid.hWnd = hwnd;
    g_nid.uID = ID_TRAYICON;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAYICON;
    g_nid.hIcon = LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_MYICON));
    lstrcpy(g_nid.szTip, TEXT("DotNote"));
    Shell_NotifyIcon(NIM_ADD, &g_nid);
}

void RemoveTrayIcon() {
    Shell_NotifyIcon(NIM_DELETE, &g_nid);
}

void DrawRoundedRect(HDC hdc, RECT rc, COLORREF color, int radius) {
    HBRUSH brush = CreateSolidBrush(color);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);
    HPEN pen = CreatePen(PS_NULL, 0, 0);
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);
    
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, radius, radius);
    
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            LoadConfig();
            
            int cornerPreference = 2; // DWMWCP_ROUNDED
            DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &cornerPreference, sizeof(cornerPreference));
            
            g_hwndEdit = CreateWindowEx(
                0, "EDIT", "",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
                0, 40, 400, 260,
                hwnd, (HMENU)ID_EDIT, GetModuleHandle(NULL), NULL
            );
            
            HFONT hFont = CreateFont(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, ANSI_CHARSET, 
                                     OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, 
                                     DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            SendMessage(g_hwndEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
            
            LoadNotes();
            SetupTrayIcon(hwnd);
            RegisterHotKey(hwnd, ID_HOTKEY, g_hotkeyMod, g_hotkeyKey);
            return 0;
        }
        
        case WM_NCCALCSIZE: {
            if (wParam == TRUE) return 0;
            break;
        }
        
        case WM_NCHITTEST: {
            LRESULT hit = DefWindowProc(hwnd, msg, wParam, lParam);
            if (hit == HTCLIENT) {
                POINT pt;
                pt.x = GET_X_LPARAM(lParam);
                pt.y = GET_Y_LPARAM(lParam);
                ScreenToClient(hwnd, &pt);
                
                RECT rc;
                GetClientRect(hwnd, &rc);
                
                RECT closeRect = {rc.right - 40, 0, rc.right, 40};
                RECT gearRect = {rc.right - 80, 0, rc.right - 40, 40};
                if (PtInRect(&closeRect, pt) || PtInRect(&gearRect, pt)) return HTCLIENT; 
                
                if (pt.y < 40) return HTCAPTION;
                
                if (pt.x > rc.right - 5 && pt.y > rc.bottom - 5) return HTBOTTOMRIGHT;
                if (pt.x > rc.right - 5) return HTRIGHT;
                if (pt.y > rc.bottom - 5) return HTBOTTOM;
                if (pt.x < 5) return HTLEFT;
            }
            return hit;
        }
        
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc;
            GetClientRect(hwnd, &rc);
            
            FillRect(hdc, &rc, g_hbrBackground);
            
            RECT titleRect = {0, 0, rc.right, 40};
            FillRect(hdc, &titleRect, g_hbrTitleBar);
            
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(240, 240, 240));
            
            HFONT hTitleFont = CreateFont(16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, ANSI_CHARSET, 
                                     OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, 
                                     DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            SelectObject(hdc, hTitleFont);
            
            if (g_currentView == VIEW_NOTE) {
                DrawTextA(hdc, "DotNote", -1, &titleRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            } else {
                DrawTextA(hdc, "Impostazioni", -1, &titleRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
            
            HFONT hIconFont = CreateFont(22, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 
                                     OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, 
                                     DEFAULT_PITCH | FF_SWISS, "Segoe UI Symbol");
            SelectObject(hdc, hIconFont);
            
            // Bottone Chiudi
            RECT closeRect = {rc.right - 40, 0, rc.right, 40};
            SetTextColor(hdc, g_isHoveringClose ? RGB(255, 80, 80) : RGB(150, 150, 150));
            DrawTextW(hdc, L"\x2715", -1, &closeRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            
            // Bottone Ingranaggio/Indietro
            RECT gearRect = {rc.right - 80, 0, rc.right - 40, 40};
            SetTextColor(hdc, g_isHoveringGear ? RGB(100, 200, 255) : RGB(150, 150, 150));
            DrawTextW(hdc, g_currentView == VIEW_NOTE ? L"\x2699" : L"\x2190", -1, &gearRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            
            if (g_currentView == VIEW_SETTINGS) {
                SetTextColor(hdc, g_textColor);
                SelectObject(hdc, hTitleFont);
                
                // Toggle Tema
                RECT themeLbl = {30, 70, 200, 90};
                DrawTextA(hdc, "Aspetto", -1, &themeLbl, DT_LEFT | DT_TOP | DT_SINGLELINE);
                
                RECT themeBtn = {30, 95, 180, 135};
                DrawRoundedRect(hdc, themeBtn, g_btnColor, 10);
                DrawTextW(hdc, g_isDarkMode ? L"Tema Scuro" : L"Tema Chiaro", -1, &themeBtn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                
                // Impostazione Hotkey
                RECT hotkeyLbl = {30, 160, 200, 180};
                DrawTextA(hdc, "Scorciatoia (Global Hotkey)", -1, &hotkeyLbl, DT_LEFT | DT_TOP | DT_SINGLELINE);
                
                RECT hotkeyBtn = {30, 185, 280, 225};
                DrawRoundedRect(hdc, hotkeyBtn, g_isRecordingHotkey ? RGB(100, 150, 255) : g_btnColor, 10);
                
                std::string hkText = g_isRecordingHotkey ? "Premi i tasti..." : GetHotkeyString();
                if (g_isRecordingHotkey) SetTextColor(hdc, RGB(255, 255, 255));
                DrawTextA(hdc, hkText.c_str(), -1, &hotkeyBtn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                
                RECT creditRect = {0, rc.bottom - 30, rc.right, rc.bottom - 10};
                SetTextColor(hdc, RGB(130, 130, 130));
                HFONT hCreditFont = CreateFont(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, ANSI_CHARSET, 
                                     OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, 
                                     DEFAULT_PITCH | FF_SWISS, "Segoe UI");
                SelectObject(hdc, hCreditFont);
                DrawTextA(hdc, "made by FakeMatteo", -1, &creditRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                DeleteObject(hCreditFont);
            }
            
            DeleteObject(hTitleFont);
            DeleteObject(hIconFont);
            EndPaint(hwnd, &ps);
            return 0;
        }
        
        case WM_MOUSEMOVE: {
            POINT pt;
            pt.x = GET_X_LPARAM(lParam);
            pt.y = GET_Y_LPARAM(lParam);
            
            RECT rc;
            GetClientRect(hwnd, &rc);
            RECT closeRect = {rc.right - 40, 0, rc.right, 40};
            RECT gearRect = {rc.right - 80, 0, rc.right - 40, 40};
            
            bool wasHoveringGear = g_isHoveringGear;
            bool wasHoveringClose = g_isHoveringClose;
            
            g_isHoveringGear = PtInRect(&gearRect, pt);
            g_isHoveringClose = PtInRect(&closeRect, pt);
            
            if (wasHoveringGear != g_isHoveringGear || wasHoveringClose != g_isHoveringClose) {
                RECT updateRect = {rc.right - 80, 0, rc.right, 40};
                InvalidateRect(hwnd, &updateRect, FALSE);
                if (g_isHoveringGear || g_isHoveringClose) {
                    TRACKMOUSEEVENT tme = { sizeof(TRACKMOUSEEVENT), TME_LEAVE, hwnd, 0 };
                    TrackMouseEvent(&tme);
                }
            }
            return 0;
        }
        
        case WM_MOUSELEAVE: {
            if (g_isHoveringGear || g_isHoveringClose) {
                g_isHoveringGear = false;
                g_isHoveringClose = false;
                RECT rc;
                GetClientRect(hwnd, &rc);
                RECT updateRect = {rc.right - 80, 0, rc.right, 40};
                InvalidateRect(hwnd, &updateRect, FALSE);
            }
            return 0;
        }
        
        case WM_LBUTTONUP: {
            POINT pt;
            pt.x = GET_X_LPARAM(lParam);
            pt.y = GET_Y_LPARAM(lParam);
            
            RECT rc;
            GetClientRect(hwnd, &rc);
            RECT closeRect = {rc.right - 40, 0, rc.right, 40};
            RECT gearRect = {rc.right - 80, 0, rc.right - 40, 40};
            
            if (PtInRect(&closeRect, pt)) {
                ShowWindow(hwnd, SW_HIDE);
                SaveNotes();
                return 0;
            }
            
            if (PtInRect(&gearRect, pt)) {
                if (g_currentView == VIEW_NOTE) {
                    g_currentView = VIEW_SETTINGS;
                    ShowWindow(g_hwndEdit, SW_HIDE);
                } else {
                    g_currentView = VIEW_NOTE;
                    g_isRecordingHotkey = false;
                    ShowWindow(g_hwndEdit, SW_SHOW);
                    SetFocus(g_hwndEdit);
                }
                InvalidateRect(hwnd, NULL, TRUE);
                return 0;
            }
            
            if (g_currentView == VIEW_SETTINGS) {
                RECT themeBtn = {30, 95, 180, 135};
                RECT hotkeyBtn = {30, 185, 280, 225};
                
                if (PtInRect(&themeBtn, pt)) {
                    g_isDarkMode = !g_isDarkMode;
                    SaveSettings();
                    LoadConfig();
                    InvalidateRect(hwnd, NULL, TRUE);
                } else if (PtInRect(&hotkeyBtn, pt)) {
                    g_isRecordingHotkey = true;
                    SetFocus(hwnd);
                    InvalidateRect(hwnd, NULL, TRUE);
                } else {
                    g_isRecordingHotkey = false;
                    InvalidateRect(hwnd, NULL, TRUE);
                }
            }
            return 0;
        }
        
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN: {
            if (g_currentView == VIEW_SETTINGS && g_isRecordingHotkey) {
                UINT key = wParam;
                // Ignora se preme solo un modificatore
                if (key == VK_CONTROL || key == VK_SHIFT || key == VK_MENU || key == VK_LWIN || key == VK_RWIN) {
                    return 0;
                }
                
                UINT mod = 0;
                if (GetKeyState(VK_CONTROL) & 0x8000) mod |= MOD_CONTROL;
                if (GetKeyState(VK_MENU) & 0x8000) mod |= MOD_ALT;
                if (GetKeyState(VK_SHIFT) & 0x8000) mod |= MOD_SHIFT;
                if (GetKeyState(VK_LWIN) & 0x8000 || GetKeyState(VK_RWIN) & 0x8000) mod |= MOD_WIN;
                
                UpdateHotkey(mod, key);
                g_isRecordingHotkey = false;
                InvalidateRect(hwnd, NULL, TRUE);
            }
            return 0;
        }
        
        case WM_SIZE: {
            RECT rcClient;
            GetClientRect(hwnd, &rcClient);
            SetWindowPos(g_hwndEdit, NULL, 10, 50, rcClient.right - 20, rcClient.bottom - 60, SWP_NOZORDER);
            return 0;
        }
        
        case WM_CTLCOLOREDIT: {
            HDC hdcEdit = (HDC)wParam;
            SetTextColor(hdcEdit, g_textColor);
            SetBkColor(hdcEdit, g_bgColor);
            return (LRESULT)g_hbrBackground;
        }
        
        case WM_HOTKEY: {
            if (wParam == ID_HOTKEY) ToggleWindow();
            return 0;
        }
        
        case WM_TRAYICON: {
            if (lParam == WM_LBUTTONUP) {
                ToggleWindow();
            } else if (lParam == WM_RBUTTONUP) {
                POINT pt;
                GetCursorPos(&pt);
                HMENU hMenu = CreatePopupMenu();
                InsertMenu(hMenu, 0, MF_BYPOSITION | MF_STRING, IDM_EXIT, "Esci (Save & Quit)");
                
                SetForegroundWindow(hwnd);
                int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0, hwnd, NULL);
                if (cmd == IDM_EXIT) PostMessage(hwnd, WM_CLOSE, 0, 0);
                DestroyMenu(hMenu);
            }
            return 0;
        }
        
        case WM_CLOSE: {
            ShowWindow(hwnd, SW_HIDE);
            SaveNotes();
            return 0;
        }
        
        case WM_DESTROY: {
            SaveNotes();
            UnregisterHotKey(hwnd, ID_HOTKEY);
            RemoveTrayIcon();
            if (g_hbrBackground) DeleteObject(g_hbrBackground);
            if (g_hbrTitleBar) DeleteObject(g_hbrTitleBar);
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    std::string exeDir = GetExePath();
    g_notesPath = exeDir + "\\notes.txt";
    g_configPath = exeDir + "\\config.ini";

    const char CLASS_NAME[] = "QuickTrayNotesClass";

    WNDCLASSEX wc = {};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MYICON));
    wc.hIconSm = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MYICON));

    if (!RegisterClassEx(&wc)) return 0;

    g_hwndMain = CreateWindowEx(
        WS_EX_TOOLWINDOW | WS_EX_TOPMOST,
        CLASS_NAME, "Quick Tray Notes",
        WS_POPUP | WS_THICKFRAME, 
        CW_USEDEFAULT, CW_USEDEFAULT, 420, 360,
        NULL, NULL, hInstance, NULL
    );

    if (g_hwndMain == NULL) return 0;

    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        if (msg.message == WM_QUIT) break;
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}
