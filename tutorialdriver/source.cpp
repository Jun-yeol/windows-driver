#include <ntddk.h>

typedef struct {
	int a;
}DEVICE_EXTENSION, *PDEVICE_EXTENSION;

extern "C" void DriverUnload(PDRIVER_OBJECT driverobject) {

	UNREFERENCED_PARAMETER(driverobject);

	UNICODE_STRING symboliclink;
	RtlInitUnicodeString(&symboliclink, L"\\??\\tutorialdevicesymboliclink");
	IoDeleteSymbolicLink(&symboliclink);

	KdPrint(("Delete symbolic link\n"));

	PDEVICE_OBJECT firstdeviceobject = driverobject->DeviceObject;

	while (firstdeviceobject->NextDevice) {

		PDEVICE_OBJECT temp = firstdeviceobject->NextDevice;
		IoDeleteDevice(firstdeviceobject);

		firstdeviceobject = temp;
	}

	
	KdPrint(("Delete Device\n"));

	KdPrint(("Driver is unloaded\n"));
	
}

#pragma optimize("", off)
extern "C" NTSTATUS createhandler(PDEVICE_OBJECT, PIRP irp) {

	irp->IoStatus.Status = STATUS_SUCCESS;
	irp->IoStatus.Information = 0;

	IoCompleteRequest(irp, IO_NO_INCREMENT);

	return STATUS_SUCCESS;
}

extern "C" NTSTATUS DriverEntry(PDRIVER_OBJECT driverobject, PUNICODE_STRING registrypath) {

	UNREFERENCED_PARAMETER(driverobject);

	UNREFERENCED_PARAMETER(registrypath);

	KdPrint(("Hello world from my first driver"));

	driverobject->DriverUnload = DriverUnload;

	driverobject->MajorFunction[IRP_MJ_CREATE] = createhandler;
	driverobject->MajorFunction[IRP_MJ_CLOSE] = createhandler;

	UNICODE_STRING devicename;
	RtlInitUnicodeString(&devicename, L"\\Device\\tutorialdevice");

	PDEVICE_OBJECT deviceobject;
	NTSTATUS res = IoCreateDevice(driverobject, sizeof(DEVICE_EXTENSION),
			&devicename, FILE_DEVICE_UNKNOWN, 0, false, &deviceobject);

	if (NT_SUCCESS(res)) {
		// device has been created

		UNICODE_STRING symboliclink;
		RtlInitUnicodeString(&symboliclink, L"\\??\\tutorialdevicesymboliclink");

		res = IoCreateSymbolicLink(&symboliclink, &devicename);

		if (!NT_SUCCESS(res)) {
			IoDeleteDevice(deviceobject);
			return STATUS_UNSUCCESSFUL;
		}
	}
	else {
		return STATUS_UNSUCCESSFUL;
	}

	PDEVICE_EXTENSION pde = (PDEVICE_EXTENSION)deviceobject->DeviceExtension;
	pde->a = 7;

	return STATUS_SUCCESS;
}

