// SPDX-License-Identifier: MIT
// Runs on RenkuOS (a VM is enough): loads the installed
// macbook_touchpad_swipe input filter the way input_server does and feeds it
// the mouse messages a three-finger swipe produces, then checks that the
// real app_server switched workspaces. Without the touchpad the swipe
// buttons cannot be produced by any device, so this drives the filter
// directly. Build in the Haiku tree with the Jamfile next to it; prints PASS
// or FAIL lines and exits non-zero on a failure.

#include <Application.h>
#include <InputServerFilter.h>
#include <InterfaceDefs.h>
#include <Message.h>
#include <OS.h>
#include <View.h>
#include <image.h>

#include <stdio.h>

// The filter links against input_server (_APP_), which provides
// BInputServerFilter. In this harness the application provides it instead.
BInputServerFilter::BInputServerFilter() {}
BInputServerFilter::~BInputServerFilter() {}
status_t BInputServerFilter::InitCheck() { return B_OK; }
filter_result
BInputServerFilter::Filter(BMessage*, BList*)
{
	return B_DISPATCH_MESSAGE;
}
void BInputServerFilter::_ReservedInputServerFilter1() {}
void BInputServerFilter::_ReservedInputServerFilter2() {}
void BInputServerFilter::_ReservedInputServerFilter3() {}
void BInputServerFilter::_ReservedInputServerFilter4() {}

static int sFailures = 0;

static void
check(bool ok, const char* what)
{
	printf("%s %s\n", ok ? "PASS" : "FAIL", what);
	if (!ok)
		sFailures++;
}

// activate_workspace() is asynchronous: wait for app_server to get there.
static bool
waitFor(int32 workspace)
{
	for (int i = 0; i < 40; i++) {
		if (current_workspace() == workspace)
			return true;
		snooze(50000);
	}
	return false;
}

static filter_result
send(BInputServerFilter* filter, uint32 what, uint32 buttons,
	uint32* buttonsAfter = NULL)
{
	BMessage message(what);
	message.AddInt64("when", system_time());
	message.AddInt32("buttons", (int32)buttons);
	if (what == B_MOUSE_DOWN)
		message.AddInt32("clicks", 1);
	filter_result result = filter->Filter(&message, NULL);
	if (buttonsAfter != NULL) {
		int32 value = -1;
		message.FindInt32("buttons", &value);
		*buttonsAfter = (uint32)value;
	}
	return result;
}

int
main(int argc, char** argv)
{
	BApplication app("application/x-vnd.RENKU-swipe-harness");
	const char* path = argc > 1 ? argv[1]
		: "/boot/system/add-ons/input_server/filters/macbook_touchpad_swipe";

	image_id image = load_add_on(path);
	check(image >= 0, "filter add-on loads");
	if (image < 0)
		return 1;
	BInputServerFilter* (*instantiate)() = NULL;
	check(get_image_symbol(image, "instantiate_input_filter",
		B_SYMBOL_TYPE_TEXT, (void**)&instantiate) == B_OK,
		"instantiate_input_filter exported");
	if (instantiate == NULL)
		return 1;
	BInputServerFilter* filter = instantiate();
	check(filter != NULL && filter->InitCheck() == B_OK, "filter initialises");
	if (filter == NULL)
		return 1;

	const int32 original = current_workspace();
	printf("workspaces: %" B_PRId32 ", current %" B_PRId32 "\n",
		count_workspaces(), original);
	activate_workspace(0);
	check(waitFor(0), "start on workspace 1");

	// Button 16 (next) pressed for one report: switch right, and neither the
	// press nor the release reaches applications.
	check(send(filter, B_MOUSE_DOWN, B_MOUSE_BUTTON(16)) == B_SKIP_MESSAGE,
		"swipe press is not dispatched");
	check(send(filter, B_MOUSE_UP, 0) == B_SKIP_MESSAGE,
		"swipe release is not dispatched");
	check(waitFor(1), "next workspace: 1 -> 2");

	// At the end of the row it stays, as Ctrl+Alt+Right does.
	send(filter, B_MOUSE_DOWN, B_MOUSE_BUTTON(16));
	send(filter, B_MOUSE_UP, 0);
	snooze(500000);
	check(current_workspace() == 1, "end of the row: stays on 2");

	// Button 15 (previous).
	send(filter, B_MOUSE_DOWN, B_MOUSE_BUTTON(15));
	send(filter, B_MOUSE_UP, 0);
	check(waitFor(0), "previous workspace: 2 -> 1");

	// Ordinary mouse messages pass, untouched or without the swipe bits.
	uint32 after;
	check(send(filter, B_MOUSE_DOWN, B_PRIMARY_MOUSE_BUTTON, &after)
		== B_DISPATCH_MESSAGE && after == B_PRIMARY_MOUSE_BUTTON,
		"primary click is dispatched unchanged");
	check(send(filter, B_MOUSE_UP, 0, &after) == B_DISPATCH_MESSAGE
		&& after == 0, "primary release is dispatched");
	check(send(filter, B_MOUSE_MOVED,
			B_SECONDARY_MOUSE_BUTTON | B_MOUSE_BUTTON(16), &after)
		== B_DISPATCH_MESSAGE && after == B_SECONDARY_MOUSE_BUTTON,
		"moved message loses the swipe bit");
	snooze(300000);
	check(current_workspace() == 0, "moved message does not switch");

	activate_workspace(original);
	delete filter;
	unload_add_on(image);
	printf("%s\n", sFailures == 0 ? "ALL PASS" : "FAILED");
	return sFailures == 0 ? 0 : 1;
}
