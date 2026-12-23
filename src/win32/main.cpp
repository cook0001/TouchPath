#include "win32/app.hpp"
#include "win32/com_ptr.hpp"

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE /*prev*/, PWSTR /*cmd_line*/, int /*show*/) {
    HANDLE mutex = CreateMutexW(nullptr, TRUE, L"Local\\TouchPath_SingleInstance");
    if (mutex != nullptr && GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(mutex);
        return 0;
    }

    touchpath::win32::App app;
    const int exit_code = app.Run(instance);

    if (mutex != nullptr) {
        ReleaseMutex(mutex);
        CloseHandle(mutex);
    }
    return exit_code;
}
