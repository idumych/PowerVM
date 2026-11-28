#include "QemuArgs.h"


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
	std::vector<std::string> args = { "-name", m.name, "-machine", "q35" };
	// QEMU tries the accelerators in order, so without NVMM it falls back to TCG.
	if (m.nvmm)
		args.insert(args.end(), { "-accel", "nvmm" });
	args.insert(args.end(), {
		"-accel", "tcg",
		"-m", std::to_string(m.memoryMB),
		"-smp", std::to_string(m.cpus),
		"-drive", "file=" + QemuEscape(m.disk) + ",format=qcow2",
		"-usb", "-device", "usb-tablet",
		"-monitor", "unix:" + QemuEscape(monitorSocket) + ",server,nowait",
	});
	if (!m.cdrom.empty()) {
		args.insert(args.end(), {
			"-drive", "file=" + QemuEscape(m.cdrom) + ",media=cdrom,readonly=on" });
	}
	// Hard disk first: an empty disk falls through to the CD, an installed one boots.
	args.insert(args.end(), { "-boot", "order=cd" });
	return args;
}
