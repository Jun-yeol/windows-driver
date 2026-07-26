#include <ntddk.h>

#define IOCTL_TEST CTL_CODE(FILE_DEVICE_UNKNOWN,0x800,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define IOCTL_TEST2 CTL_CODE(FILE_DEVICE_UNKNOWN, 0x801, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)

typedef struct {
	int a;
}DEVICE_EXTENSION, *PDEVICE_EXTENSION;

extern "C" void DriverUnload(PDRIVER_OBJECT driverobject) {

	UNREFERENCED_PARAMETER(driverobject);

	UNICODE_STRING symboliclink;
	RtlInitUnicodeString(&symboliclink, L"\\??\\tutorialdevicesymboliclink");
	IoDeleteSymbolicLink(&symboliclink);

	KdPrint(("Delete symbolic link\n"));

	PDEVICE_OBJECT currentDevice = driverobject->DeviceObject;
	while (currentDevice) {

		PDEVICE_OBJECT nextDevice = currentDevice->NextDevice;
		IoDeleteDevice(currentDevice);

		currentDevice = nextDevice;
	}

	
	KdPrint(("Delete Device\n"));

	KdPrint(("Driver is unloaded\n"));
	
}

extern "C" NTSTATUS createhandler(PDEVICE_OBJECT , PIRP irp) {

	irp->IoStatus.Status = STATUS_SUCCESS;
	irp->IoStatus.Information = 0;

	PIO_STACK_LOCATION iostacklocation = IoGetCurrentIrpStackLocation(irp);
	KdPrint(("IOSTACKLOCATION: %p\n", iostacklocation));

	IoCompleteRequest(irp, IO_NO_INCREMENT);

	return STATUS_SUCCESS;
}

extern "C" NTSTATUS readhandler(PDEVICE_OBJECT deviceobject, PIRP irp) {

	NTSTATUS status = STATUS_UNSUCCESSFUL;
	ULONG information = 0;

	PIO_STACK_LOCATION iostackLocation = IoGetCurrentIrpStackLocation(irp);

	PVOID inputbuffer = NULL;
	ULONG inputbufferlength = iostackLocation->Parameters.Read.Length;

	if ((deviceobject->Flags & DO_BUFFERED_IO) == DO_BUFFERED_IO) {

		inputbuffer = irp->AssociatedIrp.SystemBuffer;
	}

	if ((deviceobject->Flags & DO_DIRECT_IO) == DO_DIRECT_IO) {

		inputbuffer = MmGetSystemAddressForMdlSafe(irp->MdlAddress, NormalPagePriority);
	}

	if (inputbuffer == NULL) {

		goto completeirp;
	}

	const char* msg = "This is from driver~~\0";

	if (inputbufferlength < strlen(msg) + 1) {

		status = STATUS_BUFFER_TOO_SMALL;
		information = 0; 

		goto completeirp;
	}

	RtlCopyMemory(inputbuffer, msg, strlen(msg) + 1);

	status = STATUS_SUCCESS;
	information = (ULONG)strlen(msg) + 1;
	goto completeirp;

completeirp:
	irp->IoStatus.Status = status;
	irp->IoStatus.Information = information;

	// 스레드의 우선순위를 높이지 않고 그대로 유지
	IoCompleteRequest(irp, IO_NO_INCREMENT); 

	return status;
}

extern "C" NTSTATUS writehandler(PDEVICE_OBJECT deviceobject, PIRP irp) {

	NTSTATUS status = STATUS_UNSUCCESSFUL;
	ULONG information = 0;

	PIO_STACK_LOCATION iostackLocation = IoGetCurrentIrpStackLocation(irp);

	PVOID outputbuffer = NULL;
	ULONG outputbufferlength = iostackLocation->Parameters.Write.Length;
	if ((deviceobject->Flags & DO_BUFFERED_IO) == DO_BUFFERED_IO) {

		outputbuffer = irp->AssociatedIrp.SystemBuffer;
	}

	if ((deviceobject->Flags & DO_BUFFERED_IO) == DO_BUFFERED_IO) {

		outputbuffer = MmGetSystemAddressForMdlSafe(irp->MdlAddress, NormalPagePriority);
	}

	if (outputbuffer == NULL) {

		goto completeirp;
	}

	char buffer[1024] = { 0, };
	if (outputbufferlength > sizeof(buffer)) {

		status = STATUS_BUFFER_TOO_SMALL;
		information = 0;

		goto completeirp;
	}

	RtlCopyMemory(&buffer, outputbuffer, outputbufferlength);

	KdPrint(("user send device: %s", &buffer));

	status = STATUS_SUCCESS;
	information = outputbufferlength;
	goto completeirp;

completeirp:
	irp->IoStatus.Status = status;
	irp->IoStatus.Information = information;

	// 스레드의 우선순위를 높이지 않고 그대로 유지
	IoCompleteRequest(irp, IO_NO_INCREMENT);

	return status;
}

