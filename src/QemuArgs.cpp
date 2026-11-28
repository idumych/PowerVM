#include "QemuArgs.h"


const Option kChipsets[] = {
	{ "q35", "Q35 (modern, PCI Express)" },
	{ "pc", "i440FX (older systems)" },
	{ nullptr, nullptr }
};

const Option kGraphics[] = {
	{ "std", "Standard VGA" },
	{ "virtio", "VirtIO GPU" },
	{ "vmware", "VMware SVGA II" },
	{ "cirrus", "Cirrus Logic GD5446" },
	{ nullptr, nullptr }
};

const Option kDiskBuses[] = {
	{ "ide", "IDE / SATA" },
	{ "virtio", "VirtIO" },
	{ "nvme", "NVMe" },
	{ nullptr, nullptr }
};

const Option kSoundCards[] = {
	{ "hda", "Intel HD Audio" },
	{ "ac97", "Intel AC'97" },
	{ "sb16", "Sound Blaster 16" },
	{ "none", "None" },
	{ nullptr, nullptr }
};

const Option kNetworks[] = {
	{ "e1000", "Intel PRO/1000 (82540EM)" },
	{ "e1000e", "Intel 82574L" },
	{ "rtl8139", "Realtek RTL8139" },
	{ "virtio-net-pci", "VirtIO" },
	{ "none", "Not connected" },
	{ nullptr, nullptr }
};


const char*
LabelFor(const Option* options, const std::string& value)
{
	for (; options->value != nullptr; options++) {
		if (value == options->value)
			return options->label;
	}
	return value.c_str();
}


std::string
QemuEscape(const std::string& value)
{
	std::string out;
	for (char c : value) {
		out += c;
		if (c == ',')
			out += ',';
	}
	return out;
}


std::vector<std::string>
QemuArgs(const MachineConfig& m, const std::string& monitorSocket)
{
	std::vector<std::string> args = { "-name", m.name, "-machine", m.chipset };
	// QEMU tries the accelerators in order, so without NVMM it falls back to TCG.
	if (m.nvmm)
		args.insert(args.end(), { "-accel", "nvmm" });
	args.insert(args.end(), {
		"-accel", "tcg",
		"-m", std::to_string(m.memoryMB),
		"-smp", std::to_string(m.cpus),
		"-vga", m.graphics,
		"-monitor", "unix:" + QemuEscape(monitorSocket) + ",server,nowait",
	});

	if (m.uefi) {
		args.insert(args.end(), {
			"-drive", "if=pflash,format=raw,readonly=on,file=" + QemuEscape(m.firmwareCode),
			"-drive", "if=pflash,format=raw,file=" + QemuEscape(m.firmwareVars) });
	}

	std::string disk = "file=" + QemuEscape(m.disk) + ",format=qcow2";
	if (m.diskBus == "nvme") {
		args.insert(args.end(), { "-drive", disk + ",if=none,id=disk0",
			"-device", "nvme,drive=disk0,serial=powervm0" });
	} else
		args.insert(args.end(), { "-drive", disk + ",if=" + m.diskBus });
	if (!m.cdrom.empty()) {
		args.insert(args.end(), {
			"-drive", "file=" + QemuEscape(m.cdrom) + ",media=cdrom,readonly=on" });
	}
	// The other device is the fallback: an empty disk falls through to the CD.
	args.insert(args.end(), { "-boot", m.bootFromDisc ? "order=dc" : "order=cd" });

	if (m.sound != "none") {
		// Output only: QEMU's Haiku audio backend cannot record.
		args.insert(args.end(), { "-audiodev", m.audioDriver + ",id=snd0" });
		if (m.sound == "hda") {
			args.insert(args.end(), { "-device", "intel-hda",
				"-device", "hda-output,audiodev=snd0" });
		} else {
			args.insert(args.end(), { "-device",
				std::string(m.sound == "ac97" ? "AC97" : "sb16") + ",audiodev=snd0" });
		}
	}

	if (m.network == "none")
		args.insert(args.end(), { "-nic", "none" });
	else
		args.insert(args.end(), { "-nic", "user,model=" + m.network });

	if (m.usbTablet)
		args.insert(args.end(), { "-usb", "-device", "usb-tablet" });
	return args;
}
