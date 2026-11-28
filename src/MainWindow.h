#pragma once

#include <Window.h>

#include <vector>

#include "Machine.h"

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

class MainWindow : public BWindow {
public:
						MainWindow();
	void				MessageReceived(BMessage* message) override;
	bool				QuitRequested() override;

private:
	void				Reload(const char* select = nullptr);
	Machine*			Selected();
	Machine*			Find(const char* name);
	void				Update();
	void				MoveToTrash(Machine& machine);

	std::vector<Machine> fMachines;
	BListView*			fList;
	BStringView*		fMemory;
	BStringView*		fProcessors;
	BStringView*		fDisc;
	BStringView*		fAcceleration;
	BStringView*		fState;
	BButton*			fSettingsButton;
	BButton*			fStartButton;
	BButton*			fShutDownButton;
	BMenuItem*			fStartItem;
	BMenuItem*			fShutDownItem;
	BMenuItem*			fPowerOffItem;
	BMenuItem*			fSettingsItem;
	BMenuItem*			fTrashItem;
};
