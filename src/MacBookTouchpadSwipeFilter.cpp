// SPDX-License-Identifier: MIT
// Copyright 2026 rainygirl

//!	Switches workspaces on the MacBook7,1 touchpad's three-finger swipe.

#include <AppServerLink.h>
#include <InputServerFilter.h>
#include <InterfaceDefs.h>
#include <Message.h>
#include <ServerProtocol.h>

#include <new>

#include "WorkspaceSwipe.h"

class MacBookTouchpadSwipeFilter : public BInputServerFilter
{
public:
	virtual filter_result
	Filter(BMessage* message, BList* /*outList*/)
	{
		if (message->what != B_MOUSE_DOWN && message->what != B_MOUSE_UP
			&& message->what != B_MOUSE_MOVED)
			return B_DISPATCH_MESSAGE;
		int32 buttons;
		if (message->FindInt32("buttons", &buttons) != B_OK)
			return B_DISPATCH_MESSAGE;
		uint32_t value = (uint32)buttons;
		int step;
		WorkspaceSwipe::Action action = fSwipe.Filter(
			message->what != B_MOUSE_MOVED, value, step);
		if (step != 0)
			_Switch(step);
		if (action == WorkspaceSwipe::kSkip)
			return B_SKIP_MESSAGE;
		if (value != (uint32)buttons)
			message->ReplaceInt32("buttons", (int32)value);
		return B_DISPATCH_MESSAGE;
	}

private:
	// What Haiku's switch_workspace filter does for Ctrl+Alt+Left/Right.
	static void
	_Switch(int step)
	{
		BPrivate::AppServerLink link;
		link.StartMessage(AS_GET_WORKSPACE_LAYOUT);
		status_t status;
		int32 columns;
		int32 rows;
		if (link.FlushWithReply(status) != B_OK || status != B_OK)
			return;
		link.Read<int32>(&columns);
		link.Read<int32>(&rows);
		const int32 current = current_workspace();
		const int32 next = WorkspaceSwipe::Neighbour(current, columns, rows,
			step);
		if (next != current)
			activate_workspace(next);
	}

	WorkspaceSwipe fSwipe;
};


extern "C" BInputServerFilter*
instantiate_input_filter()
{
	return new(std::nothrow) MacBookTouchpadSwipeFilter();
}
