#include "MachineWindow.h"

#include <Alert.h>
#include <Button.h>
#include <CheckBox.h>
#include <FilePanel.h>
#include <LayoutBuilder.h>
#include <TextControl.h>

#include "MainWindow.h"

enum {
	MSG_OK = 'ok  ',
	MSG_BROWSE = 'brws',
};


static BTextControl*
NumberField(const char* label, int value)
{
	BString text;
	text << value;
	BTextControl* field = new BTextControl(label, text, nullptr);
	for (uint32 c = 0; c < 256; c++) {
		if (c < '0' || c > '9')
			field->TextView()->DisallowChar(c);
	}
	return field;
}


// The field's number, or -1 when it is empty or outside [min, max].
static int
NumberIn(BTextControl* field, int min, int max)
{
	int value = atoi(field->Text());
	return field->Text()[0] != '\0' && value >= min && value <= max ? value : -1;
}


MachineWindow::MachineWindow(BWindow* owner, const Machine* machine)
	:
	BWindow(BRect(0, 0, 380, 200), machine != nullptr ? "Machine settings" : "New machine",
		B_TITLED_WINDOW, B_NOT_ZOOMABLE | B_NOT_V_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS
			| B_CLOSE_ON_ESCAPE),
	fOwner(owner),
	fNew(machine == nullptr)
{
	if (machine != nullptr) {
		fMachine = *machine;
		BString title;
		title.SetToFormat("%s settings", machine->config.name.c_str());
		SetTitle(title);
	} else
		fMachine.config.nvmm = NvmmAvailable();

	system_info info;
	get_system_info(&info);
	int32 memoryMB = info.max_pages * (B_PAGE_SIZE / 1024) / 1024;

	fName = new BTextControl("Name:", fMachine.config.name.c_str(), nullptr);
	fMaxMemoryMB = memoryMB;
	fMaxCpus = info.cpu_count;
	fMemory = NumberField("Memory (MiB):", fMachine.config.memoryMB);
	fProcessors = NumberField("Processors:", fMachine.config.cpus);
	fDiskSize = NumberField("Hard disk (GiB):", 20);
	fDisc = new BTextControl("Optical disc:", fMachine.config.cdrom.c_str(), nullptr);
	fNvmm = new BCheckBox(NvmmAvailable() ? "Use NVMM hardware acceleration"
		: "Use NVMM hardware acceleration (not available)", nullptr);
	fNvmm->SetValue(fMachine.config.nvmm ? B_CONTROL_ON : B_CONTROL_OFF);
	fNvmm->SetEnabled(NvmmAvailable());

	BButton* ok = new BButton(fNew ? "Create" : "OK", new BMessage(MSG_OK));
	BLayoutBuilder::Grid<>(this, B_USE_DEFAULT_SPACING, B_USE_SMALL_SPACING)
		.SetInsets(B_USE_WINDOW_SPACING)
		.AddTextControl(fName, 0, 0, B_ALIGN_LEFT, 1, 2)
		.AddTextControl(fMemory, 0, 1, B_ALIGN_LEFT, 1, 2)
		.AddTextControl(fProcessors, 0, 2, B_ALIGN_LEFT, 1, 2)
		.AddTextControl(fDiskSize, 0, 3, B_ALIGN_LEFT, 1, 2)
		.AddTextControl(fDisc, 0, 4)
		.Add(new BButton("Browse" B_UTF8_ELLIPSIS, new BMessage(MSG_BROWSE)), 2, 4)
		.Add(fNvmm, 0, 5, 3)
		.AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING, 0, 6, 3)
			.SetInsets(0, B_USE_DEFAULT_SPACING, 0, 0)
			.AddGlue()
			.Add(new BButton("Cancel", new BMessage(B_QUIT_REQUESTED)))
			.Add(ok)
		.End();

	if (!fNew) {
		// Renaming and resizing the disk are not supported.
		fName->SetEnabled(false);
		fDiskSize->SetEnabled(false);
		fDiskSize->SetText("");
	}
	// Returns the item AddTextControl made, so the path gets room.
	fDisc->CreateTextViewLayoutItem()->SetExplicitMinSize(
		BSize(be_plain_font->StringWidth("/boot/home/Desktop/haiku-r1.iso"), B_SIZE_UNSET));
	SetDefaultButton(ok);
	(fNew ? (BView*)fName : (BView*)fMemory)->MakeFocus();
	CenterIn(owner->Frame());
}


MachineWindow::~MachineWindow()
{
	delete fPanel;
}


void
MachineWindow::Save()
{
	BString name = fName->Text();
	name.Trim();
	if (fNew && (name.IsEmpty() || name.FindFirst('/') >= 0 || name == "." || name == "..")) {
		(new BAlert("PowerVM", "Give the machine a name without \"/\".", "OK"))->Go();
		return;
	}
	int memory = NumberIn(fMemory, 16, fMaxMemoryMB);
	int cpus = NumberIn(fProcessors, 1, fMaxCpus);
	int disk = fNew ? NumberIn(fDiskSize, 1, 65536) : 0;
	if (memory < 0 || cpus < 0 || disk < 0) {
		BString text;
		text.SetToFormat("Memory must be 16 to %d MiB, processors 1 to %d, and the "
			"hard disk at least 1 GiB.", fMaxMemoryMB, fMaxCpus);
		(new BAlert("PowerVM", text, "OK"))->Go();
		return;
	}
	fMachine.config.name = name.String();
	fMachine.config.memoryMB = memory;
	fMachine.config.cpus = cpus;
	BString disc = fDisc->Text();
	fMachine.config.cdrom = disc.Trim().String();
	fMachine.config.nvmm = fNvmm->Value() == B_CONTROL_ON;

	BString error;
	status_t status = fNew ? CreateMachine(fMachine, disk, error)
		: SaveMachine(fMachine);
	if (status != B_OK) {
		BString text("Could not save the machine:\n\n");
		text << (error.IsEmpty() ? BString(strerror(status)) : error);
		(new BAlert("PowerVM", text, "OK", nullptr, nullptr, B_WIDTH_AS_USUAL,
			B_STOP_ALERT))->Go();
		return;
	}
	BMessage saved(MSG_MACHINE_SAVED);
	saved.AddString("name", fMachine.config.name.c_str());
	fOwner.SendMessage(&saved);
	Quit();
}


void
MachineWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case MSG_OK:
			Save();
			break;
		case MSG_BROWSE:
			if (fPanel == nullptr) {
				fPanel = new BFilePanel(B_OPEN_PANEL, new BMessenger(this), nullptr,
					B_FILE_NODE, false);
			}
			fPanel->Show();
			break;
		case B_REFS_RECEIVED:
		{
			entry_ref ref;
			if (message->FindRef("refs", &ref) == B_OK)
				fDisc->SetText(BPath(&ref).Path());
			break;
		}
		default:
			BWindow::MessageReceived(message);
	}
}
