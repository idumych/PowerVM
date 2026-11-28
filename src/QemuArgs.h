// Portable core: no Haiku headers, tested on the host (tests/test_qemuargs.cpp).
#pragma once

#include <string>
#include <vector>

struct MachineConfig {
	std::string name;
	int memoryMB = 2048;
	int cpus = 2;
	std::string disk;	// qcow2 image
	std::string cdrom;	// ISO image, empty for no disc
	bool nvmm = true;
};

// QEMU takes ',' inside an option value as ",,".
std::string QemuEscape(const std::string& value);

// Arguments for qemu-system-x86_64, without argv[0].
std::vector<std::string> QemuArgs(const MachineConfig& machine,
	const std::string& monitorSocket);
