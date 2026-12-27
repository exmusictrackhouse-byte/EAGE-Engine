#include <windows.h>
#include <string_view>
#include "mfc/MfcApp.h"

int RunLegacyScene(HINSTANCE,HINSTANCE,PWSTR,int);
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE previous,PWSTR commandLine,int show) {
    const std::wstring_view options=commandLine?commandLine:L"";
    if(options.find(L"--scene=test")!=std::wstring_view::npos)
        return RunLegacyScene(instance,previous,commandLine,show);
    return eage::mfc::RunGarage(instance,options);
}
