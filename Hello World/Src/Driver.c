#include <ntddk.h>

NTSTATUS
NTAPI

DriverEntry(
	PDRIVER_OBJECT     DriverObject,
	PUNICODE_STRING    RegistryPath
) {

	NTSTATUS Status = STATUS_SUCCESS;

	UNREFERENCED_PARAMETER(DriverObject);
	UNREFERENCED_PARAMETER(RegistryPath);

	DbgPrint("Hello Word Kernel Driver !\n");

	return Status;
}