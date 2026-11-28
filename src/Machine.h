// A virtual machine on disk (~/PowerVM/<name>/) and its QEMU process.
#pragma once

#include <OS.h>
#include <Path.h>
#include <String.h>

#include "QemuArgs.h"

enum {
	MSG_MACHINE_EXITED = 'mExt',	// "name", "status" (exit code)
};

struct Machine {
	MachineConfig	config;
	BPath			dir;
	pid_t			pid = -1;
	BString			monitor;	// QEMU's monitor socket while it runs

	bool			Running() const { return pid >= 0; }
	BPath			LogPath() const;
};

extern const char* kNoQemu;

BPath		MachinesDirectory();
bool		NvmmAvailable();

status_t	LoadMachine(const BPath& dir, Machine& machine);
status_t	SaveMachine(const Machine& machine);
// Makes the folder, settings and an empty disk of diskGiB. error gets QEMU's message.
status_t	CreateMachine(Machine& machine, int diskGiB, BString& error);

// Starts QEMU; when it exits, target gets MSG_MACHINE_EXITED.
status_t	StartMachine(Machine& machine, const BMessenger& target);
// ACPI shutdown request, as a power button press.
status_t	ShutDownMachine(const Machine& machine);
status_t	PowerOffMachine(const Machine& machine);

// The last lines of the machine's QEMU log, for error messages.
BString		LogTail(const Machine& machine, int lines = 6);
