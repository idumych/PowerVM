// Toolbar icons, drawn at any size.
#pragma once

class BBitmap;

enum IconKind {
	ICON_NEW,
	ICON_SETTINGS,
	ICON_START,
	ICON_SHUT_DOWN,
};

BBitmap*	MakeIcon(IconKind kind, int size);
// This app's own icon (from its resources), or nullptr.
BBitmap*	AppIcon(int size);
// Toolbar icon size for the current font size.
int			ToolbarIconSize();
