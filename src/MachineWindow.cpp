#include "MachineWindow.h"

#include <Alert.h>
#include <Button.h>
#include <CheckBox.h>
#include <FilePanel.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <Slider.h>
#include <StringView.h>
#include <TabView.h>
#include <TextControl.h>

#include "MainWindow.h"

enum {
	MSG_OK = 'ok  ',
	MSG_BROWSE = 'brws',
	MSG_EJECT = 'ejct',
};

static const Option kFirmwares[] = {
	{ "bios", "BIOS" },
	{ "uefi", "UEFI" },
	{ nullptr, nullptr }
};

static const Option kBootOrders[] = {
	{ "disk", "Hard disk, then optical disc" },
	{ "disc", "Optical disc, then hard disk" },
	{ nullptr, nullptr }
};


// A slider that shows its value, in steps of scale ("MiB" values become GiB when even).
class ValueSlider : public BSlider {
public:
	ValueSlider(const char* name, int32 min, int32 max, int32 scale, bool memory)
		:
		BSlider(name, nullptr, nullptr, min, max, B_HORIZONTAL),
		fScale(scale),
		fMemory(memory)
	{
		SetHashMarks(B_HASH_MARKS_BOTTOM);
		SetHashMarkCount(std::min(max - min + 1, (int32)9));
		SetLimitLabels(Format(min * scale), Format(max * scale));
		SetModificationMessage(new BMessage('slid'));
	}

	const char* UpdateText() const override
	{
		fText = Format(Value() * fScale);
		return fText.String();
	}

	int32 Scaled() const { return Value() * fScale; }

private:
	BString Format(int32 value) const
	{
		BString text;
		if (!fMemory)
			text << value;
		else if (value >= 1024 && value % 1024 == 0)
			text.SetToFormat("%d GiB", (int)value / 1024);
		else
			text.SetToFormat("%d MiB", (int)value);
		return text;
	}

	int32			fScale;
	bool			fMemory;
	mutable BString	fText;
};


static BMenuField*
OptionField(const char* label, const Option* options, const std::string& current)
{
	BPopUpMenu* menu = new BPopUpMenu("");
	for (const Option* option = options; option->value != nullptr; option++) {
		BMenuItem* item = new BMenuItem(option->label, nullptr);
		item->SetMarked(current == option->value);
		menu->AddItem(item);
	}
	if (menu->FindMarked() == nullptr)
		menu->ItemAt(0)->SetMarked(true);
	return new BMenuField(label, menu);
}


static std::string
Chosen(BMenuField* field, const Option* options)
{
	return options[field->Menu()->IndexOf(field->Menu()->FindMarked())].value;
}


static BStringView*
Note(const char* text)
{
	BStringView* note = new BStringView(nullptr, text);
	BFont font(be_plain_font);
	font.SetSize(font.Size() * 0.9f);
	note->SetFont(&font);
	note->SetHighUIColor(B_PANEL_TEXT_COLOR, B_LIGHTEN_1_TINT);
	return note;
}


static BView*
Tab(const char* name)
{
	BView* view = new BView(name, 0);
	view->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	return view;
}


MachineWindow::MachineWindow(BWindow* owner, const Machine* machine)
	:
	BWindow(BRect(0, 0, 480, 300), "New machine", B_TITLED_WINDOW,
		B_NOT_ZOOMABLE | B_NOT_V_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE),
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

	BTabView* tabs = new BTabView("tabs", B_WIDTH_FROM_LABEL);
	tabs->SetBorder(B_NO_BORDER);
	tabs->AddTab(SystemTab());
	tabs->AddTab(DisplayTab());
	tabs->AddTab(StorageTab());
	tabs->AddTab(AudioTab());
	tabs->AddTab(NetworkTab());

	BButton* ok = new BButton(fNew ? "Create" : "OK", new BMessage(MSG_OK));
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.AddStrut(B_USE_SMALL_SPACING)
		.Add(tabs)
		.AddGroup(B_HORIZONTAL)
			.SetInsets(B_USE_WINDOW_SPACING)
			.AddGlue()
			.Add(new BButton("Cancel", new BMessage(B_QUIT_REQUESTED)))
			.Add(ok)
		.End();

	SetDefaultButton(ok);
	(fNew ? (BView*)fName : (BView*)fMemory)->MakeFocus();
	CenterIn(owner->Frame());
}


