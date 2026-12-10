#include "ManageFile.h"
#include <windows.h>
#include <shlobj.h>
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <thread>
#include <chrono>

namespace fs = std::filesystem;

// Helper function to reliably find the Desktop path (supports OneDrive)
fs::path GetDesktopPath() {
    PWSTR path = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Desktop, 0, nullptr, &path))) {
        fs::path desktopPath(path);
        CoTaskMemFree(path);
        if (fs::exists(desktopPath)) return desktopPath;
    }
    
    const char* userProfile = std::getenv("USERPROFILE");
    if (userProfile) {
        fs::path p1 = fs::path(userProfile) / "OneDrive" / "Desktop";
        if (fs::exists(p1)) return p1;
        
        fs::path p2 = fs::path(userProfile) / "Desktop";
        if (fs::exists(p2)) return p2;
    }
    return L"";
}

// Helper function to convert file extension to lowercase without dot (.PDF -> pdf)
std::wstring ToLowerNoDot(std::wstring ext) {
    if (!ext.empty() && ext[0] == L'.') {
        ext.erase(0, 1);
    }
    std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
    return ext;
}

void OrganizeFile(const fs::path& fullFilePath) {
    std::wcout << L"[DETECTED] " << fullFilePath.filename().wstring() << L"\n";

    // Short delay to let browser/OS initialize the file
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    if (!fs::exists(fullFilePath)) {
        std::wcout << L"[CANCELLED] File no longer exists (might be a temporary file).\n";
        return;
    }
    if (fs::is_directory(fullFilePath)) {
        return;
    }

    std::wstring ext = ToLowerNoDot(fullFilePath.extension().wstring());
    if (ext.empty()) return;

    // Allowed file extensions list
    const std::vector<std::wstring> allowedExtensions = {
        L"txt", L"pdf", L"jpg", L"jpeg", L"png", L"zip", L"rar", L"exe", L"mp4", L"docx", L"xlsx", L"ico"
    };

    if (std::find(allowedExtensions.begin(), allowedExtensions.end(), ext) == allowedExtensions.end()) {
        std::wcout << L"[SKIPPED] Unsupported extension: ." << ext << L"\n";
        return;
    }

    fs::path desktop = GetDesktopPath();
    if (desktop.empty()) {
        std::wcerr << L"[ERROR] Could not locate Desktop directory!\n";
        return;
    }

    fs::path targetFolder = desktop / L"SmartDownload" / ext;
    std::wcout << L"[TARGET] " << targetFolder.wstring() << L"\n";

    try {
        if (!fs::exists(targetFolder)) {
            fs::create_directories(targetFolder);
        }

        fs::path targetFilePath = targetFolder / fullFilePath.filename();

        // Prevent overwriting by appending (1), (2), etc. if file exists
        int counter = 1;
        while (fs::exists(targetFilePath)) {
            std::wstring newName = fullFilePath.stem().wstring() + L" (" + std::to_wstring(counter) + L")" + fullFilePath.extension().wstring();
            targetFilePath = targetFolder / newName;
            counter++;
        }

        // Wait up to 30 seconds for the download/lock to finish
        bool moved = false;
        for (int i = 0; i < 60; ++i) {
            std::error_code ec;
            fs::rename(fullFilePath, targetFilePath, ec);
            if (!ec) {
                moved = true;
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }

        if (moved) {
            std::wcout << L"[SUCCESS] Moved -> " << targetFilePath.wstring() << L"\n";
        } else {
            std::wcerr << L"[ERROR] Failed to move file (locked by another process): " << fullFilePath.filename().wstring() << L"\n";
        }

    } catch (const std::exception& e) {
        std::cerr << "[EXCEPTION] " << e.what() << "\n";
    }
}
