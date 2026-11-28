#include <private/interface/AboutWindow.h>	// public only after R1/beta6
#include <Application.h>
#include <Directory.h>

#include "MainWindow.h"

static const char* kSignature = "application/x-vnd.idumych-PowerVM";


class App : public BApplication {
public:
	App() : BApplication(kSignature) {}

	void ReadyToRun() override
	{
		create_directory(MachinesDirectory().Path(), 0755);
		(new MainWindow())->Show();
	}

	void AboutRequested() override
	{
		BAboutWindow* about = new BAboutWindow("PowerVM", kSignature);
		about->AddDescription("Virtual machines in QEMU, with NVMM hardware acceleration.");
		about->AddCopyright(2026, "the PowerVM authors");
		about->Show();
	}
};


int
main()
{
	App().Run();
	return 0;
}
