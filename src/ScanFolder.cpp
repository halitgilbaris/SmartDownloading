#include "ScanFolder.h"
#include "ManageFile.h" 
#include <windows.h>
#include <iostream>
#include <string>
#include <filesystem>
#include <thread>

namespace fs = std::filesystem;

void WatchDirectory(const std::wstring& path) {
    HANDLE hDir = CreateFileW(
        path.c_str(),
        FILE_LIST_DIRECTORY,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL,
        OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS,
        NULL
    );

    if (hDir == INVALID_HANDLE_VALUE) {
        std::cerr << "[ERROR] Failed to open directory!\n";
        return;
    }

    char buffer[4096];
    DWORD bytesReturned;

    std::wcout << L"[WATCHING] " << path << L"\n";

    while (ReadDirectoryChangesW(
        hDir,
        &buffer,
        sizeof(buffer),
        FALSE,
        FILE_NOTIFY_CHANGE_FILE_NAME |
        FILE_NOTIFY_CHANGE_DIR_NAME |
        FILE_NOTIFY_CHANGE_LAST_WRITE,
        &bytesReturned,
        NULL,
        NULL
    )) {
        FILE_NOTIFY_INFORMATION* fni = reinterpret_cast<FILE_NOTIFY_INFORMATION*>(buffer);
        
        do {
            std::wstring fileName(fni->FileName, fni->FileNameLength / sizeof(WCHAR));
            fs::path fullPath = fs::path(path) / fileName;
            
            switch (fni->Action) {
                case FILE_ACTION_ADDED:
                    std::wcout << L"[ADDED] " << fileName << L"\n";
                    std::thread(OrganizeFile, fullPath).detach();
                    break;
                case FILE_ACTION_REMOVED:
                    std::wcout << L"[DELETED] " << fileName << L"\n";
                    break;
                case FILE_ACTION_MODIFIED:
                    std::wcout << L"[MODIFIED] " << fileName << L"\n";
                    break;
                case FILE_ACTION_RENAMED_OLD_NAME:
                    std::wcout << L"[RENAMED FROM] " << fileName << L"\n";
                    break;
                case FILE_ACTION_RENAMED_NEW_NAME:
                    std::wcout << L"[RENAMED TO] " << fileName << L"\n";
                    std::thread(OrganizeFile, fullPath).detach();
                    break;
            }
            
            if (fni->NextEntryOffset == 0) break;
            
            fni = reinterpret_cast<FILE_NOTIFY_INFORMATION*>(
                reinterpret_cast<BYTE*>(fni) + fni->NextEntryOffset
            );
        } while (true);
    }
    CloseHandle(hDir);
}
