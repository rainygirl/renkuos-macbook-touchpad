// SPDX-License-Identifier: MIT
// Copyright 2026 rainygirl
#ifndef WORKSPACE_SWIPE_H
#define WORKSPACE_SWIPE_H

#include <stdint.h>

// The userland half of the three-finger swipe, kept free of Haiku headers so
// the host tests compile it as it is. The usb_hid driver presses mouse button
// 15 (previous workspace) or 16 (next) for a single report; MouseInputDevice
// turns that into a B_MOUSE_DOWN and a B_MOUSE_UP. This takes both away from
// applications and says which way to switch.
class WorkspaceSwipe
{
public:
	enum {
		kPrevious = 1u << 14,	// B_MOUSE_BUTTON(15)
		kNext = 1u << 15,		// B_MOUSE_BUTTON(16)
		kMask = kPrevious | kNext
	};

	enum Action { kDispatch, kSkip };

	WorkspaceSwipe() : fLastButtons(0) {}

	// buttons is the message's "buttons" field and may be rewritten without
	// the swipe buttons. down/up: a B_MOUSE_DOWN/B_MOUSE_UP (else a
	// B_MOUSE_MOVED). step is set to -1 or 1 when a swipe button was pressed,
	// 0 otherwise.
	Action
	Filter(bool downOrUp, uint32_t& buttons, int& step)
	{
		const uint32_t raw = buttons;
		const uint32_t pressed = raw & ~fLastButtons;
		const uint32_t others = fLastButtons & ~(uint32_t)kMask;
		fLastButtons = raw;
		step = 0;
		buttons = raw & ~(uint32_t)kMask;
		if (!downOrUp)
			return kDispatch;
		if ((pressed & kNext) != 0)
			step = 1;
		else if ((pressed & kPrevious) != 0)
			step = -1;
		// Only the swipe buttons changed: nothing an application should see.
		return buttons == others ? kSkip : kDispatch;
	}

	// The workspace the standard Ctrl+Alt+Left/Right shortcut would pick:
	// the neighbour in the same row of the workspace grid, staying put at
	// either end of the row.
	static int32_t
	Neighbour(int32_t current, int32_t columns, int32_t rows, int step)
	{
		if (columns < 1 || rows < 1 || current < 0
			|| current >= columns * rows)
			return current;
		int32_t column = current % columns + step;
		if (column < 0)
			column = 0;
		else if (column >= columns)
			column = columns - 1;
		return current / columns * columns + column;
	}

private:
	uint32_t fLastButtons;
};

#endif
