#include <ntddk.h>

VOID UnloadDriver(PDRIVER_OBJECT DriverObject)
{
	UNICODE_STRING SymLink;
	RtlInitUnicodeString(&SymLink, L"\\DosDevices\\MyDriverKernel");
	IoDeleteSymbolicLink(&SymLink);
	IoDeleteDevice(DriverObject->DeviceObject);
}

NTSTATUS CreateCall(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
	UNREFERENCED_PARAMETER(DeviceObject);

	Irp->IoStatus.Status = STATUS_SUCCESS;
	Irp->IoStatus.Information = 0;

	IoCompleteRequest(Irp, IO_NO_INCREMENT);

	return STATUS_SUCCESS;
}

NTSTATUS CloseCall(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
	UNREFERENCED_PARAMETER(DeviceObject);

	Irp->IoStatus.Status = STATUS_SUCCESS;
	Irp->IoStatus.Information = 0;

	IoCompleteRequest(Irp, IO_NO_INCREMENT);

	return STATUS_SUCCESS;
}

NTSTATUS
NTAPI

DriverEntry(
	PDRIVER_OBJECT DriverObject,
	PUNICODE_STRING RegistryPath
) {

	UNICODE_STRING DriverName, SymLink;
	PDEVICE_OBJECT deviceObject;

	UNREFERENCED_PARAMETER(RegistryPath);

	RtlInitUnicodeString(&DriverName, L"\\Device\\MyDriverKernel");
	RtlInitUnicodeString(&SymLink, L"\\DosDevices\\MyDriverKernel");
 
	NTSTATUS Status = IoCreateDevice(DriverObject, 0, &DriverName, FILE_DEVICE_UNKNOWN, FILE_DEVICE_SECURE_OPEN, FALSE, &deviceObject);
	if (!NT_SUCCESS(Status)) { return Status; }

	Status = IoCreateSymbolicLink(&SymLink, &DriverName);

	if (!NT_SUCCESS(Status)) { IoDeleteDevice(deviceObject); return Status; }
	deviceObject->Flags &= ~DO_DEVICE_INITIALIZING;

	DriverObject->MajorFunction[IRP_MJ_CREATE] = CreateCall;
	DriverObject->MajorFunction[IRP_MJ_CLOSE] = CloseCall;

	DriverObject->DriverUnload = UnloadDriver;

	return STATUS_SUCCESS;
}