extern "C" NTSTATUS devicecontrolhandler(PDEVICE_OBJECT , PIRP irp) {

	NTSTATUS status = STATUS_UNSUCCESSFUL;
	ULONG information = 0;

	PIO_STACK_LOCATION iostacklocation = IoGetCurrentIrpStackLocation(irp);

	ULONG ioctl = iostacklocation->Parameters.DeviceIoControl.IoControlCode;
	//ULONG inputbufferlength = iostacklocation->Parameters.DeviceIoControl.InputBufferLength;
	ULONG outputbufferlength = iostacklocation->Parameters.DeviceIoControl.OutputBufferLength;

	if (ioctl == IOCTL_TEST) {

		PVOID inputbuffer = irp->AssociatedIrp.SystemBuffer;
		//PVOID outputbuffer = irp->AssociatedIrp.SystemBuffer;

		KdPrint(("User sent us : %s\n", inputbuffer));

		const char* msg = "THIS IS CUSTOM IOCTL HANDLED\0";

		if (strlen(msg) + 1 > outputbufferlength) {
			
			status = STATUS_BUFFER_TOO_SMALL;
			goto completeirp;
		}

		RtlCopyMemory(irp->AssociatedIrp.SystemBuffer, msg, strlen(msg) + 1);

		status = STATUS_SUCCESS;
		information = (ULONG)strlen(msg) + 1;
		goto completeirp;

	}

	if (ioctl == IOCTL_TEST2) {

		// METHOD_OUT_DIRECT
		PVOID inputbuffer = irp->AssociatedIrp.SystemBuffer;
		PVOID outputbuffer = MmGetSystemAddressForMdlSafe(irp->MdlAddress, NormalPagePriority);

		if (inputbuffer == NULL || outputbuffer == NULL) {
			goto completeirp;
		}

		KdPrint(("User sent in inputbuffer: %s\n", inputbuffer));

		const char* msg = "This is message from driver\0";

		if (strlen(msg) + 1 > outputbufferlength) {
			status = STATUS_BUFFER_TOO_SMALL;
			goto completeirp;
		}

		RtlCopyMemory(outputbuffer, msg, strlen(msg) + 1);

		status = STATUS_SUCCESS;
		information = (ULONG)strlen(msg) + 1;
		goto completeirp;
	}

completeirp:
	irp->IoStatus.Status = status;
	irp->IoStatus.Information = information;

	IoCompleteRequest(irp, IO_NO_INCREMENT);

	return status;
}

extern "C" NTSTATUS DriverEntry(PDRIVER_OBJECT driverobject, PUNICODE_STRING registrypath) {

	UNREFERENCED_PARAMETER(registrypath);

	KdPrint(("Hello world from my first driver"));

	driverobject->DriverUnload = DriverUnload;

	driverobject->MajorFunction[IRP_MJ_CREATE] = createhandler;
	driverobject->MajorFunction[IRP_MJ_CLOSE] = createhandler;
	driverobject->MajorFunction[IRP_MJ_READ] = readhandler;
	driverobject->MajorFunction[IRP_MJ_WRITE] = writehandler;
	driverobject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = devicecontrolhandler;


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

	deviceobject->Flags |= DO_DIRECT_IO;
	deviceobject->Flags &= ~DO_DEVICE_INITIALIZING;

	PDEVICE_EXTENSION pde = (PDEVICE_EXTENSION)deviceobject->DeviceExtension;
	pde->a = 7;

	return STATUS_SUCCESS;
}

