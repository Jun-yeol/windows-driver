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

	IoDeleteDevice(driverobject->DeviceObject);
	KdPrint(("Delete Device\n"));

	KdPrint(("Driver is unloaded\n"));
	
}

extern "C" NTSTATUS DriverEntry(PDRIVER_OBJECT driverobject, PUNICODE_STRING registrypath) {

	UNREFERENCED_PARAMETER(driverobject);

	UNREFERENCED_PARAMETER(registrypath);

	KdPrint(("Hello world from my first driver"));

	driverobject->DriverUnload = DriverUnload;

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

	return STATUS_SUCCESS;
}

