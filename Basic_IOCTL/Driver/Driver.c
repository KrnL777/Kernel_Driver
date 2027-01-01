#include <ntddk.h>
#include "Shared.h"

#define DEV_NAME L"\\Device\\MeuDriver"
#define SYM_NAME L"\\DosDevices\\MeuDriver"

NTSTATUS CreateClose(PDEVICE_OBJECT dev, PIRP Irp)
{
    UNREFERENCED_PARAMETER(dev);
    Irp->IoStatus.Status = STATUS_SUCCESS;
    Irp->IoStatus.Information = 0;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return STATUS_SUCCESS;
}

NTSTATUS DeviceControl(PDEVICE_OBJECT dev, PIRP Irp)
{
    UNREFERENCED_PARAMETER(dev);
    PIO_STACK_LOCATION sl = IoGetCurrentIrpStackLocation(Irp);
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    ULONG_PTR info = 0;

    switch (sl->Parameters.DeviceIoControl.IoControlCode)
    {
    case IOCTL_SOMA:
    {
        ULONG inLen = sl->Parameters.DeviceIoControl.InputBufferLength;
        ULONG outLen = sl->Parameters.DeviceIoControl.OutputBufferLength;

        if (inLen < 2 * sizeof(int) || outLen < sizeof(int))
        {
            status = STATUS_BUFFER_TOO_SMALL;
            break;
        }

        int* buf = (int*)Irp->AssociatedIrp.SystemBuffer;
        int r = buf[0] + buf[1];
        *buf = r;                
        info = sizeof(int);
        status = STATUS_SUCCESS;
        break;
    }
    }

    Irp->IoStatus.Status = status;
    Irp->IoStatus.Information = info;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return status;
}

void Unload(PDRIVER_OBJECT drv)
{
    UNICODE_STRING sym = RTL_CONSTANT_STRING(SYM_NAME);
    IoDeleteSymbolicLink(&sym);
    IoDeleteDevice(drv->DeviceObject);
}

NTSTATUS DriverEntry(PDRIVER_OBJECT drv, PUNICODE_STRING reg)
{
    UNREFERENCED_PARAMETER(reg);
    UNICODE_STRING dev = RTL_CONSTANT_STRING(DEV_NAME);
    UNICODE_STRING sym = RTL_CONSTANT_STRING(SYM_NAME);
    PDEVICE_OBJECT devObj;

    NTSTATUS st = IoCreateDevice(drv, 0, &dev, FILE_DEVICE_UNKNOWN, FILE_DEVICE_SECURE_OPEN, FALSE, &devObj);
    if (!NT_SUCCESS(st)) return st;

    st = IoCreateSymbolicLink(&sym, &dev);
    if (!NT_SUCCESS(st)) { IoDeleteDevice(devObj); return st; }

    drv->DriverUnload = Unload;
    drv->MajorFunction[IRP_MJ_CREATE] = CreateClose;
    drv->MajorFunction[IRP_MJ_CLOSE] = CreateClose;
    drv->MajorFunction[IRP_MJ_DEVICE_CONTROL] = DeviceControl;
    return STATUS_SUCCESS;
}