#include "MainWindow.h"

#include <Alert.h>
#include <Application.h>
#include <Bitmap.h>
#include <Box.h>
#include <Button.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <LayoutBuilder.h>
#include <ListView.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <Node.h>
#include <ScrollView.h>
#include <SeparatorView.h>
#include <SplitView.h>
#include <StringView.h>

#include <algorithm>
#include <math.h>

#include "Icons.h"
#include "MachineWindow.h"


static BPath
SettingsPath()
{
	BPath path;
	find_directory(B_USER_SETTINGS_DIRECTORY, &path);
	path.Append("PowerVM");
	return path;
}


static void
ShowError(const char* text)
{
	BAlert* alert = new BAlert("PowerVM", text, "OK", nullptr, nullptr,
		B_WIDTH_AS_USUAL, B_STOP_ALERT);
	alert->Go(nullptr);
}


static BString
MemoryText(int megabytes)
{
	BString text;
	if (megabytes >= 1024 && megabytes % 1024 == 0)
		text.SetToFormat("%d GiB", megabytes / 1024);
	else
		text.SetToFormat("%d MiB", megabytes);
	return text;
}


static BString
SizeText(off_t bytes)
{
	BString text;
	if (bytes >= 1024LL * 1024 * 1024)
		text.SetToFormat("%.1f GiB", bytes / (1024.0 * 1024 * 1024));
	else
		text.SetToFormat("%.0f MiB", ceil(bytes / (1024.0 * 1024)));
	return text;
}


static rgb_color
Mix(rgb_color a, rgb_color b, float amount)
{
	return make_color(a.red + (b.red - a.red) * amount, a.green + (b.green - a.green) * amount,
		a.blue + (b.blue - a.blue) * amount);
}


// A machine in the list: icon, name in bold, state and size underneath.
class MachineItem : public BListItem {
public:
	MachineItem(const Machine& m, const BBitmap* icon)
		:
		fName(m.config.name.c_str()),
		fRunning(m.Running()),
		fIcon(icon)
	{
		fSummary.SetToFormat("%s  ·  %s  ·  %d %s", m.Running() ? "Running" : "Powered off",
			MemoryText(m.config.memoryMB).String(), m.config.cpus,
			m.config.cpus == 1 ? "CPU" : "CPUs");
	}

	void Update(BView* owner, const BFont* font) override
	{
		BListItem::Update(owner, font);
		font_height height;
		font->GetHeight(&height);
		fLine = ceilf(height.ascent + height.descent + height.leading);
		fAscent = ceilf(height.ascent);
		float iconSize = fIcon != nullptr ? fIcon->Bounds().Height() + 1 : 0;
		SetHeight(std::max(fLine * 2 + 4, iconSize) + 14);
	}

	void DrawItem(BView* owner, BRect frame, bool) override
	{
		rgb_color background = ui_color(IsSelected()
			? B_LIST_SELECTED_BACKGROUND_COLOR : B_LIST_BACKGROUND_COLOR);
		rgb_color text = ui_color(IsSelected()
			? B_LIST_SELECTED_ITEM_TEXT_COLOR : B_LIST_ITEM_TEXT_COLOR);
		owner->SetHighColor(background);
		owner->FillRect(frame);
		owner->SetHighColor(Mix(background, text, 0.12f));
		owner->StrokeLine(frame.LeftBottom(), frame.RightBottom());

		float x = frame.left + 8;
		if (fIcon != nullptr) {
			BRect icon = fIcon->Bounds();
			BPoint where(x, floorf(frame.top + (frame.Height() - icon.Height()) / 2));
			owner->SetDrawingMode(B_OP_ALPHA);
			owner->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			owner->DrawBitmap(fIcon, where);
			if (fRunning) {
				float r = ceilf(icon.Width() / 6);
				BPoint dot = where + BPoint(icon.Width() - r, icon.Height() - r);
				owner->SetHighColor(background);
				owner->FillEllipse(dot, r + 1.5f, r + 1.5f);
				owner->SetHighColor(66, 170, 74);
				owner->FillEllipse(dot, r, r);
			}
			x += icon.Width() + 10;
		}
		owner->SetDrawingMode(B_OP_OVER);

		float width = frame.right - x - 6;
		float top = floorf(frame.top + (frame.Height() - fLine * 2 - 4) / 2);
		BFont font(be_bold_font);
		owner->SetFont(&font);
		owner->SetHighColor(text);
		BString name(fName);
		font.TruncateString(&name, B_TRUNCATE_END, width);
		owner->DrawString(name, BPoint(x, top + fAscent));
		owner->SetFont(be_plain_font);
		owner->SetHighColor(fRunning && !IsSelected() ? make_color(30, 130, 44)
			: Mix(background, text, 0.65f));
		BString summary(fSummary);
		be_plain_font->TruncateString(&summary, B_TRUNCATE_END, width);
		owner->DrawString(summary, BPoint(x, top + fLine + 4 + fAscent));
	}

private:
	BString			fName;
	BString			fSummary;
	bool			fRunning;
	const BBitmap*	fIcon;
	float			fLine = 0;
	float			fAscent = 0;
};


