// Portable core: no Haiku headers, tested on the host (tests/test_qemuargs.cpp).
#pragma once

#include <string>
#include <vector>

struct MachineConfig {
	std::string name;
	int memoryMB = 2048;
	int cpus = 2;
	bool nvmm = true;
	std::string chipset = "q35";		// kChipsets
	bool uefi = false;
	std::string firmwareCode;			// UEFI only: read-only code and per-machine
	std::string firmwareVars;			// variables (filled in when starting)
	bool bootFromDisc = false;
	std::string graphics = "std";		// kGraphics
	std::string disk;					// qcow2 image
	std::string diskBus = "ide";		// kDiskBuses
	std::string cdrom;					// ISO image, empty for no disc
	std::string sound = "hda";			// kSoundCards
	std::string audioDriver = "haiku";	// QEMU -audiodev backend
	std::string network = "e1000";		// kNetworks
	bool usbTablet = true;
};

// A choice in the settings window: QEMU's value and what the user sees.
struct Option {
	const char* value;
	const char* label;
};
// Each list ends with { nullptr, nullptr }; the first entry is the default.
extern const Option kChipsets[];
extern const Option kGraphics[];
extern const Option kDiskBuses[];
extern const Option kSoundCards[];
extern const Option kNetworks[];
// The label for value, or value itself if it isn't in the list.
const char* LabelFor(const Option* options, const std::string& value);

// QEMU takes ',' inside an option value as ",,".
std::string QemuEscape(const std::string& value);

// Arguments for qemu-system-x86_64, without argv[0].
std::vector<std::string> QemuArgs(const MachineConfig& machine,
	const std::string& monitorSocket);
