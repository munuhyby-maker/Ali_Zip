#include <windows.h>
#include <shlobj.h>
#include <commdlg.h>
#include <string>

#define ID_BTN_SRC 101
#define ID_BTN_DEST 102
#define ID_BTN_EXTRACT 103
#define ID_BTN_COMPRESS 104
#define ID_EDIT_SRC 105
#define ID_EDIT_DEST 106

HWND hEditSrc, hEditDest, hStatus;

std::string BrowseFileOrFolder(HWND hwnd, bool folderOnly) {
    char path[MAX_PATH] = {0};
    if (folderOnly) {
        BROWSEINFOA bi = {0};
        bi.hwndOwner = hwnd;
        bi.lpszTitle = "اختر مجلد الحفظ أو الضغط";
        bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
        LPITEMIDLIST pidl = SHBrowseForFolderA(&bi);
        if (pidl != NULL) {
            SHGetPathFromIDListA(pidl, path);
            CoTaskMemFree(pidl);
            return std::string(path);
        }
    } else {
        OPENFILENAMEA ofn = {0};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hwnd;
        ofn.lpstrFilter = "All Files (*.*)\0*.*\0ZIP Archives (*.zip)\0*.zip\0";
        ofn.lpstrFile = path;
        ofn.nMaxFile = MAX_PATH;
        ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
        if (GetOpenFileNameA(&ofn)) {
            return std::string(path);
        }
    }
    return "";
}

