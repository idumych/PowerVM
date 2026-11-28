#include "QemuArgs.h"

#include <algorithm>
#include <cassert>
#include <cstdio>


static bool
Has(const std::vector<std::string>& a, const std::string& opt, const std::string& value)
{
	for (size_t i = 0; i + 1 < a.size(); i++) {
		if (a[i] == opt && a[i + 1] == value)
			return true;
	}
	return false;
}


static bool
HasArg(const std::vector<std::string>& a, const std::string& arg)
{
	return std::find(a.begin(), a.end(), arg) != a.end();
}


int
main()
{
	assert(QemuEscape("a,b,,c") == "a,,b,,,,c");
	assert(std::string(LabelFor(kSoundCards, "ac97")) == "Intel AC'97");
	assert(std::string(LabelFor(kSoundCards, "odd")) == "odd");

	// Defaults
	MachineConfig m;
	m.name = "Test";
	m.memoryMB = 4096;
	m.cpus = 3;
	m.disk = "/boot/home/PowerVM/a,b/disk.qcow2";
	std::vector<std::string> a = QemuArgs(m, "/tmp/mon");

	assert(Has(a, "-machine", "q35"));
	assert(Has(a, "-accel", "nvmm"));
	auto nvmm = std::find(a.begin(), a.end(), "nvmm");
	auto tcg = std::find(a.begin(), a.end(), "tcg");
	assert(nvmm < tcg);	// tcg is the fallback
	assert(Has(a, "-m", "4096"));
	assert(Has(a, "-smp", "3"));
	assert(Has(a, "-vga", "std"));
	assert(Has(a, "-drive", "file=/boot/home/PowerVM/a,,b/disk.qcow2,format=qcow2,if=ide"));
	assert(Has(a, "-monitor", "unix:/tmp/mon,server,nowait"));
	assert(Has(a, "-boot", "order=cd"));
	assert(Has(a, "-audiodev", "haiku,id=snd0"));
	assert(Has(a, "-device", "hda-output,audiodev=snd0"));
	assert(Has(a, "-nic", "user,model=e1000"));
	assert(Has(a, "-device", "usb-tablet"));
	for (auto& s : a)
		assert(s.find("media=cdrom") == std::string::npos && s.find("pflash") == std::string::npos);

	// Everything changed
	m.nvmm = false;
	m.chipset = "pc";
	m.uefi = true;
	m.firmwareCode = "/sys/edk2-code.fd";
	m.firmwareVars = "/m/efivars.fd";
	m.bootFromDisc = true;
	m.graphics = "virtio";
	m.diskBus = "nvme";
	m.cdrom = "/boot/home/haiku.iso";
	m.sound = "sb16";
	m.network = "none";
	m.usbTablet = false;
	a = QemuArgs(m, "/tmp/mon");
	assert(!Has(a, "-accel", "nvmm"));
	assert(Has(a, "-accel", "tcg"));
	assert(Has(a, "-machine", "pc"));
	assert(Has(a, "-drive", "if=pflash,format=raw,readonly=on,file=/sys/edk2-code.fd"));
	assert(Has(a, "-drive", "if=pflash,format=raw,file=/m/efivars.fd"));
	assert(Has(a, "-boot", "order=dc"));
	assert(Has(a, "-vga", "virtio"));
	assert(Has(a, "-drive", "file=/boot/home/PowerVM/a,,b/disk.qcow2,format=qcow2,if=none,id=disk0"));
	assert(Has(a, "-device", "nvme,drive=disk0,serial=powervm0"));
	assert(Has(a, "-drive", "file=/boot/home/haiku.iso,media=cdrom,readonly=on"));
	assert(Has(a, "-device", "sb16,audiodev=snd0"));
	assert(Has(a, "-nic", "none"));
	assert(!HasArg(a, "usb-tablet"));

	m.sound = "none";
	m.diskBus = "virtio";
	a = QemuArgs(m, "/tmp/mon");
	assert(!HasArg(a, "-audiodev"));
	assert(Has(a, "-drive", "file=/boot/home/PowerVM/a,,b/disk.qcow2,format=qcow2,if=virtio"));

	puts("qemuargs: ok");
	return 0;
}
