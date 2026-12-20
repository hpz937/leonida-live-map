/* Map bridge for the LeonidasMap-compatible server (lmap/server.py). See lmap.h.
 *
 * Runs once per frame from script_hook, on the game's script thread, so it may call
 * natives and the waypoint functions the same way combat.c's Quick GPS does. */

#include "lmap.h"

#include "globals.h"
#include "natives.h"
#include "offsets.h"
#include "runtime.h"
#include "types.h"

#define LMAP_PAD_DPAD_UP 0x0010u
#define LMAP_PAD_DPAD_RIGHT 0x0020u
#define LMAP_PAD_DPAD_DOWN 0x0040u
#define LMAP_PAD_DPAD_LEFT 0x0080u
#define LMAP_PAD_R1 0x0800u

typedef float lmap_v4f __attribute__((__vector_size__(16)));

static uint32_t g_lmapSeen;    /* last cmd_seq handled */
static uint32_t g_lmapPrevPad; /* for the R1 + D-pad edges */
static uint32_t g_lmapTick;
static char g_lmapText[4][0x100]; /* ticker texts stay valid for a few frames */
static uint32_t g_lmapTextIdx;

static inline bool lmap_valid_ptr(uintptr_t p)
{
	return p >= UINT64_C(0x10000) && p <= UINT64_C(0x7fffffffffff);
}

/* Same as combat.c cb_entity_pos: sector (int16 * 32) plus the matrix translation. */
static inline void lmap_entity_pos(const uint8_t* ent, float out[3])
{
	const float* m = (const float*)(ent + 0x40);
	out[0] = (float)(*(const int16_t*)(ent + 0x7c)) * 32.0f + m[12];
	out[1] = (float)(*(const int16_t*)(ent + 0x7e)) * 32.0f + m[13];
	out[2] = m[14];
}

static inline bool lmap_finite(float v)
{
	return v > -100000.0f && v < 100000.0f; /* also false for NaN */
}

static void lmap_ticker(const volatile char* src)
{
	if (!src[0]) return;
	uintptr_t hud = *(const volatile uintptr_t*)(uintptr_t)GAME_HUD_OBJECT;
	if (!lmap_valid_ptr(hud) || !*(const volatile uint8_t*)(uintptr_t)GAME_HUD_READY) return;
	char* dst = g_lmapText[g_lmapTextIdx++ & 3];
	size_t i = 0;
	for (; i < sizeof g_lmapText[0] - 1 && src[i]; ++i) {
		char c = src[i];
		dst[i] = (c == '~') ? '-' : c; /* no game formatting codes from the network */
	}
	dst[i] = 0;
	((void (*)(uintptr_t, const char*))(uintptr_t)GAME_TICKER_TEXT)(hud, dst);
}

