#pragma once

#include <Window.h>

#include <vector>

#include "Machine.h"

class BBitmap;
class BBox;
class BButton;
class BListView;
class BMenuItem;
class BStringView;

enum {
	MSG_NEW = 'new ',
	MSG_SETTINGS = 'sets',
	MSG_START = 'strt',
	MSG_SHUT_DOWN = 'shut',
	MSG_POWER_OFF = 'poff',
	MSG_TRASH = 'tras',
	MSG_SELECTED = 'sel ',
	MSG_MACHINE_SAVED = 'msav',	// "name"
};

// The rows of the details pane.
enum {
	ROW_MEMORY, ROW_PROCESSORS, ROW_CHIPSET, ROW_FIRMWARE, ROW_BOOT, ROW_ACCELERATION,
	ROW_GRAPHICS, ROW_DISK, ROW_DISC, ROW_SOUND, ROW_NETWORK, ROW_COUNT
};

class MainWindow : public BWindow {
public:
						MainWindow();
						~MainWindow() override;
	void				MessageReceived(BMessage* message) override;
	bool				QuitRequested() override;

private:
	BBox*				Section(const char* title, int first, int last);
	void				Reload(const char* select = nullptr);
	Machine*			Selected();
	Machine*			Find(const char* name);
	void				Update();
	void				MoveToTrash(Machine& machine);

	std::vector<Machine> fMachines;
	BBitmap*			fMachineIcon;
	BListView*			fList;
	BStringView*		fTitle;
	BStringView*		fSubtitle;
	std::vector<BBox*>	fSections;
	BStringView*		fValues[ROW_COUNT];
	BButton*			fSettingsButton;
	BButton*			fStartButton;
	BButton*			fShutDownButton;
	BMenuItem*			fStartItem;
	BMenuItem*			fShutDownItem;
	BMenuItem*			fPowerOffItem;
	BMenuItem*			fSettingsItem;
	BMenuItem*			fTrashItem;
};
