#include <iostream>
#include <thread>  
#include <string>
#include <windows.h>
#include <shlobj.h>
#include "ScanFolder.h"
#include "ManageFile.h"



// Windows'un İndirilenler (Downloads) klasörünün tam yolunu bulan yardımcı fonksiyon
std::wstring GetDownloadsPath() {
    PWSTR path = nullptr;
    // FOLDERID_Downloads ile sistemden İndirilenler yolunu istiyoruz
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Downloads, 0, nullptr, &path))) {
        std::wstring downloadsPath(path);
        CoTaskMemFree(path); // Windows'un ayırdığı belleği temizle
        return downloadsPath;
    }
    return L""; // Bulunamazsa boş döner
}



int main() {

    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(out, &cursorInfo);
    cursorInfo.bVisible = false; // İmleci gizler
    SetConsoleCursorInfo(out, &cursorInfo);


    std::cout << "Program is started!" << std::endl;

    // İndirilenler klasörünün yolunu alıyoruz
    std::wstring downloadsFolder = GetDownloadsPath();

    // Klasör izlemeyi arka planda (ayrı bir thread'de) 'scan' fonksiyonuyla başlatıyoruz
    std::thread watcherThread(WatchDirectory, downloadsFolder);
    
    // Thread'in arka planda bağımsız çalışmasına izin veriyoruz
    watcherThread.detach(); 

    // --- BURADAN İTİBAREN MEVCUT KODLARINIZ ÇALIŞMAYA DEVAM EDER ---
    std::cout << "The main program keep working...\n";
    
    // Örnek olarak programın hemen kapanmaması için bekleme:
    Sleep(INFINITE);  

    return 0;
}