#include <windows.h>
#include <stdio.h>

int main(void)
{
    // \\.\MyDriverKernel -> \DosDevices\MyDriverKernel -> \Device\MyDriverKernel
    HANDLE h = CreateFileW(L"\\\\.\\MyDriverKernel", GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE)
    {
        printf("CreateFile falhou: %lu (o driver esta carregado?)\n", GetLastError());
        return 1;
    }

    printf("Device aberto pelo symbolic link (IRP_MJ_CREATE)\n");

    if (!CloseHandle(h))
    {
        printf("CloseHandle falhou: %lu\n", GetLastError());
        return 1;
    }

    printf("Handle fechado (IRP_MJ_CLOSE)\n");
    return 0;
}
