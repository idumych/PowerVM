#include "Machine.h"

#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Messenger.h>

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <unistd.h>

#include <thread>

static const char* kSettingsFile = "machine";
static const char* kDiskFile = "disk.qcow2";
const char* kNoQemu = "QEMU is not installed. Install it in a Terminal with "
	"\"pkgman install qemu\".";


BPath
MachinesDirectory()
{
	BPath path;
	find_directory(B_USER_DIRECTORY, &path);
	path.Append("PowerVM");
	return path;
}


bool
NvmmAvailable()
{
	return access("/dev/misc/nvmm", R_OK | W_OK) == 0;
}


BPath
Machine::LogPath() const
{
	BPath path(dir);
	path.Append("qemu.log");
	return path;
}


status_t
LoadMachine(const BPath& dir, Machine& m)
{
	BPath path(dir);
	path.Append(kSettingsFile);
	BFile file(path.Path(), B_READ_ONLY);
	BMessage settings;
	status_t status = file.InitCheck();
	if (status == B_OK)
		status = settings.Unflatten(&file);
	if (status != B_OK)
		return status;

	m.dir = dir;
	m.config.name = dir.Leaf();
	m.config.memoryMB = settings.GetInt32("memory", 2048);
	m.config.cpus = settings.GetInt32("cpus", 2);
	m.config.cdrom = settings.GetString("cdrom", "");
	m.config.nvmm = settings.GetBool("nvmm", true);
	MachineConfig defaults;
	m.config.chipset = settings.GetString("chipset", defaults.chipset.c_str());
	m.config.uefi = settings.GetBool("uefi", defaults.uefi);
	m.config.bootFromDisc = settings.GetBool("boot disc", defaults.bootFromDisc);
	m.config.graphics = settings.GetString("graphics", defaults.graphics.c_str());
	m.config.diskBus = settings.GetString("disk bus", defaults.diskBus.c_str());
	m.config.sound = settings.GetString("sound", defaults.sound.c_str());
	m.config.network = settings.GetString("network", defaults.network.c_str());
	m.config.usbTablet = settings.GetBool("usb tablet", defaults.usbTablet);
	BPath disk(dir);
	disk.Append(kDiskFile);
	m.config.disk = disk.Path();
	return B_OK;
}


status_t
SaveMachine(const Machine& m)
{
	BMessage settings;
	settings.AddInt32("memory", m.config.memoryMB);
	settings.AddInt32("cpus", m.config.cpus);
	settings.AddString("cdrom", m.config.cdrom.c_str());
	settings.AddBool("nvmm", m.config.nvmm);
	settings.AddString("chipset", m.config.chipset.c_str());
	settings.AddBool("uefi", m.config.uefi);
	settings.AddBool("boot disc", m.config.bootFromDisc);
	settings.AddString("graphics", m.config.graphics.c_str());
	settings.AddString("disk bus", m.config.diskBus.c_str());
	settings.AddString("sound", m.config.sound.c_str());
	settings.AddString("network", m.config.network.c_str());
	settings.AddBool("usb tablet", m.config.usbTablet);

	BPath path(m.dir);
	path.Append(kSettingsFile);
	BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	status_t status = file.InitCheck();
	return status == B_OK ? settings.Flatten(&file) : status;
}


