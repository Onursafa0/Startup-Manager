#include <windows.h>
#include <iostream>
#include <string>
#include <set>
#include <iomanip>
#include <climits>

#ifndef KEY_WOW64_64KEY
#define KEY_WOW64_64KEY 0x0100
#endif

using namespace std;

// ==== Critical applications list ====
const set<wstring> criticalApplications = {
    L"SecurityHealth", L"svchost.exe", L"MsMpEng.exe", L"winlogon.exe",
    L"csrss.exe", L"smss.exe", L"lsass.exe", L"services.exe", L"spoolsv.exe",
    L"explorer.exe", L"dwm.exe", L"taskhostw.exe", L"SearchIndexer.exe",
    L"ctfmon.exe", L"conhost.exe", L"audiodg.exe", L"wuauserv.exe",
    L"wininit.exe", L"System", L"Idle", L"msiexec.exe", L"lsm.exe",
    L"mmc.exe", L"Realtek", L"RTHDVCPL", L"RtkAudUService", L"igfxtray.exe",
    L"igfxpers.exe", L"hkcmd.exe", L"SynTPEnh.exe", L"SYNTP", L"SYNTPHelper",
    L"rundll32.exe", L"cmd.exe", L"powershell.exe", L"powershell_ise.exe",
    L"regedit.exe", L"taskmgr.exe", L"calc.exe", L"mstsc.exe"
};

// ==== Helper functions ====
wstring GetLastErrorMessage(DWORD errorCode) {
    LPWSTR buffer = nullptr;
    FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM,
                   nullptr, errorCode, 0, (LPWSTR)&buffer, 0, nullptr);
    wstring message(buffer ? buffer : L"Unknown error");
    if (buffer) LocalFree(buffer);
    return message;
}

void SetConsoleColor(WORD color) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
}

// Lists startup programs in the registry key
void PrintRunEntries(HKEY rootKey, const wstring& subKey) {
    HKEY hKey;
    DWORD result = RegOpenKeyExW(rootKey, subKey.c_str(), 0, KEY_READ | KEY_WOW64_64KEY, &hKey);
    if (result != ERROR_SUCCESS) {
        wcerr << L"[!] Failed to open key: " << subKey << L" (" << GetLastErrorMessage(result) << L")" << endl;
        return;
    }

    wchar_t valueName[256];
    BYTE valueData[1024];
    DWORD valueNameSize, valueDataSize, valueType;
    DWORD index = 0;

    while (true) {
        valueNameSize = sizeof(valueName) / sizeof(valueName[0]);
        valueDataSize = sizeof(valueData);
        result = RegEnumValueW(hKey, index, valueName, &valueNameSize, nullptr, &valueType, valueData, &valueDataSize);
        if (result == ERROR_NO_MORE_ITEMS) break;
        if (result != ERROR_SUCCESS) {
            wcerr << L"[!] Read error: " << GetLastErrorMessage(result) << endl;
            break;
        }

        if (valueType == REG_SZ || valueType == REG_EXPAND_SZ) {
            wstring appName(valueName);
            bool isCritical = (criticalApplications.find(appName) != criticalApplications.end());

            if (isCritical) SetConsoleColor(FOREGROUND_RED | FOREGROUND_INTENSITY);
            else SetConsoleColor(FOREGROUND_GREEN | FOREGROUND_INTENSITY);

            wcout << setw(12) << (isCritical ? L"[Critical]" : L"[Standard]") << L" "
                  << L"Name: " << appName << L" | Path: " << reinterpret_cast<wchar_t*>(valueData) << endl;

            SetConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE); // reset
        }

        index++;
    }

    RegCloseKey(hKey);
}

// Adds a startup program to the registry
void AddRunEntry(HKEY rootKey, const wstring& subKey, const wstring& appName, const wstring& appPath) {
    HKEY hKey;
    DWORD result = RegOpenKeyExW(rootKey, subKey.c_str(), 0, KEY_SET_VALUE | KEY_WOW64_64KEY, &hKey);
    if (result != ERROR_SUCCESS) {
        wcerr << L"[!] Failed to open key: " << subKey << L" (" << GetLastErrorMessage(result) << L")" << endl;
        return;
    }

    result = RegSetValueExW(hKey, appName.c_str(), 0, REG_SZ, (const BYTE*)appPath.c_str(), (appPath.size() + 1) * sizeof(wchar_t));
    if (result != ERROR_SUCCESS) {
        wcerr << L"[!] Could not add entry: " << GetLastErrorMessage(result) << endl;
    } else {
        wcout << L"[+] " << appName << L" added successfully." << endl;
    }

    RegCloseKey(hKey);
}

// Removes a startup program from the registry
void RemoveRunEntry(HKEY rootKey, const wstring& subKey, const wstring& appName) {
    if (criticalApplications.find(appName) != criticalApplications.end()) {
        wcerr << L"[!] Cannot remove critical application: " << appName << endl;
        return;
    }

    HKEY hKey;
    DWORD result = RegOpenKeyExW(rootKey, subKey.c_str(), 0, KEY_SET_VALUE | KEY_WOW64_64KEY, &hKey);
    if (result != ERROR_SUCCESS) {
        wcerr << L"[!] Failed to open key: " << subKey << L" (" << GetLastErrorMessage(result) << L")" << endl;
        return;
    }

    result = RegDeleteValueW(hKey, appName.c_str());
    if (result == ERROR_FILE_NOT_FOUND) {
        wcerr << L"[!] Entry not found: " << appName << endl;
    } else if (result != ERROR_SUCCESS) {
        wcerr << L"[!] Could not remove entry: " << GetLastErrorMessage(result) << endl;
    } else {
        wcout << L"[-] " << appName << L" removed successfully." << endl;
    }

    RegCloseKey(hKey);
}

// ==== Menu ====
void ShowMenu() {
    wcout << endl;
    wcout << L"==== Windows Startup Manager ====" << endl;
    wcout << L"1. List Startup Programs" << endl;
    wcout << L"2. Add Startup Program" << endl;
    wcout << L"3. Remove Startup Program" << endl;
    wcout << L"4. Exit" << endl;
    wcout << L"Choice: ";
}

int main() {
    int choice;
    wstring appName, appPath;

    while (true) {
        ShowMenu();
        if (!(wcin >> choice)) {
            wcin.clear();
            wcin.ignore(INT_MAX, '\n');
            wcerr << L"[!] Invalid input!" << endl;
            continue;
        }

        wcin.ignore(INT_MAX, '\n'); // clear buffer

        switch (choice) {
            case 1:
                wcout << L"\n[Current User]" << endl;
                PrintRunEntries(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run");
                wcout << L"\n[Local Machine]" << endl;
                PrintRunEntries(HKEY_LOCAL_MACHINE, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run");
                break;

            case 2:
                wcout << L"Program name: ";
                getline(wcin, appName);
                wcout << L"Program path: ";
                getline(wcin, appPath);
                AddRunEntry(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", appName, appPath);
                break;

            case 3:
                wcout << L"Program name to remove: ";
                getline(wcin, appName);
                RemoveRunEntry(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", appName);
                RemoveRunEntry(HKEY_LOCAL_MACHINE, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", appName);
                break;

            case 4:
                return 0;

            default:
                wcerr << L"[!] Invalid choice!" << endl;
        }
    }
}