MachineWindow::~MachineWindow()
{
	delete fPanel;
}


BView*
MachineWindow::SystemTab()
{
	const MachineConfig& c = fMachine.config;
	system_info info;
	get_system_info(&info);
	int32 memoryMB = info.max_pages * (B_PAGE_SIZE / 1024) / 1024;

	fName = new BTextControl("Name:", c.name.c_str(), nullptr);
	fName->SetEnabled(fNew);	// renaming is not supported
	// shortcut: memory moves in 128 MiB steps, so odd sizes are rounded; fine for VMs.
	fMemory = new ValueSlider("memory", 1, std::max(memoryMB / 128, (int32)2), 128, true);
	fMemory->SetValue(std::max(1, (c.memoryMB + 64) / 128));
	fProcessors = new ValueSlider("processors", 1, std::max(info.cpu_count, (uint32)2), 1,
		false);
	fProcessors->SetValue(c.cpus);
	fChipset = OptionField("Chipset:", kChipsets, c.chipset);
	fFirmware = OptionField("Firmware:", kFirmwares, c.uefi ? "uefi" : "bios");
	fBoot = OptionField("Boot order:", kBootOrders, c.bootFromDisc ? "disc" : "disk");
	fNvmm = new BCheckBox(NvmmAvailable() ? "Use NVMM hardware acceleration"
		: "Use NVMM hardware acceleration (not available here)", nullptr);
	fNvmm->SetValue(c.nvmm ? B_CONTROL_ON : B_CONTROL_OFF);
	fNvmm->SetEnabled(NvmmAvailable());
	fUsbTablet = new BCheckBox("Mouse integration (USB tablet)", nullptr);
	fUsbTablet->SetValue(c.usbTablet ? B_CONTROL_ON : B_CONTROL_OFF);

	// A grid column is no wider than its narrowest maximum, so let these stretch.
	for (BView* view : { (BView*)fMemory, (BView*)fProcessors, (BView*)fNvmm,
			(BView*)fUsbTablet })
		view->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));

	BView* tab = Tab("System");
	BLayoutBuilder::Grid<>(tab, B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_SPACING)
		.AddTextControl(fName, 0, 0)
		.Add(new BStringView(nullptr, "Memory:"), 0, 1)
		.Add(fMemory, 1, 1)
		.Add(new BStringView(nullptr, "Processors:"), 0, 2)
		.Add(fProcessors, 1, 2)
		.AddMenuField(fChipset, 0, 3)
		.AddMenuField(fFirmware, 0, 4)
		.AddMenuField(fBoot, 0, 5)
		.Add(fNvmm, 1, 6)
		.Add(fUsbTablet, 1, 7)
		.AddGlue(0, 8, 2)
		.SetColumnWeight(1, 1);
	return tab;
}


BView*
MachineWindow::DisplayTab()
{
	fGraphics = OptionField("Graphics adapter:", kGraphics, fMachine.config.graphics);
	BView* tab = Tab("Display");
	BLayoutBuilder::Grid<>(tab, B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_SPACING)
		.AddMenuField(fGraphics, 0, 0)
		.Add(Note("Standard VGA works with every system. VirtIO needs a guest driver."),
			1, 1)
		.AddGlue(0, 2, 2)
		.SetColumnWeight(1, 1);
	return tab;
}