// fork and exec args[0] from the PATH, its output going to logPath.
static pid_t
Spawn(const std::vector<std::string>& args, const char* logPath)
{
	std::vector<char*> argv;
	for (const std::string& arg : args)
		argv.push_back(const_cast<char*>(arg.c_str()));
	argv.push_back(nullptr);

	int log = open(logPath, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (log < 0)
		return -1;
	pid_t pid = fork();
	if (pid == 0) {
		int null = open("/dev/null", O_RDONLY);
		dup2(null, 0);
		dup2(log, 1);
		dup2(log, 2);
		execvp(argv[0], argv.data());
		_exit(127);
	}
	close(log);
	return pid;
}


status_t
CreateMachine(Machine& m, int diskGiB, BString& error)
{
	m.dir = MachinesDirectory();
	m.dir.Append(m.config.name.c_str());
	if (BEntry(m.dir.Path()).Exists()) {
		error = "There is already a machine with this name.";
		return B_FILE_EXISTS;
	}
	status_t status = create_directory(m.dir.Path(), 0755);
	if (status != B_OK) {
		error = strerror(status);
		return status;
	}
	BPath disk(m.dir);
	disk.Append(kDiskFile);
	m.config.disk = disk.Path();

	pid_t pid = Spawn({ "qemu-img", "create", "-q", "-f", "qcow2", m.config.disk,
		std::to_string(diskGiB) + "G" }, m.LogPath().Path());
	int result = -1;
	if (pid >= 0 && waitpid(pid, &result, 0) == pid && WIFEXITED(result)
		&& WEXITSTATUS(result) == 0) {
		return SaveMachine(m);
	}

	error = WIFEXITED(result) && WEXITSTATUS(result) == 127 ? BString(kNoQemu) : LogTail(m);
	unlink(m.LogPath().Path());
	unlink(m.config.disk.c_str());
	rmdir(m.dir.Path());
	return B_ERROR;
}


status_t
StartMachine(Machine& m, const BMessenger& target)
{
	if (m.config.uefi) {
		// QEMU's edk2 firmware; each machine keeps its own copy of the variables.
		BPath data;
		find_directory(B_SYSTEM_DATA_DIRECTORY, &data);
		BPath code(data.Path(), "qemu/edk2-x86_64-code.fd");
		BPath vars(m.dir.Path(), "efivars.fd");
		if (!BEntry(code.Path()).Exists())
			return B_ENTRY_NOT_FOUND;
		if (!BEntry(vars.Path()).Exists()) {
			BFile from(BPath(data.Path(), "qemu/edk2-i386-vars.fd").Path(), B_READ_ONLY);
			BFile to(vars.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_FAIL_IF_EXISTS);
			char buffer[65536];
			ssize_t got;
			status_t status = from.InitCheck() == B_OK ? to.InitCheck() : from.InitCheck();
			while (status == B_OK && (got = from.Read(buffer, sizeof(buffer))) > 0) {
				if (to.Write(buffer, got) != got)
					status = B_IO_ERROR;
			}
			if (status != B_OK) {
				unlink(vars.Path());
				return status;
			}
		}
		m.config.firmwareCode = code.Path();
		m.config.firmwareVars = vars.Path();
	}

	static int32 sCount = 0;
	m.monitor.SetToFormat("/tmp/powervm-%d-%d.monitor", (int)getpid(),
		(int)atomic_add(&sCount, 1));

	std::vector<std::string> args = QemuArgs(m.config, m.monitor.String());
	args.insert(args.begin(), "qemu-system-x86_64");
	pid_t pid = Spawn(args, m.LogPath().Path());
	if (pid < 0)
		return errno;
	m.pid = pid;

	std::string name = m.config.name;
	BString monitor = m.monitor;
	std::thread([pid, name, monitor, target]() {
		int result = 0;
		waitpid(pid, &result, 0);
		unlink(monitor.String());
		BMessage message(MSG_MACHINE_EXITED);
		message.AddString("name", name.c_str());
		message.AddInt32("status", WIFEXITED(result) ? WEXITSTATUS(result) : -1);
		target.SendMessage(&message);
	}).detach();
	return B_OK;
}


status_t
ShutDownMachine(const Machine& m)
{
	int fd = socket(AF_UNIX, SOCK_STREAM, 0);
	if (fd < 0)
		return errno;
	sockaddr_un address = {};
	address.sun_family = AF_UNIX;
	strlcpy(address.sun_path, m.monitor.String(), sizeof(address.sun_path));
	status_t status = B_OK;
	const char command[] = "system_powerdown\n";
	if (connect(fd, (sockaddr*)&address, sizeof(address)) != 0)
		status = errno;
	else if (write(fd, command, sizeof(command) - 1) != sizeof(command) - 1)
		status = errno;
	else {
		// QEMU drops a command whose connection closes before it reads it: wait for
		// the prompt after the command (the banner has the first one), at most 2 s.
		timeval timeout = { 2, 0 };
		setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
		BString reply;
		char buffer[512];
		ssize_t got;
		while (reply.FindFirst("(qemu)", reply.FindFirst("(qemu)") + 1) < 0
			&& (got = read(fd, buffer, sizeof(buffer))) > 0)
			reply.Append(buffer, got);
	}
	close(fd);
	return status;
}


status_t
PowerOffMachine(const Machine& m)
{
	return kill(m.pid, SIGTERM) == 0 ? B_OK : errno;
}


BString
LogTail(const Machine& m, int lines)
{
	BFile file(m.LogPath().Path(), B_READ_ONLY);
	off_t size = 0;
	if (file.GetSize(&size) != B_OK || size == 0)
		return "QEMU gave no reason.";
	// shortcut: reads only the last 4 KiB, enough for a few lines of error.
	off_t start = size > 4096 ? size - 4096 : 0;
	BString text;
	char* buffer = text.LockBuffer(size - start);
	ssize_t got = file.ReadAt(start, buffer, size - start);
	text.UnlockBuffer(got > 0 ? got : 0);
	text.Trim();

	int32 cut = text.Length();
	for (int i = 0; i < lines && cut > 0; i++)
		cut = text.FindLast('\n', cut - 1);
	if (cut > 0)
		text.Remove(0, cut + 1);
	return text;
}
