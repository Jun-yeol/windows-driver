#include <ntddk.h>

extern "C" void DriverUnload(PDRIVER_OBJECT driverobject) {

	UNREFERENCED_PARAMETER(driverobject);
	KdPrint(("Driver is unloaded\n"));
	
}

extern "C" NTSTATUS DriverEntry(PDRIVER_OBJECT driverobject, PUNICODE_STRING registrypath) {

	UNREFERENCED_PARAMETER(driverobject);

	UNREFERENCED_PARAMETER(registrypath);

	KdPrint(("Hello world from my first driver"));

	driverobject->DriverUnload = DriverUnload;

	return STATUS_SUCCESS;
}