static const char* kRowLabels[ROW_COUNT] = {
	"Memory:", "Processors:", "Chipset:", "Firmware:", "Boot order:", "Acceleration:",
	"Graphics:", "Hard disk:", "Optical disc:", "Sound card:", "Adapter:"
};


static BButton*
ToolbarButton(const char* label, uint32 what, IconKind icon)
{
	BButton* button = new BButton(label, new BMessage(what));
	BBitmap* bitmap = MakeIcon(icon, ToolbarIconSize());
	button->SetIcon(bitmap);
	delete bitmap;
	button->SetFlat(true);
	return button;
}


MainWindow::MainWindow()
	:
	BWindow(BRect(100, 100, 860, 620), "PowerVM", B_TITLED_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
	fMachineIcon(AppIcon(32))
{
	BMenuBar* menuBar = new BMenuBar("menu");
	BMenu* menu = new BMenu("File");
	menu->AddItem(new BMenuItem("New machine" B_UTF8_ELLIPSIS, new BMessage(MSG_NEW), 'N'));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem("About PowerVM" B_UTF8_ELLIPSIS,
		new BMessage(B_ABOUT_REQUESTED)));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem("Quit", new BMessage(B_QUIT_REQUESTED), 'Q'));
	menu->SetTargetForItems(be_app);
	menu->ItemAt(0)->SetTarget(this);
	menuBar->AddItem(menu);

	menu = new BMenu("Machine");
	menu->AddItem(fStartItem = new BMenuItem("Start", new BMessage(MSG_START), 'R'));
	menu->AddItem(fShutDownItem = new BMenuItem("Shut down", new BMessage(MSG_SHUT_DOWN)));
	menu->AddItem(fPowerOffItem = new BMenuItem("Power off", new BMessage(MSG_POWER_OFF)));
	menu->AddSeparatorItem();
	menu->AddItem(fSettingsItem = new BMenuItem("Settings" B_UTF8_ELLIPSIS,
		new BMessage(MSG_SETTINGS)));
	menu->AddItem(fTrashItem = new BMenuItem("Move to Trash", new BMessage(MSG_TRASH), 'T'));
	menuBar->AddItem(menu);

	fSettingsButton = ToolbarButton("Settings" B_UTF8_ELLIPSIS, MSG_SETTINGS, ICON_SETTINGS);
	fStartButton = ToolbarButton("Start", MSG_START, ICON_START);
	fShutDownButton = ToolbarButton("Shut down", MSG_SHUT_DOWN, ICON_SHUT_DOWN);

	fList = new BListView("machines");
	fList->SetSelectionMessage(new BMessage(MSG_SELECTED));
	fList->SetInvocationMessage(new BMessage(MSG_START));
	BScrollView* scroll = new BScrollView("scroll", fList, 0, false, true, B_NO_BORDER);
	scroll->SetExplicitMinSize(BSize(be_plain_font->Size() * 20, B_SIZE_UNSET));
	scroll->SetExplicitPreferredSize(BSize(be_plain_font->Size() * 20, B_SIZE_UNSET));

	fTitle = new BStringView("title", "");
	BFont font(be_bold_font);
	font.SetSize(be_bold_font->Size() * 1.6f);
	fTitle->SetFont(&font);
	fSubtitle = new BStringView("subtitle", "");
	fSubtitle->SetHighUIColor(B_PANEL_TEXT_COLOR, B_LIGHTEN_1_TINT);

	for (int i = 0; i < ROW_COUNT; i++) {
		fValues[i] = new BStringView(kRowLabels[i], "");
		fValues[i]->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	}
	// Only the disc's file name can get long enough to need cutting.
	fValues[ROW_DISC]->SetTruncation(B_TRUNCATE_MIDDLE);
	fValues[ROW_DISC]->SetExplicitMinSize(BSize(be_plain_font->Size() * 8, B_SIZE_UNSET));

	BView* details = new BView("details", 0);
	BLayoutBuilder::Group<>(details, B_VERTICAL)
		.SetInsets(B_USE_WINDOW_SPACING)
		.AddGroup(B_VERTICAL, 0)
			.Add(fTitle)
			.Add(fSubtitle)
		.End()
		.AddGrid(B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING)
			.Add(Section("System", ROW_MEMORY, ROW_ACCELERATION), 0, 0, 1, 2)
			.Add(Section("Display", ROW_GRAPHICS, ROW_GRAPHICS), 1, 0)
			.Add(Section("Audio", ROW_SOUND, ROW_SOUND), 1, 1)
			.Add(Section("Storage", ROW_DISK, ROW_DISC), 0, 2)
			.Add(Section("Network", ROW_NETWORK, ROW_NETWORK), 1, 2)
			.SetColumnWeight(0, 3)
			.SetColumnWeight(1, 2)
		.End()
		.AddGlue();

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(menuBar)
		.AddGroup(B_HORIZONTAL, B_USE_SMALL_SPACING)
			.SetInsets(B_USE_SMALL_SPACING)
			.Add(ToolbarButton("New" B_UTF8_ELLIPSIS, MSG_NEW, ICON_NEW))
			.Add(fSettingsButton)
			.Add(new BSeparatorView(B_VERTICAL))
			.Add(fStartButton)
			.Add(fShutDownButton)
			.AddGlue()
		.End()
		.Add(new BSeparatorView(B_HORIZONTAL))
		.AddSplit(B_HORIZONTAL, 0)
			.Add(scroll, 0)
			.Add(details, 1)
		.End();

	BFile file(SettingsPath().Path(), B_READ_ONLY);
	BMessage settings;
	BRect frame;
	if (settings.Unflatten(&file) == B_OK && settings.FindRect("frame", &frame) == B_OK) {
		MoveTo(frame.LeftTop());
		ResizeTo(frame.Width(), frame.Height());
		MoveOnScreen();
	} else
		CenterOnScreen();

	Reload();
}


