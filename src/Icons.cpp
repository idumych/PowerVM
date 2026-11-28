#include "Icons.h"

#include <AppFileInfo.h>
#include <Application.h>
#include <Bitmap.h>
#include <File.h>
#include <Font.h>
#include <IconUtils.h>
#include <Polygon.h>
#include <Roster.h>
#include <View.h>

#include <math.h>
#include <string.h>


static const rgb_color kGreen = { 66, 170, 74, 255 };
static const rgb_color kGreenDark = { 30, 110, 40, 255 };
static const rgb_color kRed = { 214, 60, 50, 255 };
static const rgb_color kRedDark = { 140, 30, 24, 255 };
static const rgb_color kGray = { 110, 116, 126, 255 };
static const rgb_color kGrayDark = { 60, 64, 72, 255 };
static const rgb_color kWhite = { 255, 255, 255, 255 };


int
ToolbarIconSize()
{
	return (int)roundf(be_plain_font->Size() * 22 / 12);
}


static void
DrawCircle(BView* view, BPoint center, float radius, rgb_color fill, rgb_color outline)
{
	view->SetHighColor(outline);
	view->FillEllipse(center, radius, radius);
	view->SetHighColor(fill);
	view->FillEllipse(center, radius - radius / 10 - 0.5f, radius - radius / 10 - 0.5f);
}


BBitmap*
MakeIcon(IconKind kind, int size)
{
	BRect bounds(0, 0, size - 1, size - 1);
	BBitmap* bitmap = new BBitmap(bounds, B_RGBA32, true);
	memset(bitmap->Bits(), 0, bitmap->BitsLength());
	BView* view = new BView(bounds, "icon", B_FOLLOW_NONE, 0);
	bitmap->AddChild(view);
	bitmap->Lock();
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);

	float s = size;
	BPoint center(s / 2 - 0.5f, s / 2 - 0.5f);
	float r = s / 2 - 1;
	switch (kind) {
		case ICON_NEW:
			DrawCircle(view, center, r, kGreen, kGreenDark);
			view->SetHighColor(kWhite);
			view->FillRect(BRect(s * 0.44f, s * 0.24f, s * 0.56f, s * 0.76f));
			view->FillRect(BRect(s * 0.24f, s * 0.44f, s * 0.76f, s * 0.56f));
			break;
		case ICON_SETTINGS:
		{
			// A gear: eight teeth around a ring.
			view->SetHighColor(kGrayDark);
			for (int i = 0; i < 8; i++) {
				float a = i * M_PI / 4, w = 0.22f;
				BPoint p[4] = {
					center + BPoint(cosf(a - w) * r * 0.62f, sinf(a - w) * r * 0.62f),
					center + BPoint(cosf(a - w * 0.6f) * r, sinf(a - w * 0.6f) * r),
					center + BPoint(cosf(a + w * 0.6f) * r, sinf(a + w * 0.6f) * r),
					center + BPoint(cosf(a + w) * r * 0.62f, sinf(a + w) * r * 0.62f),
				};
				view->FillPolygon(p, 4);
			}
			DrawCircle(view, center, r * 0.74f, kGray, kGrayDark);
			DrawCircle(view, center, r * 0.32f, kWhite, kGrayDark);
			break;
		}
		case ICON_START:
		{
			BPoint p[3] = { BPoint(s * 0.2f, s * 0.1f), BPoint(s * 0.9f, s / 2),
				BPoint(s * 0.2f, s * 0.9f) };
			view->SetHighColor(kGreenDark);
			view->FillPolygon(p, 3);
			BPoint q[3] = { BPoint(s * 0.26f, s * 0.21f), BPoint(s * 0.79f, s / 2),
				BPoint(s * 0.26f, s * 0.79f) };
			view->SetHighColor(kGreen);
			view->FillPolygon(q, 3);
			break;
		}
		case ICON_SHUT_DOWN:
			DrawCircle(view, center, r, kRed, kRedDark);
			// The power symbol: an open ring and a bar through its gap.
			view->SetHighColor(kWhite);
			view->SetPenSize(s / 10);
			view->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
			view->StrokeArc(center, r * 0.5f, r * 0.5f, 130, 280);
			view->StrokeLine(center + BPoint(0, -r * 0.62f), center + BPoint(0, -r * 0.1f));
			break;
	}
	view->Sync();
	bitmap->Unlock();
	return bitmap;
}


BBitmap*
AppIcon(int size)
{
	app_info info;
	if (be_app->GetAppInfo(&info) != B_OK)
		return nullptr;
	BFile file(&info.ref, B_READ_ONLY);
	BAppFileInfo appInfo(&file);
	BBitmap* icon = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
	if (appInfo.GetIcon(icon, (icon_size)size) != B_OK) {
		delete icon;
		return nullptr;
	}
	return icon;
}
