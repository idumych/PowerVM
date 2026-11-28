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


int
main()
{
	assert(QemuEscape("a,b,,c") == "a,,b,,,,c");

	MachineConfig m;
	m.name = "Test";
	m.memoryMB = 4096;
	m.cpus = 3;
	m.disk = "/boot/home/PowerVM/a,b/disk.qcow2";
	std::vector<std::string> a = QemuArgs(m, "/tmp/mon");

	assert(Has(a, "-accel", "nvmm"));
	// nvmm must come before the tcg fallback
	auto nvmm = std::find(a.begin(), a.end(), "nvmm");
	auto tcg = std::find(a.begin(), a.end(), "tcg");
	assert(nvmm < tcg);
	assert(Has(a, "-m", "4096"));
	assert(Has(a, "-smp", "3"));
	assert(Has(a, "-drive", "file=/boot/home/PowerVM/a,,b/disk.qcow2,format=qcow2"));
	assert(Has(a, "-monitor", "unix:/tmp/mon,server,nowait"));
	for (auto& s : a)
		assert(s.find("media=cdrom") == std::string::npos);

	m.nvmm = false;
	m.cdrom = "/boot/home/haiku.iso";
	a = QemuArgs(m, "/tmp/mon");
	assert(!Has(a, "-accel", "nvmm"));
	assert(Has(a, "-accel", "tcg"));
	assert(Has(a, "-drive", "file=/boot/home/haiku.iso,media=cdrom,readonly=on"));

	puts("qemuargs: ok");
	return 0;
}