MainWindow::~MainWindow()
{
	for (int32 i = fList->CountItems(); i-- > 0;)
		delete fList->RemoveItem(i);
	delete fMachineIcon;
}


BBox*
MainWindow::Section(const char* title, int first, int last)
{
	BBox* box = new BBox(title);
	box->SetLabel(title);
	BGridView* grid = new BGridView(B_USE_DEFAULT_SPACING, B_USE_SMALL_SPACING);
	BLayoutBuilder::Grid<> builder(grid);
	builder.SetInsets(B_USE_DEFAULT_SPACING, B_USE_SMALL_SPACING, B_USE_DEFAULT_SPACING,
		B_USE_DEFAULT_SPACING);
	for (int row = first; row <= last; row++) {
		BStringView* label = new BStringView(nullptr, kRowLabels[row]);
		label->SetHighUIColor(B_PANEL_TEXT_COLOR, B_LIGHTEN_1_TINT);
		builder.Add(label, 0, row - first).Add(fValues[row], 1, row - first);
	}
	builder.SetColumnWeight(1, 1);
	builder.AddGlue(0, last - first + 1, 2);
	box->AddChild(grid);
	fSections.push_back(box);
	return box;
}


bool
MainWindow::QuitRequested()
{
	// Running machines are separate QEMU processes and keep running.
	BMessage settings;
	settings.AddRect("frame", Frame());
	BFile file(SettingsPath().Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	settings.Flatten(&file);
	return true;
}


void
MainWindow::Reload(const char* select)
{
	std::vector<Machine> machines;
	BDirectory dir(MachinesDirectory().Path());
	BEntry entry;
	while (dir.GetNextEntry(&entry) == B_OK) {
		BPath path(&entry);
		Machine machine;
		if (!entry.IsDirectory() || LoadMachine(path, machine) != B_OK)
			continue;
		if (Machine* old = Find(machine.config.name.c_str())) {
			machine.pid = old->pid;
			machine.monitor = old->monitor;
		}
		machines.push_back(machine);
	}
	std::sort(machines.begin(), machines.end(), [](const Machine& a, const Machine& b) {
		return strcasecmp(a.config.name.c_str(), b.config.name.c_str()) < 0;
	});

	BString selected = select != nullptr ? BString(select)
		: Selected() != nullptr ? BString(Selected()->config.name.c_str()) : BString();
	fMachines = machines;
	for (int32 i = fList->CountItems(); i-- > 0;)
		delete fList->RemoveItem(i);
	for (size_t i = 0; i < fMachines.size(); i++) {
		fList->AddItem(new MachineItem(fMachines[i], fMachineIcon));
		if (selected == fMachines[i].config.name.c_str())
			fList->Select(i);
	}
	if (fList->CurrentSelection() < 0 && !fMachines.empty())
		fList->Select(0);
	Update();
}


Machine*
MainWindow::Selected()
{
	int32 index = fList->CurrentSelection();
	return index >= 0 && index < (int32)fMachines.size() ? &fMachines[index] : nullptr;
}


Machine*
MainWindow::Find(const char* name)
{
	for (Machine& machine : fMachines) {
		if (machine.config.name == name)
			return &machine;
	}
	return nullptr;
}


void
MainWindow::Update()
{
	Machine* m = Selected();
	bool running = m != nullptr && m->Running();
	fStartItem->SetEnabled(m != nullptr && !running);
	fStartButton->SetEnabled(m != nullptr && !running);
	fShutDownItem->SetEnabled(running);
	fShutDownButton->SetEnabled(running);
	fPowerOffItem->SetEnabled(running);
	fSettingsItem->SetEnabled(m != nullptr && !running);
	fSettingsButton->SetEnabled(m != nullptr && !running);
	fTrashItem->SetEnabled(m != nullptr && !running);

	for (BBox* box : fSections) {
		if (box->IsHidden(box) != (m == nullptr))
			m == nullptr ? box->Hide() : box->Show();
	}
	if (m == nullptr) {
		fTitle->SetText(fMachines.empty() ? "No machines yet" : "");
		fSubtitle->SetText(fMachines.empty()
			? "Click New" B_UTF8_ELLIPSIS " to make your first virtual machine." : "");
		return;
	}

	const MachineConfig& c = m->config;
	fTitle->SetText(c.name.c_str());
	fSubtitle->SetText(running ? "Running" : "Powered off");

	BString text;
	fValues[ROW_MEMORY]->SetText(MemoryText(c.memoryMB));
	text.SetToFormat("%d", c.cpus);
	fValues[ROW_PROCESSORS]->SetText(text);
	fValues[ROW_CHIPSET]->SetText(LabelFor(kChipsets, c.chipset));
	fValues[ROW_FIRMWARE]->SetText(c.uefi ? "UEFI" : "BIOS");
	fValues[ROW_BOOT]->SetText(c.bootFromDisc ? "Optical disc, hard disk"
		: "Hard disk, optical disc");
	fValues[ROW_ACCELERATION]->SetText(c.nvmm && NvmmAvailable() ? "NVMM (hardware)"
		: "None (emulated, slower)");
	fValues[ROW_GRAPHICS]->SetText(LabelFor(kGraphics, c.graphics));
	off_t size = 0;
	BEntry(c.disk.c_str()).GetSize(&size);
	text.SetToFormat("%s, %s in use", LabelFor(kDiskBuses, c.diskBus), SizeText(size).String());
	fValues[ROW_DISK]->SetText(text);
	fValues[ROW_DISC]->SetText(c.cdrom.empty() ? "Empty" : BPath(c.cdrom.c_str()).Leaf());
	fValues[ROW_SOUND]->SetText(LabelFor(kSoundCards, c.sound));
	text = LabelFor(kNetworks, c.network);
	if (c.network != "none")
		text << ", NAT";
	fValues[ROW_NETWORK]->SetText(text);
}


void
MainWindow::MoveToTrash(Machine& m)
{
	BPath trash;
	BEntry entry(m.dir.Path());
	status_t status = find_directory(B_TRASH_DIRECTORY, &trash, true);
	if (status == B_OK) {
		// Tracker's "Restore" puts it back from this attribute.
		BString original(m.dir.Path());
		BNode(&entry).WriteAttrString("_trk/original_path", &original);
		BDirectory trashDir(trash.Path());
		status = entry.MoveTo(&trashDir);
	}
	if (status != B_OK) {
		BString text;
		text.SetToFormat("Could not move \"%s\" to the Trash: %s",
			m.config.name.c_str(), strerror(status));
		ShowError(text);
	}
	Reload();
}


void
MainWindow::MessageReceived(BMessage* message)
{
	Machine* m = Selected();
	switch (message->what) {
		case MSG_NEW:
			(new MachineWindow(this, nullptr))->Show();
			break;
		case MSG_SETTINGS:
			if (m != nullptr && !m->Running())
				(new MachineWindow(this, m))->Show();
			break;
		case MSG_MACHINE_SAVED:
			Reload(message->GetString("name", nullptr));
			break;
		case MSG_SELECTED:
			Update();
			break;
		case MSG_START:
			if (m != nullptr && !m->Running()) {
				status_t status = StartMachine(*m, BMessenger(this));
				if (status == B_ENTRY_NOT_FOUND && m->config.uefi)
					ShowError("The UEFI firmware is missing. Reinstall QEMU, or switch the "
						"machine to BIOS in its settings.");
				else if (status != B_OK) {
					BString text("Could not start QEMU: ");
					text << strerror(status);
					ShowError(text);
				}
				Reload();
			}
			break;
		case MSG_SHUT_DOWN:
			if (m != nullptr && m->Running() && ShutDownMachine(*m) != B_OK)
				ShowError("The machine did not answer. Use Machine > Power off to stop it.");
			break;
		case MSG_POWER_OFF:
			if (m != nullptr && m->Running())
				PowerOffMachine(*m);
			break;
		case MSG_TRASH:
			if (m != nullptr && !m->Running())
				MoveToTrash(*m);
			break;
		case MSG_MACHINE_EXITED:
		{
			Machine* exited = Find(message->GetString("name", ""));
			if (exited == nullptr)
				break;
			exited->pid = -1;
			int32 status = message->GetInt32("status", 0);
			if (status > 0) {
				BString text;
				text.SetToFormat("\"%s\" stopped with an error:\n\n%s",
					exited->config.name.c_str(),
					status == 127 ? kNoQemu : LogTail(*exited).String());
				ShowError(text);
			}
			Reload();
			break;
		}
		default:
			BWindow::MessageReceived(message);
	}
}
