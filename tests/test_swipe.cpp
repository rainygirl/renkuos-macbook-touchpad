// SPDX-License-Identifier: MIT
// Three-finger swipe: synthetic Wellspring packets through the driver's
// gesture logic, then through a model of the rest of the path (the HID
// button fields, MouseInputDevice's down/up messages) into the input
// filter's logic. No recording of a real three-finger swipe exists yet: the
// packets are synthetic, built like the ones test_motion.cpp uses.
#include "../src/MacBookTouchpad.h"
#include "../src/WorkspaceSwipe.h"
#include <assert.h>
#include <stdio.h>
#include <vector>

typedef MacBookTouchpad Pad;

static const int64_t kPacket = 8000;	// the pad reports every 8ms

static void
put(uint8_t* p, int x)
{
	p[0] = x & 255;
	p[1] = (uint16_t)x >> 8;
}

static int
get(const uint8_t* p)
{
	return (int16_t)(p[0] | p[1] << 8);
}

// count contacts spread 300 units apart around (x, y), like a hand.
static std::vector<uint8_t>
hand(int x, int y, int count, bool button = false)
{
	std::vector<uint8_t> p(30 + count * 28);
	for (int i = 0; i < count; i++) {
		uint8_t* f = &p[30 + 28 * i];
		put(f, 1);
		put(f + 2, x + (i - count / 2) * 300);
		put(f + 4, y + (i % 2) * 100);
		put(f + 16, 100);
	}
	p[15] = button ? 1 : 0;
	return p;
}

// Feeds packets and keeps a clock. Collects what the driver reports.
struct Run {
	Pad pad;
	int64_t now = 1000000;
	uint8_t out[Pad::kReportSize];
	int previous = 0, next = 0;	// swipe presses seen
	int held = 0;				// consecutive reports with a swipe bit
	int maxHeld = 0;
	int pointer = 0, wheel = 0;	// any motion at all

	void
	feed(const std::vector<uint8_t>& p)
	{
		now += kPacket;
		assert(pad.Convert(p.data(), p.size(), out, now));
		assert((out[0] & ~7) == 0);
		if (out[0] & Pad::kButtonPreviousWorkspace)
			previous++;
		if (out[0] & Pad::kButtonNextWorkspace)
			next++;
		held = (out[0] & 6) ? held + 1 : 0;
		if (held > maxHeld)
			maxHeld = held;
		if (get(out + 1) || get(out + 3))
			pointer++;
		if (get(out + 5) || get(out + 7))
			wheel++;
	}

	// The pad sends two contact-free packets after every lift.
	void
	lift()
	{
		feed(hand(0, 0, 0));
		feed(hand(0, 0, 0));
	}

	// Moves a hand of count fingers from (x0, y) by (dx, dy) in steps.
	void
	swipe(int x0, int y, int dx, int dy, int count = 3, int steps = 25,
		bool button = false)
	{
		for (int i = 0; i <= steps; i++)
			feed(hand(x0 + dx * i / steps, y + dy * i / steps, count, button));
	}

	int swipes() const { return previous + next; }
};

