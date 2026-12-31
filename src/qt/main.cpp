// Copyright (c) 2014-2025 The DigiByte Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
#include <qt/digibyte.h>

#include <common/url.h>
#include <compat/compat.h>
#include <util/translation.h>

#include <QCoreApplication>

#include <functional>
#include <string>

#if defined(_WIN32) && defined(__GNUC__)
#include <windows.h>

// MinGW's static winpthreads initialize this pointer from a normal global
// constructor. Some Qt static initializers read the clock before that, causing
// a startup crash. Initialize it before the normal constructors run.
// Define the pointer here so older winpthreads that do not export it still link.
void (*_pthread_get_system_time_best_as_file_time)(LPFILETIME) = nullptr;
__attribute__((constructor(101))) static void Dgb2EarlyWinpthreadInit()
{
    HMODULE kernel = GetModuleHandleA("kernel32.dll");
    if (kernel) {
        _pthread_get_system_time_best_as_file_time =
            reinterpret_cast<void (*)(LPFILETIME)>(reinterpret_cast<void*>(GetProcAddress(kernel, "GetSystemTimePreciseAsFileTime")));
    }
    if (!_pthread_get_system_time_best_as_file_time) {
        _pthread_get_system_time_best_as_file_time = GetSystemTimeAsFileTime;
    }
}
#endif

/** Translate string to current locale using Qt. */
extern const std::function<std::string(const char*)> G_TRANSLATION_FUN = [](const char* psz) {
    return QCoreApplication::translate("digibyte-core", psz).toStdString();
};
UrlDecodeFn* const URL_DECODE = urlDecode;

MAIN_FUNCTION
{
    return GuiMain(argc, argv);
}