static bool lmap_set_waypoint(float x, float y, float z)
{
	typedef void (*LockFn)(void*);
	typedef void (*SetWpFn)(void*, const void*, lmap_v4f, float);
	if (!lmap_finite(x) || !lmap_finite(y) || !lmap_finite(z)) return false;
	void* wp_mgr = *(void* const volatile*)(uintptr_t)GAME_WAYPOINT_MGR;
	if (!lmap_valid_ptr((uintptr_t)wp_mgr)) return false;
	((LockFn)(uintptr_t)GAME_LOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	*(volatile uint8_t*)(uintptr_t)GAME_MAP_SCRIPT_FLAG = 1u;
	lmap_v4f xy = {x, y, 0.0f, 0.0f};
	((SetWpFn)(uintptr_t)GAME_SET_NEW_WAYPOINT_DIRECT)(wp_mgr, NULL, xy, z);
	((LockFn)(uintptr_t)GAME_UNLOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	return true;
}

static bool lmap_clear_waypoint(void)
{
	typedef void (*LockFn)(void*);
	typedef void (*ClearWpFn)(void*, int, int, int);
	void* wp_mgr = *(void* const volatile*)(uintptr_t)GAME_WAYPOINT_MGR;
	if (!lmap_valid_ptr((uintptr_t)wp_mgr)) return false;
	((LockFn)(uintptr_t)GAME_LOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	*(volatile uint8_t*)(uintptr_t)GAME_MAP_SCRIPT_FLAG = 1u;
	((ClearWpFn)(uintptr_t)GAME_CLEAR_WAYPOINT_DIRECT)(wp_mgr, 0, 0, 0);
	((LockFn)(uintptr_t)GAME_UNLOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	return true;
}

/* Teleport to a map point, like the trainer's own "teleport to waypoint" (teleport.c case 11):
 * tp_start_street probes the ground over several frames (tp_update, in teleport_tick), takes a
 * vehicle along, and falls back to the old position if no ground is found.
 * Returns 1 started, 0 failed, 2 a teleport or seat warp is still running. */
static int lmap_teleport(float x, float y)
{
	if (!lmap_finite(x) || !lmap_finite(y)) return 0;
	if (g_tp.active || g_warp.active) return 2;
	NativeResult me = nat_result(NATIVE_PLAYER_PED_ID, 0, 0);
	if (!(me.slot[0] | me.slot[1])) return 0;
	tp_start_street(x, y);
	return g_tp.active ? 1 : 0;
}

__attribute__((noinline)) void lmap_tick(void)
{
	/* Only run when the loader mapped the mailbox: an older inject.py leaves lmap_box at 0. */
	if (!g_args || g_args->lmap_box != LMAP_MAILBOX_ADDRESS) return;
	volatile LmapBox* box = (volatile LmapBox*)(uintptr_t)LMAP_MAILBOX_ADDRESS;

	/* 1. Player position and heading. */
	uintptr_t ped = *(const volatile uintptr_t*)(uintptr_t)GAME_LOCAL_PED_POINTER;
	float pos[3] = {0.0f, 0.0f, 0.0f};
	bool ok = false;
	if (lmap_valid_ptr(ped)) {
		lmap_entity_pos((const uint8_t*)ped, pos);
		ok = lmap_finite(pos[0]) && lmap_finite(pos[1]) && lmap_finite(pos[2]);
	}
	if (ok) {
		box->pos[0] = pos[0];
		box->pos[1] = pos[1];
		box->pos[2] = pos[2];
		/* GET_ENTITY_HEADING(PLAYER_PED_ID()) gave a constant here in game (2026-12-19), so the
		 * server computes the heading from the ped's forward vector instead. */
		box->heading = 0.0f;
	}
	box->player_ok = ok ? 1u : 0u;

	/* 2. R1 + D-pad combos (edge), outside the menu and the game's own UI: the server acts on them
	 *    (down: collect the pin here, up: GPS to the nearest uncollected item, right: next pin,
	 *    left: mark this spot). One per frame; the first direction found wins. */
	static const uint32_t dirs[4] = {LMAP_PAD_DPAD_DOWN, LMAP_PAD_DPAD_UP, LMAP_PAD_DPAD_RIGHT, LMAP_PAD_DPAD_LEFT};
	uint32_t pad = g_args->pad_status;
	uint32_t prev = g_lmapPrevPad;
	g_lmapPrevPad = pad;
	for (uint32_t k = 0; k < 4; ++k) {
		uint32_t want = LMAP_PAD_R1 | dirs[k];
		if ((pad & want) != want || (prev & want) == want) continue;
		if (ok && !g_open && !g_ui_active) {
			box->evt_xyz[0] = pos[0];
			box->evt_xyz[1] = pos[1];
			box->evt_xyz[2] = pos[2];
			box->evt_kind = k;
			__atomic_signal_fence(__ATOMIC_SEQ_CST);
			box->evt_seq = box->evt_seq + 1u;
		}
		break;
	}

	/* 3. One command per frame from the server. */
	uint32_t seq = box->cmd_seq;
	if (box->magic == LMAP_MAGIC && seq != g_lmapSeen) {
		__atomic_signal_fence(__ATOMIC_SEQ_CST);
		g_lmapSeen = seq;
		uint32_t op = box->cmd_op;
		float x = box->cmd_xyz[0], y = box->cmd_xyz[1];
		float z = box->cmd_has_z ? box->cmd_xyz[2] : pos[2];
		bool done = false;
		int result = -1; /* set by commands that report more than ok / failed */
		switch (op) {
		case LMAP_OP_SET_WAYPOINT:
			done = lmap_set_waypoint(x, y, z);
			break;
		case LMAP_OP_CLEAR_WAYPOINT:
			done = lmap_clear_waypoint();
			break;
		case LMAP_OP_TICKER:
			done = true;
			break;
		case LMAP_OP_TELEPORT:
			result = lmap_teleport(x, y);
			done = result == 1;
			break;
		default:
			break;
		}
		if (done) lmap_ticker(box->cmd_text);
		box->ack_result = result >= 0 ? result : (done ? 1 : 0);
		__atomic_signal_fence(__ATOMIC_SEQ_CST);
		box->ack_seq = seq;
	}

	/* 4. Heartbeat last: the server treats the bridge as alive while tick moves. */
	box->version = LMAP_VERSION;
	if (box->magic != LMAP_MAGIC) {
		g_lmapSeen = box->cmd_seq; /* ignore anything written before the bridge came up */
		box->magic = LMAP_MAGIC;
	}
	box->tick = ++g_lmapTick;
}

/* The game's water map, as bc-trainer's flood feature reads it (hook_world.inc): a pointer to the quad
   array, the quad count at +8, and 60 x 68 cells of 512 units at +0x138, each naming a run of quads.
   A quad is an axis-aligned rectangle (int16 x1, y1, x2, y2) with its surface height at +0x18. */
typedef struct __attribute__((packed)) LmapWaterCell {
	float min_height, max_height;
	int16_t count, first;
} LmapWaterCell;
typedef struct __attribute__((packed)) LmapWaterQuad {
	int16_t x1, y1, x2, y2;
	uint8_t gap[16];
	float height;
	uint8_t flags;
	uint8_t tail[11];
} LmapWaterQuad;
_Static_assert(sizeof(LmapWaterQuad) == 0x28 && offsetof(LmapWaterQuad, height) == 0x18, "water quad layout");

int lmap_water_z(float x, float y, float* z)
{
	if (!lmap_finite(x) || !lmap_finite(y)) return 0;
	const uint8_t* grid = *(const uint8_t* const volatile*)(uintptr_t)GAME_WATER_GRID;
	if (!grid) return 0;
	const LmapWaterQuad* quads = *(const LmapWaterQuad* const*)grid;
	int nquads = *(const int16_t*)(grid + 8);
	if (!quads || nquads <= 0) return 0;
	float fx = (x + 19456.0f) / 512.0f, fy = (y + 17408.0f) / 512.0f;   /* cell origin -0x4c00, -0x4400 */
	if (!(fx >= 0.0f && fx < 60.0f && fy >= 0.0f && fy < 68.0f)) return 0;
	const LmapWaterCell* cell = (const LmapWaterCell*)(grid + 0x138) + (int)fx * 68 + (int)fy;
	int first = cell->first, end = first + cell->count;
	if (first < 0 || cell->count <= 0 || end > nquads) return 0;
	int found = 0;
	float best = -1.0e9f;
	for (int i = first; i < end; ++i) {
		const LmapWaterQuad* q = &quads[i];
		if (x < (float)q->x1 || x > (float)q->x2 || y < (float)q->y1 || y > (float)q->y2) continue;
		if (!lmap_finite(q->height) || q->height < -100.0f || q->height > 1000.0f) continue;
		if (q->height > best) best = q->height;
		found = 1;
	}
	if (found) *z = best;
	return found;
}