BView*
MachineWindow::StorageTab()
{
	fDiskBus = OptionField("Disk controller:", kDiskBuses, fMachine.config.diskBus);
	fDiskSize = new BTextControl("Hard disk size (GiB):", fNew ? "20" : "", nullptr);
	for (uint32 c = 0; c < 256; c++) {
		if (c < '0' || c > '9')
			fDiskSize->TextView()->DisallowChar(c);
	}
	fDiskSize->SetEnabled(fNew);	// resizing is not supported
	fDisc = new BTextControl("Optical disc:", fMachine.config.cdrom.c_str(), nullptr);
	fDisc->CreateTextViewLayoutItem()->SetExplicitMinSize(
		BSize(be_plain_font->StringWidth("/boot/home/Desktop/haiku-r1.iso"), B_SIZE_UNSET));

	BView* tab = Tab("Storage");
	BLayoutBuilder::Grid<>(tab, B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_SPACING)
		.AddMenuField(fDiskBus, 0, 0, B_ALIGN_LEFT, 1, 3)
		.Add(Note("Changing the controller of an installed system can stop it booting."),
			1, 1, 3)
		.AddTextControl(fDiskSize, 0, 2, B_ALIGN_LEFT, 1, 3)
		.AddTextControl(fDisc, 0, 3)
		.Add(new BButton("Browse" B_UTF8_ELLIPSIS, new BMessage(MSG_BROWSE)), 2, 3)
		.Add(new BButton("Eject", new BMessage(MSG_EJECT)), 3, 3)
		.AddGlue(0, 4, 4)
		.SetColumnWeight(1, 1);
	return tab;
}


BView*
MachineWindow::AudioTab()
{
	fSound = OptionField("Sound card:", kSoundCards, fMachine.config.sound);
	BView* tab = Tab("Audio");
	BLayoutBuilder::Grid<>(tab, B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_SPACING)
		.AddMenuField(fSound, 0, 0)
		.Add(Note("The machine's sound plays through the system mixer."), 1, 1)
		.AddGlue(0, 2, 2)
		.SetColumnWeight(1, 1);
	return tab;
}


BView*
MachineWindow::NetworkTab()
{
	fNetwork = OptionField("Adapter:", kNetworks, fMachine.config.network);
	BView* tab = Tab("Network");
	BLayoutBuilder::Grid<>(tab, B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_SPACING)
		.AddMenuField(fNetwork, 0, 0)
		.Add(Note("The machine shares this computer's connection (NAT)."), 1, 1)
		.AddGlue(0, 2, 2)
		.SetColumnWeight(1, 1);
	return tab;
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
	int disk = fNew ? atoi(fDiskSize->Text()) : 0;
	if (fNew && (disk < 1 || disk > 65536)) {
		(new BAlert("PowerVM", "The hard disk must be at least 1 GiB.", "OK"))->Go();
		return;
	}

	MachineConfig& c = fMachine.config;
	c.name = name.String();
	c.memoryMB = fMemory->Scaled();
	c.cpus = fProcessors->Scaled();
	c.chipset = Chosen(fChipset, kChipsets);
	c.uefi = Chosen(fFirmware, kFirmwares) == "uefi";
	c.bootFromDisc = Chosen(fBoot, kBootOrders) == "disc";
	c.nvmm = fNvmm->Value() == B_CONTROL_ON;
	c.usbTablet = fUsbTablet->Value() == B_CONTROL_ON;
	c.graphics = Chosen(fGraphics, kGraphics);
	c.diskBus = Chosen(fDiskBus, kDiskBuses);
	BString disc = fDisc->Text();
	c.cdrom = disc.Trim().String();
	c.sound = Chosen(fSound, kSoundCards);
	c.network = Chosen(fNetwork, kNetworks);

	BString error;
	status_t status = fNew ? CreateMachine(fMachine, disk, error) : SaveMachine(fMachine);
	if (status != B_OK) {
		BString text("Could not save the machine:\n\n");
		text << (error.IsEmpty() ? BString(strerror(status)) : error);
		(new BAlert("PowerVM", text, "OK", nullptr, nullptr, B_WIDTH_AS_USUAL,
			B_STOP_ALERT))->Go();
		return;
	}
	BMessage saved(MSG_MACHINE_SAVED);
	saved.AddString("name", c.name.c_str());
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
		case MSG_EJECT:
			fDisc->SetText("");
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
