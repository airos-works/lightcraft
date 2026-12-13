/*
 * Copyright 2026, air/OS. Distributed under the MIT License.
 * The embedded Material Design Icons outlines are licensed under Apache 2.0.
 */
#ifndef _MOBILE_KIT_H
#define _MOBILE_KIT_H

#include <AppDefs.h>
#include <AppFileInfo.h>
#include <Application.h>
#include <Bitmap.h>
#include <Button.h>
#include <CardLayout.h>
#include <CardView.h>
#include <Catalog.h>
#include <Clipboard.h>
#include <CheckBox.h>
#include <Control.h>
#include <DateFormat.h>
#include <DateTime.h>
#include <Entry.h>
#include <File.h>
#include <FilePanel.h>
#include <FindDirectory.h>
#include <FormattingConventions.h>
#include <Font.h>
#include <GradientLinear.h>
#include <GroupView.h>
#include <IconUtils.h>
#include <Language.h>
#include <LayoutBuilder.h>
#include <LayoutUtils.h>
#include <ListView.h>
#include <Locale.h>
#include <Message.h>
#include <Menu.h>
#include <MenuItem.h>
#include <Mime.h>
#include <Node.h>
#include <NodeInfo.h>
#include <Path.h>
#include <Resources.h>
#include <Roster.h>
#include <Screen.h>
#include <Messenger.h>
#include <Window.h>
#include <ScrollView.h>
#include <Region.h>
#include <Shape.h>
#include <Slider.h>
#include <String.h>
#include <StringItem.h>
#include <StringView.h>
#include <TextControl.h>
#include <TextView.h>
#include <TLS.h>

#include <MessageFilter.h>
#include <MessageRunner.h>
#include <ScrollBar.h>
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

// The system's accessibility interface, where the application sees the
// Interface Kit's private headers (see "Accessibility" below).
#if defined(__has_include)
#	if __has_include(<Accessible.h>)
#		include <Accessible.h>
#		include <Autolock.h>
#		include <Locker.h>
#		define B_MOBILE_KIT_ACCESSIBILITY 1
#	endif
#endif

#include <Box.h>
#include <GridLayout.h>
#include <GroupLayout.h>
#include <MenuField.h>
#include <RadioButton.h>
#include <SeparatorView.h>
#include <SpaceLayoutItem.h>
#include <TwoDimensionalLayout.h>
#include <View.h>
#include <functional>
#include <utility>

#include <algorithm>
#include <vector>
#include <map>


// 1: presentation switching and native touch controls.
// 2: skinned touch surfaces and controls (MetalBar, SegmentedControl, ...).
// 3: per-window skins, browser and list glyphs, plain bar buttons with a count,
//    bar progress, TableView, CardGrid, TabBar, TitleView, Toast and a
//    share-sheet look for ActionSheet (activities, destructive actions).
// 4: direct touch (SetDirectTouch): a finger draws on a canvas instead of
//    scrolling it.
// 5: expanded touch controls: Switch, TouchSlider, Stepper,
//    PickerView and DatePicker, ActivityIndicator, ProgressView and HUDs,
//    PagedView and PageControl, pull to refresh, TextInput and TextArea,
//    keyboard traits, NavigationView with a bar, TabBarView, scopes and
//    Cancel for SearchField, icons and badges on bar buttons, table cell
//    styles, swipe to delete, reordering and multiple selection, GridView,
//    ScrollView, Alert, Popover and MenuButton, SplitView and the device
//    idiom, modal pages, FormView, gestures, orientation, full screen,
//    badges, ShareSheet and ImagePicker, accessibility, localized strings
//    and tints (docs/airos/MOBILE-KIT.md).
// 6: shared appearance metrics, choices, ranges, feedback and drawers.
#define B_MOBILE_KIT_VERSION 6


namespace BMobileKit {

// Sent to each adopted window before the shell fits or restores its frame.
// A floating primary window replies with "primary" = true. Palettes and
// auxiliary windows keep their regular window-manager semantics.
// A system Back gesture. Prepared windows invoke their visible Back button
// and reply with whether they navigated. At the root the shell leaves the app.
const uint32 B_MOBILE_NAVIGATE_BACK = 'mVgb';
const uint32 B_MOBILE_WINDOW_QUERY = 'mVwq';
const uint32 B_MOBILE_VIEW_CHANGED = 'mVch'; // "mobile" (bool)

namespace Detail {

// Tells a shell that starts while the window is open (a dialog, which the
// shell otherwise leaves alone) that the window was prepared, so that it
// adopts the window as it would one that is opened later.
class PreparedFilter : public BMessageFilter {
public:
	PreparedFilter()
		:
		BMessageFilter(B_ANY_DELIVERY, B_ANY_SOURCE, 'mVpd')
	{
	}

	virtual filter_result Filter(BMessage* message, BHandler** target)
	{
		BMessage reply(B_REPLY);
		reply.AddBool("prepared", true);
		message->SendReply(&reply);
		return B_SKIP_MESSAGE;
	}
};

inline bool InvokeBack(BView* view);

class GestureBackFilter : public BMessageFilter {
public:
	GestureBackFilter()
		:
		BMessageFilter(B_ANY_DELIVERY, B_ANY_SOURCE, B_MOBILE_NAVIGATE_BACK)
	{
	}

	virtual filter_result Filter(BMessage* message, BHandler** target)
	{
		BWindow* window = dynamic_cast<BWindow*>(Looper());
		bool handled = false;
		for (int32 i = 0; window != NULL && !handled && i < window->CountChildren(); i++)
			handled = InvokeBack(window->ChildAt(i));
		BMessage reply(B_REPLY);
		reply.AddBool("handled", handled);
		message->SendReply(&reply);
		return B_SKIP_MESSAGE;
	}
};

// The shell asks once at the start of a touch. Only a view interested in a
// long press claims it; all other views retain the shell's selection gesture.
class HoldQueryFilter : public BMessageFilter {
public:
	HoldQueryFilter()
		: BMessageFilter(B_ANY_DELIVERY, B_ANY_SOURCE, 'mVhq') {}

	virtual filter_result Filter(BMessage* message, BHandler** target);
};

// One input frame contains parallel arrays of contact IDs, screen positions
// and per-contact phases. Pinch and rotation keep the same pair of IDs even
// if the digitizer changes the order of its slots.
class TouchRouteFilter : public BMessageFilter {
public:
	TouchRouteFilter() : BMessageFilter('mTFr') {}
	virtual filter_result Filter(BMessage* message, BHandler** target);
	void SetRaw(BView* view, bool enabled)
	{
		BMessenger messenger(view);
		raw.erase(std::remove(raw.begin(), raw.end(), messenger), raw.end());
		if (enabled)
			raw.push_back(messenger);
	}
	static TouchRouteFilter* For(BWindow* window)
	{
		BList* filters = window->CommonFilterList();
		for (int32 i = 0; filters != NULL && i < filters->CountItems(); i++) {
			auto filter = dynamic_cast<TouchRouteFilter*>((BMessageFilter*)filters->ItemAt(i));
			if (filter != NULL)
				return filter;
		}
		auto filter = new TouchRouteFilter();
		window->AddCommonFilter(filter);
		return filter;
	}

private:
	struct Capture {
		BMessenger raw, gesture, scroll;
		int32 first = 0, second = 0;
		bool paired = false;
		BPoint a, b;
	};
	std::vector<BMessenger> raw;
	std::map<int32, Capture> streams;
};

// Notes the window's presentation for IsMobileView() (defined below).
inline void SetPresentation(BWindow* window, bool mobile);
// Routes the shell's keyboard questions to the focused view (below).
inline void InstallKeyboardRoute(BWindow* window);
// Gives a kit control its accessibility node, and takes it away (below).
inline void AttachAccessible(BView* view);
inline void DetachAccessible(BView* view);

#ifdef B_MOBILE_KIT_ACCESSIBILITY
// A virtual item in a control drawn by its parent. Frames are in the
// control's coordinates. A valid close frame adds a nested Close button.
struct AccessibleChoice {
	BString name;
	BString value;
	BRect frame;
	BRect close;
	accessible_role role = B_ACCESSIBLE_ROLE_BUTTON;
	uint64 states = 0;
	uint32 actions = B_ACCESSIBLE_ACTION_PRESS;
	double minimum = 0;
	double current = 0;
	double maximum = 0;
};

class RowAccessible;
template<class View> class ChoiceAccessible;
inline void AttachNode(BView* view, BAccessible* node);
template<class View> inline void AttachChoices(View* view, accessible_role role);
#endif

} // namespace Detail


// In a primary window constructor, after building the desktop layout and
// before Show(). The shell records that frame before the first mobile draw.
// System file and print panels supply their own touch UI regardless of host.
template<class ChangeView>
inline void
PrepareWindow(BWindow* window, ChangeView change, bool systemPanel = false)
{
	if (window->IsLocked()) {
		bool known = false;
		BList* filters = window->CommonFilterList();
		for (int32 i = 0; filters != NULL && i < filters->CountItems(); i++) {
			BMessageFilter* filter = (BMessageFilter*)filters->ItemAt(i);
			known = known || (!filter->FiltersAnyCommand()
				&& filter->Command() == 'mVpd');
		}
		if (!known) {
			window->AddCommonFilter(new Detail::PreparedFilter);
			window->AddCommonFilter(new Detail::GestureBackFilter);
			window->AddCommonFilter(new Detail::HoldQueryFilter);
		}
		Detail::SetPresentation(window, false);
		Detail::InstallKeyboardRoute(window);
		Detail::TouchRouteFilter::For(window);
	}

	BMessenger shell("application/x-vnd.airOS-MobileShell");
	if (!shell.IsValid())
		return;
	BMessage request('mVpr'), reply;
	if (systemPanel)
		request.AddBool("file panel", true); // system panel flag on the wire
	request.AddMessenger("window", BMessenger(window));
	request.AddRect("frame", window->Frame());
	request.AddInt32("look", window->Look());
	BRect area;
	if (shell.SendMessage(&request, &reply, 250000, 500000) != B_OK
		|| reply.FindRect("area", &area) != B_OK || !area.IsValid())
		return;
	change(true);
	if (window->IsLocked())
		Detail::SetPresentation(window, true);
	window->SetLook(B_NO_BORDER_WINDOW_LOOK);
	window->MoveTo(area.LeftTop());
	window->ResizeTo(area.Width(), area.Height());
}


namespace Detail {

// What SetDirectTouch() tells the shell: "window" (BMessenger), "id"
// (int64, which of the window's views), "rect" (BRect, screen coordinates;
// invalid: none) and "direct" (bool).
const uint32 kDirectTouchMessage = 'mVdt';
// The filter to itself, once the window has laid out what moved.
const uint32 kDirectTouchRefresh = 'mVdr';


// Keeps the shell told where in a window a finger is a mouse: the screen
// rectangles of the views SetDirectTouch() was given, as the window moves,
// resizes, lays out, hides and shows them. A shell that starts later hears
// of them when it adopts the window (B_MOBILE_VIEW_CHANGED). Without a
// shell it sends nothing and costs a port check per update.
class DirectTouchFilter : public BMessageFilter {
public:
	DirectTouchFilter()
		:
		BMessageFilter(B_ANY_DELIVERY, B_ANY_SOURCE),
		fPending(false),
		fForce(false)
	{
	}

	static DirectTouchFilter* For(BWindow* window);

	virtual filter_result Filter(BMessage* message, BHandler** target)
	{
		switch (message->what) {
			case B_MOBILE_VIEW_CHANGED:
				// a shell that adopts the window: tell it all
				fShell = BMessenger("application/x-vnd.airOS-MobileShell");
				fForce = true;
				_Schedule();
				break;

			case B_WINDOW_MOVED:
			case B_WINDOW_RESIZED:
			case B_VIEW_MOVED:
			case B_VIEW_RESIZED:
			case B_SCREEN_CHANGED:
			case B_WORKSPACE_ACTIVATED:
			case _UPDATE_:
				_Schedule();
				break;
		}
		return B_DISPATCH_MESSAGE;
	}

	// The window has handled what moved: kDirectTouchRefresh.
	void Refreshed()
	{
		fPending = false;
		Refresh(fForce);
		fForce = false;
	}

	// view NULL: the whole window. area in the view's coordinates; whole:
	// the view's bounds, whatever they become.
	void Set(BView* view, BRect area, bool whole, bool direct)
	{
		size_t index = 0;
		while (index < fEntries.size() && fEntries[index].view != view)
			index++;
		if (!direct) {
			if (index < fEntries.size()) {
				if (fEntries[index].told)
					_Send(fEntries[index].view, BRect());
				fEntries.erase(fEntries.begin() + index);
			}
			return;
		}
		if (index == fEntries.size()) {
			Entry entry = { view, area, whole, BRect(), false };
			fEntries.push_back(entry);
		}
		fEntries[index].area = area;
		fEntries[index].whole = whole;
		if (view != NULL && (view->Flags() & B_FRAME_EVENTS) == 0)
			view->SetFlags(view->Flags() | B_FRAME_EVENTS);
		if (!fShell.IsValid())
			fShell = BMessenger("application/x-vnd.airOS-MobileShell");
		Refresh(false);
	}

	// Tells the shell what changed (everything with force).
	void Refresh(bool force)
	{
		BWindow* window = _Window();
		if (window == NULL || !fShell.IsValid())
			return;
		for (size_t i = 0; i < fEntries.size();) {
			Entry& entry = fEntries[i];
			if (entry.view != NULL && !_Contains(window, entry.view)) {
				// gone without a word: the pointer is not touched
				if (entry.told)
					_Send(entry.view, BRect());
				fEntries.erase(fEntries.begin() + i);
				continue;
			}
			BRect rect = _ScreenRect(window, entry);
			if (force || !entry.told || rect != entry.sent) {
				entry.told = _Send(entry.view, rect);
				entry.sent = rect;
			}
			i++;
		}
	}

private:
	struct Entry {
		BView*	view;
		BRect	area;
		bool	whole;
		BRect	sent;	// screen; invalid: none
		bool	told;	// the shell has sent
	};

	BWindow* _Window() const
	{
		// only ever added to windows
		return static_cast<BWindow*>(Looper());
	}

	// After the message: the window lays out while it handles it.
	void _Schedule()
	{
		if (fPending || fEntries.empty() || !fShell.IsValid())
			return;
		fPending = Looper()->PostMessage(kDirectTouchRefresh) == B_OK;
	}

	static bool _Contains(BWindow* window, BView* view)
	{
		for (int32 i = 0; i < window->CountChildren(); i++) {
			if (_Contains(window->ChildAt(i), view))
				return true;
		}
		return false;
	}

	static bool _Contains(BView* parent, BView* view)
	{
		for (BView* child = parent; child != NULL;
				child = child->NextSibling()) {
			if (child == view || _Contains(child->ChildAt(0), view))
				return true;
		}
		return false;
	}

	static BRect _ScreenRect(BWindow* window, const Entry& entry)
	{
		if (window->IsHidden())
			return BRect();
		BRect frame = window->Frame();
		if (entry.view == NULL)
			return frame;
		BView* view = entry.view;
		if (view->IsHidden())
			return BRect();
		BRect rect = entry.whole ? view->Bounds() : entry.area & view->Bounds();
		if (!rect.IsValid())
			return BRect();
		rect = view->ConvertToScreen(rect);
		// what the parents show of it
		for (BView* parent = view->Parent(); parent != NULL;
				parent = parent->Parent()) {
			rect = rect & parent->ConvertToScreen(parent->Bounds());
		}
		rect = rect & frame;
		return rect.IsValid() ? rect : BRect();
	}

	bool _Send(BView* view, BRect rect)
	{
		BMessage message(kDirectTouchMessage);
		message.AddMessenger("window", BMessenger(Looper()));
		message.AddInt64("id", (int64)(addr_t)view);
		message.AddRect("rect", rect);
		message.AddBool("direct", rect.IsValid());
		// never waits on a busy shell; what failed goes again next time
		return fShell.SendMessage(&message, (BHandler*)NULL, 0) == B_OK;
	}

	std::vector<Entry>	fEntries;
	BMessenger			fShell;
	bool				fPending;
	bool				fForce;
};


// Takes the filter's kDirectTouchRefresh, and is how the window's filter is
// found again (by its command: no RTTI needed).
class DirectTouchRefreshFilter : public BMessageFilter {
public:
	DirectTouchRefreshFilter(DirectTouchFilter* filter)
		:
		BMessageFilter(B_ANY_DELIVERY, B_ANY_SOURCE, kDirectTouchRefresh),
		fFilter(filter)
	{
	}

	virtual filter_result Filter(BMessage* message, BHandler** target)
	{
		fFilter->Refreshed();
		return B_SKIP_MESSAGE;
	}

	DirectTouchFilter* fFilter;
};


inline DirectTouchFilter*
DirectTouchFilter::For(BWindow* window)
{
	BList* filters = window->CommonFilterList();
	for (int32 i = 0; filters != NULL && i < filters->CountItems(); i++) {
		BMessageFilter* filter = (BMessageFilter*)filters->ItemAt(i);
		if (!filter->FiltersAnyCommand()
			&& filter->Command() == kDirectTouchRefresh) {
			return static_cast<DirectTouchRefreshFilter*>(filter)->fFilter;
		}
	}
	DirectTouchFilter* filter = new DirectTouchFilter;
	window->AddCommonFilter(filter);
	window->AddCommonFilter(new DirectTouchRefreshFilter(filter));
	return filter;
}

} // namespace Detail


// Direct touch: under the shell a finger that moves scrolls, and one held
// still selects. On a canvas it should draw instead. A finger that comes
// down inside a view given here is a mouse: the view gets MouseDown() where
// the finger lands, MouseMoved() as it moves (no scrolling, no locking to
// one axis) and MouseUp() where it lifts; a finger held still stays pressed
// (no selection, no edit menu). A tap is a click. Elsewhere in the window
// fingers scroll as before. The rectangle follows the view as it moves,
// resizes, hides and shows. Call with the window locked and the view
// attached; switch it off again before the view goes (a view that is
// removed or deleted is noticed at the window's next update).
// Without a shell, or with one older than this (version 4), nothing changes:
// keep the canvas usable with touch scrolling as well.
inline status_t
SetDirectTouch(BView* view, bool direct, bool multipleContacts)
{
	if (view == NULL || view->Window() == NULL)
		return B_BAD_VALUE;
	if (!view->Window()->IsLocked())
		return B_NOT_ALLOWED;
	Detail::DirectTouchFilter::For(view->Window())->Set(view, BRect(), true,
		direct);
	Detail::TouchRouteFilter::For(view->Window())->SetRaw(view, direct && multipleContacts);
	return B_OK;
}


inline status_t
SetDirectTouch(BView* view, bool direct = true)
{
	return SetDirectTouch(view, direct, false);
}


// Only \a area of the view (in its coordinates), for a view that draws
// panels and a canvas itself (a GPU surface showing a whole application).
// Call it again when the area changes; an invalid area switches it off.
inline status_t
SetDirectTouch(BView* view, BRect area)
{
	if (view == NULL || view->Window() == NULL)
		return B_BAD_VALUE;
	if (!view->Window()->IsLocked())
		return B_NOT_ALLOWED;
	Detail::DirectTouchFilter::For(view->Window())->Set(view, area, false,
		area.IsValid());
	return B_OK;
}


// The whole window (with it locked).
inline status_t
SetDirectTouch(BWindow* window, bool direct = true)
{
	if (window == NULL)
		return B_BAD_VALUE;
	if (!window->IsLocked())
		return B_NOT_ALLOWED;
	Detail::DirectTouchFilter::For(window)->Set(NULL, BRect(), true, direct);
	return B_OK;
}


// Resource compilers can emit the same declaration from an .rdef file.
inline status_t
DeclareSupport(BResources& resources)
{
	const uint8 version = 1;
	return resources.AddResource('MOBV', 1, &version, 1, "Mobile Kit");
}


inline bool
SupportsMobileView(const entry_ref& ref)
{
	BFile file(&ref, B_READ_ONLY);
	BResources resources(&file);
	size_t size = 0;
	const uint8* version = (const uint8*)resources.LoadResource('MOBV',
		(int32)1, &size);
	return version != NULL && size == 1 && *version == 1;
}


// Layout coordinates already reflect the screen's interface scale.
inline float
TargetSize()
{
	return ceilf(be_plain_font->Size() * 3.75f);
}


template<class Control>
inline Control*
TouchTarget(Control* control)
{
	BSize size = control->MinSize();
	float target = TargetSize();
	float height = fmaxf(size.height, target);
	control->SetExplicitMinSize(BSize(fmaxf(size.width, target), height));
	BSize maximum = control->MaxSize();
	control->SetExplicitMaxSize(BSize(fmaxf(maximum.width, target),
		fmaxf(maximum.height, height)));
	return control;
}


inline BButton*
Action(const char* name, const char* label, BMessage* message)
{
	return TouchTarget(new BButton(name, label, message));
}


inline BTextControl*
TextField(const char* name, const char* label, const char* text,
	BMessage* submit)
{
	return TouchTarget(new BTextControl(name, label, text, submit));
}


inline BCheckBox*
Toggle(const char* name, const char* label, BMessage* changed)
{
	return TouchTarget(new BCheckBox(name, label, changed));
}


inline BSlider*
Slider(const char* name, const char* label, BMessage* changed,
	int32 minimum, int32 maximum)
{
	return TouchTarget(new BSlider(name, label, changed, minimum, maximum,
		B_HORIZONTAL));
}


// App bars, bottom navigation and grouped actions accept ordinary BViews.
class Bar : public BGroupView {
public:
	explicit Bar(const char* name)
		:
		BGroupView(name, B_HORIZONTAL, B_USE_HALF_ITEM_SPACING)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		GroupLayout()->SetInsets(B_USE_HALF_ITEM_SPACING);
		SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	}

	BButton* AddAction(const char* name, const char* label, BMessage* message)
	{
		BButton* button = Action(name, label, message);
		GroupLayout()->AddView(button);
		return button;
	}
};


// A stack of pages for drill-down navigation. Push transfers ownership on
// success. Back returns to the previous live view and destroys the popped page.
class NavigationView : public BCardView {
public:
	explicit NavigationView(const char* name) : BCardView(name) {}

	bool Push(BView* page)
	{
		BCardLayout* layout = CardLayout();
		BLayoutItem* item = layout->AddView(page);
		if (item == NULL)
			return false;
		layout->SetVisibleItem(item);
		return true;
	}

	bool Back()
	{
		BCardLayout* layout = CardLayout();
		int32 index = layout->CountItems() - 1;
		if (index < 1)
			return false;
		BView* page = layout->ItemAt(index)->View();
		layout->SetVisibleItem(index - 1);
		layout->RemoveView(page);
		delete page;
		return true;
	}
};


class ListItem : public BStringItem {
public:
	explicit ListItem(const char* text) : BStringItem(text) {}

	virtual void Update(BView* owner, const BFont* font)
	{
		BStringItem::Update(owner, font);
		SetHeight(fmaxf(Height(), TargetSize()));
	}
};


namespace Detail {
inline BScrollView* MakeScroll(const char* name, BView* content);
}

inline BScrollView*
Scroll(const char* name, BView* content)
{
	return Detail::MakeScroll(name, content);
}


// #pragma mark - Touch surfaces (version 2)

// The original material names are part of the public API. The built-in
// skins now use neutral surfaces and rounded webOS-style command groups.
// Keep the Skin layout stable for applications supplying a custom palette.
struct Skin {
	rgb_color barTop, barBottom, barHighlight, barEdge;
	rgb_color controlTop, controlBottom, controlBorder, controlText;
	rgb_color controlEmboss;		// the highlight under engraved text (alpha)
	rgb_color pressedTop, pressedBottom;
	rgb_color selectedTop, selectedBottom, selectedText, selectedEmboss;
	rgb_color displayTop, displayBottom, displayBorder, displayText;
	rgb_color displaySecondary, displayActive;
	rgb_color trackTop, trackBottom, trackFill, playhead;
	rgb_color fillTop, fillBottom;	// the filled part of a level slider
	rgb_color knobTop, knobBottom, knobBorder;
	rgb_color fieldBackground, fieldBorder, fieldText, fieldPlaceholder;
	rgb_color pageTop, pageBottom, pageText, pageSecondary;
	rgb_color woodLight, woodDark;
	rgb_color stage;				// behind a large cover or picture
};


namespace Detail {

// "be:wheel_phase" (input_wheel_phase in Input.h, which older SDKs lack).
enum {
	kWheelPhaseNone = 0,
	kWheelPhaseBegan = 1,
	kWheelPhaseChanged = 2,
	kWheelPhaseEnded = 3
};


inline rgb_color
MakeColor(uint8 red, uint8 green, uint8 blue, uint8 alpha = 255)
{
	rgb_color color = { red, green, blue, alpha };
	return color;
}


inline Skin
SurfaceSkin(bool dark)
{
	Skin skin;
	skin.barTop = dark ? MakeColor(60, 71, 76) : MakeColor(241, 242, 240);
	skin.barBottom = dark ? MakeColor(43, 52, 57) : MakeColor(220, 223, 221);
	skin.barHighlight = MakeColor(255, 255, 255, dark ? 30 : 160);
	skin.barEdge = dark ? MakeColor(22, 28, 31) : MakeColor(172, 180, 179);
	skin.controlTop = dark ? MakeColor(83, 96, 101) : MakeColor(249, 250, 248);
	skin.controlBottom = dark ? MakeColor(63, 75, 81) : MakeColor(218, 222, 221);
	skin.controlBorder = dark ? MakeColor(23, 29, 32) : MakeColor(147, 156, 155);
	skin.controlText = dark ? MakeColor(246, 243, 234) : MakeColor(40, 50, 55);
	skin.controlEmboss = MakeColor(0, 0, 0, 0);
	skin.pressedTop = dark ? MakeColor(28, 40, 45) : MakeColor(178, 196, 197);
	skin.pressedBottom = dark ? MakeColor(40, 53, 59) : MakeColor(201, 215, 214);
	skin.selectedTop = MakeColor(27, 98, 108);
	skin.selectedBottom = MakeColor(45, 124, 129);
	skin.selectedText = MakeColor(255, 255, 255);
	skin.selectedEmboss = skin.controlEmboss;
	skin.displayTop = dark ? MakeColor(29, 37, 40) : MakeColor(227, 231, 229);
	skin.displayBottom = dark ? MakeColor(36, 45, 49) : MakeColor(243, 245, 242);
	skin.displayBorder = skin.controlBorder;
	skin.displayText = skin.controlText;
	skin.displaySecondary = dark ? MakeColor(180, 196, 198) : MakeColor(79, 95, 100);
	skin.displayActive = dark ? MakeColor(133, 215, 212) : MakeColor(18, 103, 113);
	skin.trackTop = dark ? MakeColor(91, 107, 110) : MakeColor(178, 187, 186);
	skin.trackBottom = dark ? MakeColor(71, 88, 93) : MakeColor(204, 211, 210);
	skin.trackFill = skin.displayActive;
	skin.playhead = MakeColor(227, 162, 91);
	skin.fillTop = MakeColor(48, 126, 132);
	skin.fillBottom = MakeColor(30, 105, 115);
	skin.knobTop = MakeColor(255, 255, 253);
	skin.knobBottom = MakeColor(223, 227, 224);
	skin.knobBorder = dark ? skin.controlBorder : MakeColor(123, 135, 138);
	skin.fieldBackground = dark ? MakeColor(30, 38, 42) : MakeColor(255, 255, 255);
	skin.fieldBorder = skin.controlBorder;
	skin.fieldText = skin.controlText;
	skin.fieldPlaceholder = dark ? MakeColor(171, 185, 188) : MakeColor(99, 111, 114);
	skin.pageTop = dark ? MakeColor(39, 48, 52) : MakeColor(238, 239, 237);
	skin.pageBottom = dark ? MakeColor(36, 44, 48) : MakeColor(232, 234, 232);
	skin.pageText = skin.controlText;
	skin.pageSecondary = skin.displaySecondary;
	skin.woodLight = skin.barBottom;
	skin.woodDark = skin.barEdge;
	skin.stage = MakeColor(22, 28, 31);
	return skin;
}


inline Skin AluminiumSkin() { return SurfaceSkin(false); }
inline Skin GraphiteSkin() { return SurfaceSkin(true); }

} // namespace Detail


inline bool
IsDarkPanel()
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	return (panel.red * 299 + panel.green * 587 + panel.blue * 114) / 1000 < 128;
}


// The material set that goes with the current panel colour. Views that draw
// with it repaint on B_COLORS_UPDATED to follow an Appearance change.
// The material set a window draws with: the panel's (the default), or always
// aluminium or graphite (a private browsing window, for example).
enum SkinStyle {
	B_PANEL_SKIN,
	B_ALUMINIUM_SKIN,
	B_GRAPHITE_SKIN
};


namespace Detail {

// Each window draws on its own thread, so the choice is kept per thread: in
// a Haiku TLS slot rather than a thread_local. runtime_loader has no static
// TLS block, so a thread_local in this header breaks programs whose linker
// relaxes the access to initial or local exec (Rust programs that link it
// through C++: a TPOFF64 relocation fails to load, an %fs:-4 access writes
// below the thread's slot array). A new slot reads as 0, B_PANEL_SKIN.
inline SkinStyle&
ThreadSkin()
{
	static const int32 slot = tls_allocate();
	static SkinStyle shared = B_PANEL_SKIN;
	if (slot < 0)
		return shared;
	return *reinterpret_cast<SkinStyle*>(tls_address(slot));
}


inline void
InvalidateTree(BView* view)
{
	for (; view != NULL; view = view->NextSibling()) {
		view->Invalidate();
		InvalidateTree(view->ChildAt(0));
	}
}


class SkinFilter : public BMessageFilter {
public:
	SkinFilter() : BMessageFilter('mVsk') {}

	virtual filter_result Filter(BMessage* message, BHandler** target)
	{
		ThreadSkin() = (SkinStyle)message->GetInt32("style", B_PANEL_SKIN);
		if (BWindow* window = dynamic_cast<BWindow*>(Looper()))
			InvalidateTree(window->ChildAt(0));
		return B_SKIP_MESSAGE;
	}
};

} // namespace Detail


// Gives the window's kit views another material set. Call it with the window
// locked (or before it is shown); the change applies on the window's thread,
// before its next update.
inline void
SetWindowSkin(BWindow* window, SkinStyle style)
{
	bool installed = false;
	BList* filters = window->CommonFilterList();
	for (int32 i = 0; filters != NULL && i < filters->CountItems(); i++) {
		if (dynamic_cast<Detail::SkinFilter*>(
				(BMessageFilter*)filters->ItemAt(i)) != NULL)
			installed = true;
	}
	if (!installed)
		window->AddCommonFilter(new Detail::SkinFilter);
	// a built-in style replaces a custom Skin (a later
	// SetWindowSkin(window, skin) puts one back)
	BList* all = window->CommonFilterList();
	for (int32 i = 0; all != NULL && i < all->CountItems(); i++) {
		BMessageFilter* filter = (BMessageFilter*)all->ItemAt(i);
		if (!filter->FiltersAnyCommand() && filter->Command() == 'mVcs') {
			BMessage clear('mVcs');
			window->PostMessage(&clear);
		}
	}
	BMessage message('mVsk');
	message.AddInt32("style", style);
	window->PostMessage(&message);
}


namespace Detail {

// A window's own Skin (SetWindowSkin(window, skin)) and tint (SetTint()),
// per window thread like the skin style.
inline const Skin*&
ThreadCustomSkin()
{
	static const int32 slot = tls_allocate();
	static const Skin* shared = NULL;
	if (slot < 0)
		return shared;
	return *(const Skin**)tls_address(slot);
}


// 0 for none, else 0xff000000 | rgb.
inline uint32&
ThreadTint()
{
	static const int32 slot = tls_allocate();
	static uint32 shared = 0;
	if (slot < 0)
		return shared;
	return *reinterpret_cast<uint32*>(tls_address(slot));
}


class CustomSkinFilter : public BMessageFilter {
public:
	CustomSkinFilter() : BMessageFilter('mVcs'), fSet(false) {}

	virtual filter_result Filter(BMessage* message, BHandler** target)
	{
		const void* data;
		ssize_t size;
		if (message->FindData("skin", B_RAW_TYPE, &data, &size) == B_OK
			&& size == (ssize_t)sizeof(Skin)) {
			fSkin = *(const Skin*)data;
			fSet = true;
		} else
			fSet = false;
		if (message->HasInt32("tint")) {
			ThreadTint() = (uint32)message->GetInt32("tint", 0);
		}
		ThreadCustomSkin() = fSet ? &fSkin : NULL;
		if (BWindow* window = dynamic_cast<BWindow*>(Looper()))
			InvalidateTree(window->ChildAt(0));
		return B_SKIP_MESSAGE;
	}

	Skin fSkin;
	bool fSet;
};


inline CustomSkinFilter*
InstallCustomSkinFilter(BWindow* window)
{
	BList* filters = window->CommonFilterList();
	for (int32 i = 0; filters != NULL && i < filters->CountItems(); i++) {
		if (CustomSkinFilter* filter = dynamic_cast<CustomSkinFilter*>(
				(BMessageFilter*)filters->ItemAt(i)))
			return filter;
	}
	CustomSkinFilter* filter = new CustomSkinFilter;
	window->AddCommonFilter(filter);
	return filter;
}

} // namespace Detail


// Gives the window's kit views a material set of the app's own: start from
// CurrentSkin() or one of the built-in skins and change some colours. Call it
// with the window locked (or before it is shown).
inline void
SetWindowSkin(BWindow* window, const Skin& skin)
{
	Detail::InstallCustomSkinFilter(window);
	BMessage message('mVcs');
	message.AddData("skin", B_RAW_TYPE, &skin, sizeof(Skin));
	window->PostMessage(&message);
}


// Colours what is on, selected or filled in the window's kit views (switches,
// sliders, progress, selected segments and tabs). B_TRANSPARENT_COLOR
// restores the skin's accent.
inline void
SetTint(BWindow* window, rgb_color tint)
{
	Detail::CustomSkinFilter* filter = Detail::InstallCustomSkinFilter(window);
	BMessage message('mVcs');
	if (filter->fSet)
		message.AddData("skin", B_RAW_TYPE, &filter->fSkin, sizeof(Skin));
	uint32 packed = tint.alpha == 0 ? 0 : 0xff000000u
		| ((uint32)tint.red << 16) | ((uint32)tint.green << 8) | tint.blue;
	message.AddInt32("tint", (int32)packed);
	window->PostMessage(&message);
}


// The window's tint, when it has one (on its thread).
inline bool
CurrentTint(rgb_color* tint)
{
	uint32 packed = Detail::ThreadTint();
	if (packed == 0)
		return false;
	*tint = make_color((packed >> 16) & 0xff, (packed >> 8) & 0xff,
		packed & 0xff);
	return true;
}


inline const Skin&
CurrentSkin()
{
	static const Skin aluminium = Detail::AluminiumSkin();
	static const Skin graphite = Detail::GraphiteSkin();
	if (const Skin* custom = Detail::ThreadCustomSkin())
		return *custom;
	switch (Detail::ThreadSkin()) {
		case B_ALUMINIUM_SKIN:
			return aluminium;
		case B_GRAPHITE_SKIN:
			return graphite;
		default:
			return IsDarkPanel() ? graphite : aluminium;
	}
}


// Whether the kit's views in this window draw graphite.
inline bool
IsDarkSkin()
{
	return Detail::ThreadSkin() == B_GRAPHITE_SKIN
		|| (Detail::ThreadSkin() == B_PANEL_SKIN && IsDarkPanel());
}


namespace Detail {

inline void
TintColors(rgb_color& top, rgb_color& bottom)
{
	rgb_color tint;
	if (!CurrentTint(&tint))
		return;
	top = make_color((uint8)std::min(255, tint.red + 8),
		(uint8)std::min(255, tint.green + 8),
		(uint8)std::min(255, tint.blue + 8));
	bottom = make_color((uint8)(tint.red * 0.92f), (uint8)(tint.green * 0.92f),
		(uint8)(tint.blue * 0.92f));
}

} // namespace Detail


inline rgb_color
MixColors(rgb_color from, rgb_color to, float amount)
{
	amount = fmaxf(0.0f, fminf(1.0f, amount));
	rgb_color result;
	result.red = (uint8)(from.red + (to.red - from.red) * amount + 0.5f);
	result.green = (uint8)(from.green + (to.green - from.green) * amount + 0.5f);
	result.blue = (uint8)(from.blue + (to.blue - from.blue) * amount + 0.5f);
	result.alpha = (uint8)(from.alpha + (to.alpha - from.alpha) * amount + 0.5f);
	return result;
}


namespace Detail {

inline rgb_color
ActiveText()
{
	rgb_color tint;
	if (CurrentTint(&tint)
		&& tint.red * 299 + tint.green * 587 + tint.blue * 114 >= 145000)
		return make_color(18, 27, 30);
	return CurrentSkin().selectedText;
}


inline rgb_color
FormGround()
{
	return MixColors(ui_color(B_LIST_BACKGROUND_COLOR),
		ui_color(B_LIST_ITEM_TEXT_COLOR), 0.09f);
}


inline rgb_color
SectionCaptionColor()
{
	return MixColors(FormGround(), ui_color(B_LIST_ITEM_TEXT_COLOR), 0.75f);
}


inline rgb_color
RowValueColor()
{
	return MixColors(ui_color(B_LIST_ITEM_TEXT_COLOR), make_color(44, 148, 154),
		0.62f);
}


} // namespace Detail


inline void
FillGradient(BView* view, BRect rect, rgb_color top, rgb_color bottom,
	float radius = 0)
{
	BGradientLinear gradient(rect.LeftTop(), rect.LeftBottom());
	gradient.AddColor(top, 0);
	gradient.AddColor(bottom, 255);
	if (radius > 0)
		view->FillRoundRect(rect, radius, radius, gradient);
	else
		view->FillRect(rect, gradient);
}


// Height of the visible part of a bar control. The control itself keeps the
// full TargetSize() for touch; the artwork sits centred inside it.
inline float
ControlHeight()
{
	return ceilf(be_plain_font->Size() * 2.6f);
}


// Shared geometry in layout coordinates. The user's plain font already
// incorporates the display scale. Never scale these values a second time.
struct Metrics {
	static float Space(float units = 1)
	{
		return roundf(be_plain_font->Size() * units / 2);
	}

	static float SmallRadius() { return Space(0.75f); }
	static float MediumRadius() { return ceilf(ControlHeight() * 0.32f); }
	static float LargeRadius() { return Space(2.5f); }
	static float PillRadius(BRect face) { return (face.Height() + 1) / 2; }
	static float GlyphSize() { return floorf(ControlHeight() * 0.72f); }
	static float Hairline() { return 1; }

	enum TextStyle { Title, Section, Body, Caption };

	static BFont Font(TextStyle style)
	{
		BFont font(style == Title || style == Section ? be_bold_font : be_plain_font);
		float scale = style == Title ? 1.2f : style == Caption ? 0.9f : 1;
		font.SetSize(ceilf(be_plain_font->Size() * scale));
		return font;
	}
};


// Read at the beginning of an interaction, never on each animation frame.
// Mobile preferences atomically replaces this flattened message.
inline bool
ReduceMotion()
{
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK
		|| path.Append("Mobile_settings") != B_OK)
		return false;
	BFile file(path.Path(), B_READ_ONLY);
	BMessage settings;
	return file.InitCheck() == B_OK && settings.Unflatten(&file) == B_OK
		&& settings.GetBool("reduce motion", false);
}


struct Motion {
	enum { Toggle = 150000, Settle = 200000, Transition = 240000 };
};


enum Tone {
	B_TONE_NEUTRAL,
	B_TONE_INFO,
	B_TONE_SUCCESS,
	B_TONE_WARNING,
	B_TONE_ERROR
};


inline rgb_color
ToneColor(Tone tone)
{
	switch (tone) {
		case B_TONE_INFO: return make_color(34, 98, 154);
		case B_TONE_SUCCESS: return make_color(29, 115, 80);
		case B_TONE_WARNING: return make_color(151, 84, 9);
		case B_TONE_ERROR: return make_color(173, 53, 43);
		default: return make_color(73, 92, 98);
	}
}


namespace Detail {

inline bool
Focused(BView* view)
{
	return view->IsFocus() && view->Window() != NULL
		&& (view->Window()->IsActive() || view->Window()->IsOffscreenWindow());
}


inline rgb_color
Muted(rgb_color ink, bool enabled)
{
	if (!enabled)
		ink.alpha = (uint8)(ink.alpha * 0.45f);
	return ink;
}


inline void
StateWash(BView* view, BRect face, float radius, bool pressed)
{
	view->PushState();
	view->SetDrawingMode(B_OP_ALPHA);
	rgb_color color = CurrentSkin().displayActive;
	color.alpha = pressed ? 48 : 21;
	view->SetHighColor(color);
	view->FillRoundRect(face, radius, radius);
	view->PopState();
}

} // namespace Detail


// Text cut into the material: a highlight (or shadow) one pixel below it.
inline void
DrawEngraved(BView* view, const char* text, BPoint where, rgb_color color,
	rgb_color emboss)
{
	view->PushState();
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
	if (emboss.alpha != 0) {
		view->SetHighColor(emboss);
		view->DrawString(text, where + BPoint(0, 1));
	}
	view->SetHighColor(color);
	view->DrawString(text, where);
	view->PopState();
}


// Draws a string centred in a rectangle, truncated to fit.
inline void
DrawCentered(BView* view, const char* text, BRect rect, rgb_color color,
	rgb_color emboss)
{
	BFont font;
	view->GetFont(&font);
	BString shown(text);
	font.TruncateString(&shown, B_TRUNCATE_END, rect.Width());
	font_height height;
	font.GetHeight(&height);
	float width = font.StringWidth(shown.String());
	BPoint where(floorf(rect.left + (rect.Width() - width) / 2),
		floorf((rect.top + rect.bottom - height.ascent - height.descent) / 2
			+ height.ascent));
	DrawEngraved(view, shown.String(), where, color, emboss);
}


// #pragma mark - Glyphs

// Vector symbols for transport, navigation and fields. They scale with the
// rectangle they are drawn in and need no font or resource.
enum Glyph {
	B_GLYPH_NONE = 0,
	B_GLYPH_PLAY,
	B_GLYPH_PAUSE,
	B_GLYPH_PREVIOUS,
	B_GLYPH_NEXT,
	B_GLYPH_REPEAT,
	B_GLYPH_REPEAT_ONE,
	B_GLYPH_SHUFFLE,
	B_GLYPH_BACK,
	B_GLYPH_SEARCH,
	B_GLYPH_CLEAR,
	B_GLYPH_SPEAKER,
	B_GLYPH_SPEAKER_LOUD,
	B_GLYPH_NOTE,
	// version 3
	B_GLYPH_ARROW_BACK,		// filled arrows for a browser's Back and Forward
	B_GLYPH_ARROW_FORWARD,
	B_GLYPH_RELOAD,
	B_GLYPH_STOP,
	B_GLYPH_ADD,
	B_GLYPH_PAGES,			// two pages, one over the other (open pages, tabs)
	B_GLYPH_BOOK,			// an open book (bookmarks)
	B_GLYPH_ACTION,			// an arrow out of a tray (share and actions)
	B_GLYPH_CLOCK,			// history
	B_GLYPH_FOLDER,
	B_GLYPH_STAR,
	B_GLYPH_GLASSES,		// reading list
	B_GLYPH_PRIVATE,		// a hat over glasses (private browsing)
	B_GLYPH_CHEVRON,		// a row's disclosure indicator
	B_GLYPH_CHECK,
	B_GLYPH_GLOBE,
	B_GLYPH_MORE,			// three dots
	B_GLYPH_LOCK,
	B_GLYPH_DOWNLOAD,
	// version 5: the system items of a mail client, an editor, a camera, a
	// file manager and a settings page
	B_GLYPH_COMPOSE,		// a pencil over a sheet (new message, new note)
	B_GLYPH_REPLY,
	B_GLYPH_FORWARD,
	B_GLYPH_TRASH,
	B_GLYPH_CAMERA,
	B_GLYPH_PICTURE,		// a landscape in a frame (photos)
	B_GLYPH_EDIT,			// a pencil
	B_GLYPH_INFO,			// an i in a circle
	B_GLYPH_SETTINGS,		// a gear
	B_GLYPH_UNDO,
	B_GLYPH_REDO,
	B_GLYPH_REMOVE,			// a minus
	B_GLYPH_CLOSE,			// a cross in a circle
	B_GLYPH_REWIND,
	B_GLYPH_FAST_FORWARD,
	B_GLYPH_ORGANIZE,		// a box (move to a folder, archive)
	B_GLYPH_MAIL,			// an envelope
	B_GLYPH_ATTACH,			// a paper clip
	B_GLYPH_FLAG,
	B_GLYPH_PERSON,			// contacts, accounts
	B_GLYPH_LOCATION,		// a map pin
	B_GLYPH_HOME,
	B_GLYPH_CALENDAR,
	B_GLYPH_LIST,
	B_GLYPH_GRID,
	B_GLYPH_FILTER,			// a funnel
	B_GLYPH_SORT,			// arrows up and down
	B_GLYPH_PRINT,
	B_GLYPH_HEART,
	B_GLYPH_EYE,
	B_GLYPH_MICROPHONE,
	B_GLYPH_WIFI,
	B_GLYPH_WARNING,		// an exclamation mark in a triangle
	B_GLYPH_ZOOM_IN,
	B_GLYPH_ZOOM_OUT,
	B_GLYPH_KEYBOARD,		// put the keyboard away
	B_GLYPH_LAYERS,
	B_GLYPH_BRUSH,
	B_GLYPH_CHEVRON_UP,
	B_GLYPH_CHEVRON_DOWN,
	B_GLYPH_COUNT
};


// The front page of B_GLYPH_PAGES in a glyph drawn in rect, where a count
// of pages can be written.
inline BRect
PagesGlyphFace(BRect rect)
{
	// Interior of the foreground sheet, (4, 8) to (16, 20) on its 24-unit grid.
	float unit = fminf(rect.Width(), rect.Height()) / 24;
	BPoint center((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2);
	return BRect(center.x - 8 * unit, center.y - 4 * unit,
		center.x + 4 * unit, center.y + 8 * unit);
}


namespace Detail {

// Right-to-left scripts read navigation the other way: Back points right.
inline bool
IsRightToLeft()
{
	static const bool rightToLeft = [] {
		BLanguage language;
		return BLocale::Default()->GetLanguage(&language) == B_OK
			&& language.Direction() == B_RIGHT_TO_LEFT;
	}();
	return rightToLeft;
}


// Convert logical (leading-to-trailing) coordinates to view coordinates.
// Applying the same reflection to a physical rectangle recovers its layout
// coordinates, so drawing and hit testing can share the same frames.
inline float
LayoutX(BRect bounds, float left, float width = 0)
{
	return IsRightToLeft() ? bounds.left + bounds.right - left - width : left;
}


inline BRect
LayoutRect(BRect bounds, BRect rect)
{
	rect.OffsetTo(LayoutX(bounds, rect.left, rect.Width()), rect.top);
	return rect;
}


inline Glyph
Mirrored(Glyph glyph)
{
	if (!IsRightToLeft())
		return glyph;
	switch (glyph) {
		case B_GLYPH_BACK: return B_GLYPH_CHEVRON;
		case B_GLYPH_CHEVRON: return B_GLYPH_BACK;
		case B_GLYPH_ARROW_BACK: return B_GLYPH_ARROW_FORWARD;
		case B_GLYPH_ARROW_FORWARD: return B_GLYPH_ARROW_BACK;
		default: return glyph;
	}
}

// The server draws shapes at the display density. Snap small, repeated
// features in screen coordinates so their widths do not depend on where
// the view landed. Bitmap-backed views still draw at their own resolution.
// Older SDKs have no DeviceScale().
template<class Screen>
inline auto
ScreenDensity(int) -> decltype(Screen().DeviceScale())
{
	static Screen screen;
	return screen.DeviceScale();
}


template<class Screen>
inline float
ScreenDensity(...)
{
	return 1;
}


inline float
DrawingDensity(BView* view)
{
	if (view->Window() == NULL || view->Window()->IsOffscreenWindow())
		return 1;
	return ScreenDensity<BScreen>(0);
}


// A separator over a painted surface. StrokeLine covers either one or
// two columns at 150%, depending on the column's position. A filled path
// can instead place both edges on physical pixel boundaries.
inline void
DrawDivider(BView* view, BPoint from, BPoint to)
{
	float scale = DrawingDensity(view);
	if (scale == floorf(scale)) {
		view->StrokeLine(from, to);
		return;
	}

	BPoint origin = view->ConvertToScreen(B_ORIGIN);
	float left = floorf((origin.x + from.x) * scale);
	float bottom = floorf((origin.y + to.y + 1) * scale);
	// Draw bottom rules inwards so the next row cannot cover them.
	float top = from.y == to.y ? bottom - roundf(scale)
		: floorf((origin.y + from.y) * scale);
	float right = from.x == to.x ? left + roundf(scale)
		: floorf((origin.x + to.x + 1) * scale);
	BShape line;
	line.MoveTo(BPoint(left / scale, top / scale) - origin);
	line.LineTo(BPoint(right / scale, top / scale) - origin);
	line.LineTo(BPoint(right / scale, bottom / scale) - origin);
	line.LineTo(BPoint(left / scale, bottom / scale) - origin);
	line.Close();
	view->PushState();
	view->MovePenTo(B_ORIGIN);
	view->FillShape(&line);
	view->PopState();
}


// Keep key gaps and the space bar on the pixel grid at toolbar sizes.
// The keys are holes in a single silhouette, including on gradient fills.
inline void
KeyboardShape(BView* view, BShape& shape, BRect rect)
{
	float size = fminf(rect.Width(), rect.Height());
	float pitch = size < 17 ? floorf(size / 4) : roundf(size / 6);
	float density = DrawingDensity(view);
	float key = floorf(pitch * 0.6f);
	pitch = roundf(pitch * density) / density;
	key = roundf(key * density) / density;
	float gap = pitch - key;
	int columns = size >= 17 ? 5 : 3;
	float width = pitch * columns + gap;
	float height = pitch * 3 + gap;
	BPoint origin = density == 1 ? B_ORIGIN : view->ConvertToScreen(B_ORIGIN);
	float x = (rect.left + rect.right + 1 - width) / 2;
	float y = (rect.top + rect.bottom + 1 - height) / 2;
	x = roundf((x + origin.x) * density) / density - origin.x;
	y = roundf((y + origin.y) * density) / density - origin.y;
	shape.MoveTo(BPoint(x + gap, y));
	shape.LineTo(BPoint(x + width - gap, y));
	shape.LineTo(BPoint(x + width, y + gap));
	shape.LineTo(BPoint(x + width, y + height - gap));
	shape.LineTo(BPoint(x + width - gap, y + height));
	shape.LineTo(BPoint(x + gap, y + height));
	shape.LineTo(BPoint(x, y + height - gap));
	shape.LineTo(BPoint(x, y + gap));
	shape.Close();
	auto cutKey = [&](float left, float top, float right) {
		shape.MoveTo(BPoint(left, top));
		shape.LineTo(BPoint(left, top + key));
		shape.LineTo(BPoint(right, top + key));
		shape.LineTo(BPoint(right, top));
		shape.Close();
	};
	for (int row = 0; row < 2; row++) {
		for (int col = 0; col < columns; col++) {
			float left = x + gap + col * pitch;
			cutKey(left, y + gap + row * pitch, left + key);
		}
	}
	float inset = columns == 5 ? pitch + gap : 2 * gap;
	cutKey(x + inset, y + gap + 2 * pitch, x + width - inset);
}


// Material Design Icons 7.4.47 by Pictogrammers and contributors.
// https://github.com/Templarian/MaterialDesign-SVG/tree/v7.4.47
// Outlines adapted to BShape under the Apache License, Version 2.0
// (https://www.apache.org/licenses/LICENSE-2.0).
inline void
PaintGlyph(BView* view, Glyph glyph, BRect rect, rgb_color color,
	const BGradient* gradient = NULL)
{
	// BEGIN generated glyph paths (tools/mobile-kit/import-glyphs.py)
	static const uint8 paths[] = {
		// B_GLYPH_PLAY (play)
		'M', 64, 41, 'L', 64, 153, 'L', 152, 97, 'L', 64, 41, 'Z',
		// B_GLYPH_PAUSE (pause)
		'M', 112, 152, 'L', 144, 152, 'L', 144, 40, 'L', 112, 40, 'Z', 'M', 48, 152,
		'L', 80, 152, 'L', 80, 40, 'L', 48, 40, 'L', 48, 152, 'Z',
		// B_GLYPH_PREVIOUS (skip-previous)
		'M', 48, 144, 'L', 48, 48, 'L', 64, 48, 'L', 64, 144, 'L', 48, 144, 'Z',
		'M', 76, 96, 'L', 144, 48, 'L', 144, 144, 'L', 76, 96, 'Z',
		// B_GLYPH_NEXT (skip-next)
		'M', 128, 144, 'L', 144, 144, 'L', 144, 48, 'L', 128, 48, 'Z', 'M', 48, 144,
		'L', 116, 96, 'L', 48, 48, 'L', 48, 144, 'Z',
		// B_GLYPH_REPEAT (repeat)
		'M', 136, 136, 'L', 56, 136, 'L', 56, 112, 'L', 24, 144, 'L', 56, 176, 'L',
		56, 152, 'L', 152, 152, 'L', 152, 104, 'L', 136, 104, 'Z', 'M', 56, 56, 'L',
		136, 56, 'L', 136, 80, 'L', 168, 48, 'L', 136, 16, 'L', 136, 40, 'L', 40,
		40, 'L', 40, 88, 'L', 56, 88, 'L', 56, 56, 'Z',
		// B_GLYPH_REPEAT_ONE (repeat-once)
		'M', 104, 120, 'L', 104, 72, 'L', 96, 72, 'L', 80, 80, 'L', 80, 88, 'L', 92,
		88, 'L', 92, 120, 'Z', 'M', 136, 136, 'L', 56, 136, 'L', 56, 112, 'L', 24,
		144, 'L', 56, 176, 'L', 56, 152, 'L', 152, 152, 'L', 152, 104, 'L', 136,
		104, 'Z', 'M', 56, 56, 'L', 136, 56, 'L', 136, 80, 'L', 168, 48, 'L', 136,
		16, 'L', 136, 40, 'L', 40, 40, 'L', 40, 88, 'L', 56, 88, 'L', 56, 56, 'Z',
		// B_GLYPH_SHUFFLE (shuffle)
		'M', 119, 107, 'L', 107, 119, 'L', 132, 144, 'L', 116, 160, 'L', 160, 160,
		'L', 160, 116, 'L', 144, 132, 'L', 119, 107, 'Z', 'M', 116, 32, 'L', 132,
		48, 'L', 32, 149, 'L', 43, 160, 'L', 144, 60, 'L', 160, 76, 'L', 160, 32,
		'Z', 'M', 85, 73, 'L', 43, 32, 'L', 32, 43, 'L', 73, 85, 'L', 85, 73, 'Z',
		// B_GLYPH_BACK (chevron-left)
		'M', 123, 133, 'L', 87, 96, 'L', 123, 59, 'L', 112, 48, 'L', 64, 96, 'L',
		112, 144, 'L', 123, 133, 'Z',
		// B_GLYPH_SEARCH (magnify)
		'M', 76, 24, 'C', 105, 24, 128, 47, 128, 76, 'C', 128, 89, 123, 101, 116,
		110, 'L', 118, 112, 'L', 124, 112, 'L', 164, 152, 'L', 152, 164, 'L', 112,
		124, 'L', 112, 118, 'L', 110, 116, 'C', 101, 123, 89, 128, 76, 128, 'C', 47,
		128, 24, 105, 24, 76, 'C', 24, 47, 47, 24, 76, 24, 'Z', 'M', 76, 40, 'C',
		56, 40, 40, 56, 40, 76, 'C', 40, 96, 56, 112, 76, 112, 'C', 96, 112, 112,
		96, 112, 76, 'C', 112, 56, 96, 40, 76, 40, 'Z',
		// B_GLYPH_CLEAR (close)
		'M', 152, 51, 'L', 141, 40, 'L', 96, 85, 'L', 51, 40, 'L', 40, 51, 'L', 85,
		96, 'L', 40, 141, 'L', 51, 152, 'L', 96, 107, 'L', 141, 152, 'L', 152, 141,
		'L', 107, 96, 'L', 152, 51, 'Z',
		// B_GLYPH_SPEAKER (volume-low)
		'M', 56, 72, 'L', 56, 120, 'L', 88, 120, 'L', 128, 160, 'L', 128, 32, 'L',
		88, 72, 'L', 56, 72, 'Z',
		// B_GLYPH_SPEAKER_LOUD (volume-high)
		'M', 112, 26, 'L', 112, 42, 'C', 135, 49, 152, 71, 152, 96, 'C', 152, 121,
		135, 143, 112, 150, 'L', 112, 166, 'C', 144, 159, 168, 130, 168, 96, 'C',
		168, 62, 144, 33, 112, 26, 'Z', 'M', 132, 96, 'C', 132, 82, 124, 70, 112,
		64, 'L', 112, 128, 'C', 124, 122, 132, 110, 132, 96, 'Z', 'M', 24, 72, 'L',
		24, 120, 'L', 56, 120, 'L', 96, 160, 'L', 96, 32, 'L', 56, 72, 'L', 24, 72,
		'Z',
		// B_GLYPH_NOTE (music-note)
		'M', 96, 24, 'L', 96, 108, 'C', 91, 106, 86, 104, 80, 104, 'C', 62, 104, 48,
		118, 48, 136, 'C', 48, 154, 62, 168, 80, 168, 'C', 98, 168, 112, 154, 112,
		136, 'L', 112, 56, 'L', 144, 56, 'L', 144, 24, 'L', 96, 24, 'Z',
		// B_GLYPH_ARROW_BACK (arrow-left)
		'M', 160, 88, 'L', 160, 104, 'L', 64, 104, 'L', 108, 148, 'L', 97, 159, 'L',
		33, 96, 'L', 97, 33, 'L', 108, 44, 'L', 64, 88, 'L', 160, 88, 'Z',
		// B_GLYPH_ARROW_FORWARD (arrow-right)
		'M', 32, 88, 'L', 32, 104, 'L', 128, 104, 'L', 84, 148, 'L', 95, 159, 'L',
		159, 96, 'L', 95, 33, 'L', 84, 44, 'L', 128, 88, 'L', 32, 88, 'Z',
		// B_GLYPH_RELOAD (refresh)
		'M', 141, 51, 'C', 130, 39, 114, 32, 96, 32, 'C', 61, 32, 32, 61, 32, 96,
		'C', 32, 131, 61, 160, 96, 160, 'C', 126, 160, 151, 140, 158, 112, 'L', 141,
		112, 'C', 135, 131, 117, 144, 96, 144, 'C', 69, 144, 48, 123, 48, 96, 'C',
		48, 69, 69, 48, 96, 48, 'C', 109, 48, 121, 54, 130, 62, 'L', 104, 88, 'L',
		160, 88, 'L', 160, 32, 'L', 141, 51, 'Z',
		// B_GLYPH_STOP (close)
		'M', 152, 51, 'L', 141, 40, 'L', 96, 85, 'L', 51, 40, 'L', 40, 51, 'L', 85,
		96, 'L', 40, 141, 'L', 51, 152, 'L', 96, 107, 'L', 141, 152, 'L', 152, 141,
		'L', 107, 96, 'L', 152, 51, 'Z',
		// B_GLYPH_ADD (plus)
		'M', 152, 104, 'L', 104, 104, 'L', 104, 152, 'L', 88, 152, 'L', 88, 104,
		'L', 40, 104, 'L', 40, 88, 'L', 88, 88, 'L', 88, 40, 'L', 104, 40, 'L', 104,
		88, 'L', 152, 88, 'L', 152, 104, 'Z',
		// B_GLYPH_PAGES (checkbox-multiple-blank-outline)
		'M', 32, 64, 'L', 32, 160, 'L', 128, 160, 'L', 128, 64, 'L', 32, 64, 'Z',
		'M', 16, 64, 'C', 16, 55, 23, 48, 32, 48, 'L', 128, 48, 'C', 137, 48, 144,
		55, 144, 64, 'L', 144, 160, 'C', 144, 169, 137, 176, 128, 176, 'L', 32, 176,
		'C', 23, 176, 16, 169, 16, 160, 'L', 16, 64, 'Z', 'M', 64, 32, 'L', 64, 16,
		'L', 160, 16, 'C', 169, 16, 176, 23, 176, 32, 'L', 176, 136, 'L', 160, 136,
		'L', 160, 32, 'L', 64, 32, 'Z',
		// B_GLYPH_BOOK (book-open-page-variant)
		'M', 152, 16, 'L', 112, 52, 'L', 112, 140, 'L', 152, 104, 'L', 152, 16, 'Z',
		'M', 52, 40, 'C', 36, 40, 20, 43, 8, 52, 'L', 8, 169, 'C', 8, 171, 10, 173,
		12, 173, 'C', 13, 173, 13, 173, 14, 173, 'C', 25, 168, 40, 164, 52, 164,
		'C', 68, 164, 84, 167, 96, 176, 'C', 107, 169, 126, 164, 140, 164, 'C', 153,
		164, 167, 166, 178, 172, 'C', 179, 173, 179, 173, 180, 173, 'C', 182, 173,
		184, 171, 184, 169, 'L', 184, 52, 'C', 179, 48, 174, 46, 168, 44, 'L', 168,
		152, 'C', 159, 149, 150, 148, 140, 148, 'C', 126, 148, 107, 153, 96, 160,
		'L', 96, 52, 'C', 84, 43, 68, 40, 52, 40, 'Z',
		// B_GLYPH_ACTION (export-variant)
		'M', 96, 8, 'L', 64, 40, 'L', 88, 40, 'L', 88, 112, 'L', 104, 112, 'L', 104,
		40, 'L', 128, 40, 'Z', 'M', 144, 184, 'L', 48, 184, 'C', 39, 184, 32, 177,
		32, 168, 'L', 32, 72, 'C', 32, 63, 39, 56, 48, 56, 'L', 72, 56, 'L', 72, 72,
		'L', 48, 72, 'L', 48, 168, 'L', 144, 168, 'L', 144, 72, 'L', 120, 72, 'L',
		120, 56, 'L', 144, 56, 'C', 153, 56, 160, 63, 160, 72, 'L', 160, 168, 'C',
		160, 177, 153, 184, 144, 184, 'Z',
		// B_GLYPH_CLOCK (clock-outline)
		'M', 96, 160, 'C', 131, 160, 160, 131, 160, 96, 'C', 160, 61, 131, 32, 96,
		32, 'C', 61, 32, 32, 61, 32, 96, 'C', 32, 131, 61, 160, 96, 160, 'Z', 'M',
		96, 16, 'C', 140, 16, 176, 52, 176, 96, 'C', 176, 140, 140, 176, 96, 176,
		'C', 52, 176, 16, 140, 16, 96, 'C', 16, 52, 52, 16, 96, 16, 'Z', 'M', 100,
		56, 'L', 100, 98, 'L', 136, 119, 'L', 130, 129, 'L', 88, 104, 'L', 88, 56,
		'L', 100, 56, 'Z',
		// B_GLYPH_FOLDER (folder)
		'M', 80, 32, 'L', 32, 32, 'C', 23, 32, 16, 39, 16, 48, 'L', 16, 144, 'C',
		16, 153, 23, 160, 32, 160, 'L', 160, 160, 'C', 169, 160, 176, 153, 176, 144,
		'L', 176, 64, 'C', 176, 55, 169, 48, 160, 48, 'L', 96, 48, 'L', 80, 32, 'Z',
		// B_GLYPH_STAR (star)
		'M', 96, 138, 'L', 145, 168, 'L', 132, 112, 'L', 176, 74, 'L', 118, 69, 'L',
		96, 16, 'L', 74, 69, 'L', 16, 74, 'L', 60, 112, 'L', 47, 168, 'L', 96, 138,
		'Z',
		// B_GLYPH_GLASSES (glasses)
		'M', 24, 80, 'C', 22, 80, 20, 81, 19, 82, 'C', 18, 83, 18, 85, 18, 87, 'L',
		22, 111, 'C', 23, 116, 27, 120, 32, 120, 'L', 56, 120, 'C', 61, 120, 67,
		116, 68, 111, 'L', 76, 85, 'C', 77, 84, 77, 82, 76, 82, 'C', 75, 81, 74, 80,
		72, 80, 'L', 24, 80, 'Z', 'M', 56, 136, 'L', 32, 136, 'C', 19, 136, 8, 126,
		6, 113, 'L', 2, 89, 'C', 1, 82, 3, 76, 7, 71, 'C', 11, 67, 18, 64, 24, 64,
		'L', 72, 64, 'C', 79, 64, 85, 67, 88, 72, 'C', 89, 73, 90, 74, 91, 76, 'C',
		94, 75, 98, 75, 101, 76, 'C', 102, 74, 103, 73, 104, 72, 'C', 107, 67, 113,
		64, 120, 64, 'L', 168, 64, 'C', 174, 64, 181, 67, 185, 71, 'C', 189, 76,
		191, 82, 190, 89, 'L', 186, 113, 'C', 184, 126, 173, 136, 160, 136, 'L',
		136, 136, 'C', 124, 136, 111, 126, 108, 114, 'L', 101, 93, 'C', 98, 90, 94,
		90, 91, 93, 'L', 83, 115, 'C', 81, 127, 68, 136, 56, 136, 'Z', 'M', 120, 80,
		'C', 118, 80, 117, 81, 116, 82, 'C', 115, 82, 115, 84, 116, 86, 'L', 124,
		110, 'C', 125, 116, 131, 120, 136, 120, 'L', 160, 120, 'C', 165, 120, 169,
		116, 170, 111, 'L', 174, 87, 'C', 174, 85, 174, 83, 173, 82, 'C', 172, 81,
		170, 80, 168, 80, 'L', 120, 80, 'Z',
		// B_GLYPH_PRIVATE (incognito)
		'M', 136, 104, 'C', 122, 104, 109, 115, 106, 129, 'C', 98, 126, 91, 126, 86,
		129, 'C', 83, 114, 70, 104, 56, 104, 'C', 38, 104, 24, 118, 24, 136, 'C',
		24, 154, 38, 168, 56, 168, 'C', 72, 168, 85, 155, 87, 139, 'C', 89, 137, 97,
		133, 105, 139, 'C', 107, 155, 120, 168, 136, 168, 'C', 154, 168, 168, 154,
		168, 136, 'C', 168, 118, 154, 104, 136, 104, 'Z', 'M', 56, 159, 'C', 43,
		159, 33, 149, 33, 136, 'C', 33, 123, 43, 113, 56, 113, 'C', 68, 113, 78,
		123, 78, 136, 'C', 78, 149, 68, 159, 56, 159, 'Z', 'M', 136, 159, 'C', 124,
		159, 114, 149, 114, 136, 'C', 114, 123, 124, 113, 136, 113, 'C', 149, 113,
		159, 123, 159, 136, 'C', 159, 149, 149, 159, 136, 159, 'Z', 'M', 176, 84,
		'L', 16, 84, 'L', 16, 96, 'L', 176, 96, 'L', 176, 84, 'Z', 'M', 124, 21,
		'C', 122, 17, 118, 15, 114, 16, 'L', 96, 22, 'L', 78, 16, 'L', 78, 16, 'C',
		74, 15, 69, 17, 67, 21, 'L', 48, 72, 'L', 144, 72, 'L', 124, 21, 'L', 124,
		21, 'Z',
		// B_GLYPH_CHEVRON (chevron-right)
		'M', 69, 133, 'L', 105, 96, 'L', 69, 59, 'L', 80, 48, 'L', 128, 96, 'L', 80,
		144, 'L', 69, 133, 'Z',
		// B_GLYPH_CHECK (check)
		'M', 168, 56, 'L', 72, 152, 'L', 28, 108, 'L', 39, 97, 'L', 72, 129, 'L',
		157, 45, 'L', 168, 56, 'Z',
		// B_GLYPH_GLOBE (web)
		'M', 131, 112, 'C', 132, 107, 132, 101, 132, 96, 'C', 132, 91, 132, 85, 131,
		80, 'L', 158, 80, 'C', 159, 85, 160, 90, 160, 96, 'C', 160, 102, 159, 107,
		158, 112, 'Z', 'M', 117, 156, 'C', 122, 148, 125, 138, 128, 128, 'L', 151,
		128, 'C', 144, 141, 131, 151, 117, 156, 'Z', 'M', 115, 112, 'L', 77, 112,
		'C', 76, 107, 76, 101, 76, 96, 'C', 76, 91, 76, 85, 77, 80, 'L', 115, 80,
		'C', 115, 85, 116, 91, 116, 96, 'C', 116, 101, 115, 107, 115, 112, 'Z', 'M',
		96, 160, 'C', 89, 150, 84, 139, 81, 128, 'L', 111, 128, 'C', 108, 139, 103,
		150, 96, 160, 'Z', 'M', 64, 64, 'L', 41, 64, 'C', 48, 51, 61, 40, 75, 36,
		'C', 70, 44, 67, 54, 64, 64, 'Z', 'M', 41, 128, 'L', 64, 128, 'C', 67, 138,
		70, 148, 75, 156, 'C', 61, 151, 48, 141, 41, 128, 'Z', 'M', 34, 112, 'C',
		33, 107, 32, 102, 32, 96, 'C', 32, 90, 33, 85, 34, 80, 'L', 61, 80, 'C', 60,
		85, 60, 91, 60, 96, 'C', 60, 101, 60, 107, 61, 112, 'Z', 'M', 96, 32, 'C',
		103, 42, 108, 53, 111, 64, 'L', 81, 64, 'C', 84, 53, 89, 42, 96, 32, 'Z',
		'M', 151, 64, 'L', 128, 64, 'C', 125, 54, 122, 44, 117, 36, 'C', 131, 41,
		144, 51, 151, 64, 'Z', 'M', 96, 16, 'C', 52, 16, 16, 52, 16, 96, 'C', 16,
		140, 52, 176, 96, 176, 'C', 140, 176, 176, 140, 176, 96, 'C', 176, 52, 140,
		16, 96, 16, 'Z',
		// B_GLYPH_MORE (dots-horizontal)
		'M', 128, 96, 'C', 128, 87, 135, 80, 144, 80, 'C', 153, 80, 160, 87, 160,
		96, 'C', 160, 105, 153, 112, 144, 112, 'C', 135, 112, 128, 105, 128, 96,
		'Z', 'M', 80, 96, 'C', 80, 87, 87, 80, 96, 80, 'C', 105, 80, 112, 87, 112,
		96, 'C', 112, 105, 105, 112, 96, 112, 'C', 87, 112, 80, 105, 80, 96, 'Z',
		'M', 32, 96, 'C', 32, 87, 39, 80, 48, 80, 'C', 57, 80, 64, 87, 64, 96, 'C',
		64, 105, 57, 112, 48, 112, 'C', 39, 112, 32, 105, 32, 96, 'Z',
		// B_GLYPH_LOCK (lock)
		'M', 96, 136, 'C', 105, 136, 112, 129, 112, 120, 'C', 112, 111, 105, 104,
		96, 104, 'C', 87, 104, 80, 111, 80, 120, 'C', 80, 129, 87, 136, 96, 136,
		'Z', 'M', 144, 64, 'C', 153, 64, 160, 71, 160, 80, 'L', 160, 160, 'C', 160,
		169, 153, 176, 144, 176, 'L', 48, 176, 'C', 39, 176, 32, 169, 32, 160, 'L',
		32, 80, 'C', 32, 71, 39, 64, 48, 64, 'L', 56, 64, 'L', 56, 48, 'C', 56, 26,
		74, 8, 96, 8, 'C', 118, 8, 136, 26, 136, 48, 'L', 136, 64, 'L', 144, 64,
		'Z', 'M', 96, 24, 'C', 83, 24, 72, 35, 72, 48, 'L', 72, 64, 'L', 120, 64,
		'L', 120, 48, 'C', 120, 35, 109, 24, 96, 24, 'Z',
		// B_GLYPH_DOWNLOAD (download)
		'M', 40, 160, 'L', 152, 160, 'L', 152, 144, 'L', 40, 144, 'Z', 'M', 152, 72,
		'L', 120, 72, 'L', 120, 24, 'L', 72, 24, 'L', 72, 72, 'L', 40, 72, 'L', 96,
		128, 'L', 152, 72, 'Z',
		// B_GLYPH_COMPOSE (square-edit-outline)
		'M', 40, 24, 'C', 31, 24, 24, 31, 24, 40, 'L', 24, 152, 'C', 24, 161, 31,
		168, 40, 168, 'L', 152, 168, 'C', 161, 168, 168, 161, 168, 152, 'L', 168,
		96, 'L', 152, 96, 'L', 152, 152, 'L', 40, 152, 'L', 40, 40, 'L', 96, 40,
		'L', 96, 24, 'L', 40, 24, 'Z', 'M', 142, 32, 'C', 141, 32, 139, 33, 138, 34,
		'L', 129, 43, 'L', 149, 63, 'L', 158, 54, 'C', 160, 52, 160, 48, 158, 46,
		'L', 146, 34, 'C', 145, 33, 144, 32, 142, 32, 'Z', 'M', 123, 49, 'L', 64,
		108, 'L', 64, 128, 'L', 84, 128, 'L', 143, 69, 'L', 123, 49, 'Z',
		// B_GLYPH_REPLY (reply)
		'M', 80, 72, 'L', 80, 40, 'L', 24, 96, 'L', 80, 152, 'L', 80, 119, 'C', 120,
		119, 148, 132, 168, 160, 'C', 160, 120, 136, 80, 80, 72, 'Z',
		// B_GLYPH_FORWARD (share)
		'M', 168, 96, 'L', 112, 40, 'L', 112, 72, 'C', 56, 80, 32, 120, 24, 160,
		'C', 44, 132, 72, 119, 112, 119, 'L', 112, 152, 'L', 168, 96, 'Z',
		// B_GLYPH_TRASH (delete)
		'M', 152, 32, 'L', 124, 32, 'L', 116, 24, 'L', 76, 24, 'L', 68, 32, 'L', 40,
		32, 'L', 40, 48, 'L', 152, 48, 'Z', 'M', 48, 152, 'C', 48, 161, 55, 168, 64,
		168, 'L', 128, 168, 'C', 137, 168, 144, 161, 144, 152, 'L', 144, 56, 'L',
		48, 56, 'L', 48, 152, 'Z',
		// B_GLYPH_CAMERA (camera)
		'M', 32, 32, 'L', 56, 32, 'L', 72, 16, 'L', 120, 16, 'L', 136, 32, 'L', 160,
		32, 'C', 169, 32, 176, 39, 176, 48, 'L', 176, 144, 'C', 176, 153, 169, 160,
		160, 160, 'L', 32, 160, 'C', 23, 160, 16, 153, 16, 144, 'L', 16, 48, 'C',
		16, 39, 23, 32, 32, 32, 'Z', 'M', 96, 56, 'C', 74, 56, 56, 74, 56, 96, 'C',
		56, 118, 74, 136, 96, 136, 'C', 118, 136, 136, 118, 136, 96, 'C', 136, 74,
		118, 56, 96, 56, 'Z', 'M', 96, 72, 'C', 109, 72, 120, 83, 120, 96, 'C', 120,
		109, 109, 120, 96, 120, 'C', 83, 120, 72, 109, 72, 96, 'C', 72, 83, 83, 72,
		96, 72, 'Z',
		// B_GLYPH_PICTURE (image)
		'M', 68, 108, 'L', 88, 132, 'L', 116, 96, 'L', 152, 144, 'L', 40, 144, 'Z',
		'M', 168, 152, 'L', 168, 40, 'C', 168, 31, 161, 24, 152, 24, 'L', 40, 24,
		'C', 31, 24, 24, 31, 24, 40, 'L', 24, 152, 'C', 24, 161, 31, 168, 40, 168,
		'L', 152, 168, 'C', 161, 168, 168, 161, 168, 152, 'Z',
		// B_GLYPH_EDIT (pencil)
		'M', 166, 56, 'C', 169, 53, 169, 48, 166, 45, 'L', 147, 26, 'C', 144, 23,
		139, 23, 136, 26, 'L', 121, 41, 'L', 151, 71, 'Z', 'M', 24, 138, 'L', 24,
		168, 'L', 54, 168, 'L', 142, 79, 'L', 112, 49, 'L', 24, 138, 'Z',
		// B_GLYPH_INFO (information)
		'M', 104, 72, 'L', 88, 72, 'L', 88, 56, 'L', 104, 56, 'Z', 'M', 104, 136,
		'L', 88, 136, 'L', 88, 88, 'L', 104, 88, 'Z', 'M', 96, 16, 'C', 52, 16, 16,
		52, 16, 96, 'C', 16, 140, 52, 176, 96, 176, 'C', 140, 176, 176, 140, 176,
		96, 'C', 176, 52, 140, 16, 96, 16, 'Z',
		// B_GLYPH_SETTINGS (cog)
		'M', 96, 124, 'C', 81, 124, 68, 111, 68, 96, 'C', 68, 81, 81, 68, 96, 68,
		'C', 111, 68, 124, 81, 124, 96, 'C', 124, 111, 111, 124, 96, 124, 'Z', 'M',
		155, 104, 'C', 156, 101, 156, 99, 156, 96, 'C', 156, 93, 156, 91, 155, 88,
		'L', 172, 75, 'C', 174, 74, 174, 72, 173, 70, 'L', 157, 42, 'C', 156, 40,
		154, 40, 152, 40, 'L', 132, 48, 'C', 128, 45, 124, 43, 119, 41, 'L', 116,
		19, 'C', 116, 17, 114, 16, 112, 16, 'L', 80, 16, 'C', 78, 16, 76, 17, 76,
		19, 'L', 73, 41, 'C', 68, 43, 64, 45, 60, 48, 'L', 40, 40, 'C', 38, 40, 36,
		40, 35, 42, 'L', 19, 70, 'C', 18, 72, 18, 74, 20, 75, 'L', 37, 88, 'C', 36,
		91, 36, 93, 36, 96, 'C', 36, 99, 36, 101, 37, 104, 'L', 20, 117, 'C', 18,
		118, 18, 120, 19, 122, 'L', 35, 150, 'C', 36, 152, 38, 152, 40, 152, 'L',
		60, 144, 'C', 64, 147, 68, 149, 73, 151, 'L', 76, 173, 'C', 76, 175, 78,
		176, 80, 176, 'L', 112, 176, 'C', 114, 176, 116, 175, 116, 173, 'L', 119,
		151, 'C', 124, 149, 128, 147, 132, 144, 'L', 152, 152, 'C', 154, 152, 156,
		152, 157, 150, 'L', 173, 122, 'C', 174, 120, 174, 118, 172, 117, 'L', 155,
		104, 'Z',
		// B_GLYPH_UNDO (undo-variant)
		'M', 108, 56, 'C', 137, 56, 160, 79, 160, 108, 'C', 160, 137, 137, 160, 108,
		160, 'L', 80, 160, 'L', 80, 144, 'L', 108, 144, 'C', 128, 144, 144, 128,
		144, 108, 'C', 144, 88, 128, 72, 108, 72, 'L', 63, 72, 'L', 87, 97, 'L', 76,
		108, 'L', 32, 64, 'L', 76, 20, 'L', 87, 31, 'L', 63, 56, 'L', 108, 56, 'Z',
		'M', 48, 144, 'L', 64, 144, 'L', 64, 160, 'L', 48, 160, 'L', 48, 144, 'Z',
		// B_GLYPH_REDO (redo-variant)
		'M', 84, 56, 'C', 55, 56, 32, 79, 32, 108, 'C', 32, 137, 55, 160, 84, 160,
		'L', 112, 160, 'L', 112, 144, 'L', 84, 144, 'C', 64, 144, 48, 128, 48, 108,
		'C', 48, 88, 64, 72, 84, 72, 'L', 129, 72, 'L', 105, 97, 'L', 116, 108, 'L',
		160, 64, 'L', 116, 20, 'L', 105, 31, 'L', 129, 56, 'L', 84, 56, 'Z', 'M',
		144, 144, 'L', 128, 144, 'L', 128, 160, 'L', 144, 160, 'L', 144, 144, 'Z',
		// B_GLYPH_REMOVE (minus)
		'M', 152, 104, 'L', 40, 104, 'L', 40, 88, 'L', 152, 88, 'L', 152, 104, 'Z',
		// B_GLYPH_CLOSE (close-circle)
		'M', 96, 16, 'C', 140, 16, 176, 52, 176, 96, 'C', 176, 140, 140, 176, 96,
		176, 'C', 52, 176, 16, 140, 16, 96, 'C', 16, 52, 52, 16, 96, 16, 'Z', 'M',
		125, 56, 'L', 96, 85, 'L', 67, 56, 'L', 56, 67, 'L', 85, 96, 'L', 56, 125,
		'L', 67, 136, 'L', 96, 107, 'L', 125, 136, 'L', 136, 125, 'L', 107, 96, 'L',
		136, 67, 'L', 125, 56, 'Z',
		// B_GLYPH_REWIND (rewind)
		'M', 92, 96, 'L', 160, 144, 'L', 160, 48, 'Z', 'M', 88, 144, 'L', 88, 48,
		'L', 20, 96, 'L', 88, 144, 'Z',
		// B_GLYPH_FAST_FORWARD (fast-forward)
		'M', 104, 48, 'L', 104, 144, 'L', 172, 96, 'Z', 'M', 32, 144, 'L', 100, 96,
		'L', 32, 48, 'L', 32, 144, 'Z',
		// B_GLYPH_ORGANIZE (archive)
		'M', 24, 24, 'L', 168, 24, 'L', 168, 56, 'L', 24, 56, 'L', 24, 24, 'Z', 'M',
		32, 64, 'L', 160, 64, 'L', 160, 168, 'L', 32, 168, 'L', 32, 64, 'Z', 'M',
		76, 88, 'C', 74, 88, 72, 90, 72, 92, 'L', 72, 104, 'L', 120, 104, 'L', 120,
		92, 'C', 120, 90, 118, 88, 116, 88, 'L', 76, 88, 'Z',
		// B_GLYPH_MAIL (email)
		'M', 160, 64, 'L', 96, 104, 'L', 32, 64, 'L', 32, 48, 'L', 96, 88, 'L', 160,
		48, 'Z', 'M', 160, 32, 'L', 32, 32, 'C', 23, 32, 16, 39, 16, 48, 'L', 16,
		144, 'C', 16, 153, 23, 160, 32, 160, 'L', 160, 160, 'C', 169, 160, 176, 153,
		176, 144, 'L', 176, 48, 'C', 176, 39, 169, 32, 160, 32, 'Z',
		// B_GLYPH_ATTACH (paperclip)
		'M', 132, 48, 'L', 132, 140, 'C', 132, 158, 118, 172, 100, 172, 'C', 82,
		172, 68, 158, 68, 140, 'L', 68, 40, 'C', 68, 29, 77, 20, 88, 20, 'C', 99,
		20, 108, 29, 108, 40, 'L', 108, 124, 'C', 108, 128, 104, 132, 100, 132, 'C',
		96, 132, 92, 128, 92, 124, 'L', 92, 48, 'L', 80, 48, 'L', 80, 124, 'C', 80,
		135, 89, 144, 100, 144, 'C', 111, 144, 120, 135, 120, 124, 'L', 120, 40,
		'C', 120, 22, 106, 8, 88, 8, 'C', 70, 8, 56, 22, 56, 40, 'L', 56, 140, 'C',
		56, 164, 76, 184, 100, 184, 'C', 124, 184, 144, 164, 144, 140, 'L', 144, 48,
		'L', 132, 48, 'Z',
		// B_GLYPH_FLAG (flag)
		'M', 115, 48, 'L', 112, 32, 'L', 40, 32, 'L', 40, 168, 'L', 56, 168, 'L',
		56, 112, 'L', 101, 112, 'L', 104, 128, 'L', 160, 128, 'L', 160, 48, 'L',
		115, 48, 'Z',
		// B_GLYPH_PERSON (account)
		'M', 96, 32, 'C', 114, 32, 128, 46, 128, 64, 'C', 128, 82, 114, 96, 96, 96,
		'C', 78, 96, 64, 82, 64, 64, 'C', 64, 46, 78, 32, 96, 32, 'Z', 'M', 96, 112,
		'C', 131, 112, 160, 126, 160, 144, 'L', 160, 160, 'L', 32, 160, 'L', 32,
		144, 'C', 32, 126, 61, 112, 96, 112, 'Z',
		// B_GLYPH_LOCATION (map-marker)
		'M', 96, 92, 'C', 85, 92, 76, 83, 76, 72, 'C', 76, 61, 85, 52, 96, 52, 'C',
		107, 52, 116, 61, 116, 72, 'C', 116, 83, 107, 92, 96, 92, 'Z', 'M', 96, 16,
		'C', 65, 16, 40, 41, 40, 72, 'C', 40, 114, 96, 176, 96, 176, 'C', 96, 176,
		152, 114, 152, 72, 'C', 152, 41, 127, 16, 96, 16, 'Z',
		// B_GLYPH_HOME (home)
		'M', 80, 160, 'L', 80, 112, 'L', 112, 112, 'L', 112, 160, 'L', 152, 160,
		'L', 152, 96, 'L', 176, 96, 'L', 96, 24, 'L', 16, 96, 'L', 40, 96, 'L', 40,
		160, 'L', 80, 160, 'Z',
		// B_GLYPH_CALENDAR (calendar-month)
		'M', 72, 80, 'L', 72, 96, 'L', 56, 96, 'L', 56, 80, 'L', 72, 80, 'Z', 'M',
		104, 80, 'L', 104, 96, 'L', 88, 96, 'L', 88, 80, 'L', 104, 80, 'Z', 'M',
		136, 80, 'L', 136, 96, 'L', 120, 96, 'L', 120, 80, 'L', 136, 80, 'Z', 'M',
		152, 24, 'C', 161, 24, 168, 31, 168, 40, 'L', 168, 152, 'C', 168, 161, 161,
		168, 152, 168, 'L', 40, 168, 'C', 31, 168, 24, 161, 24, 152, 'L', 24, 40,
		'C', 24, 31, 31, 24, 40, 24, 'L', 48, 24, 'L', 48, 8, 'L', 64, 8, 'L', 64,
		24, 'L', 128, 24, 'L', 128, 8, 'L', 144, 8, 'L', 144, 24, 'L', 152, 24, 'Z',
		'M', 152, 152, 'L', 152, 64, 'L', 40, 64, 'L', 40, 152, 'L', 152, 152, 'Z',
		'M', 72, 112, 'L', 72, 128, 'L', 56, 128, 'L', 56, 112, 'L', 72, 112, 'Z',
		'M', 104, 112, 'L', 104, 128, 'L', 88, 128, 'L', 88, 112, 'L', 104, 112,
		'Z', 'M', 136, 112, 'L', 136, 128, 'L', 120, 128, 'L', 120, 112, 'L', 136,
		112, 'Z',
		// B_GLYPH_LIST (format-list-bulleted)
		'M', 56, 40, 'L', 168, 40, 'L', 168, 56, 'L', 56, 56, 'L', 56, 40, 'Z', 'M',
		56, 104, 'L', 56, 88, 'L', 168, 88, 'L', 168, 104, 'L', 56, 104, 'Z', 'M',
		32, 36, 'C', 39, 36, 44, 41, 44, 48, 'C', 44, 55, 39, 60, 32, 60, 'C', 25,
		60, 20, 55, 20, 48, 'C', 20, 41, 25, 36, 32, 36, 'Z', 'M', 32, 84, 'C', 39,
		84, 44, 89, 44, 96, 'C', 44, 103, 39, 108, 32, 108, 'C', 25, 108, 20, 103,
		20, 96, 'C', 20, 89, 25, 84, 32, 84, 'Z', 'M', 56, 152, 'L', 56, 136, 'L',
		168, 136, 'L', 168, 152, 'L', 56, 152, 'Z', 'M', 32, 132, 'C', 39, 132, 44,
		137, 44, 144, 'C', 44, 151, 39, 156, 32, 156, 'C', 25, 156, 20, 151, 20,
		144, 'C', 20, 137, 25, 132, 32, 132, 'Z',
		// B_GLYPH_GRID (view-grid)
		'M', 24, 88, 'L', 88, 88, 'L', 88, 24, 'L', 24, 24, 'Z', 'M', 24, 168, 'L',
		88, 168, 'L', 88, 104, 'L', 24, 104, 'Z', 'M', 104, 168, 'L', 168, 168, 'L',
		168, 104, 'L', 104, 104, 'Z', 'M', 104, 24, 'L', 104, 88, 'L', 168, 88, 'L',
		168, 24, 'Z',
		// B_GLYPH_FILTER (filter)
		'M', 112, 96, 'L', 112, 159, 'C', 112, 161, 112, 164, 110, 166, 'C', 107,
		169, 102, 169, 98, 166, 'L', 82, 150, 'C', 80, 148, 80, 145, 80, 143, 'L',
		80, 96, 'L', 80, 96, 'L', 34, 37, 'C', 31, 34, 32, 28, 35, 26, 'C', 37, 25,
		38, 24, 40, 24, 'L', 40, 24, 'L', 152, 24, 'L', 152, 24, 'C', 154, 24, 155,
		25, 157, 26, 'C', 160, 28, 161, 34, 158, 37, 'L', 112, 96, 'L', 112, 96,
		'Z',
		// B_GLYPH_SORT (sort)
		'M', 144, 168, 'L', 112, 136, 'L', 136, 136, 'L', 136, 56, 'L', 112, 56,
		'L', 144, 24, 'L', 176, 56, 'L', 152, 56, 'L', 152, 136, 'L', 176, 136, 'Z',
		'M', 16, 152, 'L', 16, 136, 'L', 96, 136, 'L', 96, 152, 'Z', 'M', 16, 104,
		'L', 16, 88, 'L', 72, 88, 'L', 72, 104, 'Z', 'M', 16, 56, 'L', 16, 40, 'L',
		48, 40, 'L', 48, 56, 'L', 16, 56, 'Z',
		// B_GLYPH_PRINT (printer)
		'M', 144, 24, 'L', 48, 24, 'L', 48, 56, 'L', 144, 56, 'Z', 'M', 152, 96,
		'C', 148, 96, 144, 92, 144, 88, 'C', 144, 84, 148, 80, 152, 80, 'C', 156,
		80, 160, 84, 160, 88, 'C', 160, 92, 156, 96, 152, 96, 'Z', 'M', 128, 152,
		'L', 64, 152, 'L', 64, 112, 'L', 128, 112, 'Z', 'M', 152, 64, 'L', 40, 64,
		'C', 27, 64, 16, 75, 16, 88, 'L', 16, 136, 'L', 48, 136, 'L', 48, 168, 'L',
		144, 168, 'L', 144, 136, 'L', 176, 136, 'L', 176, 88, 'C', 176, 75, 165, 64,
		152, 64, 'Z',
		// B_GLYPH_HEART (heart)
		'M', 96, 171, 'L', 84, 160, 'C', 43, 123, 16, 98, 16, 68, 'C', 16, 43, 35,
		24, 60, 24, 'C', 74, 24, 87, 30, 96, 41, 'C', 105, 30, 118, 24, 132, 24,
		'C', 157, 24, 176, 43, 176, 68, 'C', 176, 98, 149, 123, 108, 160, 'L', 96,
		171, 'Z',
		// B_GLYPH_EYE (eye)
		'M', 96, 72, 'C', 83, 72, 72, 83, 72, 96, 'C', 72, 109, 83, 120, 96, 120,
		'C', 109, 120, 120, 109, 120, 96, 'C', 120, 83, 109, 72, 96, 72, 'Z', 'M',
		96, 136, 'C', 74, 136, 56, 118, 56, 96, 'C', 56, 74, 74, 56, 96, 56, 'C',
		118, 56, 136, 74, 136, 96, 'C', 136, 118, 118, 136, 96, 136, 'Z', 'M', 96,
		36, 'C', 56, 36, 22, 61, 8, 96, 'C', 22, 131, 56, 156, 96, 156, 'C', 136,
		156, 170, 131, 184, 96, 'C', 170, 61, 136, 36, 96, 36, 'Z',
		// B_GLYPH_MICROPHONE (microphone)
		'M', 96, 16, 'C', 109, 16, 120, 27, 120, 40, 'L', 120, 88, 'C', 120, 101,
		109, 112, 96, 112, 'C', 83, 112, 72, 101, 72, 88, 'L', 72, 40, 'C', 72, 27,
		83, 16, 96, 16, 'Z', 'M', 152, 88, 'C', 152, 116, 131, 140, 104, 143, 'L',
		104, 168, 'L', 88, 168, 'L', 88, 143, 'C', 61, 140, 40, 116, 40, 88, 'L',
		56, 88, 'C', 56, 110, 74, 128, 96, 128, 'C', 118, 128, 136, 110, 136, 88,
		'L', 152, 88, 'Z',
		// B_GLYPH_WIFI (wifi)
		'M', 96, 168, 'L', 125, 130, 'C', 117, 124, 107, 120, 96, 120, 'C', 85, 120,
		75, 124, 67, 130, 'L', 96, 168, 'Z', 'M', 96, 24, 'C', 64, 24, 34, 35, 10,
		53, 'L', 24, 72, 'C', 44, 57, 69, 48, 96, 48, 'C', 123, 48, 148, 57, 168,
		72, 'L', 182, 53, 'C', 158, 35, 128, 24, 96, 24, 'Z', 'M', 96, 72, 'C', 74,
		72, 54, 79, 38, 91, 'L', 53, 110, 'C', 65, 101, 80, 96, 96, 96, 'C', 112,
		96, 127, 101, 139, 110, 'L', 154, 91, 'C', 138, 79, 118, 72, 96, 72, 'Z',
		// B_GLYPH_WARNING (alert)
		'M', 104, 112, 'L', 88, 112, 'L', 88, 72, 'L', 104, 72, 'Z', 'M', 104, 144,
		'L', 88, 144, 'L', 88, 128, 'L', 104, 128, 'Z', 'M', 8, 168, 'L', 184, 168,
		'L', 96, 16, 'L', 8, 168, 'Z',
		// B_GLYPH_ZOOM_IN (magnify-plus-outline)
		'M', 124, 112, 'L', 164, 152, 'L', 152, 164, 'L', 112, 124, 'L', 112, 118,
		'L', 110, 115, 'C', 101, 123, 89, 128, 76, 128, 'C', 47, 128, 24, 105, 24,
		76, 'C', 24, 47, 47, 24, 76, 24, 'C', 105, 24, 128, 47, 128, 76, 'C', 128,
		89, 123, 101, 115, 110, 'L', 118, 112, 'L', 124, 112, 'Z', 'M', 76, 112,
		'C', 96, 112, 112, 96, 112, 76, 'C', 112, 56, 96, 40, 76, 40, 'C', 56, 40,
		40, 56, 40, 76, 'C', 40, 96, 56, 112, 76, 112, 'Z', 'M', 96, 80, 'L', 80,
		80, 'L', 80, 96, 'L', 72, 96, 'L', 72, 80, 'L', 56, 80, 'L', 56, 72, 'L',
		72, 72, 'L', 72, 56, 'L', 80, 56, 'L', 80, 72, 'L', 96, 72, 'L', 96, 80,
		'Z',
		// B_GLYPH_ZOOM_OUT (magnify-minus-outline)
		'M', 124, 112, 'L', 118, 112, 'L', 115, 110, 'C', 123, 101, 128, 89, 128,
		76, 'C', 128, 47, 105, 24, 76, 24, 'C', 47, 24, 24, 47, 24, 76, 'C', 24,
		105, 47, 128, 76, 128, 'C', 89, 128, 101, 123, 110, 115, 'L', 112, 118, 'L',
		112, 124, 'L', 152, 164, 'L', 164, 152, 'L', 124, 112, 'Z', 'M', 76, 112,
		'C', 56, 112, 40, 96, 40, 76, 'C', 40, 56, 56, 40, 76, 40, 'C', 96, 40, 112,
		56, 112, 76, 'C', 112, 96, 96, 112, 76, 112, 'Z', 'M', 56, 72, 'L', 96, 72,
		'L', 96, 80, 'L', 56, 80, 'L', 56, 72, 'Z',
		// B_GLYPH_KEYBOARD (keyboard-close)
		'M', 96, 184, 'L', 128, 152, 'L', 64, 152, 'Z', 'M', 152, 64, 'L', 136, 64,
		'L', 136, 48, 'L', 152, 48, 'Z', 'M', 152, 88, 'L', 136, 88, 'L', 136, 72,
		'L', 152, 72, 'Z', 'M', 128, 64, 'L', 112, 64, 'L', 112, 48, 'L', 128, 48,
		'Z', 'M', 128, 88, 'L', 112, 88, 'L', 112, 72, 'L', 128, 72, 'Z', 'M', 128,
		120, 'L', 64, 120, 'L', 64, 104, 'L', 128, 104, 'Z', 'M', 56, 64, 'L', 40,
		64, 'L', 40, 48, 'L', 56, 48, 'Z', 'M', 56, 88, 'L', 40, 88, 'L', 40, 72,
		'L', 56, 72, 'Z', 'M', 64, 72, 'L', 80, 72, 'L', 80, 88, 'L', 64, 88, 'Z',
		'M', 64, 48, 'L', 80, 48, 'L', 80, 64, 'L', 64, 64, 'Z', 'M', 88, 72, 'L',
		104, 72, 'L', 104, 88, 'L', 88, 88, 'Z', 'M', 88, 48, 'L', 104, 48, 'L',
		104, 64, 'L', 88, 64, 'Z', 'M', 160, 24, 'L', 32, 24, 'C', 23, 24, 16, 31,
		16, 40, 'L', 16, 120, 'C', 16, 129, 23, 136, 32, 136, 'L', 160, 136, 'C',
		169, 136, 176, 129, 176, 120, 'L', 176, 40, 'C', 176, 31, 169, 24, 160, 24,
		'Z',
		// B_GLYPH_LAYERS (layers)
		'M', 96, 128, 'L', 155, 82, 'L', 168, 72, 'L', 96, 16, 'L', 24, 72, 'L', 37,
		82, 'Z', 'M', 96, 148, 'L', 37, 102, 'L', 24, 113, 'L', 96, 169, 'L', 168,
		113, 'L', 155, 102, 'L', 96, 148, 'Z',
		// B_GLYPH_BRUSH (brush)
		'M', 166, 37, 'L', 155, 26, 'C', 152, 23, 147, 23, 144, 26, 'L', 72, 98,
		'L', 94, 120, 'L', 166, 48, 'C', 169, 45, 169, 40, 166, 37, 'Z', 'M', 56,
		112, 'C', 43, 112, 32, 123, 32, 136, 'C', 32, 146, 23, 152, 16, 152, 'C',
		23, 162, 36, 168, 48, 168, 'C', 66, 168, 80, 154, 80, 136, 'C', 80, 123, 69,
		112, 56, 112, 'Z',
		// B_GLYPH_CHEVRON_UP (chevron-up)
		'M', 59, 123, 'L', 96, 87, 'L', 133, 123, 'L', 144, 112, 'L', 96, 64, 'L',
		48, 112, 'L', 59, 123, 'Z',
		// B_GLYPH_CHEVRON_DOWN (chevron-down)
		'M', 59, 69, 'L', 96, 105, 'L', 133, 69, 'L', 144, 80, 'L', 96, 128, 'L',
		48, 80, 'L', 59, 69, 'Z',
	};
	static const uint16 offsets[] = {
		0, 0, 13, 42, 71, 97, 156, 237, 300, 322, 414, 454, 476, 557, 604, 635, 666,
		741, 781, 821, 910, 1033, 1123, 1209, 1259, 1293, 1535, 1728, 1750, 1772,
		2038, 2134, 2260, 2298, 2409, 2439, 2469, 2524, 2644, 2704, 2750, 2808,
		3038, 3119, 3200, 3216, 3288, 3311, 3334, 3396, 3459, 3577, 3611, 3670,
		3734, 3771, 3951, 4095, 4147, 4230, 4303, 4403, 4455, 4551, 4636, 4736,
		4775, 4907, 5015, 5212, 5253, 5322, 5344, 5366
	};
	// END generated glyph paths
	static_assert(sizeof(offsets) / sizeof(offsets[0]) == B_GLYPH_COUNT + 1,
		"Update the glyph paths for the new enum");

	float size = fminf(rect.Width(), rect.Height());
	if (glyph <= B_GLYPH_NONE || glyph >= B_GLYPH_COUNT || size <= 0)
		return;
	glyph = Mirrored(glyph);
	const uint8* path = paths + offsets[glyph];
	const uint8* end = paths + offsets[glyph + 1];
	BPoint origin((rect.left + rect.right - size) / 2,
		(rect.top + rect.bottom - size) / 2);
	float scale = size / (24 * 8);
	auto nextPoint = [&]() {
		BPoint point(origin.x + path[0] * scale, origin.y + path[1] * scale);
		path += 2;
		return point;
	};

	BShape shape;
	if (glyph == B_GLYPH_KEYBOARD && size >= 8) {
		KeyboardShape(view, shape, rect);
		path = end;
	}
	while (path < end) {
		switch (*path++) {
			case 'M':
				shape.MoveTo(nextPoint());
				break;
			case 'L':
				shape.LineTo(nextPoint());
				break;
			case 'C':
			{
				BPoint controls[3] = { nextPoint(), nextPoint(), nextPoint() };
				shape.BezierTo(controls);
				break;
			}
			case 'Z':
				shape.Close();
				break;
		}
	}
	view->PushState();
	view->MovePenTo(B_ORIGIN);
	view->SetFillRule(B_NONZERO);
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
	view->SetHighColor(color);
	if (gradient != NULL)
		view->FillShape(&shape, *gradient);
	else
		view->FillShape(&shape);
	view->PopState();
}

} // namespace Detail


inline void
DrawGlyph(BView* view, Glyph glyph, BRect rect, rgb_color color)
{
	if (color.alpha != 0)
		Detail::PaintGlyph(view, glyph, rect, color);
}


namespace Detail {


// #pragma mark - Version 5 helpers

// The kit's own words ("Cancel", "Delete", "Done") in the system's language:
// they are in libbe's catalog, context "MobileKit"
// (src/kits/interface/MobileKitStrings.cpp marks them).
inline const char*
KitString(const char* text)
{
	static BCatalog* catalog = new BCatalog("x-vnd.Haiku-libbe");
	return catalog->GetString(text, "MobileKit");
}

#ifdef B_MOBILE_KIT_ACCESSIBILITY
inline const char*
GlyphName(Glyph glyph)
{
	switch (glyph) {
		case B_GLYPH_PLAY: return KitString("Play");
		case B_GLYPH_PAUSE: return KitString("Pause");
		case B_GLYPH_PREVIOUS: return KitString("Previous");
		case B_GLYPH_NEXT: return KitString("Next");
		case B_GLYPH_REPEAT: return KitString("Repeat");
		case B_GLYPH_REPEAT_ONE: return KitString("Repeat one");
		case B_GLYPH_SHUFFLE: return KitString("Shuffle");
		case B_GLYPH_BACK: return KitString("Back");
		case B_GLYPH_SEARCH: return KitString("Search");
		case B_GLYPH_CLEAR: return KitString("Clear");
		case B_GLYPH_SPEAKER: return KitString("Volume");
		case B_GLYPH_SPEAKER_LOUD: return KitString("Volume up");
		case B_GLYPH_NOTE: return KitString("Music");
		case B_GLYPH_ARROW_BACK: return KitString("Back");
		case B_GLYPH_ARROW_FORWARD: return KitString("Forward");
		case B_GLYPH_RELOAD: return KitString("Reload");
		case B_GLYPH_STOP: return KitString("Stop");
		case B_GLYPH_ADD: return KitString("Add");
		case B_GLYPH_PAGES: return KitString("Pages");
		case B_GLYPH_BOOK: return KitString("Bookmarks");
		case B_GLYPH_ACTION: return KitString("Share");
		case B_GLYPH_CLOCK: return KitString("History");
		case B_GLYPH_FOLDER: return KitString("Folder");
		case B_GLYPH_STAR: return KitString("Star");
		case B_GLYPH_GLASSES: return KitString("Reading list");
		case B_GLYPH_PRIVATE: return KitString("Private browsing");
		case B_GLYPH_CHEVRON: return KitString("Show details");
		case B_GLYPH_CHECK: return KitString("Check");
		case B_GLYPH_GLOBE: return KitString("Globe");
		case B_GLYPH_MORE: return KitString("More");
		case B_GLYPH_LOCK: return KitString("Lock");
		case B_GLYPH_DOWNLOAD: return KitString("Download");
		case B_GLYPH_COMPOSE: return KitString("Compose");
		case B_GLYPH_REPLY: return KitString("Reply");
		case B_GLYPH_FORWARD: return KitString("Forward");
		case B_GLYPH_TRASH: return KitString("Trash");
		case B_GLYPH_CAMERA: return KitString("Camera");
		case B_GLYPH_PICTURE: return KitString("Picture");
		case B_GLYPH_EDIT: return KitString("Edit");
		case B_GLYPH_INFO: return KitString("Info");
		case B_GLYPH_SETTINGS: return KitString("Settings");
		case B_GLYPH_UNDO: return KitString("Undo");
		case B_GLYPH_REDO: return KitString("Redo");
		case B_GLYPH_REMOVE: return KitString("Remove");
		case B_GLYPH_CLOSE: return KitString("Close");
		case B_GLYPH_REWIND: return KitString("Rewind");
		case B_GLYPH_FAST_FORWARD: return KitString("Fast forward");
		case B_GLYPH_ORGANIZE: return KitString("Organize");
		case B_GLYPH_MAIL: return KitString("Mail");
		case B_GLYPH_ATTACH: return KitString("Attach");
		case B_GLYPH_FLAG: return KitString("Flag");
		case B_GLYPH_PERSON: return KitString("Contacts");
		case B_GLYPH_LOCATION: return KitString("Location");
		case B_GLYPH_HOME: return KitString("Home");
		case B_GLYPH_CALENDAR: return KitString("Calendar");
		case B_GLYPH_LIST: return KitString("List");
		case B_GLYPH_GRID: return KitString("Grid");
		case B_GLYPH_FILTER: return KitString("Filter");
		case B_GLYPH_SORT: return KitString("Sort");
		case B_GLYPH_PRINT: return KitString("Print");
		case B_GLYPH_HEART: return KitString("Heart");
		case B_GLYPH_EYE: return KitString("Preview");
		case B_GLYPH_MICROPHONE: return KitString("Microphone");
		case B_GLYPH_WIFI: return KitString("Wi-Fi");
		case B_GLYPH_WARNING: return KitString("Warning");
		case B_GLYPH_ZOOM_IN: return KitString("Zoom in");
		case B_GLYPH_ZOOM_OUT: return KitString("Zoom out");
		case B_GLYPH_KEYBOARD: return KitString("Keyboard");
		case B_GLYPH_LAYERS: return KitString("Layers");
		case B_GLYPH_BRUSH: return KitString("Brush");
		case B_GLYPH_CHEVRON_UP: return KitString("Up");
		case B_GLYPH_CHEVRON_DOWN: return KitString("Down");
		default: return "";
	}
}
#endif



inline float
EaseOut(float t)
{
	t = fmaxf(0.0f, fminf(1.0f, t));
	return 1 - (1 - t) * (1 - t) * (1 - t);
}


inline BMessenger
ShellMessenger()
{
	return BMessenger("application/x-vnd.airOS-MobileShell");
}


// Sends `what` to a handler every frame while it runs (animations,
// spinners, auto-repeat). The handler must be attached to a looper.
class Ticker {
public:
	Ticker() : fRunner(NULL) {}
	~Ticker() { Stop(); }

	void Start(BHandler* handler, uint32 what, bigtime_t interval = 16667)
	{
		Stop();
		BMessage message(what);
		fRunner = new BMessageRunner(BMessenger(handler), &message, interval);
		if (fRunner->InitCheck() != B_OK)
			Stop();
	}

	void Stop()
	{
		delete fRunner;
		fRunner = NULL;
	}

	bool IsRunning() const { return fRunner != NULL; }

private:
	Ticker(const Ticker&);
	Ticker& operator=(const Ticker&);

	BMessageRunner* fRunner;
};


} // namespace Detail


// A picture for a button, a segment, a tab or an activity: a bitmap or an
// HVIF vector icon. A template icon (the default) uses only its alpha: it
// is drawn in the colour of the glyphs around it, so it follows the skin
// and the pressed and selected states as the kit's glyphs do.
class Icon {
public:
	Icon() : fSource(NULL), fRendered(NULL), fTemplate(true) {}
	Icon(const Icon& other)
		: fSource(NULL), fRendered(NULL), fTemplate(true)
	{
		*this = other;
	}
	~Icon() { Clear(); }

	Icon& operator=(const Icon& other)
	{
		if (this == &other)
			return *this;
		Clear();
		fSource = other.fSource != NULL ? new BBitmap(other.fSource) : NULL;
		fVector = other.fVector;
		fTemplate = other.fTemplate;
		return *this;
	}

	void Clear()
	{
		delete fSource;
		fSource = NULL;
		fVector.clear();
		_Forget();
	}

	void SetBitmap(const BBitmap* bitmap, bool isTemplate = true)
	{
		Clear();
		if (bitmap != NULL && bitmap->IsValid())
			fSource = new BBitmap(bitmap);
		fTemplate = isTemplate;
	}

	void SetVector(const void* data, size_t size, bool isTemplate = true)
	{
		Clear();
		if (data != NULL && size > 0)
			fVector.assign((const uint8*)data, (const uint8*)data + size);
		fTemplate = isTemplate;
	}

	bool IsSet() const { return fSource != NULL || !fVector.empty(); }

	// Fits the picture into box, keeping its proportions.
	void Draw(BView* view, BRect box, rgb_color tint)
	{
		if (!IsSet() || !box.IsValid())
			return;
		int32 size = (int32)roundf(fminf(box.Width(), box.Height())) + 1;
		// A template is recolored after rasterization. Request the pixels
		// at the drawing density before applying tint, including after a
		// display scale change. Keep bitmap inputs at their native size.
		if (!fVector.empty())
			size = (int32)roundf(size * Detail::DrawingDensity(view));
		if (fRendered == NULL || fRenderedSize != size
			|| fRenderedTint.alpha != tint.alpha || (fTemplate && fRenderedTint != tint)) {
			_Render(size, tint);
		}
		if (fRendered == NULL)
			return;
		BRect source = fRendered->Bounds();
		float scale = fminf((box.Width() + 1) / (source.Width() + 1),
			(box.Height() + 1) / (source.Height() + 1));
		float width = (source.Width() + 1) * scale;
		float height = (source.Height() + 1) * scale;
		BRect target(0, 0, width - 1, height - 1);
		target.OffsetTo(floorf((box.left + box.right - width) / 2 + 0.5f),
			floorf((box.top + box.bottom - height) / 2 + 0.5f));
		view->PushState();
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		view->DrawBitmap(fRendered, source, target, B_FILTER_BITMAP_BILINEAR);
		view->PopState();
	}

private:
	void _Forget()
	{
		delete fRendered;
		fRendered = NULL;
		fRenderedSize = -1;
	}

	void _Render(int32 size, rgb_color tint)
	{
		_Forget();
		BBitmap* picture = NULL;
		if (!fVector.empty()) {
			picture = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
			if (!picture->IsValid() || BIconUtils::GetVectorIcon(
					fVector.data(), fVector.size(), picture) != B_OK) {
				delete picture;
				return;
			}
		} else {
			picture = new BBitmap(fSource->Bounds(), B_RGBA32);
			if (!picture->IsValid() || picture->ImportBits(fSource) != B_OK) {
				delete picture;
				return;
			}
		}
		if (fTemplate || tint.alpha != 255) {
			uint8* bits = (uint8*)picture->Bits();
			int32 rows = picture->Bounds().IntegerHeight() + 1;
			int32 columns = picture->Bounds().IntegerWidth() + 1;
			for (int32 y = 0; y < rows; y++) {
				uint8* pixel = bits + y * picture->BytesPerRow();
				for (int32 x = 0; x < columns; x++, pixel += 4) {
					if (fTemplate) {
						pixel[0] = tint.blue;
						pixel[1] = tint.green;
						pixel[2] = tint.red;
					}
					pixel[3] = (uint8)(pixel[3] * tint.alpha / 255);
				}
			}
		}
		fRendered = picture;
		fRenderedSize = size;
		fRenderedTint = tint;
	}

	BBitmap* fSource;
	std::vector<uint8> fVector;
	BBitmap* fRendered;
	int32 fRenderedSize = -1;
	rgb_color fRenderedTint;
	bool fTemplate;
};


// A badge with a count or a word, at the top right of a picture.
inline void
DrawBadge(BView* view, const char* text, BPoint topRight,
	Tone tone = B_TONE_NEUTRAL)
{
	if (text == NULL || text[0] == '\0')
		return;
	float size = be_plain_font->Size();
	BFont font(be_bold_font);
	font.SetSize(ceilf(size * 0.82f));
	float height = ceilf(size * 1.5f);
	float width = fmaxf(height, ceilf(font.StringWidth(text) + size * 0.9f));
	// it sticks out as far as a round one does and grows to the left: a
	// word stays over its tile
	BRect badge(topRight.x + height * 0.3f - width, topRight.y - height * 0.35f,
		topRight.x + height * 0.3f, topRight.y + height * 0.65f);
	view->PushState();
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetHighColor(CurrentSkin().selectedText);
	view->FillRoundRect(badge, height / 2, height / 2);
	view->SetHighColor(ToneColor(tone));
	view->FillRoundRect(badge.InsetByCopy(1, 1), height / 2 - 1, height / 2 - 1);
	view->SetFont(&font);
	DrawCentered(view, text, badge, Detail::MakeColor(255, 255, 255),
		Detail::MakeColor(0, 0, 0, 90));
	view->PopState();
}


namespace Detail {

// Tells, per window, whether it shows its touch layout: it hears the
// shell's B_MOBILE_VIEW_CHANGED before the window does.
class PresentationFilter : public BMessageFilter {
public:
	PresentationFilter()
		:
		BMessageFilter(B_ANY_DELIVERY, B_ANY_SOURCE, 'mVch'),
		fMobile(false)
	{
	}

	virtual filter_result Filter(BMessage* message, BHandler** target)
	{
		fMobile = message->GetBool("mobile", false);
		return B_DISPATCH_MESSAGE;
	}

	static PresentationFilter* For(BWindow* window, bool create)
	{
		BList* filters = window->CommonFilterList();
		for (int32 i = 0; filters != NULL && i < filters->CountItems(); i++) {
			if (PresentationFilter* filter = dynamic_cast<PresentationFilter*>(
					(BMessageFilter*)filters->ItemAt(i)))
				return filter;
		}
		if (!create)
			return NULL;
		PresentationFilter* filter = new PresentationFilter;
		window->AddCommonFilter(filter);
		return filter;
	}

	bool fMobile;
};


inline void
SetPresentation(BWindow* window, bool mobile)
{
	PresentationFilter::For(window, true)->fMobile = mobile;
}

} // namespace Detail


// Whether the window shows its touch layout: PrepareWindow() found a shell,
// or the shell has switched it since. Without PrepareWindow(), false.
inline bool
IsMobileView(const BWindow* window)
{
	if (window == NULL)
		return false;
	Detail::PresentationFilter* filter = Detail::PresentationFilter::For(
		const_cast<BWindow*>(window), false);
	return filter != NULL && filter->fMobile;
}


namespace Detail {

// Retain BScrollView's bars for BListView, BTextView and accessibility.
// Only the mobile presentation paints its own transient indicators.
class AdaptiveScroll : public BScrollView {
public:
	AdaptiveScroll(const char* name, BView* content, bool horizontal)
		:
		BScrollView(name, content, 0, horizontal, true, B_NO_BORDER)
	{
		SetFlags(Flags() | B_DRAW_ON_CHILDREN);
	}

	virtual void AttachedToWindow()
	{
		BScrollView::AttachedToWindow();
		Window()->AddCommonFilter(fFilter = new Watch(this));
		_Update();
	}

	virtual void DetachedFromWindow()
	{
		fTimer.Stop();
		if (Window()->RemoveCommonFilter(fFilter))
			delete fFilter;
		fFilter = NULL;
		BScrollView::DetachedFromWindow();
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what == 'mVco') {
			_Update();
			return;
		}
		if (message->what == 'mVci') {
			if (system_time() - fLast > 800000)
				fTimer.Stop();
			Invalidate();
			return;
		}
		BScrollView::MessageReceived(message);
	}

	virtual void DrawAfterChildren(BRect update)
	{
		BScrollView::DrawAfterChildren(update);
		if (!fMobile || !fTimer.IsRunning())
			return;
		PushState();
		SetDrawingMode(B_OP_ALPHA);
		rgb_color color = ui_color(B_PANEL_TEXT_COLOR);
		color.alpha = (uint8)(140 * fmaxf(0, fminf(1,
			(800000 - (system_time() - fLast)) / 200000.0f)));
		SetHighColor(color);
		for (int i = 0; i < 2; i++) {
			BScrollBar* bar = ScrollBar(i ? B_HORIZONTAL : B_VERTICAL);
			if (bar == NULL)
				continue;
			float low, high;
			bar->GetRange(&low, &high);
			if (high <= low)
				continue;
			BRect r = Bounds().InsetByCopy(3, 3);
			float track = i ? r.Width() : r.Height();
			float length = fminf(track, fmaxf(TargetSize() / 2,
				track * track / (track + high - low)));
			float offset = roundf((track - length) * (bar->Value() - low) / (high - low));
			if (i) {
				r.left += offset;
				r.right = r.left + length;
				r.top = r.bottom - 3;
			} else {
				r.top += offset;
				r.bottom = r.top + length;
				r.left = r.right - 3;
			}
			FillRoundRect(r, 2, 2);
		}
		PopState();
	}

protected:
	virtual void DoLayout()
	{
		if (!fMobile || Target() == NULL) {
			BScrollView::DoLayout();
			return;
		}
		Target()->MoveTo(0, 0);
		Target()->ResizeTo(Bounds().Width(), Bounds().Height());
	}

private:
	class Watch : public BMessageFilter {
	public:
		explicit Watch(AdaptiveScroll* view)
			:
			BMessageFilter(B_ANY_DELIVERY, B_ANY_SOURCE),
			fView(view)
		{
		}

		virtual filter_result Filter(BMessage* event, BHandler** target)
		{
			if (event->what == B_MOBILE_VIEW_CHANGED)
				fView->Window()->PostMessage('mVco', fView);
			if (fView->fMobile && (event->what == B_MOUSE_WHEEL_CHANGED
					|| event->what == B_KEY_DOWN)) {
				for (BView* v = dynamic_cast<BView*>(*target); v != NULL; v = v->Parent()) {
					if (v == fView) {
						fView->fLast = system_time();
						if (!fView->fTimer.IsRunning())
							fView->fTimer.Start(fView, 'mVci', 33333);
						break;
					}
				}
			}
			return B_DISPATCH_MESSAGE;
		}

	private:
		AdaptiveScroll* fView;
	};

	void _Update()
	{
		bool mobile = IsMobileView(Window());
		if (fMobile == mobile)
			return;
		fMobile = mobile;
		for (int i = 0; i < 2; i++) {
			BScrollBar* bar = ScrollBar(i ? B_HORIZONTAL : B_VERTICAL);
			if (bar != NULL) {
				if (mobile)
					bar->Hide();
				else
					bar->Show();
			}
		}
		InvalidateLayout();
		DoLayout();
		Invalidate();
	}

	Watch* fFilter = NULL;
	bool fMobile = false;
	bigtime_t fLast = 0;
	Ticker fTimer;
};


inline BScrollView*
MakeScroll(const char* name, BView* content)
{
	return new AdaptiveScroll(name, content, false);
}

} // namespace Detail


// #pragma mark - MetalBar

enum BarPosition {
	B_MOBILE_TOP_BAR,		// along the top of the window: dark edge below
	B_MOBILE_BOTTOM_BAR		// along the bottom: dark edge above
};


// Controls repaint their portion of the bar with the same gradient origin.
class MetalBar : public Bar {
public:
	explicit MetalBar(const char* name, BarPosition position = B_MOBILE_TOP_BAR)
		:
		Bar(name),
		fPosition(position),
		fProgress(-1)
	{
		SetFlags(Flags() | B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE
			| B_DRAW_ON_CHILDREN);
		SetViewColor(B_TRANSPARENT_COLOR);
		float inset = ceilf(be_plain_font->Size() * 0.5f);
		GroupLayout()->SetInsets(inset, 1, inset, 1);
	}

	BarPosition Position() const { return fPosition; }

	// A loading progress line along the edge towards the content: 0 to 1,
	// or below 0 to hide it.
	void SetProgress(float progress)
	{
		if (progress >= 1)
			progress = -1;
		if (progress == fProgress)
			return;
		fProgress = progress;
		BRect bounds = Bounds();
		float thickness = ProgressThickness();
		Invalidate(fPosition == B_MOBILE_TOP_BAR
			? BRect(bounds.left, bounds.bottom - thickness, bounds.right,
				bounds.bottom)
			: BRect(bounds.left, bounds.top, bounds.right,
				bounds.top + thickness));
	}

	float Progress() const { return fProgress; }

	static float ProgressThickness()
	{
		return fmaxf(2.0f, ceilf(be_plain_font->Size() / 4));
	}

	virtual void Draw(BRect update)
	{
		const Skin& skin = CurrentSkin();
		BRect bounds = Bounds();
		FillGradient(this, bounds, skin.barTop, skin.barBottom);
		PushState();
		SetDrawingMode(B_OP_ALPHA);
		if (fPosition == B_MOBILE_TOP_BAR) {
			SetHighColor(skin.barHighlight);
			StrokeLine(bounds.LeftTop(), bounds.RightTop());
			SetHighColor(skin.barEdge);
			StrokeLine(bounds.LeftBottom(), bounds.RightBottom());
		} else {
			SetHighColor(skin.barEdge);
			StrokeLine(bounds.LeftTop(), bounds.RightTop());
			SetHighColor(skin.barHighlight);
			StrokeLine(BPoint(bounds.left, bounds.top + 1),
				BPoint(bounds.right, bounds.top + 1));
		}
		PopState();
		_DrawProgress();
	}

	virtual void DrawAfterChildren(BRect update)
	{
		_DrawProgress();
	}

private:
	void _DrawProgress()
	{
		if (fProgress < 0)
			return;
		const Skin& skin = CurrentSkin();
		BRect bounds = Bounds();
		float thickness = ProgressThickness();
		BRect line = fPosition == B_MOBILE_TOP_BAR
			? BRect(bounds.left, bounds.bottom - thickness + 1, bounds.right,
				bounds.bottom)
			: BRect(bounds.left, bounds.top, bounds.right,
				bounds.top + thickness - 1);
		line.right = line.left + floorf(line.Width()
			* fmaxf(0.04f, fProgress));
		FillGradient(this, line, skin.fillTop, skin.fillBottom);
	}

	BarPosition fPosition;
	float fProgress;
};


// Fills `update` with the background of the MetalBar that contains `view`, lined
// up with the bar's own gradient. Outside a bar it fills with the panel colour.
inline void
FillBarBehind(BView* view, BRect update)
{
	for (BView* parent = view->Parent(); parent != NULL;
			parent = parent->Parent()) {
		MetalBar* bar = dynamic_cast<MetalBar*>(parent);
		if (bar == NULL)
			continue;
		const Skin& skin = CurrentSkin();
		BRect plate = view->ConvertFromScreen(
			bar->ConvertToScreen(bar->Bounds()));
		BGradientLinear gradient(plate.LeftTop(), plate.LeftBottom());
		gradient.AddColor(skin.barTop, 0);
		gradient.AddColor(skin.barBottom, 255);
		view->FillRect(update, gradient);
		return;
	}
	rgb_color color = ui_color(B_PANEL_BACKGROUND_COLOR);
	for (BView* parent = view->Parent(); parent != NULL;
			parent = parent->Parent()) {
		if (parent->ViewColor() != B_TRANSPARENT_COLOR) {
			color = parent->ViewColor();
			break;
		}
	}
	view->PushState();
	view->SetHighColor(color);
	view->FillRect(update);
	view->PopState();
}


namespace Detail {

inline void
DrawFocus(BView* view, BRect rect, float radius, float outset)
{
	view->PushState();
	view->SetHighColor(CurrentSkin().displayActive);
	view->FillRoundRect(rect.InsetByCopy(-outset, -outset), radius + outset,
		radius + outset);
	view->PopState();
}

} // namespace Detail


// A thin outline around a softly shaded face. Return the inside for fills.
inline BRect
DrawPlate(BView* view, BRect rect, float radius, rgb_color top,
	rgb_color bottom)
{
	const Skin& skin = CurrentSkin();
	view->PushState();
	view->SetHighColor(skin.controlBorder);
	view->FillRoundRect(rect, radius, radius);
	view->PopState();
	BRect face = rect.InsetByCopy(1, 1);
	FillGradient(view, face, top, bottom, fmaxf(0.0f, radius - 1));
	return face;
}


// The rectangle of visible artwork, centred vertically in a touch control.
inline BRect
VisibleRect(BRect bounds, float height = ControlHeight())
{
	height = fminf(height, bounds.Height() - 2);
	float top = floorf(bounds.top + (bounds.Height() - height) / 2);
	return BRect(bounds.left + 1, top, bounds.right - 1, top + height);
}


namespace Detail {

// Controls that paint their own contents can still share pointer feedback.
// Listen before dispatch so drags, wheel tracking and auto-repeat keep their
// usual event paths. The wash is limited to the interactive part.
class InteractiveControl : public BControl {
public:
	InteractiveControl(const char* name, const char* label, BMessage* message, uint32 flags)
		:
		BControl(name, label, message, flags | B_DRAW_ON_CHILDREN)
	{
		AddFilter(new Watch(this));
	}

	virtual void DrawAfterChildren(BRect update)
	{
		BControl::DrawAfterChildren(update);
		if (IsEnabled() && fHot.IsValid() && fHot.Intersects(update))
			StateWash(this, fHot, fminf(Metrics::MediumRadius(), fHot.Height() / 2), fDown);
	}

protected:
	virtual BRect FeedbackBounds(BPoint) { return VisibleRect(Bounds()); }

private:
	class Watch : public BMessageFilter {
	public:
		explicit Watch(InteractiveControl* control)
			:
			BMessageFilter(B_ANY_DELIVERY, B_ANY_SOURCE),
			fControl(control)
		{
		}

		virtual filter_result Filter(BMessage* message, BHandler**)
		{
			switch (message->what) {
				case B_MOUSE_DOWN:
				case B_MOUSE_UP:
				case B_MOUSE_MOVED:
					fControl->_TrackPointer(message);
					break;
			}
			return B_DISPATCH_MESSAGE;
		}

	private:
		InteractiveControl* fControl;
	};

	void _TrackPointer(BMessage* event)
	{
		BPoint point = event->GetPoint("be:view_where", BPoint(-1, -1));
		bool down = event->what == B_MOUSE_DOWN || (fDown && event->what == B_MOUSE_MOVED);
		BRect hot;
		if (event->what != B_MOUSE_UP && IsEnabled() && Bounds().Contains(point))
			hot = FeedbackBounds(point);
		if (hot != fHot || down != fDown) {
			if (fHot.IsValid())
				Invalidate(fHot);
			fHot = hot;
			fDown = down;
			if (hot.IsValid())
				Invalidate(hot);
		}
	}

	InteractiveControl(const InteractiveControl&);
	BRect fHot;
	bool fDown = false;
};


} // namespace Detail


// #pragma mark - SegmentedControl

// A row of joined buttons. As a selector (the default) one segment is
// selected, Value() is its index, and choosing another invokes the control's
// message with "index". A momentary control (transport buttons, for example)
// keeps no selection and sends each segment's own message, or the control's
// message with "index".

class SegmentedControl : public BControl {
public:
	virtual void AttachedToWindow()
	{
		BControl::AttachedToWindow();
#ifdef B_MOBILE_KIT_ACCESSIBILITY
		Detail::AttachChoices(this, B_ACCESSIBLE_ROLE_GROUP);
#endif
	}

	virtual void DetachedFromWindow()
	{
		Detail::DetachAccessible(this);
		BControl::DetachedFromWindow();
	}

	SegmentedControl(const char* name, BMessage* message,
		bool momentary = false)
		:
		BControl(name, NULL, message, B_WILL_DRAW | B_NAVIGABLE
			| B_FULL_UPDATE_ON_RESIZE),
		fMomentary(momentary),
		fPressed(-1),
		fInside(false),
		fEqualWidths(true)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		SetValueNoUpdate(momentary ? -1 : 0);
	}

	virtual ~SegmentedControl()
	{
		Detail::DetachAccessible(this);
		RemoveSegments();
	}

	int32 AddSegment(const char* label, Glyph glyph = B_GLYPH_NONE,
		BMessage* message = NULL)
	{
		Segment segment;
		segment.label = label != NULL ? label : "";
		segment.glyph = glyph;
		segment.message = message;
		segment.enabled = true;
		fSegments.push_back(segment);
		_Changed();
		return (int32)fSegments.size() - 1;
	}

	void RemoveSegments()
	{
		for (size_t i = 0; i < fSegments.size(); i++)
			delete fSegments[i].message;
		fSegments.clear();
		fPressed = -1;
		_Changed();
	}

	int32 CountSegments() const { return (int32)fSegments.size(); }

	void SetSegmentLabel(int32 index, const char* label)
	{
		if (_Valid(index) && fSegments[index].label != label) {
			fSegments[index].label = label;
			_Changed();
		}
	}

	void SetSegmentGlyph(int32 index, Glyph glyph)
	{
		if (_Valid(index) && fSegments[index].glyph != glyph) {
			fSegments[index].glyph = glyph;
			_Changed();
		}
	}

	// A picture in place of the glyph (version 5); a template icon takes
	// the segment's text colour.
	void SetSegmentIcon(int32 index, const Icon& icon)
	{
		if (_Valid(index)) {
			fSegments[index].icon = icon;
			_Changed();
		}
	}

	// A badge on the segment (version 5).
	void SetSegmentBadge(int32 index, const char* badge, Tone tone = B_TONE_NEUTRAL)
	{
		if (_Valid(index)) {
			fSegments[index].badgeTone = tone;
			fSegments[index].badge = badge;
			Invalidate();
		}
	}

	// Segments with a glyph or an icon show their label after it too
	// (version 5); by default the label of such a segment is only its name.
	void SetShowsGlyphLabels(bool show)
	{
		fGlyphLabels = show;
		_Changed();
	}

	void SetSegmentEnabled(int32 index, bool enabled)
	{
		if (_Valid(index) && fSegments[index].enabled != enabled) {
			fSegments[index].enabled = enabled;
			Invalidate();
		}
	}

	// Equal widths (the default) suit tabs; off, each segment fits its label.
	void SetEqualWidths(bool equal) { fEqualWidths = equal; _Changed(); }

	int32 Selected() const { return Value(); }
	// Selects without invoking; -1 selects nothing.
	void Select(int32 index) { SetValue(index); }

	virtual BSize MinSize()
	{
		float width = 0;
		for (size_t i = 0; i < fSegments.size(); i++)
			width += _SegmentWidth(i);
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(width, TargetSize()));
	}

	virtual BSize PreferredSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitPreferredSize(), MinSize());
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(), MinSize());
	}

	virtual void Draw(BRect update)
	{
		const Skin& skin = CurrentSkin();
		FillBarBehind(this, update);
		if (fSegments.empty())
			return;
		BRect plate = VisibleRect(Bounds());
		float radius = fminf(plate.Height() / 2, Metrics::MediumRadius());
		if (IsEnabled() && Detail::Focused(this))
			Detail::DrawFocus(this, plate, radius, 1);
		BRect face = DrawPlate(this, plate, radius, skin.controlTop,
			skin.controlBottom);
		BFont font(be_bold_font);
		font.SetSize(be_plain_font->Size());
		SetFont(&font);
		for (int32 i = 0; i < (int32)fSegments.size(); i++) {
			BRect segment = _SegmentRect(i, face);
			bool selected = !fMomentary && i == Value();
			bool pressed = i == fPressed && fInside;
			if (selected || pressed) {
				PushState();
				BRegion clip(segment);
				ConstrainClippingRegion(&clip);
				rgb_color top = selected ? skin.selectedTop : skin.pressedTop;
				rgb_color bottom = selected ? skin.selectedBottom : skin.pressedBottom;
				if (selected)
					Detail::TintColors(top, bottom);
				FillGradient(this, face, top, bottom, fmaxf(0.0f, radius - 1));
				PopState();
			}
			Segment& item = fSegments[i];
			if (IsEnabled() && item.enabled && (i == fHover || pressed))
				Detail::StateWash(this, segment, radius, pressed);
			rgb_color text = selected ? Detail::ActiveText() : skin.controlText;
			rgb_color emboss = selected ? skin.selectedEmboss
				: skin.controlEmboss;
			if (!item.enabled || !IsEnabled())
				text.alpha = 90;
			bool pictured = item.glyph != B_GLYPH_NONE || item.icon.IsSet();
			if (pictured) {
				float glyph = floorf(face.Height() * 0.74f);
				bool labelled = fGlyphLabels && !item.label.IsEmpty();
				float labelWidth = labelled ? StringWidth(item.label.String())
					+ glyph * 0.4f : 0;
				BRect box(0, 0, glyph, glyph);
				box.OffsetTo(floorf((segment.left + segment.right - glyph
					- labelWidth) / 2), floorf((face.top + face.bottom - glyph)
					/ 2));
				BRect caption(box.right + glyph * 0.4f, segment.top,
					box.right + labelWidth, segment.bottom);
				box = Detail::LayoutRect(segment, box);
				if (item.icon.IsSet()) {
					item.icon.Draw(this, box, text);
				} else {
					DrawGlyph(this, item.glyph, box.OffsetByCopy(0, 1), emboss);
					DrawGlyph(this, item.glyph, box, text);
				}
				if (labelled) {
					DrawCentered(this, item.label.String(),
						Detail::LayoutRect(segment, caption), text, emboss);
				}
			} else {
				DrawCentered(this, item.label.String(),
					segment.InsetByCopy(4, 0), text, emboss);
			}
		}
		// Paint over both neighboring fills before drawing badges.
		SetHighColor(skin.controlBorder);
		for (int32 i = 1; i < (int32)fSegments.size(); i++) {
			BRect segment = _SegmentRect(i, face);
			float x = Detail::IsRightToLeft() ? segment.right + 1 : segment.left - 1;
			Detail::DrawDivider(this, BPoint(x, plate.top), BPoint(x, plate.bottom));
		}
		for (size_t i = 0; i < fSegments.size(); i++) {
			if (fSegments[i].badge.IsEmpty())
				continue;
			BRect segment = _SegmentRect(i, plate);
			DrawBadge(this, fSegments[i].badge.String(),
				BPoint(Detail::LayoutX(segment, segment.right
					- be_plain_font->Size() * 0.6f), plate.top), fSegments[i].badgeTone);
		}
	}

	virtual void MouseDown(BPoint where)
	{
		if (!IsEnabled())
			return;
		int32 index = SegmentAt(where);
		if (index < 0 || !fSegments[index].enabled)
			return;
		fPressed = index;
		fInside = true;
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS
			| B_NO_POINTER_HISTORY);
		Invalidate();
	}

	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
	{
		if (fPressed < 0) {
			int32 hover = transit != B_EXITED_VIEW ? SegmentAt(where) : -1;
			if (hover != fHover) {
				fHover = hover;
				Invalidate();
			}
			return;
		}
		bool inside = SegmentAt(where) == fPressed;
		if (inside != fInside) {
			fInside = inside;
			Invalidate();
		}
	}

	virtual void MouseUp(BPoint where)
	{
		int32 index = fPressed;
		fPressed = -1;
		Invalidate();
		if (index >= 0 && SegmentAt(where) == index)
			Choose(index);
	}

	virtual void KeyDown(const char* bytes, int32 numBytes)
	{
		int32 count = (int32)fSegments.size();
		if (count == 0 || numBytes != 1) {
			BControl::KeyDown(bytes, numBytes);
			return;
		}
		int32 current = Value() < 0 ? 0 : Value();
		switch (bytes[0]) {
			case B_LEFT_ARROW:
				if (!fMomentary)
					Choose(current + (Detail::IsRightToLeft() ? 1 : -1));
				break;
			case B_RIGHT_ARROW:
				if (!fMomentary)
					Choose(current + (Detail::IsRightToLeft() ? -1 : 1));
				break;
			case B_SPACE:
			case B_ENTER:
				Choose(current);
				break;
			default:
				BControl::KeyDown(bytes, numBytes);
		}
	}

	int32 SegmentAt(BPoint where) const
	{
		BRect face = VisibleRect(Bounds()).InsetByCopy(1, 1);
		if (!Bounds().Contains(where))
			return -1;
		for (int32 i = 0; i < (int32)fSegments.size(); i++) {
			BRect segment = _SegmentRect(i, face);
			if (where.x >= segment.left - 1 && where.x <= segment.right + 1)
				return i;
		}
		return -1;
	}

	// Selects (a selector) and sends the segment's message, as a tap does.
	void Choose(int32 index)
	{
		if (!IsEnabled() || !_Valid(index) || !fSegments[index].enabled)
			return;
		if (!fMomentary)
			SetValue(index);
		BMessage* own = fSegments[index].message;
		if (own == NULL && Message() == NULL)
			return;
		BMessage message(own != NULL ? *own : *Message());
		message.AddInt32("index", index);
		Invoke(&message);
	}

private:
#ifdef B_MOBILE_KIT_ACCESSIBILITY
	friend class Detail::ChoiceAccessible<SegmentedControl>;

	int32 _ChoiceCount() const { return CountSegments(); }

	void _DescribeChoice(int32 index, Detail::AccessibleChoice& item)
	{
		const Segment& segment = fSegments[index];
		item.name = segment.label.IsEmpty() ? Detail::GlyphName(segment.glyph)
			: segment.label.String();
		item.value = segment.badge;
		item.frame = _SegmentRect(index, VisibleRect(Bounds()).InsetByCopy(1, 1));
		if (!fMomentary) {
			item.role = B_ACCESSIBLE_ROLE_RADIO_BUTTON;
			item.states |= B_ACCESSIBLE_STATE_CHECKABLE | B_ACCESSIBLE_STATE_SELECTABLE;
			if (Selected() == index)
				item.states |= B_ACCESSIBLE_STATE_SELECTED | B_ACCESSIBLE_STATE_CHECKED;
		}
		if (!IsEnabled() || !segment.enabled)
			item.states |= B_ACCESSIBLE_STATE_DISABLED;
	}

	void _ActOnChoice(int32 index, bool close, accessible_action action)
	{
		Choose(index);
	}
#endif

	struct Segment {
		BString label;
		Glyph glyph;
		BMessage* message;
		bool enabled;
		Icon icon;
		BString badge;
		Tone badgeTone = B_TONE_NEUTRAL;
	};

	int32 fHover = -1;
	bool fGlyphLabels = false;

	bool _Valid(int32 index) const
	{
		return index >= 0 && index < (int32)fSegments.size();
	}

	void _Changed()
	{
		InvalidateLayout();
		Invalidate();
	}

	float _NaturalWidth(size_t index) const
	{
		const Segment& segment = fSegments[index];
		if ((segment.glyph != B_GLYPH_NONE || segment.icon.IsSet())
			&& !(fGlyphLabels && !segment.label.IsEmpty()))
			return ceilf(TargetSize() * 1.25f);
		if (segment.glyph != B_GLYPH_NONE || segment.icon.IsSet()) {
			BFont font(be_bold_font);
			font.SetSize(be_plain_font->Size());
			return ceilf(TargetSize() * 0.9f + font.StringWidth(
				segment.label.String()) + be_plain_font->Size() * 2);
		}
		BFont font(be_bold_font);
		font.SetSize(be_plain_font->Size());
		return fmaxf(ceilf(TargetSize() * 1.4f),
			ceilf(font.StringWidth(segment.label.String())
				+ be_plain_font->Size() * 2.4f));
	}

	float _SegmentWidth(size_t index) const
	{
		if (!fEqualWidths)
			return _NaturalWidth(index);
		float width = 0;
		for (size_t i = 0; i < fSegments.size(); i++)
			width = fmaxf(width, _NaturalWidth(i));
		return width;
	}

	BRect _SegmentRect(int32 index, BRect face) const
	{
		float natural = 0;
		for (size_t i = 0; i < fSegments.size(); i++)
			natural += _SegmentWidth(i);
		float scale = natural > 0 ? (face.Width() + 1) / natural : 1;
		float left = face.left;
		for (int32 i = 0; i < index; i++)
			left += _SegmentWidth(i) * scale;
		float right = face.left - 1;
		for (int32 i = 0; i <= index; i++)
			right += _SegmentWidth(i) * scale;
		return Detail::LayoutRect(face, BRect(roundf(left) + (index > 0 ? 1 : 0),
			face.top, roundf(right), face.bottom));
	}

	std::vector<Segment> fSegments;
	bool fMomentary;
	int32 fPressed;
	bool fInside;
	bool fEqualWidths;
};


// #pragma mark - MetalButton

enum ButtonShape {
	B_ROUNDED_BUTTON,	// a plain bar button
	B_PILL_BUTTON,		// fully round ends
	B_BACK_BUTTON,		// directional chevron and the previous page name
	B_PLAIN_BUTTON		// toolbar glyph with press feedback
};


class MetalButton : public BControl {
public:
	MetalButton(const char* name, const char* label, BMessage* message,
		ButtonShape shape = B_ROUNDED_BUTTON, Glyph glyph = B_GLYPH_NONE)
		:
		BControl(name, label, message, B_WILL_DRAW | B_NAVIGABLE
			| B_FULL_UPDATE_ON_RESIZE),
		fShape(shape),
		fGlyph(glyph),
		fPressed(false),
		fInside(false)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	void SetGlyph(Glyph glyph) { fGlyph = glyph; InvalidateLayout(); Invalidate(); }
	ButtonShape Shape() const { return fShape; }
	Glyph GetGlyph() const { return fGlyph; }

	void SetAccessibleName(const char* name)
	{
#ifdef B_MOBILE_KIT_ACCESSIBILITY
		BAccessible::SetName(this, name);
#endif
	}

	// A picture in place of the glyph (version 5): a template icon takes
	// the colour of the button's text.
	using BControl::SetIcon;

	void SetIcon(const Icon& icon)
	{
		fIcon = icon;
		InvalidateLayout();
		Invalidate();
	}

	void SetIconBitmap(const BBitmap* bitmap, bool isTemplate = true)
	{
		fIcon.SetBitmap(bitmap, isTemplate);
		InvalidateLayout();
		Invalidate();
	}

	void SetVectorIcon(const void* data, size_t size, bool isTemplate = true)
	{
		fIcon.SetVector(data, size, isTemplate);
		InvalidateLayout();
		Invalidate();
	}

	// A badge with a count or a word at the top right (version 5);
	// NULL or "" removes it.
	void SetBadge(const char* badge, Tone tone = B_TONE_NEUTRAL)
	{
		fBadgeTone = tone;
		fBadge = badge;
		Invalidate();
	}

	const char* Badge() const { return fBadge.String(); }

	// The primary button of a bar's main action, Done or Save (version 5).
	void SetProminent(bool prominent)
	{
		fProminent = prominent;
		Invalidate();
	}

	// Short text written inside the glyph, such as the count of open pages
	// on B_GLYPH_PAGES.
	void SetGlyphText(const char* text)
	{
		if (fGlyphText == text)
			return;
		fGlyphText = text;
		Invalidate();
	}

	// A persistent highlight for
	// a mode that is on.
	void SetHighlighted(bool highlighted)
	{
		if (fHighlighted == highlighted)
			return;
		fHighlighted = highlighted;
		Invalidate();
	}

	virtual void SetLabel(const char* label)
	{
		BControl::SetLabel(label);
		InvalidateLayout();
	}

	virtual BSize MinSize()
	{
		BFont font(be_bold_font);
		font.SetSize(be_plain_font->Size());
		float width = be_plain_font->Size() * 2;
		if (Label() != NULL && Label()[0] != '\0')
			width += font.StringWidth(Label());
		if (fGlyph != B_GLYPH_NONE || fIcon.IsSet())
			width += ControlHeight() * (fShape == B_PLAIN_BUTTON ? 0.86f : 0.72f);
		if (fShape == B_BACK_BUTTON)
			width += ControlHeight() * 0.3f;
		if (fShape == B_PLAIN_BUTTON && (Label() == NULL || Label()[0] == '\0'))
			width = TargetSize() * 1.1f;
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(ceilf(fmaxf(width, TargetSize())), TargetSize()));
	}

	virtual BSize PreferredSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitPreferredSize(), MinSize());
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(), MinSize());
	}

	virtual void Draw(BRect update)
	{
		const Skin& skin = CurrentSkin();
		FillBarBehind(this, update);
		BRect plate = VisibleRect(Bounds());
		bool down = IsEnabled() && ((fPressed && fInside) || fHighlighted);
		rgb_color top = down ? skin.pressedTop : skin.controlTop;
		rgb_color bottom = down ? skin.pressedBottom : skin.controlBottom;
		if (fProminent) {
			top = skin.fillTop;
			bottom = skin.fillBottom;
			Detail::TintColors(top, bottom);
			if (down) {
				top = MixColors(top, make_color(0, 0, 0), 0.2f);
				bottom = MixColors(bottom, make_color(0, 0, 0), 0.2f);
			}
		}
		float radius = fShape == B_ROUNDED_BUTTON
			? fminf(plate.Height() / 2, Metrics::MediumRadius())
			: Metrics::PillRadius(plate);
		if (IsEnabled() && Detail::Focused(this))
			Detail::DrawFocus(this, plate, radius, 2);
		BRect content = plate;
		rgb_color text = fProminent ? Detail::ActiveText() : skin.controlText;
		if (!IsEnabled())
			text.alpha = 90;
		if (fShape == B_PLAIN_BUTTON || fShape == B_BACK_BUTTON) {
			if (down || fProminent || (IsEnabled() && Detail::Focused(this)))
				DrawPlate(this, plate, plate.Height() / 2, top, bottom);
			if (fShape == B_BACK_BUTTON) {
				float side = floorf(plate.Height() * 0.62f);
				BRect box(0, 0, side, side);
				box.OffsetTo(plate.left + 2, floorf((plate.top + plate.bottom - side) / 2));
				DrawGlyph(this, B_GLYPH_BACK, Detail::LayoutRect(plate, box), text);
				content.left = box.right;
				content.right -= 4;
				content = Detail::LayoutRect(plate, content);
			}
		} else {
			DrawPlate(this, plate, radius, top, bottom);
		}
		if (IsEnabled() && fHover && !down)
			Detail::StateWash(this, plate, radius, false);
		BFont font = Metrics::Font(Metrics::Section);
		SetFont(&font);
		float glyph = floorf(plate.Height()
			* (fShape == B_PLAIN_BUTTON ? 0.86f : 0.72f));
		bool hasLabel = Label() != NULL && Label()[0] != '\0';
		if (fGlyph != B_GLYPH_NONE || fIcon.IsSet()) {
			float labelWidth = hasLabel ? font.StringWidth(Label())
				+ glyph * 0.4f : 0;
			float left = floorf((content.left + content.right
				- glyph - labelWidth) / 2);
			BRect box(left, floorf((plate.top + plate.bottom - glyph) / 2),
				left + glyph, floorf((plate.top + plate.bottom + glyph) / 2));
			rgb_color glyphColor = text;
			if (fShape == B_PLAIN_BUTTON && fHighlighted) {
				glyphColor = skin.displayActive;
				glyphColor.alpha = text.alpha;
			}
			if (fIcon.IsSet()) {
				fIcon.Draw(this, box, glyphColor);
			} else {
				DrawGlyph(this, fGlyph, box.OffsetByCopy(0, 1),
					skin.controlEmboss);
				DrawGlyph(this, fGlyph, box, glyphColor);
			}
			if (!fGlyphText.IsEmpty()) {
				BRect face = fGlyph == B_GLYPH_PAGES ? PagesGlyphFace(box) : box;
				BFont small(be_bold_font);
				small.SetSize(fmaxf(7.0f, face.Height() * 0.62f));
				SetFont(&small);
				DrawCentered(this, fGlyphText.String(), face.OffsetByCopy(0, 0.5f),
					glyphColor, skin.controlEmboss);
				SetFont(&font);
			}
			content.left = box.right + glyph * 0.4f;
			if (hasLabel)
				content.right = box.right + labelWidth;
		}
		if (hasLabel)
			DrawCentered(this, Label(), content, text,
				fProminent ? skin.selectedEmboss : skin.controlEmboss);
		if (!fBadge.IsEmpty()) {
			DrawBadge(this, fBadge.String(), BPoint(plate.right
				- be_plain_font->Size() * 0.6f, plate.top), fBadgeTone);
		}
	}

	virtual void AttachedToWindow()
	{
		BControl::AttachedToWindow();
		Detail::AttachAccessible(this);
	}

	virtual void DetachedFromWindow()
	{
		Detail::DetachAccessible(this);
		BControl::DetachedFromWindow();
	}

	virtual void MouseDown(BPoint where)
	{
		if (!IsEnabled())
			return;
		fPressed = fInside = true;
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS
			| B_NO_POINTER_HISTORY);
		Invalidate();
	}

	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
	{
		if (!fPressed) {
			bool hover = transit != B_EXITED_VIEW && Bounds().Contains(where);
			if (hover != fHover) {
				fHover = hover;
				Invalidate();
			}
			return;
		}
		bool inside = Bounds().Contains(where);
		if (inside != fInside) {
			fInside = inside;
			Invalidate();
		}
	}

	virtual void MouseUp(BPoint where)
	{
		if (!fPressed)
			return;
		fPressed = false;
		Invalidate();
		fHover = false;
		if (IsEnabled() && Bounds().Contains(where))
			Invoke();
	}

	virtual void KeyDown(const char* bytes, int32 numBytes)
	{
		if (!IsEnabled())
			return;
		if (numBytes == 1 && (bytes[0] == B_SPACE || bytes[0] == B_ENTER))
			Invoke();
		else
			BControl::KeyDown(bytes, numBytes);
	}

private:
	ButtonShape fShape;
	Glyph fGlyph;
	bool fHover = false;
	bool fPressed;
	bool fInside;
	bool fHighlighted = false;
	BString fGlyphText;
	Icon fIcon;
	BString fBadge;
	Tone fBadgeTone = B_TONE_NEUTRAL;
	bool fProminent = false;
};


inline bool
Detail::InvokeBack(BView* view)
{
	if (view->IsHidden())
		return false;
	MetalButton* button = dynamic_cast<MetalButton*>(view);
	if (button != NULL && button->Shape() == B_BACK_BUTTON && button->IsEnabled())
		return button->Invoke() == B_OK;
	for (int32 i = view->CountChildren() - 1; i >= 0; i--) {
		if (InvokeBack(view->ChildAt(i)))
			return true;
	}
	return false;
}



// #pragma mark - NowPlayingDisplay

// The media player status panel: the cover on the left, the title between artist
// and album on the first line, then repeat, the elapsed time, a scrubber with
// a playhead, the remaining time and shuffle. Taps are reported with the
// messages set for each part (to the target, or else the window):
// B_DISPLAY_SEEK gets "fraction" (float, 0 to 1) and "position" (bigtime_t)
// when a drag along the scrubber ends.
class NowPlayingDisplay : public BView {
public:
	virtual void AttachedToWindow()
	{
		BView::AttachedToWindow();
#ifdef B_MOBILE_KIT_ACCESSIBILITY
		Detail::AttachChoices(this, B_ACCESSIBLE_ROLE_GROUP);
#endif
	}

	virtual void DetachedFromWindow()
	{
		Detail::DetachAccessible(this);
		BView::DetachedFromWindow();
	}

	enum Part {
		B_DISPLAY_SEEK = 0,
		B_DISPLAY_ARTWORK,
		B_DISPLAY_REPEAT,
		B_DISPLAY_SHUFFLE,
		B_DISPLAY_PART_COUNT
	};

	explicit NowPlayingDisplay(const char* name)
		:
		BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fArtwork(NULL),
		fPosition(0),
		fDuration(0),
		fRepeat(0),
		fShuffle(false),
		fControls(true),
		fPressed(-1),
		fScrub(-1)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		for (int32 i = 0; i < B_DISPLAY_PART_COUNT; i++)
			fMessages[i] = NULL;
	}

	virtual ~NowPlayingDisplay()
	{
		Detail::DetachAccessible(this);
		delete fArtwork;
		for (int32 i = 0; i < B_DISPLAY_PART_COUNT; i++)
			delete fMessages[i];
	}

	// Takes ownership of the message.
	void SetMessage(Part part, BMessage* message)
	{
		delete fMessages[part];
		fMessages[part] = message;
	}

	void SetTarget(const BMessenger& target) { fTarget = target; }

	// The bitmap is copied; NULL shows a note.
	void SetArtwork(const BBitmap* bitmap)
	{
		delete fArtwork;
		fArtwork = bitmap != NULL && bitmap->IsValid()
			? new BBitmap(bitmap) : NULL;
		Invalidate();
	}

	void SetText(const char* title, const char* artist, const char* album)
	{
		fTitle = title;
		fArtist = artist;
		fAlbum = album;
		Invalidate();
	}

	// Shown alone when there is no title, the app's name for example.
	void SetIdleText(const char* text) { fIdle = text; Invalidate(); }

	void SetProgress(bigtime_t position, bigtime_t duration)
	{
		if (position == fPosition && duration == fDuration)
			return;
		fPosition = position;
		fDuration = duration;
		Invalidate();
	}

	// 0 off, 1 repeat all, 2 repeat one.
	void SetRepeat(int32 mode) { fRepeat = mode; Invalidate(); }
	void SetShuffle(bool shuffle) { fShuffle = shuffle; Invalidate(); }
	// Without the controls the second line is only the scrubber.
	void SetShowsModes(bool shown) { fControls = shown; Invalidate(); }
	bool IsScrubbing() const { return fScrub >= 0; }

	virtual BSize MinSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(TargetSize() * 6, TargetSize()));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, TargetSize()));
	}

	virtual void Draw(BRect update)
	{
		const Skin& skin = CurrentSkin();
		FillBarBehind(this, update);
		_Layout();
		DrawPlate(this, fPanel, ceilf(ControlHeight() * 0.25f), skin.displayTop,
			skin.displayBottom);

		// the cover
		if (fArtwork != NULL) {
			DrawBitmap(fArtwork, fArtwork->Bounds(), fArt,
				B_FILTER_BITMAP_BILINEAR);
		} else {
			FillGradient(this, fArt, MixColors(skin.displayTop,
				skin.displaySecondary, 0.15f), MixColors(skin.displayBottom,
				skin.displaySecondary, 0.3f));
			DrawGlyph(this, B_GLYPH_NOTE, fArt.InsetByCopy(fArt.Width() * 0.22f,
				fArt.Height() * 0.22f), MixColors(skin.displayBottom,
				skin.displaySecondary, 0.7f));
		}
		SetHighColor(skin.displayBorder);
		StrokeLine(BPoint(fArt.right + 1, fArt.top),
			BPoint(fArt.right + 1, fArt.bottom));

		if (fTitle.IsEmpty()) {
			BFont bold(be_bold_font);
			bold.SetSize(be_plain_font->Size() * 1.15f);
			SetFont(&bold);
			rgb_color glow = { 255, 255, 255, 0 };
			BRect body(fArt.right + 2, fText.top, fText.right, fPanel.bottom - 1);
			DrawCentered(this, fIdle.String(), body, skin.displaySecondary,
				glow);
			return;
		}
		_DrawTitle(skin);
		if (fDuration <= 0)
			return;
		BFont small(be_plain_font);
		small.SetSize(be_plain_font->Size() * 0.9f);
		SetFont(&small);
		bigtime_t shown = fScrub >= 0 ? (bigtime_t)(fScrub * fDuration)
			: fPosition;
		BString elapsed = _Time(shown), remaining("-");
		remaining << _Time(fDuration - shown);
		rgb_color none = { 0, 0, 0, 0 };
		DrawCentered(this, elapsed.String(), fElapsed, skin.displaySecondary,
			none);
		DrawCentered(this, remaining.String(), fRemaining,
			skin.displaySecondary, none);
		PushState();
		DrawScrubber(fTrack, fmaxf(0.0f, fminf(1.0f,
			(float)shown / fDuration)));
		PopState();
		if (fControls) {
			DrawGlyph(this, fRepeat == 2 ? B_GLYPH_REPEAT_ONE : B_GLYPH_REPEAT,
				fRepeatRect, fRepeat != 0 ? skin.displayActive : skin.displaySecondary);
			DrawGlyph(this, B_GLYPH_SHUFFLE, fShuffleRect,
				fShuffle ? skin.displayActive : skin.displaySecondary);
		}
	}

	virtual void MouseDown(BPoint where)
	{
		_Layout();
		fPressed = -1;
		if (fDuration > 0 && !fTitle.IsEmpty()
				&& fTrack.InsetByCopy(-4, -6).Contains(where)) {
			fPressed = B_DISPLAY_SEEK;
			fScrub = _Fraction(where);
			Invalidate();
		} else if (fArt.Contains(where))
			fPressed = B_DISPLAY_ARTWORK;
		else if (fControls && fDuration > 0 && fRepeatRect.Contains(where))
			fPressed = B_DISPLAY_REPEAT;
		else if (fControls && fDuration > 0 && fShuffleRect.Contains(where))
			fPressed = B_DISPLAY_SHUFFLE;
		if (fPressed >= 0)
			SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS
				| B_NO_POINTER_HISTORY);
	}

	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
	{
		if (fPressed == B_DISPLAY_SEEK) {
			fScrub = _Fraction(where);
			Invalidate();
		}
	}

	virtual void MouseUp(BPoint where)
	{
		int32 part = fPressed;
		fPressed = -1;
		if (part == B_DISPLAY_SEEK) {
			_Seek(_Fraction(where));
			return;
		}
		BRect area = part == B_DISPLAY_ARTWORK ? fArt
			: part == B_DISPLAY_REPEAT ? fRepeatRect : fShuffleRect;
		if (part >= 0 && area.Contains(where))
			_Send((Part)part, NULL);
	}

	// A finger dragged along the scrubber. On a touch screen in tablet mode
	// a drag arrives as scrolling, in pixels ("be:wheel_pixel_delta_x"), and
	// never as a press: the playhead follows the finger from where it was,
	// and the seek goes when the finger lifts.
	virtual void MessageReceived(BMessage* message)
	{
		float pixelsX, pixelsY;
		if (message->what != B_MOUSE_WHEEL_CHANGED
			|| message->FindFloat("be:wheel_pixel_delta_x", &pixelsX) != B_OK
			|| message->FindFloat("be:wheel_pixel_delta_y", &pixelsY) != B_OK) {
			BView::MessageReceived(message);
			return;
		}
		int32 phase = message->GetInt32("be:wheel_phase",
			Detail::kWheelPhaseNone);
		if (fScrub < 0) {
			// only a drag that starts on the scrubber
			BPoint where;
			uint32 buttons;
			GetMouse(&where, &buttons, false);
			_Layout();
			if (phase == Detail::kWheelPhaseEnded || fDuration <= 0
				|| fTitle.IsEmpty()
				|| !fTrack.InsetByCopy(-4, -6).Contains(where)) {
				return;
			}
			fScrub = fmaxf(0.0f, fminf(1.0f, (float)fPosition / fDuration));
		}
		if (fTrack.Width() > 0) {
			fScrub = fmaxf(0.0f, fminf(1.0f,
				fScrub - pixelsX / fTrack.Width()));
		}
		Invalidate();
		if (phase == Detail::kWheelPhaseEnded
			|| phase == Detail::kWheelPhaseNone) {
			_Seek(fScrub);
		}
	}

protected:
	// Draws the scrubber in track, played to fraction (0 to 1): a groove with
	// the part played filled and a playhead. A subclass can give it its own
	// look; the drawing state is restored after the call.
	virtual void DrawScrubber(BRect track, float fraction)
	{
		const Skin& skin = CurrentSkin();
		BRect groove(track.left, floorf((track.top + track.bottom) / 2) - 2,
			track.right, floorf((track.top + track.bottom) / 2) + 2);
		FillGradient(this, groove, skin.trackTop, skin.trackBottom, 2);
		float x = roundf(groove.left + fraction * groove.Width());
		if (x > groove.left + 1) {
			BRect played(groove.left, groove.top, x, groove.bottom);
			SetHighColor(skin.trackFill);
			FillRoundRect(played, 2, 2);
		}
		BRect head(x - 1, track.top + 1, x + 1, track.bottom - 1);
		SetHighColor(MixColors(skin.playhead, skin.displayBorder, 0.4f));
		FillRect(head.InsetByCopy(-1, 0));
		SetHighColor(skin.playhead);
		FillRect(head);
	}

private:
#ifdef B_MOBILE_KIT_ACCESSIBILITY
	friend class Detail::ChoiceAccessible<NowPlayingDisplay>;

	int32 _ChoiceCount() const
	{
		if (fTitle.IsEmpty() || fDuration <= 0)
			return 1;
		return fControls ? B_DISPLAY_PART_COUNT : 2;
	}

	// Artwork is first even when the playback controls are hidden.
	Part _ChoicePart(int32 index) const
	{
		return index == 0 ? B_DISPLAY_ARTWORK
			: index == 1 ? B_DISPLAY_SEEK : (Part)index;
	}

	void _DescribeChoice(int32 index, Detail::AccessibleChoice& item)
	{
		_Layout();
		Part part = _ChoicePart(index);
		switch (part) {
			case B_DISPLAY_ARTWORK:
				item.frame = fArt;
				item.role = B_ACCESSIBLE_ROLE_IMAGE;
				item.name = fTitle.IsEmpty() ? fIdle : fTitle;
				item.value = fArtist;
				break;
			case B_DISPLAY_SEEK:
				item.frame = fTrack;
				item.role = B_ACCESSIBLE_ROLE_SLIDER;
				item.name = Detail::KitString("Playback position");
				item.value = _Time(fPosition);
				item.current = fPosition / 1000000.0;
				item.maximum = fDuration / 1000000.0;
				item.actions = B_ACCESSIBLE_ACTION_INCREMENT
					| B_ACCESSIBLE_ACTION_DECREMENT;
				break;
			default:
				bool repeat = part == B_DISPLAY_REPEAT;
				item.frame = repeat ? fRepeatRect : fShuffleRect;
				item.role = B_ACCESSIBLE_ROLE_TOGGLE_BUTTON;
				item.name = Detail::GlyphName(repeat ? B_GLYPH_REPEAT : B_GLYPH_SHUFFLE);
				item.states = B_ACCESSIBLE_STATE_CHECKABLE;
				if (repeat ? fRepeat != 0 : fShuffle)
					item.states |= B_ACCESSIBLE_STATE_CHECKED;
				if (repeat && fRepeat == 2)
					item.value = Detail::GlyphName(B_GLYPH_REPEAT_ONE);
				break;
		}
		if (fMessages[part] == NULL)
			item.actions = 0;
	}

	void _ActOnChoice(int32 index, bool close, accessible_action action)
	{
		Part part = _ChoicePart(index);
		if (part != B_DISPLAY_SEEK) {
			_Send(part, NULL);
			return;
		}
		float fraction = (float)fPosition / fDuration;
		fraction += action == B_ACCESSIBLE_ACTION_INCREMENT ? 0.05f : -0.05f;
		_Seek(fmaxf(0.0f, fminf(1.0f, fraction)));
	}
#endif

	void _Seek(float fraction)
	{
		fScrub = -1;
		fPosition = (bigtime_t)(fraction * fDuration);
		Invalidate();
		BMessage extra;
		extra.AddFloat("fraction", fraction);
		extra.AddInt64("position", fPosition);
		_Send(B_DISPLAY_SEEK, &extra);
	}

	void _Layout()
	{
		BRect bounds = Bounds();
		fPanel = bounds.InsetByCopy(1, 1);
		fPanel.bottom -= 1;
		BRect face = fPanel.InsetByCopy(1, 1);
		fArt = BRect(face.left, face.top, face.left + face.Height(),
			face.bottom);
		BRect body(fArt.right + 2, face.top, face.right, face.bottom);
		float line = floorf(body.Height() / 2);
		fText = BRect(body.left + 4, body.top + 1, body.right - 4,
			body.top + line);
		BRect row(body.left, body.top + line, body.right, body.bottom - 1);
		float glyph = fminf(row.Height(), ceilf(be_plain_font->Size() * 1.6f));
		float pad = ceilf(be_plain_font->Size() * 0.5f);
		float timeWidth = ceilf(be_plain_font->StringWidth("-88:88") * 0.95f);
		float left = row.left + pad, right = row.right - pad;
		if (fControls) {
			fRepeatRect = BRect(left, row.top, left + glyph,
				row.top + row.Height());
			fShuffleRect = BRect(right - glyph, row.top, right, row.bottom);
			left += glyph + pad;
			right -= glyph + pad;
		} else {
			fRepeatRect = fShuffleRect = BRect();
		}
		fElapsed = BRect(left, row.top, left + timeWidth, row.bottom);
		fRemaining = BRect(right - timeWidth, row.top, right, row.bottom);
		fTrack = BRect(fElapsed.right + pad, row.top + 2,
			fRemaining.left - pad, row.bottom - 2);
	}

	void _DrawTitle(const Skin& skin)
	{
		BFont bold(be_bold_font);
		bold.SetSize(be_plain_font->Size());
		BFont plain(be_plain_font);
		float gap = plain.StringWidth("   ");
		float width = fText.Width();
		BString title(fTitle), artist(fArtist), album(fAlbum);
		bold.TruncateString(&title, B_TRUNCATE_END, width);
		float titleWidth = bold.StringWidth(title.String());
		float side = fmaxf(0.0f, (width - titleWidth) / 2 - gap);
		plain.TruncateString(&artist, B_TRUNCATE_END, side);
		plain.TruncateString(&album, B_TRUNCATE_END, side);
		float artistWidth = artist.IsEmpty() ? 0
			: plain.StringWidth(artist.String());
		float albumWidth = album.IsEmpty() ? 0
			: plain.StringWidth(album.String());
		float center = (fText.left + fText.right) / 2;
		float titleLeft = floorf(center - titleWidth / 2);
		font_height height;
		bold.GetHeight(&height);
		float baseline = floorf((fText.top + fText.bottom - height.ascent
			- height.descent) / 2 + height.ascent);
		rgb_color glow = { 255, 255, 255, 0 };
		SetFont(&plain);
		if (artistWidth > 0)
			DrawEngraved(this, artist.String(), BPoint(titleLeft - gap
				- artistWidth, baseline), skin.displaySecondary, glow);
		if (albumWidth > 0)
			DrawEngraved(this, album.String(), BPoint(titleLeft + titleWidth
				+ gap, baseline), skin.displaySecondary, glow);
		SetFont(&bold);
		DrawEngraved(this, title.String(), BPoint(titleLeft, baseline),
			skin.displayText, glow);
	}

	float _Fraction(BPoint where) const
	{
		if (fTrack.Width() <= 0)
			return 0;
		return fmaxf(0.0f, fminf(1.0f, (where.x - fTrack.left)
			/ fTrack.Width()));
	}

	static BString _Time(bigtime_t time)
	{
		int64 seconds = time > 0 ? time / 1000000 : 0;
		BString text;
		if (seconds >= 3600) {
			text.SetToFormat("%d:%02d:%02d", (int)(seconds / 3600),
				(int)(seconds / 60 % 60), (int)(seconds % 60));
		} else
			text.SetToFormat("%d:%02d", (int)(seconds / 60), (int)(seconds % 60));
		return text;
	}

	void _Send(Part part, const BMessage* extra)
	{
		if (fMessages[part] == NULL)
			return;
		BMessage message(*fMessages[part]);
		if (extra != NULL) {
			char* name;
			type_code type;
			int32 count;
			for (int32 i = 0; extra->GetInfo(B_ANY_TYPE, i, &name, &type,
					&count) == B_OK; i++) {
				const void* data;
				ssize_t size;
				if (extra->FindData(name, type, &data, &size) == B_OK)
					message.AddData(name, type, data, size);
			}
		}
		message.AddPointer("source", this);
		BMessenger target = fTarget.IsValid() ? fTarget
			: BMessenger(Window());
		target.SendMessage(&message);
	}

	BMessage* fMessages[B_DISPLAY_PART_COUNT];
	BMessenger fTarget;
	BBitmap* fArtwork;
	BString fTitle, fArtist, fAlbum, fIdle;
	bigtime_t fPosition, fDuration;
	int32 fRepeat;
	bool fShuffle;
	bool fControls;
	int32 fPressed;
	float fScrub;
	BRect fPanel, fArt, fText, fElapsed, fRemaining, fTrack;
	BRect fRepeatRect, fShuffleRect;
};


// #pragma mark - MetalSlider

namespace Detail {

// Integral insets keep all three circles concentric, even on odd diameters.
inline void
DrawThumb(BView* view, BRect circle)
{
	const Skin& skin = CurrentSkin();
	view->SetHighColor(skin.knobBorder);
	view->FillEllipse(circle);
	BGradientLinear gradient(circle.LeftTop(), circle.LeftBottom());
	gradient.AddColor(skin.knobTop, 0);
	gradient.AddColor(skin.knobBottom, 255);
	view->FillEllipse(circle.InsetByCopy(1, 1), gradient);
	float inset = roundf((circle.Width() + 1) / 4);
	view->SetHighColor(MixColors(skin.knobBottom, skin.knobBorder, 0.6f));
	view->StrokeEllipse(circle.InsetByCopy(inset, inset));
}


// The groove, its filled part and the thumb of the kit's sliders.
inline void
DrawLevel(BView* view, BRect track, float fraction, bool enabled,
	bool focused, float start = -1, bool focusStart = false)
{
	const Skin& skin = CurrentSkin();
	float middle = floorf((track.top + track.bottom) / 2);
	float radius = fmaxf(2, roundf(be_plain_font->Size() / 4));
	BRect groove(track.left, middle - radius, track.right, middle + radius);
	fraction = fmaxf(0.0f, fminf(1.0f, fraction));
	float x = roundf(track.left + fraction * track.Width());
	BRect face = DrawPlate(view, groove, radius, skin.trackTop,
		skin.trackBottom);
	float first = start < 0 ? face.left : roundf(track.left + start * track.Width());
	if (x != first) {
		view->PushState();
		BRegion clip(BRect(fminf(first, x), face.top, fmaxf(first, x), face.bottom));
		view->ConstrainClippingRegion(&clip);
		rgb_color top = skin.fillTop, bottom = skin.fillBottom;
		TintColors(top, bottom);
		FillGradient(view, face, top, bottom, face.Height() / 2);
		view->PopState();
	}

	view->PushState();
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	panel.alpha = 120;
	if (!enabled) {
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetHighColor(panel);
		view->FillRoundRect(groove, radius, radius);
	}
	float knob = floorf(ControlHeight() * 0.36f);
	// Draw the active handle last so it remains visible at equality.
	for (int i = start < 0 ? 1 : 0; i <= 1; i++) {
		float center = ((i == 1) == focusStart) ? first : x;
		BRect circle(center - knob, middle - knob, center + knob, middle + knob);
		if (i == 1 && focused && enabled) {
			view->SetHighColor(skin.displayActive);
			view->FillEllipse(circle.InsetByCopy(-2, -2));
		}
		DrawThumb(view, circle);
		if (!enabled) {
			view->SetHighColor(panel);
			view->FillEllipse(circle);
		}
	}
	view->PopState();
}

} // namespace Detail


// A level slider for volume. Value() runs from 0 to 1000.
// The modification message is sent while the knob moves, the control's own
// message when it is let go.
class MetalSlider : public Detail::InteractiveControl {
public:
	MetalSlider(const char* name, BMessage* message, bool speakers = true)
		:
		InteractiveControl(name, NULL, message, B_WILL_DRAW | B_NAVIGABLE
			| B_FULL_UPDATE_ON_RESIZE),
		fModification(NULL),
		fSpeakers(speakers),
		fTracking(false),
		fDragValue(0)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	virtual void AttachedToWindow()
	{
		BControl::AttachedToWindow();
		Detail::AttachAccessible(this);
	}

	virtual void DetachedFromWindow()
	{
		Detail::DetachAccessible(this);
		BControl::DetachedFromWindow();
	}

	virtual ~MetalSlider()
	{
		Detail::DetachAccessible(this);
		delete fModification;
	}

	void SetModificationMessage(BMessage* message)
	{
		delete fModification;
		fModification = message;
	}

	bool IsTracking() const { return fTracking; }

	virtual BSize MinSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(TargetSize() * 3, TargetSize()));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(TargetSize() * 6, TargetSize()));
	}

	virtual void Draw(BRect update)
	{
		const Skin& skin = CurrentSkin();
		FillBarBehind(this, update);
		BRect track = _Track();
		float middle = floorf((Bounds().top + Bounds().bottom) / 2);
		if (fSpeakers) {
			float glyph = floorf(ControlHeight() * 0.62f);
			BRect low(Bounds().left + 2, middle - glyph / 2,
				Bounds().left + 2 + glyph, middle + glyph / 2);
			BRect high(Bounds().right - 2 - glyph, middle - glyph / 2,
				Bounds().right - 2, middle + glyph / 2);
			DrawGlyph(this, B_GLYPH_SPEAKER, low.OffsetByCopy(0, 1),
				skin.controlEmboss);
			DrawGlyph(this, B_GLYPH_SPEAKER, low, skin.controlText);
			DrawGlyph(this, B_GLYPH_SPEAKER_LOUD, high.OffsetByCopy(0, 1),
				skin.controlEmboss);
			DrawGlyph(this, B_GLYPH_SPEAKER_LOUD, high, skin.controlText);
		}
		Detail::DrawLevel(this, track, Value() / 1000.0f, IsEnabled(),
			fTracking || Detail::Focused(this));
	}

	virtual void MouseDown(BPoint where)
	{
		if (!IsEnabled())
			return;
		fTracking = true;
		Invalidate();
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS
			| B_NO_POINTER_HISTORY);
		_Track(where);
	}

	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
	{
		if (fTracking)
			_Track(where);
	}

	virtual void MouseUp(BPoint where)
	{
		if (!fTracking)
			return;
		_Track(where);
		fTracking = false;
		Invoke();
	}

	// A finger dragged along the slider. On a touch screen in tablet mode a
	// drag arrives as scrolling, in pixels ("be:wheel_pixel_delta_x"), and
	// never as a press: the knob follows the finger from where it was, the
	// modification message goes as it moves and the control's message when
	// the finger lifts. A mouse wheel moves the knob a step a notch.
	virtual void MessageReceived(BMessage* message)
	{
		if (message->what != B_MOUSE_WHEEL_CHANGED || !IsEnabled()) {
			BControl::MessageReceived(message);
			return;
		}
		float pixelsX, pixelsY;
		if (message->FindFloat("be:wheel_pixel_delta_x", &pixelsX) == B_OK
			&& message->FindFloat("be:wheel_pixel_delta_y", &pixelsY) == B_OK) {
			int32 phase = message->GetInt32("be:wheel_phase",
				Detail::kWheelPhaseNone);
			if (!fTracking) {
				fTracking = true;
				fDragValue = Value();
			}
			BRect track = _Track();
			if (track.Width() > 0)
				fDragValue -= pixelsX / track.Width() * 1000;
			fDragValue = fmaxf(0.0f, fminf(1000.0f, fDragValue));
			_SetTracked((int32)roundf(fDragValue));
			if (phase == Detail::kWheelPhaseEnded
				|| phase == Detail::kWheelPhaseNone) {
				fTracking = false;
				Invoke();
			}
			return;
		}
		float delta = message->GetFloat("be:wheel_delta_y", 0);
		if (delta == 0)
			delta = message->GetFloat("be:wheel_delta_x", 0);
		if (delta != 0) {
			SetValue(std::max((int32)0, std::min((int32)1000,
				Value() - (int32)roundf(delta * 50))));
			Invoke();
		}
	}

	virtual void KeyDown(const char* bytes, int32 numBytes)
	{
		if (!IsEnabled())
			return;
		if (numBytes == 1 && (bytes[0] == B_LEFT_ARROW
				|| bytes[0] == B_RIGHT_ARROW)) {
			int32 step = bytes[0] == B_LEFT_ARROW ? -50 : 50;
			SetValue(std::max((int32)0, std::min((int32)1000, Value() + step)));
			Invoke();
			return;
		}
		BControl::KeyDown(bytes, numBytes);
	}

private:
	BRect _Track() const
	{
		BRect bounds = Bounds();
		float knob = floorf(ControlHeight() * 0.36f) + 1;
		float speaker = fSpeakers ? floorf(ControlHeight() * 0.62f) + 8 : 0;
		return BRect(bounds.left + speaker + knob, bounds.top,
			bounds.right - speaker - knob, bounds.bottom);
	}

	void _Track(BPoint where)
	{
		BRect track = _Track();
		float fraction = track.Width() > 0
			? (where.x - track.left) / track.Width() : 0;
		_SetTracked((int32)roundf(fmaxf(0.0f, fminf(1.0f, fraction)) * 1000));
	}

	void _SetTracked(int32 value)
	{
		if (value == Value())
			return;
		SetValue(value);
		if (fModification != NULL) {
			BMessage message(*fModification);
			message.AddInt32("be:value", value);
			Invoke(&message);
		}
	}

	BMessage* fModification;
	bool fSpeakers;
	bool fTracking;
	float fDragValue;
};


// #pragma mark - Keyboard traits (version 5)

// What a text view wants of the shell's keyboard (UITextInputTraits): the
// shell asks the focused view when it brings the keyboard up.
enum KeyboardType {
	B_KEYBOARD_DEFAULT,
	B_KEYBOARD_NUMBERS,		// digits and punctuation first
	B_KEYBOARD_NUMBER_PAD,	// 0-9 only, as for a PIN
	B_KEYBOARD_DECIMAL_PAD,	// 0-9 and the decimal separator
	B_KEYBOARD_PHONE_PAD,	// 0-9, + * # and a pause
	B_KEYBOARD_EMAIL,		// @ and . beside the space bar
	B_KEYBOARD_URL,			// / . and .com beside the space bar
	B_KEYBOARD_ASCII		// letters without accents or emoji
};

enum ReturnKeyType {
	B_RETURN_DEFAULT,		// "return"
	B_RETURN_GO,
	B_RETURN_SEARCH,
	B_RETURN_SEND,
	B_RETURN_DONE,
	B_RETURN_NEXT,
	B_RETURN_JOIN
};

enum Capitalization {
	B_CAPITALIZE_SENTENCES,	// the default
	B_CAPITALIZE_NONE,
	B_CAPITALIZE_WORDS,
	B_CAPITALIZE_ALL
};


// Messages between the kit and the shell about the keyboard.
enum {
	// shell -> focused view: what keyboard do you want? The reply carries
	// "type", "return", "capitalize" (int32), "autocorrect", "secure"
	// (bool), "accessory" and "edit item" (strings).
	B_MOBILE_KEYBOARD_QUERY = 'mVkq',
	// shell -> focused view: an item of the accessory row ("item") or of
	// the edit menu ("edit item") was tapped
	B_MOBILE_KEYBOARD_ITEM = 'mVki',
	// shell -> windows of the focused application: the keyboard came, went
	// or changed size; "frame" (BRect, screen coordinates, invalid when it
	// went) and "visible" (bool)
	B_MOBILE_KEYBOARD_CHANGED = 'mVkc',
	// kit -> shell: show ("show" true) or put away the keyboard
	B_MOBILE_KEYBOARD_SHOW = 'mVks'
};


struct KeyboardTraits {
	KeyboardType	type;
	ReturnKeyType	returnKey;
	Capitalization	capitalize;
	bool			autocorrect;
	bool			secure;

	KeyboardTraits()
		:
		type(B_KEYBOARD_DEFAULT),
		returnKey(B_RETURN_DEFAULT),
		capitalize(B_CAPITALIZE_SENTENCES),
		autocorrect(true),
		secure(false)
	{
	}
};


namespace Detail {

// On a text view: answers the shell's keyboard question, and turns taps on
// accessory and edit menu items into the application's messages.
class KeyboardFilter : public BMessageFilter {
public:
	KeyboardFilter()
		:
		BMessageFilter(B_ANY_DELIVERY, B_ANY_SOURCE)
	{
	}

	virtual ~KeyboardFilter()
	{
		for (size_t i = 0; i < fItems.size(); i++)
			delete fItems[i].message;
	}

	virtual filter_result Filter(BMessage* message, BHandler** target)
	{
		if (message->what == B_MOBILE_KEYBOARD_QUERY) {
			BMessage reply(B_REPLY);
			reply.AddInt32("type", fTraits.type);
			reply.AddInt32("return", fTraits.returnKey);
			reply.AddInt32("capitalize", fTraits.capitalize);
			reply.AddBool("autocorrect", fTraits.autocorrect);
			reply.AddBool("secure", fTraits.secure);
			for (size_t i = 0; i < fItems.size(); i++) {
				reply.AddString(fItems[i].edit ? "edit item" : "accessory",
					fItems[i].label.String());
			}
			message->SendReply(&reply);
			return B_SKIP_MESSAGE;
		}
		if (message->what == B_MOBILE_KEYBOARD_ITEM) {
			const char* label = message->GetString("item",
				message->GetString("edit item", NULL));
			for (size_t i = 0; label != NULL && i < fItems.size(); i++) {
				if (fItems[i].label != label || fItems[i].message == NULL)
					continue;
				BMessage item(*fItems[i].message);
				BView* view = dynamic_cast<BView*>(*target);
				item.AddPointer("source", view);
				// by default the text view, whose parents get what it
				// does not handle
				BMessenger destination = fItems[i].target.IsValid()
					? fItems[i].target : view != NULL ? BMessenger(view)
						: BMessenger(Looper());
				destination.SendMessage(&item);
				break;
			}
			return B_SKIP_MESSAGE;
		}
		return B_DISPATCH_MESSAGE;
	}

	struct Item {
		BString label;
		BMessage* message;
		BMessenger target;
		bool edit;
	};

	KeyboardTraits fTraits;
	std::vector<Item> fItems;
};


// On a window: the shell asks the window, the focused view answers.
class KeyboardRouteFilter : public BMessageFilter {
public:
	KeyboardRouteFilter()
		:
		BMessageFilter(B_ANY_DELIVERY, B_ANY_SOURCE)
	{
	}

	virtual filter_result Filter(BMessage* message, BHandler** target)
	{
		if (message->what != B_MOBILE_KEYBOARD_QUERY
			&& message->what != B_MOBILE_KEYBOARD_ITEM)
			return B_DISPATCH_MESSAGE;
		BWindow* window = dynamic_cast<BWindow*>(Looper());
		BView* focus = window != NULL ? window->CurrentFocus() : NULL;
		if (focus == NULL)
			return B_DISPATCH_MESSAGE;
		BList* filters = focus->FilterList();
		for (int32 i = 0; filters != NULL && i < filters->CountItems(); i++) {
			if (KeyboardFilter* filter = dynamic_cast<KeyboardFilter*>(
					(BMessageFilter*)filters->ItemAt(i))) {
				BHandler* handler = focus;
				return filter->Filter(message, &handler);
			}
		}
		return B_DISPATCH_MESSAGE;
	}
};


inline void
InstallKeyboardRoute(BWindow* window)
{
	if (window == NULL)
		return;
	BList* filters = window->CommonFilterList();
	for (int32 i = 0; filters != NULL && i < filters->CountItems(); i++) {
		if (dynamic_cast<KeyboardRouteFilter*>(
				(BMessageFilter*)filters->ItemAt(i)) != NULL)
			return;
	}
	window->AddCommonFilter(new KeyboardRouteFilter);
}


inline KeyboardFilter*
KeyboardFilterOf(BView* view, bool create)
{
	BList* filters = view->FilterList();
	for (int32 i = 0; filters != NULL && i < filters->CountItems(); i++) {
		if (KeyboardFilter* filter = dynamic_cast<KeyboardFilter*>(
				(BMessageFilter*)filters->ItemAt(i)))
			return filter;
	}
	if (!create)
		return NULL;
	KeyboardFilter* filter = new KeyboardFilter;
	view->AddFilter(filter);
	InstallKeyboardRoute(view->Window());
	return filter;
}

} // namespace Detail


// Tells the shell's keyboard what this text view wants: number pads, the
// word on the return key, capitals, corrections. A secure view also hides
// what is typed (BTextView::HideTyping()).
inline void
SetKeyboardTraits(BTextView* view, const KeyboardTraits& traits)
{
	Detail::KeyboardFilterOf(view, true)->fTraits = traits;
	if (traits.secure != view->IsTypingHidden())
		view->HideTyping(traits.secure);
}


inline KeyboardTraits
GetKeyboardTraits(BTextView* view)
{
	Detail::KeyboardFilter* filter = Detail::KeyboardFilterOf(view, false);
	return filter != NULL ? filter->fTraits : KeyboardTraits();
}


// A button in the row the shell shows over its keyboard while this view
// has the focus (inputAccessoryView): Previous, Next, Done, a formatting
// button. A tap sends the message (owned by the view's filter) to the
// target, or else to the text view, whose parents get what it leaves.
inline void
AddKeyboardAccessory(BTextView* view, const char* label, BMessage* message,
	BMessenger target = BMessenger())
{
	Detail::KeyboardFilter::Item item = { label, message, target, false };
	Detail::KeyboardFilterOf(view, true)->fItems.push_back(item);
}


// An item of the shell's edit menu after Cut, Copy and Paste while this
// view has the focus (UIMenuController): Define, Replace…, Bold.
inline void
AddEditMenuItem(BTextView* view, const char* label, BMessage* message,
	BMessenger target = BMessenger())
{
	Detail::KeyboardFilter::Item item = { label, message, target, true };
	Detail::KeyboardFilterOf(view, true)->fItems.push_back(item);
}


// Show actions for a selection in any view. The anchor is in the view's
// coordinates. The caller sets the enabled state of standard or custom
// BMenuItems before showing the menu. A tap sends a copy of the item's
// message to the view. The caller keeps ownership of the menu.
inline status_t
ShowEditMenu(BView* view, BRect anchor, const BMenu& items)
{
	if (view == NULL || view->Window() == NULL || !anchor.IsValid())
		return B_BAD_VALUE;
	BMessage menu('mEdM');
	menu.AddMessenger("target", BMessenger(view));
	menu.AddMessenger("window", BMessenger(view->Window()));
	menu.AddRect("anchor", view->ConvertToScreen(anchor));
	for (int32 i = 0; i < items.CountItems(); i++) {
		const BMenuItem* item = items.ItemAt(i);
		if (!item->IsEnabled() || item->Label() == NULL || item->Message() == NULL)
			continue;
		menu.AddString("label", item->Label());
		menu.AddMessage("command", item->Message());
	}
	if (!menu.HasString("label"))
		return B_BAD_VALUE;
	return Detail::ShellMessenger().SendMessage(&menu, view, 50000);
}


// Brings the shell's keyboard up for the focused text view of the window,
// or puts it away (the focus stays). Without a shell, nothing.
inline void
ShowKeyboard(bool show = true)
{
	BMessage message(B_MOBILE_KEYBOARD_SHOW);
	message.AddBool("show", show);
	Detail::ShellMessenger().SendMessage(&message, (BHandler*)NULL, 0);
}


inline void
HideKeyboard()
{
	ShowKeyboard(false);
}


// #pragma mark - SearchField

// A rounded search field with a magnifier, a placeholder and a clear button.
// The modification message is sent whenever the text changes, with "text";
// Enter sends it again. The inner BTextView brings up the shell keyboard.
class SearchField : public BView {
public:
	SearchField(const char* name, const char* placeholder,
		BMessage* modification)
		:
		BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE | B_FRAME_EVENTS),
		fPlaceholder(placeholder),
		fModification(modification)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		fEditor = new Editor(this);
		AddChild(fEditor);
	}

	virtual ~SearchField()
	{
		delete fModification;
	}

	const char* Text() const { return fEditor->Text(); }

	// Changes the text without sending the modification message.
	void SetText(const char* text)
	{
		if (strcmp(text, fEditor->Text()) == 0)
			return;
		fEditor->SetQuiet(true);
		fEditor->SetText(text);
		fEditor->SetQuiet(false);
		Invalidate();
	}

	BTextView* TextView() const { return fEditor; }
	void SetTarget(const BMessenger& target) { fTarget = target; }

	virtual BSize MinSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(TargetSize() * 4, TargetSize()));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, TargetSize()));
	}

	virtual void AttachedToWindow()
	{
		BView::AttachedToWindow();
		Detail::InstallKeyboardRoute(Window());
		_LayoutEditor();
	}

	virtual void FrameResized(float width, float height)
	{
		_LayoutEditor();
		Invalidate();
	}

	virtual void Draw(BRect update)
	{
		const Skin& skin = CurrentSkin();
		_ApplyColors();
		FillBarBehind(this, update);
		BRect plate = _Plate();
		float radius = ceilf(plate.Height() * 0.3f);
		SetHighColor(fEditor->IsFocus() ? skin.displayActive : skin.fieldBorder);
		FillRoundRect(plate, radius, radius);
		SetHighColor(skin.fieldBackground);
		FillRoundRect(plate.InsetByCopy(1, 1), radius - 1, radius - 1);
		DrawGlyph(this, B_GLYPH_SEARCH, _Magnifier(), skin.fieldPlaceholder);
		if (fEditor->TextLength() > 0) {
			BRect clear = _Clear();
			DrawGlyph(this, B_GLYPH_CLOSE, clear, skin.fieldPlaceholder);
		}
	}

	virtual void MouseDown(BPoint where)
	{
		if (fEditor->TextLength() > 0 && _Clear().InsetByCopy(-4, -4)
				.Contains(where)) {
			fEditor->SetText("");
			fEditor->MakeFocus(true);
			return;
		}
		fEditor->MakeFocus(true);
	}

	void Modified()
	{
		Invalidate();
		if (fModification == NULL)
			return;
		BMessage message(*fModification);
		message.AddString("text", fEditor->Text());
		message.AddPointer("source", this);
		BMessenger target = fTarget.IsValid() ? fTarget
			: BMessenger(Window());
		target.SendMessage(&message);
	}

	// Hooks (version 5): the field gained or lost the focus; Enter.
	virtual void FocusChanged(bool focused) {}
	virtual void Searched() {}

	// The return key of the shell's keyboard says Search (version 5).
	void SetSearchKeyboard()
	{
		KeyboardTraits traits;
		traits.returnKey = B_RETURN_SEARCH;
		traits.capitalize = B_CAPITALIZE_NONE;
		SetKeyboardTraits(fEditor, traits);
	}

private:
	class Editor : public BTextView {
	public:
		explicit Editor(SearchField* owner)
			:
			BTextView(BRect(0, 0, 10, 10), "search-text",
				BRect(0, 0, 10, 10), B_FOLLOW_NONE, B_WILL_DRAW | B_NAVIGABLE),
			fOwner(owner),
			fQuiet(false)
		{
			SetWordWrap(false);
			DisallowChar(B_ENTER);
			DisallowChar(B_TAB);
		}

		void SetQuiet(bool quiet) { fQuiet = quiet; }

		virtual void Draw(BRect update)
		{
			BTextView::Draw(update);
			if (TextLength() == 0 && !IsFocus()) {
				// BTextView leaves its text's clipping behind
				ConstrainClippingRegion(NULL);
				const Skin& skin = CurrentSkin();
				font_height height;
				be_plain_font->GetHeight(&height);
				SetHighColor(skin.fieldPlaceholder);
				SetLowColor(ViewColor());
				DrawString(fOwner->fPlaceholder.String(), BPoint(TextRect().left,
					TextRect().top + ceilf(height.ascent)));
			}
		}

		virtual void MakeFocus(bool focus)
		{
			bool changed = focus != IsFocus();
			BTextView::MakeFocus(focus);
			Invalidate();
			if (changed) {
				fOwner->Invalidate();
				fOwner->FocusChanged(focus);
			}
		}

		virtual void KeyDown(const char* bytes, int32 numBytes)
		{
			if (numBytes == 1 && bytes[0] == B_ENTER) {
				fOwner->Modified();
				fOwner->Searched();
				return;
			}
			if (numBytes == 1 && bytes[0] == B_ESCAPE && TextLength() > 0) {
				SetText("");
				return;
			}
			BTextView::KeyDown(bytes, numBytes);
		}

	protected:
		virtual void InsertText(const char* text, int32 length, int32 offset,
			const text_run_array* runs)
		{
			BTextView::InsertText(text, length, offset, runs);
			if (!fQuiet)
				fOwner->Modified();
		}

		virtual void DeleteText(int32 from, int32 to)
		{
			BTextView::DeleteText(from, to);
			if (!fQuiet)
				fOwner->Modified();
		}

	private:
		SearchField* fOwner;
		bool fQuiet;
	};

	BRect _Plate() const { return VisibleRect(Bounds()); }

	BRect _Magnifier() const
	{
		BRect plate = _Plate();
		float glyph = floorf(plate.Height() * 0.62f);
		float left = plate.left + floorf(plate.Height() * 0.36f);
		float top = floorf((plate.top + plate.bottom - glyph) / 2);
		return BRect(left, top, left + glyph, top + glyph);
	}

	BRect _Clear() const
	{
		BRect plate = _Plate();
		float glyph = floorf(plate.Height() * 0.5f);
		float right = plate.right - floorf(plate.Height() * 0.3f);
		float top = floorf((plate.top + plate.bottom - glyph) / 2);
		return BRect(right - glyph, top, right, top + glyph);
	}

	void _LayoutEditor()
	{
		BRect plate = _Plate();
		font_height height;
		be_plain_font->GetHeight(&height);
		float line = ceilf(height.ascent + height.descent + height.leading) + 2;
		BRect frame(_Magnifier().right + 6,
			floorf((plate.top + plate.bottom - line) / 2),
			_Clear().left - 6, floorf((plate.top + plate.bottom + line) / 2));
		if (!frame.IsValid())
			return;
		fEditor->MoveTo(frame.LeftTop());
		fEditor->ResizeTo(frame.Width(), frame.Height());
		fEditor->SetTextRect(BRect(0, 1, frame.Width(), frame.Height()));
		_ApplyColors();
	}

	// The text area takes the field's colours, again after an Appearance change.
	void _ApplyColors()
	{
		const Skin& skin = CurrentSkin();
		if (fEditor->ViewColor() == skin.fieldBackground
			&& fEditor->LowColor() == skin.fieldBackground)
			return;
		fEditor->SetViewColor(skin.fieldBackground);
		fEditor->SetLowColor(skin.fieldBackground);
		BFont font(be_plain_font);
		// the text there is already, and the text still to be typed
		fEditor->SetFontAndColor(0, fEditor->TextLength(), &font, B_FONT_ALL,
			&skin.fieldText);
		fEditor->SetFontAndColor(&font, B_FONT_ALL, &skin.fieldText);
		fEditor->Invalidate();
	}

	BString fPlaceholder;
	BMessage* fModification;
	BMessenger fTarget;
	Editor* fEditor;
};


// #pragma mark - Wood, pages and reflections

// Fills a B_RGB32 bitmap with wood whose grain runs down its length.
// `seed` varies the figure so two rails do not match.
inline BBitmap*
CreateWoodGrain(int32 width, int32 height, uint32 seed = 0)
{
	if (width < 1 || height < 1)
		return NULL;
	BBitmap* bitmap = new BBitmap(BRect(0, 0, width - 1, height - 1),
		B_RGB32);
	if (!bitmap->IsValid()) {
		delete bitmap;
		return NULL;
	}
	const Skin& skin = CurrentSkin();
	uint8* bits = (uint8*)bitmap->Bits();
	int32 stride = bitmap->BytesPerRow();
	float phase = (seed % 97) * 0.37f;
	for (int32 y = 0; y < height; y++) {
		uint8* row = bits + y * stride;
		for (int32 x = 0; x < width; x++) {
			float u = x + 2.4f * sinf(y * 0.011f + x * 0.23f + phase)
				+ 1.1f * sinf(y * 0.043f + phase * 2.1f);
			float grain = 0.5f + 0.5f * sinf(u * 1.9f + phase);
			float figure = 0.5f + 0.5f * sinf(u * 0.55f + 1.3f
				+ 0.8f * sinf(y * 0.004f + phase));
			uint32 hash = (uint32)(x * 374761393u + (y / 2) * 668265263u
				+ seed * 2246822519u);
			hash = (hash ^ (hash >> 13)) * 1274126177u;
			float noise = ((hash >> 24) & 0xff) / 255.0f;
			float amount = 0.42f * grain * grain + 0.3f * figure
				+ 0.08f * noise;
			rgb_color color = MixColors(skin.woodLight, skin.woodDark, amount);
			row[x * 4 + 0] = color.blue;
			row[x * 4 + 1] = color.green;
			row[x * 4 + 2] = color.red;
			row[x * 4 + 3] = 255;
		}
	}
	return bitmap;
}


// Keep the existing frame API. The default rails are narrow page gutters.
// CreateWoodGrain remains available to callers explicitly drawing a texture.
class WoodFrame : public BGroupView {
public:
	WoodFrame(const char* name, BView* content)
		:
		BGroupView(name, B_VERTICAL, 0),
		fRails(false)
	{
		SetFlags(Flags() | B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE);
		SetViewColor(B_TRANSPARENT_COLOR);
		GroupLayout()->AddView(content);
	}

	static float RailWidth() { return ceilf(be_plain_font->Size() * 0.6f); }

	void SetRails(bool shown)
	{
		if (shown == fRails)
			return;
		fRails = shown;
		float width = shown ? RailWidth() : 0;
		GroupLayout()->SetInsets(width, 0, width, 0);
		Invalidate();
	}

	bool HasRails() const { return fRails; }

	void ColorsChanged() { Invalidate(); }

	virtual void Draw(BRect update)
	{
		const Skin& skin = CurrentSkin();
		SetHighColor(fRails ? skin.pageBottom : ui_color(B_PANEL_BACKGROUND_COLOR));
		FillRect(update);
		if (!fRails)
			return;
		BRect bounds = Bounds().InsetByCopy(RailWidth() - 1, 0);
		SetHighColor(skin.barEdge);
		StrokeLine(bounds.LeftTop(), bounds.LeftBottom());
		StrokeLine(bounds.RightTop(), bounds.RightBottom());
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what == B_COLORS_UPDATED)
			ColorsChanged();
		BGroupView::MessageReceived(message);
	}

private:
	bool fRails;
};


// A quiet page behind grids of covers. Pass the
// view's Bounds() so the light stays put while the content scrolls.
inline void
DrawPage(BView* view, BRect visible, BRect update)
{
	const Skin& skin = CurrentSkin();
	BGradientLinear gradient(visible.LeftTop(), visible.LeftBottom());
	gradient.AddColor(skin.pageTop, 0);
	gradient.AddColor(skin.pageBottom, 255);
	view->FillRect(update, gradient);
}


// A mirror image of the lower part of `bitmap` (drawn at `rect`) on the floor
// below it, fading into `floor` over `depth` pixels. Takes B_RGB32 and
// B_RGBA32 bitmaps; others are left without a reflection.
inline void
DrawReflection(BView* view, const BBitmap* bitmap, BRect rect, float depth,
	rgb_color floor)
{
	if (bitmap == NULL || depth < 2 || rect.Height() < 2)
		return;
	color_space space = bitmap->ColorSpace();
	if (space != B_RGB32 && space != B_RGBA32)
		return;
	BRect source = bitmap->Bounds();
	int32 sourceWidth = source.IntegerWidth() + 1;
	int32 sourceHeight = source.IntegerHeight() + 1;
	float scale = (rect.Height() + 1) / sourceHeight;
	int32 rows = std::min(sourceHeight, (int32)ceilf(depth / scale));
	if (rows < 1)
		return;
	BBitmap mirror(BRect(0, 0, sourceWidth - 1, rows - 1), B_RGBA32);
	if (!mirror.IsValid())
		return;
	const uint8* from = (const uint8*)bitmap->Bits();
	uint8* to = (uint8*)mirror.Bits();
	for (int32 y = 0; y < rows; y++) {
		const uint8* in = from + (sourceHeight - 1 - y) * bitmap->BytesPerRow();
		uint8* out = to + y * mirror.BytesPerRow();
		uint8 alpha = (uint8)(110 * (1.0f - (float)y / rows));
		for (int32 x = 0; x < sourceWidth; x++) {
			out[x * 4 + 0] = in[x * 4 + 0];
			out[x * 4 + 1] = in[x * 4 + 1];
			out[x * 4 + 2] = in[x * 4 + 2];
			out[x * 4 + 3] = alpha;
		}
	}
	view->PushState();
	view->SetHighColor(floor);
	BRect target(rect.left, rect.bottom + 1, rect.right,
		rect.bottom + rows * scale);
	view->FillRect(target);
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	view->DrawBitmap(&mirror, mirror.Bounds(), target,
		B_FILTER_BITMAP_BILINEAR);
	view->PopState();
}

// #pragma mark - TitleView (version 3)

// A rounded title strip with a leading label, between the bar's actions.
class TitleView : public BView {
public:
	explicit TitleView(const char* name, const char* title = NULL)
		:
		BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fTitle(title)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	void SetTitle(const char* title)
	{
		if (fTitle == title)
			return;
		fTitle = title;
		Invalidate();
	}

	const char* Title() const { return fTitle.String(); }

	virtual BSize MinSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(TargetSize(), TargetSize()));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, TargetSize()));
	}

	virtual void Draw(BRect update)
	{
		const Skin& skin = CurrentSkin();
		FillBarBehind(this, update);
		BRect strip = VisibleRect(Bounds(), ControlHeight() + 2);
		if (strip.Width() <= 0 || fTitle.IsEmpty())
			return;
		float radius = strip.Height() / 2;
		FillGradient(this, strip, MixColors(skin.barTop, skin.stage, 0.67f),
			MixColors(skin.barBottom, skin.stage, 0.88f), radius);
		BFont font(be_bold_font);
		font.SetSize(ceilf(be_plain_font->Size() * 1.2f));
		SetFont(&font);
		float inset = fminf(radius, strip.Width() / 5);
		BString title(fTitle);
		font.TruncateString(&title, B_TRUNCATE_END, strip.Width() - 2 * inset);
		font_height height;
		font.GetHeight(&height);
		float x = Detail::LayoutX(strip, strip.left + inset,
			font.StringWidth(title.String()));
		DrawEngraved(this, title.String(), BPoint(x, floorf((strip.top
			+ strip.bottom + height.ascent - height.descent) / 2)),
			make_color(255, 255, 255), skin.selectedEmboss);
	}

private:
	BString fTitle;
};


// #pragma mark - TableView (version 3)

namespace Detail {

inline void
DrawDivider(BView* view, BRect frame, const char* title, rgb_color ground)
{
	float size = be_plain_font->Size();
	float gap = ceilf(size * 0.45f);
	BFont font(be_bold_font);
	font.SetSize(ceilf(size));
	BString label(title);
	font.TruncateString(&label, B_TRUNCATE_END, fmaxf(0, frame.Width() - size * 2));
	float width = ceilf(font.StringWidth(label.String()));
	float y = floorf((frame.top + frame.bottom) / 2);
	rgb_color ink = RowValueColor();
	view->PushState();
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetHighColor(MixColors(ground, ink, 0.48f));
	float line = fmaxf(2, roundf(size * 0.22f));
	BRect rule(frame.left, y, frame.right, y + line - 1);
	view->FillRoundRect(rule, line / 2, line / 2);
	BRect text(frame.left + size, frame.top, frame.left + size + width,
		frame.bottom);
	text = LayoutRect(frame, text);
	view->SetHighColor(ground);
	view->FillRect(text.InsetByCopy(-gap, 0));
	view->SetFont(&font);
	view->SetHighColor(ink);
	font_height height;
	font.GetHeight(&height);
	view->DrawString(label.String(), BPoint(text.left,
		roundf(y + (height.ascent - height.descent) / 2)));
	view->PopState();
}


class SectionHeading : public BStringView {
public:
	explicit SectionHeading(const char* title)
		:
		BStringView("section", title)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		SetExplicitMinSize(BSize(0, ceilf(be_plain_font->Size() * 2.6f)));
		SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	}

	virtual void Draw(BRect update)
	{
		rgb_color ground = Parent() != NULL ? Parent()->ViewColor() : FormGround();
		SetHighColor(ground);
		FillRect(update);
		DrawDivider(this, Bounds(), Text(), ground);
	}
};


// The switch drawing, shared by Switch and TableRow (version 5).
// Position runs from 0 to 1. The inset thumb travels with the labels.
inline void
DrawSwitch(BView* view, BRect track, float position, bool enabled,
	const char* onLabel, const char* offLabel, rgb_color onTop,
	rgb_color onBottom)
{
	float height = track.Height() + 1;
	float radius = height / 2;
	position = fmaxf(0.0f, fminf(1.0f, position));
	view->PushState();
	view->SetDrawingMode(B_OP_ALPHA);
	const Skin& skin = CurrentSkin();
	view->SetHighColor(skin.controlBorder);
	view->FillRoundRect(track, radius, radius);
	BRect inside = track.InsetByCopy(1, 1);
	float knobLeft = roundf(track.left + position * (track.Width() + 1 - height));
	BRect knob(knobLeft, track.top, knobLeft + height - 1, track.bottom);
	float middle = (knob.left + knob.right) / 2;
	// the active and inactive parts meet under the thumb
	BRegion onPart(BRect(inside.left, inside.top, middle, inside.bottom));
	view->ConstrainClippingRegion(&onPart);
	FillGradient(view, inside, onTop, onBottom, radius - 1);
	BRegion offPart(BRect(middle, inside.top, inside.right, inside.bottom));
	view->ConstrainClippingRegion(&offPart);
	FillGradient(view, inside, skin.pressedTop, skin.pressedBottom, radius - 1);
	BRegion all(track);
	view->ConstrainClippingRegion(&all);
	BFont bold(be_bold_font);
	bold.SetSize(ceilf(height * 0.43f));
	view->SetFont(&bold);
	float labelWidth = track.Width() + 1 - height;
	if (onLabel != NULL && onLabel[0] != '\0') {
		BRect label(knob.left - labelWidth, track.top, knob.left, track.bottom);
		DrawCentered(view, onLabel, label, ActiveText(), skin.selectedEmboss);
	}
	if (offLabel != NULL && offLabel[0] != '\0') {
		BRect label(knob.right, track.top, knob.right + labelWidth,
			track.bottom);
		DrawCentered(view, offLabel, label, skin.controlText, skin.controlEmboss);
	}
	view->ConstrainClippingRegion(NULL);
	DrawThumb(view, knob.InsetByCopy(1, 1));
	if (!enabled) {
		view->SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
		view->SetHighColor(view->HighColor().red, view->HighColor().green,
			view->HighColor().blue, 110);
		view->FillRoundRect(track.InsetByCopy(-1, -1), radius + 1, radius + 1);
	}
	view->PopState();
}


inline float
SwitchHeight()
{
	return ceilf(be_plain_font->Size() * 2.2f);
}


inline float
SwitchWidth()
{
	return ceilf(SwitchHeight() * 2.4f);
}


} // namespace Detail


enum RowAccessory {
	B_ROW_NO_ACCESSORY,
	B_ROW_CHEVRON,		// the row opens a page with more
	B_ROW_CHECK,		// the row is the chosen one
	B_ROW_SWITCH,		// an ON/OFF switch (SetSwitch); a tap on the row
						// sends its message, the owner flips the setting
	B_ROW_DETAIL_BUTTON	// a round detail button (version 5): it sends the
						// detail message, the rest of the row its message
};


// How a row lays out its title and detail (version 5; UITableViewCellStyle).
enum RowStyle {
	B_ROW_SUBTITLE,		// the detail under the title (the default)
	B_ROW_VALUE,		// the detail on the right, grey (Settings)
	B_ROW_LABEL_VALUE	// a small accent label on the left, then the detail
						// (Contacts); the title is the label
};


// A row of a TableView: a picture (a bitmap, which is copied, or a glyph),
// a title, an optional detail line under it and an accessory on the right.
// A tap sends the row's message with "index" to the table's target.
class TableRow : public BListItem {
public:
	TableRow(const char* title, const char* detail = NULL,
		BMessage* message = NULL)
		:
		fTitle(title),
		fDetail(detail),
		fMessage(message),
		fDeleteMessage(NULL),
		fIcon(NULL),
		fGlyph(B_GLYPH_NONE),
		fAccessory(B_ROW_NO_ACCESSORY),
		fHeader(false)
	{
		fTint = B_TRANSPARENT_COLOR;
	}

	virtual ~TableRow()
	{
		delete fMessage;
		delete fDeleteMessage;
		delete fDetailMessage;
		delete fInsertMessage;
		delete fIcon;
		for (size_t i = 0; i < fSwipeActions.size(); i++)
			delete fSwipeActions[i].message;
	}

	static rgb_color MakeTint()
	{
		return MixColors(ui_color(B_LIST_BACKGROUND_COLOR),
			ui_color(B_LIST_ITEM_TEXT_COLOR), 0.72f);
	}

	const char* Title() const { return fTitle.String(); }
	const char* Detail() const { return fDetail.String(); }
	void SetTitle(const char* title) { fTitle = title; }
	void SetDetail(const char* detail) { fDetail = detail; }
	BMessage* Message() const { return fMessage; }
	void SetMessage(BMessage* message) { delete fMessage; fMessage = message; }

	// The message sent when the row is deleted in editing mode; rows
	// without one cannot be deleted.
	void SetDeleteMessage(BMessage* message)
	{
		delete fDeleteMessage;
		fDeleteMessage = message;
	}
	BMessage* DeleteMessage() const { return fDeleteMessage; }

	// The word on the button that confirms (version 5): "Delete" in the
	// system's language by default; Remove, Archive, Leave...
	void SetDeleteLabel(const char* label) { fDeleteLabel = label; }
	const char* DeleteLabel() const
	{
		return fDeleteLabel.IsEmpty() ? BMobileKit::Detail::KitString("Delete")
			: fDeleteLabel.String();
	}

	// More buttons that a swipe across the row shows (version 5), before
	// the Delete button: Flag, More, Mark as Read.
	void AddSwipeAction(const char* label, BMessage* message,
		rgb_color color = make_color(140, 144, 152))
	{
		SwipeAction action;
		action.label = label;
		action.message = message;
		action.color = color;
		fSwipeActions.push_back(action);
	}
	// Full trailing swipes are opt-in. SetDeleteMessage() must point
	// at a reversible operation, not a permanent delete.
	void SetSwipeToDismiss(bool enabled) { fDismiss = enabled; }
	bool SwipeToDismiss() const { return fDismiss; }

	void AddArchiveAction(const char* label, BMessage* message)
	{
		AddSwipeAction(label, message, ToneColor(B_TONE_INFO));
	}

	void AddFavouriteAction(const char* label, BMessage* message)
	{
		AddSwipeAction(label, message, ToneColor(B_TONE_WARNING));
	}

	int32 CountSwipeActions() const { return (int32)fSwipeActions.size(); }

	// In editing mode a green plus in place of the red minus (version 5): a
	// tap sends this message (an "Add phone" row).
	void SetInsertMessage(BMessage* message)
	{
		delete fInsertMessage;
		fInsertMessage = message;
	}
	BMessage* InsertMessage() const { return fInsertMessage; }

	// The message of the detail button (B_ROW_DETAIL_BUTTON).
	void SetDetailMessage(BMessage* message)
	{
		delete fDetailMessage;
		fDetailMessage = message;
	}
	BMessage* DetailMessage() const { return fDetailMessage; }

	void SetIcon(const BBitmap* icon)
	{
		delete fIcon;
		fIcon = icon != NULL ? new BBitmap(icon) : NULL;
	}

	void SetGlyph(Glyph glyph)
	{
		fGlyph = glyph;
		fHasGlyphTint = false;
	}

	void SetGlyph(Glyph glyph, rgb_color tint)
	{
		fGlyph = glyph;
		fTint = tint;
		fHasGlyphTint = true;
	}

	void SetAccessory(RowAccessory accessory) { fAccessory = accessory; }
	RowAccessory Accessory() const { return fAccessory; }

	void SetStyle(RowStyle style) { fStyle = style; }
	RowStyle Style() const { return fStyle; }

	// A grey count before the accessory (version 5), as Mail shows unread
	// messages.
	void SetBadge(const char* badge, Tone tone = B_TONE_NEUTRAL)
	{
		fBadgeTone = tone;
		fBadge = badge;
	}
	const char* Badge() const { return fBadge.String(); }

	// Titles and details wrap onto more lines instead of being cut
	// (version 5).
	void SetWrapsText(bool wraps) { fWraps = wraps; }

	// The state a B_ROW_SWITCH shows.
	void SetSwitch(bool on) { fSwitch = on; }
	bool Switch() const { return fSwitch; }

	// A row whose action removes something: its title is red and centred.
	bool IsDestructive() const { return fDestructive; }
	void SetDestructive(bool destructive) { fDestructive = destructive; }

	// A section header: a strip with small capitals, not a tappable row.
	void SetHeader(bool header) { fHeader = header; }
	bool IsHeader() const { return fHeader; }

	// A section footer (version 5): small grey text under the section that
	// wraps, not a tappable row.
	void SetFooter(bool footer) { fFooter = footer; fWraps = footer || fWraps; }
	bool IsFooter() const { return fFooter; }

	bool IsTappable() const { return !fHeader && !fFooter; }

	// Checked in multiple selection editing (TableView::SelectedRows()).
	bool IsChecked() const { return fChecked; }
	void SetChecked(bool checked) { fChecked = checked; }

	virtual void Update(BView* owner, const BFont* font);
	virtual void DrawItem(BView* owner, BRect frame, bool complete = false);

private:
	friend class TableView;

	struct SwipeAction {
		BString label;
		BMessage* message;
		rgb_color color;
	};

	// The lines of text wrapped to a width.
	static void _Wrap(const BFont& font, const BString& text, float width,
		std::vector<BString>& lines)
	{
		lines.clear();
		if (text.IsEmpty())
			return;
		BString line;
		BString word;
		BString rest(text);
		rest << " ";
		for (int32 i = 0; i < rest.Length(); i++) {
			char c = rest[i];
			if (c != ' ' && c != '\n') {
				word << c;
				continue;
			}
			BString candidate(line);
			if (!candidate.IsEmpty())
				candidate << " ";
			candidate << word;
			if (!line.IsEmpty() && font.StringWidth(candidate.String())
					> width) {
				lines.push_back(line);
				line = word;
			} else
				line = candidate;
			word.Truncate(0);
			if (c == '\n') {
				lines.push_back(line);
				line.Truncate(0);
			}
		}
		if (!line.IsEmpty())
			lines.push_back(line);
	}

	BString fTitle;
	BString fDetail;
	BMessage* fMessage;
	BMessage* fDeleteMessage;
	BBitmap* fIcon;
	Glyph fGlyph;
	rgb_color fTint;
	RowAccessory fAccessory;
	bool fHeader;
	bool fHasGlyphTint = false;
	bool fSwitch = false;
	bool fDestructive = false;
	// version 5
	RowStyle fStyle = B_ROW_SUBTITLE;
	BString fBadge;
	Tone fBadgeTone = B_TONE_NEUTRAL;
	bool fWraps = false;
	bool fFooter = false;
	bool fChecked = false;
	BString fDeleteLabel;
	bool fDismiss = false;
	std::vector<SwipeAction> fSwipeActions;
	BMessage* fInsertMessage = NULL;
	BMessage* fDetailMessage = NULL;
	float fTextWidth = 0;
};


// A touch list with tall rows, pictures,
// a highlight under the finger, disclosure chevrons and an editing mode
// in which a red button before a row offers to delete it. Put it in Scroll()
// for flick scrolling. Rows are TableRows; the table owns them.
//
// Version 5 adds a grouped style (sections as rounded cards), a section
// index along the right edge, swipe to delete (and other swipe actions),
// rows that can be dragged into another order, insert rows and multiple
// selection while editing.
class TableView : public BListView {
public:
	virtual void DetachedFromWindow()
	{
		Detail::DetachAccessible(this);
		BListView::DetachedFromWindow();
	}

	virtual void AttachedToWindow()
	{
		BListView::AttachedToWindow();
		Detail::AttachAccessible(this);
	}

	explicit TableView(const char* name)
		:
		BListView(name, B_SINGLE_SELECTION_LIST, B_WILL_DRAW | B_NAVIGABLE
			| B_FULL_UPDATE_ON_RESIZE | B_FRAME_EVENTS),
		fEditing(false),
		fConfirm(-1),
		fDown(-1)
	{
	}

	virtual ~TableView()
	{
		RemoveRows();
		delete fReorderMessage;
	}

	// Rows send their messages to the table's target (BInvoker::SetTarget),
	// or else to the window.

	void RemoveRows()
	{
		while (BListItem* item = RemoveItem((int32)0))
			delete item;
		fConfirm = fDown = -1;
		fTouchMode = kTouchNone;
		fSwipeItem = NULL;
	}

	TableRow* RowAt(int32 index) const
	{
		return dynamic_cast<TableRow*>(ItemAt(index));
	}

	// Editing: each row with a delete message gets a red button before it.
	void SetEditing(bool editing)
	{
		if (fEditing == editing)
			return;
		fEditing = editing;
		fConfirm = -1;
		if (!editing) {
			for (int32 i = 0; i < CountItems(); i++) {
				if (TableRow* row = RowAt(i))
					row->SetChecked(false);
			}
		}
		Invalidate();
	}
	bool IsEditing() const { return fEditing; }

	// Text shown in the middle while the table has no rows.
	void SetEmptyText(const char* text) { fEmpty = text; Invalidate(); }

	int32 ConfirmingRow() const { return fConfirm; }
	void ClearSwipe() { _SetConfirm(-1); }

	// Sections as rounded cards on a striped ground (version 5), as
	// Settings shows them.
	void SetGrouped(bool grouped)
	{
		fGrouped = grouped;
		for (int32 i = 0; i < CountItems(); i++)
			ItemAt(i)->Update(this, be_plain_font);
		Invalidate();
	}
	bool IsGrouped() const { return fGrouped; }

	// The first letters of the section headers along the right edge
	// (version 5); a tap or a drag along it jumps to the section.
	void SetShowsIndex(bool shows) { fShowsIndex = shows; Invalidate(); }

	// While editing, rows show a grip on the right to drag them into
	// another order (version 5). The table moves the row and sends this
	// message with "from" and "to".
	void SetReorderMessage(BMessage* message)
	{
		delete fReorderMessage;
		fReorderMessage = message;
	}

	// While editing, a tap checks or unchecks a row instead of deleting
	// (version 5): Mail's Edit for moving several messages.
	void SetMultipleSelectionEditing(bool multiple)
	{
		fMultiple = multiple;
		Invalidate();
	}
	bool IsMultipleSelectionEditing() const { return fMultiple; }

	std::vector<int32> CheckedRows() const
	{
		std::vector<int32> rows;
		for (int32 i = 0; i < CountItems(); i++) {
			if (TableRow* row = RowAt(i)) {
				if (row->IsChecked())
					rows.push_back(i);
			}
		}
		return rows;
	}

	BRect DeleteButtonRect(BRect frame) const
	{
		TableRow* row = NULL;
		for (int32 i = 0; i < CountItems(); i++) {
			if (const_cast<TableView*>(this)->ItemFrame(i) == frame) {
				row = RowAt(i);
				break;
			}
		}
		BFont font(be_bold_font);
		const char* label = row != NULL ? row->DeleteLabel()
			: BMobileKit::Detail::KitString("Delete");
		float width = font.StringWidth(label) + be_plain_font->Size() * 2;
		float height = fminf(frame.Height() - 10, ControlHeight());
		float top = floorf((frame.top + frame.bottom - height) / 2);
		float right = frame.right - GroupInset() - IndexWidth() - 8;
		return Detail::LayoutRect(frame, BRect(right - width, top, right,
			top + height));
	}

	// The buttons of the swipe actions, left of the Delete button.
	BRect SwipeActionRect(BRect frame, const TableRow* row, int32 action) const
	{
		float right = frame.right - GroupInset() - IndexWidth() - 8;
		BRect button = row->DeleteMessage() != NULL
			? Detail::LayoutRect(frame, DeleteButtonRect(frame))
			: BRect(right, 0, right, 0);
		BFont font(be_bold_font);
		for (int32 i = 0; i <= action; i++) {
			float width = font.StringWidth(
				row->fSwipeActions[i].label.String())
				+ be_plain_font->Size() * 2;
			float height = fminf(frame.Height() - 10, ControlHeight());
			float top = floorf((frame.top + frame.bottom - height) / 2);
			button = BRect(button.left - width - 6, top, button.left - 6,
				top + height);
		}
		return Detail::LayoutRect(frame, button);
	}

	BRect MinusRect(BRect frame) const
	{
		float size = ceilf(be_plain_font->Size() * 1.6f);
		float top = floorf((frame.top + frame.bottom - size) / 2);
		float left = frame.left + ceilf(be_plain_font->Size() * 0.8f)
			+ _GroupInset();
		return Detail::LayoutRect(frame, BRect(left, top, left + size, top + size));
	}

	BRect GripRect(BRect frame) const
	{
		float size = ceilf(be_plain_font->Size() * 1.6f);
		float right = frame.right - ceilf(be_plain_font->Size() * 0.8f)
			- _GroupInset() - (fShowsIndex ? _IndexWidth() : 0);
		float top = floorf((frame.top + frame.bottom - size) / 2);
		return Detail::LayoutRect(frame, BRect(right - size, top, right, top + size));
	}

	BRect DetailButtonRect(BRect frame) const
	{
		float size = ceilf(be_plain_font->Size() * 1.9f);
		float right = frame.right - be_plain_font->Size() - _GroupInset()
			- (fShowsIndex ? _IndexWidth() : 0);
		float top = floorf((frame.top + frame.bottom - size) / 2);
		return Detail::LayoutRect(frame, BRect(right - size, top, right, top + size));
	}

	bool CanReorder() const { return fEditing && fReorderMessage != NULL; }

	// The inset of the rows' cards in the grouped style.
	float GroupInset() const { return _GroupInset(); }
	float IndexWidth() const { return fShowsIndex ? _IndexWidth() : 0; }

	// Whether the row is the first or the last of its section.
	void GetSectionEdges(int32 index, bool* first, bool* last) const
	{
		TableRow* before = RowAt(index - 1);
		TableRow* after = RowAt(index + 1);
		*first = before == NULL || !before->IsTappable();
		*last = after == NULL || !after->IsTappable();
	}

	int32 DraggedRow() const { return fDragging ? fDragRow : -1; }
	float DragOffset() const { return fDragOffset; }

	using BListView::ScrollTo;
	virtual void ScrollTo(BPoint where)
	{
		BListView::ScrollTo(where);
		if (fShowsIndex)
			Invalidate(_IndexRect());
	}

	virtual void Draw(BRect update)
	{
		if (fGrouped) {
			SetHighColor(Detail::FormGround());
			FillRect(update);
		}
		BListView::Draw(update);
		if (fDragging && fDragRow >= 0) {
			// the lifted row follows the finger, with a shadow
			BRect frame = ItemFrame(fDragRow);
			frame.OffsetBy(0, fDragOffset);
			PushState();
			SetDrawingMode(B_OP_ALPHA);
			SetHighColor(0, 0, 0, 50);
			FillRect(frame.OffsetByCopy(0, 3));
			PopState();
			ItemAt(fDragRow)->DrawItem(this, frame, true);
		}
		if (CountItems() == 0 && !fEmpty.IsEmpty()) {
			SetHighColor(ui_color(B_LIST_BACKGROUND_COLOR));
			FillRect(update);
			rgb_color text = ui_color(B_LIST_ITEM_TEXT_COLOR);
			text.alpha = 140;
			BFont font(be_bold_font);
			font.SetSize(ceilf(be_plain_font->Size() * 1.2f));
			SetFont(&font);
			BRect area = Bounds();
			area.bottom = area.top + TargetSize() * 3;
			PushState();
			SetDrawingMode(B_OP_ALPHA);
			SetHighColor(text);
			BString shown(fEmpty);
			font.TruncateString(&shown, B_TRUNCATE_END, area.Width() - 16);
			DrawString(shown.String(), BPoint(floorf((area.left + area.right
				- font.StringWidth(shown.String())) / 2), area.bottom));
			PopState();
		}
		if (fShowsIndex)
			_DrawIndex();
	}

	virtual void MouseDown(BPoint where)
	{
		MakeFocus(true);
		BMessage* event = Window()->CurrentMessage();
		if (event != NULL && (event->GetInt32("buttons", B_PRIMARY_MOUSE_BUTTON)
				& B_PRIMARY_MOUSE_BUTTON) == 0) {
			BListView::MouseDown(where);
			return;
		}
		if (fShowsIndex && _IndexRect().Contains(where)) {
			_JumpToIndex(where.y);
			fIndexTracking = true;
			SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
			return;
		}
		int32 index = IndexOf(where);
		TableRow* row = RowAt(index);
		fDown = -1;
		fDownPart = kRowBody;
		if (row == NULL || !row->IsTappable()) {
			if (fConfirm >= 0)
				_SetConfirm(-1);
			return;
		}
		BRect frame = ItemFrame(index);
		if (fConfirm == index) {
			// the revealed buttons
			if (row->DeleteMessage() != NULL && DeleteButtonRect(frame)
					.InsetByCopy(-4, -4).Contains(where)) {
				fDown = index;
				fDownPart = kRowDelete;
				return;
			}
			for (int32 i = 0; i < row->CountSwipeActions(); i++) {
				if (SwipeActionRect(frame, row, i).InsetByCopy(-3, -4)
						.Contains(where)) {
					fDown = index;
					fDownPart = kRowSwipeAction;
					fDownAction = i;
					return;
				}
			}
		}
		if (fEditing && CanReorder() && GripRect(frame).InsetByCopy(-8, -8)
				.Contains(where)) {
			_StartDrag(index, where.y);
			SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS
				| B_NO_POINTER_HISTORY);
			return;
		}
		if (fEditing && fMultiple) {
			row->SetChecked(!row->IsChecked());
			InvalidateItem(index);
			_Send(row->Message(), index);
			return;
		}
		if (fEditing && row->InsertMessage() != NULL
			&& MinusRect(frame).InsetByCopy(-8, -8).Contains(where)) {
			_Send(row->InsertMessage(), index);
			return;
		}
		if (fEditing && row->DeleteMessage() != NULL
			&& MinusRect(frame).InsetByCopy(-8, -8).Contains(where)) {
			_SetConfirm(fConfirm == index ? -1 : index);
			return;
		}
		if (fConfirm >= 0) {
			_SetConfirm(-1);
			return;
		}
		if (row->Accessory() == B_ROW_DETAIL_BUTTON
			&& DetailButtonRect(frame).InsetByCopy(-6, -6).Contains(where)) {
			fDown = index;
			fDownPart = kRowDetailButton;
			return;
		}
		fDown = index;
		Select(index);
		SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
	}

	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
	{
		if (fIndexTracking) {
			_JumpToIndex(where.y);
			return;
		}
		if (fDragging) {
			_DragTo(where.y);
			return;
		}
		if (fDown >= 0 && fDownPart == kRowBody && IndexOf(where) != fDown) {
			DeselectAll();
			fDown = -1;
		}
		BListView::MouseMoved(where, transit, drag);
	}

	virtual void MouseUp(BPoint where)
	{
		if (fIndexTracking) {
			fIndexTracking = false;
			return;
		}
		if (fDragging) {
			_EndDrag();
			return;
		}
		int32 index = fDown;
		fDown = -1;
		if (index < 0 || IndexOf(where) != index)
			return;
		TableRow* row = RowAt(index);
		if (row == NULL)
			return;
		switch (fDownPart) {
			case kRowDelete:
				fConfirm = -1;
				_Send(row->DeleteMessage(), index);
				return;
			case kRowSwipeAction:
				_SetConfirm(-1);
				if (fDownAction < row->CountSwipeActions())
					_Send(row->fSwipeActions[fDownAction].message, index);
				return;
			case kRowDetailButton:
				_Send(row->DetailMessage(), index);
				return;
			default:
				break;
		}
		_Send(row->Message(), index);
		// The highlight stays a moment, then goes, as on the phone.
		DeselectAll();
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what == B_MOUSE_WHEEL_CHANGED && _Wheel(message))
			return;
		BListView::MessageReceived(message);
	}

	virtual bool InitiateDrag(BPoint, int32, bool) { return false; }

	virtual status_t Invoke(BMessage* message = NULL)
	{
		// BListView reports a change of the selection through Invoke() as
		// well (InvokeNotify(), B_CONTROL_MODIFIED): the press that
		// highlights a row is not a tap on it.
		int32 index = CurrentSelection();
		TableRow* row = RowAt(index);
		if (message == NULL && InvokeKind() == B_CONTROL_INVOKED
			&& row != NULL && row->Message() != NULL) {
			_Send(row->Message(), index);
			return B_OK;
		}
		return BListView::Invoke(message);
	}

	virtual void KeyDown(const char* bytes, int32 numBytes)
	{
		if (numBytes == 1 && bytes[0] == B_DELETE && fEditing) {
			TableRow* row = RowAt(CurrentSelection());
			if (row != NULL && row->DeleteMessage() != NULL) {
				_Send(row->DeleteMessage(), CurrentSelection());
				return;
			}
		}
		BListView::KeyDown(bytes, numBytes);
	}

private:
#ifdef B_MOBILE_KIT_ACCESSIBILITY
	friend class Detail::RowAccessible;
#endif
	enum RowPart { kRowBody, kRowDelete, kRowSwipeAction, kRowDetailButton };

	float _GroupInset() const
	{
		return fGrouped ? ceilf(be_plain_font->Size() * 0.9f) : 0;
	}

	float _IndexWidth() const { return ceilf(be_plain_font->Size() * 1.6f); }

	BRect _IndexRect() const
	{
		BRect bounds = Bounds();
		return Detail::LayoutRect(bounds, BRect(bounds.right - _IndexWidth() + 1,
			bounds.top, bounds.right, bounds.bottom));
	}

	void _IndexEntries(std::vector<BString>& letters,
		std::vector<int32>& rows) const
	{
		for (int32 i = 0; i < CountItems(); i++) {
			TableRow* row = RowAt(i);
			if (row == NULL || !row->IsHeader())
				continue;
			BString letter(row->Title());
			// the first character, whole
			int32 length = 1;
			while (length < letter.Length()
				&& (letter.ByteAt(length) & 0xc0) == 0x80)
				length++;
			letter.Truncate(length);
			letters.push_back(letter);
			rows.push_back(i);
		}
	}

	void _DrawIndex()
	{
		std::vector<BString> letters;
		std::vector<int32> rows;
		_IndexEntries(letters, rows);
		if (letters.empty())
			return;
		BRect strip = _IndexRect();
		PushState();
		if (fIndexTracking) {
			SetDrawingMode(B_OP_ALPHA);
			SetHighColor(0, 0, 0, 40);
			FillRoundRect(strip.InsetByCopy(2, 2), strip.Width() / 2,
				strip.Width() / 2);
		}
		BFont font(be_bold_font);
		font.SetSize(ceilf(be_plain_font->Size() * 0.8f));
		SetFont(&font);
		float pitch = fminf(font.Size() * 1.5f, (strip.Height() - 8)
			/ letters.size());
		float top = (strip.top + strip.bottom - pitch * letters.size()) / 2;
		rgb_color color = CurrentSkin().displayActive;
		rgb_color tint;
		if (CurrentTint(&tint))
			color = tint;
		for (size_t i = 0; i < letters.size(); i++) {
			DrawCentered(this, letters[i].String(), BRect(strip.left,
				top + i * pitch, strip.right, top + (i + 1) * pitch - 1), color,
				BMobileKit::Detail::MakeColor(0, 0, 0, 0));
		}
		PopState();
	}

	void _JumpToIndex(float y)
	{
		std::vector<BString> letters;
		std::vector<int32> rows;
		_IndexEntries(letters, rows);
		if (letters.empty())
			return;
		BRect strip = _IndexRect();
		BFont font(be_bold_font);
		font.SetSize(ceilf(be_plain_font->Size() * 0.8f));
		float pitch = fminf(font.Size() * 1.5f, (strip.Height() - 8)
			/ letters.size());
		float top = (strip.top + strip.bottom - pitch * letters.size()) / 2;
		int32 entry = (int32)floorf((y - top) / pitch);
		entry = std::max((int32)0, std::min((int32)letters.size() - 1, entry));
		BRect frame = ItemFrame(rows[entry]);
		ScrollTo(BPoint(0, frame.top));
	}

	void _StartDrag(int32 index, float y)
	{
		fDragging = true;
		fDragRow = index;
		fDragStart = y;
		fDragOffset = 0;
		Invalidate();
	}

	void _DragTo(float y)
	{
		fDragOffset = y - fDragStart;
		// the row it is over takes its place
		BRect frame = ItemFrame(fDragRow).OffsetByCopy(0, fDragOffset);
		float middle = (frame.top + frame.bottom) / 2;
		int32 over = IndexOf(BPoint(frame.left + 1, middle));
		TableRow* target = RowAt(over);
		if (over >= 0 && over != fDragRow && target != NULL
			&& target->IsTappable()) {
			BRect old = ItemFrame(fDragRow);
			MoveItem(fDragRow, over);
			BRect moved = ItemFrame(over);
			fDragStart += moved.top - old.top;
			fDragOffset = y - fDragStart;
			if (fDragFrom < 0)
				fDragFrom = fDragRow;
			fDragRow = over;
		}
		Invalidate();
	}

	void _EndDrag()
	{
		fDragging = false;
		int32 from = fDragFrom;
		int32 to = fDragRow;
		fDragFrom = -1;
		fDragRow = -1;
		fDragOffset = 0;
		Invalidate();
		if (from >= 0 && from != to && fReorderMessage != NULL) {
			BMessage message(*fReorderMessage);
			message.AddInt32("from", from);
			message.AddInt32("to", to);
			message.AddPointer("source", this);
			BMessenger target = Messenger().IsValid() ? Messenger()
				: BMessenger(Window());
			target.SendMessage(&message);
		}
	}

	// A finger across a row reveals its buttons; along the grip it drags the
	// row; along the index it jumps.
	bool _Wheel(BMessage* message)
	{
		float pixelsX, pixelsY;
		if (message->FindFloat("be:wheel_pixel_delta_x", &pixelsX) != B_OK
			|| message->FindFloat("be:wheel_pixel_delta_y", &pixelsY) != B_OK)
			return false;
		int32 phase = message->GetInt32("be:wheel_phase",
			BMobileKit::Detail::kWheelPhaseNone);
		bool ended = phase == BMobileKit::Detail::kWheelPhaseEnded
			|| phase == BMobileKit::Detail::kWheelPhaseNone
			|| message->GetBool("be:wheel_momentum", false);
		if (phase == BMobileKit::Detail::kWheelPhaseBegan) {
			BPoint where;
			uint32 buttons;
			if (message->FindPoint("mobile:origin", &where) == B_OK)
				ConvertFromScreen(&where);
			else
				GetMouse(&where, &buttons, false);
			fTouchStart = where;
			fTouchMoved = BPoint(0, 0);
			fTouchMode = kTouchNone;
			int32 index = IndexOf(where);
			TableRow* row = RowAt(index);
			if (fShowsIndex && _IndexRect().Contains(where)) {
				fTouchMode = kTouchIndex;
				fIndexTracking = true;
			} else if (row != NULL && CanReorder()
				&& GripRect(ItemFrame(index)).InsetByCopy(-8, -8)
					.Contains(where)) {
				fTouchMode = kTouchGrip;
				_StartDrag(index, where.y);
			} else if (row != NULL && row->IsTappable() && !fEditing
				&& fabsf(pixelsX) > fabsf(pixelsY)
				&& (row->DeleteMessage() != NULL
					|| row->CountSwipeActions() > 0)) {
				fTouchMode = kTouchSwipe;
				fSwipeRow = index;
				fSwipeItem = row;
			}
		}
		switch (fTouchMode) {
			case kTouchIndex:
				// the finger moves against the pixel deltas
				fTouchMoved.y -= pixelsY;
				_JumpToIndex(fTouchStart.y + fTouchMoved.y);
				if (ended) {
					fIndexTracking = false;
					fTouchMode = kTouchNone;
					Invalidate(_IndexRect());
				}
				return true;
			case kTouchGrip:
				fTouchMoved.y -= pixelsY;
				_DragTo(fTouchStart.y + fTouchMoved.y);
				if (ended) {
					_EndDrag();
					fTouchMode = kTouchNone;
				}
				return true;
			case kTouchSwipe:
				fTouchMoved.x += Detail::IsRightToLeft() ? pixelsX : -pixelsX;
				if (ended) {
					TableRow* row = RowAt(fSwipeRow);
					if (row == NULL || row != fSwipeItem || fEditing) {
						fTouchMode = kTouchNone;
						return true;
					}
					if (row->SwipeToDismiss() && row->DeleteMessage() != NULL
						&& fTouchMoved.x < -Bounds().Width() * 0.55f) {
						_SetConfirm(-1);
						_Send(row->DeleteMessage(), fSwipeRow);
					} else if (fabsf(fTouchMoved.x) > TargetSize() * 0.8f) {
						_SetConfirm(fConfirm == fSwipeRow && fTouchMoved.x > 0
							? -1 : fSwipeRow);
					}
					fTouchMode = kTouchNone;
				}
				return true;
			default:
				return false;
		}
	}

	void _SetConfirm(int32 index)
	{
		if (fConfirm >= 0)
			InvalidateItem(fConfirm);
		fConfirm = index;
		if (fConfirm >= 0)
			InvalidateItem(fConfirm);
	}

	status_t _Send(const BMessage* source, int32 index)
	{
		if (source == NULL)
			return B_BAD_VALUE;
		BMessage message(*source);
		message.AddInt32("index", index);
		message.AddPointer("source", this);
		if (TableRow* row = RowAt(index))
			message.AddBool("checked", row->IsChecked());
		BMessenger target = Messenger().IsValid() ? Messenger()
			: BMessenger(Window());
		return target.SendMessage(&message);
	}

	enum TouchMode { kTouchNone, kTouchIndex, kTouchGrip, kTouchSwipe };

	bool fEditing;
	int32 fConfirm;
	int32 fDown;
	bool fDownOnDelete = false;
	BString fEmpty;
	// version 5
	bool fGrouped = false;
	bool fShowsIndex = false;
	bool fIndexTracking = false;
	bool fMultiple = false;
	BMessage* fReorderMessage = NULL;
	RowPart fDownPart = kRowBody;
	int32 fDownAction = 0;
	bool fDragging = false;
	int32 fDragRow = -1;
	int32 fDragFrom = -1;
	float fDragStart = 0;
	float fDragOffset = 0;
	TouchMode fTouchMode = kTouchNone;
	BPoint fTouchStart;
	BPoint fTouchMoved;
	int32 fSwipeRow = -1;
	TableRow* fSwipeItem = NULL;
};


inline void
TableRow::Update(BView* owner, const BFont* font)
{
	BListItem::Update(owner, font);
	float size = be_plain_font->Size();
	TableView* table = dynamic_cast<TableView*>(owner);
	bool grouped = table != NULL && table->IsGrouped();
	if (fHeader) {
		SetHeight(ceilf(size * (grouped ? 2.8f : 2.4f)));
		return;
	}
	float minimum = fDetail.IsEmpty() || fStyle != B_ROW_SUBTITLE
		? fmaxf(TargetSize(), ceilf(size * 3.6f))
		: fmaxf(TargetSize(), ceilf(size * 4.4f));
	if (!fWraps) {
		SetHeight(minimum);
		return;
	}
	// wrapped: as many lines as the text needs at the owner's width
	float width = owner->Bounds().Width() - size * 4
		- (table != NULL ? table->GroupInset() * 2 + table->IndexWidth() : 0);
	if (fIcon != NULL || fGlyph != B_GLYPH_NONE)
		width -= size * 3;
	if (fAccessory != B_ROW_NO_ACCESSORY)
		width -= size * 3;
	width = fmaxf(size * 6, width);
	fTextWidth = width;
	BFont title(fFooter ? be_plain_font : be_bold_font);
	title.SetSize(ceilf(size * (fFooter ? 0.9f : 1.15f)));
	BFont detail(be_plain_font);
	std::vector<BString> titleLines, detailLines;
	_Wrap(title, fTitle, width, titleLines);
	_Wrap(detail, fDetail, width, detailLines);
	font_height titleHeight, detailHeight;
	title.GetHeight(&titleHeight);
	detail.GetHeight(&detailHeight);
	float height = titleLines.size() * ceilf(titleHeight.ascent
		+ titleHeight.descent + titleHeight.leading)
		+ detailLines.size() * ceilf(detailHeight.ascent + detailHeight.descent
			+ detailHeight.leading) + size * 1.4f;
	SetHeight(fFooter ? ceilf(height) : fmaxf(minimum, ceilf(height)));
}


inline void
TableRow::DrawItem(BView* owner, BRect frame, bool /*complete*/)
{
	const Skin& skin = CurrentSkin();
	TableView* table = dynamic_cast<TableView*>(owner);
	float size = be_plain_font->Size();
	rgb_color background = ui_color(B_LIST_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_LIST_ITEM_TEXT_COLOR);
	const BRect rowFrame = frame;
	auto layout = [rowFrame](BRect rect) {
		return Detail::LayoutRect(rowFrame, rect);
	};
	auto textX = [rowFrame](float left, const BFont& font, const BString& text) {
		return Detail::IsRightToLeft()
			? Detail::LayoutX(rowFrame, left, font.StringWidth(text.String()))
			: left;
	};
	bool grouped = table != NULL && table->IsGrouped();
	int32 index = table != NULL ? table->IndexOf(this) : -1;
	owner->PushState();
	if (fHeader) {
		rgb_color ground = grouped ? Detail::FormGround() : background;
		owner->SetHighColor(ground);
		owner->FillRect(frame);
		if (table != NULL) {
			frame.left += table->GroupInset();
			frame.right -= table->GroupInset() + table->IndexWidth();
		}
		Detail::DrawDivider(owner, layout(frame), fTitle.String(), ground);
		owner->PopState();
		return;
	}
	if (fFooter) {
		if (!grouped) {
			owner->SetHighColor(background);
			owner->FillRect(frame);
		}
		BFont font(be_plain_font);
		font.SetSize(ceilf(size * 0.9f));
		owner->SetFont(&font);
		owner->SetDrawingMode(B_OP_ALPHA);
		owner->SetHighColor(grouped ? Detail::SectionCaptionColor()
			: MixColors(background, text, 0.75f));
		std::vector<BString> lines;
		float inset = table != NULL ? table->GroupInset() : 0;
		_Wrap(font, fTitle, frame.Width() - inset * 2 - size * 2, lines);
		font_height height;
		font.GetHeight(&height);
		float y = frame.top + size * 0.5f + height.ascent;
		for (size_t i = 0; i < lines.size(); i++) {
			float x = grouped ? floorf((frame.left + frame.right
				- font.StringWidth(lines[i].String())) / 2)
				: textX(frame.left + size, font, lines[i]);
			owner->DrawString(lines[i].String(), BPoint(x, y));
			y += ceilf(height.ascent + height.descent + height.leading);
		}
		owner->PopState();
		return;
	}
	bool selected = IsSelected();
	BRect card = frame;
	float radius = 0;
	bool first = true, last = true;
	if (grouped) {
		float inset = table->GroupInset();
		card.left += inset;
		card.right -= inset + table->IndexWidth();
		table->GetSectionEdges(index, &first, &last);
		radius = ceilf(size * 0.8f);
		// the card, rounded at the ends of its section
		owner->SetHighColor(MixColors(background, text, 0.22f));
		BRect outline = layout(card);
		if (first || last) {
			BRect rounded = outline;
			if (!first)
				rounded.top -= radius * 2;
			if (!last)
				rounded.bottom += radius * 2;
			BRegion clip(outline);
			owner->ConstrainClippingRegion(&clip);
			owner->FillRoundRect(rounded, radius, radius);
			owner->SetHighColor(selected ? skin.fillBottom : background);
			owner->FillRoundRect(rounded.InsetByCopy(1, 1), radius - 1,
				radius - 1);
			owner->ConstrainClippingRegion(NULL);
		} else {
			owner->FillRect(outline);
			owner->SetHighColor(selected ? skin.fillBottom : background);
			owner->FillRect(outline.InsetByCopy(1, 0));
		}
		if (selected)
			text = make_color(255, 255, 255);
		if (!last) {
			owner->SetHighColor(MixColors(background, text, 0.16f));
			Detail::DrawDivider(owner, BPoint(outline.left + 1, frame.bottom),
				BPoint(outline.right - 1, frame.bottom));
		}
	} else {
		if (selected) {
			owner->SetHighColor(skin.fillBottom);
			owner->FillRect(frame);
			text = make_color(255, 255, 255);
		} else {
			owner->SetHighColor(background);
			owner->FillRect(frame);
		}
		TableRow* next = table != NULL && index >= 0
			? dynamic_cast<TableRow*>(table->ItemAt(index + 1)) : NULL;
		if (next != NULL && !next->IsHeader()) {
			owner->SetHighColor(MixColors(background, text, 0.16f));
			Detail::DrawDivider(owner, BPoint(frame.left + size, frame.bottom),
				BPoint(frame.right - size, frame.bottom));
		}
	}
	frame = card;
	float left = frame.left + size;
	bool editing = table != NULL && table->IsEditing();
	bool multiple = editing && table->IsMultipleSelectionEditing();
	bool deletable = editing && !multiple && fDeleteMessage != NULL;
	bool insertable = editing && !multiple && fInsertMessage != NULL;
	bool confirming = table != NULL && table->ConfirmingRow() == index;
	if (multiple) {
		// an empty circle, or a red one with a check
		BRect circle = table->MinusRect(rowFrame);
		owner->SetDrawingMode(B_OP_ALPHA);
		if (fChecked) {
			owner->SetHighColor(make_color(150, 20, 20));
			owner->FillEllipse(circle);
			FillGradient(owner, circle.InsetByCopy(1, 1),
				make_color(240, 92, 86), make_color(204, 30, 26),
				circle.Width() / 2);
			DrawGlyph(owner, B_GLYPH_CHECK, circle.InsetByCopy(
				circle.Width() * 0.22f, circle.Width() * 0.22f),
				make_color(255, 255, 255));
		} else {
			owner->SetHighColor(MixColors(background, text, 0.35f));
			owner->StrokeEllipse(circle);
		}
		left = layout(circle).right + size * 0.8f;
	} else if (deletable || insertable) {
		BRect minus = table->MinusRect(rowFrame);
		owner->SetDrawingMode(B_OP_ALPHA);
		rgb_color dark = insertable ? make_color(20, 110, 30)
			: make_color(150, 20, 20);
		rgb_color top = insertable ? make_color(110, 210, 100)
			: make_color(240, 92, 86);
		rgb_color bottom = insertable ? make_color(40, 150, 40)
			: make_color(204, 30, 26);
		owner->SetHighColor(dark);
		owner->FillEllipse(minus);
		FillGradient(owner, minus.InsetByCopy(1, 1), top, bottom,
			minus.Width() / 2);
		owner->SetHighColor(255, 255, 255);
		owner->SetPenSize(fmaxf(2.0f, roundf(minus.Height() / 7)));
		if (confirming || insertable) {
			// the minus turns upright while the Delete button shows; a
			// plus has both
			owner->StrokeLine(BPoint((minus.left + minus.right) / 2,
				minus.top + minus.Height() * 0.26f),
				BPoint((minus.left + minus.right) / 2,
					minus.bottom - minus.Height() * 0.26f));
		}
		if (!confirming || insertable) {
			owner->StrokeLine(BPoint(minus.left + minus.Width() * 0.26f,
				(minus.top + minus.bottom) / 2),
				BPoint(minus.right - minus.Width() * 0.26f,
					(minus.top + minus.bottom) / 2));
		}
		owner->SetPenSize(1);
		left = layout(minus).right + size * 0.8f;
	}
	float picture = ceilf(fminf(frame.Height() - size, size * 2.2f));
	BRect box(left, floorf((frame.top + frame.bottom - picture) / 2),
		left + picture, floorf((frame.top + frame.bottom + picture) / 2));
	if (fIcon != NULL) {
		owner->SetDrawingMode(B_OP_ALPHA);
		owner->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		BRect source = fIcon->Bounds();
		float scale = fminf(box.Width() / (source.Width() + 1),
			box.Height() / (source.Height() + 1));
		float width = (source.Width() + 1) * scale;
		float height = (source.Height() + 1) * scale;
		BRect target(0, 0, width - 1, height - 1);
		target.OffsetTo(floorf((box.left + box.right - width) / 2),
			floorf((box.top + box.bottom - height) / 2));
		owner->DrawBitmap(fIcon, source, layout(target), B_FILTER_BITMAP_BILINEAR);
		left = box.right + size * 0.8f;
	} else if (fGlyph != B_GLYPH_NONE) {
		rgb_color tint = fHasGlyphTint ? fTint : MakeTint();
		DrawGlyph(owner, fGlyph, layout(box).InsetByCopy(picture * 0.08f,
			picture * 0.08f), selected ? text : tint);
		left = box.right + size * 0.8f;
	}
	float right = frame.right - size;
	if (!grouped && table != NULL)
		right -= table->IndexWidth();
	if (confirming) {
		BRect button = table->DeleteButtonRect(rowFrame);
		if (fDeleteMessage != NULL) {
			DrawPlate(owner, button, Metrics::MediumRadius(),
				ToneColor(B_TONE_ERROR), make_color(149, 39, 32));
			BFont bold(be_bold_font);
			owner->SetFont(&bold);
			DrawCentered(owner, DeleteLabel(), button,
				make_color(255, 255, 255), make_color(0, 0, 0, 110));
			right = layout(button).left - size * 0.5f;
		} else
			right = layout(button).right;
		for (int32 i = 0; i < (int32)fSwipeActions.size(); i++) {
			BRect action = table->SwipeActionRect(rowFrame, this, i);
			rgb_color color = fSwipeActions[i].color;
			DrawPlate(owner, action, Metrics::MediumRadius(),
				MixColors(color, make_color(255, 255, 255), 0.08f), color);
			BFont bold(be_bold_font);
			owner->SetFont(&bold);
			DrawCentered(owner, fSwipeActions[i].label.String(), action,
				make_color(255, 255, 255), make_color(0, 0, 0, 110));
			right = layout(action).left - size * 0.5f;
		}
	} else if (editing && table->CanReorder() && !multiple) {
		// the grip: three lines
		BRect grip = table->GripRect(rowFrame);
		owner->SetHighColor(MixColors(background, text, 0.45f));
		for (int i = 0; i < 3; i++) {
			float y = floorf(grip.top + grip.Height() * (0.3f + i * 0.2f));
			owner->FillRect(BRect(grip.left, y, grip.right,
				y + fmaxf(1.0f, roundf(size * 0.12f)) - 1));
		}
		right = layout(grip).left - size * 0.6f;
	} else if (fAccessory == B_ROW_SWITCH) {
		float height = BMobileKit::Detail::SwitchHeight();
		float width = BMobileKit::Detail::SwitchWidth();
		BRect track(right - width, floorf((frame.top + frame.bottom - height)
			/ 2), right, floorf((frame.top + frame.bottom - height) / 2)
				+ height);
		rgb_color top = CurrentSkin().selectedTop;
		rgb_color bottom = CurrentSkin().selectedBottom;
		BMobileKit::Detail::TintColors(top, bottom);
		BMobileKit::Detail::DrawSwitch(owner, layout(track), fSwitch ? 1 : 0, true,
			BMobileKit::Detail::KitString("ON"), BMobileKit::Detail::KitString("OFF"), top, bottom);
		right = track.left - size * 0.6f;
	} else if (fAccessory == B_ROW_DETAIL_BUTTON) {
		BRect button = table != NULL
			? table->DetailButtonRect(rowFrame)
			: layout(BRect(right - size * 1.9f, frame.top, right, frame.bottom));
		owner->SetDrawingMode(B_OP_ALPHA);
		owner->SetHighColor(255, 255, 255);
		owner->FillEllipse(button);
		rgb_color top = CurrentSkin().fillTop;
		rgb_color bottom = CurrentSkin().fillBottom;
		BMobileKit::Detail::TintColors(top, bottom);
		FillGradient(owner, button.InsetByCopy(2, 2), top, bottom,
			button.Width() / 2 - 2);
		float glyph = button.Width() * 0.75f;
		BPoint center((button.left + button.right) / 2,
			(button.top + button.bottom) / 2);
		DrawGlyph(owner, B_GLYPH_CHEVRON, BRect(center.x - glyph / 2,
			center.y - glyph / 2, center.x + glyph / 2, center.y + glyph / 2),
			make_color(255, 255, 255));
		right = layout(button).left - size * 0.6f;
	} else if (fAccessory == B_ROW_CHEVRON || fAccessory == B_ROW_CHECK) {
		float glyph = ceilf(size * 1.6f);
		BRect accessory(right - glyph, floorf((frame.top + frame.bottom
			- glyph) / 2), right, floorf((frame.top + frame.bottom
				+ glyph) / 2));
		rgb_color color = fAccessory == B_ROW_CHECK ? skin.displayActive
			: MixColors(background, text, 0.63f);
		if (selected)
			color = text;
		DrawGlyph(owner, fAccessory == B_ROW_CHEVRON ? B_GLYPH_CHEVRON
			: B_GLYPH_CHECK, layout(accessory), color);
		right = accessory.left - size * 0.6f;
	}
	if (!fBadge.IsEmpty() && !confirming) {
		// a grey pill with the count
		BFont bold(be_bold_font);
		bold.SetSize(ceilf(size * 0.9f));
		float height = ceilf(size * 1.5f);
		float width = fmaxf(height * 1.4f, bold.StringWidth(fBadge.String())
			+ size * 1.2f);
		BRect pill(right - width, floorf((frame.top + frame.bottom - height)
			/ 2), right, floorf((frame.top + frame.bottom - height) / 2)
				+ height);
		owner->SetDrawingMode(B_OP_ALPHA);
		owner->SetHighColor(selected ? make_color(255, 255, 255)
			: ToneColor(fBadgeTone));
		owner->FillRoundRect(layout(pill), height / 2, height / 2);
		owner->SetFont(&bold);
		DrawCentered(owner, fBadge.String(), layout(pill), selected ? skin.fillBottom
			: make_color(255, 255, 255), BMobileKit::Detail::MakeColor(0, 0, 0, 0));
		right = pill.left - size * 0.6f;
	}
	BFont title(be_bold_font);
	title.SetSize(ceilf(size * 1.15f));
	BFont detail(be_plain_font);
	font_height titleHeight, detailHeight;
	title.GetHeight(&titleHeight);
	detail.GetHeight(&detailHeight);
	float width = fmaxf(0.0f, right - left);
	owner->SetDrawingMode(B_OP_ALPHA);
	if (fDestructive) {
		BString shownTitle(fTitle);
		title.TruncateString(&shownTitle, B_TRUNCATE_END, width);
		owner->SetFont(&title);
		owner->SetHighColor(selected ? text : make_color(204, 34, 30));
		float textWidth = title.StringWidth(shownTitle.String());
		owner->DrawString(shownTitle.String(), BPoint(floorf(Detail::LayoutX(rowFrame,
			(frame.left + frame.right - textWidth) / 2, textWidth)), floorf((frame.top + frame.bottom
				+ titleHeight.ascent - titleHeight.descent) / 2)));
		owner->PopState();
		return;
	}
	rgb_color secondary = selected ? text : MixColors(background, text, 0.6f);
	float middle = floorf((frame.top + frame.bottom + titleHeight.ascent
		- titleHeight.descent) / 2);
	if (fStyle == B_ROW_VALUE && !fWraps) {
		// the title on the left, the value on the right
		BString value(fDetail);
		BFont plain(be_plain_font);
		plain.SetSize(title.Size());
		plain.TruncateString(&value, B_TRUNCATE_MIDDLE, width * 0.55f);
		float valueWidth = plain.StringWidth(value.String());
		BString shownTitle(fTitle);
		title.TruncateString(&shownTitle, B_TRUNCATE_END,
			width - valueWidth - size);
		owner->SetFont(&title);
		owner->SetHighColor(text);
		owner->DrawString(shownTitle.String(), BPoint(textX(left, title, shownTitle), middle));
		owner->SetFont(&plain);
		owner->SetHighColor(selected ? text : BMobileKit::Detail::RowValueColor());
		owner->DrawString(value.String(), BPoint(Detail::LayoutX(rowFrame,
			right - valueWidth, valueWidth), middle));
		owner->PopState();
		return;
	}
	if (fStyle == B_ROW_LABEL_VALUE && !fWraps) {
		// a small accent label in a fixed column, then the value
		BFont label(be_bold_font);
		label.SetSize(ceilf(size * 0.9f));
		float column = fminf(size * 6.5f, width * 0.35f);
		BString shownLabel(fTitle);
		label.TruncateString(&shownLabel, B_TRUNCATE_END, column - size * 0.6f);
		owner->SetFont(&label);
		owner->SetHighColor(selected ? text : BMobileKit::Detail::RowValueColor());
		owner->DrawString(shownLabel.String(), BPoint(textX(left + column
			- size * 0.6f - label.StringWidth(shownLabel.String()), label, shownLabel), middle));
		BString value(fDetail);
		title.TruncateString(&value, B_TRUNCATE_END, width - column);
		owner->SetFont(&title);
		owner->SetHighColor(text);
		owner->DrawString(value.String(), BPoint(textX(left + column, title, value), middle));
		owner->PopState();
		return;
	}
	std::vector<BString> titleLines, detailLines;
	if (fWraps) {
		_Wrap(title, fTitle, width, titleLines);
		_Wrap(detail, fDetail, width, detailLines);
	} else {
		BString shownTitle(fTitle), shownDetail(fDetail);
		title.TruncateString(&shownTitle, B_TRUNCATE_END, width);
		detail.TruncateString(&shownDetail, B_TRUNCATE_MIDDLE, width);
		titleLines.push_back(shownTitle);
		if (!fDetail.IsEmpty())
			detailLines.push_back(shownDetail);
	}
	float titleLine = ceilf(titleHeight.ascent + titleHeight.descent
		+ (fWraps ? titleHeight.leading : 0));
	float detailLine = ceilf(detailHeight.ascent + detailHeight.descent
		+ (fWraps ? detailHeight.leading : 0));
	float block = titleLines.size() * titleLine + detailLines.size()
		* detailLine + (detailLines.empty() ? 0 : size * 0.2f);
	float baseline = floorf((frame.top + frame.bottom - block) / 2
		+ titleHeight.ascent);
	owner->SetLowColor(selected ? skin.fillBottom : background);
	owner->SetFont(&title);
	owner->SetHighColor(text);
	for (size_t i = 0; i < titleLines.size(); i++) {
		owner->DrawString(titleLines[i].String(),
			BPoint(textX(left, title, titleLines[i]), baseline));
		baseline += titleLine;
	}
	if (!detailLines.empty()) {
		owner->SetFont(&detail);
		owner->SetHighColor(secondary);
		baseline += -titleLine + titleHeight.descent + size * 0.2f
			+ detailHeight.ascent;
		for (size_t i = 0; i < detailLines.size(); i++) {
			owner->DrawString(detailLines[i].String(),
				BPoint(textX(left, detail, detailLines[i]), baseline));
			baseline += detailLine;
		}
	}
	owner->PopState();
}


// #pragma mark - CardGrid (version 3)

// A grid of cards, each a picture of a page under a strip with its icon, its
// title and a close button, as a browser shows its open tabs. Tap a card to
// open it; tap ✕ or swipe the card sideways off the grid to close it. The
// grid scrolls vertically in Scroll(); give it the aspect of the pictures.
// The open and close messages go with "id" (int64) and "index".
class CardGrid : public BView {
public:
	virtual void DetachedFromWindow()
	{
		Detail::DetachAccessible(this);
		BView::DetachedFromWindow();
	}

	CardGrid(const char* name, BMessage* open, BMessage* close)
		:
		BView(name, B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE
			| B_NAVIGABLE),
		fOpen(open),
		fClose(close),
		fSelected(0),
		fAspect(1.4f),
		fColumns(2),
		fDown(-1),
		fDownOnClose(false),
		fSwiping(-1),
		fSwipe(0)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	virtual ~CardGrid()
	{
		Detail::DetachAccessible(this);
		RemoveCards();
		delete fOpen;
		delete fClose;
	}

	void SetTarget(const BMessenger& target) { fTarget = target; }

	// The pictures are copied; either may be NULL.
	int32 AddCard(int64 id, const char* title, const BBitmap* picture,
		const BBitmap* icon)
	{
		Card card;
		card.id = id;
		card.title = title;
		card.picture = picture != NULL ? new BBitmap(picture) : NULL;
		card.icon = icon != NULL ? new BBitmap(icon) : NULL;
		fCards.push_back(card);
		_Relayout();
		return (int32)fCards.size() - 1;
	}

	void RemoveCards()
	{
		for (size_t i = 0; i < fCards.size(); i++) {
			delete fCards[i].picture;
			delete fCards[i].icon;
		}
		fCards.clear();
		fDown = fSwiping = -1;
		fSwipe = 0;
		_Relayout();
	}

	int32 IndexAt(BPoint where) const
	{
		for (size_t i = 0; i < fCards.size(); i++) {
			if (CardRect(i).Contains(where))
				return i;
		}
		return -1;
	}

	int32 CountCards() const { return (int32)fCards.size(); }

	// The card drawn with a ring around it (the page on show).
	void SetSelected(int64 id) { fSelected = id; Invalidate(); }

	// Height of a picture over its width.
	void SetAspect(float aspect)
	{
		if (aspect > 0.2f && aspect < 5 && aspect != fAspect) {
			fAspect = aspect;
			_Relayout();
		}
	}

	// What the grid says while it has no cards: a glyph over a heading and
	// lines of explanation (separated by newlines).
	void SetEmptyText(const char* text, Glyph glyph = B_GLYPH_NONE)
	{
		fEmpty = text;
		fEmptyGlyph = glyph;
		Invalidate();
	}

	void ScrollToSelected()
	{
		for (size_t i = 0; i < fCards.size(); i++) {
			if (fCards[i].id != fSelected)
				continue;
			BRect card = CardRect(i);
			BRect bounds = Bounds();
			if (card.top < bounds.top || card.bottom > bounds.bottom) {
				float top = fmaxf(0.0f, card.top - _Gap());
				ScrollTo(0, fminf(top, fmaxf(0.0f, _ContentHeight()
					- bounds.Height())));
			}
			return;
		}
	}

	BRect CardRect(int32 index) const
	{
		float gap = _Gap();
		float width = Bounds().Width() + 1;
		float cardWidth = floorf((width - gap * (fColumns + 1)) / fColumns);
		float cardHeight = _CardHeight(cardWidth);
		int32 row = index / fColumns, column = index % fColumns;
		BRect rect(0, 0, cardWidth - 1, cardHeight - 1);
		rect.OffsetTo(gap + column * (cardWidth + gap),
			gap + row * (cardHeight + gap));
		rect = Detail::LayoutRect(Bounds(), rect);
		if (index == fSwiping)
			rect.OffsetBy(fSwipe, 0);
		return rect;
	}

	virtual void FrameResized(float /*width*/, float /*height*/)
	{
		_Relayout();
	}

	virtual void AttachedToWindow()
	{
		BView::AttachedToWindow();
#ifdef B_MOBILE_KIT_ACCESSIBILITY
		Detail::AttachChoices(this, B_ACCESSIBLE_ROLE_LIST);
#endif
		_Relayout();
	}

	virtual void Draw(BRect update)
	{
		const Skin& skin = CurrentSkin();
		BRect bounds = Bounds();
		// a cloth-coloured table under the cards
		BRect table = bounds;
		FillGradient(this, table, MixColors(skin.stage, skin.fillBottom, 0.44f),
			skin.stage);
		PushState();
		SetDrawingMode(B_OP_ALPHA);
		SetHighColor(255, 255, 255, 10);
		for (float y = floorf(update.top / 3) * 3; y <= update.bottom; y += 3)
			Detail::DrawDivider(this, BPoint(update.left, y), BPoint(update.right, y));
		PopState();
		if (fCards.empty() && !fEmpty.IsEmpty())
			_DrawEmpty(bounds);
		for (size_t i = 0; i < fCards.size(); i++) {
			BRect card = CardRect(i);
			if (card.InsetByCopy(-8, -8).Intersects(update))
				_DrawCard(i, card);
		}
	}

	virtual void MouseDown(BPoint where)
	{
		MakeFocus(true);
		fDown = IndexAt(where);
		fDownOnClose = fDown >= 0
			&& _CloseRect(CardRect(fDown)).InsetByCopy(-6, -6).Contains(where);
		if (fDown >= 0) {
			SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
			Invalidate(CardRect(fDown).InsetByCopy(-8, -8));
		}
	}

	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
	{
		if (fDown >= 0 && IndexAt(where) != fDown) {
			Invalidate(CardRect(fDown).InsetByCopy(-8, -8));
			fDown = -1;
		}
	}

	virtual void MouseUp(BPoint where)
	{
		int32 index = fDown;
		fDown = -1;
		if (index < 0)
			return;
		Invalidate(CardRect(index).InsetByCopy(-8, -8));
		if (IndexAt(where) != index)
			return;
		bool onClose = _CloseRect(CardRect(index)).InsetByCopy(-6, -6)
			.Contains(where);
		_Send(onClose && fDownOnClose ? fClose : fOpen, index);
	}

	// A finger moved sideways along a card (touch scrolling) slides it; let
	// go past a third of its width to close it.
	virtual void MessageReceived(BMessage* message)
	{
		float pixelsX, pixelsY;
		if (message->what == B_MOUSE_WHEEL_CHANGED
			&& message->FindFloat("be:wheel_pixel_delta_x", &pixelsX) == B_OK
			&& message->FindFloat("be:wheel_pixel_delta_y", &pixelsY) == B_OK) {
			int32 phase = message->GetInt32("be:wheel_phase",
				Detail::kWheelPhaseNone);
			if (fSwiping < 0 && fabsf(pixelsX) > fabsf(pixelsY)
				&& phase != Detail::kWheelPhaseEnded) {
				BPoint where;
				uint32 buttons;
				GetMouse(&where, &buttons, false);
				fSwiping = IndexAt(where);
				fSwipe = 0;
			}
			if (fSwiping < 0) {
				_ScrollBy(pixelsY);
				return;
			}
			if (fSwiping >= 0) {
				BRect before = CardRect(fSwiping);
				fSwipe -= pixelsX;
				BRect after = CardRect(fSwiping);
				Invalidate((before | after).InsetByCopy(-10, -10));
				if (phase == Detail::kWheelPhaseEnded
					|| phase == Detail::kWheelPhaseNone) {
					int32 index = fSwiping;
					bool close = fabsf(fSwipe) > before.Width() / 3;
					fSwiping = -1;
					fSwipe = 0;
					Invalidate();
					if (close)
						_Send(fClose, index);
				}
				return;
			}
		}
		if (message->what == B_MOUSE_WHEEL_CHANGED
			&& ScrollBar(B_VERTICAL) == NULL) {
			_ScrollBy(message->GetFloat("be:wheel_delta_y", 0) * TargetSize());
			return;
		}
		BView::MessageReceived(message);
	}

	virtual void KeyDown(const char* bytes, int32 numBytes)
	{
		int32 index = -1;
		for (size_t i = 0; i < fCards.size(); i++) {
			if (fCards[i].id == fSelected)
				index = i;
		}
		int32 next = index;
		if (numBytes == 1) {
			switch (bytes[0]) {
				case B_LEFT_ARROW: next += Detail::IsRightToLeft() ? 1 : -1; break;
				case B_RIGHT_ARROW: next += Detail::IsRightToLeft() ? -1 : 1; break;
				case B_UP_ARROW: next = index - fColumns; break;
				case B_DOWN_ARROW: next = index + fColumns; break;
				case B_ENTER: case B_SPACE:
					if (index >= 0)
						_Send(fOpen, index);
					return;
				case B_DELETE: case B_BACKSPACE:
					if (index >= 0)
						_Send(fClose, index);
					return;
				default:
					BView::KeyDown(bytes, numBytes);
					return;
			}
		}
		if (next >= 0 && next < (int32)fCards.size() && next != index) {
			SetSelected(fCards[next].id);
			ScrollToSelected();
		}
	}

private:
#ifdef B_MOBILE_KIT_ACCESSIBILITY
	friend class Detail::ChoiceAccessible<CardGrid>;

	int32 _ChoiceCount() const { return CountCards(); }

	void _DescribeChoice(int32 index, Detail::AccessibleChoice& item)
	{
		item.frame = CardRect(index);
		item.name = fCards[index].title;
		item.role = B_ACCESSIBLE_ROLE_LIST_ITEM;
		item.states = B_ACCESSIBLE_STATE_SELECTABLE;
		if (fSelected == fCards[index].id)
			item.states |= B_ACCESSIBLE_STATE_SELECTED;
		item.actions = fOpen != NULL ? B_ACCESSIBLE_ACTION_PRESS : 0;
		if (fClose != NULL)
			item.close = _CloseRect(item.frame);
	}

	void _ActOnChoice(int32 index, bool close, accessible_action action)
	{
		_Send(close ? fClose : fOpen, index);
	}
#endif

	struct Card {
		int64 id;
		BString title;
		BBitmap* picture;
		BBitmap* icon;
	};

	float _Gap() const { return ceilf(be_plain_font->Size() * 1.2f); }

	// Without a scroll bar (in tablet mode a finger scrolls in pixels) the
	// grid scrolls itself.
	void _ScrollBy(float delta)
	{
		if (ScrollBar(B_VERTICAL) != NULL) {
			ScrollBar(B_VERTICAL)->SetValue(ScrollBar(B_VERTICAL)->Value()
				+ delta);
			return;
		}
		float limit = fmaxf(0.0f, _ContentHeight() - Bounds().Height() - 1);
		float top = fmaxf(0.0f, fminf(limit, Bounds().top + delta));
		if (top != Bounds().top)
			ScrollTo(0, top);
	}
	float _Strip() const { return ceilf(TargetSize() * 0.72f); }

	float _CardHeight(float width) const
	{
		// the pictures show the top of the page, cropped shorter than it
		return _Strip() + floorf(width * fminf(fAspect, 1.5f));
	}

	float _ContentHeight() const
	{
		if (fCards.empty())
			return 0;
		BRect last = CardRect(fCards.size() - 1);
		return last.bottom + _Gap();
	}

	void _Relayout()
	{
		// two columns on a phone, three on a tablet, up to six on a wide
		// screen
		float width = Bounds().Width() + 1;
		float column = TargetSize() * 5.2f;
		fColumns = std::max((int32)2, std::min((int32)6,
			(int32)roundf(width / column)));
		if (width < TargetSize() * 5)
			fColumns = 1;
		BScrollBar* bar = ScrollBar(B_VERTICAL);
		if (bar != NULL) {
			float height = Bounds().Height() + 1;
			float range = fmaxf(0.0f, _ContentHeight() - height);
			bar->SetRange(0, range);
			bar->SetProportion(range > 0 ? height / (range + height) : 1);
			bar->SetSteps(TargetSize(), height - TargetSize());
		} else if (Window() != NULL) {
			float limit = fmaxf(0.0f, _ContentHeight() - Bounds().Height() - 1);
			if (Bounds().top > limit)
				ScrollTo(0, limit);
		}
		Invalidate();
	}

	BRect _CloseRect(BRect card) const
	{
		float strip = _Strip();
		return Detail::LayoutRect(card, BRect(card.right - strip, card.top,
			card.right, card.top + strip - 1));
	}

	void _DrawEmpty(BRect bounds)
	{
		const Skin& skin = CurrentSkin();
		float size = be_plain_font->Size();
		float y = bounds.top + TargetSize() * 2;
		if (fEmptyGlyph != B_GLYPH_NONE) {
			float glyph = ceilf(TargetSize() * 2.2f);
			BRect box(0, 0, glyph, glyph);
			box.OffsetTo(floorf((bounds.left + bounds.right - glyph) / 2), y);
			DrawGlyph(this, fEmptyGlyph, box.OffsetByCopy(0, 1),
				skin.selectedEmboss);
			DrawGlyph(this, fEmptyGlyph, box, skin.selectedText);
			y = box.bottom + size;
		}
		BString text(fEmpty);
		int32 line = 0;
		while (true) {
			int32 end = text.FindFirst('\n');
			BString part;
			text.CopyInto(part, 0, end < 0 ? text.Length() : end);
			BFont font(line == 0 ? be_bold_font : be_plain_font);
			font.SetSize(ceilf(size * (line == 0 ? 1.4f : 1.05f)));
			SetFont(&font);
			font_height height;
			font.GetHeight(&height);
			float lineHeight = ceilf(height.ascent + height.descent
				+ height.leading) + (line == 0 ? size * 0.6f : 2);
			// wrap long lines at spaces
			BString rest(part);
			float width = bounds.Width() - size * 4;
			while (!rest.IsEmpty()) {
				int32 cut = rest.Length();
				while (cut > 0 && font.StringWidth(rest.String(), cut) > width) {
					int32 space = rest.FindLast(' ', cut - 1);
					if (space <= 0) break;
					cut = space;
				}
				BString piece;
				rest.CopyInto(piece, 0, cut);
				DrawCentered(this, piece.String(), BRect(bounds.left, y,
					bounds.right, y + lineHeight), line == 0
						? skin.selectedText : MixColors(skin.selectedText,
							skin.barBottom, 0.25f), skin.selectedEmboss);
				y += lineHeight;
				rest.Remove(0, cut);
				while (rest.ByteAt(0) == ' ')
					rest.Remove(0, 1);
			}
			line++;
			if (end < 0)
				break;
			text.Remove(0, end + 1);
		}
	}

	void _DrawCard(int32 index, BRect card)
	{
		const Skin& skin = CurrentSkin();
		const Card& item = fCards[index];
		float radius = ceilf(be_plain_font->Size());
		bool fading = index == fSwiping;
		float fade = fading ? fmaxf(0.25f, 1 - fabsf(fSwipe)
			/ fmaxf(1.0f, card.Width())) : 1;
		PushState();
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
		// a soft shadow under the card
		for (int i = 3; i >= 1; i--) {
			SetHighColor(0, 0, 0, (uint8)(28 * fade));
			FillRoundRect(card.OffsetByCopy(0, i).InsetByCopy(-i, -i * 0.5f),
				radius + i, radius + i);
		}
		bool selected = item.id == fSelected;
		if (selected) {
			rgb_color ring = skin.displayActive;
			ring.alpha = (uint8)(255 * fade);
			SetHighColor(ring);
			float width = ceilf(be_plain_font->Size() / 4);
			FillRoundRect(card.InsetByCopy(-width - 1, -width - 1),
				radius + width, radius + width);
		}
		rgb_color paper = skin.pageTop;
		paper.alpha = (uint8)(255 * fade);
		SetHighColor(paper);
		FillRoundRect(card, radius, radius);
		// the strip with the icon, the title and ✕
		float strip = _Strip();
		BRect header(card.left, card.top, card.right, card.top + strip - 1);
		BRegion headerClip(header);
		PushState();
		ConstrainClippingRegion(&headerClip);
		rgb_color top = skin.controlTop, bottom = skin.controlBottom;
		if (index == fDown && !fDownOnClose) {
			top = skin.pressedTop;
			bottom = skin.pressedBottom;
		}
		top.alpha = bottom.alpha = (uint8)(255 * fade);
		FillGradient(this, card, top, bottom, radius);
		PopState();
		SetHighColor(skin.controlBorder);
		StrokeLine(BPoint(header.left, header.bottom),
			BPoint(header.right, header.bottom));
		float iconSize = floorf(strip * 0.5f);
		BRect icon(0, 0, iconSize - 1, iconSize - 1);
		icon.OffsetTo(header.left + floorf(strip * 0.25f),
			floorf((header.top + header.bottom - iconSize) / 2));
		icon = Detail::LayoutRect(card, icon);
		if (item.icon != NULL) {
			SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			DrawBitmap(item.icon, item.icon->Bounds(), icon,
				B_FILTER_BITMAP_BILINEAR);
			SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
		} else {
			DrawGlyph(this, B_GLYPH_GLOBE, icon, skin.controlText);
		}
		BRect close = _CloseRect(card);
		float cross = floorf(strip * 0.55f);
		BRect crossRect(0, 0, cross, cross);
		crossRect.OffsetTo(floorf((close.left + close.right - cross) / 2),
			floorf((close.top + close.bottom - cross) / 2));
		DrawGlyph(this, B_GLYPH_STOP, crossRect,
			index == fDown && fDownOnClose ? skin.displayActive
				: skin.controlText);
		BFont font(be_bold_font);
		font.SetSize(be_plain_font->Size());
		SetFont(&font);
		BRect title(Detail::LayoutRect(card, icon).right + floorf(strip * 0.2f),
			header.top, Detail::LayoutRect(card, close).left, header.bottom);
		BString shown(item.title);
		font.TruncateString(&shown, B_TRUNCATE_END, title.Width());
		font_height height;
		font.GetHeight(&height);
		SetHighColor(skin.controlText);
		DrawString(shown.String(), BPoint(Detail::LayoutX(card, title.left,
			font.StringWidth(shown.String())), floorf((title.top + title.bottom + height.ascent
				- height.descent) / 2)));
		// the picture of the page, its top filling the card's width
		BRect picture(card.left, header.bottom + 1, card.right, card.bottom);
		if (item.picture != NULL) {
			BRect source = item.picture->Bounds();
			float scale = (picture.Width() + 1) / (source.Width() + 1);
			float visible = (picture.Height() + 1) / scale;
			if (visible < source.Height() + 1)
				source.bottom = source.top + floorf(visible) - 1;
			else
				picture.bottom = picture.top + floorf((source.Height() + 1)
					* scale) - 1;
			BRegion clip(picture);
			// round the bottom corners off
			PushState();
			ConstrainClippingRegion(&clip);
			SetDrawingMode(B_OP_COPY);
			DrawBitmap(item.picture, source, picture, B_FILTER_BITMAP_BILINEAR);
			PopState();
		} else {
			float glyph = floorf(fminf(picture.Width(), picture.Height()) / 3);
			BRect box(0, 0, glyph, glyph);
			box.OffsetTo(floorf((picture.left + picture.right - glyph) / 2),
				floorf((picture.top + picture.bottom - glyph) / 2));
			DrawGlyph(this, B_GLYPH_GLOBE, box, skin.pageSecondary);
		}
		SetHighColor(MixColors(skin.controlBorder, paper, 0.3f));
		StrokeRoundRect(card, radius, radius);
		PopState();
	}

	void _Send(const BMessage* source, int32 index)
	{
		if (source == NULL || index < 0 || index >= (int32)fCards.size())
			return;
		BMessage message(*source);
		message.AddInt64("id", fCards[index].id);
		message.AddInt32("index", index);
		BMessenger target = fTarget.IsValid() ? fTarget : BMessenger(Window());
		target.SendMessage(&message);
	}

	BMessage* fOpen;
	BMessage* fClose;
	BMessenger fTarget;
	Glyph fEmptyGlyph = B_GLYPH_NONE;
	std::vector<Card> fCards;
	int64 fSelected;
	float fAspect;
	int32 fColumns;
	int32 fDown;
	bool fDownOnClose;
	int32 fSwiping;
	float fSwipe;
	BString fEmpty;
};


// #pragma mark - TabBar (version 3)

// A row of tabs with the current page in a rounded button. A tab has an
// icon (copied) and a title; the tab on show has ✕. Tabs share the width down
// to a touch-sized minimum, then the row scrolls sideways. The messages go
// with "id" (int64): select when a tab is tapped, close for its ✕.
class TabBar : public BView {
public:
	virtual void AttachedToWindow()
	{
		BView::AttachedToWindow();
#ifdef B_MOBILE_KIT_ACCESSIBILITY
		Detail::AttachChoices(this, B_ACCESSIBLE_ROLE_TAB_LIST);
#endif
	}

	virtual void DetachedFromWindow()
	{
		Detail::DetachAccessible(this);
		BView::DetachedFromWindow();
	}

	TabBar(const char* name, BMessage* select, BMessage* close)
		:
		BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE | B_FRAME_EVENTS),
		fSelect(select),
		fClose(close),
		fSelected(0),
		fScroll(0),
		fDown(-1),
		fDownOnClose(false)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	virtual ~TabBar()
	{
		Detail::DetachAccessible(this);
		RemoveTabs();
		delete fSelect;
		delete fClose;
	}

	void SetTarget(const BMessenger& target) { fTarget = target; }

	void RemoveTabs()
	{
		for (size_t i = 0; i < fTabs.size(); i++)
			delete fTabs[i].icon;
		fTabs.clear();
		fDown = -1;
	}

	void AddTab(int64 id, const char* title, const BBitmap* icon)
	{
		Tab tab;
		tab.id = id;
		tab.title = title;
		tab.icon = icon != NULL ? new BBitmap(icon) : NULL;
		fTabs.push_back(tab);
	}

	// Call after adding the tabs: shows the selected one.
	void SetSelected(int64 id)
	{
		fSelected = id;
		_Reveal();
		Invalidate();
	}

	virtual BSize MinSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(TargetSize() * 2, _Height()));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, _Height()));
	}

	virtual BSize PreferredSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitPreferredSize(), MinSize());
	}

	virtual void FrameResized(float, float)
	{
		_Reveal();
		Invalidate();
	}

	virtual void Draw(BRect update)
	{
		const Skin& skin = CurrentSkin();
		BRect bounds = Bounds();
		SetHighColor(skin.barBottom);
		FillRect(bounds);
		int32 selected = -1;
		for (size_t i = 0; i < fTabs.size(); i++) {
			if (fTabs[i].id == fSelected) {
				selected = i;
				continue;
			}
			BRect tab = TabRect(i);
			if (tab.Intersects(update))
				_DrawTab(i, tab, false);
		}
		// the edge the content starts at, under every tab but the lit one
		SetHighColor(skin.barEdge);
		StrokeLine(bounds.LeftBottom(), bounds.RightBottom());
		if (selected >= 0)
			_DrawTab(selected, TabRect(selected), true);
	}

	int32 IndexAt(BPoint where) const
	{
		for (size_t i = 0; i < fTabs.size(); i++) {
			if (TabRect(i).Contains(where))
				return i;
		}
		return -1;
	}

	BRect TabRect(int32 index) const
	{
		float width = _TabWidth();
		BRect bounds = Bounds();
		float left = bounds.left + index * width - fScroll;
		return Detail::LayoutRect(bounds, BRect(left, bounds.top + 3,
			left + width - 1, bounds.bottom));
	}

	virtual void MouseDown(BPoint where)
	{
		fDown = IndexAt(where);
		fDownOnClose = fDown >= 0 && fTabs[fDown].id == fSelected
			&& _CloseRect(TabRect(fDown)).InsetByCopy(-6, -6).Contains(where);
		if (fDown >= 0)
			SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
	}

	virtual void MouseUp(BPoint where)
	{
		int32 index = fDown;
		fDown = -1;
		if (index < 0 || IndexAt(where) != index)
			return;
		bool onClose = fDownOnClose && _CloseRect(TabRect(index))
			.InsetByCopy(-6, -6).Contains(where);
		_Send(onClose ? fClose : fSelect, index);
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what == B_MOUSE_WHEEL_CHANGED) {
			float pixels;
			float delta = 0;
			if (message->FindFloat("be:wheel_pixel_delta_x", &pixels) == B_OK)
				delta = Detail::IsRightToLeft() ? -pixels : pixels;
			if (delta == 0 && message->FindFloat("be:wheel_pixel_delta_y",
					&pixels) == B_OK)
				delta = pixels;
			if (delta == 0) {
				float x = message->GetFloat("be:wheel_delta_x", 0);
				delta = ((Detail::IsRightToLeft() ? -x : x)
					+ message->GetFloat("be:wheel_delta_y", 0)) * _TabWidth()
					/ 2;
			}
			_ScrollTo(fScroll + delta);
			return;
		}
		BView::MessageReceived(message);
	}

private:
#ifdef B_MOBILE_KIT_ACCESSIBILITY
	friend class Detail::ChoiceAccessible<TabBar>;

	int32 _ChoiceCount() const { return (int32)fTabs.size(); }

	void _DescribeChoice(int32 index, Detail::AccessibleChoice& item)
	{
		item.frame = TabRect(index);
		item.name = fTabs[index].title;
		item.role = B_ACCESSIBLE_ROLE_TAB;
		item.states = B_ACCESSIBLE_STATE_SELECTABLE;
		if (fSelected == fTabs[index].id) {
			item.states |= B_ACCESSIBLE_STATE_SELECTED;
			if (fClose != NULL)
				item.close = _CloseRect(item.frame);
		}
		item.actions = fSelect != NULL ? B_ACCESSIBLE_ACTION_PRESS : 0;
	}

	void _ActOnChoice(int32 index, bool close, accessible_action action)
	{
		_Send(close ? fClose : fSelect, index);
	}
#endif

	struct Tab {
		int64 id;
		BString title;
		BBitmap* icon;
	};

	static float _Height()
	{
		return ceilf(TargetSize() * 0.82f);
	}

	float _TabWidth() const
	{
		float width = Bounds().Width() + 1;
		if (fTabs.empty())
			return width;
		float each = floorf(width / fTabs.size());
		return fmaxf(TargetSize() * 3.4f, fminf(each, TargetSize() * 6.5f));
	}

	BRect _CloseRect(BRect tab) const
	{
		float size = tab.Height();
		return Detail::LayoutRect(tab, BRect(tab.left + 2, tab.top,
			tab.left + 2 + size, tab.bottom));
	}

	void _ScrollTo(float scroll)
	{
		float limit = fmaxf(0.0f, fTabs.size() * _TabWidth()
			- Bounds().Width() - 1);
		scroll = fmaxf(0.0f, fminf(limit, scroll));
		if (scroll != fScroll) {
			fScroll = scroll;
			Invalidate();
		}
	}

	void _Reveal()
	{
		for (size_t i = 0; i < fTabs.size(); i++) {
			if (fTabs[i].id != fSelected)
				continue;
			float width = _TabWidth();
			float left = i * width;
			if (left < fScroll)
				_ScrollTo(left);
			else if (left + width > fScroll + Bounds().Width() + 1)
				_ScrollTo(left + width - Bounds().Width() - 1);
			else
				_ScrollTo(fScroll);
			return;
		}
		_ScrollTo(fScroll);
	}

	void _DrawTab(int32 index, BRect tab, bool lit)
	{
		const Skin& skin = CurrentSkin();
		const Tab& item = fTabs[index];
		float slope = floorf(tab.Height() * 0.3f);
		BRect face = tab.InsetByCopy(2, 2);
		float radius = face.Height() / 2;
		if (lit)
			DrawPlate(this, face, radius, skin.controlTop, skin.controlBottom);
		float size = be_plain_font->Size();
		BRect content(tab.left + slope, tab.top, tab.right - slope, tab.bottom);
		if (lit) {
			BRect close = _CloseRect(tab).OffsetByCopy(
				Detail::IsRightToLeft() ? -slope * 0.6f : slope * 0.6f, 0);
			float cross = floorf(close.Height() * 0.55f);
			BRect box(0, 0, cross, cross);
			box.OffsetTo(floorf((close.left + close.right - cross) / 2),
				floorf((close.top + close.bottom - cross) / 2));
			DrawGlyph(this, B_GLYPH_STOP, box, skin.controlText);
		}
		BFont font(lit ? be_bold_font : be_plain_font);
		font.SetSize(size);
		SetFont(&font);
		float icon = floorf(tab.Height() * 0.46f);
		BString title(item.title);
		float textWidth = fminf(font.StringWidth(title.String()),
			content.Width() - icon * 2.6f);
		font.TruncateString(&title, B_TRUNCATE_END, textWidth);
		textWidth = font.StringWidth(title.String());
		float total = icon + size * 0.4f + textWidth;
		float left = floorf((content.left + content.right - total) / 2);
		if (lit)
			left = fmaxf(left, content.left + icon * 1.4f);
		BRect iconRect(left, floorf((tab.top + tab.bottom - icon) / 2),
			left + icon - 1, floorf((tab.top + tab.bottom - icon) / 2) + icon - 1);
		float textLeft = Detail::LayoutX(tab, iconRect.right + 1 + size * 0.4f,
			textWidth);
		iconRect = Detail::LayoutRect(tab, iconRect);
		if (item.icon != NULL) {
			PushState();
			SetDrawingMode(B_OP_ALPHA);
			SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			DrawBitmap(item.icon, item.icon->Bounds(), iconRect,
				B_FILTER_BITMAP_BILINEAR);
			PopState();
		} else
			DrawGlyph(this, B_GLYPH_GLOBE, iconRect, skin.controlText);
		font_height height;
		font.GetHeight(&height);
		rgb_color text = lit ? skin.controlText
			: MixColors(skin.controlText, skin.barBottom, 0.16f);
		DrawEngraved(this, title.String(), BPoint(textLeft,
			floorf((tab.top + tab.bottom + height.ascent
				- height.descent) / 2)), text, skin.controlEmboss);
	}

	void _Send(const BMessage* source, int32 index)
	{
		if (source == NULL || index < 0 || index >= (int32)fTabs.size())
			return;
		BMessage message(*source);
		message.AddInt64("id", fTabs[index].id);
		BMessenger target = fTarget.IsValid() ? fTarget : BMessenger(Window());
		target.SendMessage(&message);
	}

	BMessage* fSelect;
	BMessage* fClose;
	BMessenger fTarget;
	std::vector<Tab> fTabs;
	int64 fSelected;
	float fScroll;
	int32 fDown;
	bool fDownOnClose;
};


// #pragma mark - ActionSheet

inline bool IsCompactWidth(float width);

enum ActionStyle {
	B_ACTION_DEFAULT,
	B_ACTION_DESTRUCTIVE,	// red, for an action that removes something
	B_ACTION_CANCEL			// dark: puts the sheet or alert away (version 5)
};


namespace Detail {

inline rgb_color
DrawDialogButton(BView* view, BRect rect, ActionStyle style, bool preferred,
	bool pressed, bool focused)
{
	const Skin& skin = CurrentSkin();
	rgb_color top = skin.controlTop;
	rgb_color bottom = skin.controlBottom;
	rgb_color ink = skin.controlText;
	if (style == B_ACTION_DESTRUCTIVE) {
		top = MakeColor(192, 65, 53);
		bottom = MakeColor(164, 47, 40);
		ink = make_color(255, 255, 255);
	} else if (style == B_ACTION_CANCEL) {
		top = MakeColor(80, 95, 100);
		bottom = MakeColor(60, 73, 78);
		ink = make_color(255, 255, 255);
	} else if (preferred) {
		top = skin.fillTop;
		bottom = skin.fillBottom;
		ink = skin.selectedText;
	}
	if (pressed) {
		top = MixColors(bottom, skin.stage, 0.22f);
		bottom = MixColors(bottom, skin.stage, 0.08f);
	}
	float radius = ceilf(be_plain_font->Size() * 0.9f);
	if (focused)
		DrawFocus(view, rect, radius, 2);
	DrawPlate(view, rect, radius, top, bottom);
	return ink;
}

} // namespace Detail


// A sheet with an optional row of activities, a column of actions and
// Cancel. Each choice carries its original BMessage (including IDs or refs),
// sent to the owner. Escape or Cancel dismisses it (the sheet is modal: the
// owner takes no taps while it is up); a panel from OpenFrom(), which has
// no Cancel, goes with a tap outside it.
// A long sheet scrolls. It stays on the bottom edge of its owner when the
// owner's frame changes (the shell's keyboard going, the screen turning).
class ActionSheet : public BWindow {
public:
	ActionSheet(BWindow* owner, const char* title)
		:
		BWindow(owner->Frame(), title, B_NO_BORDER_WINDOW_LOOK,
			owner->Feel() == B_MODAL_APP_WINDOW_FEEL ? B_MODAL_APP_WINDOW_FEEL
				: B_MODAL_SUBSET_WINDOW_FEEL, B_NOT_ZOOMABLE | B_NOT_RESIZABLE
				| B_NOT_MOVABLE | B_ASYNCHRONOUS_CONTROLS | B_CLOSE_ON_ESCAPE),
		fOwner(owner),
		fArea(owner->Frame())
	{
		if (Feel() == B_MODAL_SUBSET_WINDOW_FEEL)
			AddToSubset(owner);
		fSheet = new Sheet(this, title);
		AddChild(fSheet);
	}

	void SetCancelLabel(const char* label) { fSheet->SetCancelLabel(label); }

	// A button in the column.
	void AddAction(const char* label, const BMessage& action,
		ActionStyle style = B_ACTION_DEFAULT)
	{
		fSheet->Add(label, action, B_GLYPH_NONE, style, false);
	}

	// Where the choices go (version 5); the owner by default.
	void SetTarget(const BMessenger& target) { fTarget = target; }

	// A button with a check mark when checked (version 5): the current
	// sort order, the chosen account.
	void AddCheckedAction(const char* label, const BMessage& action,
		bool checked)
	{
		fSheet->Add(label, action, B_GLYPH_NONE, B_ACTION_DEFAULT, false,
			checked ? 1 : 0);
	}

	// A button with a glyph in the row of activities above the column.
	void AddActivity(const char* label, Glyph glyph, const BMessage& action)
	{
		fSheet->Add(label, action, glyph, B_ACTION_DEFAULT, true);
	}

	virtual ~ActionSheet()
	{
		delete fFollow;
	}

	// Opens from a view (version 5): on a wide screen (a tablet) the sheet
	// is a small panel beside the view, without Cancel. On
	// a phone the same as Open().
	void OpenFrom(BView* anchor)
	{
		BRect rect;
		if (anchor != NULL && anchor->LockLooper()) {
			rect = anchor->ConvertToScreen(anchor->Bounds());
			anchor->UnlockLooper();
		}
		OpenFrom(rect);
	}

	void OpenFrom(BRect anchor)
	{
		bool compact = IsCompactWidth(fArea.Width() + 1);
		if (!anchor.IsValid() || compact) {
			Open();
			return;
		}
		fPanel = true;
		fSheet->SetPanel(true);
		// a modal window keeps every tap from its owner, and app_server
		// does not tell it of them: floating, a tap on the owner activates
		// the owner and the panel goes (WindowActivated())
		if (Feel() == B_MODAL_SUBSET_WINDOW_FEEL)
			SetFeel(B_FLOATING_SUBSET_WINDOW_FEEL);
		else if (Feel() == B_MODAL_APP_WINDOW_FEEL)
			SetFeel(B_FLOATING_APP_WINDOW_FEEL);
		float width = fminf(fArea.Width() + 1, ceilf(TargetSize() * 8));
		float content = fSheet->ContentHeight(width);
		float height = fminf(fArea.Height() * 0.85f, content);
		// under the anchor if there is room, else over it
		float left = fminf(fmaxf(fArea.left, (anchor.left + anchor.right
			- width) / 2), fArea.right - width + 1);
		float top = anchor.bottom + 4;
		if (top + height > fArea.bottom && anchor.top - height - 4
				>= fArea.top)
			top = anchor.top - height - 4;
		top = fmaxf(fArea.top, fminf(top, fArea.bottom - height + 1));
		if (!anchor.Intersects(fArea)) {
			// the anchor was scrolled out of the window: in the middle
			left = roundf((fArea.left + fArea.right - width) / 2);
			top = roundf((fArea.top + fArea.bottom - height) / 2);
		}
		ResizeTo(width - 1, height - 1);
		fSheet->ResizeTo(width - 1, height - 1);
		MoveTo(left, top);
		fSheet->MakeFocus(true);
		Show();
	}

	void Open()
	{
		_Place();
		fSheet->MakeFocus(true);
		Show();
		// The owner's frame changes under the sheet when the shell's
		// keyboard comes or goes, or the screen turns: the sheet asks for it
		// now and then and stays on its bottom edge.
		BMessage follow('mVaf');
		fFollow = new BMessageRunner(BMessenger(this), &follow, 100000);
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what == 'mVaf') {
			BMessage get(B_GET_PROPERTY);
			get.AddSpecifier("Frame");
			fOwner.SendMessage(&get, this, 0);
			return;
		}
		BRect area;
		if (message->what == B_REPLY
			&& message->FindRect("result", &area) == B_OK) {
			if (area.IsValid() && area != fArea) {
				fArea = area;
				_Place();
			}
			return;
		}
		if (message->what != 'mVok') {
			BWindow::MessageReceived(message);
			return;
		}
		const BMessage* action = fSheet->ActionAt(message->GetInt32("index", -1));
		if (action != NULL) {
			BMessenger target = fTarget.IsValid() ? fTarget : fOwner;
			target.SendMessage(const_cast<BMessage*>(action));
			PostMessage(B_QUIT_REQUESTED);
		}
	}

	virtual void WindowActivated(bool active)
	{
		// A tap outside the sheet (on its window) puts it away.
		if (!active && IsHidden() == false && fShown)
			PostMessage(B_QUIT_REQUESTED);
		if (active)
			fShown = true;
		BWindow::WindowActivated(active);
	}

private:
	struct Choice {
		BString label;
		BMessage action;
		Glyph glyph;
		ActionStyle style;
		bool activity;
		int32 checked;		// -1 none, 0 unchecked, 1 checked
	};

	class Sheet : public BView {
	public:
		virtual ~Sheet() { Detail::DetachAccessible(this); }

		virtual void AttachedToWindow()
		{
			BView::AttachedToWindow();
#ifdef B_MOBILE_KIT_ACCESSIBILITY
			Detail::AttachChoices(this, B_ACCESSIBLE_ROLE_GROUP);
#endif
		}

		virtual void DetachedFromWindow()
		{
			Detail::DetachAccessible(this);
			BView::DetachedFromWindow();
		}

		Sheet(ActionSheet* owner, const char* title)
			:
			BView(BRect(0, 0, 10, 10), "action-sheet", B_FOLLOW_ALL,
				B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE | B_NAVIGABLE),
			fTitle(title),
			fPressed(-1),
			fFocus(-1),
			fScroll(0)
		{
			SetViewColor(B_TRANSPARENT_COLOR);
			(void)owner;
		}

		void Add(const char* label, const BMessage& action, Glyph glyph,
			ActionStyle style, bool activity, int32 checked = -1)
		{
			Choice choice;
			choice.label = label;
			choice.action = action;
			choice.glyph = glyph;
			choice.style = style;
			choice.activity = activity;
			choice.checked = checked;
			fChoices.push_back(choice);
		}

		// A panel beside a view: rounded, no Cancel.
		void SetPanel(bool panel) { fPanel = panel; }

		void SetCancelLabel(const char* label)
		{
			fCancelLabel = label;
			Invalidate();
		}

		const BMessage* ActionAt(int32 index) const
		{
			if (index < 0 || index >= (int32)fChoices.size())
				return NULL;
			return &fChoices[index].action;
		}

		float ContentHeight(float width)
		{
			_Layout(width);
			return fContent;
		}

		virtual void FrameResized(float width, float height)
		{
			_Layout(width + 1);
			fScroll = fmaxf(0.0f, fminf(fScroll, fContent - height - 1));
		}

		virtual void Draw(BRect update)
		{
			BRect bounds = Bounds();
			float size = be_plain_font->Size();
			const Skin& skin = CurrentSkin();
			SetHighColor(skin.pageBottom);
			FillRect(bounds);
			SetHighColor(skin.barEdge);
			StrokeLine(bounds.LeftTop(), bounds.RightTop());
			PushState();
			SetOrigin(0, -fScroll);
			if (!fTitle.IsEmpty()) {
				BFont font(be_plain_font);
				SetFont(&font);
				DrawCentered(this, fTitle.String(), fTitleRect,
					skin.pageText, skin.controlEmboss);
			}
			for (size_t i = 0; i <= fChoices.size(); i++)
				_DrawChoice(i);
			PopState();
			(void)update;
			(void)size;
		}

		virtual void MouseDown(BPoint where)
		{
			MakeFocus(true);
			fPressed = _ChoiceAt(where);
			if (fPressed < 0 && where.y + fScroll < fTop)
				Window()->PostMessage(B_QUIT_REQUESTED);
			SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
			Invalidate();
		}

		virtual void MouseMoved(BPoint where, uint32, const BMessage*)
		{
			if (fPressed >= 0 && _ChoiceAt(where) != fPressed) {
				fPressed = -1;
				Invalidate();
			}
		}

		virtual void MouseUp(BPoint where)
		{
			int32 pressed = fPressed;
			fPressed = -1;
			Invalidate();
			if (pressed >= 0 && _ChoiceAt(where) == pressed)
				_Choose(pressed);
		}

		virtual void MessageReceived(BMessage* message)
		{
			if (message->what == B_MOUSE_WHEEL_CHANGED) {
				float pixels;
				float delta = message->FindFloat("be:wheel_pixel_delta_y",
					&pixels) == B_OK ? pixels
					: message->GetFloat("be:wheel_delta_y", 0) * TargetSize();
				_ScrollTo(fScroll + delta);
				return;
			}
			BView::MessageReceived(message);
		}

		virtual void KeyDown(const char* bytes, int32 numBytes)
		{
			int32 count = (int32)fChoices.size() + (fPanel ? 0 : 1);
			if (numBytes == 1 && count > 0) {
				char key = bytes[0];
				if (Detail::IsRightToLeft() && key == B_LEFT_ARROW)
					key = B_RIGHT_ARROW;
				else if (Detail::IsRightToLeft() && key == B_RIGHT_ARROW)
					key = B_LEFT_ARROW;
				switch (key) {
					case B_DOWN_ARROW: case B_RIGHT_ARROW: case B_TAB:
						fFocus = (fFocus + 1) % count;
						_Reveal(fFocus);
						Invalidate();
						return;
					case B_UP_ARROW: case B_LEFT_ARROW:
						fFocus = (fFocus + count - 1) % count;
						_Reveal(fFocus);
						Invalidate();
						return;
					case B_ENTER: case B_SPACE:
						if (fFocus >= 0)
							_Choose(fFocus);
						return;
				}
			}
			BView::KeyDown(bytes, numBytes);
		}

	private:
#ifdef B_MOBILE_KIT_ACCESSIBILITY
		friend class Detail::ChoiceAccessible<Sheet>;

		int32 _ChoiceCount() const { return (int32)fChoices.size() + (fPanel ? 0 : 1); }

		void _DescribeChoice(int32 index, Detail::AccessibleChoice& item)
		{
			_Layout(Bounds().Width() + 1);
			item.frame = fRects[index].OffsetByCopy(0, -fScroll);
			if (index == (int32)fChoices.size()) {
				item.name = fCancelLabel.IsEmpty() ? Detail::KitString("Cancel")
					: fCancelLabel.String();
				return;
			}
			const Choice& choice = fChoices[index];
			item.name = choice.label.IsEmpty() ? Detail::GlyphName(choice.glyph)
				: choice.label.String();
			if (choice.checked >= 0) {
				item.role = B_ACCESSIBLE_ROLE_CHECK_BOX;
				item.states |= B_ACCESSIBLE_STATE_CHECKABLE;
				if (choice.checked != 0)
					item.states |= B_ACCESSIBLE_STATE_CHECKED;
			}
		}

		void _ActOnChoice(int32 index, bool close, accessible_action action)
		{
			_Choose(index);
		}
#endif

		void _Layout(float width)
		{
			float size = be_plain_font->Size();
			float margin = ceilf(size * 1.4f);
			float y = ceilf(size * 0.8f);
			fTitleRect = BRect();
			if (!fTitle.IsEmpty()) {
				fTitleRect = BRect(margin, y, width - margin, y + ceilf(size * 2));
				y = fTitleRect.bottom + ceilf(size * 0.5f);
			}
			fTop = 0;
			fRects.assign(fChoices.size() + 1, BRect());
			// activities: square buttons in rows
			float tile = ceilf(TargetSize() * 1.35f);
			float caption = ceilf(size * 2.6f);
			int32 perRow = std::max((int32)1, (int32)((width - margin * 2)
				/ (tile + size * 1.6f)));
			perRow = std::min(perRow, (int32)6);
			float gap = perRow > 1 ? floorf((width - margin * 2 - tile * perRow)
				/ (perRow - 1)) : 0;
			int32 column = 0;
			bool any = false;
			for (size_t i = 0; i < fChoices.size(); i++) {
				if (!fChoices[i].activity)
					continue;
				any = true;
				float left = margin + column * (tile + gap);
				fRects[i] = Detail::LayoutRect(BRect(0, 0, width - 1, 0),
					BRect(left, y, left + tile - 1, y + tile - 1));
				if (++column == perRow) {
					column = 0;
					y += tile + caption;
				}
			}
			if (column > 0)
				y += tile + caption;
			if (any)
				y += ceilf(size * 0.4f);
			float button = ceilf(ControlHeight() * 1.2f);
			float spacing = ceilf(size * 0.7f);
			for (size_t i = 0; i < fChoices.size(); i++) {
				if (fChoices[i].activity)
					continue;
				fRects[i] = BRect(margin, y, width - margin - 1, y + button - 1);
				y += button + spacing;
			}
			if (fPanel) {
				// no Cancel: a tap outside puts the panel away
				fContent = y;
				return;
			}
			y += spacing;
			// Cancel, set apart
			fRects[fChoices.size()] = BRect(margin, y, width - margin - 1,
				y + button - 1);
			y += button + ceilf(size * 1.6f);
			fContent = y;
		}

		int32 _ChoiceAt(BPoint where) const
		{
			where.y += fScroll;
			for (size_t i = 0; i < fRects.size(); i++) {
				if (fRects[i].Contains(where))
					return i;
			}
			return -1;
		}

		void _Choose(int32 index)
		{
			if (index == (int32)fChoices.size()) {
				Window()->PostMessage(B_QUIT_REQUESTED);
				return;
			}
			BMessage choose('mVok');
			choose.AddInt32("index", index);
			Window()->PostMessage(&choose);
		}

		void _ScrollTo(float scroll)
		{
			float limit = fmaxf(0.0f, fContent - Bounds().Height() - 1);
			scroll = fmaxf(0.0f, fminf(scroll, limit));
			if (scroll != fScroll) {
				fScroll = scroll;
				Invalidate();
			}
		}

		void _Reveal(int32 index)
		{
			if (index < 0 || index >= (int32)fRects.size())
				return;
			BRect rect = fRects[index];
			float height = Bounds().Height();
			if (rect.top < fScroll)
				_ScrollTo(rect.top - 8);
			else if (rect.bottom > fScroll + height)
				_ScrollTo(rect.bottom - height + 8);
		}

		void _DrawChoice(size_t index)
		{
			bool cancel = index == fChoices.size();
			BRect rect = fRects[index];
			if (!rect.IsValid())
				return;
			bool pressed = (int32)index == fPressed;
			bool focused = (int32)index == fFocus && IsFocus();
			float size = be_plain_font->Size();
			const Choice* choice = cancel ? NULL : &fChoices[index];
			const Skin& skin = CurrentSkin();
			rgb_color text = Detail::DrawDialogButton(this, rect,
				cancel ? B_ACTION_CANCEL : choice->style, false, pressed, focused);
			BFont font(be_bold_font);
			font.SetSize(ceilf(size * 1.15f));
			if (choice != NULL && choice->activity) {
				float glyph = floorf(rect.Height() * 0.5f);
				BRect box(0, 0, glyph, glyph);
				box.OffsetTo(floorf((rect.left + rect.right - glyph) / 2),
					floorf((rect.top + rect.bottom - glyph) / 2));
				DrawGlyph(this, choice->glyph, box, text);
				BFont small(be_plain_font);
				small.SetSize(ceilf(size * 0.92f));
				SetFont(&small);
				BRect label(rect.left - size, rect.bottom + 2, rect.right + size,
					rect.bottom + ceilf(size * 2.2f));
				DrawCentered(this, choice->label.String(), label,
					skin.pageText, skin.controlEmboss);
				return;
			}
			SetFont(&font);
			if (choice != NULL && choice->checked == 1) {
				float glyph = floorf(rect.Height() * 0.42f);
				BRect box(rect.left + size, floorf((rect.top + rect.bottom
					- glyph) / 2), rect.left + size + glyph,
					floorf((rect.top + rect.bottom + glyph) / 2));
				DrawGlyph(this, B_GLYPH_CHECK, Detail::LayoutRect(rect, box),
					text);
			}
			float inset = choice != NULL && choice->checked >= 0
				? size * 2.6f : size;
			const char* label = cancel ? fCancelLabel.String() : choice->label.String();
			if (cancel && fCancelLabel.IsEmpty())
				label = Detail::KitString("Cancel");
			DrawCentered(this, label, rect.InsetByCopy(inset, 0), text,
				skin.controlEmboss);
		}

		BString fTitle;
		BString fCancelLabel;
		std::vector<Choice> fChoices;
		std::vector<BRect> fRects;
		BRect fTitleRect;
		float fTop;
		float fContent = 0;
		int32 fPressed;
		int32 fFocus;
		float fScroll;
		bool fPanel = false;
	};

	void _Place()
	{
		float width = fArea.Width() + 1;
		fSheet->ResizeTo(width - 1, 10);
		float content = fSheet->ContentHeight(width);
		float height = fminf(fArea.Height() * 0.85f, content);
		ResizeTo(width - 1, height - 1);
		fSheet->ResizeTo(width - 1, height - 1);
		MoveTo(fArea.left, fArea.bottom - height + 1);
	}

	BMessenger fOwner;
	BRect fArea;
	Sheet* fSheet;
	bool fShown = false;
	bool fPanel = false;
	BMessenger fTarget;
	BMessageRunner* fFollow = NULL;
};


// #pragma mark - Toast (version 3)

// A dark rounded square in the middle of a window with a glyph and a line of
// text that goes by itself after a moment, to confirm that something was
// done ("Bookmark saved"). It takes no input and no focus.
class Toast : public BWindow {
public:
	Toast(BWindow* owner, const char* text, Glyph glyph = B_GLYPH_CHECK,
		bigtime_t duration = 1400000)
		:
		BWindow(BRect(0, 0, 10, 10), "toast", B_NO_BORDER_WINDOW_LOOK,
			B_FLOATING_SUBSET_WINDOW_FEEL, B_AVOID_FOCUS | B_NOT_MOVABLE
				| B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE
				| B_NOT_CLOSABLE),
		fDuration(duration),
		fAnnouncement(text)
	{
		AddToSubset(owner);
		float size = be_plain_font->Size();
		BFont font(be_bold_font);
		font.SetSize(ceilf(size * 1.1f));
		float width = fmaxf(size * 10, fminf(owner->Frame().Width() * 0.8f,
			font.StringWidth(text) + size * 3));
		float height = ceilf(size * (glyph != B_GLYPH_NONE ? 9 : 4));
		ResizeTo(width, height);
		BRect area = owner->Frame();
		MoveTo(floorf(area.left + (area.Width() - width) / 2),
			floorf(area.top + (area.Height() - height) / 2));
		AddChild(new Face(Bounds(), text, glyph));
	}

	// Shows it; the window deletes itself.
	void Go()
	{
		Show();
#ifdef B_MOBILE_KIT_ACCESSIBILITY
		BAccessible::Announce(fAnnouncement.String());
#endif
		BMessage quit(B_QUIT_REQUESTED);
		BMessageRunner::StartSending(BMessenger(this), &quit, fDuration, 1);
	}

private:
	class Face : public BView {
	public:
		Face(BRect frame, const char* text, Glyph glyph)
			:
			BView(frame, "toast", B_FOLLOW_ALL, B_WILL_DRAW),
			fText(text),
			fGlyph(glyph)
		{
			SetViewColor(B_TRANSPARENT_COLOR);
		}

		virtual void Draw(BRect update)
		{
			BRect bounds = Bounds();
			float size = be_plain_font->Size();
			FillGradient(this, bounds, MakeColor(58, 60, 64),
				MakeColor(24, 25, 27));
			SetHighColor(MakeColor(8, 8, 10));
			StrokeRect(bounds);
			rgb_color white = MakeColor(255, 255, 255);
			BRect text = bounds;
			if (fGlyph != B_GLYPH_NONE) {
				float glyph = ceilf(size * 3.6f);
				BRect box(0, 0, glyph, glyph);
				box.OffsetTo(floorf((bounds.left + bounds.right - glyph) / 2),
					bounds.top + ceilf(size * 1.4f));
				DrawGlyph(this, fGlyph, box, white);
				text.top = box.bottom;
			}
			BFont font(be_bold_font);
			font.SetSize(ceilf(size * 1.1f));
			SetFont(&font);
			DrawCentered(this, fText.String(), text.InsetByCopy(size, 0), white,
				MakeColor(0, 0, 0, 160));
			(void)update;
		}

	private:
		static rgb_color MakeColor(uint8 r, uint8 g, uint8 b, uint8 a = 255)
		{
			return Detail::MakeColor(r, g, b, a);
		}

		BString fText;
		Glyph fGlyph;
	};

	bigtime_t fDuration;
	BString fAnnouncement;
};


inline void
ShowToast(BWindow* owner, const char* text, Glyph glyph = B_GLYPH_CHECK)
{
	if (owner != NULL && text != NULL && text[0] != '\0')
		(new Toast(owner, text, glyph))->Go();
}


// #pragma mark - Switch (version 5)



// An ON/OFF switch (UISwitch). A tap flips it, a finger or the mouse can
// drag the knob across, and the message goes with "be:value" (0 or 1) when
// it changes. SetValue() changes it without sending the message. Works in a
// bar, a form row or anywhere else.
class Switch : public Detail::InteractiveControl {
public:
	virtual void AttachedToWindow()
	{
		BControl::AttachedToWindow();
		Detail::AttachAccessible(this);
	}

	Switch(const char* name, BMessage* message, bool on = false)
		:
		InteractiveControl(name, NULL, message, B_WILL_DRAW | B_NAVIGABLE
			| B_FULL_UPDATE_ON_RESIZE),
		fPosition(on ? 1 : 0),
		fTracking(false),
		fDragged(false)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		SetValueNoUpdate(on ? B_CONTROL_ON : B_CONTROL_OFF);
	}

	// Default to the system's ON and OFF. Pass NULL or "" for no label.
	void SetLabels(const char* on, const char* off)
	{
		fOnLabel = on != NULL ? on : "";
		fOffLabel = off != NULL ? off : "";
		fCustomLabels = true;
		Invalidate();
	}

	virtual void SetValue(int32 value)
	{
		value = value != B_CONTROL_OFF ? B_CONTROL_ON : B_CONTROL_OFF;
		if (value == Value())
			return;
		BControl::SetValue(value);
		if (Window() != NULL && !fTracking)
			_Animate(value == B_CONTROL_ON ? 1 : 0);
		else
			fPosition = value == B_CONTROL_ON ? 1 : 0;
	}

	bool IsOn() const { return Value() == B_CONTROL_ON; }

	virtual BSize MinSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(Detail::SwitchWidth() + 4, TargetSize()));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(), MinSize());
	}

	virtual BSize PreferredSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitPreferredSize(), MinSize());
	}

	virtual void Draw(BRect update)
	{
		FillBarBehind(this, update);
		BRect track = _Track();
		rgb_color top = CurrentSkin().selectedTop;
		rgb_color bottom = CurrentSkin().selectedBottom;
		Detail::TintColors(top, bottom);
		if (IsEnabled() && Detail::Focused(this))
			Detail::DrawFocus(this, track, (track.Height() + 1) / 2, 2);
		Detail::DrawSwitch(this, track, fPosition, IsEnabled(),
			fCustomLabels ? fOnLabel.String() : Detail::KitString("ON"),
			fCustomLabels ? fOffLabel.String() : Detail::KitString("OFF"),
			top, bottom);
	}

	virtual void MouseDown(BPoint where)
	{
		if (!IsEnabled())
			return;
		fTracking = true;
		fDragged = false;
		fGrab = where;
		fGrabPosition = fPosition;
		fTicker.Stop();
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS
			| B_NO_POINTER_HISTORY);
	}

	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
	{
		if (!fTracking)
			return;
		if (fabsf(where.x - fGrab.x) > 4)
			fDragged = true;
		if (fDragged)
			_SetPosition(fGrabPosition + (where.x - fGrab.x) / _Travel());
	}

	virtual void MouseUp(BPoint where)
	{
		if (!fTracking)
			return;
		fTracking = false;
		if (!IsEnabled() || (!fDragged && !Bounds().Contains(where))) {
			_Animate(IsOn() ? 1 : 0);
			return;
		}
		bool on = fDragged ? fPosition >= 0.5f : !IsOn();
		_Settle(on);
	}

	virtual void KeyDown(const char* bytes, int32 numBytes)
	{
		if (!IsEnabled())
			return;
		if (numBytes == 1 && (bytes[0] == B_SPACE || bytes[0] == B_ENTER)) {
			_Settle(!IsOn());
			return;
		}
		if (numBytes == 1 && (bytes[0] == B_LEFT_ARROW
				|| bytes[0] == B_RIGHT_ARROW)) {
			_Settle(bytes[0] == B_RIGHT_ARROW);
			return;
		}
		BControl::KeyDown(bytes, numBytes);
	}

	// A finger dragged across the switch arrives as touch scrolling.
	virtual void MessageReceived(BMessage* message)
	{
		float pixelsX, pixelsY;
		if (message->what == B_MOUSE_WHEEL_CHANGED && IsEnabled()
			&& message->FindFloat("be:wheel_pixel_delta_x", &pixelsX) == B_OK
			&& message->FindFloat("be:wheel_pixel_delta_y", &pixelsY) == B_OK) {
			int32 phase = message->GetInt32("be:wheel_phase",
				Detail::kWheelPhaseNone);
			if (!fTracking) {
				fTracking = true;
				fGrabPosition = fPosition;
				fTicker.Stop();
			}
			if (!message->GetBool("be:wheel_momentum", false))
				_SetPosition(fPosition - pixelsX / _Travel());
			if (phase == Detail::kWheelPhaseEnded
				|| phase == Detail::kWheelPhaseNone
				|| message->GetBool("be:wheel_momentum", false)) {
				fTracking = false;
				_Settle(fPosition >= 0.5f);
			}
			return;
		}
		if (message->what == 'mVsw') {
			bigtime_t now = system_time();
			float t = (now - fAnimationStart) / (float)Motion::Toggle;
			fPosition = fAnimationFrom + (fAnimationTo - fAnimationFrom)
				* Detail::EaseOut(t);
			if (t >= 1) {
				fPosition = fAnimationTo;
				fTicker.Stop();
			}
			Invalidate();
			return;
		}
		BControl::MessageReceived(message);
	}

	virtual void DetachedFromWindow()
	{
		Detail::DetachAccessible(this);
		fTicker.Stop();
		fPosition = IsOn() ? 1 : 0;
		BControl::DetachedFromWindow();
	}

private:
	BRect _Track() const
	{
		BRect bounds = Bounds();
		float height = Detail::SwitchHeight();
		float width = Detail::SwitchWidth();
		float left = floorf((bounds.left + bounds.right - width) / 2);
		float top = floorf((bounds.top + bounds.bottom - height) / 2);
		return BRect(left, top, left + width - 1, top + height - 1);
	}

	float _Travel() const
	{
		return fmaxf(1.0f, Detail::SwitchWidth() - Detail::SwitchHeight());
	}

	void _SetPosition(float position)
	{
		position = fmaxf(0.0f, fminf(1.0f, position));
		if (position != fPosition) {
			fPosition = position;
			Invalidate();
		}
	}

	void _Settle(bool on)
	{
		int32 value = on ? B_CONTROL_ON : B_CONTROL_OFF;
		bool changed = value != Value();
		BControl::SetValue(value);
		_Animate(on ? 1 : 0);
		if (changed)
			Invoke();
	}

	void _Animate(float to)
	{
		if (Window() == NULL || ReduceMotion()) {
			fTicker.Stop();
			fPosition = to;
			Invalidate();
			return;
		}
		fAnimationFrom = fPosition;
		fAnimationTo = to;
		fAnimationStart = system_time();
		fTicker.Start(this, 'mVsw');
	}

	float fPosition;
	bool fTracking;
	bool fDragged;
	BPoint fGrab;
	float fGrabPosition = 0;
	float fAnimationFrom = 0;
	float fAnimationTo = 0;
	bigtime_t fAnimationStart = 0;
	Detail::Ticker fTicker;
	BString fOnLabel, fOffLabel;
	bool fCustomLabels = false;

	virtual BRect FeedbackBounds(BPoint point)
	{
		return _Track();
	}
};


// #pragma mark - TouchSlider (version 5)

// A slider for any range (UISlider): the knob follows a finger (touch
// scrolling) or the mouse, the modification message goes while it moves and
// the control's message when it is let go, both with "be:value". Optional
// glyphs or words at the ends, and a step to round to.
class TouchSlider : public Detail::InteractiveControl {
public:
	virtual void DetachedFromWindow()
	{
		Detail::DetachAccessible(this);
		BControl::DetachedFromWindow();
	}

	virtual void AttachedToWindow()
	{
		BControl::AttachedToWindow();
		Detail::AttachAccessible(this);
	}

	TouchSlider(const char* name, BMessage* message, int32 minimum = 0,
		int32 maximum = 100, int32 value = 0)
		:
		InteractiveControl(name, NULL, message, B_WILL_DRAW | B_NAVIGABLE
			| B_FULL_UPDATE_ON_RESIZE),
		fMinimum(minimum),
		fMaximum(std::max(minimum + 1, maximum)),
		fStep(1),
		fModification(NULL),
		fMinGlyph(B_GLYPH_NONE),
		fMaxGlyph(B_GLYPH_NONE),
		fTracking(false),
		fDragValue(0)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		SetValueNoUpdate(std::max(fMinimum, std::min(fMaximum, value)));
	}

	virtual ~TouchSlider()
	{
		delete fModification;
	}

	void SetModificationMessage(BMessage* message)
	{
		delete fModification;
		fModification = message;
	}

	void SetLimits(int32 minimum, int32 maximum)
	{
		fMinimum = minimum;
		fMaximum = std::max(minimum + 1, maximum);
		SetValue(Value());
		Invalidate();
	}

	void GetLimits(int32* minimum, int32* maximum) const
	{
		if (minimum != NULL)
			*minimum = fMinimum;
		if (maximum != NULL)
			*maximum = fMaximum;
	}

	// The value moves in steps of this size (1 by default).
	void SetStep(int32 step) { fStep = std::max((int32)1, step); }

	void SetLimitGlyphs(Glyph minimum, Glyph maximum)
	{
		fMinGlyph = minimum;
		fMaxGlyph = maximum;
		Invalidate();
	}

	void SetLimitLabels(const char* minimum, const char* maximum)
	{
		fMinLabel = minimum;
		fMaxLabel = maximum;
		Invalidate();
	}

	virtual void SetValue(int32 value)
	{
		BControl::SetValue(std::max(fMinimum, std::min(fMaximum, value)));
	}

	bool IsTracking() const { return fTracking; }

	virtual BSize MinSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(TargetSize() * 3 + _EndWidth(true) + _EndWidth(false),
				TargetSize()));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, TargetSize()));
	}

	virtual void Draw(BRect update)
	{
		const Skin& skin = CurrentSkin();
		FillBarBehind(this, update);
		BRect bounds = Bounds();
		float middle = floorf((bounds.top + bounds.bottom) / 2);
		rgb_color text = skin.controlText;
		if (dynamic_cast<MetalBar*>(Parent()) == NULL)
			text = ui_color(B_PANEL_TEXT_COLOR);
		_DrawEnd(BRect(bounds.left + 2, bounds.top, bounds.left + 2
			+ _EndWidth(true), bounds.bottom), fMinGlyph, fMinLabel, text,
			middle);
		_DrawEnd(BRect(bounds.right - 2 - _EndWidth(false), bounds.top,
			bounds.right - 2, bounds.bottom), fMaxGlyph, fMaxLabel, text,
			middle);
		Detail::DrawLevel(this, _Track(), _Fraction(Value()), IsEnabled(),
			fTracking || Detail::Focused(this));
	}

	virtual void MouseDown(BPoint where)
	{
		if (!IsEnabled())
			return;
		fTracking = true;
		Invalidate();
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS
			| B_NO_POINTER_HISTORY);
		_TrackTo(where);
	}

	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
	{
		if (fTracking)
			_TrackTo(where);
	}

	virtual void MouseUp(BPoint where)
	{
		if (!fTracking)
			return;
		_TrackTo(where);
		fTracking = false;
		Invalidate();
		_Invoke();
	}

	virtual void MessageReceived(BMessage* message)
	{
		float pixelsX, pixelsY;
		if (message->what == B_MOUSE_WHEEL_CHANGED && IsEnabled()
			&& message->FindFloat("be:wheel_pixel_delta_x", &pixelsX) == B_OK
			&& message->FindFloat("be:wheel_pixel_delta_y", &pixelsY) == B_OK) {
			int32 phase = message->GetInt32("be:wheel_phase",
				Detail::kWheelPhaseNone);
			bool momentum = message->GetBool("be:wheel_momentum", false);
			if (!fTracking && !momentum) {
				fTracking = true;
				fDragValue = Value();
			}
			if (fTracking && !momentum) {
				BRect track = _Track();
				if (track.Width() > 0)
					fDragValue -= pixelsX / track.Width() * (fMaximum - fMinimum);
				fDragValue = fmaxf(fMinimum, fminf(fMaximum, fDragValue));
				_SetTracked(_Round(fDragValue));
			}
			if (fTracking && (momentum || phase == Detail::kWheelPhaseEnded
					|| phase == Detail::kWheelPhaseNone)) {
				fTracking = false;
				_Invoke();
			}
			return;
		}
		if (message->what == B_MOUSE_WHEEL_CHANGED && IsEnabled()) {
			float delta = message->GetFloat("be:wheel_delta_y", 0);
			if (delta == 0)
				delta = message->GetFloat("be:wheel_delta_x", 0);
			if (delta != 0) {
				SetValue(Value() - (int32)roundf(delta) * _KeyStep());
				_Invoke();
			}
			return;
		}
		BControl::MessageReceived(message);
	}

	virtual void KeyDown(const char* bytes, int32 numBytes)
	{
		if (!IsEnabled())
			return;
		if (numBytes == 1) {
			int32 value = Value();
			switch (bytes[0]) {
				case B_LEFT_ARROW: case B_DOWN_ARROW:
					value -= _KeyStep();
					break;
				case B_RIGHT_ARROW: case B_UP_ARROW:
					value += _KeyStep();
					break;
				case B_HOME:
					value = fMinimum;
					break;
				case B_END:
					value = fMaximum;
					break;
				default:
					BControl::KeyDown(bytes, numBytes);
					return;
			}
			SetValue(value);
			_Invoke();
			return;
		}
		BControl::KeyDown(bytes, numBytes);
	}

private:
	int32 _KeyStep() const
	{
		return std::max(fStep, (fMaximum - fMinimum) / 20);
	}

	int32 _Round(float value) const
	{
		int32 steps = (int32)roundf((value - fMinimum) / fStep);
		return std::max(fMinimum, std::min(fMaximum, fMinimum + steps * fStep));
	}

	float _Fraction(int32 value) const
	{
		return (float)(value - fMinimum) / (fMaximum - fMinimum);
	}

	float _EndWidth(bool minimum) const
	{
		Glyph glyph = minimum ? fMinGlyph : fMaxGlyph;
		const BString& label = minimum ? fMinLabel : fMaxLabel;
		if (glyph != B_GLYPH_NONE)
			return floorf(ControlHeight() * 0.62f) + 6;
		if (!label.IsEmpty())
			return ceilf(be_plain_font->StringWidth(label.String())) + 8;
		return 0;
	}

	void _DrawEnd(BRect box, Glyph glyph, const BString& label,
		rgb_color color, float middle)
	{
		if (glyph != B_GLYPH_NONE) {
			float size = floorf(ControlHeight() * 0.62f);
			DrawGlyph(this, glyph, BRect(box.left, middle - size / 2,
				box.left + size, middle + size / 2), color);
		} else if (!label.IsEmpty()) {
			SetFont(be_plain_font);
			DrawCentered(this, label.String(), box, color,
				Detail::MakeColor(0, 0, 0, 0));
		}
	}

	BRect _Track() const
	{
		BRect bounds = Bounds();
		float knob = floorf(ControlHeight() * 0.36f) + 1;
		return BRect(bounds.left + 2 + _EndWidth(true) + knob, bounds.top,
			bounds.right - 2 - _EndWidth(false) - knob, bounds.bottom);
	}

	void _TrackTo(BPoint where)
	{
		BRect track = _Track();
		float fraction = track.Width() > 0
			? (where.x - track.left) / track.Width() : 0;
		fraction = fmaxf(0.0f, fminf(1.0f, fraction));
		_SetTracked(_Round(fMinimum + fraction * (fMaximum - fMinimum)));
	}

	void _SetTracked(int32 value)
	{
		if (value == Value())
			return;
		SetValue(value);
		if (fModification != NULL)
			Invoke(fModification);
	}

	void _Invoke()
	{
		if (Message() != NULL)
			Invoke();
	}

	int32 fMinimum;
	int32 fMaximum;
	int32 fStep;
	BMessage* fModification;
	Glyph fMinGlyph, fMaxGlyph;
	BString fMinLabel, fMaxLabel;
	bool fTracking;
	float fDragValue;
};


// #pragma mark - Stepper (version 5)

// A − and + pair (UIStepper): a tap steps the value, a press held repeats,
// faster the longer it is held. The ends are disabled at the limits unless
// the value wraps. The message goes with "be:value".
class Stepper : public Detail::InteractiveControl {
public:
	virtual void AttachedToWindow()
	{
		BControl::AttachedToWindow();
		Detail::AttachAccessible(this);
	}

	Stepper(const char* name, BMessage* message, int32 minimum = 0,
		int32 maximum = 100, int32 value = 0, int32 step = 1)
		:
		InteractiveControl(name, NULL, message, B_WILL_DRAW | B_NAVIGABLE
			| B_FULL_UPDATE_ON_RESIZE),
		fMinimum(minimum),
		fMaximum(std::max(minimum, maximum)),
		fStep(std::max((int32)1, step)),
		fWraps(false),
		fAutoRepeat(true),
		fPressed(0)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		SetValueNoUpdate(std::max(fMinimum, std::min(fMaximum, value)));
	}

	void SetLimits(int32 minimum, int32 maximum)
	{
		fMinimum = minimum;
		fMaximum = std::max(minimum, maximum);
		SetValue(Value());
		Invalidate();
	}

	void GetLimits(int32* minimum, int32* maximum) const
	{
		*minimum = fMinimum;
		*maximum = fMaximum;
	}

	void SetStep(int32 step) { fStep = std::max((int32)1, step); }
	void SetWraps(bool wraps) { fWraps = wraps; Invalidate(); }
	void SetAutoRepeat(bool repeat) { fAutoRepeat = repeat; }

	virtual void SetValue(int32 value)
	{
		BControl::SetValue(std::max(fMinimum, std::min(fMaximum, value)));
	}

	virtual BSize MinSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(ceilf(TargetSize() * 2.3f), TargetSize()));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(), MinSize());
	}

	virtual BSize PreferredSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitPreferredSize(), MinSize());
	}

	virtual void Draw(BRect update)
	{
		const Skin& skin = CurrentSkin();
		FillBarBehind(this, update);
		BRect plate = VisibleRect(Bounds());
		float radius = fminf(plate.Height() / 2, Metrics::MediumRadius());
		if (IsEnabled() && Detail::Focused(this))
			Detail::DrawFocus(this, plate, radius, 1);
		BRect face = DrawPlate(this, plate, radius, skin.controlTop,
			skin.controlBottom);
		float middle = floorf((face.left + face.right) / 2);
		for (int32 side = -1; side <= 1; side += 2) {
			BRect half = side < 0 ? BRect(face.left, face.top, middle - 1,
				face.bottom) : BRect(middle + 1, face.top, face.right,
				face.bottom);
			if (fPressed == side) {
				PushState();
				BRegion clip(half);
				ConstrainClippingRegion(&clip);
				FillGradient(this, face, skin.pressedTop, skin.pressedBottom,
					fmaxf(0.0f, radius - 1));
				PopState();
			}
			rgb_color color = skin.controlText;
			if (!IsEnabled() || !_CanStep(side))
				color.alpha = 80;
			float glyph = floorf(face.Height() * 0.68f);
			BRect box(0, 0, glyph, glyph);
			box.OffsetTo(floorf((half.left + half.right - glyph) / 2),
				floorf((half.top + half.bottom - glyph) / 2));
			Glyph symbol = side < 0 ? B_GLYPH_REMOVE : B_GLYPH_ADD;
			DrawGlyph(this, symbol, box.OffsetByCopy(0, 1), skin.controlEmboss);
			DrawGlyph(this, symbol, box, color);
		}
		SetHighColor(skin.controlBorder);
		Detail::DrawDivider(this, BPoint(middle, plate.top), BPoint(middle, plate.bottom));
	}

	virtual void MouseDown(BPoint where)
	{
		if (!IsEnabled())
			return;
		int32 side = where.x < (Bounds().left + Bounds().right) / 2 ? -1 : 1;
		if (!_CanStep(side))
			return;
		fPressed = side;
		fRepeats = 0;
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS
			| B_NO_POINTER_HISTORY);
		_Step(side);
		if (fAutoRepeat) {
			fNextRepeat = system_time() + 450000;
			fTicker.Start(this, 'mVst', 50000);
		}
		Invalidate();
	}

	virtual void MouseUp(BPoint where)
	{
		fPressed = 0;
		fTicker.Stop();
		Invalidate();
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what == 'mVst') {
			if (fPressed == 0 || system_time() < fNextRepeat)
				return;
			BPoint where;
			uint32 buttons;
			GetMouse(&where, &buttons, false);
			if (buttons == 0) {
				MouseUp(where);
				return;
			}
			fRepeats++;
			_Step(fPressed);
			// faster as it goes on: 6, then 12 steps a second
			fNextRepeat = system_time() + (fRepeats < 10 ? 160000 : 80000);
			if (!_CanStep(fPressed))
				MouseUp(where);
			return;
		}
		BControl::MessageReceived(message);
	}

	virtual void KeyDown(const char* bytes, int32 numBytes)
	{
		if (!IsEnabled())
			return;
		if (numBytes == 1 && (bytes[0] == B_UP_ARROW
				|| bytes[0] == B_RIGHT_ARROW || bytes[0] == '+')) {
			_Step(1);
			return;
		}
		if (numBytes == 1 && (bytes[0] == B_DOWN_ARROW
				|| bytes[0] == B_LEFT_ARROW || bytes[0] == '-')) {
			_Step(-1);
			return;
		}
		BControl::KeyDown(bytes, numBytes);
	}

	virtual void DetachedFromWindow()
	{
		Detail::DetachAccessible(this);
		fTicker.Stop();
		fPressed = 0;
		BControl::DetachedFromWindow();
	}

private:
	bool _CanStep(int32 side) const
	{
		if (fWraps)
			return true;
		return side < 0 ? Value() > fMinimum : Value() < fMaximum;
	}

	void _Step(int32 side)
	{
		if (!_CanStep(side))
			return;
		int32 value = Value() + side * fStep;
		if (fWraps) {
			if (value > fMaximum)
				value = fMinimum;
			else if (value < fMinimum)
				value = fMaximum;
		}
		SetValue(value);
		Invalidate();
		if (Message() != NULL)
			Invoke();
	}

	int32 fMinimum;
	int32 fMaximum;
	int32 fStep;
	bool fWraps;
	bool fAutoRepeat;
	int32 fPressed;		// -1 minus, 1 plus, 0 none
	int32 fRepeats = 0;
	bigtime_t fNextRepeat = 0;
	Detail::Ticker fTicker;

	virtual BRect FeedbackBounds(BPoint point)
	{
		BRect area = VisibleRect(Bounds());
		float mid = floorf((area.left + area.right) / 2);
		if (point.x < mid)
			area.right = mid;
		else
			area.left = mid;
		return area;
	}
};


// #pragma mark - ActivityIndicator, ProgressView, HUD (version 5)

enum IndicatorStyle {
	B_INDICATOR_SMALL,		// grey, the size of a line of text
	B_INDICATOR_LARGE,		// white and large, for a HUD or a dark stage
	B_INDICATOR_LARGE_DARK	// large, in the text colour
};


namespace Detail {

// Twelve spokes, the lit one moving round: phase counts the turns in
// twelfths.
inline void
DrawSpinner(BView* view, BPoint center, float radius, rgb_color color,
	int32 phase)
{
	view->PushState();
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
	view->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
	view->SetPenSize(fmaxf(1.5f, roundf(radius * 0.2f)));
	for (int32 i = 0; i < 12; i++) {
		float angle = (i * 30 - 90) * M_PI / 180;
		int32 age = ((phase - i) % 12 + 12) % 12;
		rgb_color spoke = color;
		spoke.alpha = (uint8)(color.alpha * (1.0f - age / 13.0f));
		view->SetHighColor(spoke);
		view->StrokeLine(BPoint(center.x + cosf(angle) * radius * 0.5f,
			center.y + sinf(angle) * radius * 0.5f),
			BPoint(center.x + cosf(angle) * radius,
				center.y + sinf(angle) * radius));
	}
	view->PopState();
}

} // namespace Detail


// The spinning wheel of spokes (UIActivityIndicatorView). It turns while
// animating, and hides itself when stopped unless told not to.
class ActivityIndicator : public BView {
public:
	explicit ActivityIndicator(const char* name,
		IndicatorStyle style = B_INDICATOR_SMALL)
		:
		BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fStyle(style),
		fAnimating(false),
		fHidesWhenStopped(true),
		fPhase(0),
		fCustomColor(false)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	void StartAnimating()
	{
		if (fAnimating)
			return;
		fAnimating = true;
		if (fHidesWhenStopped && IsHidden(this))
			Show();
		if (Window() != NULL)
			fTicker.Start(this, 'mVai', 1000000 / 12);
		Invalidate();
	}

	void StopAnimating()
	{
		if (!fAnimating)
			return;
		fAnimating = false;
		fTicker.Stop();
		if (fHidesWhenStopped && !IsHidden(this))
			Hide();
		Invalidate();
	}

	bool IsAnimating() const { return fAnimating; }

	void SetHidesWhenStopped(bool hides)
	{
		fHidesWhenStopped = hides;
		if (hides && !fAnimating && !IsHidden(this))
			Hide();
		else if (!hides && IsHidden(this))
			Show();
	}

	void SetColor(rgb_color color)
	{
		fColor = color;
		fCustomColor = true;
		Invalidate();
	}

	virtual BSize MinSize()
	{
		float size = fStyle == B_INDICATOR_SMALL
			? ceilf(be_plain_font->Size() * 1.7f)
			: ceilf(be_plain_font->Size() * 3.4f);
		return BLayoutUtils::ComposeSize(ExplicitMinSize(), BSize(size, size));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(), MinSize());
	}

	virtual BSize PreferredSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitPreferredSize(), MinSize());
	}

	virtual void AttachedToWindow()
	{
		BView::AttachedToWindow();
		Detail::AttachAccessible(this);
		if (fHidesWhenStopped && !fAnimating)
			Hide();
		if (fAnimating)
			fTicker.Start(this, 'mVai', 1000000 / 12);
	}

	virtual void DetachedFromWindow()
	{
		Detail::DetachAccessible(this);
		fTicker.Stop();
		BView::DetachedFromWindow();
	}

	virtual void Draw(BRect update)
	{
		FillBarBehind(this, update);
		if (Parent() != NULL && dynamic_cast<MetalBar*>(Parent()) == NULL) {
			// over whatever the parent shows
			SetHighColor(Parent()->ViewColor() == B_TRANSPARENT_COLOR
				? ui_color(B_PANEL_BACKGROUND_COLOR) : Parent()->ViewColor());
			if (Parent()->ViewColor() != B_TRANSPARENT_COLOR)
				FillRect(update);
		}
		BRect bounds = Bounds();
		float radius = fminf(bounds.Width(), bounds.Height()) / 2 - 1;
		BPoint center((bounds.left + bounds.right) / 2,
			(bounds.top + bounds.bottom) / 2);
		Detail::DrawSpinner(this, center, radius, _Color(),
			fAnimating ? fPhase : 0);
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what == 'mVai') {
			fPhase = (fPhase + 1) % 12;
			Invalidate();
			return;
		}
		BView::MessageReceived(message);
	}

private:
	static bool IsHidden(const BView* view) { return view->IsHidden(view); }

	rgb_color _Color() const
	{
		if (fCustomColor)
			return fColor;
		if (fStyle == B_INDICATOR_LARGE)
			return Detail::MakeColor(255, 255, 255);
		if (dynamic_cast<MetalBar*>(Parent()) != NULL)
			return CurrentSkin().controlText;
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		return fStyle == B_INDICATOR_SMALL
			? MixColors(ui_color(B_PANEL_BACKGROUND_COLOR), text, 0.7f) : text;
	}

	IndicatorStyle fStyle;
	bool fAnimating;
	bool fHidesWhenStopped;
	int32 fPhase;
	rgb_color fColor;
	bool fCustomColor;
	Detail::Ticker fTicker;
};


enum ProgressStyle {
	B_PROGRESS_DEFAULT,		// an accent bar in a neutral track
	B_PROGRESS_BAR			// thinner, for a toolbar
};


// A determinate progress bar in the kit's look (UIProgressView). Progress
// runs from 0 to 1.
class ProgressView : public BView {
public:
	virtual void DetachedFromWindow()
	{
		Detail::DetachAccessible(this);
		BView::DetachedFromWindow();
	}

	virtual void AttachedToWindow()
	{
		BView::AttachedToWindow();
		Detail::AttachAccessible(this);
	}

	explicit ProgressView(const char* name,
		ProgressStyle style = B_PROGRESS_DEFAULT)
		:
		BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fStyle(style),
		fProgress(0)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	void SetProgress(float progress)
	{
		progress = fmaxf(0.0f, fminf(1.0f, progress));
		if (progress == fProgress)
			return;
		fProgress = progress;
		Invalidate();
	}

	float Progress() const { return fProgress; }

	virtual BSize MinSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(TargetSize() * 2, _Thickness() + 4));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, _Thickness() + 4));
	}

	virtual void Draw(BRect update)
	{
		const Skin& skin = CurrentSkin();
		FillBarBehind(this, update);
		BRect bounds = Bounds();
		float thickness = _Thickness();
		float middle = floorf((bounds.top + bounds.bottom) / 2);
		BRect groove(bounds.left + 1, middle - thickness / 2, bounds.right - 1,
			middle + thickness / 2);
		BRect face = DrawPlate(this, groove, thickness / 2, skin.trackTop,
			skin.trackBottom);
		float right = face.left + floorf(face.Width() * fProgress);
		if (fProgress > 0) {
			PushState();
			BRegion clip(BRect(face.left, face.top, fmaxf(right,
				face.left + thickness), face.bottom));
			ConstrainClippingRegion(&clip);
			rgb_color top = skin.fillTop, bottom = skin.fillBottom;
			Detail::TintColors(top, bottom);
			FillGradient(this, face, top, bottom, face.Height() / 2);
			PopState();
		}
	}

private:
	float _Thickness() const
	{
		return fStyle == B_PROGRESS_BAR
			? fmaxf(4.0f, roundf(be_plain_font->Size() * 0.4f))
			: fmaxf(6.0f, roundf(be_plain_font->Size() * 0.7f));
	}

	ProgressStyle fStyle;
	float fProgress;
};


// A dark rounded square in the middle of a window that stays while work
// goes on (an MBProgressHUD): a spinner, or a progress bar once
// SetProgress() is called, over a line of text. It takes no input. Dismiss()
// closes it, optionally after showing a glyph ("Done") for a moment.
// Use it through a pointer from ShowHUD(); after Dismiss() the window
// deletes itself.
class HUD : public BWindow {
public:
	HUD(BWindow* owner, const char* text)
		:
		BWindow(BRect(0, 0, 10, 10), "hud", B_NO_BORDER_WINDOW_LOOK,
			B_FLOATING_SUBSET_WINDOW_FEEL, B_AVOID_FOCUS | B_NOT_MOVABLE
				| B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE
				| B_NOT_CLOSABLE),
		fOwner(owner)
	{
		AddToSubset(owner);
		float size = be_plain_font->Size();
		float side = ceilf(size * 10);
		ResizeTo(side, side);
		BRect area = owner->Frame();
		MoveTo(floorf(area.left + (area.Width() - side) / 2),
			floorf(area.top + (area.Height() - side) / 2));
		fFace = new Face(Bounds(), text);
		AddChild(fFace);
	}

	void SetText(const char* text)
	{
		if (Lock()) {
			fFace->fText = text;
			fFace->Invalidate();
			Unlock();
		}
	}

	// From 0 to 1; below 0 shows the spinner again.
	void SetProgress(float progress)
	{
		if (Lock()) {
			fFace->fProgress = progress;
			fFace->Invalidate();
			Unlock();
		}
	}

	// Closes it now, or shows the glyph and the text for a moment first.
	void Dismiss(Glyph glyph = B_GLYPH_NONE, const char* text = NULL)
	{
		if (!Lock())
			return;
		if (glyph == B_GLYPH_NONE) {
			Quit();
			return;
		}
		fFace->fGlyph = glyph;
		if (text != NULL)
			fFace->fText = text;
		fFace->Invalidate();
		BMessage quit(B_QUIT_REQUESTED);
		BMessageRunner::StartSending(BMessenger(this), &quit, 1000000, 1);
		Unlock();
	}

private:
	class Face : public BView {
	public:
		Face(BRect frame, const char* text)
			:
			BView(frame, "hud", B_FOLLOW_ALL, B_WILL_DRAW),
			fText(text),
			fProgress(-1),
			fGlyph(B_GLYPH_NONE),
			fPhase(0)
		{
			SetViewColor(B_TRANSPARENT_COLOR);
		}

		virtual void AttachedToWindow()
		{
			fTicker.Start(this, 'mVhd', 1000000 / 12);
		}

		virtual void DetachedFromWindow()
		{
			fTicker.Stop();
		}

		virtual void MessageReceived(BMessage* message)
		{
			if (message->what == 'mVhd') {
				fPhase = (fPhase + 1) % 12;
				if (fProgress < 0 && fGlyph == B_GLYPH_NONE)
					Invalidate();
				return;
			}
			BView::MessageReceived(message);
		}

		virtual void Draw(BRect update)
		{
			BRect bounds = Bounds();
			float size = be_plain_font->Size();
			FillGradient(this, bounds, Detail::MakeColor(58, 60, 64),
				Detail::MakeColor(24, 25, 27));
			SetHighColor(Detail::MakeColor(8, 8, 10));
			StrokeRect(bounds);
			rgb_color white = Detail::MakeColor(255, 255, 255);
			BPoint center((bounds.left + bounds.right) / 2,
				bounds.top + ceilf(size * 3.6f));
			if (fGlyph != B_GLYPH_NONE) {
				float glyph = ceilf(size * 3.6f);
				DrawGlyph(this, fGlyph, BRect(center.x - glyph / 2,
					center.y - glyph / 2, center.x + glyph / 2,
					center.y + glyph / 2), white);
			} else if (fProgress >= 0) {
				const Skin& skin = CurrentSkin();
				float thickness = ceilf(size * 0.7f);
				BRect groove(bounds.left + size * 1.4f, center.y - thickness / 2,
					bounds.right - size * 1.4f, center.y + thickness / 2);
				SetHighColor(Detail::MakeColor(255, 255, 255, 60));
				SetDrawingMode(B_OP_ALPHA);
				FillRoundRect(groove, thickness / 2, thickness / 2);
				SetDrawingMode(B_OP_COPY);
				BRect fill = groove;
				fill.right = groove.left + fmaxf(thickness,
					groove.Width() * fminf(1.0f, fProgress));
				FillGradient(this, fill, skin.fillTop, skin.fillBottom,
					thickness / 2);
			} else {
				Detail::DrawSpinner(this, center, ceilf(size * 1.7f), white,
					fPhase);
			}
			BFont font(be_bold_font);
			font.SetSize(ceilf(size * 1.05f));
			SetFont(&font);
			BRect text(bounds.left + size, center.y + size * 2.2f,
				bounds.right - size, bounds.bottom - size);
			DrawCentered(this, fText.String(), text, white,
				Detail::MakeColor(0, 0, 0, 160));
			(void)update;
		}

		BString fText;
		float fProgress;
		Glyph fGlyph;
		int32 fPhase;
		Detail::Ticker fTicker;
	};

	BWindow* fOwner;
	Face* fFace;
};


// Shows a HUD over the window. Keep the pointer to update and dismiss it;
// it is only valid until Dismiss().
inline HUD*
ShowHUD(BWindow* owner, const char* text)
{
	if (owner == NULL)
		return NULL;
	HUD* hud = new HUD(owner, text != NULL ? text : "");
	hud->Show();
	return hud;
}


// #pragma mark - PageControl and PagedView (version 5)

// The row of dots under paged content (UIPageControl). The lit dot is the
// page on show (Value()); a tap to the left or the right of it steps one
// page and sends the message with "be:value".
class PageControl : public Detail::InteractiveControl {
public:
	virtual void DetachedFromWindow()
	{
		Detail::DetachAccessible(this);
		BControl::DetachedFromWindow();
	}

	virtual void AttachedToWindow()
	{
		BControl::AttachedToWindow();
		Detail::AttachAccessible(this);
	}

	PageControl(const char* name, BMessage* message, int32 pages = 1)
		:
		InteractiveControl(name, NULL, message, B_WILL_DRAW | B_NAVIGABLE | B_FULL_UPDATE_ON_RESIZE),
		fPages(std::max((int32)0, pages)),
		fHidesForSinglePage(false),
		fOnDark(false)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	void SetPageCount(int32 pages)
	{
		fPages = std::max((int32)0, pages);
		if (Value() >= fPages)
			SetValue(std::max((int32)0, fPages - 1));
		InvalidateLayout();
		Invalidate();
	}

	int32 PageCount() const { return fPages; }
	void SetHidesForSinglePage(bool hides) { fHidesForSinglePage = hides; Invalidate(); }

	// White dots, for a dark stage.
	void SetOnDark(bool dark) { fOnDark = dark; Invalidate(); }

	virtual BSize MinSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(_Pitch() * std::max((int32)1, fPages) + _Pitch(),
				ceilf(be_plain_font->Size() * 2.2f)));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, MinSize().height));
	}

	virtual void Draw(BRect update)
	{
		if (Parent() != NULL && Parent()->ViewColor() != B_TRANSPARENT_COLOR) {
			SetHighColor(Parent()->ViewColor());
			FillRect(update);
		} else
			FillBarBehind(this, update);
		if (fPages == 0 || (fPages == 1 && fHidesForSinglePage))
			return;
		BRect bounds = Bounds();
		float pitch = _Pitch();
		float radius = ceilf(be_plain_font->Size() * 0.28f);
		float left = (bounds.left + bounds.right) / 2 - pitch * (fPages - 1) / 2;
		float y = (bounds.top + bounds.bottom) / 2;
		rgb_color lit, dim;
		if (fOnDark || (Parent() != NULL && Parent()->ViewColor() != B_TRANSPARENT_COLOR
			&& Parent()->ViewColor().IsDark())) {
			lit = Detail::MakeColor(255, 255, 255);
			dim = Detail::MakeColor(255, 255, 255, 90);
		} else {
			rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
			lit = text;
			dim = text;
			dim.alpha = 70;
		}
		PushState();
		SetDrawingMode(B_OP_ALPHA);
		for (int32 i = 0; i < fPages; i++) {
			if (i == Value() && IsEnabled() && Detail::Focused(this)) {
				SetHighColor(CurrentSkin().displayActive);
				StrokeEllipse(BPoint(left + i * pitch, y), radius + 3, radius + 3);
			}
			SetHighColor(Detail::Muted(i == Value() ? lit : dim, IsEnabled()));
			FillEllipse(BPoint(left + i * pitch, y), radius, radius);
		}
		PopState();
	}

	virtual void KeyDown(const char* bytes, int32 length)
	{
		if (IsEnabled() && length == 1 && fPages > 1
			&& (bytes[0] == B_LEFT_ARROW || bytes[0] == B_RIGHT_ARROW)) {
			int32 next = Value() + (bytes[0] == B_LEFT_ARROW ? -1 : 1);
			if (next >= 0 && next < fPages) {
				SetValue(next);
				Invoke();
			}
			return;
		}
		BControl::KeyDown(bytes, length);
	}

	virtual void MouseUp(BPoint where)
	{
		if (!IsEnabled() || fPages < 2)
			return;
		BRect bounds = Bounds();
		float pitch = _Pitch();
		float left = (bounds.left + bounds.right) / 2 - pitch * (fPages - 1) / 2;
		float current = left + Value() * pitch;
		int32 page = Value() + (where.x < current ? -1 : 1);
		if (page < 0 || page >= fPages)
			return;
		SetValue(page);
		if (Message() != NULL)
			Invoke();
	}

private:
	float _Pitch() const { return ceilf(be_plain_font->Size() * 1.4f); }

	int32 fPages;
	bool fHidesForSinglePage;
	bool fOnDark;
};


// Pages side by side that a finger swipes through (a paging UIScrollView,
// UIPageViewController): the page follows the finger and settles on the
// nearest page, or the next one after a flick. Arrow keys and SetPage() turn
// pages too. The message goes with "be:value" (the page) when a page
// settles; a PageControl given to SetPageControl() follows along and turns
// the pages when tapped. Pages are any views (the view owns them); they get
// the paged view's whole size.
class PagedView : public BView {
public:
	PagedView(const char* name, BMessage* message = NULL)
		:
		BView(name, B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE
			| B_NAVIGABLE),
		fMessage(message),
		fPage(0),
		fOffset(0),
		fDragging(false),
		fLastDelta(0),
		fControl(NULL)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	}

	virtual ~PagedView()
	{
		delete fMessage;
	}

	void SetTarget(const BMessenger& target) { fTarget = target; }

	int32 AddPage(BView* page)
	{
		page->SetResizingMode(B_FOLLOW_NONE);
		AddChild(page);
		fPages.push_back(page);
		_Place();
		_UpdateControl();
		return (int32)fPages.size() - 1;
	}

	// Removes the page and deletes it.
	void RemovePage(int32 index)
	{
		if (index < 0 || index >= (int32)fPages.size())
			return;
		BView* page = fPages[index];
		fPages.erase(fPages.begin() + index);
		RemoveChild(page);
		delete page;
		if (fPage >= (int32)fPages.size())
			fPage = std::max((int32)0, (int32)fPages.size() - 1);
		fOffset = fPage * _Width();
		_Place();
		_UpdateControl();
	}

	int32 CountPages() const { return (int32)fPages.size(); }
	BView* PageAt(int32 index) const
	{
		return index >= 0 && index < (int32)fPages.size() ? fPages[index]
			: NULL;
	}
	int32 Page() const { return fPage; }

	void SetPage(int32 page, bool animated = true)
	{
		page = std::max((int32)0, std::min((int32)fPages.size() - 1, page));
		if (page < 0)
			return;
		_SettleOn(page, animated);
	}

	void SetPageControl(PageControl* control)
	{
		fControl = control;
		_UpdateControl();
	}

	virtual BSize MinSize()
	{
		BSize size(TargetSize() * 3, TargetSize() * 3);
		for (size_t i = 0; i < fPages.size(); i++) {
			BSize page = fPages[i]->MinSize();
			size.width = fmaxf(size.width, page.width);
			size.height = fmaxf(size.height, page.height);
		}
		return BLayoutUtils::ComposeSize(ExplicitMinSize(), size);
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
	}

	virtual void AttachedToWindow()
	{
		BView::AttachedToWindow();
		if (fControl != NULL && fControl->Message() == NULL) {
			BMessage* message = new BMessage('mVpc');
			fControl->SetMessage(message);
			fControl->SetTarget(this);
		}
		_Place();
	}

	virtual void FrameResized(float width, float height)
	{
		fOffset = fPage * _Width();
		_Place();
	}

	virtual void MessageReceived(BMessage* message)
	{
		float pixelsX, pixelsY;
		if (message->what == B_MOUSE_WHEEL_CHANGED
			&& message->FindFloat("be:wheel_pixel_delta_x", &pixelsX) == B_OK
			&& message->FindFloat("be:wheel_pixel_delta_y", &pixelsY) == B_OK) {
			int32 phase = message->GetInt32("be:wheel_phase",
				Detail::kWheelPhaseNone);
			bool momentum = message->GetBool("be:wheel_momentum", false);
			if (!fDragging && !momentum && fabsf(pixelsX) > fabsf(pixelsY)
				&& phase != Detail::kWheelPhaseEnded) {
				fDragging = true;
				fTicker.Stop();
				fLastDelta = 0;
			}
			if (fDragging && !momentum) {
				float limit = (fPages.size() > 0 ? fPages.size() - 1 : 0)
					* _Width();
				float offset = fOffset + pixelsX;
				// resists at the ends
				if (offset < 0 || offset > limit)
					offset = fOffset + pixelsX * 0.35f;
				fOffset = offset;
				if (pixelsX != 0)
					fLastDelta = pixelsX;
				_Place();
			}
			if (fDragging && (momentum || phase == Detail::kWheelPhaseEnded
					|| phase == Detail::kWheelPhaseNone)) {
				fDragging = false;
				float position = fOffset / _Width();
				int32 page = (int32)roundf(position);
				// a flick turns the page even short of half way
				if (fabsf(fLastDelta) > 6)
					page = fLastDelta > 0 ? (int32)ceilf(position)
						: (int32)floorf(position);
				SetPage(page);
			}
			if (fDragging || momentum || fabsf(pixelsX) > fabsf(pixelsY))
				return;
		}
		if (message->what == 'mVpg') {
			float t = (system_time() - fAnimationStart) / (float)Motion::Transition;
			fOffset = fAnimationFrom + (fAnimationTo - fAnimationFrom)
				* Detail::EaseOut(t);
			if (t >= 1) {
				fOffset = fAnimationTo;
				fTicker.Stop();
			}
			_Place();
			return;
		}
		if (message->what == 'mVpc') {
			SetPage(message->GetInt32("be:value", fPage));
			return;
		}
		BView::MessageReceived(message);
	}

	virtual void KeyDown(const char* bytes, int32 numBytes)
	{
		if (numBytes == 1 && (bytes[0] == B_LEFT_ARROW
				|| bytes[0] == B_PAGE_UP)) {
			SetPage(fPage - 1);
			return;
		}
		if (numBytes == 1 && (bytes[0] == B_RIGHT_ARROW
				|| bytes[0] == B_PAGE_DOWN)) {
			SetPage(fPage + 1);
			return;
		}
		BView::KeyDown(bytes, numBytes);
	}

private:
	float _Width() const { return fmaxf(1.0f, Bounds().Width() + 1); }

	void _Place()
	{
		BRect bounds = Bounds();
		float width = _Width();
		for (size_t i = 0; i < fPages.size(); i++) {
			BView* page = fPages[i];
			float left = i * width - fOffset;
			bool visible = left < width && left + width > 0;
			if (visible) {
				if (page->Frame().Width() != bounds.Width()
					|| page->Frame().Height() != bounds.Height())
					page->ResizeTo(bounds.Width(), bounds.Height());
				page->MoveTo(roundf(left), 0);
				if (page->IsHidden(page))
					page->Show();
			} else if (!page->IsHidden(page))
				page->Hide();
		}
	}

	void _SettleOn(int32 page, bool animated)
	{
		bool changed = page != fPage;
		fPage = page;
		float target = page * _Width();
		if (!animated || Window() == NULL || ReduceMotion()) {
			fOffset = target;
			fTicker.Stop();
			_Place();
		} else {
			fAnimationFrom = fOffset;
			fAnimationTo = target;
			fAnimationStart = system_time();
			fTicker.Start(this, 'mVpg');
		}
		_UpdateControl();
		if (changed && fMessage != NULL) {
			BMessage message(*fMessage);
			message.AddInt32("be:value", fPage);
			message.AddPointer("source", this);
			BMessenger target = fTarget.IsValid() ? fTarget
				: BMessenger(Window());
			target.SendMessage(&message);
		}
	}

	void _UpdateControl()
	{
		if (fControl == NULL)
			return;
		if (fControl->PageCount() != (int32)fPages.size())
			fControl->SetPageCount(fPages.size());
		fControl->SetValue(fPage);
	}

	BMessage* fMessage;
	BMessenger fTarget;
	std::vector<BView*> fPages;
	int32 fPage;
	float fOffset;
	bool fDragging;
	float fLastDelta;
	float fAnimationFrom = 0;
	float fAnimationTo = 0;
	bigtime_t fAnimationStart = 0;
	Detail::Ticker fTicker;
	PageControl* fControl;
};


// #pragma mark - PickerView (version 5)

// One scrolling column per component. The centre row shows the current
// selection. A finger spins the
// wheel under it and it settles on a row; a tap above or below the band
// turns that row in; the mouse wheel and the arrow keys step it. The
// message goes with "component" and "row" each time a wheel settles on
// another row.
class PickerView : public Detail::InteractiveControl {
public:
	PickerView(const char* name, BMessage* message)
		:
		InteractiveControl(name, NULL, message, B_WILL_DRAW | B_NAVIGABLE
			| B_FULL_UPDATE_ON_RESIZE),
		fFocusComponent(0),
		fSpinning(-1),
		fVisibleRows(5)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	// Returns the new component's index. weight shares the width out.
	int32 AddComponent(float weight = 1, alignment align = B_ALIGN_CENTER)
	{
		Component component;
		component.weight = fmaxf(0.1f, weight);
		component.align = align;
		fComponents.push_back(component);
		InvalidateLayout();
		Invalidate();
		return (int32)fComponents.size() - 1;
	}

	int32 CountComponents() const { return (int32)fComponents.size(); }

	void RemoveAllComponents()
	{
		fComponents.clear();
		fFocusComponent = 0;
		fTicker.Stop();
		InvalidateLayout();
		Invalidate();
	}

	void AddRow(int32 component, const char* text)
	{
		if (!_Valid(component))
			return;
		fComponents[component].rows.push_back(text != NULL ? text : "");
		Invalidate();
	}

	// Replaces the rows; the selection stays where it was, or as near.
	void SetRows(int32 component, const std::vector<BString>& rows)
	{
		if (!_Valid(component))
			return;
		Component& wheel = fComponents[component];
		wheel.rows = rows;
		int32 last = std::max((int32)0, (int32)rows.size() - 1);
		if (wheel.selected > last)
			wheel.selected = last;
		wheel.offset = wheel.selected * _RowHeight();
		Invalidate();
	}

	void RemoveAllRows(int32 component)
	{
		SetRows(component, std::vector<BString>());
	}

	int32 CountRows(int32 component) const
	{
		return _Valid(component) ? (int32)fComponents[component].rows.size()
			: 0;
	}

	const char* RowAt(int32 component, int32 row) const
	{
		if (!_Valid(component) || row < 0
			|| row >= (int32)fComponents[component].rows.size())
			return NULL;
		return fComponents[component].rows[row].String();
	}

	// Rows that are there but can't be chosen (a 31st of February): a wheel
	// stopping on one goes back to the nearest one enabled.
	void SetRowEnabled(int32 component, int32 row, bool enabled)
	{
		if (!_Valid(component) || row < 0)
			return;
		std::vector<bool>& disabled = fComponents[component].disabled;
		if ((int32)disabled.size() <= row)
			disabled.resize(row + 1, false);
		disabled[row] = !enabled;
		Invalidate();
	}

	bool IsRowEnabled(int32 component, int32 row) const
	{
		if (!_Valid(component))
			return false;
		const std::vector<bool>& disabled = fComponents[component].disabled;
		return row >= (int32)disabled.size() || !disabled[row];
	}

	void SelectRow(int32 component, int32 row, bool animated = false)
	{
		if (!_Valid(component))
			return;
		Component& wheel = fComponents[component];
		row = std::max((int32)0, std::min((int32)wheel.rows.size() - 1, row));
		if (row < 0)
			return;
		wheel.selected = row;
		if (animated && Window() != NULL)
			_AnimateTo(component, row * _RowHeight());
		else {
			wheel.offset = row * _RowHeight();
			Invalidate();
		}
	}

	int32 SelectedRow(int32 component) const
	{
		return _Valid(component) ? fComponents[component].selected : -1;
	}

	// How many rows show; 5 by default (odd numbers keep the band central).
	void SetVisibleRows(int32 rows)
	{
		fVisibleRows = std::max((int32)3, rows | 1);
		InvalidateLayout();
	}

	virtual BSize MinSize()
	{
		float width = 0;
		BFont font;
		GetFont(&font);
		for (size_t i = 0; i < fComponents.size(); i++) {
			float widest = TargetSize();
			for (size_t r = 0; r < fComponents[i].rows.size(); r++) {
				widest = fmaxf(widest, font.StringWidth(
					fComponents[i].rows[r].String()) + TargetSize() * 0.6f);
			}
			width += widest;
		}
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(width + _Frame() * 2, _RowHeight() * fVisibleRows
				+ _Frame() * 2));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, MinSize().height));
	}

	virtual void AttachedToWindow()
	{
		BControl::AttachedToWindow();
		BFont font(be_plain_font);
		font.SetSize(ceilf(be_plain_font->Size() * 1.45f));
		font.SetFace(B_BOLD_FACE);
		SetFont(&font);
		for (size_t i = 0; i < fComponents.size(); i++)
			fComponents[i].offset = fComponents[i].selected * _RowHeight();
	}

	virtual void Draw(BRect update)
	{
		BRect bounds = Bounds();
		float frame = _Frame();
		const Skin& skin = CurrentSkin();
		SetHighColor(skin.pageBottom);
		FillRoundRect(bounds, frame, frame);
		float rowHeight = _RowHeight();
		float middle = floorf((bounds.top + bounds.bottom) / 2);
		for (int32 i = 0; i < (int32)fComponents.size(); i++) {
			BRect wheel = _WheelFrame(i);
			_DrawWheel(i, wheel, middle, rowHeight);
		}
	}

	virtual void MouseDown(BPoint where)
	{
		if (!IsEnabled())
			return;
		MakeFocus(true);
		int32 component = _ComponentAt(where);
		if (component < 0)
			return;
		if (fFocusComponent != component) {
			fFocusComponent = component;
			Invalidate();
		}
		fMouseComponent = component;
		fMouseStart = where;
		fMouseOffset = fComponents[component].offset;
		fMouseDragged = false;
		fTicker.Stop();
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS
			| B_NO_POINTER_HISTORY);
	}

	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
	{
		if (fMouseComponent < 0)
			return;
		if (fabsf(where.y - fMouseStart.y) > 4)
			fMouseDragged = true;
		if (fMouseDragged) {
			fComponents[fMouseComponent].offset = _Clamp(fMouseComponent,
				fMouseOffset - (where.y - fMouseStart.y), true);
			Invalidate(_WheelFrame(fMouseComponent));
		}
	}

	virtual void MouseUp(BPoint where)
	{
		int32 component = fMouseComponent;
		fMouseComponent = -1;
		if (component < 0)
			return;
		if (fMouseDragged) {
			_Settle(component);
			return;
		}
		// a tap on a row above or below the band turns it in
		float middle = (Bounds().top + Bounds().bottom) / 2;
		int32 steps = (int32)roundf((where.y - middle) / _RowHeight());
		if (steps != 0)
			_SettleOn(component, fComponents[component].selected + steps);
	}

	virtual void MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case B_MOUSE_WHEEL_CHANGED:
			{
				if (!IsEnabled())
					return;
				float pixels;
				if (message->FindFloat("be:wheel_pixel_delta_y", &pixels)
						== B_OK) {
					int32 phase = message->GetInt32("be:wheel_phase",
						Detail::kWheelPhaseNone);
					if (fSpinning < 0) {
						BPoint where;
						uint32 buttons;
						GetMouse(&where, &buttons, false);
						fSpinning = _ComponentAt(where);
						fTicker.Stop();
						if (fSpinning < 0)
							return;
						fFocusComponent = fSpinning;
					}
					Component& wheel = fComponents[fSpinning];
					wheel.offset = _Clamp(fSpinning, wheel.offset + pixels,
						true);
					Invalidate(_WheelFrame(fSpinning));
					if (phase == Detail::kWheelPhaseEnded
						|| phase == Detail::kWheelPhaseNone) {
						int32 component = fSpinning;
						fSpinning = -1;
						_Settle(component);
					}
					return;
				}
				float steps = message->GetFloat("be:wheel_delta_y", 0);
				if (steps == 0)
					return;
				BPoint where;
				uint32 buttons;
				GetMouse(&where, &buttons, false);
				int32 component = _ComponentAt(where);
				if (component >= 0) {
					_SettleOn(component, fComponents[component].selected
						+ (int32)steps);
				}
				return;
			}
			case 'mVpk':
			{
				bigtime_t now = system_time();
				bool running = false;
				for (size_t i = 0; i < fComponents.size(); i++) {
					Component& wheel = fComponents[i];
					if (wheel.animationStart == 0)
						continue;
					float t = (now - wheel.animationStart) / (float)Motion::Settle;
					wheel.offset = wheel.animationFrom + (wheel.animationTo
						- wheel.animationFrom) * Detail::EaseOut(t);
					if (t >= 1) {
						wheel.offset = wheel.animationTo;
						wheel.animationStart = 0;
					} else
						running = true;
				}
				if (!running)
					fTicker.Stop();
				Invalidate();
				return;
			}
		}
		BControl::MessageReceived(message);
	}

	virtual void KeyDown(const char* bytes, int32 numBytes)
	{
		if (!IsEnabled())
			return;
		if (numBytes == 1 && _Valid(fFocusComponent)) {
			switch (bytes[0]) {
				case B_UP_ARROW:
					_SettleOn(fFocusComponent,
						fComponents[fFocusComponent].selected - 1);
					return;
				case B_DOWN_ARROW:
					_SettleOn(fFocusComponent,
						fComponents[fFocusComponent].selected + 1);
					return;
				case B_LEFT_ARROW:
					if (fFocusComponent > 0) {
						fFocusComponent--;
						Invalidate();
					}
					return;
				case B_RIGHT_ARROW:
					if (fFocusComponent + 1 < (int32)fComponents.size()) {
						fFocusComponent++;
						Invalidate();
					}
					return;
			}
		}
		BControl::KeyDown(bytes, numBytes);
	}

	virtual void DetachedFromWindow()
	{
		fTicker.Stop();
		BControl::DetachedFromWindow();
	}

protected:
	// Called when a wheel settles on another row, before the message goes:
	// a DatePicker fixes up the other wheels here.
	virtual void RowSelected(int32 component, int32 row) {}

private:
	struct Component {
		std::vector<BString> rows;
		std::vector<bool> disabled;
		int32 selected = 0;
		float offset = 0;
		float weight = 1;
		alignment align = B_ALIGN_CENTER;
		float animationFrom = 0;
		float animationTo = 0;
		bigtime_t animationStart = 0;
	};

	bool _Valid(int32 component) const
	{
		return component >= 0 && component < (int32)fComponents.size();
	}

	float _RowHeight() const { return ceilf(be_plain_font->Size() * 3.0f); }
	float _Frame() const { return ceilf(be_plain_font->Size() * 0.7f); }

	BRect _WheelFrame(int32 component) const
	{
		BRect bounds = Bounds().InsetByCopy(_Frame(), _Frame() * 0.6f);
		float total = 0;
		for (size_t i = 0; i < fComponents.size(); i++)
			total += fComponents[i].weight;
		float gap = 3;
		float width = bounds.Width() + 1 - gap * (fComponents.size() - 1);
		float left = bounds.left;
		for (int32 i = 0; i < component; i++)
			left += floorf(width * fComponents[i].weight / total) + gap;
		float right = component == (int32)fComponents.size() - 1
			? bounds.right
			: left + floorf(width * fComponents[component].weight / total) - 1;
		if (Detail::IsRightToLeft()) {
			// the first component on the right
			float mirroredLeft = bounds.left + bounds.right - right;
			right = bounds.left + bounds.right - left;
			left = mirroredLeft;
		}
		return BRect(left, bounds.top, right, bounds.bottom);
	}

	int32 _ComponentAt(BPoint where) const
	{
		for (int32 i = 0; i < (int32)fComponents.size(); i++) {
			BRect wheel = _WheelFrame(i);
			if (where.x >= wheel.left - 2 && where.x <= wheel.right + 2)
				return i;
		}
		return -1;
	}

	float _Clamp(int32 component, float offset, bool elastic) const
	{
		float last = std::max((int32)0,
			(int32)fComponents[component].rows.size() - 1) * _RowHeight();
		if (offset < 0)
			return elastic ? offset * 0.4f : 0;
		if (offset > last)
			return elastic ? last + (offset - last) * 0.4f : last;
		return offset;
	}

	void _DrawWheel(int32 index, BRect wheel, float middle, float rowHeight)
	{
		const Component& component = fComponents[index];
		const Skin& skin = CurrentSkin();
		BRect selection(wheel.left, middle - rowHeight / 2,
			wheel.right, middle + rowHeight / 2);
		float corner = fminf(Metrics::MediumRadius(), rowHeight / 3);
		rgb_color accent = skin.displayActive;
		CurrentTint(&accent);
		bool focused = index == fFocusComponent && IsEnabled() && Detail::Focused(this);
		float inset = focused ? 2 : 1;
		SetHighColor(focused ? accent : MixColors(skin.pageBottom, accent, 0.5f));
		FillRoundRect(selection, corner, corner);
		SetHighColor(MixColors(skin.fieldBackground, accent,
			focused ? 0.14f : 0.06f));
		FillRoundRect(selection.InsetByCopy(inset, inset), corner - inset,
			corner - inset);

		PushState();
		BRegion clip(wheel);
		ConstrainClippingRegion(&clip);
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		font_height metrics;
		GetFontHeight(&metrics);
		float radius = (wheel.Height() + 1) / 2;
		float first = floorf((component.offset - radius) / rowHeight) - 1;
		float last = ceilf((component.offset + radius) / rowHeight) + 1;
		for (int32 row = std::max((int32)0, (int32)first);
				row <= last && row < (int32)component.rows.size(); row++) {
			float distance = row * rowHeight - component.offset;
			float y = middle + distance;
			if (fabsf(distance) + (metrics.ascent + metrics.descent) / 2 > radius)
				continue;
			rgb_color color = skin.fieldText;
			float fade = fmaxf(0.55f, 1 - fabsf(distance) / radius);
			color.alpha = IsEnabled() && IsRowEnabled(index, row) ? (uint8)(255 * fade) : 80;
			SetHighColor(color);
			const char* text = component.rows[row].String();
			float width = StringWidth(text);
			float inset = ceilf(be_plain_font->Size() * 0.6f);
			float x;
			if (component.align == B_ALIGN_LEFT)
				x = wheel.left + inset;
			else if (component.align == B_ALIGN_RIGHT)
				x = wheel.right - inset - width;
			else
				x = floorf((wheel.left + wheel.right - width) / 2);
			DrawString(text, BPoint(x, roundf(y + (metrics.ascent
				- metrics.descent) / 2)));
		}
		PopState();
	}

	void _AnimateTo(int32 component, float offset)
	{
		Component& wheel = fComponents[component];
		if (ReduceMotion()) {
			wheel.animationStart = 0;
			wheel.offset = offset;
			Invalidate();
			return;
		}
		wheel.animationFrom = wheel.offset;
		wheel.animationTo = offset;
		wheel.animationStart = system_time();
		if (!fTicker.IsRunning())
			fTicker.Start(this, 'mVpk');
	}

	void _Settle(int32 component)
	{
		Component& wheel = fComponents[component];
		_SettleOn(component, (int32)roundf(_Clamp(component, wheel.offset,
			false) / _RowHeight()));
	}

	void _SettleOn(int32 component, int32 row)
	{
		Component& wheel = fComponents[component];
		if (wheel.rows.empty())
			return;
		row = std::max((int32)0, std::min((int32)wheel.rows.size() - 1, row));
		// a disabled row: the nearest enabled one
		if (!IsRowEnabled(component, row)) {
			for (int32 distance = 1; distance < (int32)wheel.rows.size();
					distance++) {
				if (row - distance >= 0
					&& IsRowEnabled(component, row - distance)) {
					row -= distance;
					break;
				}
				if (row + distance < (int32)wheel.rows.size()
					&& IsRowEnabled(component, row + distance)) {
					row += distance;
					break;
				}
			}
		}
		bool changed = row != wheel.selected;
		wheel.selected = row;
		_AnimateTo(component, row * _RowHeight());
		if (changed) {
			RowSelected(component, row);
			if (Message() != NULL) {
				BMessage message(*Message());
				message.AddInt32("component", component);
				message.AddInt32("row", row);
				Invoke(&message);
			}
		}
	}

	std::vector<Component> fComponents;
	int32 fFocusComponent;
	int32 fSpinning;
	int32 fVisibleRows;
	int32 fMouseComponent = -1;
	BPoint fMouseStart;
	float fMouseOffset = 0;
	bool fMouseDragged = false;
	Detail::Ticker fTicker;

	virtual BRect FeedbackBounds(BPoint point)
	{
		int32 index = _ComponentAt(point);
		if (index < 0)
			return BRect();
		BRect r = _WheelFrame(index);
		float middle = floorf((r.top + r.bottom) / 2);
		r.top = middle + (roundf((point.y - middle) / _RowHeight()) - 0.5f)
			* _RowHeight();
		r.bottom = r.top + _RowHeight() - 1;
		return r.InsetByCopy(2, 1) & Bounds();
	}
};


// #pragma mark - DatePicker (version 5)

enum DatePickerMode {
	B_DATE_PICKER_DATE,			// month, day, year (in the locale's order)
	B_DATE_PICKER_TIME,			// hour, minute (and AM/PM on a 12-hour clock)
	B_DATE_PICKER_DATE_AND_TIME,	// day, hour, minute
	B_DATE_PICKER_COUNTDOWN		// hours and minutes of a duration
};


// Wheels for a date, a time or a duration (UIDatePicker). The value is a
// time_t in local time (Time()), or seconds for a countdown (Duration()).
// The message goes with "be:value" (the time_t or the seconds) when the
// wheels settle on another value. Limits keep the days and times outside
// them out of reach; the minute wheel can go in steps (5, 15).
class DatePicker : public PickerView {
public:
	DatePicker(const char* name, BMessage* message,
		DatePickerMode mode = B_DATE_PICKER_DATE)
		:
		PickerView(name, NULL),
		fMode(mode),
		fMinuteInterval(1),
		fMinimum(0),
		fMaximum(0),
		f24Hour(true),
		fDayCount(0)
	{
		fMessage = message;
		BFormattingConventions conventions;
		if (BLocale::Default()->GetFormattingConventions(&conventions) == B_OK)
			f24Hour = conventions.Use24HourClock();
		fTime = time(NULL);
		_Build();
	}

	virtual ~DatePicker()
	{
		delete fMessage;
	}

	void SetMode(DatePickerMode mode)
	{
		fMode = mode;
		_Build();
	}

	DatePickerMode Mode() const { return fMode; }

	void SetTime(time_t value)
	{
		fTime = _Limit(value);
		_ShowValue(false);
	}

	time_t Time() const { return fTime; }

	void SetDuration(int32 seconds)
	{
		fDuration = std::max((int32)0, std::min(seconds, 24 * 3600 - 60));
		_ShowValue(false);
	}

	int32 Duration() const { return fDuration; }

	// 0 for no limit.
	void SetLimits(time_t minimum, time_t maximum)
	{
		fMinimum = minimum;
		fMaximum = maximum;
		_Build();
	}

	void SetMinuteInterval(int32 minutes)
	{
		if (minutes < 1 || 60 % minutes != 0)
			minutes = 1;
		fMinuteInterval = minutes;
		_Build();
	}

	void Use24HourClock(bool use)
	{
		f24Hour = use;
		_Build();
	}

protected:
	virtual void RowSelected(int32 component, int32 row)
	{
		_ReadWheels();
		if (fMode == B_DATE_PICKER_DATE) {
			// February has no 30th: the day wheel shows what this month has
			_UpdateDays();
		}
		time_t limited = _Limit(fTime);
		if (limited != fTime) {
			fTime = limited;
			_ShowValue(true);
		}
		if (fMessage != NULL) {
			BMessage message(*fMessage);
			if (fMode == B_DATE_PICKER_COUNTDOWN)
				message.AddInt32("be:value", fDuration);
			else
				message.AddInt64("be:value", (int64)fTime);
			Invoke(&message);
		}
	}

private:
	// what each wheel holds
	enum Field { kMonth, kDay, kYear, kDayOfYear, kHour, kMinute, kHalf,
		kHours, kMinutes };

	void _Build()
	{
		RemoveAllComponents();
		fFields.clear();
		BDateFormat format;
		switch (fMode) {
			case B_DATE_PICKER_DATE:
			{
				// the locale's order of month, day and year
				BDateElement* elements = NULL;
				int count = 0;
				std::vector<Field> order;
				if (format.GetFields(elements, count, B_SHORT_DATE_FORMAT)
						== B_OK) {
					for (int i = 0; i < count; i++) {
						if (elements[i] == B_DATE_ELEMENT_MONTH)
							order.push_back(kMonth);
						else if (elements[i] == B_DATE_ELEMENT_DAY)
							order.push_back(kDay);
						else if (elements[i] == B_DATE_ELEMENT_YEAR)
							order.push_back(kYear);
					}
					free(elements);
				}
				if (order.size() != 3) {
					order.clear();
					order.push_back(kMonth);
					order.push_back(kDay);
					order.push_back(kYear);
				}
				for (size_t i = 0; i < order.size(); i++)
					_AddField(order[i]);
				break;
			}
			case B_DATE_PICKER_TIME:
				_AddField(kHour);
				_AddField(kMinute);
				if (!f24Hour)
					_AddField(kHalf);
				break;
			case B_DATE_PICKER_DATE_AND_TIME:
				_AddField(kDayOfYear);
				_AddField(kHour);
				_AddField(kMinute);
				if (!f24Hour)
					_AddField(kHalf);
				break;
			case B_DATE_PICKER_COUNTDOWN:
				_AddField(kHours);
				_AddField(kMinutes);
				break;
		}
		_ShowValue(false);
	}

	void _AddField(Field field)
	{
		std::vector<BString> rows;
		BDateFormat format;
		float weight = 1;
		alignment align = B_ALIGN_CENTER;
		BString text;
		switch (field) {
			case kMonth:
				for (int month = 1; month <= 12; month++) {
					text.Truncate(0);
					if (format.GetMonthName(month, text, B_FULL_DATE_FORMAT)
							!= B_OK)
						text.SetToFormat("%d", month);
					rows.push_back(text);
				}
				weight = 2.2f;
				align = B_ALIGN_LEFT;
				break;
			case kDay:
				for (int day = 1; day <= 31; day++) {
					text.SetToFormat("%d", day);
					rows.push_back(text);
				}
				break;
			case kYear:
			{
				int32 first = _Year(fMinimum != 0 ? fMinimum : 0, 1900);
				int32 last = _Year(fMaximum != 0 ? fMaximum : 0, 2100);
				fFirstYear = first;
				for (int32 year = first; year <= last; year++) {
					text.SetToFormat("%" B_PRId32, year);
					rows.push_back(text);
				}
				weight = 1.4f;
				break;
			}
			case kDayOfYear:
			{
				// a year of days around today: "Wed 4 Dec", "Today"
				fDayCount = 0;
				time_t today = _StartOfDay(time(NULL));
				fFirstDay = today - 182 * 86400;
				if (fMinimum != 0 && _StartOfDay(fMinimum) > fFirstDay)
					fFirstDay = _StartOfDay(fMinimum);
				time_t lastDay = today + 182 * 86400;
				if (fMaximum != 0 && _StartOfDay(fMaximum) < lastDay)
					lastDay = _StartOfDay(fMaximum);
				for (time_t day = fFirstDay; day <= lastDay;
						day = _AddDays(day, 1)) {
					if (day == today)
						text = Detail::KitString("Today");
					else {
						BDateFormat dates;
						dates.Format(text, day, B_MEDIUM_DATE_FORMAT);
					}
					rows.push_back(text);
					fDayCount++;
				}
				weight = 2.6f;
				align = B_ALIGN_RIGHT;
				break;
			}
			case kHour:
				for (int hour = 0; hour < 24; hour++) {
					if (f24Hour)
						text.SetToFormat("%02d", hour);
					else if (hour < 12)
						text.SetToFormat("%d", hour == 0 ? 12 : hour);
					else
						break;
					rows.push_back(text);
				}
				align = B_ALIGN_RIGHT;
				break;
			case kMinute:
				for (int minute = 0; minute < 60; minute += fMinuteInterval) {
					text.SetToFormat("%02d", minute);
					rows.push_back(text);
				}
				align = B_ALIGN_LEFT;
				break;
			case kHalf:
				rows.push_back(Detail::KitString("AM"));
				rows.push_back(Detail::KitString("PM"));
				break;
			case kHours:
				for (int hours = 0; hours < 24; hours++) {
					text.SetToFormat(Detail::KitString("%d hours"), hours);
					rows.push_back(text);
				}
				weight = 1.4f;
				break;
			case kMinutes:
				for (int minutes = 0; minutes < 60; minutes += fMinuteInterval) {
					text.SetToFormat(Detail::KitString("%d min"), minutes);
					rows.push_back(text);
				}
				weight = 1.4f;
				break;
		}
		int32 component = AddComponent(weight, align);
		SetRows(component, rows);
		fFields.push_back(field);
	}

	static int32 _Year(time_t value, int32 fallback)
	{
		if (value == 0)
			return fallback;
		struct tm parts;
		localtime_r(&value, &parts);
		return parts.tm_year + 1900;
	}

	static time_t _StartOfDay(time_t value)
	{
		struct tm parts;
		localtime_r(&value, &parts);
		parts.tm_hour = parts.tm_min = parts.tm_sec = 0;
		parts.tm_isdst = -1;
		return mktime(&parts);
	}

	static time_t _AddDays(time_t value, int32 days)
	{
		struct tm parts;
		localtime_r(&value, &parts);
		parts.tm_mday += days;
		parts.tm_isdst = -1;
		return mktime(&parts);
	}

	time_t _Limit(time_t value) const
	{
		if (fMinimum != 0 && value < fMinimum)
			return fMinimum;
		if (fMaximum != 0 && value > fMaximum)
			return fMaximum;
		return value;
	}

	void _ShowValue(bool animated)
	{
		struct tm parts;
		localtime_r(&fTime, &parts);
		for (int32 i = 0; i < (int32)fFields.size(); i++) {
			int32 row = 0;
			switch (fFields[i]) {
				case kMonth: row = parts.tm_mon; break;
				case kDay: row = parts.tm_mday - 1; break;
				case kYear: row = parts.tm_year + 1900 - fFirstYear; break;
				case kDayOfYear:
				{
					time_t day = _StartOfDay(fTime);
					row = (int32)roundf((day - fFirstDay) / 86400.0f);
					break;
				}
				case kHour:
					row = f24Hour ? parts.tm_hour : parts.tm_hour % 12;
					break;
				case kMinute: row = parts.tm_min / fMinuteInterval; break;
				case kHalf: row = parts.tm_hour >= 12 ? 1 : 0; break;
				case kHours: row = fDuration / 3600; break;
				case kMinutes:
					row = fDuration % 3600 / 60 / fMinuteInterval;
					break;
			}
			SelectRow(i, row, animated);
		}
		if (fMode == B_DATE_PICKER_DATE)
			_UpdateDays();
	}

	void _ReadWheels()
	{
		struct tm parts;
		localtime_r(&fTime, &parts);
		int32 hour12 = parts.tm_hour % 12;
		bool pm = parts.tm_hour >= 12;
		int32 hours = fDuration / 3600, minutes = fDuration % 3600 / 60;
		time_t day = 0;
		for (int32 i = 0; i < (int32)fFields.size(); i++) {
			int32 row = SelectedRow(i);
			switch (fFields[i]) {
				case kMonth: parts.tm_mon = row; break;
				case kDay: parts.tm_mday = row + 1; break;
				case kYear: parts.tm_year = fFirstYear + row - 1900; break;
				case kDayOfYear: day = _AddDays(fFirstDay, row); break;
				case kHour:
					if (f24Hour)
						parts.tm_hour = row;
					else
						hour12 = row;
					break;
				case kMinute: parts.tm_min = row * fMinuteInterval; break;
				case kHalf: pm = row == 1; break;
				case kHours: hours = row; break;
				case kMinutes: minutes = row * fMinuteInterval; break;
			}
		}
		if (!f24Hour)
			parts.tm_hour = hour12 + (pm ? 12 : 0);
		if (day != 0) {
			struct tm date;
			localtime_r(&day, &date);
			parts.tm_year = date.tm_year;
			parts.tm_mon = date.tm_mon;
			parts.tm_mday = date.tm_mday;
		}
		if (fMode == B_DATE_PICKER_DATE) {
			// stay inside the month: the 31st of a 30-day month is the 30th
			int32 days = BDate(parts.tm_year + 1900, parts.tm_mon + 1, 1)
				.DaysInMonth();
			if (parts.tm_mday > days)
				parts.tm_mday = days;
		}
		parts.tm_sec = 0;
		parts.tm_isdst = -1;
		fTime = mktime(&parts);
		fDuration = hours * 3600 + minutes * 60;
	}

	void _UpdateDays()
	{
		struct tm parts;
		localtime_r(&fTime, &parts);
		int32 days = BDate(parts.tm_year + 1900, parts.tm_mon + 1, 1)
			.DaysInMonth();
		for (int32 i = 0; i < (int32)fFields.size(); i++) {
			if (fFields[i] != kDay)
				continue;
			for (int32 day = 0; day < 31; day++)
				SetRowEnabled(i, day, day < days);
			if (SelectedRow(i) >= days)
				SelectRow(i, days - 1, true);
		}
	}

	DatePickerMode fMode;
	int32 fMinuteInterval;
	time_t fMinimum;
	time_t fMaximum;
	bool f24Hour;
	time_t fTime;
	int32 fDuration = 0;
	int32 fFirstYear = 1900;
	time_t fFirstDay = 0;
	int32 fDayCount;
	std::vector<Field> fFields;
	BMessage* fMessage;
};


// #pragma mark - MonthView (version 5)

// A month of days in a grid: the month's
// name with arrows to the months before and after, the days of the week, and
// six weeks of days. Today is marked; a tap selects a day and sends the
// message with "year", "month" (1-12) and "day"; a swipe across turns the
// month. Days can carry a dot (events on them).
class MonthView : public Detail::InteractiveControl {
public:
	MonthView(const char* name, BMessage* message)
		:
		InteractiveControl(name, NULL, message, B_WILL_DRAW | B_NAVIGABLE
			| B_FULL_UPDATE_ON_RESIZE),
		fSwiped(0)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		fSelected = BDate::CurrentDate(B_LOCAL_TIME);
		fShown = BDate(fSelected.Year(), fSelected.Month(), 1);
		BWeekday first = B_WEEKDAY_SUNDAY;
		BDateFormat format;
		if (format.GetStartOfWeek(&first) == B_OK)
			fFirstWeekday = first;
		else
			fFirstWeekday = B_WEEKDAY_SUNDAY;
	}

	void SetDate(const BDate& date)
	{
		if (!date.IsValid())
			return;
		fSelected = date;
		ShowMonth(date.Year(), date.Month());
	}

	BDate Date() const { return fSelected; }

	void ShowMonth(int32 year, int32 month)
	{
		fShown = BDate(year, month, 1);
		Invalidate();
	}

	int32 ShownYear() const { return fShown.Year(); }
	int32 ShownMonth() const { return fShown.Month(); }

	// A dot under the day.
	void SetMarked(const BDate& date, bool marked)
	{
		int32 key = _Key(date);
		std::vector<int32>::iterator found = std::find(fMarked.begin(),
			fMarked.end(), key);
		if (marked && found == fMarked.end())
			fMarked.push_back(key);
		else if (!marked && found != fMarked.end())
			fMarked.erase(found);
		Invalidate();
	}

	void ClearMarks() { fMarked.clear(); Invalidate(); }

	virtual BSize MinSize()
	{
		float cell = ceilf(TargetSize() * 0.85f);
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(cell * 7, _HeaderHeight() + cell * 6));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
	}

	virtual void Draw(BRect update)
	{
		BRect bounds = Bounds();
		rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		SetHighColor(panel);
		FillRect(update);
		float size = be_plain_font->Size();
		float header = _HeaderHeight();

		// the month and the arrows
		BRect title(bounds.left, bounds.top, bounds.right,
			bounds.top + header * 0.6f);
		BDateFormat format;
		BString month, label;
		format.GetMonthName(fShown.Month(), month, B_FULL_DATE_FORMAT);
		label.SetToFormat("%s %" B_PRId32, month.String(), fShown.Year());
		BFont bold(be_bold_font);
		bold.SetSize(ceilf(size * 1.3f));
		SetFont(&bold);
		DrawCentered(this, label.String(), title, text,
			Detail::MakeColor(0, 0, 0, 0));
		float glyph = ceilf(size * 1.6f);
		float y = (title.top + title.bottom) / 2;
		BRect left(title.left + size, y - glyph / 2, title.left + size + glyph,
			y + glyph / 2);
		BRect right(title.right - size - glyph, y - glyph / 2, title.right - size,
			y + glyph / 2);
		bool rtl = Detail::IsRightToLeft();
		DrawGlyph(this, B_GLYPH_BACK, rtl ? right : left, text);
		DrawGlyph(this, B_GLYPH_CHEVRON, rtl ? left : right, text);

		// the days of the week
		BFont small(be_plain_font);
		small.SetSize(ceilf(size * 0.85f));
		SetFont(&small);
		float cellWidth = (bounds.Width() + 1) / 7;
		rgb_color secondary = MixColors(panel, text, 0.55f);
		for (int32 column = 0; column < 7; column++) {
			int32 weekday = _WeekdayOfColumn(column);
			BString name;
			format.GetDayName(weekday, name, B_SHORT_DATE_FORMAT);
			BRect cell(_ColumnLeft(column, cellWidth), title.bottom,
				_ColumnLeft(column, cellWidth) + cellWidth - 1,
				bounds.top + header - 1);
			DrawCentered(this, name.String(), cell, secondary,
				Detail::MakeColor(0, 0, 0, 0));
		}
		SetHighColor(MixColors(panel, text, 0.2f));
		StrokeLine(BPoint(bounds.left, bounds.top + header - 1),
			BPoint(bounds.right, bounds.top + header - 1));

		// the days
		BFont plain(be_plain_font);
		plain.SetSize(ceilf(size * 1.15f));
		BDate today = BDate::CurrentDate(B_LOCAL_TIME);
		int32 lead = _LeadingDays();
		int32 days = fShown.DaysInMonth();
		float cellHeight = (bounds.bottom - bounds.top - header + 1) / 6;
		for (int32 index = 0; index < 42; index++) {
			int32 day = index - lead + 1;
			BDate date = _DateOfIndex(index);
			BRect cell = _Cell(index, cellWidth, cellHeight, header);
			if (!cell.Intersects(update))
				continue;
			bool inMonth = day >= 1 && day <= days;
			bool selected = date == fSelected;
			bool isToday = date == today;
			rgb_color color = inMonth ? text : MixColors(panel, text, 0.35f);
			float radius = fminf(cell.Width(), cell.Height()) * 0.42f;
			BPoint center((cell.left + cell.right) / 2,
				(cell.top + cell.bottom) / 2);
			if (selected) {
				rgb_color top = CurrentSkin().fillTop;
				rgb_color bottom = CurrentSkin().fillBottom;
				Detail::TintColors(top, bottom);
				if (Detail::Focused(this)) {
					SetHighColor(text);
					FillEllipse(center, radius + 2, radius + 2);
					SetHighColor(panel);
					FillEllipse(center, radius + 1, radius + 1);
				}
				SetHighColor(bottom);
				FillEllipse(center, radius, radius);
				color = Detail::ActiveText();
			} else if (isToday) {
				SetHighColor(Detail::MakeColor(220, 50, 40));
				SetPenSize(fmaxf(1.0f, roundf(size * 0.12f)));
				StrokeEllipse(center, radius, radius);
				SetPenSize(1);
			}
			SetFont(isToday || selected ? &bold : &plain);
			if (isToday || selected) {
				BFont emphasis(be_bold_font);
				emphasis.SetSize(plain.Size());
				SetFont(&emphasis);
			}
			BString number;
			number.SetToFormat("%" B_PRId32, date.Day());
			DrawCentered(this, number.String(), cell, color,
				Detail::MakeColor(0, 0, 0, 0));
			if (std::find(fMarked.begin(), fMarked.end(), _Key(date))
					!= fMarked.end()) {
				SetHighColor(selected ? color : CurrentSkin().displaySecondary);
				FillEllipse(BPoint(center.x, center.y + radius * 0.72f),
					size * 0.16f, size * 0.16f);
			}
		}
	}

	virtual void MouseUp(BPoint where)
	{
		if (!IsEnabled())
			return;
		BRect bounds = Bounds();
		float header = _HeaderHeight();
		if (where.y < bounds.top + header * 0.6f) {
			if (where.x < bounds.left + bounds.Width() / 4)
				_Turn(Detail::IsRightToLeft() ? 1 : -1);
			else if (where.x > bounds.right - bounds.Width() / 4)
				_Turn(Detail::IsRightToLeft() ? -1 : 1);
			return;
		}
		if (where.y < bounds.top + header)
			return;
		float cellWidth = (bounds.Width() + 1) / 7;
		float cellHeight = (bounds.bottom - bounds.top - header + 1) / 6;
		for (int32 index = 0; index < 42; index++) {
			if (_Cell(index, cellWidth, cellHeight, header).Contains(where)) {
				_Select(_DateOfIndex(index));
				return;
			}
		}
	}

	virtual void MessageReceived(BMessage* message)
	{
		float pixelsX, pixelsY;
		if (message->what == B_MOUSE_WHEEL_CHANGED
			&& message->FindFloat("be:wheel_pixel_delta_x", &pixelsX) == B_OK
			&& message->FindFloat("be:wheel_pixel_delta_y", &pixelsY) == B_OK) {
			int32 phase = message->GetInt32("be:wheel_phase",
				Detail::kWheelPhaseNone);
			if (phase == Detail::kWheelPhaseBegan) {
				fSwiped = 0;
				fTurned = false;
			}
			fSwiped += pixelsX;
			if (!fTurned && fabsf(fSwiped) > TargetSize()) {
				int32 direction = fSwiped > 0 ? 1 : -1;
				_Turn(Detail::IsRightToLeft() ? -direction : direction);
				fTurned = true;
			}
			if (phase == Detail::kWheelPhaseEnded) {
				fSwiped = 0;
				fTurned = false;
			}
			if (pixelsX != 0 || fabsf(pixelsY) < 0.5f)
				return;
		} else if (message->what == B_MOUSE_WHEEL_CHANGED) {
			float steps = message->GetFloat("be:wheel_delta_y", 0);
			if (steps != 0) {
				_Turn(steps > 0 ? 1 : -1);
				return;
			}
		}
		BControl::MessageReceived(message);
	}

	virtual void KeyDown(const char* bytes, int32 numBytes)
	{
		if (!IsEnabled())
			return;
		if (numBytes == 1) {
			BDate date = fSelected;
			switch (bytes[0]) {
				case B_LEFT_ARROW: date.AddDays(Detail::IsRightToLeft() ? 1 : -1); break;
				case B_RIGHT_ARROW: date.AddDays(Detail::IsRightToLeft() ? -1 : 1); break;
				case B_UP_ARROW: date.AddDays(-7); break;
				case B_DOWN_ARROW: date.AddDays(7); break;
				case B_PAGE_UP: _Turn(-1); return;
				case B_PAGE_DOWN: _Turn(1); return;
				default:
					BControl::KeyDown(bytes, numBytes);
					return;
			}
			_Select(date);
			return;
		}
		BControl::KeyDown(bytes, numBytes);
	}

private:
	static int32 _Key(const BDate& date)
	{
		return date.Year() * 10000 + date.Month() * 100 + date.Day();
	}

	float _HeaderHeight() const
	{
		return ceilf(be_plain_font->Size() * 4.4f);
	}

	int32 _WeekdayOfColumn(int32 column) const
	{
		return (fFirstWeekday - 1 + column) % 7 + 1;
	}

	float _ColumnLeft(int32 column, float cellWidth) const
	{
		if (Detail::IsRightToLeft())
			column = 6 - column;
		return floorf(Bounds().left + column * cellWidth);
	}

	BRect _Cell(int32 index, float cellWidth, float cellHeight,
		float header) const
	{
		float left = _ColumnLeft(index % 7, cellWidth);
		float top = floorf(Bounds().top + header + (index / 7) * cellHeight);
		return BRect(left, top, left + ceilf(cellWidth) - 1,
			top + ceilf(cellHeight) - 1);
	}

	int32 _LeadingDays() const
	{
		// DayOfWeek(): 1 Monday ... 7 Sunday, as BWeekday
		return (fShown.DayOfWeek() - fFirstWeekday + 7) % 7;
	}

	BDate _DateOfIndex(int32 index) const
	{
		BDate date = fShown;
		date.AddDays(index - _LeadingDays());
		return date;
	}

	void _Turn(int32 months)
	{
		fShown.AddMonths(months);
		Invalidate();
	}

	void _Select(const BDate& date)
	{
		fSelected = date;
		if (date.Month() != fShown.Month() || date.Year() != fShown.Year())
			fShown = BDate(date.Year(), date.Month(), 1);
		Invalidate();
		if (Message() != NULL) {
			BMessage message(*Message());
			message.AddInt32("year", date.Year());
			message.AddInt32("month", date.Month());
			message.AddInt32("day", date.Day());
			Invoke(&message);
		}
	}

	BDate fSelected;
	BDate fShown;
	int32 fFirstWeekday;
	std::vector<int32> fMarked;
	float fSwiped;
	bool fTurned = false;

	virtual BRect FeedbackBounds(BPoint point)
	{
		BRect bounds = Bounds();
		float header = _HeaderHeight();
		if (point.y < bounds.top + header) {
			bounds.bottom = bounds.top + header * 0.6f;
			if (point.x < bounds.Width() / 4)
				bounds.right = bounds.Width() / 4;
			else if (point.x > bounds.Width() * 0.75f)
				bounds.left = bounds.Width() * 0.75f;
			else
				return BRect();
			return bounds.Contains(point) ? bounds : BRect();
		}
		for (int32 i = 0; i < 42; i++) {
			BRect cell = _Cell(i, (bounds.Width() + 1) / 7,
				(bounds.Height() - header + 1) / 6, header);
			if (cell.Contains(point))
				return cell;
		}
		return BRect();
	}
};


// #pragma mark - ScrollView (version 5)

class ScrollView;

namespace Detail {

// Sends the shell's "scroll to the top" (a tap on the status bar) to the
// window's scroll views that want it.
class ScrollToTopFilter : public BMessageFilter {
public:
	ScrollToTopFilter() : BMessageFilter('mVtt') {}

	virtual filter_result Filter(BMessage* message, BHandler** target);

	std::vector<ScrollView*> fViews;
};

} // namespace Detail


// Scrolling the way a finger expects (UIScrollView): the content follows
// the finger and glides on, stretches past its ends and springs back, shows
// thin indicators over the content only while it moves, and can scroll both
// ways. Insets keep content clear of bars over it. A pull past the top can
// refresh (SetRefreshMessage). A tap on the shell's status bar scrolls the
// window's scroll view back to the top.
//
// The content is one view (often a BGroupView with a layout); it gets the
// width of the scroll view, or its preferred width when scrolling sideways,
// and its preferred height (height for width when it has one).
class ScrollView : public BView {
public:
	ScrollView(const char* name, BView* content, bool horizontal = false,
		bool vertical = true)
		:
		BView(name, B_WILL_DRAW | B_FRAME_EVENTS | B_DRAW_ON_CHILDREN
			| B_NAVIGABLE_JUMP),
		fContent(content),
		fHorizontal(horizontal),
		fVertical(vertical),
		fBounces(true),
		fShowIndicators(true),
		fScrollsToTop(true),
		fDragging(false),
		fIndicatorAlpha(0),
		fRefresh(NULL),
		fRefreshing(false),
		fRefreshArmed(false),
		fRefreshPhase(0),
		fZoom(1),
		fMinZoom(1),
		fMaxZoom(1)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		if (fContent != NULL)
			AddChild(fContent);
	}

	virtual ~ScrollView()
	{
		delete fRefresh;
	}

	BView* Content() const { return fContent; }

	// Room kept clear around the content, as under a translucent bar.
	void SetContentInsets(float left, float top, float right, float bottom)
	{
		fInsets = BRect(left, top, right, bottom);
		_LayoutContent();
	}

	void SetBounces(bool bounces) { fBounces = bounces; }
	void SetShowsIndicators(bool show) { fShowIndicators = show; Invalidate(); }

	// Whether a tap on the status bar scrolls this view to the top (the
	// default). When a window has several, only the first that wants it
	// does.
	void SetScrollsToTop(bool scrolls) { fScrollsToTop = scrolls; }

	// A pull past the top shows a spinner and sends this message (to the
	// window, or SetTarget()); call EndRefreshing() when the new content is
	// in. NULL turns pull to refresh off. The view owns the message.
	void SetRefreshMessage(BMessage* message)
	{
		delete fRefresh;
		fRefresh = message;
	}

	void SetTarget(const BMessenger& target) { fTarget = target; }

	void BeginRefreshing()
	{
		if (fRefreshing)
			return;
		fRefreshing = true;
		fRefreshTicker.Start(this, 'mVrf', 1000000 / 12);
		ScrollTo(BPoint(fOffset.x, -_RefreshHeight()), true);
	}

	void EndRefreshing()
	{
		if (!fRefreshing)
			return;
		fRefreshing = false;
		fRefreshTicker.Stop();
		if (fOffset.y < 0)
			ScrollTo(BPoint(fOffset.x, 0), true);
		Invalidate();
	}

	bool IsRefreshing() const { return fRefreshing; }

	BPoint ScrollOffset() const { return fOffset; }

	using BView::ScrollTo;

	// Scrolling through BView (a scroll bar, a caller of BView::ScrollTo)
	// goes through the scroll view's limits.
	virtual void ScrollTo(BPoint offset) { ScrollTo(offset, false); }

	// Keeps the offset inside the content unless animated past it.
	void ScrollTo(BPoint offset, bool animated)
	{
		offset = _Clamped(offset);
		if (!animated || Window() == NULL || ReduceMotion()) {
			fTicker.Stop();
			_SetOffset(offset);
			return;
		}
		fAnimationFrom = fOffset;
		fAnimationTo = offset;
		fAnimationStart = system_time();
		fTicker.Start(this, 'mVsc');
	}

	void ScrollToTop(bool animated = true)
	{
		ScrollTo(BPoint(fOffset.x, -fInsets.top), animated);
	}

	// Scrolls as little as needed to show rect (in the content's
	// coordinates).
	void ScrollToRect(BRect rect, bool animated = true)
	{
		BPoint offset = fOffset;
		float width = Bounds().Width() + 1 - fInsets.left - fInsets.right;
		float height = Bounds().Height() + 1 - fInsets.top - fInsets.bottom;
		if (rect.top < offset.y)
			offset.y = rect.top;
		else if (rect.bottom > offset.y + height)
			offset.y = rect.bottom - height + 1;
		if (rect.left < offset.x)
			offset.x = rect.left;
		else if (rect.right > offset.x + width)
			offset.x = rect.right - width + 1;
		ScrollTo(offset, animated);
	}

	// Pinch zoom: between the limits (1 and 1, no zoom, by default). The
	// scroll view keeps the scale and calls Zoomed(); the content draws at
	// that scale (a picture, a page) and changes its preferred size.
	void SetZoomLimits(float minimum, float maximum)
	{
		if (!isfinite(minimum) || !isfinite(maximum) || minimum <= 0 || maximum <= 0)
			return;
		fMinZoom = fminf(minimum, maximum);
		fMaxZoom = fmaxf(minimum, maximum);
		SetZoomScale(fZoom);
	}

	void SetZoomScale(float scale, BPoint center = BPoint(-1, -1))
	{
		scale = fmaxf(fMinZoom, fminf(fMaxZoom, scale));
		if (scale == fZoom)
			return;
		BPoint viewport = center == BPoint(-1, -1)
			? BPoint(Bounds().Width() / 2, Bounds().Height() / 2) : center - fOffset;
		BPoint anchor((fOffset.x + viewport.x) / fZoom, (fOffset.y + viewport.y) / fZoom);
		fZoom = scale;
		Zoomed(scale, center);
		_LayoutContent();
		_SetOffset(_Clamped(BPoint(anchor.x * scale - viewport.x, anchor.y * scale - viewport.y)));
	}

	float ZoomScale() const { return fZoom; }
	bool CanZoom() const { return fMaxZoom > fMinZoom; }

	virtual BSize MinSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(TargetSize() * 2, TargetSize() * 2));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
	}

	virtual BSize PreferredSize()
	{
		BSize size = MinSize();
		if (fContent != NULL) {
			BSize content = fContent->PreferredSize();
			size.width = fmaxf(size.width, fminf(content.width, 10000));
			size.height = fmaxf(size.height, fminf(content.height, 10000));
		}
		return BLayoutUtils::ComposeSize(ExplicitPreferredSize(), size);
	}

	virtual void DoLayout()
	{
		_LayoutContent();
	}

	virtual void FrameResized(float width, float height)
	{
		_LayoutContent();
	}

	virtual void AttachedToWindow()
	{
		BView::AttachedToWindow();
		Detail::TouchRouteFilter::For(Window());
		BList* filters = Window()->CommonFilterList();
		Detail::ScrollToTopFilter* filter = NULL;
		for (int32 i = 0; filters != NULL && i < filters->CountItems(); i++) {
			filter = dynamic_cast<Detail::ScrollToTopFilter*>(
				(BMessageFilter*)filters->ItemAt(i));
			if (filter != NULL)
				break;
		}
		if (filter == NULL) {
			filter = new Detail::ScrollToTopFilter;
			Window()->AddCommonFilter(filter);
		}
		filter->fViews.push_back(this);
		_LayoutContent();
	}

	virtual void DetachedFromWindow()
	{
		BList* filters = Window()->CommonFilterList();
		for (int32 i = 0; filters != NULL && i < filters->CountItems(); i++) {
			Detail::ScrollToTopFilter* filter
				= dynamic_cast<Detail::ScrollToTopFilter*>(
					(BMessageFilter*)filters->ItemAt(i));
			if (filter == NULL)
				continue;
			std::vector<ScrollView*>& views = filter->fViews;
			views.erase(std::remove(views.begin(), views.end(), this),
				views.end());
		}
		fTicker.Stop();
		fFadeTicker.Stop();
		fRefreshTicker.Stop();
		BView::DetachedFromWindow();
	}

	virtual void Draw(BRect update)
	{
		// the pull to refresh area above the content
		if (fRefresh == NULL || fOffset.y >= 0)
			return;
		BRect bounds = Bounds();
		float height = _RefreshHeight();
		BRect area(bounds.left, bounds.top, bounds.right,
			bounds.top + fInsets.top - fOffset.y - 1);
		rgb_color panel = ViewColor();
		SetHighColor(MixColors(panel, make_color(0, 0, 0), 0.05f));
		FillRect(area & update);
		rgb_color text = MixColors(panel, ui_color(B_PANEL_TEXT_COLOR), 0.7f);
		BPoint center((bounds.left + bounds.right) / 2,
			area.bottom - height / 2);
		float size = be_plain_font->Size();
		if (fRefreshing) {
			Detail::DrawSpinner(this, BPoint(center.x - size * 4, center.y),
				ceilf(size * 0.9f), text, fRefreshPhase);
			SetFont(be_plain_font);
			DrawCentered(this, Detail::KitString("Updating…"),
				BRect(center.x - size * 3, center.y - size, center.x + size * 6,
					center.y + size), text, Detail::MakeColor(0, 0, 0, 0));
		} else {
			// an arrow that turns over once the pull is far enough
			bool armed = -fOffset.y >= height;
			float glyph = ceilf(size * 1.4f);
			BRect box(center.x - size * 5 - glyph / 2, center.y - glyph / 2,
				center.x - size * 5 + glyph / 2, center.y + glyph / 2);
			DrawGlyph(this, armed ? B_GLYPH_CHEVRON_UP : B_GLYPH_CHEVRON_DOWN, box,
				text);
			SetFont(be_plain_font);
			DrawCentered(this, armed ? Detail::KitString("Release to refresh")
					: Detail::KitString("Pull down to refresh"),
				BRect(center.x - size * 3.5f, center.y - size,
					center.x + size * 7, center.y + size), text,
				Detail::MakeColor(0, 0, 0, 0));
		}
	}

	virtual void DrawAfterChildren(BRect update)
	{
		if (!fShowIndicators || fIndicatorAlpha <= 0 || fContent == NULL)
			return;
		BRect bounds = Bounds();
		BSize content = _ContentSize();
		float thickness = fmaxf(3.0f, roundf(be_plain_font->Size() * 0.3f));
		float margin = 2;
		PushState();
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
		bool dark = ViewColor().IsDark();
		rgb_color color = dark ? make_color(255, 255, 255) : make_color(0, 0, 0);
		color.alpha = (uint8)(fIndicatorAlpha * (dark ? 140 : 120));
		SetHighColor(color);
		float viewHeight = bounds.Height() + 1 - fInsets.top - fInsets.bottom;
		float viewWidth = bounds.Width() + 1 - fInsets.left - fInsets.right;
		if ((fVertical || fZoom > 1) && content.height > viewHeight) {
			float track = viewHeight - margin * 2 - thickness * 2;
			float length = fmaxf(thickness * 3, track * viewHeight
				/ content.height);
			float position = fOffset.y / (content.height - viewHeight);
			// shrinks while stretched past an end
			float over = position < 0 ? -fOffset.y
				: fmaxf(0.0f, fOffset.y - (content.height - viewHeight));
			length = fmaxf(thickness * 2, length - over);
			position = fmaxf(0.0f, fminf(1.0f, position));
			float top = bounds.top + fInsets.top + margin
				+ position * (track - length + thickness * 2);
			BRect bar(bounds.right - margin - thickness, top,
				bounds.right - margin, top + length);
			if (Detail::IsRightToLeft())
				bar.OffsetTo(bounds.left + margin, top);
			FillRoundRect(bar, thickness / 2, thickness / 2);
		}
		if ((fHorizontal || fZoom > 1) && content.width > viewWidth) {
			float track = viewWidth - margin * 2 - thickness * 2;
			float length = fmaxf(thickness * 3, track * viewWidth
				/ content.width);
			float position = fmaxf(0.0f, fminf(1.0f, fOffset.x
				/ (content.width - viewWidth)));
			float left = bounds.left + fInsets.left + margin
				+ position * (track - length + thickness * 2);
			BRect bar(left, bounds.bottom - margin - thickness, left + length,
				bounds.bottom - margin);
			FillRoundRect(bar, thickness / 2, thickness / 2);
		}
		PopState();
		(void)update;
	}

	virtual void MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case 'mZom':
			{
				BPoint a, b;
				if (message->FindPoint("where", 0, &a) != B_OK
					|| message->FindPoint("where", 1, &b) != B_OK || !CanZoom())
					return;
				float distance = fmaxf(1, hypotf(a.x - b.x, a.y - b.y));
				BPoint center = ConvertFromScreen(BPoint((a.x + b.x) / 2, (a.y + b.y) / 2));
				BPoint viewport = center - fOffset;
				if (message->GetInt32("phase", 0) == Detail::kWheelPhaseBegan) {
					fTicker.Stop();
					fZoomDistance = distance;
					fZoomAtStart = fZoom;
					fZoomAnchor.Set(center.x / fZoom, center.y / fZoom);
				}
				if (fZoomDistance > 0) {
					SetZoomScale(fZoomAtStart * distance / fZoomDistance, center);
					_SetOffset(_Clamped(BPoint(fZoomAnchor.x * fZoom - viewport.x,
						fZoomAnchor.y * fZoom - viewport.y)));
				}
				if (message->GetInt32("phase", 0) == Detail::kWheelPhaseEnded)
					fZoomDistance = 0;
				return;
			}
			case B_MOUSE_WHEEL_CHANGED:
				if (_Wheel(message))
					return;
				break;
			case 'mVsc':
			{
				float t = (system_time() - fAnimationStart) / (float)Motion::Transition;
				float eased = Detail::EaseOut(t);
				BPoint offset(fAnimationFrom.x + (fAnimationTo.x
					- fAnimationFrom.x) * eased, fAnimationFrom.y
					+ (fAnimationTo.y - fAnimationFrom.y) * eased);
				if (t >= 1) {
					offset = fAnimationTo;
					fTicker.Stop();
					ScrollingEnded();
				}
				_SetOffset(offset);
				return;
			}
			case 'mVfd':
			{
				if (system_time() < fFadeAt)
					return;
				fIndicatorAlpha -= 0.12f;
				if (fIndicatorAlpha <= 0) {
					fIndicatorAlpha = 0;
					fFadeTicker.Stop();
				}
				Invalidate();
				return;
			}
			case 'mVrf':
				fRefreshPhase = (fRefreshPhase + 1) % 12;
				if (fOffset.y < 0)
					Invalidate(BRect(Bounds().left, Bounds().top,
						Bounds().right, Bounds().top + fInsets.top - fOffset.y));
				return;
		}
		BView::MessageReceived(message);
	}

	virtual void KeyDown(const char* bytes, int32 numBytes)
	{
		if (numBytes == 1) {
			float page = Bounds().Height() - fInsets.top - fInsets.bottom
				- be_plain_font->Size() * 2;
			float line = be_plain_font->Size() * 3;
			switch (bytes[0]) {
				case B_UP_ARROW:
					ScrollTo(fOffset - BPoint(0, line), true);
					return;
				case B_DOWN_ARROW:
					ScrollTo(fOffset + BPoint(0, line), true);
					return;
				case B_PAGE_UP:
					ScrollTo(fOffset - BPoint(0, page), true);
					return;
				case B_PAGE_DOWN: case B_SPACE:
					ScrollTo(fOffset + BPoint(0, page), true);
					return;
				case B_HOME:
					ScrollToTop();
					return;
				case B_END:
					ScrollTo(BPoint(fOffset.x, 1e9f), true);
					return;
			}
		}
		BView::KeyDown(bytes, numBytes);
	}

protected:
	// Hooks: a finger started scrolling, the offset changed, the scrolling
	// (gliding, springing back) came to rest; the zoom scale changed.
	virtual void ScrollingStarted() {}
	virtual void Scrolled(BPoint offset) {}
	virtual void ScrollingEnded() {}
	virtual void Zoomed(float scale, BPoint center)
	{
		fContentScale = scale;
		if (fContent != NULL) {
			fContent->SetScale(scale);
			fContent->Invalidate();
		}
	}

private:
	friend class Detail::ScrollToTopFilter;

	float _RefreshHeight() const
	{
		return ceilf(be_plain_font->Size() * 4.5f);
	}

	BSize _ContentSize() const
	{
		if (fContent == NULL)
			return BSize(0, 0);
		BRect frame = fContent->Frame();
		return BSize(frame.Width() + 1, frame.Height() + 1);
	}

	// The offsets the content rests between.
	BRect _Limits() const
	{
		BRect bounds = Bounds();
		BSize content = _ContentSize();
		float width = bounds.Width() + 1 - fInsets.left - fInsets.right;
		float height = bounds.Height() + 1 - fInsets.top - fInsets.bottom;
		float top = -fInsets.top + (fRefreshing ? -_RefreshHeight() : 0);
		return BRect(-fInsets.left, top,
			fmaxf(-fInsets.left, content.width - width - fInsets.left),
			fmaxf(-fInsets.top, content.height - height - fInsets.top));
	}

	BPoint _Clamped(BPoint offset) const
	{
		BRect limits = _Limits();
		return BPoint(fmaxf(limits.left, fminf(limits.right, offset.x)),
			fmaxf(limits.top, fminf(limits.bottom, offset.y)));
	}

	void _LayoutContent()
	{
		if (fContent == NULL)
			return;
		BRect bounds = Bounds();
		float width = bounds.Width() + 1 - fInsets.left - fInsets.right;
		float height;
		if (fHorizontal) {
			BSize preferred = fContent->PreferredSize();
			width = fmaxf(width, fminf(preferred.width, 100000));
		}
		float minimum, maximum, preferred;
		if (fContent->HasHeightForWidth()) {
			fContent->GetHeightForWidth(width, &minimum, &maximum, &preferred);
			height = fmaxf(minimum, preferred);
		} else {
			height = fmaxf(fContent->MinSize().height,
				fminf(fContent->PreferredSize().height, 100000));
		}
		if (!fVertical)
			height = bounds.Height() + 1 - fInsets.top - fInsets.bottom;
		height = fmaxf(height, bounds.Height() + 1 - fInsets.top
			- fInsets.bottom);
		width = floorf(width * fContentScale);
		height = ceilf(height * fContentScale);
		if (fContent->Frame().Width() + 1 != width
			|| fContent->Frame().Height() + 1 != height)
			fContent->ResizeTo(width - 1, height - 1);
		fContent->MoveTo(0, 0);
		// keep the origin where it is, within the new limits
		if (!fDragging && !fTicker.IsRunning())
			_SetOffset(_Clamped(fOffset));
	}

	void _SetOffset(BPoint offset)
	{
		bool changed = offset != fOffset;
		fOffset = offset;
		BView::ScrollTo(BPoint(roundf(offset.x), roundf(offset.y)));
		if (changed) {
			if (fRefresh != NULL && offset.y < 0)
				Invalidate(BRect(Bounds().left, Bounds().top, Bounds().right,
					Bounds().top + fInsets.top - offset.y));
			_ShowIndicators();
			Scrolled(offset);
		}
	}

	void _ShowIndicators()
	{
		if (!fShowIndicators)
			return;
		fIndicatorAlpha = 1;
		fFadeAt = system_time() + 500000;
		if (!fFadeTicker.IsRunning())
			fFadeTicker.Start(this, 'mVfd', 33333);
		Invalidate();
	}

	bool _Wheel(BMessage* message)
	{
		float pixelsX = 0, pixelsY = 0;
		bool precise = message->FindFloat("be:wheel_pixel_delta_x", &pixelsX)
			== B_OK && message->FindFloat("be:wheel_pixel_delta_y", &pixelsY)
			== B_OK;
		if (!fHorizontal && fZoom <= 1)
			pixelsX = 0;
		if (!fVertical && fZoom <= 1)
			pixelsY = 0;
		if (!precise) {
			float stepsX = message->GetFloat("be:wheel_delta_x", 0);
			float stepsY = message->GetFloat("be:wheel_delta_y", 0);
			if (!fVertical && stepsX == 0)
				stepsX = stepsY;
			float line = be_plain_font->Size() * 3;
			BPoint target = _Clamped(fOffset + BPoint(
				(fHorizontal || fZoom > 1) ? stepsX * line : 0,
				(fVertical || fZoom > 1) ? stepsY * line : 0));
			if (target == fOffset)
				return false;
			ScrollTo(target, false);
			return true;
		}
		int32 phase = message->GetInt32("be:wheel_phase",
			Detail::kWheelPhaseNone);
		bool momentum = message->GetBool("be:wheel_momentum", false);
		if (pixelsX == 0 && pixelsY == 0 && phase != Detail::kWheelPhaseEnded
			&& !(momentum && fDragging))
			return !fDragging ? false : true;

		BRect limits = _Limits();
		if (!fDragging) {
			// only when this view can move that way: a nested scroll
			// view gives way to its parent at its ends
			BPoint next = fOffset + BPoint(pixelsX, pixelsY);
			if (phase == Detail::kWheelPhaseEnded)
				return false;
			fReduceMotion = ReduceMotion();
			if (_Clamped(next) == fOffset && !fBounces)
				return false;
			fDragging = true;
			fTicker.Stop();
			ScrollingStarted();
		}
		if (momentum && !fMomentum) {
			// the finger lifted: a pull far enough refreshes
			fMomentum = true;
			_Lifted();
		}
		BPoint offset = fOffset;
		for (int axis = 0; axis < 2; axis++) {
			float delta = axis == 0 ? pixelsX : pixelsY;
			float& value = axis == 0 ? offset.x : offset.y;
			float low = axis == 0 ? limits.left : limits.top;
			float high = axis == 0 ? limits.right : limits.bottom;
			if (delta == 0)
				continue;
			bool outside = value + delta < low || value + delta > high;
			if (outside && (!fBounces || (fReduceMotion && (axis == 0 || fRefresh == NULL)))) {
				value = fmaxf(low, fminf(high, value + delta));
				continue;
			}
			if (outside) {
				if (fMomentum) {
					// a glide stops at the end, a little past it
					float over = value < low ? low - value : value - high;
					if (over > TargetSize() * 0.6f)
						continue;
					delta *= 0.3f;
				} else {
					float distance = fmaxf(0, fmaxf(low - value, value - high));
					delta *= 0.55f / (1 + distance / (2 * TargetSize()));
				}
			}
			value += delta;
		}
		_SetOffset(offset);
		if (phase == Detail::kWheelPhaseEnded
			|| phase == Detail::kWheelPhaseNone) {
			if (!fMomentum)
				_Lifted();
			fDragging = false;
			fMomentum = false;
			BPoint rest = _Clamped(fOffset);
			if (rest != fOffset)
				ScrollTo(rest, true);
			else
				ScrollingEnded();
		}
		return true;
	}

	void _Lifted()
	{
		if (fRefresh == NULL || fRefreshing)
			return;
		if (-(fOffset.y + fInsets.top) >= _RefreshHeight()) {
			fRefreshing = true;
			fRefreshTicker.Start(this, 'mVrf', 1000000 / 12);
			BMessage message(*fRefresh);
			message.AddPointer("source", this);
			BMessenger target = fTarget.IsValid() ? fTarget
				: BMessenger(Window());
			target.SendMessage(&message);
			Invalidate();
		}
	}

	BView* fContent;
	bool fHorizontal;
	bool fVertical;
	bool fBounces;
	bool fReduceMotion = false;
	bool fShowIndicators;
	bool fScrollsToTop;
	BRect fInsets = BRect(0, 0, 0, 0);
	BPoint fOffset = BPoint(0, 0);
	bool fDragging;
	bool fMomentum = false;
	Detail::Ticker fTicker;
	BPoint fAnimationFrom, fAnimationTo;
	bigtime_t fAnimationStart = 0;
	float fIndicatorAlpha;
	bigtime_t fFadeAt = 0;
	Detail::Ticker fFadeTicker;
	BMessage* fRefresh;
	BMessenger fTarget;
	bool fRefreshing;
	bool fRefreshArmed;
	int32 fRefreshPhase;
	Detail::Ticker fRefreshTicker;
	float fZoom, fMinZoom, fMaxZoom;
	float fContentScale = 1;
	float fZoomDistance = 0;
	float fZoomAtStart = 1;
	BPoint fZoomAnchor;
};


inline filter_result
Detail::ScrollToTopFilter::Filter(BMessage* message, BHandler** target)
{
	for (size_t i = 0; i < fViews.size(); i++) {
		ScrollView* view = fViews[i];
		if (view->fScrollsToTop && !view->IsHidden()) {
			view->ScrollToTop(true);
			break;
		}
	}
	return B_SKIP_MESSAGE;
}


// #pragma mark - GridView (version 5)

// A grid of tiles (UICollectionView in a flow layout): pictures with a
// caption, a subtitle and a badge, in sections with headers. Tiles flow
// left to right and wrap; put the grid in a ScrollView. A tap sends the
// message with "index" (and "section"); in editing mode taps toggle a check
// on each tile and SelectedIndexes() lists them.
class GridView : public BView {
public:
	struct Item {
		BString title;
		BString subtitle;
		BString badge;
		Tone badgeTone = B_TONE_NEUTRAL;
		Icon icon;			// template or full colour
		BBitmap* picture;	// fills the tile (a photo); owned by the grid
		Glyph glyph;
		int32 section;
		bool selected;
		void* data;

		Item() : picture(NULL), glyph(B_GLYPH_NONE), section(0),
			selected(false), data(NULL) {}
	};

	GridView(const char* name, BMessage* message)
		:
		BView(name, B_WILL_DRAW | B_FRAME_EVENTS | B_NAVIGABLE
			| B_FULL_UPDATE_ON_RESIZE),
		fMessage(message),
		fTileWidth(ceilf(TargetSize() * 2.1f)),
		fTileHeight(ceilf(TargetSize() * 2.6f)),
		fSpacing(ceilf(be_plain_font->Size() * 0.8f)),
		fEditing(false),
		fPressed(-1),
		fFocus(0),
		fPictureOnly(false)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	}

	virtual ~GridView()
	{
		RemoveAllItems();
		delete fMessage;
	}

	void SetTarget(const BMessenger& target) { fTarget = target; }

	// Starts a section with a header; items added after it belong to it.
	int32 AddSection(const char* title)
	{
		fSections.push_back(title != NULL ? title : "");
		fLayoutWidth = -1;
		InvalidateLayout();
		Invalidate();
		return (int32)fSections.size() - 1;
	}

	// Takes the picture.
	int32 AddItem(const char* title, BBitmap* picture = NULL,
		Glyph glyph = B_GLYPH_NONE, const char* subtitle = NULL)
	{
		Item* item = new Item;
		item->title = title;
		item->subtitle = subtitle;
		item->picture = picture;
		item->glyph = glyph;
		item->section = std::max((int32)0, (int32)fSections.size() - 1);
		fItems.push_back(item);
		fLayoutWidth = -1;
		InvalidateLayout();
		Invalidate();
		return (int32)fItems.size() - 1;
	}

	Item* ItemAt(int32 index) const
	{
		return index >= 0 && index < (int32)fItems.size() ? fItems[index] : NULL;
	}

	int32 CountItems() const { return (int32)fItems.size(); }

	void RemoveItem(int32 index)
	{
		if (index < 0 || index >= (int32)fItems.size())
			return;
		delete fItems[index]->picture;
		delete fItems[index];
		fItems.erase(fItems.begin() + index);
		fLayoutWidth = -1;
		InvalidateLayout();
		Invalidate();
	}

	void RemoveAllItems()
	{
		for (size_t i = 0; i < fItems.size(); i++) {
			delete fItems[i]->picture;
			delete fItems[i];
		}
		fItems.clear();
		fSections.clear();
		fLayoutWidth = -1;
		InvalidateLayout();
		Invalidate();
	}

	void ItemChanged(int32 index)
	{
		if (index >= 0 && index < (int32)fItems.size())
			Invalidate(ItemFrame(index));
	}

	void SetTileSize(float width, float height)
	{
		fTileWidth = width;
		fTileHeight = height;
		fLayoutWidth = -1;
		InvalidateLayout();
		Invalidate();
	}

	void SetSpacing(float spacing) { fSpacing = spacing; InvalidateLayout(); }

	// Pictures edge to edge with no captions, as a photo library shows them.
	void SetPictureOnly(bool only) { fPictureOnly = only; Invalidate(); }

	void SetEditing(bool editing)
	{
		fEditing = editing;
		if (!editing) {
			for (size_t i = 0; i < fItems.size(); i++)
				fItems[i]->selected = false;
		}
		Invalidate();
	}

	bool IsEditing() const { return fEditing; }

	std::vector<int32> SelectedIndexes() const
	{
		std::vector<int32> indexes;
		for (size_t i = 0; i < fItems.size(); i++) {
			if (fItems[i]->selected)
				indexes.push_back(i);
		}
		return indexes;
	}

	BRect ItemFrame(int32 index) const
	{
		_Layout(Bounds().Width() + 1);
		if (index < 0 || index >= (int32)fFrames.size())
			return BRect();
		return fFrames[index];
	}

	int32 IndexAt(BPoint where) const
	{
		_Layout(Bounds().Width() + 1);
		for (size_t i = 0; i < fFrames.size(); i++) {
			if (fFrames[i].Contains(where))
				return i;
		}
		return -1;
	}

	virtual bool HasHeightForWidth() { return true; }

	virtual void GetHeightForWidth(float width, float* min, float* max,
		float* preferred)
	{
		float height = _Layout(width);
		if (min != NULL)
			*min = height;
		if (max != NULL)
			*max = B_SIZE_UNLIMITED;
		if (preferred != NULL)
			*preferred = height;
	}

	virtual BSize MinSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(fTileWidth + fSpacing * 2, fTileHeight + fSpacing * 2));
	}

	virtual BSize PreferredSize()
	{
		float width = fmaxf(Bounds().Width() + 1, fTileWidth * 4 + fSpacing * 5);
		return BLayoutUtils::ComposeSize(ExplicitPreferredSize(),
			BSize(width, _Layout(width)));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
	}

	virtual void FrameResized(float width, float height)
	{
		fLayoutWidth = -1;
		Invalidate();
	}

	virtual void Draw(BRect update)
	{
		_Layout(Bounds().Width() + 1);
		rgb_color panel = ViewColor();
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		SetHighColor(panel);
		FillRect(update);
		for (size_t s = 0; s < fHeaders.size(); s++) {
			BRect header = fHeaders[s];
			if (header.Intersects(update) && !fSections[s].IsEmpty())
				Detail::DrawDivider(this, header, fSections[s].String(), panel);
		}
		for (size_t i = 0; i < fItems.size(); i++) {
			BRect frame = fFrames[i];
			if (frame.Intersects(update))
				_DrawItem(i, frame, panel, text);
		}
		if (Detail::Focused(this)
			&& fFocus < (int32)fFrames.size()) {
			SetHighColor(CurrentSkin().displayActive);
			StrokeRect(fFrames[fFocus].InsetByCopy(-2, -2));
		}
	}

	virtual void MouseDown(BPoint where)
	{
		fPressed = IndexAt(where);
		if (fPressed >= 0) {
			Invalidate(fFrames[fPressed]);
			SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
		}
	}

	virtual void MouseUp(BPoint where)
	{
		int32 index = fPressed;
		fPressed = -1;
		if (index < 0)
			return;
		Invalidate(fFrames[index]);
		if (IndexAt(where) != index)
			return;
		fFocus = index;
		_Activate(index);
	}

	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
	{
		if (fPressed >= 0 && IndexAt(where) != fPressed) {
			Invalidate(fFrames[fPressed]);
			fPressed = -1;
		}
	}

	virtual void KeyDown(const char* bytes, int32 numBytes)
	{
		if (numBytes == 1 && !fItems.empty()) {
			int32 columns = std::max((int32)1, fColumns);
			int32 focus = fFocus;
			switch (bytes[0]) {
				case B_LEFT_ARROW: focus += Detail::IsRightToLeft() ? 1 : -1; break;
				case B_RIGHT_ARROW: focus += Detail::IsRightToLeft() ? -1 : 1; break;
				case B_UP_ARROW: focus -= columns; break;
				case B_DOWN_ARROW: focus += columns; break;
				case B_ENTER: case B_SPACE:
					_Activate(fFocus);
					return;
				default:
					BView::KeyDown(bytes, numBytes);
					return;
			}
			fFocus = std::max((int32)0, std::min((int32)fItems.size() - 1,
				focus));
			ScrollView* scroll = dynamic_cast<ScrollView*>(Parent());
			if (scroll != NULL)
				scroll->ScrollToRect(fFrames[fFocus]);
			Invalidate();
			return;
		}
		BView::KeyDown(bytes, numBytes);
	}

protected:
	// Draws one tile; override for tiles of another kind.
	virtual void DrawItem(int32 index, BRect frame, bool pressed)
	{
		Item* item = fItems[index];
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		rgb_color panel = ViewColor();
		float size = be_plain_font->Size();
		BRect art = frame;
		if (!fPictureOnly) {
			float captions = ceilf(size * (item->subtitle.IsEmpty() ? 1.6f
				: 2.8f));
			art.bottom = frame.bottom - captions;
			art = art.InsetByCopy(size * 0.2f, size * 0.2f);
		}
		if (item->picture != NULL) {
			BRect source = item->picture->Bounds();
			// fill the tile, cropping the longer side
			float scale = fmaxf((art.Width() + 1) / (source.Width() + 1),
				(art.Height() + 1) / (source.Height() + 1));
			float width = (art.Width() + 1) / scale;
			float height = (art.Height() + 1) / scale;
			BRect crop(0, 0, width - 1, height - 1);
			crop.OffsetTo(floorf((source.Width() + 1 - width) / 2),
				floorf((source.Height() + 1 - height) / 2));
			// An RGB bitmap's unused byte need not contain valid alpha.
			bool alpha = item->picture->ColorSpace() == B_RGBA32;
			if (alpha) {
				PushState();
				SetDrawingMode(B_OP_ALPHA);
				SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			}
			DrawBitmap(item->picture, crop, art, B_FILTER_BITMAP_BILINEAR);
			if (alpha)
				PopState();
		} else {
			FillGradient(this, art, MixColors(panel, text, 0.08f),
				MixColors(panel, text, 0.16f), size * 0.8f);
			float glyph = floorf(fminf(art.Width(), art.Height()) * 0.5f);
			BRect box(0, 0, glyph, glyph);
			box.OffsetTo(floorf((art.left + art.right - glyph) / 2),
				floorf((art.top + art.bottom - glyph) / 2));
			if (item->icon.IsSet())
				item->icon.Draw(this, box, MixColors(panel, text, 0.75f));
			else if (item->glyph != B_GLYPH_NONE)
				DrawGlyph(this, item->glyph, box, MixColors(panel, text, 0.75f));
		}
		if (pressed) {
			PushState();
			SetDrawingMode(B_OP_ALPHA);
			SetHighColor(0, 0, 0, 80);
			if (item->picture != NULL)
				FillRect(art);
			else
				FillRoundRect(art, size * 0.8f, size * 0.8f);
			PopState();
		}
		if (!fPictureOnly) {
			BFont font(be_plain_font);
			SetFont(&font);
			font_height metrics;
			font.GetHeight(&metrics);
			BString title(item->title);
			font.TruncateString(&title, B_TRUNCATE_END, frame.Width());
			float y = art.bottom + size * 0.3f + metrics.ascent;
			SetHighColor(text);
			DrawString(title.String(), BPoint(floorf((frame.left + frame.right
				- font.StringWidth(title.String())) / 2), y));
			if (!item->subtitle.IsEmpty()) {
				BFont small(be_plain_font);
				small.SetSize(ceilf(size * 0.85f));
				SetFont(&small);
				BString subtitle(item->subtitle);
				small.TruncateString(&subtitle, B_TRUNCATE_END, frame.Width());
				SetHighColor(MixColors(panel, text, 0.6f));
				DrawString(subtitle.String(), BPoint(floorf((frame.left
					+ frame.right - small.StringWidth(subtitle.String())) / 2),
					y + size * 1.25f));
			}
		}
		if (!item->badge.IsEmpty()) {
			// DrawBadge overhangs its anchor. Keep it inside the tile clip.
			float inset = ceilf(size * 0.6f);
			DrawBadge(this, item->badge.String(),
				BPoint(art.right - inset, art.top + inset), item->badgeTone);
		}
		if (fEditing) {
			// a check circle in the corner
			float radius = ceilf(size * 0.9f);
			BPoint center(art.right - radius - 3, art.bottom - radius - 3);
			SetHighColor(255, 255, 255);
			FillEllipse(center, radius, radius);
			if (item->selected) {
				rgb_color top = CurrentSkin().fillTop;
				rgb_color bottom = CurrentSkin().fillBottom;
				Detail::TintColors(top, bottom);
				SetHighColor(bottom);
				FillEllipse(center, radius - 1.5f, radius - 1.5f);
				float check = radius * 1.2f;
				DrawGlyph(this, B_GLYPH_CHECK, BRect(center.x - check / 2,
					center.y - check / 2, center.x + check / 2,
					center.y + check / 2), make_color(255, 255, 255));
			} else {
				SetHighColor(Detail::MakeColor(150, 150, 156));
				StrokeEllipse(center, radius - 1.5f, radius - 1.5f);
			}
		}
	}

private:
	void _DrawItem(int32 index, BRect frame, rgb_color, rgb_color)
	{
		PushState();
		BRegion clip(frame);
		ConstrainClippingRegion(&clip);
		DrawItem(index, frame, index == fPressed);
		PopState();
	}

	void _Activate(int32 index)
	{
		if (index < 0 || index >= (int32)fItems.size())
			return;
		if (fEditing) {
			fItems[index]->selected = !fItems[index]->selected;
			Invalidate(fFrames[index]);
		}
		if (fMessage == NULL)
			return;
		BMessage message(*fMessage);
		message.AddInt32("index", index);
		message.AddInt32("section", fItems[index]->section);
		message.AddBool("selected", fItems[index]->selected);
		message.AddPointer("source", this);
		BMessenger target = fTarget.IsValid() ? fTarget : BMessenger(Window());
		target.SendMessage(&message);
	}

	// Places the tiles for a width; returns the height they need.
	float _Layout(float width) const
	{
		if (width == fLayoutWidth && fFrames.size() == fItems.size())
			return fLayoutHeight;
		fFrames.clear();
		fHeaders.clear();
		float headerHeight = ceilf(be_plain_font->Size() * 2.4f);
		int32 columns = std::max((int32)1, (int32)((width - fSpacing)
			/ (fTileWidth + fSpacing)));
		// the spare width goes into the tiles
		float tile = floorf((width - fSpacing * (columns + 1)) / columns);
		float tileHeight = fPictureOnly ? tile : fTileHeight
			+ (tile - fTileWidth);
		fColumns = columns;
		float y = 0;
		int32 section = -1;
		int32 column = 0;
		for (size_t i = 0; i < fItems.size(); i++) {
			while (section < fItems[i]->section) {
				if (column != 0) {
					y += tileHeight + fSpacing;
					column = 0;
				}
				section++;
				float height = section < (int32)fSections.size()
					&& !fSections[section].IsEmpty() ? headerHeight : 0;
				fHeaders.push_back(BRect(0, y, width - 1, y + height - 1));
				y += height;
			}
			if (column == 0 && i == 0 && fHeaders.empty())
				y = 0;
			float left = fSpacing + column * (tile + fSpacing);
			if (Detail::IsRightToLeft())
				left = width - left - tile;
			fFrames.push_back(BRect(left, y + fSpacing, left + tile - 1,
				y + fSpacing + tileHeight - 1));
			if (++column == columns) {
				column = 0;
				y += tileHeight + fSpacing;
			}
		}
		if (column != 0)
			y += tileHeight + fSpacing;
		fLayoutWidth = width;
		fLayoutHeight = y + fSpacing;
		return fLayoutHeight;
	}

	BMessage* fMessage;
	BMessenger fTarget;
	std::vector<Item*> fItems;
	std::vector<BString> fSections;
	float fTileWidth;
	float fTileHeight;
	float fSpacing;
	bool fEditing;
	int32 fPressed;
	int32 fFocus;
	bool fPictureOnly;
	mutable std::vector<BRect> fFrames;
	mutable std::vector<BRect> fHeaders;
	mutable float fLayoutWidth = -1;
	mutable float fLayoutHeight = 0;
	mutable int32 fColumns = 1;
};


// #pragma mark - Idiom (version 5)

enum Idiom {
	B_IDIOM_PHONE,		// a narrow touch window: one column, bars, sheets
	B_IDIOM_TABLET,		// a wide touch window: split views, popovers
	B_IDIOM_DESKTOP		// the desktop layout
};


// The shell's B_MOBILE_IDIOM_CHANGED: the window's idiom changed (it turned,
// a keyboard came, the shell started or ended). "idiom" holds the new one.
enum {
	B_MOBILE_IDIOM_CHANGED = 'mVic'
};


// The one threshold between phone and tablet layouts: 18 touch targets
// (about 600 pixels at the default font size).
inline bool
IsCompactWidth(float width)
{
	return width < TargetSize() * 18;
}


inline Idiom
WindowIdiom(const BWindow* window)
{
	if (window == NULL)
		return B_IDIOM_DESKTOP;
	if (!IsMobileView(window))
		return B_IDIOM_DESKTOP;
	return IsCompactWidth(window->Bounds().Width() + 1) ? B_IDIOM_PHONE
		: B_IDIOM_TABLET;
}


// Whether views in the window should use their phone layout: a touch window
// narrower than the threshold. On the desktop, false.
inline bool
IsPhone(const BWindow* window)
{
	return WindowIdiom(window) == B_IDIOM_PHONE;
}


// #pragma mark - Orientation (version 5)

enum Orientation {
	B_ORIENTATION_PORTRAIT				= 0x01,
	B_ORIENTATION_LANDSCAPE_LEFT		= 0x02,	// turned left: home on the right
	B_ORIENTATION_PORTRAIT_UPSIDE_DOWN	= 0x04,
	B_ORIENTATION_LANDSCAPE_RIGHT		= 0x08,
	B_ORIENTATION_LANDSCAPE				= 0x0a,
	B_ORIENTATION_ALL					= 0x0f
};

// WatchIdiom() posts this to the window with its new "orientation" (int32).
const uint32 B_MOBILE_ORIENTATION_CHANGED = 'mVoc';

inline Orientation
CurrentOrientation(BWindow* window)
{
	BScreen screen(window);
	BRect frame = screen.Frame();
	int32 quarterTurns = 0;
#ifdef B_SCREEN_HAS_ROTATION
	quarterTurns = screen.Rotation() / 90;
#endif
	bool nativePortrait = (frame.Height() > frame.Width()) != ((quarterTurns & 1) != 0);
	return (Orientation)(1 << (((nativePortrait ? 0 : 1) - quarterTurns + 4) % 4));
}


inline bool
IsPortrait(BWindow* window)
{
	return (CurrentOrientation(window)
		& (B_ORIENTATION_PORTRAIT | B_ORIENTATION_PORTRAIT_UPSIDE_DOWN)) != 0;
}


namespace Detail {

// Posts B_MOBILE_IDIOM_CHANGED to the window when its idiom changes.
class IdiomFilter : public BMessageFilter {
public:
	IdiomFilter() : BMessageFilter(B_ANY_DELIVERY, B_ANY_SOURCE), fLast(-1) {}

	virtual filter_result Filter(BMessage* message, BHandler** target)
	{
		if (message->what != B_WINDOW_RESIZED && message->what != B_SCREEN_CHANGED
			&& message->what != 'mVch')
			return B_DISPATCH_MESSAGE;
		BWindow* window = dynamic_cast<BWindow*>(Looper());
		if (window == NULL)
			return B_DISPATCH_MESSAGE;
		if (message->what == 'mVch') {
			// after the presentation filter has seen it
			window->PostMessage('mVi?');
			return B_DISPATCH_MESSAGE;
		}
		Check(window, message->what == B_SCREEN_CHANGED);
		return B_DISPATCH_MESSAGE;
	}

	void Check(BWindow* window, bool screenChanged = false)
	{
		int32 orientation = screenChanged || fOrientation < 0
			? CurrentOrientation(window) : fOrientation;
		if (fOrientation >= 0 && orientation != fOrientation) {
			BMessage turned(B_MOBILE_ORIENTATION_CHANGED);
			turned.AddInt32("orientation", orientation);
			window->PostMessage(&turned);
		}
		fOrientation = orientation;
		int32 idiom = WindowIdiom(window);
		if (idiom == fLast)
			return;
		fLast = idiom;
		BMessage changed(B_MOBILE_IDIOM_CHANGED);
		changed.AddInt32("idiom", idiom);
		window->PostMessage(&changed);
	}

	int32 fLast;
	int32 fOrientation = -1;
};


class IdiomCheckFilter : public BMessageFilter {
public:
	IdiomCheckFilter(IdiomFilter* filter)
		: BMessageFilter('mVi?'), fFilter(filter) {}

	virtual filter_result Filter(BMessage* message, BHandler** target)
	{
		if (BWindow* window = dynamic_cast<BWindow*>(Looper()))
			fFilter->Check(window);
		return B_SKIP_MESSAGE;
	}

	IdiomFilter* fFilter;
};

} // namespace Detail


// Has the window post B_MOBILE_IDIOM_CHANGED to itself (and so to the views
// that look for it in their window's messages) whenever WindowIdiom()
// changes. Call it with the window locked; calling it again does nothing.
inline void
WatchIdiom(BWindow* window)
{
	BList* filters = window->CommonFilterList();
	for (int32 i = 0; filters != NULL && i < filters->CountItems(); i++) {
		if (dynamic_cast<Detail::IdiomFilter*>(
				(BMessageFilter*)filters->ItemAt(i)) != NULL)
			return;
	}
	Detail::IdiomFilter* filter = new Detail::IdiomFilter;
	window->AddCommonFilter(filter);
	window->AddCommonFilter(new Detail::IdiomCheckFilter(filter));
	filter->Check(window);
}


// #pragma mark - NavigationPage (version 5)

class NavigationController;

// A page for a NavigationView or a NavigationController
// (UIViewController): a vertical group with a title, the title its next
// page's Back button shows, items for the bar, and hooks for when it comes
// and goes.
class NavigationPage : public BGroupView {
public:
	explicit NavigationPage(const char* name, const char* title = NULL)
		:
		BGroupView(name, B_VERTICAL, 0),
		fTitle(title != NULL ? title : name),
		fLeft(NULL),
		fRight(NULL),
		fHidesBackButton(false)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	}

	virtual ~NavigationPage()
	{
		// bar items not in the bar belong to the page
		if (fLeft != NULL && fLeft->Parent() == NULL)
			delete fLeft;
		if (fRight != NULL && fRight->Parent() == NULL)
			delete fRight;
	}

	void SetTitle(const char* title);
	const char* Title() const { return fTitle.String(); }

	// The next page's Back button uses the title by default.
	void SetBackTitle(const char* title) { fBackTitle = title; }
	const char* BackTitle() const
	{
		return fBackTitle.IsEmpty() ? fTitle.String() : fBackTitle.String();
	}

	// A button or another view for the left (in place of Back) or the right
	// end of the bar; the page owns it until the bar shows it.
	void SetLeftItem(BView* item);
	void SetRightItem(BView* item);
	BView* LeftItem() const { return fLeft; }
	BView* RightItem() const { return fRight; }

	void SetHidesBackButton(bool hides);
	bool HidesBackButton() const { return fHidesBackButton; }

	NavigationController* Controller() const;

	// Hooks, called on the window's thread: the page is about to show or
	// has shown; is about to go or has gone (popped pages are deleted
	// after DidDisappear()).
	virtual void WillAppear(bool animated) {}
	virtual void DidAppear(bool animated) {}
	virtual void WillDisappear(bool animated) {}
	virtual void DidDisappear(bool animated) {}

private:
	BString fTitle;
	BString fBackTitle;
	BView* fLeft;
	BView* fRight;
	bool fHidesBackButton;
};


// #pragma mark - NavigationView, version 5 additions

namespace Detail {

inline void
PageWillAppear(BView* view, bool animated)
{
	if (NavigationPage* page = dynamic_cast<NavigationPage*>(view))
		page->WillAppear(animated);
}

inline void
PageDidAppear(BView* view, bool animated)
{
	if (NavigationPage* page = dynamic_cast<NavigationPage*>(view))
		page->DidAppear(animated);
}

inline void
PageWillDisappear(BView* view, bool animated)
{
	if (NavigationPage* page = dynamic_cast<NavigationPage*>(view))
		page->WillDisappear(animated);
}

inline void
PageDidDisappear(BView* view, bool animated)
{
	if (NavigationPage* page = dynamic_cast<NavigationPage*>(view))
		page->DidDisappear(animated);
}

} // namespace Detail


// A NavigationView with sliding transitions, the whole stack to work with
// and a hook when it changes. NavigationView itself keeps its version 1
// behaviour (no animation) for the programs built with it.
class NavigationStack : public NavigationView {
public:
	explicit NavigationStack(const char* name)
		:
		NavigationView(name),
		fAnimating(NULL),
		fOutgoing(NULL),
		fDeleteOutgoing(false),
		fForward(true)
	{
	}

	virtual ~NavigationStack()
	{
		fTicker.Stop();
	}

	bool Push(BView* page, bool animated = true)
	{
		_Finish();
		BView* previous = TopPage();
		Detail::PageWillAppear(page, animated);
		if (previous != NULL)
			Detail::PageWillDisappear(previous, animated);
		if (!NavigationView::Push(page))
			return false;
		if (animated && previous != NULL && Window() != NULL
			&& !IsHidden(this))
			_Slide(page, previous, true, false);
		else {
			Detail::PageDidAppear(page, false);
			if (previous != NULL)
				Detail::PageDidDisappear(previous, false);
		}
		StackChanged();
		return true;
	}

	bool Back(bool animated = true)
	{
		_Finish();
		int32 count = CountPages();
		if (count < 2)
			return false;
		BView* top = PageAt(count - 1);
		BView* below = PageAt(count - 2);
		Detail::PageWillDisappear(top, animated);
		Detail::PageWillAppear(below, animated);
		BCardLayout* layout = CardLayout();
		layout->SetVisibleItem(count - 2);
		if (animated && Window() != NULL && !IsHidden(this)) {
			_Slide(below, top, false, true);
		} else {
			layout->RemoveView(top);
			Detail::PageDidDisappear(top, false);
			delete top;
			Detail::PageDidAppear(below, false);
		}
		StackChanged();
		return true;
	}

	// Pops everything above page (which stays).
	bool PopTo(BView* page, bool animated = true)
	{
		int32 index = IndexOf(page);
		if (index < 0 || index == CountPages() - 1)
			return false;
		_Finish();
		// the pages between go at once; the top one slides away
		while (CountPages() > index + 2) {
			BView* between = PageAt(index + 1);
			CardLayout()->RemoveView(between);
			Detail::PageDidDisappear(between, false);
			delete between;
		}
		return Back(animated);
	}

	bool PopToRoot(bool animated = true)
	{
		return CountPages() > 1 && PopTo(PageAt(0), animated);
	}

	// Replaces the whole stack (the views are the stack's from now on).
	void SetPages(const std::vector<BView*>& pages)
	{
		_Finish();
		BCardLayout* layout = CardLayout();
		BView* oldTop = TopPage();
		while (layout->CountItems() > 0) {
			BView* page = layout->ItemAt(layout->CountItems() - 1)->View();
			layout->RemoveView(page);
			// pages that stay are only moved
			if (std::find(pages.begin(), pages.end(), page) != pages.end())
				continue;
			Detail::PageDidDisappear(page, false);
			delete page;
		}
		for (size_t i = 0; i < pages.size(); i++)
			layout->AddView(pages[i]);
		if (!pages.empty() && pages.back() == oldTop) {
			layout->SetVisibleItem((int32)pages.size() - 1);
			StackChanged();
			return;
		}
		if (!pages.empty()) {
			Detail::PageWillAppear(pages.back(), false);
			layout->SetVisibleItem((int32)pages.size() - 1);
			Detail::PageDidAppear(pages.back(), false);
		}
		StackChanged();
	}

	int32 CountPages() const
	{
		// a page sliding away after Back() is no longer in the stack (it is
		// the last item until the slide ends)
		int32 count
			= const_cast<NavigationStack*>(this)->CardLayout()->CountItems();
		return fAnimating != NULL && fDeleteOutgoing ? count - 1 : count;
	}

	BView* PageAt(int32 index) const
	{
		BLayoutItem* item = const_cast<NavigationStack*>(this)->CardLayout()
			->ItemAt(index);
		return item != NULL ? item->View() : NULL;
	}

	BView* TopPage() const { return PageAt(CountPages() - 1); }

	int32 IndexOf(BView* page) const
	{
		for (int32 i = 0; i < CountPages(); i++) {
			if (PageAt(i) == page)
				return i;
		}
		return -1;
	}

	bool IsAnimating() const { return fAnimating != NULL; }

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what == 'mVnv') {
			// Stopping the runner leaves ticks already queued on the window.
			if (!IsAnimating())
				return;
			float t = (system_time() - fStart) / (float)Motion::Transition;
			float travel = _SlideDistance();
			float eased = Detail::EaseOut(t);
			if (fForward) {
				// The incoming page covers the outgoing page as it recedes.
				fAnimating->MoveTo(roundf(travel * (1 - eased)), 0);
				fOutgoing->MoveTo(roundf(-travel * 0.3f * eased), 0);
			} else {
				fOutgoing->MoveTo(roundf(travel * eased), 0);
				fAnimating->MoveTo(roundf(-travel * 0.3f * (1 - eased)), 0);
			}
			if (t >= 1)
				_Finish();
			return;
		}
		NavigationView::MessageReceived(message);
	}

	virtual void DetachedFromWindow()
	{
		_Finish();
		NavigationView::DetachedFromWindow();
	}

protected:
	// Called after each push, pop or replacement.
	virtual void StackChanged() {}

private:
	static bool IsHidden(const BView* view) { return view->IsHidden(view); }

	float _SlideDistance() const
	{
		float width = Bounds().Width() + 1;
		return Detail::IsRightToLeft() ? -width : width;
	}

	void _Slide(BView* incoming, BView* outgoing, bool forward,
		bool deleteOutgoing)
	{
		// lay the new page out now, then show the old one beside it
		Layout(true);
		fAnimating = incoming;
		fOutgoing = outgoing;
		fForward = forward;
		fDeleteOutgoing = deleteOutgoing;
		if (IsHidden(outgoing))
			outgoing->Show();
		if (ReduceMotion()) {
			_Finish();
			return;
		}
		float travel = _SlideDistance();
		incoming->MoveTo(forward ? travel : roundf(-travel * 0.3f), 0);
		fStart = system_time();
		fTicker.Start(this, 'mVnv');
	}

	void _Finish()
	{
		if (fAnimating == NULL)
			return;
		fTicker.Stop();
		BView* incoming = fAnimating;
		BView* outgoing = fOutgoing;
		fAnimating = NULL;
		fOutgoing = NULL;
		incoming->MoveTo(0, 0);
		outgoing->MoveTo(0, 0);
		if (!IsHidden(outgoing))
			outgoing->Hide();
		if (fDeleteOutgoing) {
			CardLayout()->RemoveView(outgoing);
			// RemoveView shows nothing; it was hidden by the card layout
			// and once more above
			Detail::PageDidDisappear(outgoing, true);
			delete outgoing;
		} else
			Detail::PageDidDisappear(outgoing, true);
		Detail::PageDidAppear(incoming, true);
		InvalidateLayout();
	}

	Detail::Ticker fTicker;
	BView* fAnimating;
	BView* fOutgoing;
	bool fDeleteOutgoing;
	bool fForward;
	bigtime_t fStart = 0;
};


// #pragma mark - NavigationController (version 5)

namespace Detail {

// Escape (or Command-[) goes back, unless the focus is in text.
class BackKeyFilter : public BMessageFilter {
public:
	BackKeyFilter(NavigationController* controller)
		: BMessageFilter(B_KEY_DOWN), fController(controller) {}

	virtual filter_result Filter(BMessage* message, BHandler** target);

	NavigationController* fController;
};

} // namespace Detail


// A navigation bar over a NavigationStack (UINavigationController): the
// bar shows the top page's title, a Back button with the title of the page
// below (or the page's left item) and the page's right item. Pages that are
// NavigationPages fill the bar in; other views get their Name() as title.
class NavigationController : public BGroupView {
public:
	NavigationController(const char* name, BView* root = NULL)
		:
		BGroupView(name, B_VERTICAL, 0),
		fBarHidden(false)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		fBar = new MetalBar("navigation bar", B_MOBILE_TOP_BAR);
		fBack = new MetalButton("back", "", new BMessage('mVbk'),
			B_BACK_BUTTON);
		fTitle = new TitleView("title");
		fLeftSlot = new BGroupView(B_HORIZONTAL, 0);
		fRightSlot = new BGroupView(B_HORIZONTAL, 0);
		fLeftSlot->SetViewColor(B_TRANSPARENT_COLOR);
		fRightSlot->SetViewColor(B_TRANSPARENT_COLOR);
		fLeftSlot->GroupLayout()->AddView(fBack);
		fBar->GroupLayout()->AddView(fLeftSlot, 0);
		fBar->GroupLayout()->AddView(fTitle, 1);
		fBar->GroupLayout()->AddView(fRightSlot, 0);
		fStack = new OwnedStack(this);
		GroupLayout()->AddView(fBar);
		GroupLayout()->AddView(fStack, 1);
		if (root != NULL)
			fStack->Push(root, false);
	}

	NavigationStack* Stack() const { return fStack; }
	MetalBar* NavigationBar() const { return fBar; }

	bool Push(BView* page, bool animated = true)
	{
		return fStack->Push(page, animated);
	}

	bool Back(bool animated = true) { return fStack->Back(animated); }
	bool PopTo(BView* page, bool animated = true)
		{ return fStack->PopTo(page, animated); }
	bool PopToRoot(bool animated = true) { return fStack->PopToRoot(animated); }
	void SetPages(const std::vector<BView*>& pages) { fStack->SetPages(pages); }
	int32 CountPages() const { return fStack->CountPages(); }
	BView* TopPage() const { return fStack->TopPage(); }
	BView* PageAt(int32 index) const { return fStack->PageAt(index); }

	void SetBarHidden(bool hidden)
	{
		if (hidden == fBarHidden)
			return;
		fBarHidden = hidden;
		if (hidden)
			fBar->Hide();
		else
			fBar->Show();
	}

	bool IsBarHidden() const { return fBarHidden; }

	virtual ~NavigationController()
	{
		// The bar goes first (it is the first child) and would take the
		// top page's items, which are the page's own, with it: they come out
		// of the bar here, and the pages delete them.
		_EmptySlots();
		if (fBack->Parent() == NULL)
			delete fBack;
	}

	// Shows the top page's title and items; pages call it when they change.
	void UpdateBar()
	{
		BView* top = fStack->TopPage();
		NavigationPage* page = dynamic_cast<NavigationPage*>(top);
		fTitle->SetTitle(page != NULL ? page->Title()
			: top != NULL ? top->Name() : "");
		// take the last page's items out of the bar (they stay its own)
		_EmptySlots();
		int32 count = fStack->CountPages();
		BView* left = page != NULL ? page->LeftItem() : NULL;
		if (left == NULL && count > 1 && (page == NULL || !page->HidesBackButton())) {
			BView* below = fStack->PageAt(count - 2);
			NavigationPage* belowPage = dynamic_cast<NavigationPage*>(below);
			BString title = belowPage != NULL ? belowPage->BackTitle()
				: below->Name();
			BFont font(be_bold_font);
			if (font.StringWidth(title.String()) > TargetSize() * 3)
				title = Detail::KitString("Back");
			fBack->SetLabel(title.String());
			left = fBack;
		}
		BView* right = page != NULL ? page->RightItem() : NULL;
		if (Detail::IsRightToLeft())
			std::swap(left, right);
		if (left != NULL)
			fLeftSlot->GroupLayout()->AddView(left);
		if (right != NULL)
			fRightSlot->GroupLayout()->AddView(right);
		fBar->InvalidateLayout(true);
	}

	virtual void AttachedToWindow()
	{
		BGroupView::AttachedToWindow();
		fBack->SetTarget(this);
		fFilter = new Detail::BackKeyFilter(this);
		Window()->AddCommonFilter(fFilter);
		UpdateBar();
	}

	virtual void DetachedFromWindow()
	{
		if (fFilter != NULL) {
			Window()->RemoveCommonFilter(fFilter);
			delete fFilter;
			fFilter = NULL;
		}
		BGroupView::DetachedFromWindow();
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what == 'mVbk') {
			fStack->Back(true);
			return;
		}
		BGroupView::MessageReceived(message);
	}

private:
	void _EmptySlots()
	{
		_EmptySlot(fLeftSlot);
		_EmptySlot(fRightSlot);
	}

	// Items stay owned by their pages.
	static void _EmptySlot(BGroupView* slot)
	{
		BGroupLayout* layout = slot->GroupLayout();
		while (layout->CountItems() > 0) {
			BLayoutItem* item = layout->ItemAt(layout->CountItems() - 1);
			BView* view = item->View();
			if (view != NULL && view != slot && view->Parent() == slot
				&& slot->RemoveChild(view))
				continue;
			layout->RemoveItem(item);
			if (view == NULL)
				delete item;
		}
		while (slot->CountChildren() > 0)
			slot->RemoveChild(slot->ChildAt(slot->CountChildren() - 1));
	}

	class OwnedStack : public NavigationStack {
	public:
		OwnedStack(NavigationController* owner)
			: NavigationStack("pages"), fOwner(owner) {}

	protected:
		virtual void StackChanged() { fOwner->UpdateBar(); }

	private:
		NavigationController* fOwner;
	};

	MetalBar* fBar;
	MetalButton* fBack;
	TitleView* fTitle;
	BGroupView* fLeftSlot;
	BGroupView* fRightSlot;
	OwnedStack* fStack;
	bool fBarHidden;
	Detail::BackKeyFilter* fFilter = NULL;
};


inline filter_result
Detail::BackKeyFilter::Filter(BMessage* message, BHandler** target)
{
	const char* bytes;
	if (message->FindString("bytes", &bytes) != B_OK)
		return B_DISPATCH_MESSAGE;
	uint32 modifiers = message->GetInt32("modifiers", 0);
	bool escape = bytes[0] == B_ESCAPE && bytes[1] == '\0';
	bool command = bytes[0] == '[' && (modifiers & B_COMMAND_KEY) != 0;
	if (!escape && !command)
		return B_DISPATCH_MESSAGE;
	BWindow* window = dynamic_cast<BWindow*>(Looper());
	if (window == NULL || fController->IsHidden(fController))
		return B_DISPATCH_MESSAGE;
	if (escape && dynamic_cast<BTextView*>(window->CurrentFocus()) != NULL)
		return B_DISPATCH_MESSAGE;
	return fController->Back(true) ? B_SKIP_MESSAGE : B_DISPATCH_MESSAGE;
}


inline NavigationController*
NavigationPage::Controller() const
{
	for (BView* parent = Parent(); parent != NULL; parent = parent->Parent()) {
		if (NavigationController* controller
				= dynamic_cast<NavigationController*>(parent))
			return controller;
	}
	return NULL;
}


inline void
NavigationPage::SetTitle(const char* title)
{
	fTitle = title;
	if (NavigationController* controller = Controller())
		controller->UpdateBar();
}


inline void
NavigationPage::SetLeftItem(BView* item)
{
	if (fLeft != NULL && fLeft->Parent() != NULL)
		fLeft->RemoveSelf();
	delete fLeft;
	fLeft = item;
	if (NavigationController* controller = Controller())
		controller->UpdateBar();
}


inline void
NavigationPage::SetRightItem(BView* item)
{
	if (fRight != NULL && fRight->Parent() != NULL)
		fRight->RemoveSelf();
	delete fRight;
	fRight = item;
	if (NavigationController* controller = Controller())
		controller->UpdateBar();
}


inline void
NavigationPage::SetHidesBackButton(bool hides)
{
	fHidesBackButton = hides;
	if (NavigationController* controller = Controller())
		controller->UpdateBar();
}


// #pragma mark - TabBarView and TabbedView (version 5)

// A command group along the bottom, with an icon above each label.
// A tap selects a tab and sends the message with "index".
class TabBarView : public Detail::InteractiveControl {
public:
	virtual ~TabBarView() { Detail::DetachAccessible(this); }

	virtual void AttachedToWindow()
	{
		BControl::AttachedToWindow();
#ifdef B_MOBILE_KIT_ACCESSIBILITY
		Detail::AttachChoices(this, B_ACCESSIBLE_ROLE_TAB_LIST);
#endif
	}

	virtual void DetachedFromWindow()
	{
		Detail::DetachAccessible(this);
		BControl::DetachedFromWindow();
	}

	TabBarView(const char* name, BMessage* message)
		:
		InteractiveControl(name, NULL, message, B_WILL_DRAW | B_NAVIGABLE
			| B_FULL_UPDATE_ON_RESIZE),
		fPressed(-1)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	int32 AddItem(const char* label, Glyph glyph = B_GLYPH_NONE)
	{
		Item item;
		item.label = label;
		item.glyph = glyph;
		fItems.push_back(item);
		Invalidate();
		return (int32)fItems.size() - 1;
	}

	void SetItemIcon(int32 index, const Icon& icon)
	{
		if (_Valid(index)) {
			fItems[index].icon = icon;
			Invalidate();
		}
	}

	void SetItemLabel(int32 index, const char* label)
	{
		if (_Valid(index)) {
			fItems[index].label = label;
			Invalidate();
		}
	}

	void SetItemGlyph(int32 index, Glyph glyph)
	{
		if (_Valid(index)) {
			fItems[index].glyph = glyph;
			Invalidate();
		}
	}

	void SetBadge(int32 index, const char* badge, Tone tone = B_TONE_NEUTRAL)
	{
		if (_Valid(index)) {
			fItems[index].badgeTone = tone;
			fItems[index].badge = badge;
			Invalidate();
		}
	}

	void SetItemEnabled(int32 index, bool enabled)
	{
		if (_Valid(index)) {
			fItems[index].enabled = enabled;
			Invalidate();
		}
	}

	void RemoveAllItems() { fItems.clear(); SetValue(0); Invalidate(); }

	int32 CountItems() const { return (int32)fItems.size(); }

	void Select(int32 index)
	{
		if (_Valid(index))
			SetValue(index);
	}

	int32 Selected() const { return Value(); }

	virtual BSize MinSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(TargetSize() * std::max((int32)2, (int32)fItems.size()),
				_Height()));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, _Height()));
	}

	virtual BSize PreferredSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitPreferredSize(),
			BSize(MinSize().width, _Height()));
	}

	virtual void Draw(BRect update)
	{
		BRect bounds = Bounds();
		const Skin& skin = CurrentSkin();
		SetHighColor(skin.pageBottom);
		FillRect(bounds);
		if (fItems.empty())
			return;
		// The painted group and hit regions use the same slots, including
		// when the group is narrower than the window or the order reverses.
		BRect group = _ItemRect(0) | _ItemRect((int32)fItems.size() - 1);
		group.InsetBy(2, 2);
		float radius = group.Height() / 2;
		FillGradient(this, group, MixColors(skin.stage, skin.barTop, 0.22f),
			skin.stage, radius);
		float size = be_plain_font->Size();
		rgb_color top = skin.fillTop, bottom = skin.fillBottom;
		Detail::TintColors(top, bottom);
		for (int32 i = 0; i < (int32)fItems.size(); i++) {
			BRect cell = _ItemRect(i);
			Item& item = fItems[i];
			bool selected = i == Value();
			BRect face = cell.InsetByCopy(4, 4);
			if (selected || i == fPressed) {
				float r = face.Height() / 2;
				if (selected && IsEnabled() && Detail::Focused(this)) {
					SetHighColor(Detail::ActiveText());
					FillRoundRect(face.InsetByCopy(-2, -2), r + 2, r + 2);
				}
				rgb_color color = selected ? bottom : skin.stage;
				if (i == fPressed)
					color = MixColors(color, skin.stage, 0.3f);
				FillGradient(this, face, selected ? top : color, color, r);
			}
			float glyph = floorf(cell.Height() * 0.46f);
			BRect box(0, 0, glyph, glyph);
			box.OffsetTo(floorf((cell.left + cell.right - glyph) / 2),
				cell.top + floorf(cell.Height() * 0.1f));
			bool enabled = IsEnabled() && item.enabled;
			rgb_color ink = selected ? Detail::ActiveText()
				: make_color(213, 224, 225);
			if (!enabled)
				ink.alpha = 120;
			if (item.icon.IsSet())
				item.icon.Draw(this, box, ink);
			else
				DrawGlyph(this, item.glyph, box, ink);
			BFont font(be_bold_font);
			font.SetSize(ceilf(size * 0.78f));
			SetFont(&font);
			BString label(item.label);
			font.TruncateString(&label, B_TRUNCATE_END, cell.Width() - 4);
			DrawCentered(this, label.String(), BRect(cell.left, box.bottom
				+ 1, cell.right, cell.bottom - 3), ink,
				Detail::MakeColor(0, 0, 0, 0));
			if (!item.badge.IsEmpty())
				DrawBadge(this, item.badge.String(), BPoint(box.right + glyph
					* 0.35f, box.top + 1), item.badgeTone);
		}
	}

	virtual void MouseDown(BPoint where)
	{
		if (!IsEnabled())
			return;
		fPressed = _ItemAt(where);
		if (fPressed >= 0 && !fItems[fPressed].enabled)
			fPressed = -1;
		if (fPressed >= 0) {
			SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
			Invalidate();
		}
	}

	virtual void MouseUp(BPoint where)
	{
		int32 index = fPressed;
		fPressed = -1;
		Invalidate();
		if (index >= 0 && _ItemAt(where) == index)
			_Choose(index);
	}

	virtual void KeyDown(const char* bytes, int32 numBytes)
	{
		if (!IsEnabled())
			return;
		if (IsEnabled() && numBytes == 1 && !fItems.empty()) {
			int32 direction = 0;
			if (bytes[0] == B_LEFT_ARROW)
				direction = Detail::IsRightToLeft() ? 1 : -1;
			else if (bytes[0] == B_RIGHT_ARROW)
				direction = Detail::IsRightToLeft() ? -1 : 1;
			if (direction != 0) {
				int32 index = Value() + direction;
				while (_Valid(index) && !fItems[index].enabled)
					index += direction;
				if (_Valid(index))
					_Choose(index);
				return;
			}
		}
		BControl::KeyDown(bytes, numBytes);
	}

private:
#ifdef B_MOBILE_KIT_ACCESSIBILITY
	friend class Detail::ChoiceAccessible<TabBarView>;

	int32 _ChoiceCount() const { return CountItems(); }

	void _DescribeChoice(int32 index, Detail::AccessibleChoice& item)
	{
		const Item& tab = fItems[index];
		item.name = tab.label.IsEmpty() ? Detail::GlyphName(tab.glyph) : tab.label.String();
		item.value = tab.badge;
		item.frame = _ItemRect(index);
		item.role = B_ACCESSIBLE_ROLE_TAB;
		item.states = B_ACCESSIBLE_STATE_SELECTABLE;
		if (Selected() == index)
			item.states |= B_ACCESSIBLE_STATE_SELECTED;
		if (!IsEnabled() || !tab.enabled)
			item.states |= B_ACCESSIBLE_STATE_DISABLED;
	}

	void _ActOnChoice(int32 index, bool close, accessible_action action)
	{
		_Choose(index);
	}
#endif

	struct Item {
		BString label;
		Glyph glyph = B_GLYPH_NONE;
		Icon icon;
		BString badge;
		Tone badgeTone = B_TONE_NEUTRAL;
		bool enabled = true;
	};

	bool _Valid(int32 index) const
	{
		return index >= 0 && index < (int32)fItems.size();
	}

	static float _Height() { return ceilf(TargetSize() * 1.1f); }

	BRect _ItemRect(int32 index) const
	{
		BRect bounds = Bounds();
		int32 count = std::max((int32)1, (int32)fItems.size());
		// on a wide bar the tabs stay together in the middle
		float width = fminf((bounds.Width() + 1) / count, TargetSize() * 2.6f);
		float left = floorf((bounds.left + bounds.right + 1 - width * count) / 2);
		int32 slot = Detail::IsRightToLeft() ? count - 1 - index : index;
		return BRect(floorf(left + slot * width), bounds.top + 1,
			floorf(left + (slot + 1) * width) - 1, bounds.bottom);
	}

	int32 _ItemAt(BPoint where) const
	{
		for (int32 i = 0; i < (int32)fItems.size(); i++) {
			if (_ItemRect(i).Contains(where))
				return i;
		}
		return -1;
	}

	void _Choose(int32 index)
	{
		SetValue(index);
		if (Message() != NULL) {
			BMessage message(*Message());
			message.AddInt32("index", index);
			Invoke(&message);
		}
	}

	std::vector<Item> fItems;
	int32 fPressed;

	virtual BRect FeedbackBounds(BPoint point)
	{
		int32 index = _ItemAt(point);
		return _Valid(index) && fItems[index].enabled
			? _ItemRect(index).InsetByCopy(4, 4) : BRect();
	}
};


// Pages behind a TabBarView (UITabBarController): each tab keeps its page
// alive. More than fit (five on a phone) put the last ones under a More tab
// that lists them. The message goes with "index" when the tab changes; the
// pages can be NavigationControllers.
class TabbedView : public BGroupView {
public:
	TabbedView(const char* name, BMessage* message = NULL)
		:
		BGroupView(name, B_VERTICAL, 0),
		fMessage(message),
		fSelected(-1),
		fMorePage(NULL),
		fMoreList(NULL),
		fMoreIndex(-1)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		fCards = new BCardView("tab pages");
		fBar = new TabBarView("tab bar", new BMessage('mVtb'));
		GroupLayout()->AddView(fCards, 1);
		GroupLayout()->AddView(fBar);
	}

	virtual ~TabbedView()
	{
		delete fMessage;
	}

	void SetTarget(const BMessenger& target) { fTarget = target; }

	// The view is the tabbed view's from now on.
	int32 AddTab(BView* page, const char* label, Glyph glyph = B_GLYPH_NONE)
	{
		Tab tab;
		tab.page = page;
		tab.label = label;
		tab.glyph = glyph;
		fTabs.push_back(tab);
		fCards->CardLayout()->AddView(page);
		_Rebuild();
		if (fSelected < 0)
			Select(0);
		return (int32)fTabs.size() - 1;
	}

	void SetTabIcon(int32 index, const Icon& icon)
	{
		if (index < 0 || index >= (int32)fTabs.size())
			return;
		fTabs[index].icon = icon;
		fTabs[index].hasIcon = true;
		_Rebuild();
	}

	void SetBadge(int32 index, const char* badge, Tone tone = B_TONE_NEUTRAL)
	{
		if (index < 0 || index >= (int32)fTabs.size())
			return;
		fTabs[index].badgeTone = tone;
		fTabs[index].badge = badge;
		_Rebuild();
	}

	int32 CountTabs() const { return (int32)fTabs.size(); }
	BView* PageAt(int32 index) const
	{
		return index >= 0 && index < (int32)fTabs.size() ? fTabs[index].page
			: NULL;
	}

	int32 Selected() const { return fSelected; }
	TabBarView* TabBar() const { return fBar; }

	// How many tabs show before More takes the rest (5 by default, as on
	// a phone; 8 suits a tablet).
	void SetMaxVisibleTabs(int32 count)
	{
		fMaxVisible = std::max((int32)2, count);
		_Rebuild();
	}

	void Select(int32 index)
	{
		if (index < 0 || index >= (int32)fTabs.size())
			return;
		BView* old = fSelected >= 0 ? fTabs[fSelected].page : NULL;
		if (old != NULL && fSelected != index)
			Detail::PageWillDisappear(old, false);
		Detail::PageWillAppear(fTabs[index].page, false);
		fSelected = index;
		fCards->CardLayout()->SetVisibleItem(fCards->CardLayout()->IndexOfView(
			fTabs[index].page));
		if (old != NULL && old != fTabs[index].page)
			Detail::PageDidDisappear(old, false);
		Detail::PageDidAppear(fTabs[index].page, false);
		int32 visible = _VisibleCount();
		fBar->Select(index < visible ? index : fMoreIndex);
	}

	virtual void AttachedToWindow()
	{
		BGroupView::AttachedToWindow();
		fBar->SetTarget(this);
		if (fMoreList != NULL)
			fMoreList->SetTarget(this);
	}

	virtual void MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case 'mVtb':
			{
				int32 index = message->GetInt32("index", 0);
				if (index == fMoreIndex && fMoreIndex >= 0) {
					_ShowMore();
					return;
				}
				_Choose(index);
				return;
			}
			case 'mVmr':
			{
				int32 row = fMoreList->CurrentSelection();
				if (row >= 0) {
					fMoreList->DeselectAll();
					_Choose(_VisibleCount() + row);
				}
				return;
			}
		}
		BGroupView::MessageReceived(message);
	}

private:
	struct Tab {
		BView* page = NULL;
		BString label;
		Glyph glyph = B_GLYPH_NONE;
		Icon icon;
		bool hasIcon = false;
		BString badge;
		Tone badgeTone = B_TONE_NEUTRAL;
	};

	int32 _VisibleCount() const
	{
		if ((int32)fTabs.size() <= fMaxVisible)
			return (int32)fTabs.size();
		return fMaxVisible - 1;
	}

	void _Rebuild()
	{
		fBar->RemoveAllItems();
		int32 visible = _VisibleCount();
		for (int32 i = 0; i < visible; i++) {
			fBar->AddItem(fTabs[i].label.String(), fTabs[i].glyph);
			if (fTabs[i].hasIcon)
				fBar->SetItemIcon(i, fTabs[i].icon);
			fBar->SetBadge(i, fTabs[i].badge.String(), fTabs[i].badgeTone);
		}
		fMoreIndex = -1;
		if (visible < (int32)fTabs.size()) {
			fMoreIndex = fBar->AddItem(Detail::KitString("More"),
				B_GLYPH_MORE);
			if (fMorePage == NULL) {
				fMoreList = new BListView("more");
				fMoreList->SetInvocationMessage(new BMessage('mVmr'));
				fMoreList->SetSelectionMessage(new BMessage('mVmr'));
				if (Window() != NULL)
					fMoreList->SetTarget(this);
				fMorePage = new BGroupView(B_VERTICAL, 0);
				fMorePage->SetName(Detail::KitString("More"));
				fMorePage->GroupLayout()->AddView(Scroll("more scroll", fMoreList));
				fCards->CardLayout()->AddView(fMorePage);
			}
			while (fMoreList->CountItems() > 0)
				delete fMoreList->RemoveItem(fMoreList->CountItems() - 1);
			for (size_t i = visible; i < fTabs.size(); i++) {
				BString label = fTabs[i].label;
				if (!fTabs[i].badge.IsEmpty())
					label << "  (" << fTabs[i].badge << ")";
				fMoreList->AddItem(new ListItem(label.String()));
			}
		}
		if (fSelected >= 0)
			fBar->Select(fSelected < visible ? fSelected : fMoreIndex);
	}

	void _ShowMore()
	{
		BView* old = fSelected >= 0 ? fTabs[fSelected].page : NULL;
		if (old != NULL)
			Detail::PageWillDisappear(old, false);
		fCards->CardLayout()->SetVisibleItem(
			fCards->CardLayout()->IndexOfView(fMorePage));
		if (old != NULL)
			Detail::PageDidDisappear(old, false);
		fSelected = -1;
		fBar->Select(fMoreIndex);
	}

	void _Choose(int32 index)
	{
		bool same = index == fSelected;
		Select(index);
		if (same) {
			// a second tap on the lit tab goes back to its first page
			if (NavigationController* controller
					= dynamic_cast<NavigationController*>(fTabs[index].page))
				controller->PopToRoot(true);
			else if (NavigationStack* stack
					= dynamic_cast<NavigationStack*>(fTabs[index].page))
				stack->PopToRoot(true);
			return;
		}
		if (fMessage != NULL) {
			BMessage message(*fMessage);
			message.AddInt32("index", index);
			message.AddPointer("source", this);
			BMessenger target = fTarget.IsValid() ? fTarget
				: BMessenger(Window());
			target.SendMessage(&message);
		}
	}

	BCardView* fCards;
	TabBarView* fBar;
	BMessage* fMessage;
	BMessenger fTarget;
	std::vector<Tab> fTabs;
	int32 fSelected;
	int32 fMaxVisible = 5;
	BGroupView* fMorePage;
	BListView* fMoreList;
	int32 fMoreIndex;
};


// #pragma mark - SplitView (version 5)

/*!	What a tablet's detail column shows while nothing is chosen: the
	application's icon, faint, in the middle.
*/
class EmptyDetailView : public BView {
public:
	EmptyDetailView()
		:
		BView("empty detail", B_WILL_DRAW | B_FRAME_EVENTS),
		fIcon(NULL)
	{
		SetViewUIColor(B_LIST_BACKGROUND_COLOR);
		SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
		app_info info;
		if (be_app != NULL && be_app->GetAppInfo(&info) == B_OK) {
			float size = ceilf(BMobileKit::TargetSize() * 2.4f);
			BBitmap* icon = new BBitmap(BRect(0, 0, size - 1, size - 1),
				B_RGBA32);
			// From the executable's resources as well: a copied binary
			// may have no icon attribute
			BFile file(&info.ref, B_READ_ONLY);
			BAppFileInfo appInfo(&file);
			appInfo.SetInfoLocation(B_USE_BOTH_LOCATIONS);
			if (appInfo.GetIcon(icon, (icon_size)(int32)size) == B_OK) {
				// faint: a quarter of its opacity
				uint8* bits = (uint8*)icon->Bits();
				for (int32 i = 3; i < (int32)icon->BitsLength(); i += 4)
					bits[i] = bits[i] / 4;
				fIcon = icon;
			} else
				delete icon;
		}
	}

	virtual ~EmptyDetailView()
	{
		delete fIcon;
	}

	virtual void Draw(BRect updateRect)
	{
		if (fIcon == NULL)
			return;
		BRect bounds = Bounds();
		BRect icon = fIcon->Bounds();
		icon.OffsetTo(floorf((bounds.Width() - icon.Width()) / 2),
			floorf((bounds.Height() - icon.Height()) / 2));
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		DrawBitmap(fIcon, icon);
	}

	virtual void FrameResized(float width, float height)
	{
		Invalidate();
	}

private:
	BBitmap*	fIcon;
};


// A list beside its detail on a tablet, one at a time on a phone
// (UISplitViewController). Wide enough (IsCompactWidth() false), the master
// takes a third of the width (at least seven touch targets) and the detail
// the rest; narrow, the master fills it until ShowDetail(true) and Back
// brings it back. CollapsedChanged() tells when it switches.
class SplitView : public BView {
public:
	SplitView(const char* name, BView* master, BView* detail = NULL)
		:
		BView(name, B_WILL_DRAW | B_FRAME_EVENTS),
		fMaster(master),
		fDetail(detail != NULL ? detail : new EmptyDetailView),
		fFraction(0.36f),
		fShowingDetail(false),
		fCollapsed(-1)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		AddChild(fMaster);
		AddChild(fDetail);
	}

	BView* MasterView() const { return fMaster; }
	BView* DetailView() const { return fDetail; }

	// Replaces the detail view; deletes the old one.
	void SetDetail(BView* detail)
	{
		if (detail == fDetail)
			return;
		RemoveChild(fDetail);
		delete fDetail;
		fDetail = detail != NULL ? detail : new EmptyDetailView;
		AddChild(fDetail);
		_Place();
	}

	void SetSplitEnabled(bool enabled)
	{
		fSplitEnabled = enabled;
		_Place();
	}

	void SetMasterFraction(float fraction)
	{
		fFraction = fmaxf(0.2f, fminf(0.6f, fraction));
		_Place();
	}

	// On a phone, shows the detail in place of the master (or back).
	void ShowDetail(bool show)
	{
		fShowingDetail = show;
		_Place();
	}

	bool IsShowingDetail() const { return fShowingDetail; }
	bool IsCollapsed() const { return fCollapsed == 1; }

	virtual BSize MinSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(TargetSize() * 6, TargetSize() * 4));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
	}

	virtual void FrameResized(float width, float height) { _Place(); }
	virtual void DoLayout() { _Place(); }
	virtual void AttachedToWindow() { BView::AttachedToWindow(); _Place(); }

	virtual void Draw(BRect update)
	{
		if (IsCollapsed())
			return;
		SetHighColor(MixColors(ViewColor(), make_color(0, 0, 0), 0.25f));
		BRect divider = _Divider();
		FillRect(divider);
	}

protected:
	virtual void CollapsedChanged(bool collapsed) {}

private:
	BRect _Divider() const
	{
		BRect bounds = Bounds();
		float width = fmaxf(TargetSize() * 7, floorf((bounds.Width() + 1)
			* fFraction));
		float x = Detail::IsRightToLeft() ? bounds.right - width : bounds.left
			+ width;
		return BRect(x, bounds.top, x, bounds.bottom);
	}

	void _Place()
	{
		BRect bounds = Bounds();
		bool collapsed = !fSplitEnabled || IsCompactWidth(bounds.Width() + 1);
		if (collapsed) {
			fMaster->MoveTo(bounds.LeftTop());
			fMaster->ResizeTo(bounds.Width(), bounds.Height());
			fDetail->MoveTo(bounds.LeftTop());
			fDetail->ResizeTo(bounds.Width(), bounds.Height());
			_SetHidden(fMaster, fShowingDetail);
			_SetHidden(fDetail, !fShowingDetail);
		} else {
			BRect divider = _Divider();
			BRect master(bounds.left, bounds.top, divider.left - 1,
				bounds.bottom);
			BRect detail(divider.right + 1, bounds.top, bounds.right,
				bounds.bottom);
			if (Detail::IsRightToLeft()) {
				master = BRect(divider.right + 1, bounds.top, bounds.right,
					bounds.bottom);
				detail = BRect(bounds.left, bounds.top, divider.left - 1,
					bounds.bottom);
			}
			fMaster->MoveTo(master.LeftTop());
			fMaster->ResizeTo(master.Width(), master.Height());
			fDetail->MoveTo(detail.LeftTop());
			fDetail->ResizeTo(detail.Width(), detail.Height());
			_SetHidden(fMaster, false);
			_SetHidden(fDetail, false);
		}
		Invalidate();
		if ((int32)collapsed != fCollapsed) {
			fCollapsed = collapsed;
			CollapsedChanged(collapsed);
		}
	}

	static void _SetHidden(BView* view, bool hidden)
	{
		if (hidden && !view->IsHidden(view))
			view->Hide();
		else if (!hidden && view->IsHidden(view))
			view->Show();
	}

	BView* fMaster;
	BView* fDetail;
	float fFraction;
	bool fSplitEnabled = true;
	bool fShowingDetail;
	int32 fCollapsed;
};


// #pragma mark - Modal pages (version 5)

enum ModalStyle {
	B_MODAL_AUTOMATIC,		// full screen on a phone, a form sheet on a tablet
	B_MODAL_FULL_SCREEN,	// covers the owner window
	B_MODAL_FORM_SHEET,		// a centred card over the dimmed owner
	B_MODAL_PAGE_SHEET		// the owner's height, a readable width
};


// A page presented over a window (presentViewController): it slides up
// from the bottom, blocks the owner, and stays out of the task switcher.
// It holds a NavigationController, so the page can push further pages and
// give the bar a Cancel and a Done button (NavigationPage items). Close it
// with DismissModal(page) or Dismiss().
class ModalWindow : public BWindow {
public:
	ModalWindow(BWindow* owner, BView* page, ModalStyle style)
		:
		BWindow(BRect(0, 0, 100, 100), page->Name(), B_NO_BORDER_WINDOW_LOOK,
			B_MODAL_SUBSET_WINDOW_FEEL, B_NOT_MOVABLE | B_NOT_ZOOMABLE
				| B_NOT_MINIMIZABLE | B_ASYNCHRONOUS_CONTROLS
				| B_AUTO_UPDATE_SIZE_LIMITS),
		fOwner(owner),
		fStyle(style)
	{
		AddToSubset(owner);
		fController = new NavigationController("modal", page);
		BGroupLayout* layout = new BGroupLayout(B_VERTICAL, 0);
		SetLayout(layout);
		layout->AddView(fController);
		if (fStyle == B_MODAL_AUTOMATIC) {
			fStyle = B_MODAL_FULL_SCREEN;
			if (owner->Lock()) {
				if (!IsCompactWidth(owner->Bounds().Width() + 1))
					fStyle = B_MODAL_FORM_SHEET;
				owner->Unlock();
			}
		}
		fTarget = _TargetFrame();
		MoveTo(fTarget.left, fTarget.top);
		ResizeTo(fTarget.Width(), fTarget.Height());
	}

	NavigationController* Controller() const { return fController; }

	virtual void Show()
	{
		if (ReduceMotion()) {
			BWindow::Show();
			return;
		}
		// from below the owner's bottom edge up into place
		BRect owner = _OwnerFrame();
		MoveTo(fTarget.left, owner.bottom);
		BWindow::Show();
		fStart = system_time();
		fClosing = false;
		BMessage tick('mVmd');
		fRunner = new BMessageRunner(BMessenger(this), &tick, 16667);
	}

	void Dismiss()
	{
		if (fClosing)
			return;
		fClosing = true;
		if (ReduceMotion()) {
			PostMessage(B_QUIT_REQUESTED);
			return;
		}
		fStart = system_time();
		if (fRunner == NULL) {
			BMessage tick('mVmd');
			fRunner = new BMessageRunner(BMessenger(this), &tick, 16667);
		}
	}

	// The shell asks whether this is a window of its own; it is not.
	virtual void MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case 'mVmd':
			{
				float t = (system_time() - fStart) / (float)Motion::Transition;
				float eased = Detail::EaseOut(t);
				BRect owner = _OwnerFrame();
				float from = fClosing ? fTarget.top : owner.bottom;
				float to = fClosing ? owner.bottom : fTarget.top;
				MoveTo(fTarget.left, roundf(from + (to - from) * eased));
				if (t >= 1) {
					delete fRunner;
					fRunner = NULL;
					if (fClosing)
						Quit();
				}
				return;
			}
			case B_MOBILE_WINDOW_QUERY:
			{
				// B_MOBILE_WINDOW_QUERY: a dialog of its owner, not a
				// window for the task switcher
				BMessage reply(B_REPLY);
				reply.AddBool("primary", false);
				reply.AddBool("modal", true);
				message->SendReply(&reply);
				return;
			}
			case B_WINDOW_ACTIVATED:
				break;
		}
		BWindow::MessageReceived(message);
	}

	virtual void Quit()
	{
		delete fRunner;
		fRunner = NULL;
		BWindow::Quit();
	}

private:
	BRect _OwnerFrame() const
	{
		BRect frame;
		if (fOwner->Lock()) {
			frame = fOwner->Frame();
			fOwner->Unlock();
		}
		return frame;
	}

	BRect _TargetFrame() const
	{
		BRect owner = _OwnerFrame();
		float size = be_plain_font->Size();
		switch (fStyle) {
			case B_MODAL_FORM_SHEET:
			{
				float width = fminf(owner.Width() - size * 4, size * 45);
				float height = fminf(owner.Height() - size * 6, size * 48);
				return BRect(0, 0, width, height).OffsetToCopy(
					floorf(owner.left + (owner.Width() - width) / 2),
					floorf(owner.top + (owner.Height() - height) / 2));
			}
			case B_MODAL_PAGE_SHEET:
			{
				float width = fminf(owner.Width(), size * 64);
				return BRect(floorf(owner.left + (owner.Width() - width) / 2),
					owner.top + size, floorf(owner.left + (owner.Width()
						+ width) / 2), owner.bottom);
			}
			default:
				return owner;
		}
	}

	BWindow* fOwner;
	ModalStyle fStyle;
	NavigationController* fController;
	BRect fTarget;
	BMessageRunner* fRunner = NULL;
	bigtime_t fStart = 0;
	bool fClosing = false;
};


// Presents page over owner and returns the window (shown already).
inline ModalWindow*
PresentModal(BWindow* owner, BView* page, ModalStyle style = B_MODAL_AUTOMATIC)
{
	if (owner == NULL || page == NULL)
		return NULL;
	ModalWindow* window = new ModalWindow(owner, page, style);
	window->Show();
	return window;
}


// Closes the modal window the page is in (from the page's window thread).
inline bool
DismissModal(BView* page)
{
	ModalWindow* window = page != NULL
		? dynamic_cast<ModalWindow*>(page->Window()) : NULL;
	if (window == NULL)
		return false;
	window->Dismiss();
	return true;
}


// #pragma mark - TextInput and TextArea (version 5)

enum TextBorder {
	B_TEXT_BORDER_ROUNDED,	// a white field with rounded corners
	B_TEXT_BORDER_LINE,		// a white field with a thin line
	B_TEXT_BORDER_NONE		// no field: for a form row
};


// A one-line text field for touch (UITextField): a placeholder, a clear
// button while there is text, a glyph on the left, secure entry for
// passwords and the keyboard traits. The modification message goes as the
// text changes, the message on Enter; both with "text".
class TextInput : public BControl {
public:
	TextInput(const char* name, const char* placeholder, BMessage* message,
		BMessage* modification = NULL)
		:
		BControl(name, NULL, message, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE
			| B_FRAME_EVENTS),
		fPlaceholder(placeholder),
		fModification(modification),
		fGlyph(B_GLYPH_NONE),
		fBorder(B_TEXT_BORDER_ROUNDED),
		fClearButton(true)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		fEditor = new Editor(this);
		AddChild(fEditor);
	}

	virtual ~TextInput()
	{
		delete fModification;
	}

	const char* Text() const { return fEditor->Text(); }

	// Changes the text without sending a message.
	void SetText(const char* text)
	{
		fEditor->SetQuiet(true);
		fEditor->SetText(text);
		fEditor->SetQuiet(false);
		Invalidate();
	}

	void SetPlaceholder(const char* placeholder)
	{
		fPlaceholder = placeholder;
		fEditor->Invalidate();
	}

	void SetGlyph(Glyph glyph) { fGlyph = glyph; _LayoutEditor(); Invalidate(); }
	void SetBorder(TextBorder border) { fBorder = border; Invalidate(); }
	void SetShowsClearButton(bool shows) { fClearButton = shows; Invalidate(); }

	void SetSecure(bool secure)
	{
		KeyboardTraits traits = GetKeyboardTraits(fEditor);
		traits.secure = secure;
		traits.autocorrect = !secure;
		BMobileKit::SetKeyboardTraits(fEditor, traits);
	}

	void SetKeyboardTraits(const KeyboardTraits& traits)
	{
		BMobileKit::SetKeyboardTraits(fEditor, traits);
	}

	void SetModificationMessage(BMessage* message)
	{
		delete fModification;
		fModification = message;
	}

	BTextView* TextView() const { return fEditor; }

	virtual void MakeFocus(bool focus = true) { fEditor->MakeFocus(focus); }

	virtual void SetEnabled(bool enabled)
	{
		BControl::SetEnabled(enabled);
		fEditor->MakeEditable(enabled);
		Invalidate();
	}

	virtual BSize MinSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(TargetSize() * 3, TargetSize()));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, TargetSize()));
	}

	virtual void AttachedToWindow()
	{
		BControl::AttachedToWindow();
		Detail::InstallKeyboardRoute(Window());
		_LayoutEditor();
	}

	virtual void FrameResized(float width, float height)
	{
		_LayoutEditor();
		Invalidate();
	}

	virtual void Draw(BRect update)
	{
		FillBarBehind(this, update);
		BRect field = VisibleRect(Bounds());
		rgb_color fieldColor = _FieldColor();
		rgb_color text = ui_color(B_DOCUMENT_TEXT_COLOR);
		if (fBorder != B_TEXT_BORDER_NONE) {
			float radius = fBorder == B_TEXT_BORDER_ROUNDED
				? ceilf(field.Height() * 0.3f) : 0;
			SetHighColor(fEditor->IsFocus() ? Detail::RowValueColor()
				: MixColors(fieldColor, text, 0.34f));
			FillRoundRect(field, radius, radius);
			SetHighColor(fieldColor);
			FillRoundRect(field.InsetByCopy(1, 1), fmaxf(0.0f, radius - 1),
				fmaxf(0.0f, radius - 1));
		}
		rgb_color secondary = MixColors(fieldColor, text, IsEnabled() ? 0.62f : 0.4f);
		if (fGlyph != B_GLYPH_NONE)
			DrawGlyph(this, fGlyph, _GlyphRect(), secondary);
		if (_ShowsClear()) {
			BRect clear = _ClearRect();
			DrawGlyph(this, B_GLYPH_CLOSE, clear, secondary);
		}
	}

	virtual void MouseDown(BPoint where)
	{
		if (!IsEnabled())
			return;
		if (_ShowsClear() && _ClearRect().InsetByCopy(-6, -6).Contains(where)) {
			fEditor->SetText("");
			fEditor->MakeFocus(true);
			return;
		}
		fEditor->MakeFocus(true);
	}

	void Modified()
	{
		Invalidate();
		if (fModification == NULL)
			return;
		BMessage message(*fModification);
		message.AddString("text", fEditor->Text());
		Invoke(&message);
	}

	void Entered()
	{
		if (Message() == NULL)
			return;
		BMessage message(*Message());
		message.AddString("text", fEditor->Text());
		Invoke(&message);
	}

private:
	class Editor : public BTextView {
	public:
		explicit Editor(TextInput* owner)
			:
			BTextView(BRect(0, 0, 10, 10), "text", BRect(0, 0, 10, 10),
				B_FOLLOW_NONE, B_WILL_DRAW | B_NAVIGABLE),
			fOwner(owner),
			fQuiet(false)
		{
			SetWordWrap(false);
			DisallowChar(B_ENTER);
			DisallowChar(B_TAB);
		}

		void SetQuiet(bool quiet) { fQuiet = quiet; }

		virtual void Draw(BRect update)
		{
			BTextView::Draw(update);
			if (TextLength() == 0) {
				// BTextView leaves its text's clipping behind
				ConstrainClippingRegion(NULL);
				font_height height;
				be_plain_font->GetHeight(&height);
				rgb_color placeholder = MixColors(ViewColor(),
					ui_color(B_DOCUMENT_TEXT_COLOR), 0.62f);
				SetHighColor(placeholder);
				SetLowColor(ViewColor());
				BString shown(fOwner->fPlaceholder);
				// (the text rect of a view without word wrap is as wide as
				// its text: none)
				be_plain_font->TruncateString(&shown, B_TRUNCATE_END,
					Bounds().Width() - TextRect().left - 2);
				DrawString(shown.String(), BPoint(TextRect().left + 1,
					TextRect().top + ceilf(height.ascent)));
			}
		}

		virtual void MakeFocus(bool focus)
		{
			BTextView::MakeFocus(focus);
			Invalidate();
			fOwner->Invalidate();
		}

		virtual void KeyDown(const char* bytes, int32 numBytes)
		{
			if (numBytes == 1 && bytes[0] == B_ENTER) {
				fOwner->Entered();
				return;
			}
			if (numBytes == 1 && bytes[0] == B_TAB) {
				BView::KeyDown(bytes, numBytes);
				return;
			}
			BTextView::KeyDown(bytes, numBytes);
		}

	protected:
		virtual void InsertText(const char* text, int32 length, int32 offset,
			const text_run_array* runs)
		{
			BTextView::InsertText(text, length, offset, runs);
			if (!fQuiet)
				fOwner->Modified();
		}

		virtual void DeleteText(int32 from, int32 to)
		{
			BTextView::DeleteText(from, to);
			if (!fQuiet)
				fOwner->Modified();
		}

	private:
		TextInput* fOwner;
		bool fQuiet;
	};

	rgb_color _FieldColor() const
	{
		if (fBorder == B_TEXT_BORDER_NONE) {
			for (BView* parent = Parent(); parent != NULL;
					parent = parent->Parent()) {
				if (parent->ViewColor() != B_TRANSPARENT_COLOR)
					return parent->ViewColor();
			}
			return ui_color(B_PANEL_BACKGROUND_COLOR);
		}
		return ui_color(B_DOCUMENT_BACKGROUND_COLOR);
	}

	bool _ShowsClear() const
	{
		return fClearButton && fEditor->TextLength() > 0 && IsEnabled()
			&& fEditor->IsFocus();
	}

	BRect _GlyphRect() const
	{
		BRect field = VisibleRect(Bounds());
		float glyph = floorf(field.Height() * 0.62f);
		float left = field.left + floorf(field.Height() * 0.3f);
		float top = floorf((field.top + field.bottom - glyph) / 2);
		return BRect(left, top, left + glyph, top + glyph);
	}

	BRect _ClearRect() const
	{
		BRect field = VisibleRect(Bounds());
		float glyph = floorf(field.Height() * 0.48f);
		float right = field.right - floorf(field.Height() * 0.26f);
		float top = floorf((field.top + field.bottom - glyph) / 2);
		return BRect(right - glyph, top, right, top + glyph);
	}

	void _LayoutEditor()
	{
		BRect field = VisibleRect(Bounds());
		font_height height;
		be_plain_font->GetHeight(&height);
		float line = ceilf(height.ascent + height.descent + height.leading) + 2;
		float left = fGlyph != B_GLYPH_NONE ? _GlyphRect().right + 6
			: field.left + floorf(field.Height() * 0.3f);
		BRect frame(left, floorf((field.top + field.bottom - line) / 2),
			_ClearRect().left - 6, floorf((field.top + field.bottom + line)
				/ 2));
		if (!frame.IsValid())
			return;
		fEditor->MoveTo(frame.LeftTop());
		fEditor->ResizeTo(frame.Width(), frame.Height());
		fEditor->SetTextRect(BRect(0, 1, frame.Width(), frame.Height()));
		rgb_color color = _FieldColor();
		fEditor->SetViewColor(color);
		fEditor->SetLowColor(color);
		BFont font(be_plain_font);
		rgb_color text = ui_color(B_DOCUMENT_TEXT_COLOR);
		fEditor->SetFontAndColor(0, fEditor->TextLength(), &font, B_FONT_ALL,
			&text);
		fEditor->SetFontAndColor(&font, B_FONT_ALL, &text);
	}

	BString fPlaceholder;
	BMessage* fModification;
	Editor* fEditor;
	Glyph fGlyph;
	TextBorder fBorder;
	bool fClearButton;
};


// Several lines of text for touch (UITextView): a placeholder, a white
// rounded box, and a height that grows with the text between a minimum
// and a maximum number of lines (then it scrolls). The modification
// message goes with "text" as it changes.
class TextArea : public BView {
public:
	TextArea(const char* name, const char* placeholder,
		BMessage* modification = NULL)
		:
		BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE | B_FRAME_EVENTS),
		fPlaceholder(placeholder),
		fModification(modification),
		fMinLines(3),
		fMaxLines(10)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		fEditor = new Editor(this);
		fScroll = Scroll("text scroll", fEditor);
		AddChild(fScroll);
	}

	virtual ~TextArea()
	{
		delete fModification;
	}

	const char* Text() const { return fEditor->Text(); }

	void SetText(const char* text)
	{
		fEditor->SetQuiet(true);
		fEditor->SetText(text);
		fEditor->SetQuiet(false);
		InvalidateLayout();
	}

	void SetLines(int32 minimum, int32 maximum)
	{
		fMinLines = std::max((int32)1, minimum);
		fMaxLines = std::max(fMinLines, maximum);
		InvalidateLayout();
	}

	void SetKeyboardTraits(const KeyboardTraits& traits)
	{
		BMobileKit::SetKeyboardTraits(fEditor, traits);
	}

	void SetTarget(const BMessenger& target) { fTarget = target; }
	BTextView* TextView() const { return fEditor; }

	virtual BSize MinSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(TargetSize() * 3, _Height()));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, _Height()));
	}

	virtual BSize PreferredSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitPreferredSize(),
			BSize(TargetSize() * 6, _Height()));
	}

	virtual void AttachedToWindow()
	{
		BView::AttachedToWindow();
		Detail::InstallKeyboardRoute(Window());
		_Layout();
	}

	virtual void FrameResized(float width, float height)
	{
		_Layout();
	}

	virtual void Draw(BRect update)
	{
		FillBarBehind(this, update);
		BRect box = Bounds().InsetByCopy(1, 1);
		rgb_color field = ui_color(B_DOCUMENT_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_DOCUMENT_TEXT_COLOR);
		float radius = ceilf(be_plain_font->Size() * 0.6f);
		SetHighColor(MixColors(field, text, fEditor->IsFocus() ? 0.45f
			: 0.25f));
		FillRoundRect(box, radius, radius);
		SetHighColor(field);
		FillRoundRect(box.InsetByCopy(1, 1), radius - 1, radius - 1);
	}

	void Modified()
	{
		InvalidateLayout();
		if (fModification == NULL)
			return;
		BMessage message(*fModification);
		message.AddString("text", fEditor->Text());
		message.AddPointer("source", this);
		BMessenger target = fTarget.IsValid() ? fTarget : BMessenger(Window());
		target.SendMessage(&message);
	}

private:
	class Editor : public BTextView {
	public:
		explicit Editor(TextArea* owner)
			:
			BTextView("text area"),
			fOwner(owner),
			fQuiet(false)
		{
			SetWordWrap(true);
			SetInsets(4, 4, 4, 4);
		}

		void SetQuiet(bool quiet) { fQuiet = quiet; }

		virtual void Draw(BRect update)
		{
			BTextView::Draw(update);
			if (TextLength() == 0) {
				// BTextView leaves its text's clipping behind
				ConstrainClippingRegion(NULL);
				font_height height;
				be_plain_font->GetHeight(&height);
				SetHighColor(MixColors(ViewColor(),
					ui_color(B_DOCUMENT_TEXT_COLOR), 0.62f));
				DrawString(fOwner->fPlaceholder.String(),
					BPoint(TextRect().left + 1, TextRect().top
						+ ceilf(height.ascent)));
			}
		}

		virtual void MakeFocus(bool focus)
		{
			BTextView::MakeFocus(focus);
			fOwner->Invalidate();
		}

	protected:
		virtual void InsertText(const char* text, int32 length, int32 offset,
			const text_run_array* runs)
		{
			BTextView::InsertText(text, length, offset, runs);
			if (!fQuiet)
				fOwner->Modified();
		}

		virtual void DeleteText(int32 from, int32 to)
		{
			BTextView::DeleteText(from, to);
			if (!fQuiet)
				fOwner->Modified();
		}

	private:
		TextArea* fOwner;
		bool fQuiet;
	};

	float _LineHeight() const
	{
		font_height height;
		be_plain_font->GetHeight(&height);
		return ceilf(height.ascent + height.descent + height.leading);
	}

	float _Height() const
	{
		int32 lines = fEditor->CountLines();
		if (fEditor->Window() != NULL && fEditor->Bounds().Width() > 0)
			lines = (int32)ceilf(fEditor->TextHeight(0,
				fEditor->CountLines() - 1) / _LineHeight());
		lines = std::max(fMinLines, std::min(fMaxLines, lines));
		return lines * _LineHeight() + 8 + 6;
	}

	void _Layout()
	{
		BRect inner = Bounds().InsetByCopy(3, 3);
		fScroll->MoveTo(inner.LeftTop());
		fScroll->ResizeTo(inner.Width(), inner.Height());
		rgb_color field = ui_color(B_DOCUMENT_BACKGROUND_COLOR);
		fEditor->SetViewColor(field);
		fEditor->SetLowColor(field);
		fScroll->SetViewColor(field);
	}

	BString fPlaceholder;
	BMessage* fModification;
	BMessenger fTarget;
	Editor* fEditor;
	BScrollView* fScroll;
	int32 fMinLines;
	int32 fMaxLines;
};


// #pragma mark - SearchBar (version 5)

// A search bar as at the top of Contacts and Mail (UISearchBar): a
// SearchField on a toolbar; while the field has the focus a Cancel
// button beside it, and under it a row of scopes (All, Unread, Flagged).
// The modification message goes as the text changes, with "text" and
// "scope"; the search message on the keyboard's Search key; the cancel
// message on Cancel, after the field is emptied and the keyboard put away.
class SearchBar : public MetalBar {
public:
	SearchBar(const char* name, const char* placeholder,
		BMessage* modification, BMessage* search = NULL,
		BMessage* cancel = NULL)
		:
		MetalBar(name),
		fModification(modification),
		fSearch(search),
		fCancelMessage(cancel),
		fScopes(NULL),
		fCancelShown(false)
	{
		GroupLayout()->SetOrientation(B_VERTICAL);
		float inset = ceilf(be_plain_font->Size() * 0.5f);
		GroupLayout()->SetInsets(inset, inset * 0.6f, inset, inset * 0.6f);
		GroupLayout()->SetSpacing(inset * 0.6f);
		fRow = new BGroupView(B_HORIZONTAL, inset);
		fRow->SetViewColor(B_TRANSPARENT_COLOR);
		fField = new BarField(this, placeholder);
		fField->SetSearchKeyboard();
		fCancel = new MetalButton("cancel", Detail::KitString("Cancel"),
			new BMessage(kCancel));
		fRow->GroupLayout()->AddView(fField, 1);
		fRow->GroupLayout()->AddView(fCancel, 0);
		fCancel->Hide();
		GroupLayout()->AddView(fRow);
	}

	virtual ~SearchBar()
	{
		delete fModification;
		delete fSearch;
		delete fCancelMessage;
	}

	SearchField* SearchFieldView() const { return fField; }
	const char* Text() const { return fField->Text(); }
	void SetText(const char* text) { fField->SetText(text); }

	// The scopes under the field; NULL-terminated labels, or NULL for none.
	void SetScopes(const char* const* labels)
	{
		if (fScopes != NULL) {
			fScopes->RemoveSelf();
			delete fScopes;
			fScopes = NULL;
		}
		if (labels == NULL || labels[0] == NULL)
			return;
		fScopes = new SegmentedControl("scopes", new BMessage(kScope));
		for (int32 i = 0; labels[i] != NULL; i++)
			fScopes->AddSegment(labels[i]);
		fScopes->SetValue(0);
		GroupLayout()->AddView(fScopes);
		if (Window() != NULL)
			fScopes->SetTarget(this);
	}

	int32 Scope() const { return fScopes != NULL ? fScopes->Value() : -1; }

	// Cancel shows only while the field has the focus (the default), always
	// or never.
	void SetCancelButton(bool always, bool never = false)
	{
		fCancelAlways = always;
		fCancelNever = never;
		_UpdateCancel(fField->TextView()->IsFocus());
	}

	void SetTarget(const BMessenger& target) { fTarget = target; }

	virtual void AttachedToWindow()
	{
		MetalBar::AttachedToWindow();
		fCancel->SetTarget(this);
		if (fScopes != NULL)
			fScopes->SetTarget(this);
		fField->SetTarget(BMessenger(this));
	}

	virtual void MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case kCancel:
				fField->SetText("");
				fField->TextView()->MakeFocus(false);
				HideKeyboard();
				_Send(fCancelMessage);
				_Send(fModification);
				return;
			case kScope:
			case kModified:
				_Send(fModification);
				return;
		}
		MetalBar::MessageReceived(message);
	}

private:
	enum { kCancel = 'mVsc', kScope = 'mVso', kModified = 'mVsm' };

	class BarField : public SearchField {
	public:
		BarField(SearchBar* owner, const char* placeholder)
			:
			SearchField("search", placeholder, new BMessage(kModified)),
			fOwner(owner)
		{
		}

		virtual void FocusChanged(bool focused)
		{
			fOwner->_UpdateCancel(focused);
		}

		virtual void Searched()
		{
			fOwner->_Send(fOwner->fSearch);
		}

	private:
		SearchBar* fOwner;
	};

	void _UpdateCancel(bool focused)
	{
		bool show = !fCancelNever && (fCancelAlways || focused);
		if (show == fCancelShown)
			return;
		fCancelShown = show;
		if (show)
			fCancel->Show();
		else
			fCancel->Hide();
	}

	void _Send(const BMessage* source)
	{
		if (source == NULL)
			return;
		BMessage message(*source);
		message.AddString("text", fField->Text());
		message.AddInt32("scope", Scope());
		message.AddPointer("source", this);
		BMessenger target = fTarget.IsValid() ? fTarget : BMessenger(Window());
		target.SendMessage(&message);
	}

	BMessage* fModification;
	BMessage* fSearch;
	BMessage* fCancelMessage;
	BMessenger fTarget;
	BGroupView* fRow;
	BarField* fField;
	MetalButton* fCancel;
	SegmentedControl* fScopes;
	bool fCancelShown;
	bool fCancelAlways = false;
	bool fCancelNever = false;
};


// #pragma mark - Alert (version 5)

namespace Detail {

// Lines of text wrapped to a width, at spaces and line breaks.
inline void
WrapText(const BFont& font, const char* text, float width,
	std::vector<BString>& lines)
{
	lines.clear();
	BString line, word;
	BString rest(text != NULL ? text : "");
	if (rest.IsEmpty())
		return;
	rest << " ";
	for (int32 i = 0; i < rest.Length(); i++) {
		char c = rest[i];
		if (c != ' ' && c != '\n') {
			word << c;
			continue;
		}
		BString candidate(line);
		if (!candidate.IsEmpty())
			candidate << " ";
		candidate << word;
		if (!line.IsEmpty() && font.StringWidth(candidate.String()) > width) {
			lines.push_back(line);
			line = word;
		} else
			line = candidate;
		word.Truncate(0);
		if (c == '\n') {
			lines.push_back(line);
			line.Truncate(0);
		}
	}
	if (!line.IsEmpty())
		lines.push_back(line);
}


inline float
LineHeight(const BFont& font)
{
	font_height height;
	font.GetHeight(&height);
	return ceilf(height.ascent + height.descent + height.leading);
}

} // namespace Detail


enum AlertStyle {
	B_ALERT_PLAIN,
	B_ALERT_TEXT_INPUT,		// one text field
	B_ALERT_SECURE_INPUT,	// one password field
	B_ALERT_LOGIN			// a name field and a password field
};

enum {
	// the message an Alert button without its own sends
	B_MOBILE_ALERT_DONE = 'mVad'
};


// A touch alert with a title, message, optional text fields and actions.
// Two actions sit side by side, more in a column. Each
// button sends its message (or B_MOBILE_ALERT_DONE) to the target (or the
// owner) with "which" (the button's index) and "text" (each field's
// text, in order). Escape is the cancel button, Enter the preferred one.
class Alert : public BWindow {
public:
	Alert(BWindow* owner, const char* title, const char* message,
		AlertStyle style = B_ALERT_PLAIN)
		:
		BWindow(owner->Frame(), title, B_NO_BORDER_WINDOW_LOOK,
			B_MODAL_SUBSET_WINDOW_FEEL, B_NOT_ZOOMABLE | B_NOT_RESIZABLE
				| B_NOT_MOVABLE | B_ASYNCHRONOUS_CONTROLS
				| B_AUTO_UPDATE_SIZE_LIMITS),
		fOwner(owner),
		fArea(owner->Frame())
	{
		AddToSubset(owner);
		fBox = new Box(this, title, message);
		AddChild(fBox);
		int32 fields = style == B_ALERT_LOGIN ? 2
			: style == B_ALERT_PLAIN ? 0 : 1;
		for (int32 i = 0; i < fields; i++) {
			bool secure = style == B_ALERT_SECURE_INPUT
				|| (style == B_ALERT_LOGIN && i == 1);
			const char* placeholder = style == B_ALERT_LOGIN
				? Detail::KitString(i == 0 ? "Name" : "Password")
				: secure ? Detail::KitString("Password") : "";
			TextInput* field = new TextInput("field", placeholder,
				new BMessage(kEnter));
			field->SetBorder(B_TEXT_BORDER_LINE);
			if (secure)
				field->SetSecure(true);
			KeyboardTraits traits = GetKeyboardTraits(field->TextView());
			traits.returnKey = i + 1 < fields ? B_RETURN_NEXT : B_RETURN_DONE;
			if (style == B_ALERT_LOGIN && i == 0) {
				traits.capitalize = B_CAPITALIZE_NONE;
				traits.autocorrect = false;
			}
			field->SetKeyboardTraits(traits);
			fBox->AddChild(field);
			fFields.push_back(field);
		}
	}

	virtual ~Alert()
	{
		for (size_t i = 0; i < fButtons.size(); i++)
			delete fButtons[i].message;
	}

	// Adds a button; the alert owns the message. B_ACTION_CANCEL marks the
	// button Escape presses; preferred the one Enter presses.
	int32 AddButton(const char* label, BMessage* message = NULL,
		ActionStyle style = B_ACTION_DEFAULT, bool preferred = false)
	{
		Button button;
		button.label = label;
		button.message = message;
		button.style = style;
		fButtons.push_back(button);
		if (preferred)
			fPreferred = (int32)fButtons.size() - 1;
		return (int32)fButtons.size() - 1;
	}

	TextInput* TextField(int32 index) const
	{
		return index >= 0 && index < (int32)fFields.size() ? fFields[index]
			: NULL;
	}

	void SetTarget(const BMessenger& target) { fTarget = target; }

	// Shows the alert; it quits itself after a button.
	void Go()
	{
		if (fButtons.empty())
			AddButton(Detail::KitString("OK"), NULL, B_ACTION_DEFAULT, true);
		_Place();
		if (!fFields.empty())
			fFields[0]->MakeFocus(true);
		else
			fBox->MakeFocus(true);
		Show();
	}

	virtual void MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case kEnter:
			{
				// Enter in a field: the next field, or the preferred button
				for (size_t i = 0; i + 1 < fFields.size(); i++) {
					if (fFields[i]->TextView()->IsFocus()) {
						fFields[i + 1]->MakeFocus(true);
						return;
					}
				}
				_Choose(_DefaultButton());
				return;
			}
			case kChoose:
				_Choose(message->GetInt32("index", -1));
				return;
		}
		BWindow::MessageReceived(message);
	}

	virtual void DispatchMessage(BMessage* message, BHandler* handler)
	{
		if (message->what == B_KEY_DOWN) {
			const char* bytes = message->GetString("bytes", "");
			if (bytes[0] == B_ESCAPE) {
				_Choose(_CancelButton());
				return;
			}
			if (bytes[0] == B_ENTER && fFields.empty()) {
				_Choose(_DefaultButton());
				return;
			}
		}
		BWindow::DispatchMessage(message, handler);
	}

private:
	enum { kEnter = 'mVae', kChoose = 'mVac' };

	struct Button {
		BString label;
		BMessage* message;
		ActionStyle style;
		BRect frame;
	};

	class Box : public BView {
	public:
		Box(Alert* owner, const char* title, const char* message)
			:
			BView(BRect(0, 0, 10, 10), "alert", B_FOLLOW_NONE,
				B_WILL_DRAW | B_NAVIGABLE),
			fOwner(owner),
			fTitle(title),
			fMessage(message),
			fPressed(-1)
		{
			SetViewColor(B_TRANSPARENT_COLOR);
		}

		// Lays out the box for a width; returns its height.
		float Layout(float width)
		{
			float size = be_plain_font->Size();
			float margin = ceilf(size * 1.1f);
			float inner = width - margin * 2;
			BFont bold(be_bold_font);
			bold.SetSize(ceilf(size * 1.2f));
			Detail::WrapText(bold, fTitle.String(), inner, fTitleLines);
			Detail::WrapText(*be_plain_font, fMessage.String(), inner,
				fMessageLines);
			float y = margin;
			fTitleTop = y;
			y += fTitleLines.size() * Detail::LineHeight(bold);
			if (!fTitleLines.empty() && !fMessageLines.empty())
				y += ceilf(size * 0.4f);
			fMessageTop = y;
			y += fMessageLines.size() * Detail::LineHeight(*be_plain_font);
			y += ceilf(size * 0.8f);
			std::vector<TextInput*>& fields = fOwner->fFields;
			for (size_t i = 0; i < fields.size(); i++) {
				float height = ControlHeight();
				fields[i]->MoveTo(margin, y);
				fields[i]->ResizeTo(inner, height);
				y += height + ceilf(size * 0.4f);
			}
			if (!fields.empty())
				y += ceilf(size * 0.4f);
			std::vector<Button>& buttons = fOwner->fButtons;
			float height = ceilf(ControlHeight() * 1.1f);
			float gap = ceilf(size * 0.6f);
			if (buttons.size() == 2) {
				float half = floorf((inner - gap) / 2);
				buttons[0].frame = BRect(margin, y, margin + half - 1,
					y + height - 1);
				buttons[1].frame = BRect(width - margin - half, y,
					width - margin - 1, y + height - 1);
				y += height + gap;
			} else {
				for (size_t i = 0; i < buttons.size(); i++) {
					buttons[i].frame = BRect(margin, y, width - margin - 1,
						y + height - 1);
					y += height + gap;
				}
			}
			return y - gap + margin;
		}

		virtual void Draw(BRect update)
		{
			BRect bounds = Bounds();
			float size = be_plain_font->Size();
			const Skin& skin = CurrentSkin();
			SetHighColor(skin.barEdge);
			FillRect(bounds);
			SetHighColor(skin.pageBottom);
			FillRect(bounds.InsetByCopy(1, 1));
			BFont bold(be_bold_font);
			bold.SetSize(ceilf(size * 1.2f));
			_DrawLines(fTitleLines, bold, fTitleTop);
			_DrawLines(fMessageLines, *be_plain_font, fMessageTop);
			std::vector<Button>& buttons = fOwner->fButtons;
			for (size_t i = 0; i < buttons.size(); i++)
				_DrawButton(buttons[i], (int32)i == fOwner->_DefaultButton(),
					(int32)i == fPressed,
					(int32)i == fFocus && IsFocus());
			(void)update;
		}

		virtual void MouseDown(BPoint where)
		{
			fPressed = _ButtonAt(where);
			SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
			Invalidate();
		}

		virtual void MouseMoved(BPoint where, uint32, const BMessage*)
		{
			if (fPressed >= 0 && _ButtonAt(where) != fPressed) {
				fPressed = -1;
				Invalidate();
			}
		}

		virtual void MouseUp(BPoint where)
		{
			int32 pressed = fPressed;
			fPressed = -1;
			Invalidate();
			if (pressed >= 0 && _ButtonAt(where) == pressed) {
				BMessage choose(kChoose);
				choose.AddInt32("index", pressed);
				Window()->PostMessage(&choose);
			}
		}

		virtual void KeyDown(const char* bytes, int32 numBytes)
		{
			int32 count = (int32)fOwner->fButtons.size();
			if (numBytes == 1 && count > 0) {
				switch (bytes[0]) {
					case B_RIGHT_ARROW: case B_DOWN_ARROW: case B_TAB:
						fFocus = (fFocus + 1) % count;
						Invalidate();
						return;
					case B_LEFT_ARROW: case B_UP_ARROW:
						fFocus = (fFocus + count - 1) % count;
						Invalidate();
						return;
					case B_SPACE:
						if (fFocus >= 0) {
							BMessage choose(kChoose);
							choose.AddInt32("index", fFocus);
							Window()->PostMessage(&choose);
						}
						return;
				}
			}
			BView::KeyDown(bytes, numBytes);
		}

	private:
		void _DrawLines(const std::vector<BString>& lines, const BFont& font,
			float top)
		{
			SetFont(&font);
			font_height height;
			font.GetHeight(&height);
			float line = Detail::LineHeight(font);
			BRect bounds = Bounds();
			for (size_t i = 0; i < lines.size(); i++) {
				float width = font.StringWidth(lines[i].String());
				BPoint where(floorf((bounds.left + bounds.right - width) / 2),
					top + i * line + ceilf(height.ascent));
				SetDrawingMode(B_OP_ALPHA);
				SetHighColor(CurrentSkin().pageText);
				DrawString(lines[i].String(), where);
			}
		}

		void _DrawButton(const Button& button, bool preferred, bool pressed,
			bool focused)
		{
			float size = be_plain_font->Size();
			BRect rect = button.frame;
			rgb_color ink = Detail::DrawDialogButton(this, rect, button.style,
				preferred, pressed, focused);
			BFont font(be_bold_font);
			font.SetSize(ceilf(size * 1.1f));
			SetFont(&font);
			BString label(button.label);
			font.TruncateString(&label, B_TRUNCATE_END, rect.Width() - size);
			DrawCentered(this, label.String(), rect, ink, CurrentSkin().controlEmboss);
		}

		int32 _ButtonAt(BPoint where) const
		{
			std::vector<Button>& buttons = fOwner->fButtons;
			for (size_t i = 0; i < buttons.size(); i++) {
				if (buttons[i].frame.InsetByCopy(-2, -3).Contains(where))
					return (int32)i;
			}
			return -1;
		}

		Alert* fOwner;
		BString fTitle;
		BString fMessage;
		std::vector<BString> fTitleLines;
		std::vector<BString> fMessageLines;
		float fTitleTop = 0;
		float fMessageTop = 0;
		int32 fPressed;
		int32 fFocus = -1;
	};

	int32 _CancelButton() const
	{
		for (size_t i = 0; i < fButtons.size(); i++) {
			if (fButtons[i].style == B_ACTION_CANCEL)
				return (int32)i;
		}
		return fButtons.size() == 1 ? 0 : -1;
	}

	int32 _DefaultButton() const
	{
		if (fPreferred >= 0)
			return fPreferred;
		return (int32)fButtons.size() - 1;
	}

	void _Choose(int32 index)
	{
		if (index < 0 || index >= (int32)fButtons.size())
			return;
		BMessage message(fButtons[index].message != NULL
			? *fButtons[index].message : BMessage(B_MOBILE_ALERT_DONE));
		message.AddInt32("which", index);
		for (size_t i = 0; i < fFields.size(); i++)
			message.AddString("text", fFields[i]->Text());
		BMessenger target = fTarget.IsValid() ? fTarget : fOwner;
		target.SendMessage(&message);
		HideKeyboard();
		PostMessage(B_QUIT_REQUESTED);
	}

	void _Place()
	{
		float available = fArea.Width() + 1;
		float width = fminf(available - be_plain_font->Size() * 2,
			ceilf(TargetSize() * 7.2f));
		float height = fBox->Layout(width);
		fBox->ResizeTo(width - 1, height - 1);
		ResizeTo(width - 1, height - 1);
		// a little above the middle: the keyboard may come under it
		float top = fArea.top + floorf((fArea.Height() - height)
			* (fFields.empty() ? 0.5f : 0.3f));
		MoveTo(fArea.left + floorf((available - width) / 2), top);
	}

	BMessenger fOwner;
	BMessenger fTarget;
	BRect fArea;
	Box* fBox;
	std::vector<TextInput*> fFields;
	std::vector<Button> fButtons;
	int32 fPreferred = -1;
};


// A one-button alert: ShowAlert(Window(), "No connection", "Try later.").
inline void
ShowAlert(BWindow* owner, const char* title, const char* message,
	const char* button = NULL)
{
	Alert* alert = new Alert(owner, title, message);
	alert->AddButton(button != NULL ? button : Detail::KitString("OK"), NULL,
		B_ACTION_CANCEL, true);
	alert->Go();
}


// #pragma mark - Popover and MenuButton (version 5)

// A panel of any content that floats beside a view, with an arrow to it
// (UIPopoverController): a tap outside it, or Escape, puts it away. On a
// phone (compact width) it rises from the bottom of the owner instead.
// The popover owns the content, which keeps its preferred size.
class Popover : public BWindow {
public:
	Popover(BWindow* owner, BView* content)
		:
		BWindow(owner->Frame(), "popover", B_NO_BORDER_WINDOW_LOOK,
			// not modal: app_server keeps a modal window's owner from
			// taps without telling anyone, and a tap outside the popover
			// (which activates the owner) is what puts it away
			B_FLOATING_SUBSET_WINDOW_FEEL, B_NOT_ZOOMABLE | B_NOT_RESIZABLE
				| B_NOT_MOVABLE | B_ASYNCHRONOUS_CONTROLS | B_CLOSE_ON_ESCAPE),
		fOwner(owner),
		fArea(owner->Frame()),
		fContent(content)
	{
		AddToSubset(owner);
		fFrame = new Frame(this);
		AddChild(fFrame);
		fFrame->AddChild(content);
	}

	// The size of the content; otherwise its preferred size.
	void SetContentSize(BSize size) { fSize = size; }

	BView* Content() const { return fContent; }

	// A message the owner gets when the popover goes, however it goes.
	void SetDismissMessage(BMessage* message)
	{
		delete fDismiss;
		fDismiss = message;
	}

	void OpenFrom(BView* anchor)
	{
		BRect rect;
		if (anchor != NULL && anchor->LockLooper()) {
			rect = anchor->ConvertToScreen(anchor->Bounds());
			anchor->UnlockLooper();
		}
		OpenFrom(rect);
	}

	void OpenFrom(BRect anchor)
	{
		float arrow = ceilf(be_plain_font->Size() * 0.9f);
		float border = ceilf(be_plain_font->Size() * 0.5f);
		BSize size = fSize;
		if (!size.IsWidthSet() || !size.IsHeightSet()) {
			BSize preferred = fContent->PreferredSize();
			if (!size.IsWidthSet())
				size.width = fmaxf(preferred.width, TargetSize() * 5);
			if (!size.IsHeightSet())
				size.height = fmaxf(preferred.height, TargetSize() * 2);
		}
		float available = fArea.Width() + 1;
		bool compact = IsCompactWidth(available) || !anchor.IsValid();
		// an anchor scrolled out of the window: in the middle, no arrow
		bool centred = !compact && !anchor.Intersects(fArea);
		BRect frame;
		if (centred) {
			fArrow = kNoArrow;
			float width = fminf(size.width + border * 2, available);
			float height = fminf(size.height + border * 2,
				fArea.Height() * 0.85f);
			float left = roundf((fArea.left + fArea.right - width) / 2);
			float top = roundf((fArea.top + fArea.bottom - height) / 2);
			frame = BRect(left, top, left + width - 1, top + height - 1);
		} else if (compact) {
			fArrow = kNoArrow;
			float height = fminf(size.height + border * 2,
				fArea.Height() * 0.85f);
			frame = BRect(fArea.left, fArea.bottom - height + 1, fArea.right,
				fArea.bottom);
		} else {
			float width = fminf(size.width + border * 2, available);
			float height = fminf(size.height + border * 2 + arrow,
				fArea.Height() * 0.85f);
			float left = fminf(fmaxf(fArea.left, (anchor.left + anchor.right
				- width) / 2), fArea.right - width + 1);
			if (anchor.bottom + height <= fArea.bottom) {
				fArrow = kArrowUp;
				frame = BRect(left, anchor.bottom, left + width - 1,
					anchor.bottom + height - 1);
			} else {
				fArrow = kArrowDown;
				float top = fmaxf(fArea.top,
					fminf(anchor.top, fArea.bottom + 1) - height);
				frame = BRect(left, top, left + width - 1, top + height - 1);
			}
			fArrowX = fminf(fmaxf((anchor.left + anchor.right) / 2 - left,
				arrow * 2), width - arrow * 2);
		}
		MoveTo(frame.LeftTop());
		ResizeTo(frame.Width(), frame.Height());
		fFrame->ResizeTo(frame.Width(), frame.Height());
		BRect inner = fFrame->Bounds().InsetByCopy(border, border);
		if (fArrow == kArrowUp)
			inner.top += arrow;
		else if (fArrow == kArrowDown)
			inner.bottom -= arrow;
		fContent->MoveTo(inner.LeftTop());
		fContent->ResizeTo(inner.Width(), inner.Height());
		Show();
	}

	void Dismiss() { PostMessage(B_QUIT_REQUESTED); }

	virtual bool QuitRequested()
	{
		if (fDismiss != NULL) {
			fOwner.SendMessage(fDismiss);
			delete fDismiss;
			fDismiss = NULL;
		}
		return true;
	}

	virtual void WindowActivated(bool active)
	{
		// a tap outside (on the owner) puts it away
		if (!active && fShown)
			PostMessage(B_QUIT_REQUESTED);
		if (active)
			fShown = true;
		BWindow::WindowActivated(active);
	}

	virtual ~Popover()
	{
		delete fDismiss;
	}

private:
	enum ArrowSide { kNoArrow, kArrowUp, kArrowDown };

	class Frame : public BView {
	public:
		explicit Frame(Popover* owner)
			:
			BView(BRect(0, 0, 10, 10), "popover frame", B_FOLLOW_NONE,
				B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
			fOwner(owner)
		{
			SetViewColor(B_TRANSPARENT_COLOR);
		}

		virtual void Draw(BRect update)
		{
			BRect bounds = Bounds();
			float size = be_plain_font->Size();
			float arrow = ceilf(size * 0.9f);
			float radius = ceilf(size * 0.8f);
			// the corners and the arrow's sides show the owner's dark edge
			SetHighColor(CurrentSkin().barEdge);
			FillRect(bounds);
			BRect body = bounds;
			if (fOwner->fArrow == kArrowUp)
				body.top += arrow;
			else if (fOwner->fArrow == kArrowDown)
				body.bottom -= arrow;
			rgb_color top = CurrentSkin().barTop;
			rgb_color bottom = CurrentSkin().barBottom;
			FillGradient(this, body, top, bottom, radius);
			if (fOwner->fArrow != kNoArrow) {
				float x = fOwner->fArrowX;
				BPoint tip, left, right;
				if (fOwner->fArrow == kArrowUp) {
					tip = BPoint(x, bounds.top);
					left = BPoint(x - arrow, body.top + 1);
					right = BPoint(x + arrow, body.top + 1);
					SetHighColor(top);
				} else {
					tip = BPoint(x, bounds.bottom);
					left = BPoint(x - arrow, body.bottom - 1);
					right = BPoint(x + arrow, body.bottom - 1);
					SetHighColor(bottom);
				}
				FillTriangle(tip, left, right);
			}
			// the content's well
			BRect well = body.InsetByCopy(ceilf(size * 0.5f) - 1,
				ceilf(size * 0.5f) - 1);
			SetHighColor(CurrentSkin().barEdge);
			StrokeRect(well);
			(void)update;
		}

	private:
		Popover* fOwner;
	};

	BMessenger fOwner;
	BRect fArea;
	BView* fContent;
	Frame* fFrame;
	BSize fSize;
	BMessage* fDismiss = NULL;
	ArrowSide fArrow = kNoArrow;
	float fArrowX = 0;
	bool fShown = false;
};


// A button that opens a menu of actions beside it (UIButton with a menu):
// on a tablet a panel beside the button, on a phone an action sheet. As a
// pop-up (SetShowsSelection) it shows the chosen item and checks it, and
// its own message goes with "index" and "label" when the choice changes.
class MenuButton : public MetalButton {
public:
	MenuButton(const char* name, const char* label, BMessage* message = NULL,
		ButtonShape shape = B_ROUNDED_BUTTON)
		:
		MetalButton(name, label, message, shape, B_GLYPH_CHEVRON_DOWN),
		fTitle(label)
	{
	}

	int32 AddItem(const char* label, BMessage* message = NULL,
		ActionStyle style = B_ACTION_DEFAULT)
	{
		Item item;
		item.label = label;
		item.message = message;
		item.style = style;
		fItems.push_back(item);
		return (int32)fItems.size() - 1;
	}

	virtual ~MenuButton()
	{
		for (size_t i = 0; i < fItems.size(); i++)
			delete fItems[i].message;
	}

	void SetShowsSelection(bool shows)
	{
		fShowsSelection = shows;
		if (shows && fSelected < 0 && !fItems.empty())
			SetSelected(0);
	}

	void SetSelected(int32 index)
	{
		fSelected = index;
		if (fShowsSelection && index >= 0 && index < (int32)fItems.size())
			SetLabel(fItems[index].label.String());
	}

	int32 Selected() const { return fSelected; }

	virtual status_t Invoke(BMessage* message = NULL)
	{
		if (message != NULL)
			return MetalButton::Invoke(message);
		// the tap: open the menu
		ActionSheet* sheet = new ActionSheet(Window(),
			fShowsSelection ? "" : fTitle.String());
		for (size_t i = 0; i < fItems.size(); i++) {
			BMessage choose(kChosen);
			choose.AddInt32("index", (int32)i);
			if (fShowsSelection)
				sheet->AddCheckedAction(fItems[i].label.String(), choose,
					(int32)i == fSelected);
			else
				sheet->AddAction(fItems[i].label.String(), choose,
					fItems[i].style);
		}
		sheet->SetTarget(BMessenger(this));
		sheet->OpenFrom(this);
		return B_OK;
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what != kChosen) {
			MetalButton::MessageReceived(message);
			return;
		}
		int32 index = message->GetInt32("index", -1);
		if (index < 0 || index >= (int32)fItems.size())
			return;
		BMessenger target = Messenger().IsValid() ? Messenger()
			: BMessenger(Window());
		if (fItems[index].message != NULL) {
			BMessage item(*fItems[index].message);
			item.AddInt32("index", index);
			item.AddPointer("source", this);
			target.SendMessage(&item);
		}
		if (fShowsSelection && index != fSelected) {
			SetSelected(index);
			if (Message() != NULL) {
				BMessage changed(*Message());
				changed.AddInt32("index", index);
				changed.AddString("label", fItems[index].label);
				changed.AddPointer("source", this);
				target.SendMessage(&changed);
			}
		}
	}

private:
	enum { kChosen = 'mVmb' };

	struct Item {
		BString label;
		BMessage* message;
		ActionStyle style;
	};

	BString fTitle;
	std::vector<Item> fItems;
	int32 fSelected = -1;
	bool fShowsSelection = false;
};


// #pragma mark - Status bar, full screen, badges, network activity (version 5)

// Messages from the kit to the shell; an older shell ignores them.
enum {
	// "window" (BMessenger), "hidden" (bool), "style" (int32
	// StatusBarStyle): how the status bar looks while the window is in front
	B_MOBILE_STATUS_BAR = 'mVsb',
	// "active" (bool): the application began or ended a network request;
	// the shell spins a wheel in the status bar while any are going
	B_MOBILE_NETWORK_ACTIVITY = 'mVna',
	// "signature" (string), "badge" (string, empty for none): the badge on
	// the application's icon on the home screen
	B_MOBILE_BADGE = 'mVbd',
	// "window" (BMessenger), "orientations" (uint32 mask): which ways up
	// the window works (version 5; the shell rotates only where the
	// screen can)
	B_MOBILE_ORIENTATIONS = 'mVor'
};

// shell -> the window in front, when the status bar is tapped in its
// middle: ScrollViews with SetScrollsToTop() go to the top
const uint32 B_MOBILE_SCROLL_TO_TOP = 'mVtt';


enum StatusBarStyle {
	B_STATUS_BAR_DEFAULT,	// the shell's theme
	B_STATUS_BAR_LIGHT,		// dark text on a light bar
	B_STATUS_BAR_DARK		// light text on a black bar
};


// How the shell's status bar looks while the window is in front (UIKit's
// statusBarStyle and statusBarHidden).
inline void
SetStatusBarStyle(BWindow* window, StatusBarStyle style, bool hidden = false)
{
	BMessage message(B_MOBILE_STATUS_BAR);
	message.AddMessenger("window", BMessenger(window));
	message.AddInt32("style", style);
	message.AddBool("hidden", hidden);
	Detail::ShellMessenger().SendMessage(&message, (BHandler*)NULL, 0);
}


// Full screen for videos, games, photos and readers: the status bar goes
// while the window is in front and the window grows into its place. The
// navigation panel stays, so the user can always go home. Without a shell
// the window is zoomed to the screen instead.
inline void
SetFullScreen(BWindow* window, bool fullScreen)
{
	BMessenger shell = Detail::ShellMessenger();
	if (shell.IsValid()) {
		SetStatusBarStyle(window, B_STATUS_BAR_DARK, fullScreen);
		return;
	}
	if (fullScreen) {
		BScreen screen(window);
		window->MoveTo(screen.Frame().LeftTop());
		window->ResizeTo(screen.Frame().Width(), screen.Frame().Height());
	}
}


namespace Detail {

inline int32&
NetworkActivityCount()
{
	static int32 count = 0;
	return count;
}

} // namespace Detail


// The spinning wheel in the status bar while the application talks to
// the network (networkActivityIndicatorVisible). Calls nest: each Begin
// needs an End. The shell forgets an application's when it quits.
inline void
BeginNetworkActivity()
{
	if (atomic_add(&Detail::NetworkActivityCount(), 1) > 0)
		return;
	BMessage message(B_MOBILE_NETWORK_ACTIVITY);
	message.AddBool("active", true);
	Detail::ShellMessenger().SendMessage(&message, (BHandler*)NULL, 0);
}


inline void
EndNetworkActivity()
{
	if (atomic_add(&Detail::NetworkActivityCount(), -1) != 1)
		return;
	BMessage message(B_MOBILE_NETWORK_ACTIVITY);
	message.AddBool("active", false);
	Detail::ShellMessenger().SendMessage(&message, (BHandler*)NULL, 0);
}


// The badge on the application's icon on the home screen
// (applicationIconBadgeNumber): a count, or a word; NULL or "" for none.
inline void
SetApplicationBadge(const char* badge)
{
	app_info info;
	if (be_app == NULL || be_app->GetAppInfo(&info) != B_OK)
		return;
	BMessage message(B_MOBILE_BADGE);
	message.AddString("signature", info.signature);
	message.AddString("badge", badge != NULL ? badge : "");
	Detail::ShellMessenger().SendMessage(&message, (BHandler*)NULL, 0);
}


inline void
SetApplicationBadge(int32 count)
{
	BString badge;
	if (count > 0)
		badge << count;
	SetApplicationBadge(badge.String());
}


// Which ways up the window works (supportedInterfaceOrientations): a
// window that works only in landscape asks the shell to keep the screen
// that way while it is in front, where the screen can turn.
inline void
SetSupportedOrientations(BWindow* window, uint32 orientations)
{
	BMessage message(B_MOBILE_ORIENTATIONS);
	message.AddMessenger("window", BMessenger(window));
	message.AddUInt32("orientations", orientations);
	Detail::ShellMessenger().SendMessage(&message, (BHandler*)NULL, 0);
}


// #pragma mark - Gestures (version 5)

enum GestureType {
	B_GESTURE_TAP			= 0x01,
	B_GESTURE_DOUBLE_TAP	= 0x02,
	B_GESTURE_LONG_PRESS	= 0x04,
	B_GESTURE_SWIPE			= 0x08,	// a quick flick: "direction"
	B_GESTURE_PAN			= 0x10,	// a finger moving: "translation"
	B_GESTURE_PINCH			= 0x20,	// two fingers: "scale" (where the
									// touch screen reports them)
	B_GESTURE_ROTATE		= 0x40,	// two fingers: "rotation" (radians)
	B_GESTURE_ALL			= 0x7f
};

enum GestureState {
	B_GESTURE_BEGAN = 1,
	B_GESTURE_CHANGED,
	B_GESTURE_ENDED,
	B_GESTURE_RECOGNIZED	// a gesture without a course: a tap, a swipe
};

enum SwipeDirection {
	B_SWIPE_LEFT = 1,
	B_SWIPE_RIGHT,
	B_SWIPE_UP,
	B_SWIPE_DOWN
};

// What a GestureFilter sends: "gesture" (int32 GestureType), "state"
// (int32 GestureState), "where" (BPoint, in the view), and by gesture
// "direction" (int32), "translation" and "velocity" (BPoint, the finger's
// way, pixels and pixels per second), "scale" and "rotation" (float).
const uint32 B_MOBILE_GESTURE = 'mVgs';


// Recognizes gestures on a view (UIGestureRecognizer) from what the touch
// screen sends it: presses and releases for taps and long presses, the
// scrolling events of the mobile touch filter for pans and swipes, and
// two-finger events where the screen reports them (B_MOBILE_TOUCHES).
// Each recognized gesture goes to the target (the view by default) as a
// B_MOBILE_GESTURE. A filter recognizing pans keeps the scroll events from
// the view; otherwise they go on.
//
//	view->AddFilter(new GestureFilter(B_GESTURE_DOUBLE_TAP
//		| B_GESTURE_LONG_PRESS | B_GESTURE_SWIPE));
class GestureFilter : public BMessageFilter {
public:
	explicit GestureFilter(uint32 gestures, BMessenger target = BMessenger(),
		const BMessage* message = NULL)
		:
		BMessageFilter(B_ANY_DELIVERY, B_ANY_SOURCE),
		fGestures(gestures),
		fTarget(target),
		fMessage(message != NULL ? *message : BMessage(B_MOBILE_GESTURE))
	{
	}

	virtual ~GestureFilter()
	{
		delete fLongPress;
		delete fTapTimer;
	}

	void SetGestures(uint32 gestures) { fGestures = gestures; }
	uint32 Gestures() const { return fGestures; }

	virtual filter_result Filter(BMessage* message, BHandler** target)
	{
		BView* view = dynamic_cast<BView*>(*target);
		if (view == NULL)
			view = fView;
		switch (message->what) {
			case 'mVhp':
			{
				if ((fGestures & B_GESTURE_LONG_PRESS) == 0 || view == NULL)
					return B_DISPATCH_MESSAGE;
				fView = view;
				BPoint where;
				if (message->FindPoint("where", &where) != B_OK)
					return B_SKIP_MESSAGE;
				view->ConvertFromScreen(&where);
				GestureState state = B_GESTURE_CHANGED;
				int32 phase = message->GetInt32("phase", 0);
				if (phase == Detail::kWheelPhaseBegan)
					state = B_GESTURE_BEGAN;
				else if (phase == Detail::kWheelPhaseEnded)
					state = B_GESTURE_ENDED;
				_Send(B_GESTURE_LONG_PRESS, state, where);
				return B_SKIP_MESSAGE;
			}
			case B_MOUSE_DOWN:
				return _Down(message, view);
			case B_MOUSE_MOVED:
				if (view != NULL && !fWatchingTouches
					&& (fGestures & (B_GESTURE_PINCH | B_GESTURE_ROTATE)) != 0) {
					Detail::TouchRouteFilter::For(view->Window());
					fWatchingTouches = true;
				}
				return _Moved(message, view);
			case B_MOUSE_UP:
				return _Up(message, view);
			case B_MOUSE_WHEEL_CHANGED:
				return _Wheel(message, view);
			case kLongPressTimer:
				if (fDown && !fMoved && !fLongPressed) {
					fLongPressed = true;
					_Send(B_GESTURE_LONG_PRESS, B_GESTURE_BEGAN, fDownWhere);
				}
				delete fLongPress;
				fLongPress = NULL;
				return B_SKIP_MESSAGE;
			case kTapTimer:
				// no second tap came: the first was a tap
				delete fTapTimer;
				fTapTimer = NULL;
				if (fPendingTap && (fGestures & B_GESTURE_TAP) != 0)
					_Send(B_GESTURE_TAP, B_GESTURE_RECOGNIZED, fTapWhere);
				fPendingTap = false;
				return B_SKIP_MESSAGE;
			case 'mVtc':
				if (message->HasInt32("contact phase"))
					return B_DISPATCH_MESSAGE;
				// fall through: a two-point message from an older sender
			case 'mGst':
				if ((fGestures & (B_GESTURE_PINCH | B_GESTURE_ROTATE)) == 0)
					return B_DISPATCH_MESSAGE;
				fView = view;
				_Touches(message);
				// Another recognizer on this view may handle the other gesture.
				return B_DISPATCH_MESSAGE;
		}
		return B_DISPATCH_MESSAGE;
	}

private:
	enum { kLongPressTimer = 'mVgl', kTapTimer = 'mVgt' };

	filter_result _Down(BMessage* message, BView* view)
	{
		fView = view;
		BPoint where = message->GetPoint("be:view_where", BPoint());
		int32 buttons = message->GetInt32("buttons", B_PRIMARY_MOUSE_BUTTON);
		if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0
			&& (fGestures & B_GESTURE_LONG_PRESS) != 0) {
			// the touch filter's long press, where it clicks the secondary
			// button
			_Send(B_GESTURE_LONG_PRESS, B_GESTURE_BEGAN, where);
			_Send(B_GESTURE_LONG_PRESS, B_GESTURE_ENDED, where);
			return B_SKIP_MESSAGE;
		}
		fDown = true;
		fMoved = false;
		fLongPressed = false;
		fDownWhere = where;
		fDownTime = system_time();
		if ((fGestures & B_GESTURE_LONG_PRESS) != 0) {
			delete fLongPress;
			BMessage timer(kLongPressTimer);
			fLongPress = new BMessageRunner(BMessenger(view), &timer,
				500000, 1);
		}
		// a view with double taps waits for the second: its presses are
		// the filter's
		return (fGestures & B_GESTURE_DOUBLE_TAP) != 0
			? B_SKIP_MESSAGE : B_DISPATCH_MESSAGE;
	}

	filter_result _Moved(BMessage* message, BView* view)
	{
		if (!fDown)
			return B_DISPATCH_MESSAGE;
		BPoint where = message->GetPoint("be:view_where", fDownWhere);
		if (fabsf(where.x - fDownWhere.x) > kSlop
			|| fabsf(where.y - fDownWhere.y) > kSlop)
			fMoved = true;
		if (fLongPressed) {
			_Send(B_GESTURE_LONG_PRESS, B_GESTURE_CHANGED, where);
			return B_SKIP_MESSAGE;
		}
		return B_DISPATCH_MESSAGE;
	}

	filter_result _Up(BMessage* message, BView* view)
	{
		if (!fDown)
			return B_DISPATCH_MESSAGE;
		fDown = false;
		delete fLongPress;
		fLongPress = NULL;
		BPoint where = message->GetPoint("be:view_where", fDownWhere);
		if (fLongPressed) {
			_Send(B_GESTURE_LONG_PRESS, B_GESTURE_ENDED, where);
			return B_SKIP_MESSAGE;
		}
		if (fMoved)
			return B_DISPATCH_MESSAGE;
		bool wantsDouble = (fGestures & B_GESTURE_DOUBLE_TAP) != 0;
		if (wantsDouble && fPendingTap
			&& fabsf(where.x - fTapWhere.x) < kSlop * 2
			&& fabsf(where.y - fTapWhere.y) < kSlop * 2) {
			fPendingTap = false;
			delete fTapTimer;
			fTapTimer = NULL;
			_Send(B_GESTURE_DOUBLE_TAP, B_GESTURE_RECOGNIZED, where);
			return B_SKIP_MESSAGE;
		}
		if ((fGestures & B_GESTURE_TAP) == 0 && !wantsDouble)
			return B_DISPATCH_MESSAGE;
		if (!wantsDouble) {
			_Send(B_GESTURE_TAP, B_GESTURE_RECOGNIZED, where);
			return B_DISPATCH_MESSAGE;
		}
		// wait to see whether a second tap comes
		fPendingTap = true;
		fTapWhere = where;
		delete fTapTimer;
		BMessage timer(kTapTimer);
		fTapTimer = new BMessageRunner(BMessenger(view), &timer, 300000, 1);
		return B_SKIP_MESSAGE;
	}

	filter_result _Wheel(BMessage* message, BView* view)
	{
		float pixelsX, pixelsY;
		if ((fGestures & (B_GESTURE_PAN | B_GESTURE_SWIPE)) == 0
			|| message->FindFloat("be:wheel_pixel_delta_x", &pixelsX) != B_OK
			|| message->FindFloat("be:wheel_pixel_delta_y", &pixelsY) != B_OK)
			return B_DISPATCH_MESSAGE;
		fView = view;
		int32 phase = message->GetInt32("be:wheel_phase",
			Detail::kWheelPhaseNone);
		bool momentum = message->GetBool("be:wheel_momentum", false);
		bool lift = message->GetBool("be:wheel_lift", false);
		if (momentum && !lift) {
			// the glide: the finger is gone
			return (fGestures & B_GESTURE_PAN) != 0 ? B_SKIP_MESSAGE
				: B_DISPATCH_MESSAGE;
		}
		if (phase == Detail::kWheelPhaseBegan || !fPanning) {
			fPanning = true;
			fPanStart = system_time();
			fTranslation = BPoint(0, 0);
			BPoint where;
			uint32 buttons;
			view->GetMouse(&where, &buttons, false);
			fPanWhere = where;
			if ((fGestures & B_GESTURE_PAN) != 0)
				_Send(B_GESTURE_PAN, B_GESTURE_BEGAN, where);
		}
		// the finger moves against the scrolling
		fTranslation.x -= pixelsX;
		fTranslation.y -= pixelsY;
		bool ended = lift || phase == Detail::kWheelPhaseEnded
			|| phase == Detail::kWheelPhaseNone;
		BPoint velocity(message->GetFloat("be:wheel_velocity_x", 0) * -1,
			message->GetFloat("be:wheel_velocity_y", 0) * -1);
		if ((fGestures & B_GESTURE_PAN) != 0) {
			BMessage* extra = new BMessage;
			extra->AddPoint("translation", fTranslation);
			extra->AddPoint("velocity", velocity);
			_Send(B_GESTURE_PAN, ended ? B_GESTURE_ENDED : B_GESTURE_CHANGED,
				fPanWhere + fTranslation, extra);
		}
		if (ended) {
			fPanning = false;
			bigtime_t took = system_time() - fPanStart;
			float distance = fmaxf(fabsf(fTranslation.x),
				fabsf(fTranslation.y));
			if ((fGestures & B_GESTURE_SWIPE) != 0 && took < 500000
				&& distance > TargetSize()) {
				int32 direction;
				if (fabsf(fTranslation.x) > fabsf(fTranslation.y))
					direction = fTranslation.x < 0 ? B_SWIPE_LEFT
						: B_SWIPE_RIGHT;
				else
					direction = fTranslation.y < 0 ? B_SWIPE_UP
						: B_SWIPE_DOWN;
				BMessage* extra = new BMessage;
				extra->AddInt32("direction", direction);
				extra->AddPoint("translation", fTranslation);
				_Send(B_GESTURE_SWIPE, B_GESTURE_RECOGNIZED, fPanWhere, extra);
			}
		}
		return (fGestures & B_GESTURE_PAN) != 0 ? B_SKIP_MESSAGE
			: B_DISPATCH_MESSAGE;
	}

	// Two fingers (B_MOBILE_TOUCHES): "phase" (int32 wheel phase), "where"
	// (BPoint, each finger, screen).
	filter_result _Touches(BMessage* message)
	{
		BPoint a, b;
		if (message->FindPoint("where", 0, &a) != B_OK
			|| message->FindPoint("where", 1, &b) != B_OK)
			return B_SKIP_MESSAGE;
		int32 phase = message->GetInt32("phase", Detail::kWheelPhaseChanged);
		float distance = hypotf(b.x - a.x, b.y - a.y);
		float angle = atan2f(b.y - a.y, b.x - a.x);
		BPoint middle((a.x + b.x) / 2, (a.y + b.y) / 2);
		if (fView != NULL && fView->LockLooper()) {
			fView->ConvertFromScreen(&middle);
			fView->UnlockLooper();
		}
		if (phase == Detail::kWheelPhaseBegan || fPinchDistance <= 0) {
			fPinchDistance = fmaxf(1.0f, distance);
			fPinchAngle = angle;
		}
		GestureState state = phase == Detail::kWheelPhaseBegan
			? B_GESTURE_BEGAN : phase == Detail::kWheelPhaseEnded
				? B_GESTURE_ENDED : B_GESTURE_CHANGED;
		if ((fGestures & B_GESTURE_PINCH) != 0) {
			BMessage* extra = new BMessage;
			extra->AddFloat("scale", distance / fPinchDistance);
			_Send(B_GESTURE_PINCH, state, middle, extra);
		}
		if ((fGestures & B_GESTURE_ROTATE) != 0) {
			BMessage* extra = new BMessage;
			extra->AddFloat("rotation", atan2f(sinf(angle - fPinchAngle),
				cosf(angle - fPinchAngle)));
			_Send(B_GESTURE_ROTATE, state, middle, extra);
		}
		if (state == B_GESTURE_ENDED)
			fPinchDistance = 0;
		return B_SKIP_MESSAGE;
	}

	void _Send(GestureType gesture, GestureState state, BPoint where,
		BMessage* extra = NULL)
	{
		BMessage message(fMessage);
		if (extra != NULL) {
			message.Append(*extra);
			delete extra;
		}
		if (gesture == B_GESTURE_LONG_PRESS) {
			if (state == B_GESTURE_BEGAN) {
				if (TableView* table = dynamic_cast<TableView*>(fView))
					fHeldIndex = table->IndexOf(where);
				else if (CardGrid* cards = dynamic_cast<CardGrid*>(fView))
					fHeldIndex = cards->IndexAt(where);
				else if (GridView* grid = dynamic_cast<GridView*>(fView))
					fHeldIndex = grid->IndexAt(where);
				else if (TabBar* tabs = dynamic_cast<TabBar*>(fView))
					fHeldIndex = tabs->IndexAt(where);
				else
					fHeldIndex = -1;
			}
			message.SetInt32("index", fHeldIndex);
		}
		message.SetInt32("gesture", gesture);
		message.SetInt32("state", state);
		message.SetPoint("where", where);
		message.SetInt64("when", system_time());
		if (fTarget.IsValid())
			fTarget.SendMessage(&message);
		else if (fView != NULL)
			BMessenger(fView).SendMessage(&message);
	}

	static constexpr float kSlop = 12;

	bool fWatchingTouches = false;
	uint32 fGestures;
	BMessenger fTarget;
	BMessage fMessage;
	int32 fHeldIndex = -1;
	BView* fView = NULL;
	bool fDown = false;
	bool fMoved = false;
	bool fLongPressed = false;
	BPoint fDownWhere;
	bigtime_t fDownTime = 0;
	BMessageRunner* fLongPress = NULL;
	BMessageRunner* fTapTimer = NULL;
	bool fPendingTap = false;
	BPoint fTapWhere;
	bool fPanning = false;
	bigtime_t fPanStart = 0;
	BPoint fPanWhere;
	BPoint fTranslation;
	float fPinchDistance = 0;
	float fPinchAngle = 0;
};


inline filter_result
Detail::HoldQueryFilter::Filter(BMessage* message, BHandler** target)
{
	BWindow* window = dynamic_cast<BWindow*>(Looper());
	BPoint where;
	if (window == NULL || message->FindPoint("where", &where) != B_OK)
		return B_SKIP_MESSAGE;
	for (BView* view = window->FindView(window->ConvertFromScreen(where));
			view != NULL; view = view->Parent()) {
		BList* filters = view->FilterList();
		for (int32 i = 0; filters != NULL && i < filters->CountItems(); i++) {
			GestureFilter* filter = dynamic_cast<GestureFilter*>(
				(BMessageFilter*)filters->ItemAt(i));
			if (filter == NULL
				|| (filter->Gestures() & B_GESTURE_LONG_PRESS) == 0)
				continue;
			BMessage claim('mVhc');
			claim.AddInt64("press", message->GetInt64("press", -1));
			claim.AddMessenger("view", BMessenger(view));
			message->SendReply(&claim);
			return B_SKIP_MESSAGE;
		}
	}
	return B_SKIP_MESSAGE;
}


// Attach a recognizer that sends a copy of an application's message.
inline void
AddGesture(BView* view, uint32 gestures, const BMessage& message,
	BMessenger target = BMessenger())
{
	view->AddFilter(new GestureFilter(gestures, target, &message));
	if (view->Window() != NULL && view->Window()->IsLocked())
		Detail::TouchRouteFilter::For(view->Window());
}


// Two-finger touches, from a touch screen driver that reports them to the
// mobile touch filter, to the view under the fingers (see GestureFilter).
const uint32 B_MOBILE_TOUCHES = 'mVtc';


inline filter_result
Detail::TouchRouteFilter::Filter(BMessage* message, BHandler**)
{
	BWindow* window = dynamic_cast<BWindow*>(Looper());
	int32 device = message->GetInt32("device", -1);
	int32 phase = message->GetInt32("phase", 0);
	int32 active = message->GetInt32("active", 0);
	BPoint first;
	if (window == NULL || device < 0 || message->FindPoint("where", &first) != B_OK)
		return B_SKIP_MESSAGE;
	if (phase == kWheelPhaseBegan) {
		Capture capture;
		raw.erase(std::remove_if(raw.begin(), raw.end(),
			[](const BMessenger& m) { return !m.IsValid(); }), raw.end());
		for (BView* view = window->FindView(window->ConvertFromScreen(first));
				view != NULL; view = view->Parent()) {
			BMessenger target(view);
			if (!capture.raw.IsValid() && std::find(raw.begin(), raw.end(), target) != raw.end())
				capture.raw = target;
			ScrollView* scroll = dynamic_cast<ScrollView*>(view);
			if (!capture.scroll.IsValid() && scroll != NULL && scroll->CanZoom())
				capture.scroll = target;
			BList* filters = view->FilterList();
			for (int32 i = 0; !capture.gesture.IsValid() && filters != NULL
					&& i < filters->CountItems(); i++) {
				GestureFilter* filter = dynamic_cast<GestureFilter*>(
					(BMessageFilter*)filters->ItemAt(i));
				if (filter != NULL && (filter->Gestures() & (B_GESTURE_PINCH | B_GESTURE_ROTATE)))
					capture.gesture = target;
			}
		}
		streams[device] = capture;
	}
	auto at = streams.find(device);
	if (at == streams.end())
		return B_SKIP_MESSAGE;
	Capture& capture = at->second;
	if (capture.raw.IsValid()) {
		BMessage frame(*message);
		frame.what = B_MOBILE_TOUCHES;
		BLooper* looper = NULL;
		BView* view = dynamic_cast<BView*>(capture.raw.Target(&looper));
		if (view != NULL && looper == window) {
			BPoint screen;
			for (int32 i = 0; frame.FindPoint("where", i, &screen) == B_OK; i++)
				frame.AddPoint("point", view->ConvertFromScreen(screen));
			window->PostMessage(&frame, view);
		}
	}

	auto sendPair = [&](int32 pairPhase) {
		BMessage pair('mGst');
		pair.AddInt32("phase", pairPhase);
		pair.AddPoint("where", capture.a);
		pair.AddPoint("where", capture.b);
		if (capture.gesture.IsValid())
			capture.gesture.SendMessage(&pair, (BHandler*)NULL, 0);
		if (capture.scroll.IsValid()) {
			pair.what = 'mZom';
			capture.scroll.SendMessage(&pair, (BHandler*)NULL, 0);
		}
	};
	if (capture.paired) {
		int32 id;
		bool hasA = false, hasB = false;
		for (int32 i = 0; message->FindInt32("id", i, &id) == B_OK; i++) {
			if (id == capture.first) {
				message->FindPoint("where", i, &capture.a);
				hasA = i < active;
			} else if (id == capture.second) {
				message->FindPoint("where", i, &capture.b);
				hasB = i < active;
			}
		}
		if (hasA && hasB)
			sendPair(kWheelPhaseChanged);
		else {
			sendPair(kWheelPhaseEnded);
			capture.paired = false;
		}
	}
	if (!capture.paired && active >= 2
		&& message->FindInt32("id", 0, &capture.first) == B_OK
		&& message->FindInt32("id", 1, &capture.second) == B_OK) {
		capture.paired = true;
		capture.a = first;
		message->FindPoint("where", 1, &capture.b);
		sendPair(kWheelPhaseBegan);
	}
	if (phase == kWheelPhaseEnded)
		streams.erase(at);
	return B_SKIP_MESSAGE;
}


// #pragma mark - Choices and filters (version 6)

namespace Detail {

class ChoiceList : public BControl {
public:
	virtual ~ChoiceList() { DetachAccessible(this); }

	virtual void AttachedToWindow()
	{
		BControl::AttachedToWindow();
#ifdef B_MOBILE_KIT_ACCESSIBILITY
		AttachChoices(this, B_ACCESSIBLE_ROLE_GROUP);
#endif
	}

	virtual void DetachedFromWindow()
	{
		fPressed = fHover = -1;
		DetachAccessible(this);
		BControl::DetachedFromWindow();
	}

	virtual BSize MinSize()
	{
		float width = TargetSize();
		for (size_t i = 0; i < fLabels.size(); i++)
			width = fmaxf(width, ceilf(StringWidth(
				fKind == kRadio ? fLabels[i].String() : Label()))
				+ TargetSize() + Metrics::Space(2) + (fRemove ? TargetSize() : 0));
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(width, TargetSize() * std::max(1, _ChoiceCount())));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(fKind == kChip ? MinSize().width : B_SIZE_UNLIMITED, MinSize().height));
	}

	virtual BSize PreferredSize() { return MinSize(); }

	virtual void SetLabel(const char* label)
	{
		BControl::SetLabel(label);
		InvalidateLayout();
		Invalidate();
	}

	virtual void SetValue(int32 value)
	{
		if (fKind != kRadio)
			value = value != 0;
		else if (value < -1 || value >= _ChoiceCount())
			return;
		BControl::SetValue(value);
	}

	virtual void Draw(BRect update)
	{
		FillBarBehind(this, update);
		const Skin& skin = CurrentSkin();
		float pad = Metrics::Space();
		PushState();
		SetDrawingMode(B_OP_ALPHA);
		for (int32 i = 0; i < _ChoiceCount(); i++) {
			BRect row = _Row(i);
			if (!row.Intersects(update))
				continue;
			bool selected = _Selected(i);
			bool chip = fKind == kChip;
			bool active = selected && chip;
			BRect face = chip ? VisibleRect(row) : row.InsetByCopy(2, 3);
			float radius = chip ? Metrics::PillRadius(face) : Metrics::MediumRadius();
			if (IsEnabled() && Focused(this) && i == std::max(0, fKind == kRadio
					? Value() : 0))
				DrawFocus(this, face, radius, 2);
			rgb_color ink = Muted(active ? ActiveText() : skin.controlText, IsEnabled());
			rgb_color top = skin.fillTop, bottom = skin.fillBottom;
			TintColors(top, bottom);
			if (chip) {
				DrawPlate(this, face, radius, active ? top : skin.controlTop,
					active ? bottom : skin.controlBottom);
			} else {
				SetHighColor(Parent() != NULL && Parent()->ViewColor() != B_TRANSPARENT_COLOR
					? Parent()->ViewColor() : ui_color(B_PANEL_BACKGROUND_COLOR));
				FillRoundRect(face, radius, radius);
			}
			if (IsEnabled() && (i == fHover || i == fPressed))
				StateWash(this, face, radius, fPressed == i && fHover == i);

			float r = floorf(ControlHeight() * 0.31f);
			BPoint center(floorf(row.left + TargetSize() / 2),
				floorf((row.top + row.bottom) / 2));
			BRect box = LayoutRect(row, BRect(center.x - r, center.y - r,
				center.x + r, center.y + r));
			if (!chip) {
				float corner = fKind == kRadio ? r : Metrics::SmallRadius();
				DrawPlate(this, box, corner, selected ? top : skin.trackTop,
					selected ? bottom : skin.trackBottom);
				if (!selected) {
					SetHighColor(Muted(skin.displaySecondary, IsEnabled()));
					StrokeRoundRect(box, corner, corner);
				}
				if (selected && fKind == kRadio) {
					SetHighColor(Muted(ActiveText(), IsEnabled()));
					FillEllipse(box.InsetByCopy(ceilf(r / 2), ceilf(r / 2)));
				} else if (selected)
					DrawGlyph(this, B_GLYPH_CHECK, box.InsetByCopy(2, 2),
						Muted(ActiveText(), IsEnabled()));
			} else if (active)
				DrawGlyph(this, B_GLYPH_CHECK, box, ink);
			if (fRemove)
				DrawGlyph(this, B_GLYPH_CLOSE, _Close().InsetByCopy(
					floorf(TargetSize() * 0.3f), floorf(TargetSize() * 0.3f)), ink);
			BRect label = face;
			label.left += chip && !active ? pad * 2 : TargetSize();
			label.right -= fRemove ? TargetSize() : pad * 2;
			BString text(fKind == kRadio ? fLabels[i].String() : Label());
			TruncateString(&text, B_TRUNCATE_END, fmaxf(0, label.Width()));
			if (!chip)
				label.right = label.left + ceilf(StringWidth(text.String()));
			DrawCentered(this, text.String(), LayoutRect(row, label), ink,
				active ? skin.selectedEmboss : skin.controlEmboss);
		}
		PopState();
	}

	virtual void MouseDown(BPoint point)
	{
		if (!IsEnabled())
			return;
		fPressed = fHover = _Hit(point);
		fClosing = _Close().Contains(point);
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
		Invalidate();
	}

	virtual void MouseMoved(BPoint point, uint32 transit, const BMessage*)
	{
		int32 index = transit == B_EXITED_VIEW ? -1 : _Hit(point);
		if (index != fHover) {
			fHover = index;
			Invalidate();
		}
	}

	virtual void MouseUp(BPoint point)
	{
		int32 index = fPressed;
		fPressed = fHover = -1;
		Invalidate();
		if (index >= 0 && _Hit(point) == index && fClosing == _Close().Contains(point))
			_Choose(index, fClosing);
	}

	virtual void KeyDown(const char* bytes, int32 length)
	{
		if (length == 1 && IsEnabled()) {
			int32 i = fKind == kRadio ? std::max(0, Value()) : 0;
			if (bytes[0] == B_SPACE || bytes[0] == B_ENTER)
				return _Choose(i, false);
			if (fRemove && (bytes[0] == B_DELETE || bytes[0] == B_BACKSPACE))
				return _Choose(0, true);
			if (fKind == kRadio) {
				if (bytes[0] == B_UP_ARROW || bytes[0] == B_LEFT_ARROW)
					return _Choose(i - 1, false);
				if (bytes[0] == B_DOWN_ARROW || bytes[0] == B_RIGHT_ARROW)
					return _Choose(i + 1, false);
			}
		}
		BControl::KeyDown(bytes, length);
	}

protected:
	enum Kind { kCheck, kRadio, kChip };

	ChoiceList(const char* name, const char* label, BMessage* message,
		Kind kind, bool remove = false)
		:
		BControl(name, label, message, B_WILL_DRAW | B_NAVIGABLE | B_FULL_UPDATE_ON_RESIZE),
		fKind(kind),
		fRemove(remove)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		if (kind != kRadio)
			_Append(label);
		else
			SetValueNoUpdate(-1);
	}

	void _Append(const char* label)
	{
		fLabels.push_back(BString(label));
		InvalidateLayout();
		Invalidate();
	}

private:
	int32 _ChoiceCount() const { return (int32)fLabels.size(); }
	bool _Selected(int32 i) const { return fKind == kRadio ? Value() == i : Value() != 0; }

	BRect _Row(int32 i) const
	{
		BRect r = Bounds();
		r.top += i * TargetSize();
		r.bottom = r.top + TargetSize() - 1;
		return r;
	}

	BRect _Close() const
	{
		if (!fRemove)
			return BRect();
		BRect r = _Row(0);
		r.left = r.right - TargetSize() + 1;
		return LayoutRect(Bounds(), r);
	}

	int32 _Hit(BPoint point) const
	{
		if (Bounds().Contains(point)) {
			for (int32 i = 0; i < _ChoiceCount(); i++) {
				if (_Row(i).Contains(point))
					return i;
			}
		}
		return -1;
	}

	void _Choose(int32 index, bool remove)
	{
		if (!IsEnabled() || index < 0 || index >= _ChoiceCount())
			return;
		if (!remove)
			SetValue(fKind == kRadio ? index : !Value());
		if (Message() != NULL) {
			BMessage event(*Message());
			event.AddInt32("index", index);
			event.AddBool("remove", remove);
			Invoke(&event);
		}
	}

#ifdef B_MOBILE_KIT_ACCESSIBILITY
	friend class ChoiceAccessible<ChoiceList>;

	void _DescribeChoice(int32 index, AccessibleChoice& item)
	{
		item.name = fKind == kRadio ? fLabels[index].String() : Label();
		item.role = fKind == kRadio ? B_ACCESSIBLE_ROLE_RADIO_BUTTON
			: B_ACCESSIBLE_ROLE_CHECK_BOX;
		item.states = B_ACCESSIBLE_STATE_CHECKABLE;
		if (_Selected(index))
			item.states |= B_ACCESSIBLE_STATE_CHECKED;
		if (!IsEnabled())
			item.states |= B_ACCESSIBLE_STATE_DISABLED;
		item.frame = _Row(index);
		item.close = _Close();
	}

	void _ActOnChoice(int32 index, bool close, accessible_action)
	{
		_Choose(index, close);
	}
#endif

	Kind fKind;
	bool fRemove;
	std::vector<BString> fLabels;
	int32 fPressed = -1;
	int32 fHover = -1;
	bool fClosing = false;
};

} // namespace Detail


class Checkbox : public Detail::ChoiceList {
public:
	Checkbox(const char* name, const char* label, BMessage* message)
		: ChoiceList(name, label, message, kCheck) {}
};


class RadioGroup : public Detail::ChoiceList {
public:
	RadioGroup(const char* name, BMessage* message)
		: ChoiceList(name, NULL, message, kRadio) {}

	void AddOption(const char* label) { _Append(label); }
};


// The owner removes the chip on "remove" = true. Taps elsewhere toggle it.
class Chip : public Detail::ChoiceList {
public:
	Chip(const char* name, const char* label, BMessage* message, bool removable = false)
		: ChoiceList(name, label, message, kChip, removable) {}
};


// Value() is the lower endpoint. The final message carries both endpoints.
class RangeSlider : public Detail::InteractiveControl {
public:
	RangeSlider(const char* name, BMessage* message, int32 minimum = 0,
		int32 maximum = 100)
		:
		InteractiveControl(name, NULL, message, B_WILL_DRAW | B_NAVIGABLE | B_FULL_UPDATE_ON_RESIZE),
		fMin(std::min(minimum, maximum)),
		fMax(std::max(minimum, maximum)),
		fUpper(fMax)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		SetValueNoUpdate(fMin);
	}

	virtual ~RangeSlider() { Detail::DetachAccessible(this); }

	virtual void AttachedToWindow()
	{
		BControl::AttachedToWindow();
		SetDirectTouch(this);
#ifdef B_MOBILE_KIT_ACCESSIBILITY
		Detail::AttachChoices(this, B_ACCESSIBLE_ROLE_GROUP);
#endif
	}

	virtual void DetachedFromWindow()
	{
		SetDirectTouch(this, false);
		fTracking = false;
		Detail::DetachAccessible(this);
		BControl::DetachedFromWindow();
	}

	int32 Lower() const { return Value(); }
	int32 Upper() const { return fUpper; }
	virtual void SetValue(int32 value) { SetRange(value, fUpper); }

	void SetRange(int32 lower, int32 upper)
	{
		fUpper = std::min(fMax, std::max(fMin, upper));
		BControl::SetValue(std::min(fUpper, std::max(fMin, lower)));
		Invalidate();
	}

	virtual BSize MinSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(TargetSize() * 4, TargetSize()));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, TargetSize()));
	}

	virtual void Draw(BRect update)
	{
		FillBarBehind(this, update);
		Detail::DrawLevel(this, _Track(), _Fraction(Upper()), IsEnabled(),
			fTracking || Detail::Focused(this), _Fraction(Lower()), !fHigh);
	}

	virtual void MouseDown(BPoint point)
	{
		if (!IsEnabled())
			return;
		fTracking = true;
		fHigh = _At(point) > ((double)Lower() + Upper()) / 2;
		if (Lower() == Upper())
			fHigh = _At(point) > Lower() || Lower() == fMin;
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS | B_NO_POINTER_HISTORY);
		_Change(_At(point), false);
	}

	virtual void MouseMoved(BPoint point, uint32, const BMessage*)
	{
		if (fTracking && IsEnabled())
			_Change(_At(point), false);
	}

	virtual void MouseUp(BPoint point)
	{
		if (fTracking) {
			fTracking = false;
			if (IsEnabled())
				_Change(_At(point), true);
			Invalidate();
		}
	}

	virtual void KeyDown(const char* bytes, int32 length)
	{
		if (IsEnabled() && length == 1) {
			switch (bytes[0]) {
				case B_SPACE:
				case B_ENTER:
					fHigh = !fHigh;
					Invalidate();
					return;
				case B_HOME: return _Change(fMin, true);
				case B_END: return _Change(fMax, true);
				case B_LEFT_ARROW:
				case B_RIGHT_ARROW:
					return _Step((bytes[0] == B_RIGHT_ARROW) != Detail::IsRightToLeft());
				case B_UP_ARROW: return _Step(true);
				case B_DOWN_ARROW: return _Step(false);
			}
		}
		BControl::KeyDown(bytes, length);
	}

private:
	BRect _Track() const { return Bounds().InsetByCopy(ceilf(TargetSize() / 2), 0); }

	float _Fraction(int32 value) const
	{
		float t = (value - (double)fMin) / std::max(1.0, fMax - (double)fMin);
		return Detail::IsRightToLeft() ? 1 - t : t;
	}

	int32 _At(BPoint point) const
	{
		BRect r = _Track();
		double t = std::min(1.0, std::max(0.0, (point.x - r.left) / fmax(1, r.Width())));
		return (int32)round(fMin + (Detail::IsRightToLeft() ? 1 - t : t)
			* (fMax - (double)fMin));
	}

	void _Step(bool up)
	{
		int32 v = fHigh ? Upper() : Lower();
		if (up ? v < fMax : v > fMin)
			_Change(up ? v + 1 : v - 1, true);
	}

	void _Change(int32 value, bool commit)
	{
		if (fHigh)
			SetRange(Lower(), std::max(value, Lower()));
		else
			SetRange(value, Upper());
		if (commit && Message() != NULL) {
			BMessage event(*Message());
			event.SetInt32("lower", Lower());
			event.SetInt32("upper", Upper());
			Invoke(&event);
		}
	}

#ifdef B_MOBILE_KIT_ACCESSIBILITY
	friend class Detail::ChoiceAccessible<RangeSlider>;
	int32 _ChoiceCount() const { return 2; }

	void _DescribeChoice(int32 index, Detail::AccessibleChoice& item)
	{
		item.name = index ? Detail::KitString("Upper limit") : Detail::KitString("Lower limit");
		item.role = B_ACCESSIBLE_ROLE_SLIDER;
		item.actions = B_ACCESSIBLE_ACTION_INCREMENT | B_ACCESSIBLE_ACTION_DECREMENT;
		if (!IsEnabled())
			item.states |= B_ACCESSIBLE_STATE_DISABLED;
		item.minimum = index ? Lower() : fMin;
		item.maximum = index ? fMax : Upper();
		item.current = index ? Upper() : Lower();
		item.value << (int32)item.current;
		float x = _Track().left + _Fraction(item.current) * _Track().Width();
		item.frame = BRect(x - TargetSize() / 2, Bounds().top,
			x + TargetSize() / 2, Bounds().bottom);
	}

	void _ActOnChoice(int32 index, bool, accessible_action action)
	{
		if (IsEnabled()) {
			fHigh = index != 0;
			_Step(action == B_ACCESSIBLE_ACTION_INCREMENT);
		}
	}
#endif

	int32 fMin, fMax, fUpper;
	bool fHigh = false;
	bool fTracking = false;
};


// #pragma mark - Feedback and disclosure

namespace Detail {

class Symbol : public BView {
public:
	Symbol(Glyph glyph, Tone tone, float size)
		:
		BView("symbol", B_WILL_DRAW),
		fGlyph(glyph),
		fTone(tone)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		SetExplicitMinSize(BSize(size, size));
		SetExplicitMaxSize(BSize(size, size));
	}

	virtual void Draw(BRect)
	{
		BRect box = Bounds();
		if (fTone == B_TONE_NEUTRAL) {
			DrawGlyph(this, fGlyph, box, CurrentSkin().displayActive);
		} else {
			SetHighColor(ToneColor(fTone));
			FillEllipse(box);
			float inset = roundf(box.Width() * 0.18f);
			DrawGlyph(this, fGlyph, box.InsetByCopy(inset, inset), make_color(255, 255, 255));
		}
	}

private:
	Glyph fGlyph;
	Tone fTone;
};


class Explanation : public BTextView {
public:
	Explanation(const char* text, alignment align)
		:
		BTextView("description")
	{
		SetText(text);
		MakeEditable(false);
		MakeSelectable(false);
		SetAlignment(align);
		SetWordWrap(true);
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		SetLowUIColor(B_PANEL_BACKGROUND_COLOR);
		_Update();
	}

	virtual void MessageReceived(BMessage* message)
	{
		BTextView::MessageReceived(message);
		if (message->what == B_COLORS_UPDATED)
			_Update();
	}

private:
	void _Update()
	{
		BFont font = Metrics::Font(Metrics::Body);
		rgb_color ink = ui_color(B_PANEL_TEXT_COLOR);
		SetFontAndColor(&font, B_FONT_ALL, &ink);
	}
};

} // namespace Detail


class InlineBanner : public BGroupView {
public:
	InlineBanner(const char* text, Tone tone = B_TONE_INFO, BControl* action = NULL)
		:
		BGroupView("banner", B_HORIZONTAL, Metrics::Space(1.5f))
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		GroupLayout()->SetInsets(Metrics::Space());
		Glyph glyph = tone == B_TONE_SUCCESS ? B_GLYPH_CHECK
			: tone == B_TONE_WARNING ? B_GLYPH_WARNING
			: tone == B_TONE_ERROR ? B_GLYPH_CLEAR : B_GLYPH_INFO;
		GroupLayout()->AddView(new Detail::Symbol(glyph, tone, ControlHeight()));
		GroupLayout()->AddView(new Detail::Explanation(text,
			Detail::IsRightToLeft() ? B_ALIGN_RIGHT : B_ALIGN_LEFT), 1);
		if (action != NULL)
			GroupLayout()->AddView(action);
	}
};


class EmptyState : public BGroupView {
public:
	EmptyState(Glyph glyph, const char* title, const char* explanation,
		BControl* action = NULL)
		:
		BGroupView("empty state", B_VERTICAL, Metrics::Space())
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		GroupLayout()->SetInsets(Metrics::Space(2));
		GroupLayout()->AddView(new Detail::Symbol(glyph, B_TONE_NEUTRAL, TargetSize()));
		BStringView* heading = new BStringView("title", title);
		BFont font = Metrics::Font(Metrics::Title);
		heading->SetFont(&font);
		heading->SetAlignment(B_ALIGN_CENTER);
		GroupLayout()->AddView(heading);
		GroupLayout()->AddView(new Detail::Explanation(explanation, B_ALIGN_CENTER));
		if (action != NULL)
			GroupLayout()->AddView(action);
	}
};


// Static placeholders need no timer and respect reduced motion. Replace the
// whole view with the real rows once the model has loaded.
class SkeletonView : public BView {
public:
	explicit SkeletonView(int32 rows = 3)
		:
		BView("loading", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fRows(std::max(1, rows))
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		float height = TargetSize() * fRows;
		SetExplicitMinSize(BSize(3 * TargetSize(), height));
		SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, height));
	}

	virtual void Draw(BRect update)
	{
		float gap = Metrics::Space();
		SetHighColor(MixColors(CurrentSkin().pageBottom, CurrentSkin().pageText, 0.17f));
		for (int32 i = 0; i < fRows; i++) {
			float y = i * TargetSize();
			BRect box(gap, y + gap, TargetSize() - gap, y + TargetSize() - gap);
			FillEllipse(Detail::LayoutRect(Bounds(), box));
			BRect line(TargetSize() + gap, y + gap * 2, Bounds().right * 0.85f,
				y + gap * 3);
			FillRoundRect(Detail::LayoutRect(Bounds(), line), gap / 2, gap / 2);
			line.OffsetBy(0, gap * 2);
			line.right -= line.Width() * (i % 2 ? 0.25f : 0.4f);
			FillRoundRect(Detail::LayoutRect(Bounds(), line), gap / 2, gap / 2);
		}
	}

private:
	int32 fRows;
};


class ExpansionPanel : public BGroupView {
public:
	ExpansionPanel(const char* title, BView* content, bool expanded = false)
		:
		BGroupView("disclosure", B_VERTICAL, Metrics::Space()),
		fHeader(new Header(this, title)),
		fBody(content)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		GroupLayout()->AddView(fHeader);
		GroupLayout()->AddView(fBody);
		SetExpanded(expanded);
	}

	bool IsExpanded() const { return !fBody->IsHidden(fBody); }

	void SetExpanded(bool expanded)
	{
		if (expanded != IsExpanded()) {
			if (expanded)
				fBody->Show();
			else
				fBody->Hide();
		}
		fHeader->SetGlyph(expanded ? B_GLYPH_REMOVE : B_GLYPH_ADD);
		fHeader->SetValue(expanded);
		InvalidateLayout();
	}

private:
	class Header : public MetalButton {
	public:
		Header(ExpansionPanel* owner, const char* title)
			:
			MetalButton("disclosure", title, NULL),
			fOwner(owner)
		{
		}

		virtual status_t Invoke(BMessage* = NULL)
		{
			if (IsEnabled())
				fOwner->SetExpanded(!fOwner->IsExpanded());
			return B_OK;
		}

	private:
		ExpansionPanel* fOwner;
	};

	Header* fHeader;
	BView* fBody;
};


// A timed, non-modal alternative to a passive Toast. Copy the undo message
// (including a stable record identifier) before the caller changes its model.
class Snackbar : public BWindow {
public:
	Snackbar(BWindow* owner, const char* text, const BMessenger& target,
		const BMessage& action, const char* label = NULL)
		:
		BWindow(owner->Frame(), "snackbar", B_NO_BORDER_WINDOW_LOOK,
			B_FLOATING_SUBSET_WINDOW_FEEL, B_NOT_MOVABLE | B_NOT_RESIZABLE
				| B_ASYNCHRONOUS_CONTROLS | B_CLOSE_ON_ESCAPE),
		fTarget(target),
		fAction(action),
		fAnnouncement(text)
	{
		AddToSubset(owner);
		MetalButton* button = new MetalButton("action",
			label != NULL ? label : Detail::KitString("Undo"), new BMessage('mVun'),
			B_PILL_BUTTON, label != NULL ? B_GLYPH_NONE : B_GLYPH_UNDO);
		button->SetProminent(true);
		BStringView* notice = new BStringView("message", text);
		notice->SetExplicitMinSize(BSize(0, B_SIZE_UNSET));
		notice->SetTruncation(B_TRUNCATE_END);
		float gap = Metrics::Space();
		BLayoutBuilder::Group<>(this, B_HORIZONTAL, gap)
			.SetInsets(2 * gap, gap, gap, gap)
			.Add(notice, 1)
			.Add(button);
		BRect area = owner->Frame();
		float width = fminf(area.Width() - 4 * gap, TargetSize() * 10);
		ResizeTo(width, TargetSize() + 2 * gap);
		MoveTo(area.left + floorf((area.Width() - width) / 2),
			area.bottom - Bounds().Height() - TargetSize() - 2 * gap);
		button->MakeFocus(true);
	}

	void Go(bigtime_t duration = 6000000)
	{
		BMessage quit(B_QUIT_REQUESTED);
		BMessageRunner::StartSending(BMessenger(this), &quit, duration, 1);
#ifdef B_MOBILE_KIT_ACCESSIBILITY
		BAccessible::Announce(fAnnouncement.String());
#endif
		Show();
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what == 'mVun') {
			if (fTarget.IsValid()) {
				fTarget.SendMessage(&fAction, (BHandler*)NULL, 100000);
				fTarget = BMessenger();
			}
			PostMessage(B_QUIT_REQUESTED);
			return;
		}
		BWindow::MessageReceived(message);
	}

private:
	BMessenger fTarget;
	BMessage fAction;
	BString fAnnouncement;
};


inline void
ShowToast(BWindow* owner, const char* text, const BMessenger& target,
	const BMessage& undo)
{
	(new Snackbar(owner, text, target, undo))->Go();
}


// Attach with view->AddFilter(menu). Secondary clicks, long presses and
// Shift+F10 share the same choices and original row index.
class ContextMenu : public GestureFilter {
public:
	explicit ContextMenu(const char* title, BMessenger target = BMessenger())
		:
		GestureFilter(B_GESTURE_LONG_PRESS, BMessenger(), &_Trigger()),
		fTitle(title),
		fTarget(target)
	{
	}

	void AddAction(const char* label, const BMessage& action,
		ActionStyle style = B_ACTION_DEFAULT)
	{
		fActions.push_back({ BString(label), action, style });
	}

	virtual filter_result Filter(BMessage* message, BHandler** target)
	{
		BView* view = dynamic_cast<BView*>(*target);
		bool key = (message->what == B_UNMAPPED_KEY_DOWN || message->what == B_KEY_DOWN)
			&& message->GetInt32("key", -1) == B_F10_KEY
			&& (message->GetInt32("modifiers", 0) & B_SHIFT_KEY) != 0;
		if (view == NULL || (!key && message->what != _Trigger().what))
			return GestureFilter::Filter(message, target);
		if (!key && message->GetInt32("state", 0) != B_GESTURE_BEGAN)
			return B_SKIP_MESSAGE;
		BControl* control = dynamic_cast<BControl*>(view);
		if (fActions.empty() || (control != NULL && !control->IsEnabled()))
			return B_SKIP_MESSAGE;
		int32 index = message->GetInt32("index", -1);
		if (key) {
			if (BListView* list = dynamic_cast<BListView*>(view))
				index = list->CurrentSelection();
		} else if (dynamic_cast<MetalButton*>(view) != NULL
			|| dynamic_cast<TableView*>(view) != NULL) {
			// Only cancel controls with a pending click and an outside-release path.
			view->MouseUp(BPoint(view->Bounds().left - 1, view->Bounds().top - 1));
		}
		ActionSheet* sheet = new ActionSheet(view->Window(), fTitle.String());
		sheet->SetTarget(fTarget.IsValid() ? fTarget : BMessenger(view->Window()));
		for (size_t i = 0; i < fActions.size(); i++) {
			BMessage event(fActions[i].message);
			event.SetInt32("index", index);
			sheet->AddAction(fActions[i].label.String(), event, fActions[i].style);
		}
		sheet->OpenFrom(view);
		return B_SKIP_MESSAGE;
	}

private:
	static const BMessage& _Trigger()
	{
		static const BMessage trigger('mVcm');
		return trigger;
	}

	struct Action {
		BString label;
		BMessage message;
		ActionStyle style;
	};

	BString fTitle;
	BMessenger fTarget;
	std::vector<Action> fActions;
};


// A non-blocking modal drawer. The grip is a full touch target. Drag it,
// tap it, or use Space/Enter to switch between the two heights.
class BottomSheet : public BWindow {
public:
	BottomSheet(BWindow* owner, const char* title, BView* content)
		:
		BWindow(owner->Frame(), title, B_NO_BORDER_WINDOW_LOOK,
			owner->Feel() == B_MODAL_APP_WINDOW_FEEL ? B_MODAL_APP_WINDOW_FEEL
				: B_MODAL_SUBSET_WINDOW_FEEL, B_NOT_MOVABLE | B_NOT_RESIZABLE
				| B_ASYNCHRONOUS_CONTROLS | B_CLOSE_ON_ESCAPE),
		fOwner(owner),
		fArea(owner->Frame())
	{
		if (Feel() == B_MODAL_SUBSET_WINDOW_FEEL)
			AddToSubset(owner);
		Grip* grip = new Grip(this, title);
		MetalBar* header = new MetalBar("sheet header", B_MOBILE_BOTTOM_BAR);
		header->GroupLayout()->AddView(grip, 1);
		header->GroupLayout()->AddView(new MetalButton("close", NULL,
			new BMessage(B_QUIT_REQUESTED), B_PLAIN_BUTTON, B_GLYPH_CLOSE));
		BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
			.Add(header)
			.Add(new ScrollView("sheet content", content), 1);
		grip->MakeFocus(true);
	}

	// Call before Open to align the resting edge with the owner's content.
	// Keep distinct snap points and leave room for the grip and a row.
	void SetCollapsedHeight(float height) { fCollapsedHeight = height; }

	float CollapsedHeight() const
	{
		float height = fCollapsedHeight > 0 ? fCollapsedHeight : fArea.Height() * 0.4f;
		float minimum = fmaxf(TargetSize() * 2, fArea.Height() * 0.3f);
		return roundf(fminf(fArea.Height() * 0.5f, fmaxf(minimum, height)));
	}

	void Open(bool expanded = false)
	{
		fExpanded = expanded;
		_Place(_Height());
		fFollow.Start(this, 'mVbf', 150000);
		Show();
	}

	void SetExpanded(bool expanded)
	{
		fExpanded = expanded;
		fMotion.Stop();
		if (ReduceMotion()) {
			_Place(_Height());
			return;
		}
		fFrom = Bounds().Height();
		fStart = system_time();
		fMotion.Start(this, 'mVbs');
		if (!fMotion.IsRunning())
			_Place(_Height());
	}

	virtual void MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case 'mVbs':
			{
				if (!fMotion.IsRunning())
					return;
				float t = (system_time() - fStart) / (float)Motion::Settle;
				_Place(fFrom + (_Height() - fFrom) * Detail::EaseOut(t));
				if (t >= 1)
					fMotion.Stop();
				return;
			}
			case 'mVbf':
			{
				BMessage get(B_GET_PROPERTY);
				get.AddSpecifier("Frame");
				if (!fOwner.IsValid())
					PostMessage(B_QUIT_REQUESTED);
				else
					fOwner.SendMessage(&get, this, 0);
				return;
			}
			case B_REPLY:
			{
				BRect frame;
				if (message->FindRect("result", &frame) == B_OK
					&& frame.IsValid() && frame != fArea) {
					fArea = frame;
					_Place(_Height());
					return;
				}
				break;
			}
			case B_MOBILE_NAVIGATE_BACK:
			case B_MOBILE_WINDOW_QUERY:
			{
				BMessage reply(B_REPLY);
				reply.SetBool("primary", false);
				reply.SetBool("modal", true);
				reply.SetBool("handled", true);
				message->SendReply(&reply);
				if (message->what == B_MOBILE_NAVIGATE_BACK)
					PostMessage(B_QUIT_REQUESTED);
				return;
			}
		}
		BWindow::MessageReceived(message);
	}

private:
	class Grip : public MetalButton {
	public:
		Grip(BottomSheet* sheet, const char* title)
			:
			MetalButton("grip", title, NULL, B_PLAIN_BUTTON),
			fSheet(sheet)
		{
			SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, TargetSize()));
		}

		virtual void AttachedToWindow()
		{
			MetalButton::AttachedToWindow();
			SetDirectTouch(this);
		}

		virtual void Draw(BRect update)
		{
			BRect bounds = Bounds();
			FillBarBehind(this, update);
			// Balance the close target on the right without reducing the
			// draggable area on the left.
			float x = floorf(Window()->Bounds().Width() / 2) - Frame().left;
			bounds.left = 2 * x - bounds.right;
			float r = Metrics::Space(3);
			SetHighColor(fTracking || Detail::Focused(this)
				? CurrentSkin().displayActive : CurrentSkin().controlBorder);
			FillRoundRect(BRect(x - r, 4, x + r, 8), 2, 2);
			BFont font = Metrics::Font(Metrics::Section);
			SetFont(&font);
			bounds.top += 10;
			DrawCentered(this, Label(), bounds, CurrentSkin().controlText,
				CurrentSkin().controlEmboss);
		}

		// Modal windows receive pixel deltas on shells that route direct
		// touch only to a primary window. Ignore inertia after lift.
		virtual void MessageReceived(BMessage* event)
		{
			float delta;
			if (event->what != B_MOUSE_WHEEL_CHANGED
				|| event->FindFloat("be:wheel_pixel_delta_y", &delta) != B_OK)
				return MetalButton::MessageReceived(event);
			int32 phase = event->GetInt32("be:wheel_phase", 0);
			bool glide = event->GetBool("be:wheel_momentum", false);
			if (phase == Detail::kWheelPhaseBegan) {
				fSheet->fMotion.Stop();
				fInitial = fSheet->Bounds().Height();
				fWheel = 0;
				fTracking = true;
			}
			if (!fTracking)
				return;
			if (!glide) {
				fWheel += delta;
				fSheet->_Place(fInitial + fWheel);
			}
			if (phase == Detail::kWheelPhaseEnded || glide)
				_Settle(-fWheel);
		}

		virtual status_t Invoke(BMessage* = NULL)
		{
			fSheet->SetExpanded(!fSheet->fExpanded);
			return B_OK;
		}

		virtual void MouseDown(BPoint point)
		{
			fSheet->fMotion.Stop();
			fStart = ConvertToScreen(point).y;
			fInitial = fSheet->Bounds().Height();
			fTracking = true;
			SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS | B_NO_POINTER_HISTORY);
			Invalidate();
		}

		virtual void MouseMoved(BPoint point, uint32, const BMessage*)
		{
			if (fTracking)
				fSheet->_Place(fInitial + fStart - ConvertToScreen(point).y);
		}

		virtual void MouseUp(BPoint point)
		{
			if (!fTracking)
				return;
			_Settle(ConvertToScreen(point).y - fStart);
		}

		void _Settle(float dy)
		{
			fTracking = false;
			Invalidate();
			if (fabsf(dy) < Metrics::Space())
				Invoke();
			else if (fInitial - dy < fSheet->CollapsedHeight() * 0.625f)
				fSheet->PostMessage(B_QUIT_REQUESTED);
			else
				fSheet->SetExpanded(fInitial - dy
					> (fSheet->CollapsedHeight() + fSheet->fArea.Height() * 0.9f) / 2);
		}

	private:
		BottomSheet* fSheet;
		bool fTracking = false;
		float fStart = 0, fInitial = 0, fWheel = 0;
	};

	float _Height() const { return fExpanded ? fArea.Height() * 0.9f : CollapsedHeight(); }

	void _Place(float height)
	{
		float width = fminf(fArea.Width(), TargetSize() * 14);
		height = roundf(fminf(fArea.Height() * 0.90f, fmaxf(TargetSize() * 2, height)));
		ResizeTo(width, height);
		MoveTo(fArea.left + floorf((fArea.Width() - width) / 2),
			fArea.bottom - Bounds().Height());
	}

	BMessenger fOwner;
	BRect fArea;
	float fCollapsedHeight = 0;
	bool fExpanded = false;
	Detail::Ticker fMotion, fFollow;
	float fFrom = 0;
	bigtime_t fStart = 0;
};


// #pragma mark - Accessibility (version 5)

// The kit's controls publish what they are to assistive technologies (the
// screen reader, agents) where the system's accessibility interface is
// there: an application built with the Interface Kit's private headers
// (UsePrivateHeaders interface). Elsewhere these do nothing.

// (Accessible.h is included at the top, where it is there.)


namespace Detail {

#ifdef B_MOBILE_KIT_ACCESSIBILITY

// The root represents the host view. Its children and their optional close
// buttons retain their IDs while their positions are queried repeatedly.
template<class View>
class ChoiceAccessible : public BAccessible {
public:
	ChoiceAccessible(View* view, accessible_role role)
		:
		fView(view), fParent(NULL), fRole(role), fIndex(-1), fClose(false)
	{
	}

	virtual ~ChoiceAccessible()
	{
		for (size_t i = 0; i < fChildren.size(); i++)
			delete fChildren[i];
	}

	virtual accessible_role Role() const
	{
		if (fParent == NULL || fClose)
			return fRole;
		return _Item().role;
	}

	virtual BString Name() const
	{
		if (fParent == NULL)
			return fView->Name();
		BString name = _Item().name;
		if (!fClose)
			return name;
		BString label;
		label.SetToFormat(KitString("Close %s"), name.String());
		return label;
	}

	virtual BString Value() const
	{
		return fParent != NULL && !fClose ? _Item().value : BString();
	}

	virtual BRect Frame() const
	{
		if (fParent == NULL)
			return fView->ConvertToScreen(fView->Bounds());
		AccessibleChoice item = _Item();
		return fView->ConvertToScreen(fClose ? item.close : item.frame);
	}

	virtual uint64 States() const
	{
		uint64 states = fView->IsHidden() ? B_ACCESSIBLE_STATE_INVISIBLE : 0;
		if (fParent == NULL)
			return states;
		AccessibleChoice item = _Item();
		states |= fClose ? (item.states & B_ACCESSIBLE_STATE_DISABLED) : item.states;
		if (!(fClose ? item.close : item.frame).Intersects(fView->Bounds()))
			states |= B_ACCESSIBLE_STATE_OFFSCREEN;
		return states;
	}

	virtual bool GetRange(double& value, double& minimum, double& maximum) const
	{
		if (fParent == NULL || fClose)
			return false;
		AccessibleChoice item = _Item();
		if (item.maximum <= item.minimum)
			return false;
		value = item.current;
		minimum = item.minimum;
		maximum = item.maximum;
		return true;
	}

	virtual BAccessible* Parent() const { return fParent; }

	virtual int32 CountChildren() const
	{
		if (fParent == NULL)
			return fView->_ChoiceCount();
		return !fClose && _Item().close.IsValid() ? 1 : 0;
	}

	virtual BAccessible* ChildAt(int32 index) const
	{
		if (index < 0 || index >= CountChildren())
			return NULL;
		while ((int32)fChildren.size() <= index) {
			bool close = fParent != NULL;
			int32 item = close ? fIndex : (int32)fChildren.size();
			fChildren.push_back(new ChoiceAccessible(fView, this, item, close));
		}
		return fChildren[index];
	}

	virtual uint32 Actions() const
	{
		if (fParent == NULL || fIndex >= fView->_ChoiceCount())
			return 0;
		AccessibleChoice item = _Item();
		if ((item.states & B_ACCESSIBLE_STATE_DISABLED) != 0)
			return 0;
		if (fClose)
			return item.close.IsValid() ? B_ACCESSIBLE_ACTION_PRESS : 0;
		return item.actions;
	}

	virtual status_t PerformAction(accessible_action action)
	{
		if (action == 0 || (action & (action - 1)) != 0 || (Actions() & action) == 0)
			return B_NOT_ALLOWED;
		fView->_ActOnChoice(fIndex, fClose, action);
		return B_OK;
	}

	virtual void AddProperties(BMessage& node) const
	{
		if (fParent != NULL && !fClose) {
			node.AddInt32("index", fIndex);
			node.AddInt32("count", fView->_ChoiceCount());
		}
	}

private:
	ChoiceAccessible(View* view, const ChoiceAccessible* parent, int32 index, bool close)
		:
		fView(view), fParent(const_cast<ChoiceAccessible*>(parent)),
		fRole(B_ACCESSIBLE_ROLE_BUTTON), fIndex(index), fClose(close)
	{
	}

	AccessibleChoice _Item() const
	{
		AccessibleChoice item;
		if (fIndex >= 0 && fIndex < fView->_ChoiceCount())
			fView->_DescribeChoice(fIndex, item);
		return item;
	}

	View* fView;
	ChoiceAccessible* fParent;
	accessible_role fRole;
	int32 fIndex;
	bool fClose;
	mutable std::vector<ChoiceAccessible*> fChildren;
};

template<class View>
inline void
AttachChoices(View* view, accessible_role role)
{
	AttachNode(view, new ChoiceAccessible<View>(view, role));
}


// The nodes the kit made, by view; the windows' threads share it.
inline std::vector<std::pair<BView*, BAccessible*> >&
AccessibleNodes()
{
	static std::vector<std::pair<BView*, BAccessible*> > nodes;
	return nodes;
}


inline BLocker&
AccessibleNodesLock()
{
	static BLocker lock("mobile kit accessibility");
	return lock;
}

// A whole kit control as one node: a switch is a toggle button, a slider
// a slider, a stepper a spin button, a page control "page 2 of 5".
class ControlAccessible : public BAccessible {
public:
	explicit ControlAccessible(BView* view)
		:
		fView(view)
	{
	}

	virtual accessible_role Role() const
	{
		if (dynamic_cast<Switch*>(fView) != NULL)
			return B_ACCESSIBLE_ROLE_TOGGLE_BUTTON;
		if (dynamic_cast<TouchSlider*>(fView) != NULL
			|| dynamic_cast<MetalSlider*>(fView) != NULL
			|| dynamic_cast<PageControl*>(fView) != NULL)
			return B_ACCESSIBLE_ROLE_SLIDER;
		if (dynamic_cast<Stepper*>(fView) != NULL)
			return B_ACCESSIBLE_ROLE_SPIN_BUTTON;
		if (dynamic_cast<ProgressView*>(fView) != NULL
			|| dynamic_cast<ActivityIndicator*>(fView) != NULL)
			return B_ACCESSIBLE_ROLE_PROGRESS_BAR;
		if (dynamic_cast<MetalButton*>(fView) != NULL)
			return B_ACCESSIBLE_ROLE_BUTTON;
		return B_ACCESSIBLE_ROLE_UNKNOWN;
	}

	virtual BString Name() const
	{
		BControl* control = dynamic_cast<BControl*>(fView);
		if (control != NULL && control->Label() != NULL
			&& control->Label()[0] != '\0')
			return control->Label();
		if (MetalButton* button = dynamic_cast<MetalButton*>(fView)) {
			const char* glyph = GlyphName(button->GetGlyph());
			if (glyph[0] != '\0')
				return glyph;
		}
		return fView->Name();
	}

	virtual BString Value() const
	{
		BString value;
		if (Switch* toggle = dynamic_cast<Switch*>(fView))
			value = KitString(toggle->IsOn() ? "On" : "Off");
		else if (MetalSlider* slider = dynamic_cast<MetalSlider*>(fView))
			value.SetToFormat("%d%%", (int)roundf(slider->Value() / 10.0f));
		else if (PageControl* pages = dynamic_cast<PageControl*>(fView)) {
			value.SetToFormat(KitString("Page %d of %d"),
				(int)pages->Value() + 1, (int)pages->PageCount());
		} else if (ActivityIndicator* spinner
				= dynamic_cast<ActivityIndicator*>(fView))
			value = KitString(spinner->IsAnimating() ? "In progress" : "");
		else if (ProgressView* progress = dynamic_cast<ProgressView*>(fView))
			value.SetToFormat("%d%%", (int)roundf(progress->Progress() * 100));
		else if (dynamic_cast<MetalButton*>(fView) != NULL)
			;
		else if (BControl* control = dynamic_cast<BControl*>(fView))
			value << control->Value();
		return value;
	}

	virtual bool GetRange(double& value, double& minimum,
		double& maximum) const
	{
		int32 low, high;
		if (MetalSlider* slider = dynamic_cast<MetalSlider*>(fView)) {
			value = slider->Value();
			minimum = 0;
			maximum = 1000;
			return true;
		}
		if (TouchSlider* slider = dynamic_cast<TouchSlider*>(fView)) {
			slider->GetLimits(&low, &high);
			value = slider->Value();
		} else if (Stepper* stepper = dynamic_cast<Stepper*>(fView)) {
			stepper->GetLimits(&low, &high);
			value = stepper->Value();
		} else if (ProgressView* progress
				= dynamic_cast<ProgressView*>(fView)) {
			value = progress->Progress();
			minimum = 0;
			maximum = 1;
			return true;
		} else
			return false;
		minimum = low;
		maximum = high;
		return true;
	}

	virtual uint64 States() const
	{
		uint64 states = 0;
		BControl* control = dynamic_cast<BControl*>(fView);
		if (control != NULL) {
			states |= B_ACCESSIBLE_STATE_FOCUSABLE;
			if (!control->IsEnabled())
				states |= B_ACCESSIBLE_STATE_DISABLED;
			if (control->IsFocus())
				states |= B_ACCESSIBLE_STATE_FOCUSED;
		}
		if (Switch* toggle = dynamic_cast<Switch*>(fView)) {
			states |= B_ACCESSIBLE_STATE_CHECKABLE;
			if (toggle->IsOn())
				states |= B_ACCESSIBLE_STATE_CHECKED;
		}
		if (dynamic_cast<ActivityIndicator*>(fView) != NULL)
			states |= B_ACCESSIBLE_STATE_BUSY;
		if (fView->IsHidden())
			states |= B_ACCESSIBLE_STATE_INVISIBLE;
		return states;
	}

	virtual BRect Frame() const
	{
		return fView->ConvertToScreen(fView->Bounds());
	}

	virtual uint32 Actions() const
	{
		if (dynamic_cast<Switch*>(fView) != NULL
			|| dynamic_cast<MetalButton*>(fView) != NULL)
			return B_ACCESSIBLE_ACTION_PRESS | B_ACCESSIBLE_ACTION_FOCUS;
		if (dynamic_cast<BControl*>(fView) != NULL)
			return B_ACCESSIBLE_ACTION_INCREMENT
				| B_ACCESSIBLE_ACTION_DECREMENT | B_ACCESSIBLE_ACTION_FOCUS;
		return 0;
	}

	virtual status_t PerformAction(accessible_action action)
	{
		BControl* control = dynamic_cast<BControl*>(fView);
		if (control == NULL || !control->IsEnabled())
			return B_NOT_ALLOWED;
		switch (action) {
			case B_ACCESSIBLE_ACTION_FOCUS:
				control->MakeFocus(true);
				return B_OK;
			case B_ACCESSIBLE_ACTION_PRESS:
				if (Switch* toggle = dynamic_cast<Switch*>(fView)) {
					toggle->SetValue(toggle->IsOn() ? B_CONTROL_OFF
						: B_CONTROL_ON);
					toggle->Invoke();
					return B_OK;
				}
				if (dynamic_cast<MetalButton*>(fView) != NULL) {
					control->Invoke();
					return B_OK;
				}
				return B_NOT_SUPPORTED;
			case B_ACCESSIBLE_ACTION_INCREMENT:
			case B_ACCESSIBLE_ACTION_DECREMENT:
			{
				// as the arrow keys do
				char key = action == B_ACCESSIBLE_ACTION_INCREMENT
					? B_RIGHT_ARROW : B_LEFT_ARROW;
				if (dynamic_cast<Stepper*>(fView) != NULL)
					key = action == B_ACCESSIBLE_ACTION_INCREMENT
						? B_UP_ARROW : B_DOWN_ARROW;
				control->KeyDown(&key, 1);
				return B_OK;
			}
			default:
				return B_NOT_SUPPORTED;
		}
	}

private:
	BView* fView;
};


// A table as a list whose items are its rows: the title is the name, the
// detail the description, the badge or switch the value.
class TableAccessible;

class RowAccessible : public BAccessible {
public:
	RowAccessible(TableAccessible* table, int32 index)
		:
		fTable(table),
		fIndex(index)
	{
	}

	virtual accessible_role Role() const;
	virtual BString Name() const;
	virtual BString Description() const;
	virtual BString Value() const;
	virtual uint64 States() const;
	virtual BRect Frame() const;
	virtual BAccessible* Parent() const;
	virtual uint32 Actions() const;
	virtual status_t PerformAction(accessible_action action);

	virtual int32 CountChildren() const;
	virtual BAccessible* ChildAt(int32 index) const;
	virtual ~RowAccessible()
	{
		delete fEdit;
		delete fDelete;
	}

	virtual void AddProperties(BMessage& node) const;

	int32 Index() const { return fIndex; }

private:
	class EditButton : public BAccessible {
	public:
		EditButton(RowAccessible* row, bool confirm)
			: fRow(row), fConfirm(confirm) {}

		virtual accessible_role Role() const { return B_ACCESSIBLE_ROLE_BUTTON; }
		virtual BString Name() const;
		virtual BRect Frame() const;
		virtual BAccessible* Parent() const { return fRow; }
		virtual uint32 Actions() const;
		virtual status_t PerformAction(accessible_action action);

	private:
		RowAccessible* fRow;
		bool fConfirm;
	};

	bool _HasEditButton() const;
	bool _Confirming() const;
	status_t _Edit(bool confirm);
	mutable EditButton* fEdit = NULL;
	mutable EditButton* fDelete = NULL;
	TableRow* _Row() const;

	TableAccessible* fTable;
	int32 fIndex;
};


class TableAccessible : public BAccessible {
public:
	explicit TableAccessible(TableView* table)
		:
		fTable(table)
	{
	}

	virtual ~TableAccessible()
	{
		for (size_t i = 0; i < fRows.size(); i++)
			delete fRows[i];
	}

	virtual accessible_role Role() const { return B_ACCESSIBLE_ROLE_LIST; }
	virtual BString Name() const { return fTable->Name(); }

	virtual uint64 States() const
	{
		uint64 states = B_ACCESSIBLE_STATE_FOCUSABLE
			| B_ACCESSIBLE_STATE_VERTICAL;
		if (fTable->IsFocus())
			states |= B_ACCESSIBLE_STATE_FOCUSED;
		if (fTable->IsMultipleSelectionEditing())
			states |= B_ACCESSIBLE_STATE_MULTI_SELECTABLE;
		return states;
	}

	virtual BRect Frame() const
	{
		return fTable->ConvertToScreen(fTable->Bounds());
	}

	virtual int32 CountChildren() const { return fTable->CountItems(); }

	virtual BAccessible* ChildAt(int32 index) const
	{
		if (index < 0 || index >= fTable->CountItems())
			return NULL;
		TableAccessible* self = const_cast<TableAccessible*>(this);
		while ((int32)self->fRows.size() <= index) {
			self->fRows.push_back(new RowAccessible(self,
				(int32)self->fRows.size()));
		}
		return fRows[index];
	}

	TableView* Table() const { return fTable; }

private:
	TableView* fTable;
	std::vector<RowAccessible*> fRows;
};


inline TableRow*
RowAccessible::_Row() const
{
	return fTable->Table()->RowAt(fIndex);
}


inline bool
RowAccessible::_HasEditButton() const
{
	TableRow* row = _Row();
	TableView* view = fTable->Table();
	return row != NULL && view->IsEditing() && !view->IsMultipleSelectionEditing()
		&& (row->DeleteMessage() != NULL || row->InsertMessage() != NULL);
}


inline bool
RowAccessible::_Confirming() const
{
	TableRow* row = _Row();
	return row != NULL && row->DeleteMessage() != NULL
		&& fTable->Table()->ConfirmingRow() == fIndex;
}


inline int32
RowAccessible::CountChildren() const
{
	return (_HasEditButton() ? 1 : 0) + (_Confirming() ? 1 : 0);
}


inline BAccessible*
RowAccessible::ChildAt(int32 index) const
{
	if (index < 0 || index >= CountChildren())
		return NULL;
	bool confirm = index == 1 || !_HasEditButton();
	EditButton*& button = confirm ? fDelete : fEdit;
	if (button == NULL)
		button = new EditButton(const_cast<RowAccessible*>(this), confirm);
	return button;
}


inline BString
RowAccessible::EditButton::Name() const
{
	TableRow* row = fRow->_Row();
	if (row == NULL)
		return BString();
	if (fConfirm)
		return row->DeleteLabel();
	if (row->InsertMessage() != NULL)
		return KitString("Add");
	return fRow->_Confirming() ? KitString("Cancel") : KitString("Show delete button");
}


inline BRect
RowAccessible::EditButton::Frame() const
{
	TableView* table = fRow->fTable->Table();
	BRect frame = table->ItemFrame(fRow->fIndex);
	return table->ConvertToScreen(fConfirm ? table->DeleteButtonRect(frame)
		: table->MinusRect(frame));
}


inline uint32
RowAccessible::EditButton::Actions() const
{
	return (fConfirm ? fRow->_Confirming() : fRow->_HasEditButton())
		? B_ACCESSIBLE_ACTION_PRESS : 0;
}


inline status_t
RowAccessible::EditButton::PerformAction(accessible_action action)
{
	if (action != B_ACCESSIBLE_ACTION_PRESS || Actions() == 0)
		return B_NOT_ALLOWED;
	return fRow->_Edit(fConfirm);
}


inline status_t
RowAccessible::_Edit(bool confirm)
{
	TableView* table = fTable->Table();
	TableRow* row = _Row();
	if (confirm) {
		table->_SetConfirm(-1);
		return table->_Send(row->DeleteMessage(), fIndex);
	} else if (row->InsertMessage() != NULL)
		return table->_Send(row->InsertMessage(), fIndex);
	else
		table->_SetConfirm(_Confirming() ? -1 : fIndex);
	return B_OK;
}


inline accessible_role
RowAccessible::Role() const
{
	TableRow* row = _Row();
	if (row != NULL && row->IsHeader())
		return B_ACCESSIBLE_ROLE_HEADING;
	if (row != NULL && row->IsFooter())
		return B_ACCESSIBLE_ROLE_LABEL;
	if (row != NULL && row->Accessory() == B_ROW_SWITCH)
		return B_ACCESSIBLE_ROLE_TOGGLE_BUTTON;
	return B_ACCESSIBLE_ROLE_LIST_ITEM;
}


inline BString
RowAccessible::Name() const
{
	TableRow* row = _Row();
	return row != NULL ? BString(row->Title()) : BString();
}


inline BString
RowAccessible::Description() const
{
	TableRow* row = _Row();
	return row != NULL ? BString(row->Detail()) : BString();
}


inline BString
RowAccessible::Value() const
{
	TableRow* row = _Row();
	if (row == NULL)
		return BString();
	if (row->Accessory() == B_ROW_SWITCH)
		return KitString(row->Switch() ? "On" : "Off");
	return row->Badge();
}


inline uint64
RowAccessible::States() const
{
	TableRow* row = _Row();
	uint64 states = 0;
	if (row == NULL)
		return B_ACCESSIBLE_STATE_INVISIBLE;
	if (row->IsTappable())
		states |= B_ACCESSIBLE_STATE_SELECTABLE;
	if (row->IsSelected())
		states |= B_ACCESSIBLE_STATE_SELECTED;
	if (row->Accessory() == B_ROW_CHECK || row->IsChecked())
		states |= B_ACCESSIBLE_STATE_CHECKED;
	if (row->Accessory() == B_ROW_SWITCH) {
		states |= B_ACCESSIBLE_STATE_CHECKABLE;
		if (row->Switch())
			states |= B_ACCESSIBLE_STATE_CHECKED;
	}
	if (row->Accessory() == B_ROW_CHEVRON)
		states |= B_ACCESSIBLE_STATE_HAS_POPUP;
	TableView* table = fTable->Table();
	BRect frame = table->ItemFrame(fIndex);
	if (!frame.Intersects(table->Bounds()))
		states |= B_ACCESSIBLE_STATE_OFFSCREEN;
	return states;
}


inline BRect
RowAccessible::Frame() const
{
	TableView* table = fTable->Table();
	return table->ConvertToScreen(table->ItemFrame(fIndex));
}


inline BAccessible*
RowAccessible::Parent() const
{
	return fTable;
}


inline uint32
RowAccessible::Actions() const
{
	TableRow* row = _Row();
	if (row == NULL || !row->IsTappable())
		return 0;
	return B_ACCESSIBLE_ACTION_PRESS | B_ACCESSIBLE_ACTION_SCROLL_TO;
}


inline status_t
RowAccessible::PerformAction(accessible_action action)
{
	TableRow* row = _Row();
	TableView* table = fTable->Table();
	if (row == NULL || !row->IsTappable())
		return B_NOT_ALLOWED;
	if (action == B_ACCESSIBLE_ACTION_SCROLL_TO) {
		table->ScrollToSelection();
		BRect frame = table->ItemFrame(fIndex);
		table->ScrollTo(BPoint(0, frame.top));
		return B_OK;
	}
	if (action != B_ACCESSIBLE_ACTION_PRESS || row->Message() == NULL)
		return B_NOT_SUPPORTED;
	if (table->IsEditing() && table->IsMultipleSelectionEditing()) {
		row->SetChecked(!row->IsChecked());
		table->InvalidateItem(fIndex);
	}
	return table->_Send(row->Message(), fIndex);
}


inline void
RowAccessible::AddProperties(BMessage& node) const
{
	node.AddInt32("index", fIndex);
	node.AddInt32("count", fTable->Table()->CountItems());
	TableRow* row = _Row();
	if (row != NULL && row->IsDestructive())
		node.AddBool("destructive", true);
}


inline void
AttachAccessible(BView* view)
{
	BAccessible* node;
	if (TableView* table = dynamic_cast<TableView*>(view))
		node = new TableAccessible(table);
	else
		node = new ControlAccessible(view);
	AttachNode(view, node);
}


inline void
AttachNode(BView* view, BAccessible* node)
{
	BAutolock locker(AccessibleNodesLock());
	if (BAccessible::Attach(view, node) != B_OK) {
		delete node;
		return;
	}
	// a view deleted while it was attached never got here through
	// DetachedFromWindow() (libbe forgot it): its node is the one to go
	std::vector<std::pair<BView*, BAccessible*> >& nodes
		= AccessibleNodes();
	for (size_t i = 0; i < nodes.size(); i++) {
		if (nodes[i].first == view) {
			delete nodes[i].second;
			nodes.erase(nodes.begin() + i);
			break;
		}
	}
	nodes.push_back(std::make_pair(view, node));
}


inline void
DetachAccessible(BView* view)
{
	BAutolock locker(AccessibleNodesLock());
	std::vector<std::pair<BView*, BAccessible*> >& nodes
		= AccessibleNodes();
	for (size_t i = 0; i < nodes.size(); i++) {
		if (nodes[i].first != view)
			continue;
		BAccessible::Detach(view);
		delete nodes[i].second;
		nodes.erase(nodes.begin() + i);
		return;
	}
}

#else	// B_MOBILE_KIT_ACCESSIBILITY

inline void AttachAccessible(BView*) {}
inline void DetachAccessible(BView*) {}

#endif	// B_MOBILE_KIT_ACCESSIBILITY

} // namespace Detail


// #pragma mark - FormView (version 5)

namespace Detail {

// Points the controls under root that have no target yet at target.
inline void
RetargetControls(BView* root, const BMessenger& target)
{
	for (int32 i = 0; i < root->CountChildren(); i++) {
		BView* child = root->ChildAt(i);
		if (BInvoker* invoker = dynamic_cast<BInvoker*>(child)) {
			if (!invoker->Messenger().IsValid()
				|| invoker->Target() == child->Window())
				invoker->SetTarget(target);
		}
		RetargetControls(child, target);
	}
}

} // namespace Detail


// A row of a FormView: a white card strip with a label on the left and a
// control (or a value) on the right, rounded at the ends of its section. A
// row with a message is tappable as a whole (a value row that opens a
// page, a button row).
class FormField : public BView {
public:
	FormField(const char* label, BView* control = NULL,
		BMessage* message = NULL)
		:
		BView(label, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE | B_FRAME_EVENTS),
		fLabel(label != NULL ? label : ""),
		fControl(control),
		fMessage(message)
	{
		// the card's colour: the controls in it paint what is behind them
		// from it (Draw() paints the form's ground at the corners)
		SetViewUIColor(B_LIST_BACKGROUND_COLOR);
		SetLowUIColor(B_LIST_BACKGROUND_COLOR);
		float size = be_plain_font->Size();
		BGroupLayout* layout = new BGroupLayout(B_HORIZONTAL, size * 0.6f);
		SetLayout(layout);
		layout->SetInsets(_LabelInset(), 2, size * 1.6f, 2);
		layout->AddItem(BSpaceLayoutItem::CreateGlue());
		if (control != NULL)
			layout->AddView(control);
	}

	virtual ~FormField()
	{
		delete fMessage;
	}

	BView* Control() const { return fControl; }
	BGroupLayout* GroupLayout() const
	{
		return static_cast<BGroupLayout*>(GetLayout());
	}

	void SetLabel(const char* label)
	{
		fLabel = label;
		GroupLayout()->SetInsets(_LabelInset(), 2,
			be_plain_font->Size() * 1.6f, 2);
		Invalidate();
	}

	// The grey value on the right of a row without a control.
	void SetValue(const char* value) { fValue = value; Invalidate(); }
	const char* Value() const { return fValue.String(); }

	void SetChevron(bool chevron) { fChevron = chevron; Invalidate(); }
	void SetStyle(ActionStyle style) { fStyle = style; Invalidate(); }
	void SetTarget(const BMessenger& target) { fTarget = target; }

	// Set by the form: where the row is in its section.
	void SetEdges(bool first, bool last)
	{
		fFirst = first;
		fLast = last;
		Invalidate();
	}

	virtual BSize MinSize()
	{
		BSize size = BView::MinSize();
		size.height = fmaxf(size.height, TargetSize());
		size.width = fmaxf(size.width, _LabelInset() + TargetSize());
		return BLayoutUtils::ComposeSize(ExplicitMinSize(), size);
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, fControl != NULL
				? fmaxf(BView::MinSize().height, TargetSize())
				: TargetSize()));
	}

	virtual BSize PreferredSize() { return MinSize(); }

	virtual void Draw(BRect update)
	{
		BRect bounds = Bounds();
		float size = be_plain_font->Size();
		float radius = ceilf(size * 0.8f);
		rgb_color ground = Detail::FormGround();
		rgb_color card = ui_color(B_LIST_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_LIST_ITEM_TEXT_COLOR);
		rgb_color line = MixColors(card, text, 0.22f);
		SetHighColor(ground);
		FillRect(bounds);
		BRect rounded = bounds;
		if (!fFirst)
			rounded.top -= radius * 2;
		if (!fLast)
			rounded.bottom += radius * 2;
		SetHighColor(line);
		FillRoundRect(rounded, radius, radius);
		rgb_color face = fPressed ? MixColors(card, ui_color(
			B_LIST_SELECTED_BACKGROUND_COLOR), 0.6f) : card;
		SetHighColor(face);
		FillRoundRect(rounded.InsetByCopy(1, 1), radius - 1, radius - 1);
		if (!fLast) {
			SetHighColor(MixColors(card, text, 0.14f));
			StrokeLine(BPoint(bounds.left + size, bounds.bottom),
				BPoint(bounds.right - 1, bounds.bottom));
		}
		SetDrawingMode(B_OP_ALPHA);
		BFont font(be_plain_font);
		font.SetSize(ceilf(size * 1.1f));
		SetFont(&font);
		font_height height;
		font.GetHeight(&height);
		float baseline = floorf((bounds.top + bounds.bottom + height.ascent
			- height.descent) / 2);
		if (fMessage != NULL && fControl == NULL && fValue.IsEmpty()
			&& !fChevron) {
			// a button row: the label centred, accent or red
			rgb_color color = fStyle == B_ACTION_DESTRUCTIVE
				? make_color(204, 34, 30) : Detail::RowValueColor();
			rgb_color tint;
			if (fStyle != B_ACTION_DESTRUCTIVE && CurrentTint(&tint))
				color = tint;
			SetHighColor(color);
			BFont bold(be_bold_font);
			bold.SetSize(font.Size());
			SetFont(&bold);
			DrawString(fLabel.String(), BPoint(floorf((bounds.left
				+ bounds.right - bold.StringWidth(fLabel.String())) / 2),
				baseline));
			return;
		}
		SetHighColor(IsEnabled() ? text : MixColors(card, text, 0.45f));
		BString label(fLabel);
		font.TruncateString(&label, B_TRUNCATE_END, bounds.Width() * 0.6f);
		DrawString(label.String(), BPoint(bounds.left + size, baseline));
		float right = bounds.right - size;
		if (fChevron) {
			float glyph = ceilf(size * 1.6f);
			BRect chevron(right - glyph, floorf((bounds.top + bounds.bottom
				- glyph) / 2), right, floorf((bounds.top + bounds.bottom
					+ glyph) / 2));
			DrawGlyph(this, B_GLYPH_CHEVRON, chevron,
				MixColors(card, text, 0.63f));
			right = chevron.left - size * 0.5f;
		}
		if (!fValue.IsEmpty()) {
			BString value(fValue);
			float room = right - bounds.left - size * 2
				- font.StringWidth(label.String());
			font.TruncateString(&value, B_TRUNCATE_MIDDLE, fmaxf(0, room));
			SetHighColor(Detail::RowValueColor());
			DrawString(value.String(), BPoint(right
				- font.StringWidth(value.String()), baseline));
		}
	}

	bool IsEnabled() const { return fEnabled; }
	void SetEnabled(bool enabled)
	{
		fEnabled = enabled;
		if (BControl* control = dynamic_cast<BControl*>(fControl))
			control->SetEnabled(enabled);
		Invalidate();
	}

	virtual void MouseDown(BPoint where)
	{
		if (fMessage == NULL || !fEnabled)
			return;
		fPressed = true;
		SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
		Invalidate();
	}

	virtual void MouseMoved(BPoint where, uint32, const BMessage*)
	{
		if (fPressed && !Bounds().Contains(where)) {
			fPressed = false;
			Invalidate();
		}
	}

	virtual void MouseUp(BPoint where)
	{
		if (!fPressed)
			return;
		fPressed = false;
		Invalidate();
		BMessage message(*fMessage);
		message.AddPointer("source", this);
		BMessenger target = fTarget.IsValid() ? fTarget : BMessenger(Window());
		target.SendMessage(&message);
	}

private:
	float _LabelInset() const
	{
		BFont font(be_plain_font);
		font.SetSize(ceilf(be_plain_font->Size() * 1.1f));
		return be_plain_font->Size() * 2
			+ fminf(font.StringWidth(fLabel.String()), TargetSize() * 5);
	}

	BString fLabel;
	BString fValue;
	BView* fControl;
	BMessage* fMessage;
	BMessenger fTarget;
	ActionStyle fStyle = B_ACTION_DEFAULT;
	bool fChevron = false;
	bool fFirst = true;
	bool fLast = true;
	bool fPressed = false;
	bool fEnabled = true;
};


// A settings form with grouped rows on a neutral ground,
// each section with an optional title above and a note below,
// holding switches, text fields, sliders, choices, values that open pages,
// and buttons. It scrolls (a kit ScrollView). Controls that have no target
// send to the form's target, or the window.
//
//	FormView* form = new FormView("settings");
//	form->AddSection("Sound");
//	form->AddSwitch("Vibrate", new BMessage(kVibrate), true);
//	form->AddSlider("Volume", new BMessage(kVolume), 0, 100, 60);
//	form->AddSection(NULL, "Shown on the lock screen.");
//	form->AddValue("Ringtone", "Marimba", new BMessage(kRingtone));
class FormView : public BView {
public:
	explicit FormView(const char* name)
		:
		BView(name, 0)
	{
		SetViewColor(Detail::FormGround());
		fContent = new BGroupView(B_VERTICAL, 0);
		fContent->SetViewColor(Detail::FormGround());
		float size = be_plain_font->Size();
		fContent->GroupLayout()->SetInsets(size, size * 0.5f, size, size * 2);
		fScroll = new ScrollView("form scroll", fContent);
		SetLayout(new BGroupLayout(B_VERTICAL, 0));
		AddChild(fScroll);
	}

	BStringView* AddHeading(const char* text)
	{
		BStringView* view = new BStringView("heading", text);
		BFont font(be_bold_font);
		view->SetFont(&font);
		view->SetExplicitMinSize(BSize(B_SIZE_UNSET,
			ceilf(be_plain_font->Size() * 2.6f)));
		view->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
		view->SetHighUIColor(B_LIST_ITEM_TEXT_COLOR);
		fContent->GroupLayout()->AddView(view);
		return view;
	}

	template<class Control>
	Control* AddControl(Control* control)
	{
		BMobileKit::TouchTarget(control);
		// as wide as the form, and still a touch target tall
		control->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED,
			control->ExplicitMaxSize().height));
		fContent->GroupLayout()->AddView(control);
		return control;
	}

	BStringView* AddText(const char* text, bool error = false)
	{
		BStringView* view = new BStringView("text", text);
		view->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
		if (error)
			view->SetHighUIColor(B_FAILURE_COLOR);
		else
			view->SetHighUIColor(B_LIST_ITEM_TEXT_COLOR, B_LIGHTEN_1_TINT);
		fContent->GroupLayout()->AddView(view);
		return view;
	}

	void AddView(BView* view, float weight = 1.0f)
	{
		fContent->GroupLayout()->AddView(view, weight);
	}
	void AddSpace()
	{
		fContent->GroupLayout()->AddItem(BSpaceLayoutItem::CreateVerticalStrut(
			be_plain_font->Size()));
	}

	void AddGlue()
	{
		fContent->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what == B_COLORS_UPDATED) {
			SetViewColor(Detail::FormGround());
			fContent->SetViewColor(Detail::FormGround());
			Invalidate();
			Detail::InvalidateTree(fContent);
		}
		BView::MessageReceived(message);
	}

	BGroupView* Content() const { return fContent; }
	ScrollView* Scroller() const { return fScroll; }
	void SetTarget(const BMessenger& target) { fTarget = target; }

	// Starts a section; its title above it, its note below it (either may
	// be NULL).
	void AddSection(const char* title = NULL, const char* footer = NULL)
	{
		_EndSection();
		float size = be_plain_font->Size();
		if (title != NULL && title[0] != '\0') {
			fContent->GroupLayout()->AddItem(
				BSpaceLayoutItem::CreateVerticalStrut(size * 0.6f));
			fContent->GroupLayout()->AddView(new Detail::SectionHeading(title));
		} else
			fContent->GroupLayout()->AddItem(
				BSpaceLayoutItem::CreateVerticalStrut(size * 1.4f));
		fFooter = footer != NULL ? footer : "";
	}

	FormField* AddRow(const char* label, BView* control = NULL,
		BMessage* message = NULL)
	{
		FormField* row = new FormField(label, control, message);
		fContent->GroupLayout()->AddView(row);
		fSection.push_back(row);
		return row;
	}

	Switch* AddSwitch(const char* label, BMessage* message, bool on = false)
	{
		Switch* toggle = new Switch(label, message, on);
		AddRow(label, toggle);
		return toggle;
	}

	TextInput* AddTextField(const char* label, const char* placeholder,
		BMessage* message, const char* text = NULL)
	{
		TextInput* field = new TextInput(label, placeholder, message);
		field->SetBorder(B_TEXT_BORDER_NONE);
		if (text != NULL)
			field->SetText(text);
		field->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
		FormField* row = AddRow(label, field);
		row->GroupLayout()->RemoveItem((int32)0);
		return field;
	}

	TouchSlider* AddSlider(const char* label, BMessage* message,
		int32 minimum, int32 maximum, int32 value)
	{
		TouchSlider* slider = new TouchSlider(label, message, minimum,
			maximum, value);
		slider->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
		FormField* row = AddRow(label, slider);
		row->GroupLayout()->RemoveItem((int32)0);
		return slider;
	}

	// A choice among a few: a pop-up that shows the chosen one. Its message
	// goes with "index" when the choice changes.
	MenuButton* AddChoice(const char* label, const char* const* choices,
		int32 selected, BMessage* message)
	{
		MenuButton* button = new MenuButton(label, "", message,
			B_ROUNDED_BUTTON);
		for (int32 i = 0; choices != NULL && choices[i] != NULL; i++)
			button->AddItem(choices[i]);
		button->SetShowsSelection(true);
		button->SetSelected(selected);
		AddRow(label, button);
		return button;
	}

	// A row with a grey value that opens a page when tapped.
	FormField* AddValue(const char* label, const char* value, BMessage* message)
	{
		FormField* row = AddRow(label, NULL, message);
		row->SetValue(value);
		row->SetChevron(message != NULL);
		return row;
	}

	// A whole-row button: accent, or red when destructive.
	FormField* AddButton(const char* label, BMessage* message,
		ActionStyle style = B_ACTION_DEFAULT)
	{
		FormField* row = AddRow(label, NULL, message);
		row->SetStyle(style);
		return row;
	}

	// Small grey text between sections.
	void AddNote(const char* text)
	{
		_EndSection();
		fContent->GroupLayout()->AddView(_Note(text));
	}

	virtual void AttachedToWindow()
	{
		BView::AttachedToWindow();
		_EndSection();
		BMessenger target = fTarget.IsValid() ? fTarget : BMessenger(Window());
		for (int32 i = 0; i < fContent->CountChildren(); i++) {
			if (FormField* row = dynamic_cast<FormField*>(fContent->ChildAt(i))) {
				Detail::RetargetControls(row, target);
				row->SetTarget(target);
			}
		}
	}

private:
	class FormNote : public BTextView {
	public:
		FormNote()
			:
			BTextView("note")
		{
		}

		virtual void MessageReceived(BMessage* message)
		{
			BTextView::MessageReceived(message);
			if (message->what == B_COLORS_UPDATED) {
				SetViewColor(Detail::FormGround());
				SetLowColor(Detail::FormGround());
				rgb_color color = Detail::SectionCaptionColor();
				SetFontAndColor(NULL, 0, &color);
				Invalidate();
			}
		}
	};

	BTextView* _Note(const char* text)
	{
		float size = be_plain_font->Size();
		BTextView* note = new FormNote;
		note->SetText(text);
		note->MakeEditable(false);
		note->MakeSelectable(false);
		note->SetWordWrap(true);
		note->SetViewColor(Detail::FormGround());
		note->SetLowColor(Detail::FormGround());
		BFont font(be_plain_font);
		font.SetSize(ceilf(size * 0.92f));
		rgb_color color = Detail::SectionCaptionColor();
		note->SetFontAndColor(&font, B_FONT_ALL, &color);
		note->SetInsets(size, size * 0.4f, size, size * 0.2f);
		return note;
	}

	void _EndSection()
	{
		for (size_t i = 0; i < fSection.size(); i++)
			fSection[i]->SetEdges(i == 0, i + 1 == fSection.size());
		fSection.clear();
		if (!fFooter.IsEmpty()) {
			fContent->GroupLayout()->AddView(_Note(fFooter.String()));
			fFooter.Truncate(0);
		}
	}

	BGroupView* fContent;
	ScrollView* fScroll;
	BMessenger fTarget;
	std::vector<FormField*> fSection;
	BString fFooter;
};


// #pragma mark - TouchPresentation (version 5)

// Swaps a window between its desktop views and its touch views as the
// shell adopts it and lets it go (B_MOBILE_VIEW_CHANGED), freeing the size
// limits for the touch presentation and putting them back, with the
// desktop frame, afterwards. Give it to PrepareWindow():
//
//	fPresentation = new TouchPresentation(this, desktopRoot, touchRoot);
//	PrepareWindow(this, *fPresentation);
//
// Call it again from the window's MessageReceived() on
// B_MOBILE_VIEW_CHANGED ("mobile"). The root that is out of the window is
// the window's to delete when it goes (DesktopRoot(), TouchRoot()).
class TouchPresentation {
public:
	TouchPresentation(BWindow* window, BView* desktop, BView* touch)
		:
		fWindow(window),
		fDesktop(desktop),
		fTouch(touch),
		fMobile(false)
	{
	}

	bool IsMobile() const { return fMobile; }
	BView* DesktopRoot() const { return fDesktop; }
	BView* TouchRoot() const { return fTouch; }

	// Call with the window locked; PrepareWindow() and the shell's
	// B_MOBILE_VIEW_CHANGED do.
	void operator()(bool mobile)
	{
		if (mobile == fMobile)
			return;
		fMobile = mobile;
		BView* out = mobile ? fDesktop : fTouch;
		BView* in = mobile ? fTouch : fDesktop;
		if (mobile) {
			fDesktopFrame = fWindow->Frame();
			fWindow->GetSizeLimits(&fMinWidth, &fMaxWidth, &fMinHeight,
				&fMaxHeight);
			fWindow->SetSizeLimits(0, 100000, 0, 100000);
		}
		if (out != NULL && out->Window() != NULL)
			out->RemoveSelf();
		if (in != NULL && in->Window() == NULL) {
			BLayout* layout = fWindow->GetLayout();
			if (layout != NULL)
				layout->AddView(in);
			else
				fWindow->AddChild(in);
		}
		if (!mobile) {
			fWindow->SetSizeLimits(fMinWidth, fMaxWidth, fMinHeight,
				fMaxHeight);
			if (fDesktopFrame.IsValid()) {
				fWindow->MoveTo(fDesktopFrame.LeftTop());
				fWindow->ResizeTo(fDesktopFrame.Width(),
					fDesktopFrame.Height());
			}
		}
	}

private:
	BWindow* fWindow;
	BView* fDesktop;
	BView* fTouch;
	bool fMobile;
	BRect fDesktopFrame;
	float fMinWidth = 0;
	float fMaxWidth = 0;
	float fMinHeight = 0;
	float fMaxHeight = 0;
};


// #pragma mark - ShareSheet and ImagePicker (version 5)

// The activities a ShareSheet can offer of its own.
enum ShareActivity {
	B_SHARE_COPY			= 0x01,	// the text, link or files to the clipboard
	B_SHARE_MAIL			= 0x02,	// a new message in the mail program
	B_SHARE_OPEN_IN			= 0x04,	// "Open in" each program for the files
	B_SHARE_SHOW_IN_FILES	= 0x08,	// the files in a Tracker window
	B_SHARE_ALL				= 0x0f
};

// What a ShareSheet tells its target after an activity: "activity" (int32
// ShareActivity, or -1 for one of the application's) and "label".
const uint32 B_MOBILE_SHARED = 'mVsd';


// The share sheet of a phone (UIActivityViewController): what to share
// (text, a link, files) and a sheet of activities for it: Copy, Mail, Open
// in each program that can open the files, Show in Files, then the
// application's own (Print, Add to Album...). Opens from a button: a panel
// beside it on a tablet, from the bottom on a phone. It quits after a
// choice; the target gets B_MOBILE_SHARED.
class ShareSheet : public ActionSheet {
public:
	ShareSheet(BWindow* owner, const char* title = NULL)
		:
		ActionSheet(owner, title != NULL ? title : ""),
		fOwnerMessenger(owner)
	{
	}

	void SetText(const char* text) { fText = text; }
	void SetURL(const char* url) { fURL = url; }
	void AddFile(const entry_ref& ref) { fRefs.push_back(ref); }

	// Which of the sheet's own activities to offer; all by default.
	void SetActivities(uint32 activities) { fActivities = activities; }

	// One of the application's own: a tap sends the message to the owner.
	void AddActivity(const char* label, Glyph glyph, const BMessage& message)
	{
		ActionSheet::AddActivity(label, glyph, message);
	}

	void SetResultTarget(const BMessenger& target) { fResultTarget = target; }

	void OpenFrom(BView* anchor)
	{
		_AddOwnActivities();
		ActionSheet::OpenFrom(anchor);
	}

	void OpenFrom(BRect anchor)
	{
		_AddOwnActivities();
		ActionSheet::OpenFrom(anchor);
	}

	void Open()
	{
		_AddOwnActivities();
		ActionSheet::Open();
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what != kShare) {
			ActionSheet::MessageReceived(message);
			return;
		}
		int32 activity = message->GetInt32("activity", 0);
		switch (activity) {
			case B_SHARE_COPY:
				_Copy();
				break;
			case B_SHARE_MAIL:
				_Mail();
				break;
			case B_SHARE_OPEN_IN:
			{
				const char* signature = message->GetString("signature", NULL);
				if (signature != NULL) {
					BMessage refs(B_REFS_RECEIVED);
					for (size_t i = 0; i < fRefs.size(); i++)
						refs.AddRef("refs", &fRefs[i]);
					be_roster->Launch(signature, &refs);
				}
				break;
			}
			case B_SHARE_SHOW_IN_FILES:
				_ShowInFiles();
				break;
		}
		BMessage shared(B_MOBILE_SHARED);
		shared.AddInt32("activity", activity);
		shared.AddString("label", message->GetString("label", ""));
		BMessenger target = fResultTarget.IsValid() ? fResultTarget
			: fOwnerMessenger;
		target.SendMessage(&shared);
	}

private:
	enum { kShare = 'mVsa' };

	void _AddOwnActivities()
	{
		if (fAdded)
			return;
		fAdded = true;
		SetTarget(BMessenger(this));
		// the application's activities stay where they were added, ours
		// come first in the row
		if ((fActivities & B_SHARE_COPY) != 0)
			_Add(KitString("Copy"), B_GLYPH_PAGES, B_SHARE_COPY);
		if ((fActivities & B_SHARE_MAIL) != 0)
			_Add(KitString("Mail"), B_GLYPH_MAIL, B_SHARE_MAIL);
		if ((fActivities & B_SHARE_OPEN_IN) != 0 && !fRefs.empty())
			_AddOpenIn();
		if ((fActivities & B_SHARE_SHOW_IN_FILES) != 0 && !fRefs.empty())
			_Add(KitString("Show in Files"), B_GLYPH_FOLDER,
				B_SHARE_SHOW_IN_FILES);
	}

	static const char* KitString(const char* text)
	{
		return Detail::KitString(text);
	}

	void _Add(const char* label, Glyph glyph, int32 activity,
		const char* signature = NULL)
	{
		BMessage message(kShare);
		message.AddInt32("activity", activity);
		message.AddString("label", label);
		if (signature != NULL)
			message.AddString("signature", signature);
		ActionSheet::AddActivity(label, glyph, message);
	}

	// Up to four programs that open the first file's type.
	void _AddOpenIn()
	{
		BNode node(&fRefs[0]);
		BNodeInfo info(&node);
		char type[B_MIME_TYPE_LENGTH];
		if (info.InitCheck() != B_OK || info.GetType(type) != B_OK)
			return;
		BMimeType mime(type);
		BMessage apps;
		if (mime.GetSupportingApps(&apps) != B_OK)
			return;
		app_info self;
		be_app->GetAppInfo(&self);
		const char* signature;
		int32 added = 0;
		for (int32 i = 0; added < 4
				&& apps.FindString("applications", i, &signature) == B_OK;
				i++) {
			if (strcasecmp(signature, self.signature) == 0)
				continue;
			entry_ref app;
			if (be_roster->FindApp(signature, &app) != B_OK)
				continue;
			BString label;
			label.SetToFormat(KitString("Open in %s"), app.name);
			_Add(label.String(), B_GLYPH_ACTION, B_SHARE_OPEN_IN, signature);
			added++;
		}
	}

	BString _Plain() const
	{
		BString text(fText);
		if (!fURL.IsEmpty()) {
			if (!text.IsEmpty())
				text << "\n";
			text << fURL;
		}
		for (size_t i = 0; i < fRefs.size(); i++) {
			BPath path(&fRefs[i]);
			if (!text.IsEmpty())
				text << "\n";
			text << path.Path();
		}
		return text;
	}

	void _Copy()
	{
		if (!be_clipboard->Lock())
			return;
		be_clipboard->Clear();
		BMessage* data = be_clipboard->Data();
		BString text = _Plain();
		data->AddData("text/plain", B_MIME_TYPE, text.String(),
			text.Length());
		for (size_t i = 0; i < fRefs.size(); i++)
			data->AddRef("refs", &fRefs[i]);
		be_clipboard->Commit();
		be_clipboard->Unlock();
	}

	void _Mail()
	{
		// mailto: with the text as the body; files as paths in it
		BString url("mailto:?body=");
		BString body = _Plain();
		for (int32 i = 0; i < body.Length(); i++) {
			unsigned char c = body[i];
			if (isalnum(c) || strchr("-_.~", c) != NULL)
				url << (char)c;
			else {
				char escaped[4];
				snprintf(escaped, sizeof(escaped), "%%%02X", c);
				url << escaped;
			}
		}
		char* argv[] = { (char*)url.String(), NULL };
		be_roster->Launch("application/x-vnd.Be.URL.mailto", 1, argv);
	}

	void _ShowInFiles()
	{
		BEntry entry(&fRefs[0]);
		BEntry parent;
		entry_ref folder;
		if (entry.GetParent(&parent) != B_OK || parent.GetRef(&folder) != B_OK)
			return;
		BMessage open(B_REFS_RECEIVED);
		open.AddRef("refs", &folder);
		BMessenger tracker("application/x-vnd.Be-TRAK");
		tracker.SendMessage(&open);
	}

	BMessenger fOwnerMessenger;
	BMessenger fResultTarget;
	BString fText;
	BString fURL;
	std::vector<entry_ref> fRefs;
	uint32 fActivities = B_SHARE_ALL;
	bool fAdded = false;
};


namespace Detail {

// Pictures and the folders they are in.
class ImageRefFilter : public BRefFilter {
public:
	virtual bool Filter(const entry_ref* ref, BNode* node,
		struct stat_beos* stat, const char* mimeType)
	{
		if (node->IsDirectory())
			return true;
		if (mimeType != NULL && strncmp(mimeType, "image/", 6) == 0)
			return true;
		// a link: what it points at
		BEntry entry(ref, true);
		if (entry.IsDirectory())
			return true;
		BNode target(&entry);
		BNodeInfo info(&target);
		char type[B_MIME_TYPE_LENGTH];
		return info.InitCheck() == B_OK && info.GetType(type) == B_OK
			&& strncmp(type, "image/", 6) == 0;
	}
};

} // namespace Detail


// Picks pictures (UIImagePickerController): the system's file panel, which
// has its own touch layout under the shell, showing only pictures and
// starting in the Pictures folder. The message goes to the target with
// "refs" when pictures are chosen. Uses BFilePanel: link libtracker.
class ImagePicker {
public:
	ImagePicker(BMessenger target, BMessage* message = NULL,
		bool multiple = false)
		:
		fTarget(target),
		fResult(message != NULL ? *message : BMessage(B_REFS_RECEIVED)),
		fPanel(NULL),
		fFilter(new Detail::ImageRefFilter)
	{
		BPath pictures;
		entry_ref start;
		bool hasStart = false;
		if (find_directory(B_USER_DIRECTORY, &pictures) == B_OK) {
			pictures.Append("Pictures");
			BEntry entry(pictures.Path());
			if (!entry.Exists())
				find_directory(B_USER_DIRECTORY, &pictures);
			hasStart = get_ref_for_path(pictures.Path(), &start) == B_OK;
		}
		fPanel = new BFilePanel(B_OPEN_PANEL, &target,
			hasStart ? &start : NULL, B_FILE_NODE, multiple, message,
			fFilter, true, true);
		fPanel->Window()->SetTitle(Detail::KitString("Choose a picture"));
	}

	~ImagePicker()
	{
		delete fPanel;
		delete fFilter;
	}

	// Opens a live camera preview. On capture the target gets the same
	// result message as a file selection, with a PNG in Pictures.
	status_t ShowCamera()
	{
		BMessage request('mCam');
		request.AddMessenger("target", fTarget);
		request.AddMessage("result", &fResult);
		return be_roster->Launch("application/x-vnd.airOS-CameraPicker", &request);
	}

	void Show() { fPanel->Show(); }
	void Hide() { fPanel->Hide(); }
	BFilePanel* Panel() const { return fPanel; }

private:
	BMessenger fTarget;
	BMessage fResult;
	BFilePanel* fPanel;
	Detail::ImageRefFilter* fFilter;
};


// #pragma mark - Settings pages and window presentation

namespace Settings {

using namespace BMobileKit;

class WindowPresentation {
public:
	WindowPresentation()
		:
		fWindow(NULL),
		fMobileView(NULL),
		fMobile(false)
	{
	}

	bool IsMobile() const { return fMobile; }

	//! The window's frame on the desktop, for the panel's settings.
	BRect DesktopFrame(const BWindow* window) const
	{
		return fMobile ? fDesktopFrame : window->Frame();
	}

	BView* Root() const { return fMobileView; }
	SplitView* TabletSplit() const { return dynamic_cast<SplitView*>(Root()); }
	bool IsPhoneLayout() const { return fPhone; }
	bool NeedsRebuild(BWindow* window) const
		{ return fMobile && fPhone != IsCompactWidth(window->Bounds().Width() + 1); }

	bool Set(BWindow* window, BView* touch, bool mobile)
	{
		if (fMobile == mobile)
			return false;
		if (mobile)
			Enter(window, touch);
		else
			Leave();
		return true;
	}

	// The window owns a persistent root. EnterOwned transfers a generated
	// root to the presentation and releases it on replacement or Leave.
	void EnterOwned(BWindow* window, BView* root)
	{
		if (fMobile && fOwned) {
			fMobileView->RemoveSelf();
			delete fMobileView;
			fPhone = IsCompactWidth(window->Bounds().Width() + 1);
			_Attach(window, root);
			return;
		}
		if (fMobile)
			Leave();
		fOwned = true;
		Enter(window, root);
	}

	void Enter(BWindow* window, BView* mobile)
	{
		if (fMobile)
			return;
		fPhone = IsCompactWidth(window->Bounds().Width() + 1);
		fDefault = window->DefaultButton();
		window->SetDefaultButton(NULL);
		fMobile = true;
		fWindow = window;
		fDesktopFrame = window->Frame();
		fFlags = window->Flags();
		window->GetSizeLimits(&fMinWidth, &fMaxWidth, &fMinHeight,
			&fMaxHeight);

		// hide what the desktop shows: the root layout's items (views and
		// nested layouts), or the top views of a window without a layout
		fHiddenItems.clear();
		fHiddenViews.clear();
		BLayout* layout = window->GetLayout();
		if (layout != NULL) {
			for (int32 i = 0; i < layout->CountItems(); i++) {
				BLayoutItem* item = layout->ItemAt(i);
				if (item->View() == mobile || !item->IsVisible())
					continue;
				fHiddenItems.push_back(item);
				item->SetVisible(false);
			}
		}
		{
			for (int32 i = 0; BView* child = window->ChildAt(i); i++) {
				if (child == mobile || child->IsHidden(child))
					continue;
				fHiddenViews.push_back(child);
				child->Hide();
			}
		}
		BTwoDimensionalLayout* grid
			= dynamic_cast<BTwoDimensionalLayout*>(layout);
		if (grid != NULL) {
			grid->GetInsets(&fInsets.left, &fInsets.top, &fInsets.right,
				&fInsets.bottom);
			grid->SetInsets(0, 0, 0, 0);
		}

		_Attach(window, mobile);

		window->SetFlags(fFlags & ~(B_NOT_RESIZABLE | B_NOT_ZOOMABLE
			| B_NOT_H_RESIZABLE | B_NOT_V_RESIZABLE
			| B_AUTO_UPDATE_SIZE_LIMITS));
		window->SetSizeLimits(0, 32768, 0, 32768);

		// a hidden desktop text field would keep the shell keyboard up
		BView* focus = window->CurrentFocus();
		BView* parent = focus;
		while (parent != NULL && parent != mobile)
			parent = parent->Parent();
		if (focus != NULL && parent == NULL)
			focus->MakeFocus(false);
	}

	void Leave()
	{
		if (!fMobile)
			return;
		fMobile = false;
		if (fOwned) {
			fMobileView->RemoveSelf();
			delete fMobileView;
			fMobileView = NULL;
			fOwned = false;
		} else if (fMobileView != NULL && !fMobileView->IsHidden(fMobileView))
			fMobileView->Hide();
		for (size_t i = 0; i < fHiddenItems.size(); i++)
			fHiddenItems[i]->SetVisible(true);
		for (size_t i = 0; i < fHiddenViews.size(); i++)
			fHiddenViews[i]->Show();
		fHiddenItems.clear();
		fHiddenViews.clear();
		BTwoDimensionalLayout* grid
			= dynamic_cast<BTwoDimensionalLayout*>(fWindow->GetLayout());
		if (grid != NULL) {
			grid->SetInsets(fInsets.left, fInsets.top, fInsets.right,
				fInsets.bottom);
		}
		fWindow->SetSizeLimits(fMinWidth, fMaxWidth, fMinHeight, fMaxHeight);
		fWindow->SetFlags(fFlags);
		if (fDefault != NULL)
			fWindow->SetDefaultButton(fDefault);
		if (fDesktopFrame.IsValid()) {
			fWindow->MoveTo(fDesktopFrame.LeftTop());
			fWindow->ResizeTo(fDesktopFrame.Width(), fDesktopFrame.Height());
		}
		if (fWindow->GetLayout() != NULL)
			fWindow->GetLayout()->InvalidateLayout(true);
	}

private:
	void _Attach(BWindow* window, BView* mobile)
	{
		BLayout* layout = window->GetLayout();
		fMobileView = mobile;
		if (mobile->Window() == NULL) {
			if (layout != NULL) {
				BGridLayout* gridLayout = dynamic_cast<BGridLayout*>(layout);
				if (gridLayout != NULL) {
					gridLayout->AddView(mobile, 0, gridLayout->CountRows(),
						std::max((int32)1, gridLayout->CountColumns()), 1);
				} else
					layout->AddView(mobile);
			} else {
				mobile->SetResizingMode(B_FOLLOW_ALL);
				mobile->MoveTo(0, 0);
				mobile->ResizeTo(window->Bounds().Width(),
					window->Bounds().Height());
				window->AddChild(mobile);
			}
		}
		if (fMobileView->IsHidden(fMobileView))
			fMobileView->Show();

	}

	bool fOwned = false;
	bool fPhone = false;
	BButton* fDefault = NULL;
	BWindow* fWindow;
	BView* fMobileView;
	bool fMobile;
	BRect fDesktopFrame;
	uint32 fFlags;
	float fMinWidth, fMaxWidth, fMinHeight, fMaxHeight;
	BRect fInsets;
	std::vector<BLayoutItem*> fHiddenItems;
	std::vector<BView*> fHiddenViews;
};

inline BString
RowTitle(const char* label)
{
	BString text(label);
	text.RemoveAll(B_UTF8_ELLIPSIS);
	text.RemoveAll("...");
	text.Trim();
	while (text.EndsWith(":"))
		text.Truncate(text.Length() - 1);
	return text;
}


inline bool
IsPhone(BWindow* window)
{
	return IsCompactWidth(window->Bounds().Width() + 1);
}

class ScrollPane : public BView {
public:
	ScrollPane(const char* name, BView* content)
		:
		BView(name, B_FRAME_EVENTS),
		fContent(content),
		fFixed(content->GetLayout() == NULL
			? content->Frame().Size() : BSize(0, 0))
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		AddChild(content);
	}

	BView* Content() const { return fContent; }

	virtual BSize MinSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(TargetSize() * 2, TargetSize() * 2));
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
	}

	virtual BSize PreferredSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitPreferredSize(),
			_ContentSize());
	}

	virtual void FrameResized(float width, float height)
	{
		BView::FrameResized(width, height);
		_Arrange();
	}

	virtual void AllAttached()
	{
		BView::AllAttached();
		_Arrange();
	}

	virtual void LayoutChanged()
	{
		BView::LayoutChanged();
		_Arrange();
	}

private:
	BSize _ContentSize()
	{
		if (fContent->GetLayout() == NULL)
			return fFixed;
		BSize minimum = fContent->MinSize();
		BSize preferred = fContent->PreferredSize();
		return BSize(minimum.width, fmaxf(minimum.height, preferred.height));
	}

	void _Arrange()
	{
		BRect bounds = Bounds();
		BSize size = _ContentSize();
		float width = fmaxf(bounds.Width(), size.width);
		float height = fmaxf(bounds.Height(), size.height);
		fContent->MoveTo(0, 0);
		fContent->ResizeTo(width, height);
		if (BScrollBar* bar = ScrollBar(B_VERTICAL)) {
			float range = fmaxf(0, height - bounds.Height());
			bar->SetRange(0, range);
			bar->SetProportion(range > 0 ? bounds.Height() / height : 1);
			bar->SetSteps(be_plain_font->Size() * 2, bounds.Height() * 0.9f);
		}
		if (BScrollBar* bar = ScrollBar(B_HORIZONTAL)) {
			float range = fmaxf(0, width - bounds.Width());
			bar->SetRange(0, range);
			bar->SetProportion(range > 0 ? bounds.Width() / width : 1);
			bar->SetSteps(be_plain_font->Size() * 2, bounds.Width() * 0.9f);
		}
	}

	BView* fContent;
	BSize fFixed;
};


// A ScrollPane for `content` in a scroll view with a vertical scroll bar
// (and a horizontal one where the content can be wider than a phone).
inline BScrollView*
Scrolled(const char* name, BView* content, bool horizontal = true)
{
	return new BMobileKit::Detail::AdaptiveScroll(name, new ScrollPane("pane", content),
		horizontal);
}


// #pragma mark - Pages and tables


// A page: a toolbar with an optional Back button and buttons on the right,
// the page's title in the middle, and its content below.

class SettingsPage : public BGroupView {
public:
	SettingsPage(const char* name, const char* title,
		const char* backLabel = NULL, BMessage* back = NULL)
		:
		BGroupView(name, B_VERTICAL, 0),
		fBack(NULL),
		fContent(NULL)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		fBar = new MetalBar("bar", B_MOBILE_TOP_BAR);
		fBar->SetExplicitMinSize(BSize(0, B_SIZE_UNSET));
		fLeading = new BGroupView(B_HORIZONTAL, 0);
		fLeading->SetViewColor(B_TRANSPARENT_COLOR);
		fTrailing = new BGroupView(B_HORIZONTAL, 0);
		fTrailing->SetViewColor(B_TRANSPARENT_COLOR);
		if (back != NULL) {
			fBack = new MetalButton("back", backLabel, back, B_BACK_BUTTON);
			fLeading->GroupLayout()->AddView(fBack);
		}
		fTitle = new TitleView("title", title);
		fTitle->SetExplicitMinSize(BSize(0, TargetSize()));
		fBar->GroupLayout()->AddView(fLeading, 0);
		fBar->GroupLayout()->AddView(fTitle, 1);
		fBar->GroupLayout()->AddView(fTrailing, 0);
		GroupLayout()->AddView(fBar, 0);
	}

	MetalBar* Bar() const { return fBar; }
	TitleView* TitleControl() const { return fTitle; }
	const char* Title() const { return fTitle->Title(); }
	void SetTitle(const char* title) { fTitle->SetTitle(title); }

	void SetBack(const char* label, BMessage* message, BHandler* target)
	{
		fBackTarget = target;
		if (fBack != NULL) {
			fBack->RemoveSelf();
			delete fBack;
			fBack = NULL;
		}
		if (label == NULL) {
			delete message;
			return;
		}
		fBack = new MetalButton("back", label, message, B_BACK_BUTTON);
		fLeading->GroupLayout()->AddView(0, fBack);
		if (target != NULL && Window() != NULL)
			fBack->SetTarget(target);
	}

	BView* Content() const { return fContent; }

	// A button (MetalButton) at the right end of the bar.
	void AddTrailing(BView* view)
	{
		fTrailing->GroupLayout()->AddView(view);
	}

	// A button at the left end of the bar, after Back.
	void AddLeading(BView* view)
	{
		fLeading->GroupLayout()->AddView(view);
	}

	void SetContent(BView* content)
	{
		if (fContent != NULL) {
			fContent->RemoveSelf();
			delete fContent;
		}
		fContent = content;
		if (content != NULL) {
			// the page fills its column, whatever the content's own limits
			content->SetExplicitMaxSize(
				BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
			GroupLayout()->AddView(content, 1);
		}
	}

	// Makes a TableView in a touch scroll view the page's content.
	TableView* SetTable(const char* name = "table")
	{
		TableView* table = new TableView(name);
		SetContent(Scroll("scroll", table));
		return table;
	}

	virtual void AttachedToWindow()
	{
		BGroupView::AttachedToWindow();
		if (fBack != NULL && fBackTarget != NULL)
			fBack->SetTarget(fBackTarget);
		_BalanceTitle();
	}

	virtual BSize MinSize()
	{
		BSize size = BGroupView::MinSize();
		size.width = fminf(size.width, TargetSize() * 4);
		return size;
	}

protected:
	// Recompute both ends independently so a lone action leaves the
	// full remaining width for the leading title.
	void _BalanceTitle()
	{
		fBar->InvalidateLayout(true);
	}

	MetalBar* fBar;
	BGroupView* fLeading;
	BGroupView* fTrailing;
	MetalButton* fBack;
	BHandler* fBackTarget = NULL;
	TitleView* fTitle;
	BView* fContent;
};

inline TableRow*
AddHeader(TableView* table, const char* title)
{
	TableRow* row = new TableRow(title);
	row->SetHeader(true);
	table->AddItem(row);
	return row;
}


inline TableRow*
AddRow(TableView* table, const char* title, const char* detail,
	BMessage* message, RowAccessory accessory = B_ROW_NO_ACCESSORY)
{
	TableRow* row = new TableRow(title, detail, message);
	row->SetAccessory(accessory);
	table->AddItem(row);
	return row;
}


inline TableRow*
AddSwitch(TableView* table, const char* title, bool on, BMessage* message,
	const char* detail = NULL)
{
	TableRow* row = new TableRow(title, detail, message);
	row->SetAccessory(B_ROW_SWITCH);
	row->SetSwitch(on);
	table->AddItem(row);
	return row;
}


// Lights a row as the one on show (the tablet's master list) without sending
// its message: TableView::Select() would send it, as a tap does.
inline void
HighlightRow(TableView* table, int32 index)
{
	BListItem* item = table->ItemAt(index);
	if (item == NULL || item->IsSelected())
		return;
	item->Select();
	table->InvalidateItem(index);
}


// Empties a table before it is filled again, keeping its scroll position.
inline TableRow*
AddChoice(TableView* table, const char* title, bool chosen, BMessage* message,
	const char* detail = NULL)
{
	TableRow* row = new TableRow(title, detail, message);
	row->SetAccessory(chosen ? B_ROW_CHECK : B_ROW_NO_ACCESSORY);
	table->AddItem(row);
	return row;
}


// The items of a desktop pop-up menu as choices (not the disabled ones,
// nor those that send `skip`, such as an item that opens a dialog). A tap
// sends `what` with "menu" and "item"; hand that to InvokeMenuChoice(),
// which marks the item and invokes it, as choosing it from the menu does.
inline void
AddMenuChoices(TableView* table, BMenu* menu, uint32 what, uint32 skip = 0)
{
	for (int32 i = 0; i < menu->CountItems(); i++) {
		BMenuItem* item = menu->ItemAt(i);
		if (item->Label() == NULL || item->Label()[0] == '\0'
			|| !item->IsEnabled()
			|| (skip != 0 && item->Message() != NULL
				&& item->Message()->what == skip)) {
			continue;
		}
		BMessage* message = new BMessage(what);
		message->AddPointer("menu", menu);
		message->AddInt32("item", i);
		AddChoice(table, item->Label(), item->IsMarked(), message);
	}
}


inline bool
InvokeMenuChoice(const BMessage* message)
{
	BMenu* menu = NULL;
	if (message->FindPointer("menu", (void**)&menu) != B_OK || menu == NULL)
		return false;
	BMenuItem* item = menu->ItemAt(message->GetInt32("item", -1));
	if (item == NULL)
		return false;
	item->SetMarked(true);
	// (BMenuItem::Invoke() is protected; it is BInvoker's, virtual)
	static_cast<BInvoker*>(item)->Invoke();
	return true;
}


// The pages of a panel: one stack on a phone; on a tablet (when the panel
// asks for it) the first page as a column on the left and a second stack
// for the section on show on the right. The layout follows the width of
// the view, not the screen's: two columns from 18 touch targets on.
inline TableRow*
AddLinkRow(TableView* table, const char* title, const char* detail, BMessage* message,
	RowAccessory accessory = B_ROW_CHEVRON)
{
	return AddRow(table, title, detail, message, message != NULL ? accessory : B_ROW_NO_ACCESSORY);
}


inline TableRow*
AddSwitch(TableView* table, const char* title, const char* detail, bool on, BMessage* message)
{
	return AddSwitch(table, title, on, message, detail);
}

inline void
InvokeMenuItem(BMenuItem* item, BWindow* window)
{
	if (item->Message() == NULL)
		return;
	BMessage message(*item->Message());
	message.AddInt64("when", system_time());
	message.AddPointer("source", item);
	if (item->Menu() != NULL)
		message.AddInt32("index", item->Menu()->IndexOf(item));
	BMessenger target = item->Messenger();
	if (!target.IsValid() && window != NULL)
		target = BMessenger(window);
	target.SendMessage(&message);
}


// #pragma mark - ControlMirror


// Mirrors the native controls of a desktop view as table rows. Tapping a
// row works the desktop control (value + Invoke), so the panel's own message
// handling applies the change; refill the table afterwards to show it.
class ControlMirror {
public:
	enum {
		kSelectItem = -1
	};

	ControlMirror() : fWhat(0), fOwner(NULL) {}

	void Clear() { fEntries.clear(); }

	// Adds rows for the visible, enabled controls below `root`. Row taps
	// send `what` with "mirror" (the entry) to the table's target.
	void Fill(TableView* table, BView* root, uint32 what, BWindow* owner)
	{
		fWhat = what;
		fOwner = owner;
		fEntries.clear();
		fPendingHeader = NULL;
		_Walk(table, root, root);
		if (fPendingHeader != NULL) {
			table->RemoveItem(fPendingHeader);
			delete fPendingHeader;
			fPendingHeader = NULL;
		}
	}

	// Handles a row tap (or an ActionSheet choice). Returns false if the
	// message was not one of this mirror's.
	bool Activate(BMessage* message)
	{
		int32 index;
		if (message->what != fWhat
			|| message->FindInt32("mirror", &index) != B_OK
			|| index < 0 || index >= (int32)fEntries.size())
			return false;
		Entry& entry = fEntries[index];
		if (BMenuField* field = dynamic_cast<BMenuField*>(entry.view)) {
			BMenu* menu = field->Menu();
			int32 item;
			if (message->FindInt32("item", &item) == B_OK) {
				BMenuItem* menuItem = menu != NULL ? menu->ItemAt(item) : NULL;
				if (menuItem != NULL && menuItem->IsEnabled()) {
					if (menu->IsRadioMode())
						menuItem->SetMarked(true);
					InvokeMenuItem(menuItem, field->Window());
				}
				return true;
			}
			if (menu == NULL || fOwner == NULL)
				return true;
			ActionSheet* sheet = new ActionSheet(fOwner,
				RowTitle(field->Label()));
			for (int32 i = 0; BMenuItem* menuItem = menu->ItemAt(i); i++) {
				if (menuItem->Label() == NULL || menuItem->Label()[0] == '\0'
					|| !menuItem->IsEnabled() || menuItem->Submenu() != NULL)
					continue;
				BMessage choice(fWhat);
				choice.AddInt32("mirror", index);
				choice.AddInt32("item", i);
				sheet->AddAction(menuItem->Label(), choice);
			}
			sheet->Open();
			return true;
		}
		if (BListView* list = dynamic_cast<BListView*>(entry.view)) {
			list->Select(entry.item);
			list->ScrollToSelection();
			return true;
		}
		if (BRadioButton* radio = dynamic_cast<BRadioButton*>(entry.view)) {
			if (radio->Value() == B_CONTROL_ON)
				return true;
			radio->SetValue(B_CONTROL_ON);
			radio->Invoke();
			return true;
		}
		if (BCheckBox* box = dynamic_cast<BCheckBox*>(entry.view)) {
			box->SetValue(box->Value() == B_CONTROL_ON
				? B_CONTROL_OFF : B_CONTROL_ON);
			box->Invoke();
			return true;
		}
		if (BButton* button = dynamic_cast<BButton*>(entry.view)) {
			button->Invoke();
			return true;
		}
		return true;
	}

private:
	struct Entry {
		BView* view;
		int32 item;
	};

	BMessage* _Message(int32 entry)
	{
		BMessage* message = new BMessage(fWhat);
		message->AddInt32("mirror", entry);
		return message;
	}

	int32 _Add(BView* view, int32 item = kSelectItem)
	{
		Entry entry = { view, item };
		fEntries.push_back(entry);
		fPendingHeader = NULL;
		return (int32)fEntries.size() - 1;
	}

	void _Header(TableView* table, const char* title)
	{
		if (title == NULL || title[0] == '\0')
			return;
		if (fPendingHeader != NULL) {
			fPendingHeader->SetTitle(title);
			return;
		}
		fPendingHeader = AddHeader(table, title);
	}

	static const char* _Label(const char* label, BView* view)
	{
		if (label != NULL && label[0] != '\0')
			return label;
		return view->Name() != NULL ? view->Name() : "";
	}

	static BString _Strip(const char* label)
	{
		return RowTitle(label);
	}

	void _Walk(TableView* table, BView* root, BView* view)
	{
		for (int32 i = 0; BView* child = view->ChildAt(i); i++) {
			if (child->IsHidden(root))
				continue;
			if (BMenuField* field = dynamic_cast<BMenuField*>(child)) {
				if (!field->IsEnabled() || field->Menu() == NULL)
					continue;
				BMenuItem* marked = field->Menu()->FindMarked();
				const char* value = marked != NULL ? marked->Label()
					: field->MenuItem() != NULL ? field->MenuItem()->Label()
					: NULL;
				BString title = _Strip(field->Label());
				if (title.IsEmpty() && value != NULL) {
					title = value;
					value = NULL;
				}
				AddRow(table, title, value, _Message(_Add(field)),
					B_ROW_CHEVRON);
				continue;
			}
			if (BListView* list = dynamic_cast<BListView*>(child)) {
				bool any = false;
				for (int32 j = 0; j < list->CountItems(); j++) {
					BStringItem* item
						= dynamic_cast<BStringItem*>(list->ItemAt(j));
					if (item == NULL)
						continue;
					AddRow(table, item->Text(), NULL,
						_Message(_Add(list, j)), list->IsItemSelected(j)
							? B_ROW_CHECK : B_ROW_NO_ACCESSORY);
					any = true;
				}
				(void)any;
				continue;
			}
			if (BControl* control = dynamic_cast<BControl*>(child)) {
				if (!control->IsEnabled())
					continue;
				if (dynamic_cast<BRadioButton*>(control) != NULL) {
					AddRow(table, _Label(control->Label(), control), NULL,
						_Message(_Add(control)),
						control->Value() == B_CONTROL_ON
							? B_ROW_CHECK : B_ROW_NO_ACCESSORY);
				} else if (dynamic_cast<BCheckBox*>(control) != NULL) {
					AddSwitch(table, _Label(control->Label(), control),
						control->Value() == B_CONTROL_ON,
						_Message(_Add(control)));
				} else if (dynamic_cast<BButton*>(control) != NULL) {
					AddRow(table, _Strip(control->Label()), NULL,
						_Message(_Add(control)));
				}
				continue;
			}
			if (BBox* box = dynamic_cast<BBox*>(child)) {
				if (box->Label() != NULL)
					_Header(table, _Strip(box->Label()));
			} else if (BStringView* text = dynamic_cast<BStringView*>(child)) {
				_Header(table, _Strip(text->Text()));
				continue;
			}
			_Walk(table, root, child);
		}
	}

	std::vector<Entry> fEntries;
	uint32 fWhat;
	BWindow* fOwner;
	TableRow* fPendingHeader;
};

enum {
	B_MOBILE_PAGE_BACK = 'mpBk'		// "page": pointer to the page
};


// A square of `color` with a thin edge, for the icon of a colour row.
inline BBitmap*
SwatchBitmap(rgb_color color)
{
	int32 size = (int32)ceilf(be_plain_font->Size() * 2.2f);
	BBitmap* bitmap = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
	uint8* bits = (uint8*)bitmap->Bits();
	int32 stride = bitmap->BytesPerRow();
	rgb_color edge = tint_color(color, color.IsDark() ? 0.6f : 1.4f);
	for (int32 y = 0; y < size; y++) {
		uint8* pixel = bits + y * stride;
		for (int32 x = 0; x < size; x++, pixel += 4) {
			bool border = x == 0 || y == 0 || x == size - 1 || y == size - 1;
			rgb_color c = border ? edge : color;
			pixel[0] = c.blue;
			pixel[1] = c.green;
			pixel[2] = c.red;
			pixel[3] = 255;
		}
	}
	return bitmap;
}


// A palette of colours as large squares to tap: a row of greys, then the
// hues in four shades each. A tap posts `message` to the window with
// "color" (B_RGB_COLOR_TYPE).
class ColorPalette : public BView {
public:
	ColorPalette(BMessage* message)
		:
		BView("palette", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE
			| B_FRAME_EVENTS),
		fMessage(message),
		fPressed(-1)
	{
		SetViewUIColor(B_LIST_BACKGROUND_COLOR);
		static const float kGreys[] = {
			1.0f, 0.95f, 0.9f, 0.82f, 0.72f, 0.6f, 0.5f, 0.4f, 0.3f, 0.2f,
			0.1f, 0.0f
		};
		for (float grey : kGreys) {
			uint8 value = (uint8)(grey * 255);
			fColors.push_back(make_color(value, value, value));
		}
		static const float kHues[] = {
			0, 25, 45, 60, 100, 145, 175, 200, 220, 250, 280, 320
		};
		static const float kShades[][2] = {
			{ 0.85f, 0.75f }, { 0.65f, 0.6f }, { 0.5f, 0.45f },
			{ 0.35f, 0.3f }
		};
		for (const float* shade : kShades) {
			for (float hue : kHues)
				fColors.push_back(_FromHSL(hue, shade[1], shade[0]));
		}
	}

	virtual ~ColorPalette()
	{
		delete fMessage;
	}

	virtual bool HasHeightForWidth() { return true; }

	virtual void GetHeightForWidth(float width, float* min, float* max,
		float* preferred)
	{
		float height = _Rows(width) * _Cell(width) + _Inset() * 2;
		if (min != NULL)
			*min = height;
		if (max != NULL)
			*max = height;
		if (preferred != NULL)
			*preferred = height;
	}

	virtual BSize MinSize()
	{
		return BSize(TargetSize() * 4, TargetSize() * 2);
	}

	virtual void Draw(BRect update)
	{
		float cell = _Cell(Bounds().Width());
		for (size_t i = 0; i < fColors.size(); i++) {
			BRect frame = _Frame(i, cell).InsetByCopy(3, 3);
			if (!frame.Intersects(update))
				continue;
			rgb_color color = fColors[i];
			SetHighColor(color);
			FillRoundRect(frame, 5, 5);
			SetHighColor(tint_color(color, color.IsDark() ? 0.6f : 1.25f));
			StrokeRoundRect(frame, 5, 5);
			if ((int32)i == fPressed) {
				SetHighUIColor(B_CONTROL_HIGHLIGHT_COLOR);
				SetPenSize(3);
				StrokeRoundRect(frame.InsetByCopy(-2, -2), 6, 6);
				SetPenSize(1);
			}
		}
	}

	virtual void MouseDown(BPoint where)
	{
		fPressed = _IndexAt(where);
		Invalidate();
		SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
	}

	virtual void MouseUp(BPoint where)
	{
		int32 index = _IndexAt(where);
		int32 pressed = fPressed;
		fPressed = -1;
		Invalidate();
		if (index < 0 || index != pressed)
			return;
		BMessage message(*fMessage);
		message.AddData("color", B_RGB_COLOR_TYPE, &fColors[index],
			sizeof(rgb_color));
		Window()->PostMessage(&message);
	}

private:
	float _Inset() const { return be_plain_font->Size(); }

	// a row for each shade where there is the room, else half a row
	int32 _Columns(float width) const
	{
		int32 columns = (int32)((width - 2 * _Inset()) / (TargetSize() * 1.2f));
		return columns >= 12 ? 12 : columns >= 6 ? 6 : 4;
	}

	int32 _Rows(float width) const
	{
		int32 columns = _Columns(width);
		return (fColors.size() + columns - 1) / columns;
	}

	float _Cell(float width) const
	{
		return floorf((width - 2 * _Inset()) / _Columns(width));
	}

	BRect _Frame(int32 index, float cell) const
	{
		int32 columns = _Columns(Bounds().Width());
		BRect frame(0, 0, cell - 1, cell - 1);
		frame.OffsetTo(_Inset() + (index % columns) * cell,
			_Inset() + (index / columns) * cell);
		return frame;
	}

	int32 _IndexAt(BPoint where) const
	{
		float cell = _Cell(Bounds().Width());
		for (size_t i = 0; i < fColors.size(); i++) {
			if (_Frame(i, cell).Contains(where))
				return i;
		}
		return -1;
	}

	static rgb_color _FromHSL(float hue, float saturation, float lightness)
	{
		float c = (1 - fabsf(2 * lightness - 1)) * saturation;
		float h = hue / 60;
		float x = c * (1 - fabsf(fmodf(h, 2) - 1));
		float r = 0, g = 0, b = 0;
		if (h < 1) { r = c; g = x; }
		else if (h < 2) { r = x; g = c; }
		else if (h < 3) { g = c; b = x; }
		else if (h < 4) { g = x; b = c; }
		else if (h < 5) { r = x; b = c; }
		else { r = c; b = x; }
		float m = lightness - c / 2;
		return make_color((uint8)((r + m) * 255), (uint8)((g + m) * 255),
			(uint8)((b + m) * 255));
	}

	std::vector<rgb_color> fColors;
	BMessage* fMessage;
	int32 fPressed;
};


// A page: a toolbar with a Back button (named after the page it returns
// to) and the title, over a table, or over other content.

class ListPage : public SettingsPage {
public:
	ListPage(const char* id, const char* title, BView* content = NULL, TableView* table = NULL)
		: SettingsPage(id, title), fTable(table) {
		if (content != NULL)
			SetContent(content);
		else
			fTable = SetTable();
	}

	const char* Id() const { return Name(); }
	bool Is(const char* id) const { return strcmp(Name(), id) == 0; }
	TableView* Table() const { return fTable; }
	void AddBarView(BView* view) { AddTrailing(view); }

	virtual void AttachedToWindow()
	{
		SettingsPage::AttachedToWindow();
		if (fTable != NULL && fTable->Parent() != NULL)
			fTable->Parent()->SetViewUIColor(B_LIST_BACKGROUND_COLOR);
	}
private:
	TableView* fTable;
};

// The root and detail stack stay attached across width changes. A tablet can
// preview a default detail without pushing it onto the phone's navigation path.
template<class Page>
class Navigator : public BGroupView {
public:
	Navigator(const char* name, bool split = true)
		:
		BGroupView(name, B_VERTICAL, 0),
		fSplitEnabled(split)
	{
		SetFlags(Flags() | B_FRAME_EVENTS);
		fMaster = new NavigationView("root");
		fDetail = new NavigationView("pages");
		fDetail->Push(new EmptyDetailView);
		fSplit = new SplitView("settings split", fMaster, fDetail);
		fSplit->SetSplitEnabled(split);
		GroupLayout()->AddView(fSplit);
	}

	void SetSplit(bool enabled)
	{
		fSplitEnabled = enabled;
		fSplit->SetSplitEnabled(enabled);
		_UpdateMode(Bounds().Width());
	}

	bool IsCompact() const { return fCompact; }
	Page* Root() const { return fRoot; }
	size_t Depth() const { return fRoot == NULL ? 0 : fDetail->CardLayout()->CountItems(); }

	Page* PageAt(size_t index) const
	{
		if (index == 0)
			return fRoot;
		BLayoutItem* item = fDetail->CardLayout()->ItemAt(index);
		return item != NULL ? static_cast<Page*>(item->View()) : NULL;
	}

	Page* TopPage() const
	{
		return Depth() > 1 && !(fPreview && fCompact) ? PageAt(Depth() - 1) : fRoot;
	}

	void SetRoot(Page* root)
	{
		if (root == NULL || root == fRoot)
			return;
		ClearDetail();
		if (fRoot != NULL) {
			fMaster->CardLayout()->RemoveView(fRoot);
			delete fRoot;
		}
		fRoot = root;
		fMaster->Push(root);
		Present();
	}

	void SetDefaultDetail(std::function<Page*()> factory)
	{
		fDefault = factory;
		if (fPreview)
			ClearDetail();
		Present();
	}

	void Push(Page* page, Page* from = NULL)
	{
		if (page == NULL)
			return;
		if ((from == fRoot || from == NULL) && (!fCompact || fPreview))
			ClearDetail();
		fPreview = false;
		fDetail->Push(page);
		Present();
	}

	bool Back(Page* from = NULL)
	{
		if (from == fRoot || Depth() < 2 || (Depth() == 2 && !fCompact))
			return false;
		fDetail->Back();
		Present();
		return true;
	}

	void PopToRoot()
	{
		ClearDetail();
		Present();
	}

	void ForEachPage(std::function<void(Page*)> visit)
	{
		for (size_t i = 0; i < Depth(); i++)
			visit(PageAt(i));
	}

	virtual void AttachedToWindow()
	{
		BGroupView::AttachedToWindow();
		_UpdateMode(Window()->Bounds().Width());
	}

	virtual void AllAttached()
	{
		BGroupView::AllAttached();
		Present();
	}

	virtual void FrameResized(float width, float height)
	{
		BGroupView::FrameResized(width, height);
		_UpdateMode(width);
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what == B_MOBILE_PAGE_BACK)
			Back();
		else
			BGroupView::MessageReceived(message);
	}

protected:
	virtual void PageShown(Page*) {}

	void ClearDetail()
	{
		while (fDetail->Back()) {}
		fPreview = false;
	}

	void Present()
	{
		if (fRoot == NULL)
			return;
		if (!fCompact && Depth() == 1 && fDefault) {
			Page* page = fDefault();
			if (page != NULL) {
				fDetail->Push(page);
				fPreview = true;
			}
		}
		for (size_t i = 1; i < Depth(); i++) {
			Page* page = PageAt(i);
			const char* back = i > 1 || fCompact ? PageAt(i - 1)->Title() : NULL;
			page->SettingsPage::SetBack(back, new BMessage(B_MOBILE_PAGE_BACK), this);
		}
		fSplit->ShowDetail(TopPage() != fRoot);
		PageShown(TopPage());
	}

private:
	void _UpdateMode(float width)
	{
		bool compact = !fSplitEnabled || IsCompactWidth(width + 1);
		if (Window() != NULL && width > 1 && compact != fCompact) {
			fCompact = compact;
			Present();
		}
	}

	bool fSplitEnabled;
	bool fCompact = true;
	bool fPreview = false;
	Page* fRoot = NULL;
	NavigationView* fMaster;
	NavigationView* fDetail;
	SplitView* fSplit;
	std::function<Page*()> fDefault;
};

class ListNavigator : public Navigator<ListPage> {
public:
	using Navigator<ListPage>::Navigator;

	ListPage* FindPage(const char* id)
	{
		for (size_t i = 0; i < Depth(); i++) {
			if (PageAt(i)->Is(id))
				return PageAt(i);
		}
		return NULL;
	}
};

enum {
	kMsgRow				= 'mSrw',	// "action"
	kMsgSlider			= 'mSsl',	// "action", "be:value"
	kMsgText			= 'mStx',	// "action"
	kMsgSearch			= 'mSsr',
	kMsgBack			= 'mSbk',
	kMsgBarAction		= 'mSba',
	kMsgRefresh			= 'mSrf',
	kMsgLayout			= 'mSlo',
	kMsgRebuild			= 'mSrb'
};


typedef std::function<void()> Action;


//! A toolbar as tall as its controls.
inline MetalBar*
MakeBar(const char* name, BarPosition position = B_MOBILE_TOP_BAR)
{
	MetalBar* bar = new MetalBar(name, position);
	bar->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, TargetSize() + 2));
	return bar;
}


inline BString
StripLabel(const char* label)
{
	// "Mouse type:" -> "Mouse type"
	BString text(label != NULL ? label : "");
	text.Trim();
	if (text.EndsWith(":"))
		text.Truncate(text.Length() - 1);
	return text;
}


// #pragma mark - FormRow, FormTable


//! A TableRow that can be shown disabled.
class FormRow : public TableRow {
public:
	FormRow(const char* title, BMessage* message)
		:
		TableRow(title, NULL, message)
	{
	}

	virtual void DrawItem(BView* owner, BRect frame, bool complete = false)
	{
		TableRow::DrawItem(owner, frame, complete);
		if (IsEnabled() || IsHeader())
			return;
		rgb_color veil = ui_color(B_LIST_BACKGROUND_COLOR);
		veil.alpha = 150;
		owner->PushState();
		owner->SetDrawingMode(B_OP_ALPHA);
		owner->SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
		owner->SetHighColor(veil);
		owner->FillRect(frame);
		owner->PopState();
	}
};


//! A TableView as tall as its rows, for a section of a scrolling page.
class FormTable : public TableView {
public:
	FormTable()
		:
		TableView("form table")
	{
	}

	static float RowHeight(TableRow* row)
	{
		float size = be_plain_font->Size();
		if (row->IsHeader())
			return ceilf(size * 2.0f);
		if (row->Detail() == NULL || row->Detail()[0] == '\0')
			return fmaxf(TargetSize(), ceilf(size * 3.6f));
		return fmaxf(TargetSize(), ceilf(size * 4.4f));
	}

	float ContentHeight()
	{
		float height = 0;
		for (int32 i = 0; i < CountItems(); i++) {
			TableRow* row = RowAt(i);
			if (row != NULL)
				height += RowHeight(row);
		}
		return fmaxf(1, height - 1);
	}

	virtual BSize MinSize()
	{
		return BSize(TargetSize() * 3, ContentHeight());
	}

	virtual BSize MaxSize()
	{
		return BSize(B_SIZE_UNLIMITED, ContentHeight());
	}

	virtual BSize PreferredSize()
	{
		return BSize(TargetSize() * 6, ContentHeight());
	}

	//! After rows gained or lost a detail line.
	void Relayout()
	{
		BFont font;
		GetFont(&font);
		SetFont(&font);
		InvalidateLayout();
		Invalidate();
	}
};


// #pragma mark - cells


//! A cell between the rows: list colours, a separator under it.
class FormCell : public BGroupView {
public:
	FormCell(orientation direction = B_VERTICAL, bool panel = false)
		:
		BGroupView(direction, B_USE_HALF_ITEM_SPACING),
		fPanel(panel)
	{
		float inset = be_plain_font->Size();
		GroupLayout()->SetInsets(inset, inset * 0.5f, inset, inset * 0.5f);
		color_which which = panel ? B_PANEL_BACKGROUND_COLOR
			: B_LIST_BACKGROUND_COLOR;
		SetViewUIColor(which);
		SetLowUIColor(which);
		SetFlags(Flags() | B_WILL_DRAW);
	}

	virtual void Draw(BRect update)
	{
		rgb_color background = ui_color(fPanel ? B_PANEL_BACKGROUND_COLOR
			: B_LIST_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_LIST_ITEM_TEXT_COLOR);
		SetHighColor(MixColors(background, text, 0.16f));
		StrokeLine(Bounds().LeftBottom(), Bounds().RightBottom());
	}

private:
	bool fPanel;
};


//! A title and a value on one line, drawn like a table row's title.
class CellLabel : public BView {
public:
	CellLabel(const char* title)
		:
		BView("cell label", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fTitle(title)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	void SetTitle(const char* title)
	{
		if (fTitle == title)
			return;
		fTitle = title;
		Invalidate();
	}

	void SetValue(const char* value)
	{
		if (fValue == value)
			return;
		fValue = value;
		Invalidate();
	}

	virtual BSize MinSize()
	{
		return BSize(TargetSize(), _Height());
	}

	virtual BSize MaxSize()
	{
		return BSize(B_SIZE_UNLIMITED, _Height());
	}

	virtual BSize PreferredSize()
	{
		return BSize(TargetSize() * 4, _Height());
	}

	virtual void Draw(BRect update)
	{
		rgb_color background = Parent() != NULL ? Parent()->ViewColor()
			: ui_color(B_LIST_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_LIST_ITEM_TEXT_COLOR);
		if (Parent() != NULL
			&& Parent()->ViewUIColor() == B_PANEL_BACKGROUND_COLOR)
			text = ui_color(B_PANEL_TEXT_COLOR);
		SetHighColor(background);
		FillRect(update);
		BFont title(be_bold_font);
		title.SetSize(ceilf(be_plain_font->Size() * 1.15f));
		font_height height;
		title.GetHeight(&height);
		float baseline = floorf((Bounds().top + Bounds().bottom
			+ height.ascent - height.descent) / 2);
		SetDrawingMode(B_OP_ALPHA);
		BFont plain(be_plain_font);
		float valueWidth = 0;
		if (!fValue.IsEmpty()) {
			BString shown(fValue);
			plain.TruncateString(&shown, B_TRUNCATE_END, Bounds().Width() / 2);
			valueWidth = plain.StringWidth(shown.String());
			SetFont(&plain);
			SetHighColor(MixColors(background, text, 0.6f));
			DrawString(shown.String(), BPoint(Bounds().right - valueWidth,
				baseline));
		}
		BString shown(fTitle);
		title.TruncateString(&shown, B_TRUNCATE_END,
			Bounds().Width() - valueWidth - be_plain_font->Size());
		SetFont(&title);
		SetHighColor(text);
		DrawString(shown.String(), BPoint(0, baseline));
	}

private:
	float _Height() const
	{
		return ceilf(be_plain_font->Size() * 2.2f);
	}

	BString fTitle;
	BString fValue;
};


/*!	A slider for a finger: a MetalSlider that fills its cell. Values are
	mapped from the desktop control's range to the kit's 0...1000.
*/
class CellSlider : public MetalSlider {
public:
	CellSlider(BMessage* message)
		:
		MetalSlider("cell slider", message, false)
	{
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, TargetSize()));
	}
};


/*!	A paragraph under a section. Its lines are wrapped to its width; the
	height follows the line count (no height-for-width layout, which the
	scrolling page body does not do).
*/
class ParagraphView : public BView {
public:
	ParagraphView(const char* text)
		:
		BView("paragraph", B_WILL_DRAW | B_FRAME_EVENTS),
		fText(text),
		fLineCount(1)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		SetLowUIColor(B_PANEL_BACKGROUND_COLOR);
		SetHighUIColor(B_PANEL_TEXT_COLOR);
		BFont font(be_plain_font);
		font.SetSize(ceilf(be_plain_font->Size() * 0.95f));
		SetFont(&font);
	}

	virtual BSize MinSize()
	{
		return BSize(TargetSize() * 3, _Height(fLineCount));
	}

	virtual BSize MaxSize()
	{
		return BSize(B_SIZE_UNLIMITED, _Height(fLineCount));
	}

	virtual BSize PreferredSize()
	{
		return BSize(TargetSize() * 6, _Height(fLineCount));
	}

	virtual void FrameResized(float width, float height)
	{
		BView::FrameResized(width, height);
		int32 count = (int32)_Lines(width).size();
		if (count != fLineCount) {
			fLineCount = count;
			InvalidateLayout();
		}
		Invalidate();
	}

	virtual void Draw(BRect update)
	{
		font_height metrics;
		GetFontHeight(&metrics);
		float inset = be_plain_font->Size();
		float line = ceilf(metrics.ascent + metrics.descent + metrics.leading);
		float y = inset * 0.5f + ceilf(metrics.ascent);
		std::vector<BString> lines = _Lines(Bounds().Width());
		for (size_t i = 0; i < lines.size(); i++, y += line)
			DrawString(lines[i].String(), BPoint(inset, y));
	}

private:
	float _Height(int32 lines)
	{
		font_height metrics;
		GetFontHeight(&metrics);
		float line = ceilf(metrics.ascent + metrics.descent + metrics.leading);
		return ceilf(lines * line + be_plain_font->Size());
	}

	std::vector<BString> _Lines(float width)
	{
		float room = width - 2 * be_plain_font->Size();
		std::vector<BString> lines;
		BString line;
		int32 start = 0;
		while (start < fText.Length()) {
			int32 end = fText.FindFirst(' ', start);
			if (end < 0)
				end = fText.Length();
			BString word;
			fText.CopyInto(word, start, end - start);
			start = end + 1;
			BString longer(line);
			if (longer.Length() > 0)
				longer << ' ';
			longer << word;
			if (line.Length() > 0 && StringWidth(longer.String()) > room) {
				lines.push_back(line);
				line = word;
			} else
				line = longer;
		}
		if (line.Length() > 0 || lines.empty())
			lines.push_back(line);
		return lines;
	}

	BString fText;
	int32 fLineCount;
};


inline BView*
MakeParagraph(const char* text)
{
	return new ParagraphView(text);
}


// #pragma mark - FormPage


class FormNavigator;


/*!	A page of the touch layout: an optional search bar over sections that
	scroll with a finger. The page is filled by its builder function, which
	runs again on Rebuild() (when the lists it shows change, or the search
	text does). Refresh() reads all values again without rebuilding.
*/
class FormPage : public SettingsPage {
public:
	typedef std::function<void(FormPage* page)> Builder;

	FormPage(const char* title, Builder builder)
		:
		SettingsPage(title, title),
		fBuilder(builder),
		fNavigator(NULL),
		fSearch(NULL),
		fForm(new FormView("settings form")),
		fBody(fForm->Content()),
		fTable(NULL),
		fBuilt(false),
		fSelected(-1)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		fBody->GroupLayout()->SetInsets(0);
		SetContent(fForm);
	}

	virtual ~FormPage()
	{
	}


	FormNavigator* GetNavigator() const { return fNavigator; }
	void SetNavigator(FormNavigator* navigator) { fNavigator = navigator; }

	// The search bar over the page; the text filters what the builder adds.
	void SetSearchable(const char* placeholder)
	{
		if (fSearch != NULL)
			return;
		MetalBar* bar = MakeBar("search bar");
		fSearch = new SearchField("search", placeholder,
			new BMessage(kMsgSearch));
		bar->GroupLayout()->AddView(fSearch);
		GroupLayout()->AddView(1, bar);
	}

	const char* SearchText() const
	{
		return fSearch != NULL ? fSearch->Text() : "";
	}

	bool Matches(const char* text) const
	{
		const char* search = SearchText();
		if (search[0] == '\0')
			return true;
		return BString(text).IFindFirst(search) >= 0;
	}

	// A button in the top bar while the page shows (one per page).
	void SetBarAction(const char* label, Glyph glyph, Action action)
	{
		if (fBarButton == NULL) {
			fBarButton = new MetalButton("action", label, new BMessage(kMsgBarAction),
				B_ROUNDED_BUTTON);
			AddTrailing(fBarButton);
		}
		fBarButton->SetLabel(label);
		fBarButton->SetGlyph(glyph);
		if (Window() != NULL)
			fBarButton->SetTarget(this);
		fBarAction = action;
	}


	// #pragma mark - building

	//! Starts a new section, with a heading strip when there is a title.
	void AddSection(const char* heading = NULL)
	{
		fTable = NULL;
		if (heading != NULL && heading[0] != '\0') {
			FormRow* row = new FormRow(heading, NULL);
			row->SetHeader(true);
			_Table()->AddItem(row);
		}
	}

	//! A row with its own update function (title, detail, accessory).
	FormRow* AddRow(const char* title, Action tap,
		std::function<void(FormRow*)> update = NULL,
		RowAccessory accessory = B_ROW_NO_ACCESSORY)
	{
		BMessage* message = new BMessage(kMsgRow);
		message->AddInt32("action", (int32)fActions.size());
		fActions.push_back(tap);
		FormRow* row = new FormRow(title, message);
		row->SetAccessory(accessory);
		// the row's height follows its detail line when it is added
		if (update) {
			update(row);
			fUpdates.push_back([row, update]() { update(row); });
		}
		_Table()->AddItem(row);
		return row;
	}

	//! A row that opens a page made by the factory.
	FormRow* AddLink(const char* title, std::function<FormPage*()> factory,
		std::function<BString()> detail = NULL,
		std::function<bool()> enabled = NULL);

	//! An ON/OFF switch.
	FormRow* AddSwitch(const char* title, std::function<bool()> get,
		std::function<void(bool)> set, std::function<bool()> enabled = NULL)
	{
		FormRow* row = AddRow(title, NULL, [get, enabled](FormRow* row) {
			row->SetSwitch(get());
			row->SetEnabled(!enabled || enabled());
		}, B_ROW_SWITCH);
		fActions.back() = [this, row, get, set, enabled]() {
			if (enabled && !enabled())
				return;
			set(!get());
			row->SetSwitch(get());
			_Invalidate(row);
		};
		return row;
	}

	//! One of a set of rows with a check mark on the chosen one.
	FormRow* AddCheck(const char* title, std::function<bool()> chosen,
		Action choose, std::function<bool()> enabled = NULL)
	{
		return AddRow(title, [choose, enabled]() {
			if (!enabled || enabled())
				choose();
		}, [chosen, enabled](FormRow* row) {
			row->SetAccessory(chosen() ? B_ROW_CHECK : B_ROW_NO_ACCESSORY);
			row->SetEnabled(!enabled || enabled());
		});
	}

	//! A row that does something when tapped.
	FormRow* AddButton(const char* title, Action tap,
		std::function<bool()> enabled = NULL, bool destructive = false)
	{
		FormRow* row = AddRow(title, [tap, enabled]() {
			if (!enabled || enabled())
				tap();
		}, [enabled](FormRow* row) {
			row->SetEnabled(!enabled || enabled());
		});
		row->SetDestructive(destructive);
		return row;
	}

	//! A finger slider over a range, with the value's text beside its title.
	CellSlider* AddSlider(const char* title, int32 minimum, int32 maximum,
		std::function<int32()> get, std::function<void(int32)> set,
		std::function<BString()> valueText = NULL,
		std::function<bool()> enabled = NULL,
		bool continuous = false)
	{
		fTable = NULL;
		FormCell* cell = new FormCell(B_VERTICAL, true);
		CellLabel* label = new CellLabel(title);
		BMessage* message = new BMessage(kMsgSlider);
		message->AddInt32("action", (int32)fSliders.size());
		CellSlider* slider = new CellSlider(message);
		if (continuous) {
			BMessage* modification = new BMessage(kMsgSlider);
			modification->AddInt32("action", (int32)fSliders.size());
			slider->SetModificationMessage(modification);
		}
		cell->GroupLayout()->AddView(label);
		cell->GroupLayout()->AddView(slider);
		fBody->GroupLayout()->AddView(cell);
		fControls.push_back(slider);
		float range = fmaxf(1, maximum - minimum);
		fSliders.push_back([minimum, range, set](int32 value) {
			set(minimum + (int32)roundf(value / 1000.0f * range));
		});
		auto update = [slider, label, minimum, range, get, valueText,
			enabled]() {
			if (!slider->IsTracking()) {
				slider->SetValue((int32)roundf((get() - minimum) / range
					* 1000));
			}
			if (valueText)
				label->SetValue(valueText());
			bool on = !enabled || enabled();
			if (slider->IsEnabled() != on)
				slider->SetEnabled(on);
		};
		update();
		fUpdates.push_back(update);
		return slider;
	}

	//! A text field in a cell; the change is passed on as it is typed.
	BTextControl* AddTextField(const char* title, std::function<BString()> get,
		std::function<void(const char*)> set)
	{
		fTable = NULL;
		FormCell* cell = new FormCell(B_VERTICAL, false);
		BMessage* message = new BMessage(kMsgText);
		message->AddInt32("action", (int32)fTexts.size());
		BTextControl* field = TextField("text field", NULL, get().String(),
			NULL);
		field->SetModificationMessage(message);
		if (title != NULL && title[0] != '\0')
			cell->GroupLayout()->AddView(new CellLabel(title));
		cell->GroupLayout()->AddView(field);
		fBody->GroupLayout()->AddView(cell);
		fControls.push_back(field);
		fTexts.push_back([field, set]() { set(field->Text()); });
		fUpdates.push_back([field, get]() {
			BString text = get();
			if (!field->TextView()->IsFocus() && text != field->Text())
				field->SetText(text.String());
		});
		return field;
	}

	//! Any view in a cell of the page.
	BView* AddView(BView* view, bool panel = false, bool inset = true)
	{
		fTable = NULL;
		FormCell* cell = new FormCell(B_VERTICAL, panel);
		if (!inset)
			cell->GroupLayout()->SetInsets(0, 0, 0, 1);
		cell->GroupLayout()->AddView(view);
		fBody->GroupLayout()->AddView(cell);
		return view;
	}

	//! A view that fills the whole page and scrolls itself (no sections).
	BView* AddFill(BView* view)
	{
		fTable = NULL;
		fFill = true;
		fBody->GroupLayout()->AddView(view);
		return view;
	}

	//! Runs when the page comes on top: opened, or shown again after Back.
	void SetShownHook(Action hook) { fShownHook = hook; }

	void Shown()
	{
		if (fShownHook)
			fShownHook();
	}

	//! An explanation between sections.
	void AddText(const char* text)
	{
		fTable = NULL;
		fBody->GroupLayout()->AddView(MakeParagraph(text));
	}

	//! Space after the last section.
	void AddSpace()
	{
		fTable = NULL;
		BView* space = new BView("space", 0);
		space->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		space->SetExplicitMinSize(BSize(0, be_plain_font->Size()));
		space->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED,
			be_plain_font->Size()));
		fBody->GroupLayout()->AddView(space);
	}

	//! Something the builder does again on Refresh().
	void AddUpdate(Action update)
	{
		update();
		fUpdates.push_back(update);
	}

	//! Something done again on Tick() (a clock), and on Refresh().
	void AddTicker(Action tick)
	{
		AddUpdate(tick);
		fTickers.push_back(tick);
	}

	//! A row whose update runs again on Tick().
	void TickRow(FormRow* row, std::function<void(FormRow*)> update)
	{
		AddTicker([this, row, update]() {
			BString detail(row->Detail());
			update(row);
			if (detail != row->Detail())
				_Invalidate(row);
		});
	}

	//! A message that runs the action, for a control of the page's own;
	//! pass the control to Target() so it reaches the page.
	BMessage* ActionMessage(Action action)
	{
		BMessage* message = new BMessage(kMsgRow);
		message->AddInt32("action", (int32)fActions.size());
		fActions.push_back(action);
		return message;
	}

	template<class Control>
	Control* Target(Control* control)
	{
		fControls.push_back(control);
		return control;
	}

	void Tick()
	{
		for (size_t i = 0; i < fTickers.size(); i++)
			fTickers[i]();
	}

	// #pragma mark - state

	void Build()
	{
		_Clear();
		if (fBuilder)
			fBuilder(this);
		fTable = NULL;
		// the sections stay at the top of a page they do not fill
		if (!fFill)
			fBody->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
		_SetTargets();
		fBuilt = true;
	}

	void Rebuild()
	{
		float scroll = fForm->Scroller()->ScrollOffset().y;
		Build();
		SetScrollPosition(scroll);
	}

	//! Reads the values again.
	void Refresh()
	{
		for (size_t i = 0; i < fUpdates.size(); i++)
			fUpdates[i]();
		for (size_t i = 0; i < fTables.size(); i++) {
			FormTable* table = fTables[i];
			// a detail line that came or went changes the row's height
			bool heights = false;
			for (int32 j = 0; table->Window() != NULL
					&& j < table->CountItems(); j++) {
				TableRow* row = table->RowAt(j);
				if (row != NULL && row->Height() != FormTable::RowHeight(row))
					heights = true;
			}
			if (heights)
				table->Relayout();
			else
				table->Invalidate();
		}
	}

	//! Keeps a row highlighted (the section shown beside the master list).
	void SetSelectedAction(int32 action)
	{
		fSelected = action;
		_ShowSelected();
	}

	virtual void AttachedToWindow()
	{
		SettingsPage::AttachedToWindow();
		if (!fBuilt)
			Build();
		else
			_SetTargets();
		if (fBarButton != NULL)
			fBarButton->SetTarget(this);
		if (fSearch != NULL)
			fSearch->SetTarget(BMessenger(this));
		_ShowSelected();
	}

	virtual void MessageReceived(BMessage* message);

	//! The first page the root page links to (shown beside it on a tablet).
	int32 FirstLink(std::function<FormPage*()>* factory) const
	{
		if (fLinks.empty())
			return -1;
		*factory = fLinks.front().second;
		return fLinks.front().first;
	}

	float ScrollPosition() const { return fForm->Scroller()->ScrollOffset().y; }
	void SetScrollPosition(float position) { fForm->Scroller()->ScrollTo(BPoint(0, position), false); }

private:
	FormTable* _Table()
	{
		if (fTable == NULL) {
			fTable = new FormTable();
			fBody->GroupLayout()->AddView(fTable);
			fTables.push_back(fTable);
		}
		return fTable;
	}

	void _Clear()
	{
		while (BView* child = fBody->ChildAt(0)) {
			child->RemoveSelf();
			delete child;
		}
		// the glue
		BGroupLayout* layout = fBody->GroupLayout();
		while (layout->CountItems() > 0)
			delete layout->RemoveItem((int32)0);
		fTables.clear();
		fControls.clear();
		fActions.clear();
		fSliders.clear();
		fTexts.clear();
		fUpdates.clear();
		fTickers.clear();
		fLinks.clear();
		fTable = NULL;
		fFill = false;
	}

	void _SetTargets()
	{
		if (Window() == NULL)
			return;
		for (size_t i = 0; i < fTables.size(); i++)
			fTables[i]->SetTarget(this);
		for (size_t i = 0; i < fControls.size(); i++)
			fControls[i]->SetTarget(this);
	}

	void _ShowSelected()
	{
		for (size_t t = 0; t < fTables.size(); t++) {
			FormTable* table = fTables[t];
			for (int32 i = 0; i < table->CountItems(); i++) {
				TableRow* row = table->RowAt(i);
				BMessage* message = row != NULL ? row->Message() : NULL;
				bool selected = message != NULL && fSelected >= 0
					&& message->GetInt32("action", -1) == fSelected;
				if (selected && !row->IsSelected())
					table->Select(i, true);
				else if (!selected && row != NULL && row->IsSelected())
					table->Deselect(i);
			}
		}
	}

	void _Invalidate(TableRow* row)
	{
		for (size_t i = 0; i < fTables.size(); i++) {
			int32 index = fTables[i]->IndexOf(row);
			if (index >= 0)
				fTables[i]->InvalidateItem(index);
		}
	}

	Builder fBuilder;
	FormNavigator* fNavigator;
	SearchField* fSearch;
	FormView* fForm;
	BGroupView* fBody;
	FormTable* fTable;
	std::vector<FormTable*> fTables;
	std::vector<BControl*> fControls;
	std::vector<Action> fActions;
	std::vector<std::function<void(int32)> > fSliders;
	std::vector<Action> fTexts;
	std::vector<Action> fUpdates;
	std::vector<Action> fTickers;
	std::vector<std::pair<int32, std::function<FormPage*()> > > fLinks;
	MetalButton* fBarButton = NULL;
	Action fBarAction;
	Action fShownHook;
	bool fFill = false;
	bool fBuilt;
	int32 fSelected;

	friend class FormNavigator;
};


// #pragma mark - FormNavigator


/*!	The pages of a panel's touch layout. Phone: one column, a toolbar with
	Back, the page's title and its action. Tablet: the root page as a column
	of sections; its links open their pages beside it, deeper links push.
	Open pages retain their controls and scroll positions when the layout changes.
*/
class FormNavigator : public Navigator<FormPage> {
public:
	typedef std::function<FormPage*()> Factory;

	FormNavigator(const char* title, Factory factory)
		:
		Navigator<FormPage>(title),
		fFactory(factory)
	{
		SetDefaultDetail([this]() -> FormPage* {
			if (!Root()->fBuilt)
				Root()->Build();
			Factory first;
			fSection = Root()->FirstLink(&first);
			return first ? _Make(first) : NULL;
		});
	}

	virtual void AttachedToWindow()
	{
		if (Root() == NULL)
			SetRoot(_Make(fFactory));
		Navigator<FormPage>::AttachedToWindow();
	}

	bool IsPhone() const { return IsCompact(); }

	void Open(FormPage* from, Factory factory, int32 action = -1)
	{
		if (from == Root())
			fSection = action;
		Push(_Make(factory), from);
	}

	void Refresh() { ForEachPage([](FormPage* page) { page->Refresh(); }); }
	void Tick() { ForEachPage([](FormPage* page) { page->Tick(); }); }
	void Rebuild()
	{
		ForEachPage([](FormPage* page) { page->Rebuild(); });
		Present();
	}

	void Reset()
	{
		fSection = -1;
		SetRoot(_Make(fFactory));
	}

	void RefreshSoon()
	{
		if (Looper() != NULL)
			Looper()->PostMessage(kMsgRefresh, this);
	}

	void RebuildSoon()
	{
		if (Looper() != NULL)
			Looper()->PostMessage(kMsgRebuild, this);
	}

	virtual void MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case kMsgRefresh: Refresh(); break;
			case kMsgRebuild: Rebuild(); break;
			default: Navigator<FormPage>::MessageReceived(message);
		}
	}

protected:
	virtual void PageShown(FormPage* page)
	{
		Root()->SetSelectedAction(IsCompact() ? -1 : fSection);
		page->Shown();
	}

private:
	FormPage* _Make(Factory factory)
	{
		FormPage* page = factory();
		if (page != NULL)
			page->SetNavigator(this);
		return page;
	}

	Factory fFactory;
	int32 fSection = -1;
};


// #pragma mark - FormPage (after FormNavigator)


inline FormRow*
FormPage::AddLink(const char* title, std::function<FormPage*()> factory,
	std::function<BString()> detail, std::function<bool()> enabled)
{
	int32 action = (int32)fActions.size();
	FormRow* row = AddRow(title, NULL, [detail, enabled](FormRow* row) {
		if (detail)
			row->SetDetail(detail().String());
		row->SetEnabled(!enabled || enabled());
	}, B_ROW_CHEVRON);
	fActions.back() = [this, factory, action, enabled]() {
		if (fNavigator != NULL && (!enabled || enabled()))
			fNavigator->Open(this, factory, action);
	};
	fLinks.push_back(std::make_pair(action, factory));
	return row;
}


inline void
FormPage::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgBarAction:
			if (fBarAction)
				fBarAction();
			break;
		case kMsgRow:
		{
			int32 action = message->GetInt32("action", -1);
			if (action < 0 || action >= (int32)fActions.size()
				|| !fActions[action])
				break;
			// copy: the action may rebuild the page
			Action run = fActions[action];
			run();
			if (fNavigator != NULL)
				fNavigator->RefreshSoon();
			break;
		}
		case kMsgSlider:
		{
			int32 action = message->GetInt32("action", -1);
			int32 value;
			if (action < 0 || action >= (int32)fSliders.size()
				|| message->FindInt32("be:value", &value) != B_OK)
				break;
			fSliders[action](value);
			if (fNavigator != NULL)
				fNavigator->RefreshSoon();
			break;
		}
		case kMsgText:
		{
			int32 action = message->GetInt32("action", -1);
			if (action >= 0 && action < (int32)fTexts.size())
				fTexts[action]();
			if (fNavigator != NULL)
				fNavigator->RefreshSoon();
			break;
		}
		case kMsgSearch:
			Rebuild();
			break;
		default:
			BGroupView::MessageReceived(message);
	}
}


// #pragma mark - mirrors of desktop controls


//! A switch for a desktop check box: the box is set and invoked.
inline FormRow*
AddMirrorSwitch(FormPage* page, BCheckBox* box, const char* title = NULL)
{
	return page->AddSwitch(title != NULL ? title : box->Label(),
		[box]() { return box->Value() == B_CONTROL_ON; },
		[box](bool on) {
			box->SetValue(on ? B_CONTROL_ON : B_CONTROL_OFF);
			box->Invoke();
		},
		[box]() { return box->IsEnabled(); });
}


//! A finger slider for a desktop slider, with its own value text.
inline CellSlider*
AddMirrorSlider(FormPage* page, BSlider* slider, const char* title = NULL,
	bool showValue = true)
{
	int32 minimum, maximum;
	slider->GetLimits(&minimum, &maximum);
	return page->AddSlider(title != NULL ? title : slider->Label(), minimum,
		maximum, [slider]() { return slider->Value(); },
		[slider](int32 value) {
			slider->SetValue(value);
			slider->Invoke();
		},
		[slider, showValue]() {
			if (!showValue)
				return BString();
			const char* text = slider->UpdateText();
			return BString(text != NULL ? text : "");
		},
		[slider]() { return slider->IsEnabled(); });
}


//! A row that invokes a desktop button.
inline FormRow*
AddMirrorButton(FormPage* page, BButton* button, const char* title = NULL,
	bool destructive = false)
{
	return page->AddButton(title != NULL ? title : button->Label(),
		[button]() { button->Invoke(); },
		[button]() { return button->IsEnabled(); }, destructive);
}


//! A check list of radio buttons: the chosen one is set and invoked.
inline void
AddMirrorRadios(FormPage* page, std::vector<BRadioButton*> radios)
{
	for (size_t i = 0; i < radios.size(); i++) {
		BRadioButton* radio = radios[i];
		page->AddCheck(radio->Label(),
			[radio]() { return radio->Value() == B_CONTROL_ON; },
			[radio]() {
				radio->SetValue(B_CONTROL_ON);
				radio->Invoke();
			},
			[radio]() { return radio->IsEnabled(); });
	}
}


//! Invokes a menu item as a click on it would: marked first in a radio
//! mode menu (BMenuItem::Invoke is protected; it is public as the
//! BInvoker's).
inline void
InvokeItem(BMenuItem* item)
{
	if (item->Menu() != NULL && item->Menu()->IsRadioMode())
		item->SetMarked(true);
	static_cast<BInvoker*>(item)->Invoke();
}


//! The label of a menu's marked item.
inline BString
MarkedLabel(BMenu* menu)
{
	BMenuItem* item = menu != NULL ? menu->FindMarked() : NULL;
	return BString(item != NULL ? item->Label() : "");
}


//! A page with a check mark per item of a desktop menu; a tap invokes it.
inline FormPage*
MakeMenuPage(const char* title, BMenu* menu, bool searchable = false)
{
	FormPage* page = new FormPage(title, [menu](FormPage* page) {
		page->AddSection();
		for (int32 i = 0; i < menu->CountItems(); i++) {
			BMenuItem* item = menu->ItemAt(i);
			if (item->Submenu() != NULL) {
				// one level of submenus: a section each
				BMenu* submenu = item->Submenu();
				page->AddSection(item->Label());
				for (int32 j = 0; j < submenu->CountItems(); j++) {
					BMenuItem* subitem = submenu->ItemAt(j);
					if (dynamic_cast<BSeparatorItem*>(subitem) != NULL
						|| !page->Matches(subitem->Label()))
						continue;
					page->AddCheck(subitem->Label(),
						[subitem]() { return subitem->IsMarked(); },
						[subitem]() { InvokeItem(subitem); },
						[subitem]() { return subitem->IsEnabled(); });
				}
				page->AddSection();
				continue;
			}
			if (dynamic_cast<BSeparatorItem*>(item) != NULL
				|| !page->Matches(item->Label()))
				continue;
			page->AddCheck(item->Label(),
				[item]() { return item->IsMarked(); },
				[item]() { InvokeItem(item); },
				[item]() { return item->IsEnabled(); });
		}
		page->AddSpace();
	});
	if (searchable)
		page->SetSearchable("Search");
	return page;
}


//! A row with a desktop menu field's choice that opens its check list.
inline FormRow*
AddMirrorMenu(FormPage* page, BMenuField* field, const char* title = NULL)
{
	BString label = StripLabel(title != NULL ? title : field->Label());
	BMenu* menu = field->Menu();
	return page->AddLink(label.String(),
		[label, menu]() { return MakeMenuPage(label.String(), menu); },
		[menu]() { return MarkedLabel(menu); },
		[field]() { return field->IsEnabled(); });
}


// #pragma mark - WindowMode


/*!	Swaps a window's desktop views for the touch layout. The desktop views
	stay in the window (hidden), so their state and their message handling
	stay as they are.
*/

static const uint32 kMsgMobilePageBack = 'mpBk';

class ModelNavigator;


// #pragma mark - Rows


/*!	A row with a value on its right, before the accessory, as in "Wi-Fi
	MyNetwork >". When both do not fit, the value keeps at least about half
	of the row and is shortened in the middle, and the title at its end.
*/
// Asks the page that holds `owner` to fill its rows again (defined below)
inline void MobileRequestRefresh(BView* owner);


class NoteRow : public BMobileKit::TableRow {
public:
	explicit NoteRow(const char* text, bool error = false)
		:
		BMobileKit::TableRow(text),
		fError(error),
		fFont(*be_plain_font),
		fWrapWidth(-1),
		fRefreshAsked(false)
	{
		SetHeader(true);
	}

	// For example be_fixed_font for connection details
	void SetFont(const BFont& font) { fFont = font; }

	virtual void Update(BView* owner, const BFont* font)
	{
		BListItem::Update(owner, font);
		float size = be_plain_font->Size();
		fWrapWidth = owner->Bounds().Width() - 2 * size;
		_Wrap(fWrapWidth);
		font_height height;
		fFont.GetHeight(&height);
		float line = ceilf(height.ascent + height.descent + height.leading);
		SetHeight(ceilf(fLines.size() * line + size * 1.4f));
	}

	virtual void DrawItem(BView* owner, BRect frame, bool complete = false)
	{
		float size = be_plain_font->Size();
		// Wrapped for another width (the list was filled before its page
		// was laid out, or it was resized): the page fills it again, and
		// the new rows wrap for this width.
		if (fabsf(frame.Width() - 2 * size - fWrapWidth) > 1
			&& !fRefreshAsked) {
			fRefreshAsked = true;
			MobileRequestRefresh(owner);
		}
		rgb_color background = ui_color(B_LIST_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_LIST_ITEM_TEXT_COLOR);
		owner->PushState();
		owner->SetHighColor(background);
		owner->FillRect(frame);
		owner->SetDrawingMode(B_OP_ALPHA);
		owner->SetFont(&fFont);
		owner->SetHighColor(fError ? ui_color(B_FAILURE_COLOR)
			: BMobileKit::MixColors(background, text, 0.6f));
		font_height height;
		fFont.GetHeight(&height);
		float line = ceilf(height.ascent + height.descent + height.leading);
		float y = frame.top + size * 0.7f + height.ascent;
		for (size_t i = 0; i < fLines.size(); i++, y += line)
			owner->DrawString(fLines[i].String(), BPoint(frame.left + size, y));
		owner->PopState();
	}

private:
	// Breaks the text at spaces (and inside words longer than a line),
	// keeping each paragraph's indentation.
	void _Wrap(float width)
	{
		fLines.clear();
		if (width < 20)
			width = 20;
		BString text(Title());
		int32 start = 0;
		while (start <= text.Length()) {
			int32 newline = text.FindFirst('\n', start);
			if (newline < 0)
				newline = text.Length();
			BString paragraph;
			text.CopyInto(paragraph, start, newline - start);
			start = newline + 1;

			int32 indent = 0;
			while (indent < paragraph.Length() && paragraph[indent] == ' ')
				indent++;
			BString prefix;
			paragraph.CopyInto(prefix, 0, indent);
			BString line(prefix);
			bool empty = true;
			int32 position = indent;
			while (position < paragraph.Length()) {
				int32 space = paragraph.FindFirst(' ', position);
				if (space < 0)
					space = paragraph.Length();
				BString word;
				paragraph.CopyInto(word, position, space - position);
				position = space + 1;
				BString candidate(line);
				if (!empty)
					candidate << ' ';
				candidate << word;
				if (fFont.StringWidth(candidate.String()) <= width) {
					line = candidate;
					empty = false;
					continue;
				}
				if (!empty) {
					fLines.push_back(line);
					line = prefix;
					empty = true;
				}
				// a word longer than the line is broken where it must
				while (fFont.StringWidth((BString(line) << word).String())
						> width && word.CountChars() > 1) {
					int32 chars = word.CountChars();
					int32 fit = 1;
					while (fit < chars) {
						BString part;
						word.CopyCharsInto(part, 0, fit + 1);
						if (fFont.StringWidth((BString(line) << part).String())
								> width)
							break;
						fit++;
					}
					BString part;
					word.CopyCharsInto(part, 0, fit);
					fLines.push_back(BString(line) << part);
					word.RemoveChars(0, fit);
					line = prefix;
				}
				line << word;
				empty = false;
			}
			fLines.push_back(line);
		}
	}

	bool					fError;
	BFont					fFont;
	std::vector<BString>	fLines;
	float					fWrapWidth;
	bool					fRefreshAsked;
};


// #pragma mark - Pages


/*!	An ON/OFF option in a form, drawn like a table row with a switch: the
	label on the left, the switch on the right, a touch target tall. Its
	value is B_CONTROL_ON or B_CONTROL_OFF, as a check box's.
*/

class TouchSizer {
public:
	~TouchSizer()
	{
		Restore();
	}

	void Apply(BView* root)
	{
		Restore();
		_Walk(root);
		root->InvalidateLayout(true);
	}

	//! Every view of a window (the root views have no parent view)
	void Apply(BWindow* window)
	{
		Restore();
		for (int32 i = 0; BView* child = window->ChildAt(i); i++) {
			_Visit(child);
			child->InvalidateLayout(true);
		}
	}

	void Restore()
	{
		for (size_t i = 0; i < fSaved.size(); i++) {
			fSaved[i].view->SetExplicitMinSize(fSaved[i].minimum);
			fSaved[i].view->SetExplicitMaxSize(fSaved[i].maximum);
		}
		fSaved.clear();
	}

private:
	struct Saved {
		BView*	view;
		BSize	minimum;
		BSize	maximum;
	};

	void _Walk(BView* view)
	{
		for (BView* child = view->ChildAt(0); child != NULL;
				child = child->NextSibling()) {
			_Visit(child);
		}
	}

	void _Visit(BView* child)
	{
		if (dynamic_cast<BButton*>(child) != NULL
			|| dynamic_cast<BCheckBox*>(child) != NULL
			|| dynamic_cast<BRadioButton*>(child) != NULL
			|| dynamic_cast<BTextControl*>(child) != NULL
			|| dynamic_cast<BMenuField*>(child) != NULL) {
			Saved saved = { child, child->ExplicitMinSize(),
				child->ExplicitMaxSize() };
			fSaved.push_back(saved);
			float target = BMobileKit::TargetSize();
			BSize minimum = saved.minimum;
			minimum.height = target;
			child->SetExplicitMinSize(minimum);
			if (child->MaxSize().height < target) {
				BSize maximum = saved.maximum;
				maximum.height = target;
				child->SetExplicitMaxSize(maximum);
			}
			return;
		}
		_Walk(child);
	}

	std::vector<Saved>	fSaved;
};


/*!	A page: a toolbar with Back, the title and an optional control on the
	right, over the page's content.
*/

class ModelPage : public SettingsPage {
public:
	ModelPage(const char* title, const BMessage& key)
		: SettingsPage("settings page", title), fKey(key), fSettings(NULL)
	{
		BGroupView* content = new BGroupView("page content", B_VERTICAL, 0);
		content->SetViewUIColor(B_LIST_BACKGROUND_COLOR);
		SetContent(content);
	}

	const BMessage& Key() const { return fKey; }
	ModelNavigator* Settings() const { return fSettings; }

	// Called with the window locked when the model changed and when the
	// page is shown again.
	virtual void Refresh() {}

	// The window goes back to its desktop layout (false) while this page
	// stays open, or comes back to the mobile one (true): a page that shows
	// a view of the desktop gives it back and takes it again.
	virtual void PresentationChanged(bool mobile) {}

	// A Back button labelled with the page it returns to; NULL removes it.
	void SetBack(const char* label)
	{
		SettingsPage::SetBack(label, new BMessage(kMsgMobilePageBack), this);
	}

	// A control on the right of the bar (a MetalButton, usually).
	void SetRightView(BView* view)
	{
		while (BView* child = fTrailing->ChildAt(0)) {
			child->RemoveSelf();
			delete child;
		}
		for (int32 i = fTrailing->GroupLayout()->CountItems(); i-- > 0;)
			delete fTrailing->GroupLayout()->RemoveItem(i);
		if (view == NULL)
			return;
		fTrailing->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
		fTrailing->GroupLayout()->AddView(view);
	}

	BGroupLayout* ContentLayout() const { return static_cast<BGroupView*>(Content())->GroupLayout(); }

	// A table filling the page; its rows send their messages to the page.
	BMobileKit::TableView* AddTable(const char* name = "table")
	{
		return AddTable(new BMobileKit::TableView(name));
	}

	template<class Table>
	Table* AddTable(Table* table)
	{
		fTables.push_back(table);
		ContentLayout()->AddView(BMobileKit::Scroll("table scroll", table), 1);
		return table;
	}

	// A form in a vertically scrolling area filling the page.
	FormView* AddForm()
	{
		FormView* form = new FormView("form");
		ContentLayout()->AddView(form);
		return form;
	}

	virtual void AttachedToWindow()
	{
		SettingsPage::AttachedToWindow();
		for (int32 i = 0; i < Content()->CountChildren(); i++) {
			if (FormView* form = dynamic_cast<FormView*>(Content()->ChildAt(i)))
				form->SetTarget(BMessenger(this));
		}
		for (size_t i = 0; i < fTables.size(); i++)
			fTables[i]->SetTarget(this);
		// The bar's buttons talk to the page too (what it does not handle
		// goes on to the window, its next handler)
		for (BView* child = fTrailing->ChildAt(0); child != NULL;
				child = child->NextSibling()) {
			BControl* control = dynamic_cast<BControl*>(child);
			if (control != NULL && !control->Messenger().IsValid())
				control->SetTarget(this);
		}
	}

	virtual void MessageReceived(BMessage* message);

private:
	friend class ModelNavigator;

	BMessage						fKey;
	ModelNavigator*				fSettings;
	std::vector<BMobileKit::TableView*> fTables;
};

class TableRefill {
public:
	explicit TableRefill(TableView* table)
		:
		fTable(table),
		fTop(table != NULL ? table->Bounds().top : 0)
	{
		if (fTable != NULL)
			fTable->RemoveRows();
	}

	~TableRefill()
	{
		if (fTable == NULL)
			return;
		fTable->Invalidate();
		if (fTable->Window() != NULL) {
			fTable->Window()->UpdateIfNeeded();
			BScrollBar* bar = fTable->ScrollBar(B_VERTICAL);
			float maximum = 0, minimum = 0;
			if (bar != NULL)
				bar->GetRange(&minimum, &maximum);
			fTable->ScrollTo(0, fminf(fTop, fmaxf(0, maximum)));
		}
	}

	BMobileKit::TableRow* Header(const char* title)
	{
		BMobileKit::TableRow* row = new BMobileKit::TableRow(title);
		row->SetHeader(true);
		fTable->AddItem(row);
		return row;
	}

	BMobileKit::TableRow* Row(const char* title, const char* detail,
		BMessage* message,
		BMobileKit::RowAccessory accessory = BMobileKit::B_ROW_NO_ACCESSORY)
	{
		BMobileKit::TableRow* row = new BMobileKit::TableRow(title, detail,
			message);
		row->SetAccessory(accessory);
		fTable->AddItem(row);
		return row;
	}

	TableRow* Value(const char* title, const char* value,
		BMessage* message = NULL,
		BMobileKit::RowAccessory accessory = BMobileKit::B_ROW_NO_ACCESSORY)
	{
		TableRow* row = new TableRow(title, value, message);
		row->SetStyle(B_ROW_VALUE);
		row->SetAccessory(accessory);
		fTable->AddItem(row);
		return row;
	}

	BMobileKit::TableRow* Switch(const char* title, bool on, BMessage* message,
		const char* detail = NULL)
	{
		BMobileKit::TableRow* row = new BMobileKit::TableRow(title, detail,
			message);
		row->SetAccessory(BMobileKit::B_ROW_SWITCH);
		row->SetSwitch(on);
		fTable->AddItem(row);
		return row;
	}

	BMobileKit::TableRow* Check(const char* title, bool checked,
		BMessage* message, const char* detail = NULL)
	{
		BMobileKit::TableRow* row = new BMobileKit::TableRow(title, detail,
			message);
		row->SetAccessory(checked ? BMobileKit::B_ROW_CHECK
			: BMobileKit::B_ROW_NO_ACCESSORY);
		fTable->AddItem(row);
		return row;
	}

	BMobileKit::TableRow* Action(const char* title, BMessage* message,
		bool destructive = false)
	{
		BMobileKit::TableRow* row = new BMobileKit::TableRow(title, NULL,
			message);
		row->SetDestructive(destructive);
		fTable->AddItem(row);
		return row;
	}

	NoteRow* Note(const char* text, bool error = false,
		const BFont* font = NULL)
	{
		NoteRow* row = new NoteRow(text, error);
		if (font != NULL)
			row->SetFont(*font);
		fTable->AddItem(row);
		return row;
	}

	void Add(BMobileKit::TableRow* row)
	{
		fTable->AddItem(row);
	}

private:
	BMobileKit::TableView*	fTable;
	float fTop;
};

class ModelNavigator : public Navigator<ModelPage> {
public:
	typedef std::function<ModelPage*(const BMessage& key)> Factory;

	ModelNavigator(const BMessage& key, Factory factory)
		:
		Navigator<ModelPage>("mobile settings"),
		fRootKey(key),
		fFactory(factory)
	{
	}

	void SetDefaultDetail(const BMessage& key)
	{
		if (_SameKey(key, fDefault))
			return;
		fDefault = key;
		Navigator<ModelPage>::SetDefaultDetail([this]() {
			return fDefault.IsEmpty() && fDefault.what == 0 ? NULL : _Make(fDefault);
		});
	}

	bool IsTablet() const { return !IsCompact(); }

	void Push(const BMessage& key, ModelPage* from = NULL)
	{
		if (Root() == NULL)
			SetRoot(_Make(fRootKey));
		Navigator<ModelPage>::Push(_Make(key), from != NULL ? from : TopPage());
	}

	const BMessage& KeyAt(size_t index) const { return PageAt(index)->Key(); }

	void PopWhile(std::function<bool(const BMessage&)> remove)
	{
		for (size_t i = 1; i < Depth(); i++) {
			if (remove(KeyAt(i))) {
				if (i == 1)
					PopToRoot();
				else {
					while (Depth() > i)
						Back();
				}
				break;
			}
		}
	}

	void Refresh() { ForEachPage([](ModelPage* page) { page->Refresh(); }); }

	virtual void AttachedToWindow()
	{
		if (Root() == NULL)
			SetRoot(_Make(fRootKey));
		Navigator<ModelPage>::AttachedToWindow();
	}

protected:
	virtual void PageShown(ModelPage* page) { page->Refresh(); }

private:
	static bool _SameKey(const BMessage& a, const BMessage& b)
	{
		if (a.what != b.what || a.IsEmpty() != b.IsEmpty())
			return false;
		ssize_t size = a.FlattenedSize();
		if (size != b.FlattenedSize())
			return false;
		std::vector<char> first(size), second(size);
		return a.Flatten(first.data(), size) == B_OK
			&& b.Flatten(second.data(), size) == B_OK
			&& memcmp(first.data(), second.data(), size) == 0;
	}

	ModelPage* _Make(const BMessage& key)
	{
		ModelPage* page = fFactory(key);
		if (page != NULL)
			page->fSettings = this;
		return page;
	}

	BMessage fRootKey;
	BMessage fDefault;
	Factory fFactory;
};


static const uint32 kMsgMobilePageRefresh = 'mpRf';


inline void
MobileRequestRefresh(BView* owner)
{
	for (BView* view = owner; view != NULL; view = view->Parent()) {
		if (dynamic_cast<ModelPage*>(view) != NULL) {
			if (view->Looper() != NULL)
				view->Looper()->PostMessage(kMsgMobilePageRefresh, view);
			return;
		}
	}
}


inline void
ModelPage::MessageReceived(BMessage* message)
{
	if (message->what == kMsgMobilePageRefresh) {
		Refresh();
		return;
	}
	if (message->what == kMsgMobilePageBack && fSettings != NULL) {
		// Back destroys this page: let the settings view do it after this
		// message is handled.
		if (Looper() != NULL)
			Looper()->PostMessage(kMsgMobilePageBack, fSettings);
		return;
	}
	BGroupView::MessageReceived(message);
}


// #pragma mark - ModelWindowPresentation


/*!	Swaps a window between its desktop layout and a mobile view. The panel
	builds its desktop layout in a view of its own (instead of in the window)
	and puts only that view in the window's group layout:

		BGroupView* desktop = new BGroupView(B_VERTICAL);
		BLayoutBuilder::Group<>(desktop) ... ;
		BLayoutBuilder::Group<>(this, B_VERTICAL, 0).Add(desktop);
		fMobile = new ModelWindowPresentation(this);

	While mobile the desktop view is hidden as a whole (its views keep their
	own shown or hidden states, which some panels use as their state: ask
	those with view->IsHidden(view), as IsHidden() is true for every view
	of the hidden desktop), the
	mobile view is shown in its place, and the window's flags, size limits
	and default button are taken away; they come back for the desktop.
*/

class ModelWindowPresentation : public WindowPresentation {
public:
	explicit ModelWindowPresentation(BWindow* window) : fWindow(window) {}
	BView* MobileView() const { return Root(); }
	void Set(bool mobile, std::function<BView*()> create)
	{
		if (mobile == IsMobile())
			return;
		if (mobile)
			Enter(fWindow, Root() != NULL ? Root() : create());
		if (auto settings = dynamic_cast<ModelNavigator*>(Root()))
			settings->ForEachPage([mobile](ModelPage* page) { page->PresentationChanged(mobile); });
		if (!mobile)
			Leave();
	}
private:
	BWindow* fWindow;
};

class DialogFitter {
public:
	DialogFitter(BWindow* window)
		:
		fWindow(window),
		fMobile(false),
		fFlags(0)
	{
	}

	void Prepare()
	{
		BMobileKit::PrepareWindow(fWindow, [this](bool mobile) {
			Set(mobile);
		});
	}

	bool IsMobile() const
	{
		return fMobile;
	}

	void Set(bool mobile)
	{
		if (mobile == fMobile)
			return;
		fMobile = mobile;
		if (mobile) {
			fFlags = fWindow->Flags();
			fWindow->GetSizeLimits(&fLimits.left, &fLimits.right,
				&fLimits.top, &fLimits.bottom);
			fWindow->SetFlags(fFlags & ~(B_AUTO_UPDATE_SIZE_LIMITS
				| B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_NOT_H_RESIZABLE
				| B_NOT_V_RESIZABLE));
			fWindow->SetSizeLimits(0, 32768, 0, 32768);
			fSizer.Apply(fWindow);
		} else {
			fSizer.Restore();
			fWindow->SetFlags(fFlags);
			fWindow->SetSizeLimits(fLimits.left, fLimits.right, fLimits.top,
				fLimits.bottom);
		}
	}

	//! Before views are removed, and after views are added
	void Restore()
	{
		fSizer.Restore();
	}

	void Update()
	{
		if (fMobile)
			fSizer.Apply(fWindow);
	}

private:
	BWindow*			fWindow;
	bool				fMobile;
	uint32				fFlags;
	BRect				fLimits;
	TouchSizer	fSizer;
};

} // namespace Settings


// #pragma mark - end of version 5

} // namespace BMobileKit

#endif // _MOBILE_KIT_H
