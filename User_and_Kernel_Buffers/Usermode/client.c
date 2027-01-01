#include <windows.h>
#include <winioctl.h>
#include <stdio.h>
#include <string.h>
#include "../Src/shared.h"

static BOOL Test(HANDLE h, const char* name, DWORD code)
{
    const char text[] = "hello from user mode";
    const char expected[] = "USER MODE WAVE";
    MY_BUFFER in = { 0 };
    MY_BUFFER out = { 0 };
    DWORD bytes = 0;

    in.Size = sizeof(text);
    memcpy(in.Data, text, sizeof(text));

    if (!DeviceIoControl(h, code, &in, sizeof(in), &out, sizeof(out), &bytes, NULL))
    {
        printf("[%s] erro %lu\n", name, GetLastError());
        return FALSE;
    }

    BOOL ok = bytes == sizeof(out) && out.Size == sizeof(expected) &&
              memcmp(out.Data, expected, sizeof(expected)) == 0;
    printf("[%s] \"%s\" -> \"%.*s\" %s\n", name, text, (int)sizeof(out.Data), out.Data, ok ? "OK" : "FALHOU");
    return ok;
}

static BOOL TestInvalidSize(HANDLE h, const char* name, DWORD code)
{
    MY_BUFFER in = { 0 };
    MY_BUFFER out = { 0 };
    DWORD bytes = 0;

    in.Size = sizeof(in.Data) + 1;

    BOOL ok = !DeviceIoControl(h, code, &in, sizeof(in), &out, sizeof(out), &bytes, NULL) && GetLastError() == ERROR_INVALID_PARAMETER;
    printf("[%s] Size invalido %s\n", name, ok ? "recusado OK" : "FALHOU");
    return ok;
}

int main(void)
{
    static const struct { const char* name; DWORD code; } tests[] = {
        { "BUFFERED",   IOCTL_MY_BUFFER },
        { "OUT_DIRECT", IOCTL_MY_DIRECT },
        { "NEITHER",    IOCTL_MY_NEITHER },
    };

    HANDLE h = CreateFileW(L"\\\\.\\MyKernelBuffers", GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE)
    {
        printf("CreateFile falhou: %lu (o driver esta carregado?)\n", GetLastError());
        return 1;
    }

    BOOL ok = TRUE;
    for (int i = 0; i < (int)(sizeof(tests) / sizeof(tests[0])); i++)
    {
        if (!Test(h, tests[i].name, tests[i].code)) { ok = FALSE; }
        if (!TestInvalidSize(h, tests[i].name, tests[i].code)) { ok = FALSE; }
    }

    CloseHandle(h);
    return ok ? 0 : 1;
}
