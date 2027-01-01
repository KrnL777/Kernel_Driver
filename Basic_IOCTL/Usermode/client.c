#include <windows.h>
#include <winioctl.h>
#include <stdio.h>
#include "shared.h"

int main(void)
{
    HANDLE h = CreateFileW(L"\\\\.\\MeuDriver", GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);

    if (h == INVALID_HANDLE_VALUE) { return 1; }

    int in[2] = { 5, 7 };
    int out = 0;
    DWORD n = 0;

    BOOL ok = DeviceIoControl(h, IOCTL_SOMA, in, sizeof(in), &out, sizeof(out), &n, NULL);
    if (ok) { printf("%d\n", out); }          

    CloseHandle(h);
    return 0;
}