int
main()
{
	{	// Fingers moving left: the next workspace, exactly once, held for a
		// single report, and no pointer or wheel motion at all.
		Run r;
		r.swipe(0, 0, -2000, 0);
		assert(r.next == 1 && r.previous == 0 && r.maxHeld == 1);
		assert(r.pointer == 0 && r.wheel == 0);
		r.lift();
		assert(r.next == 1 && r.out[0] == 0);
	}
	{	// Fingers moving right: the previous workspace.
		Run r;
		r.swipe(0, 0, 2000, 0);
		assert(r.previous == 1 && r.next == 0 && r.maxHeld == 1);
	}
	{	// swipe_direction reverse swaps them.
		Run r;
		r.pad.SetSwipe(true, true);
		r.swipe(0, 0, -2000, 0);
		assert(r.previous == 1 && r.next == 0);
		r.lift();
		r.now += 1000000;
		r.swipe(0, 0, 2000, 0);
		assert(r.previous == 1 && r.next == 1);
	}
	{	// three_finger_swipe off: three contacts only suspend motion, as
		// before this feature.
		Run r;
		r.pad.SetSwipe(false, false);
		r.swipe(0, 0, -4000, 0);
		r.swipe(0, 0, 4000, 0);
		assert(r.swipes() == 0 && r.pointer == 0 && r.wheel == 0);
	}
	{	// The threshold: just short does nothing, just past it fires.
		Run shortRun;
		shortRun.swipe(0, 0, -(Pad::kSwipeDistance - 1), 0);
		assert(shortRun.swipes() == 0);
		Run longRun;
		longRun.swipe(0, 0, -Pad::kSwipeDistance, 0);
		assert(longRun.swipes() == 1);
	}
	{	// Only a clearly horizontal swipe: vertical and diagonal three-finger
		// movements never switch, however far they go.
		Run r;
		r.swipe(0, 0, 0, 3000);
		r.lift();
		r.now += 1000000;
		r.swipe(0, 0, -2000, 1200);
		r.lift();
		r.now += 1000000;
		r.swipe(0, 0, 2000, -1100);
		assert(r.swipes() == 0);
		// Exactly at the ratio it is horizontal enough.
		r.lift();
		r.now += 1000000;
		r.swipe(0, 0, 2000, -1000);
		assert(r.swipes() == 1);
	}
	{	// One long swipe, or one that turns back, fires once: a new switch
		// needs every finger off the pad.
		Run r;
		r.swipe(0, 0, -5000, 0, 3, 100);
		r.swipe(-5000, 0, 5000, 0, 3, 100);
		r.swipe(0, 0, -5000, 0, 3, 100);
		assert(r.swipes() == 1);
		// Dropping to two fingers and back is still the same touch.
		r.swipe(-5000, 0, 0, 0, 2, 5);
		r.swipe(-5000, 0, 5000, 0, 3, 50);
		assert(r.swipes() == 1);
	}
	{	// The cooldown: a hand that bounces off the pad and lands again within
		// kSwipeCooldown cannot switch twice; after it, the next swipe does.
		Run r;
		r.swipe(0, 0, -2000, 0, 3, 10);
		assert(r.swipes() == 1);
		r.lift();
		r.swipe(0, 0, -2000, 0, 3, 10);	// 13 packets later: ~104ms
		assert(r.swipes() == 1);
		r.lift();
		r.now += Pad::kSwipeCooldown;
		r.swipe(0, 0, -2000, 0, 3, 10);
		assert(r.swipes() == 2 && r.next == 2);
	}
	{	// A finger landing or lifting moves the average, not the hand: it
		// must not count as travel. Three fingers, a fourth lands far left,
		// then it lifts again.
		Run r;
		r.feed(hand(2000, 0, 3));
		std::vector<uint8_t> p = hand(2000, 0, 4);
		put(p.data() + 30 + 3 * 28 + 2, -4000);
		r.feed(p);
		r.feed(p);
		r.feed(hand(2000, 0, 3));
		r.feed(hand(2000, 0, 3));
		assert(r.swipes() == 0);
		// And four fingers swipe like three.
		r.swipe(2000, 0, -2000, 0, 4);
		assert(r.next == 1);
	}
	{	// A jump re-anchors rather than counting as a swipe.
		Run r;
		r.feed(hand(0, 0, 3));
		r.feed(hand(-Pad::kSwipeJump - 500, 0, 3));
		r.feed(hand(-Pad::kSwipeJump - 500, 0, 3));
		assert(r.swipes() == 0);
		// A contact replacement marker re-anchors too.
		r.feed(hand(0, 0, 3));
		std::vector<uint8_t> p = hand(-1000, 0, 3);
		put(p.data() + 30, 0);
		r.feed(p);
		r.feed(hand(-1300, 0, 3));
		assert(r.swipes() == 0);
	}
	{	// Fingers landing one at a time: pointer, then scroll, then a swipe.
		// The swipe still fires once.
		Run r;
		r.swipe(0, 0, 400, 0, 1, 10);
		r.swipe(400, 0, 0, 600, 2, 10);
		assert(r.pointer > 0 && r.wheel > 0);
		r.swipe(400, 600, -2000, 0, 3);
		assert(r.swipes() == 1);
	}
	{	// The physical button held: never a swipe.
		Run r;
		r.swipe(0, 0, -3000, 0, 3, 25, true);
		assert(r.swipes() == 0);
		assert(r.out[0] == Pad::kButtonPhysical);
	}
	{	// Two-finger horizontal movement scrolls, one finger moves the
		// pointer: neither ever switches.
		Run r;
		r.swipe(0, 0, -3000, 0, 2);
		assert(r.wheel > 0 && r.swipes() == 0);
		r.lift();
		r.swipe(0, 0, -3000, 0, 1);
		assert(r.pointer > 0 && r.swipes() == 0);
	}
	{	// Lifting right after the press: the lift packet releases it, and a
		// three-finger touch is never a tap.
		Run r;
		r.swipe(0, 0, -Pad::kSwipeDistance, 0, 3, 3);
		assert(r.next == 1 && (r.out[0] & Pad::kButtonNextWorkspace));
		r.lift();
		assert(r.out[0] == 0 && r.maxHeld == 1);
		Run tap;
		for (int i = 0; i < 6; i++)
			tap.feed(hand(500, 500, 3));
		tap.lift();
		assert(tap.out[0] == 0 && tap.swipes() == 0);
	}

	// The input filter's half.
	WorkspaceSwipe::Action action;
	{
		WorkspaceSwipe f;
		uint32_t b;
		int step;
		b = 0;
		assert(f.Filter(false, b, step) == WorkspaceSwipe::kDispatch);
		b = WorkspaceSwipe::kNext;
		action = f.Filter(true, b, step);
		assert(action == WorkspaceSwipe::kSkip && step == 1 && b == 0);
		b = 0;
		action = f.Filter(true, b, step);
		assert(action == WorkspaceSwipe::kSkip && step == 0);
		b = WorkspaceSwipe::kPrevious;
		action = f.Filter(true, b, step);
		assert(action == WorkspaceSwipe::kSkip && step == -1);
		b = 0;
		assert(f.Filter(true, b, step) == WorkspaceSwipe::kSkip && step == 0);
		// Ordinary clicks pass untouched.
		b = 1;
		assert(f.Filter(true, b, step) == WorkspaceSwipe::kDispatch);
		assert(b == 1 && step == 0);
		b = 0;
		assert(f.Filter(true, b, step) == WorkspaceSwipe::kDispatch);
		// A swipe bit never reaches an application in a moved message.
		b = 2 | WorkspaceSwipe::kNext;
		assert(f.Filter(false, b, step) == WorkspaceSwipe::kDispatch);
		assert(b == 2 && step == 0);
	}
	// The same grid moves as Ctrl+Alt+Left/Right.
	assert(WorkspaceSwipe::Neighbour(0, 2, 2, 1) == 1);
	assert(WorkspaceSwipe::Neighbour(1, 2, 2, 1) == 1);
	assert(WorkspaceSwipe::Neighbour(1, 2, 2, -1) == 0);
	assert(WorkspaceSwipe::Neighbour(0, 2, 2, -1) == 0);
	assert(WorkspaceSwipe::Neighbour(2, 2, 2, 1) == 3);
	assert(WorkspaceSwipe::Neighbour(3, 2, 2, -1) == 2);
	assert(WorkspaceSwipe::Neighbour(4, 8, 1, 1) == 5);
	assert(WorkspaceSwipe::Neighbour(7, 8, 1, 1) == 7);
	assert(WorkspaceSwipe::Neighbour(0, 1, 1, 1) == 0);
	assert(WorkspaceSwipe::Neighbour(5, 2, 2, 1) == 5);
	assert(WorkspaceSwipe::Neighbour(0, 0, 0, 1) == 0);

	{	// End to end: driver report -> HID buttons 1/15/16 (bits 0-2, as the
		// descriptor lays them out) -> MouseInputDevice down/up -> filter.
		Run r;
		WorkspaceSwipe f;
		int workspace = 0, applicationEvents = 0, mouseDowns = 0;
		uint32_t last = 0;
		auto deliver = [&]() {
			uint32_t buttons = (r.out[0] & 1) | ((r.out[0] >> 1) & 1) << 14
				| ((r.out[0] >> 2) & 1) << 15;
			if (buttons == last)
				return;
			if (buttons & ~last)
				mouseDowns++;
			last = buttons;
			int step;
			uint32_t b = buttons;
			if (f.Filter(true, b, step) == WorkspaceSwipe::kDispatch)
				applicationEvents++;
			workspace = WorkspaceSwipe::Neighbour(workspace, 4, 1, step);
		};
		for (int round = 0; round < 3; round++) {
			for (int i = 0; i <= 25; i++) {
				r.feed(hand(-2000 * i / 25, 0, 3));
				deliver();
			}
			r.feed(hand(0, 0, 0));
			deliver();
			r.feed(hand(0, 0, 0));
			deliver();
			r.now += Pad::kSwipeCooldown;
		}
		assert(workspace == 3 && mouseDowns == 3 && applicationEvents == 0);
		for (int i = 0; i <= 25; i++) {
			r.feed(hand(2000 * i / 25, 0, 3));
			deliver();
		}
		assert(workspace == 2 && applicationEvents == 0);
		r.lift();
		deliver();
		// A tap still reaches applications: press and release.
		for (int i = 0; i < 6; i++) {
			r.feed(hand(500, 500, 1));
			deliver();
		}
		r.feed(hand(0, 0, 0));
		deliver();
		r.feed(hand(0, 0, 0));
		deliver();
		assert(applicationEvents == 2 && workspace == 2);
	}
	puts("PASS: three-finger swipe direction, reverse, off, threshold, horizontal "
		 "ratio, once per touch, cooldown, contact changes, jumps, button, "
		 "two-finger and pointer unchanged, filter, workspace grid, end to end");
}
