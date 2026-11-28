#include "MainWindow.h"

#include <Alert.h>
#include <Application.h>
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
#include <StringView.h>

#include <algorithm>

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


MainWindow::MainWindow()
	:
	BWindow(BRect(100, 100, 640, 420), "PowerVM", B_TITLED_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE)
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

	fList = new BListView("machines");
	fList->SetSelectionMessage(new BMessage(MSG_SELECTED));
	fList->SetInvocationMessage(new BMessage(MSG_START));
	BScrollView* scroll = new BScrollView("scroll", fList, 0, false, true);
	scroll->SetExplicitMinSize(BSize(180, 160));

	fMemory = new BStringView("memory", "");
	fProcessors = new BStringView("processors", "");
	fDisc = new BStringView("disc", "");
	fAcceleration = new BStringView("acceleration", "");
	fState = new BStringView("state", "");
	fDisc->SetTruncation(B_TRUNCATE_MIDDLE);
	fDisc->SetExplicitMinSize(BSize(120, B_SIZE_UNSET));

	fSettingsButton = new BButton("Settings" B_UTF8_ELLIPSIS, new BMessage(MSG_SETTINGS));
	fStartButton = new BButton("Start", new BMessage(MSG_START));
	fShutDownButton = new BButton("Shut down", new BMessage(MSG_SHUT_DOWN));

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(menuBar)
		.AddGroup(B_VERTICAL)
			.SetInsets(B_USE_WINDOW_SPACING)
			.AddGroup(B_HORIZONTAL)
				.Add(scroll, 1)
				.AddGrid(B_USE_DEFAULT_SPACING, B_USE_SMALL_SPACING, 2)
					.Add(new BStringView("l1", "Memory:"), 0, 0)
					.Add(fMemory, 1, 0)
					.Add(new BStringView("l2", "Processors:"), 0, 1)
					.Add(fProcessors, 1, 1)
					.Add(new BStringView("l3", "Optical disc:"), 0, 2)
					.Add(fDisc, 1, 2)
					.Add(new BStringView("l4", "Acceleration:"), 0, 3)
					.Add(fAcceleration, 1, 3)
					.Add(new BStringView("l5", "State:"), 0, 4)
					.Add(fState, 1, 4)
					.AddGlue(0, 5, 2)
				.End()
			.End()
			.AddGroup(B_HORIZONTAL)
				.Add(new BButton("New" B_UTF8_ELLIPSIS, new BMessage(MSG_NEW)))
				.Add(fSettingsButton)
				.AddGlue()
				.Add(fShutDownButton)
				.Add(fStartButton)
			.End()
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
		BString label(fMachines[i].config.name.c_str());
		if (fMachines[i].Running())
			label << " (running)";
		fList->AddItem(new BStringItem(label));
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

	if (m == nullptr) {
		for (BStringView* view : { fMemory, fProcessors, fDisc, fAcceleration, fState })
			view->SetText("");
		return;
	}
	BString text;
	text.SetToFormat("%d MiB", m->config.memoryMB);
	fMemory->SetText(text);
	text.SetToFormat("%d", m->config.cpus);
	fProcessors->SetText(text);
	fDisc->SetText(m->config.cdrom.empty() ? "None" : BPath(m->config.cdrom.c_str()).Leaf());
	fAcceleration->SetText(m->config.nvmm && NvmmAvailable() ? "NVMM"
		: "None (emulated, slower)");
	fState->SetText(running ? "Running" : "Off");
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
				if (status != B_OK) {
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
