#include <ntddk.h>

VOID UnloadDriver(PDRIVER_OBJECT DriverObject)
{
	UNREFERENCED_PARAMETER(DriverObject);
	DbgPrint("Kernel Driver Clean Load and Unload \n");
}

NTSTATUS
NTAPI

DriverEntry(
	PDRIVER_OBJECT     DriverObject,
	PUNICODE_STRING    RegistryPath
) {

	UNREFERENCED_PARAMETER(RegistryPath);
	DriverObject->DriverUnload = UnloadDriver;
	HANDLE Pid = PsGetCurrentProcessId();
	DbgPrint("PID: %lu\n", HandleToULong(Pid));

	return STATUS_SUCCESS;
}