void RunCommand(const std::string& cmd) {
    STARTUPINFOA si = {sizeof(si)};
    PROCESS_INFORMATION pi;
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    char commandLine[1024];
    strncpy(commandLine, cmd.c_str(), sizeof(commandLine));
    if (CreateProcessA(NULL, commandLine, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE: {
            CreateWindowA("STATIC", "1. الملف أو المجلد المصدر:", WS_VISIBLE | WS_CHILD, 20, 15, 250, 20, hwnd, NULL, NULL, NULL);
            hEditSrc = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 20, 40, 350, 25, hwnd, (HMENU)ID_EDIT_SRC, NULL, NULL);
            CreateWindowA("BUTTON", "ملف...", WS_VISIBLE | WS_CHILD, 380, 40, 50, 25, hwnd, (HMENU)ID_BTN_SRC, NULL, NULL);
            CreateWindowA("BUTTON", "مجلد...", WS_VISIBLE | WS_CHILD, 435, 40, 55, 25, hwnd, (HMENU)107, NULL, NULL);

            CreateWindowA("STATIC", "2. مجلد الوجهة (الحفظ):", WS_VISIBLE | WS_CHILD, 20, 80, 250, 20, hwnd, NULL, NULL, NULL);
            hEditDest = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 20, 105, 380, 25, hwnd, (HMENU)ID_EDIT_DEST, NULL, NULL);
            CreateWindowA("BUTTON", "اختر...", WS_VISIBLE | WS_CHILD, 410, 105, 80, 25, hwnd, (HMENU)ID_BTN_DEST, NULL, NULL);

            CreateWindowA("BUTTON", "فك الضغط (Extract ZIP)", WS_VISIBLE | WS_CHILD, 20, 155, 225, 35, hwnd, (HMENU)ID_BTN_EXTRACT, NULL, NULL);
            CreateWindowA("BUTTON", "ضغط إلى ZIP (Compress)", WS_VISIBLE | WS_CHILD, 265, 155, 225, 35, hwnd, (HMENU)ID_BTN_COMPRESS, NULL, NULL);

            hStatus = CreateWindowA("STATIC", "جاهز للعمل - استهلاك رام أقل من 3 MB", WS_VISIBLE | WS_CHILD, 20, 210, 470, 25, hwnd, NULL, NULL, NULL);
            break;
        }
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == ID_BTN_SRC || id == 107) {
                std::string p = BrowseFileOrFolder(hwnd, id == 107);
                if (!p.empty()) {
                    SetWindowTextA(hEditSrc, p.c_str());
                    size_t pos = p.find_last_of("\\/");
                    if (pos != std::string::npos) {
                        SetWindowTextA(hEditDest, p.substr(0, pos).c_str());
                    }
                }
            } else if (id == ID_BTN_DEST) {
                std::string p = BrowseFileOrFolder(hwnd, true);
                if (!p.empty()) SetWindowTextA(hEditDest, p.c_str());
            } else if (id == ID_BTN_EXTRACT || id == ID_BTN_COMPRESS) {
                char src[MAX_PATH], dest[MAX_PATH];
                GetWindowTextA(hEditSrc, src, MAX_PATH);
                GetWindowTextA(hEditDest, dest, MAX_PATH);
                if (strlen(src) == 0 || strlen(dest) == 0) {
                    MessageBoxA(hwnd, "يرجى تحديد المصدر والوجهة أولاً!", "تنبيه", MB_ICONWARNING);
                    break;
                }
                SetWindowTextA(hStatus, "جاري المعالجة، يرجى الانتظار...");
                if (id == ID_BTN_EXTRACT) {
                    // استخدام أداة ويندوز المدمجة عبر VBScript/Shell لفك ضغط ZIP على جميع إصدارات ويندوز
                    std::string vbs = "Set sh = CreateObject(\"Shell.Application\")\n"
                                      "Set zip = sh.NameSpace(\"" + std::string(src) + "\")\n"
                                      "Set dst = sh.NameSpace(\"" + std::string(dest) + "\")\n"
                                      "If Not zip Is Nothing And Not dst Is Nothing Then dst.CopyHere zip.Items, 16\n";
                    FILE* f = fopen("temp_ext.vbs", "w");
                    if (f) { fputs(vbs.c_str(), f); fclose(f); }
                    RunCommand("wscript.exe //B temp_ext.vbs");
                    DeleteFileA("temp_ext.vbs");
                    SetWindowTextA(hStatus, "تم فك الضغط بنجاح!");
                    MessageBoxA(hwnd, "تم فك الضغط بنجاح!", "نجاح", MB_ICONINFORMATION);
                } else {
                    std::string srcStr(src);
                    size_t pos = srcStr.find_last_of("\\/");
                    std::string name = (pos != std::string::npos) ? srcStr.substr(pos + 1) : "archive";
                    std::string zipPath = std::string(dest) + "\\" + name + ".zip";
                    // إنشاء ملف ZIP فارغ ثم نسخ الملفات إليه عبر Shell ويندوز
                    FILE* zf = fopen(zipPath.c_str(), "wb");
                    if (zf) {
                        const unsigned char emptyZip[22] = {0x50,0x4B,0x05,0x06,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
                        fwrite(emptyZip, 1, 22, zf);
                        fclose(zf);
                    }
                    std::string vbs = "Set sh = CreateObject(\"Shell.Application\")\n"
                                      "Set zip = sh.NameSpace(\"" + zipPath + "\")\n"
                                      "If Not zip Is Nothing Then zip.CopyHere \"" + srcStr + "\", 16\n"
                                      "WScript.Sleep 1500\n";
                    FILE* f = fopen("temp_cmp.vbs", "w");
                    if (f) { fputs(vbs.c_str(), f); fclose(f); }
                    RunCommand("wscript.exe //B temp_cmp.vbs");
                    DeleteFileA("temp_cmp.vbs");
                    SetWindowTextA(hStatus, "تم الضغط بنجاح!");
                    MessageBoxA(hwnd, ("تم إنشاء الأرشيف في:\n" + zipPath).c_str(), "نجاح", MB_ICONINFORMATION);
                }
            }
            break;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSA wc = {0};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "UltraLightZipClass";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowExA(0, "UltraLightZipClass", "UltraLight Archiver (Win7/8/10/11 32-bit)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 520, 280, NULL, NULL, hInstance, NULL);

    ShowWindow(hwnd, nCmdShow);
    MSG msg = {0};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}

