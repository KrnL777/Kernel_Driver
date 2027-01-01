#include <ntddk.h>
#include "shared.h"

VOID UnloadDriver(PDRIVER_OBJECT DriverObject)
{
    UNICODE_STRING SymbolicLink;
    RtlInitUnicodeString(&SymbolicLink, L"\\DosDevices\\MyKernelBuffers");
    IoDeleteSymbolicLink(&SymbolicLink);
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

static NTSTATUS ProcessBuffer(const MY_BUFFER* In, PMY_BUFFER Out)
{
    ULONG size = In->Size;
    if (size > sizeof(In->Data)) { return STATUS_INVALID_PARAMETER; }

    for (ULONG i = 0; i < size; i++)
    {
        CHAR c = In->Data[i];
        Out->Data[i] = (c >= 'a' && c <= 'z') ? (CHAR)(c - 'a' + 'A') : c;
    }

    RtlZeroMemory(Out->Data + size, sizeof(Out->Data) - size);
    Out->Size = size;
    return STATUS_SUCCESS;
}

static NTSTATUS HandleBuffered(PIRP Irp)
{
    PMY_BUFFER buf = (PMY_BUFFER)Irp->AssociatedIrp.SystemBuffer;
    return ProcessBuffer(buf, buf);
}

static NTSTATUS HandleDirect(PIRP Irp)
{
    PMY_BUFFER in = (PMY_BUFFER)Irp->AssociatedIrp.SystemBuffer;
    PMY_BUFFER out = (PMY_BUFFER)MmGetSystemAddressForMdlSafe(
        Irp->MdlAddress, NormalPagePriority | MdlMappingNoExecute);

    if (out == NULL) { return STATUS_INSUFFICIENT_RESOURCES; }
    return ProcessBuffer(in, out);
}

static NTSTATUS HandleNeither(PIRP Irp, PIO_STACK_LOCATION Stack)
{
    PVOID userIn = Stack->Parameters.DeviceIoControl.Type3InputBuffer;
    PVOID userOut = Irp->UserBuffer;
    MY_BUFFER local;
    NTSTATUS status;

    __try
    {
        ProbeForRead(userIn, sizeof(MY_BUFFER), __alignof(MY_BUFFER));
        RtlCopyMemory(&local, userIn, sizeof(local));
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return GetExceptionCode();
    }

    status = ProcessBuffer(&local, &local);
    if (!NT_SUCCESS(status)) { return status; }

    __try
    {
        ProbeForWrite(userOut, sizeof(MY_BUFFER), __alignof(MY_BUFFER));
        RtlCopyMemory(userOut, &local, sizeof(local));
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return GetExceptionCode();
    }

    return STATUS_SUCCESS;
}

NTSTATUS DeviceControlCall(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
    UNREFERENCED_PARAMETER(DeviceObject);

    PIO_STACK_LOCATION stack = IoGetCurrentIrpStackLocation(Irp);
    ULONG inLen = stack->Parameters.DeviceIoControl.InputBufferLength;
    ULONG outLen = stack->Parameters.DeviceIoControl.OutputBufferLength;

    NTSTATUS status;

    if (inLen < sizeof(MY_BUFFER) || outLen < sizeof(MY_BUFFER))
    {
        status = STATUS_BUFFER_TOO_SMALL;
    }
    else
    {
        switch (stack->Parameters.DeviceIoControl.IoControlCode)
        {
        case IOCTL_MY_BUFFER:  status = HandleBuffered(Irp); break;
        case IOCTL_MY_DIRECT:  status = HandleDirect(Irp); break;
        case IOCTL_MY_NEITHER: status = HandleNeither(Irp, stack); break;
        default:               status = STATUS_INVALID_DEVICE_REQUEST; break;
        }
    }

    Irp->IoStatus.Status = status;
    Irp->IoStatus.Information = NT_SUCCESS(status) ? sizeof(MY_BUFFER) : 0;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return status;
}

NTSTATUS
NTAPI

DriverEntry(
    PDRIVER_OBJECT DriverObject,
    PUNICODE_STRING RegistryPath
) {
    UNICODE_STRING SymbolicLink, DeviceName;
    PDEVICE_OBJECT deviceObject;

    UNREFERENCED_PARAMETER(RegistryPath);

    RtlInitUnicodeString(&DeviceName, L"\\Device\\MyKernelBuffers");
    RtlInitUnicodeString(&SymbolicLink, L"\\DosDevices\\MyKernelBuffers");

    NTSTATUS Status = IoCreateDevice(DriverObject, 0, &DeviceName, FILE_DEVICE_UNKNOWN, FILE_DEVICE_SECURE_OPEN, FALSE, &deviceObject);
    if (!NT_SUCCESS(Status)) { return Status; }

    Status = IoCreateSymbolicLink(&SymbolicLink, &DeviceName);
    if (!NT_SUCCESS(Status)) { IoDeleteDevice(deviceObject); return Status; }

    DriverObject->MajorFunction[IRP_MJ_CREATE] = CreateCall;
    DriverObject->MajorFunction[IRP_MJ_CLOSE] = CloseCall;
    DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = DeviceControlCall;

    DriverObject->DriverUnload = UnloadDriver;

    return STATUS_SUCCESS;
} 