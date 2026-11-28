#pragma once

#include <Messenger.h>
#include <Window.h>

#include "Machine.h"

class BCheckBox;
class BFilePanel;
class BMenuField;
class BTextControl;
class ValueSlider;

// New machine (machine == nullptr) or the settings of an existing one.
class MachineWindow : public BWindow {
public:
						MachineWindow(BWindow* owner, const Machine* machine);
						~MachineWindow() override;
	void				MessageReceived(BMessage* message) override;

private:
	BView*				SystemTab();
	BView*				DisplayTab();
	BView*				StorageTab();
	BView*				AudioTab();
	BView*				NetworkTab();
	void				Save();

	BMessenger			fOwner;
	Machine				fMachine;
	bool				fNew;
	BTextControl*		fName;
	ValueSlider*		fMemory;
	ValueSlider*		fProcessors;
	BMenuField*			fChipset;
	BMenuField*			fFirmware;
	BMenuField*			fBoot;
	BCheckBox*			fNvmm;
	BCheckBox*			fUsbTablet;
	BMenuField*			fGraphics;
	BMenuField*			fDiskBus;
	BTextControl*		fDiskSize;
	BTextControl*		fDisc;
	BMenuField*			fSound;
	BMenuField*			fNetwork;
	BFilePanel*			fPanel = nullptr;
};
