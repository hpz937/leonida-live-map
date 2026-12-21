#ifndef LEONIDA_LMAP_H
#define LEONIDA_LMAP_H

/* Map bridge: a mailbox the Linux map server (lmap/server.py) reads and writes through
 * /proc/<pid>/mem. It has its own mapping, made by inject.py, which also writes its address
 * into ControlBlock.lmap_box. Not in the control page: the menu's UI state fills 0x1000+ there.
 * The game side (lmap_tick, called once per frame from script_hook) publishes the player
 * position and runs the server's commands.
 *
 * Layout is shared with lmap/server.py: keep both in step. */

#include <stddef.h>
#include <stdint.h>

#include "types.h"

#define LMAP_MAILBOX_ADDRESS UINT64_C(0x2A0040000000) /* own 16 KiB mapping (inject.py LMAP_AT) */
#define LMAP_MAGIC UINT64_C(0x3147524250414d4c)                 /* "LMAPBRG1" */
#define LMAP_VERSION 3u /* 2: LMAP_OP_TELEPORT; heading field no longer written. 3: evt_kind (R1 + any D-pad) */

/* evt_kind: which R1 + D-pad combo was pressed (version 3+; version 2 only reports DOWN). */
enum {
	LMAP_EVT_DOWN = 0,  /* collect the pin you are next to */
	LMAP_EVT_UP = 1,    /* GPS to the nearest uncollected item */
	LMAP_EVT_RIGHT = 2, /* reported but unused: R1 + Right is the game's switch-character shortcut */
	LMAP_EVT_LEFT = 3,  /* mark this spot as one of your own map pins */
};

enum {
	LMAP_OP_NONE = 0,
	LMAP_OP_SET_WAYPOINT = 1, /* route the GPS to cmd_xyz */
	LMAP_OP_CLEAR_WAYPOINT = 2,
	LMAP_OP_TICKER = 3, /* only show cmd_text */
	LMAP_OP_TELEPORT = 4, /* teleport to cmd_xyz x, y; the trainer finds the ground (tp_start_street) */
};

typedef struct LmapBox {
	/* game -> server */
	uint64_t magic;      /* 0x00 LMAP_MAGIC once the bridge runs */
	uint32_t version;    /* 0x08 */
	uint32_t tick;       /* 0x0c +1 per frame: the server's heartbeat */
	float pos[3];        /* 0x10 player x, y, z */
	float heading;       /* 0x1c unused (0): the server reads the heading from the ped's matrix */
	uint32_t player_ok;  /* 0x20 */
	uint32_t reserved24; /* 0x24 */
	/* server -> game: write every field, then bump cmd_seq last */
	uint32_t cmd_seq;    /* 0x28 */
	uint32_t cmd_op;     /* 0x2c LMAP_OP_* */
	float cmd_xyz[3];    /* 0x30 */
	uint32_t cmd_has_z;  /* 0x3c 0: use the player's z */
	/* game -> server */
	uint32_t ack_seq;    /* 0x40 = cmd_seq once the command ran */
	int32_t ack_result;  /* 0x44 1 ok, 0 failed, 2 teleport already running */
	uint32_t evt_seq;    /* 0x48 +1 per R1 + D-pad press */
	float evt_xyz[3];    /* 0x4c player position at that press */
	uint32_t evt_kind;   /* 0x58 LMAP_EVT_*: written before evt_seq */
	uint8_t reserved5c[0x100 - 0x5c];
	char cmd_text[0x100]; /* 0x100 optional ticker text shown after the command, NUL-terminated */
} LmapBox;

_Static_assert(offsetof(LmapBox, tick) == 0x0c, "lmap tick");
_Static_assert(offsetof(LmapBox, pos) == 0x10, "lmap pos");
_Static_assert(offsetof(LmapBox, player_ok) == 0x20, "lmap player_ok");
_Static_assert(offsetof(LmapBox, cmd_seq) == 0x28, "lmap cmd_seq");
_Static_assert(offsetof(LmapBox, cmd_xyz) == 0x30, "lmap cmd_xyz");
_Static_assert(offsetof(LmapBox, ack_seq) == 0x40, "lmap ack_seq");
_Static_assert(offsetof(LmapBox, evt_seq) == 0x48, "lmap evt_seq");
_Static_assert(offsetof(LmapBox, evt_kind) == 0x58, "lmap evt_kind");
_Static_assert(offsetof(LmapBox, cmd_text) == 0x100, "lmap text");
_Static_assert(sizeof(LmapBox) == 0x200, "lmap size");

void lmap_tick(void);
/* Water surface height at (x, y) from the game's water map, if (x, y) is over water: 1 and *z set,
   else 0. Used by tp_update so a teleport onto water lands on the surface, not the sea floor. */
int lmap_water_z(float x, float y, float* z);

#endif
