#pragma once

#include <Messenger.h>
#include <Window.h>

#include "Machine.h"

class BCheckBox;
class BFilePanel;
class BTextControl;

// New machine (machine == nullptr) or the settings of an existing one.
class MachineWindow : public BWindow {
public:
						MachineWindow(BWindow* owner, const Machine* machine);
						~MachineWindow() override;
	void				MessageReceived(BMessage* message) override;

private:
	void				Save();

	BMessenger			fOwner;
	Machine				fMachine;
	bool				fNew;
	BTextControl*		fName;
	BTextControl*		fMemory;
	BTextControl*		fProcessors;
	BTextControl*		fDiskSize;
	BTextControl*		fDisc;
	BCheckBox*			fNvmm;
	BFilePanel*			fPanel = nullptr;
	int					fMaxMemoryMB;
	int					fMaxCpus;
};
