#ifndef LEONIDA_VISUAL_SITES_H
#define LEONIDA_VISUAL_SITES_H

#include <stdint.h>

/*
 * The VI-Patch / EizoVoid (PPSA38500.xml, GTA VI 01.002.001) post-effect & system
 * patches this menu offers as live toggles.  The eboot bytes themselves live in
 * visual.c; this header is the single source of truth for *where* they are, shared
 * by the menu (src/visual.c) and the loader (LeonidaLoader/source/main.c), which
 * makes the containing pages writable before the menu starts.
 *
 * `offset` is the eboot image offset (vaddr = runtime - 0x400000); the game runtime
 * address is g_args->game_base + offset (game_base == 0x400000, no ASLR).
 */

enum {
	VIS_NO_VIGNETTE,
	VIS_NO_DARK_EDGES,
	VIS_NO_DEPTH_OF_FIELD,
	VIS_NO_LENS_FLARE,
	VIS_NO_MOTION_BLUR,
	VIS_NO_CAM_SHAKE,
	VIS_UNCENSORED,
	VIS_CLOSE_GAME_FIX,
	VIS_PATCH_COUNT
};

/* How the site's bytes may be replaced while the game keeps running.  Every plan
   ensures that an in-flight instruction fetch decodes to a coherent instruction. */
enum {
	VIS_PLAN_JCC_LO,     /* 6-byte `jne rel32` -> `jmp rel32` + nop, opcode pair straddles a word */
	VIS_PLAN_JCC_HI,     /* same, but opcode pair + rel low byte fit one aligned 8-byte word */
	VIS_PLAN_DESC,       /* rip-relative disp32: rewrite its bytes from the highest address down */
	VIS_PLAN_BYTE,       /* one byte */
	VIS_PLAN_FLARE,      /* 23-byte block: park a rel8 jump at the entry, rewrite the dead body */
	VIS_PLAN_IMM32,      /* 4-byte immediate/instruction whose address is 4-byte aligned: one store */
	VIS_PLAN_IMM32_LO,   /* 4-byte immediate at offset 2 of its word: two 2-byte halves */
	VIS_PLAN_PARK5,      /* 5-byte instruction block: park `eb 03` (`jmp +3`), rewrite [2..4], commit [0..1] */
	VIS_PLAN_PARK6,      /* 6-byte instruction block: park `eb 04` (`jmp +4`), rewrite [2..5], commit [0..1] */
	VIS_PLAN_PARK8,      /* 8-byte instruction block: park `eb 06` (`jmp +6`), rewrite [2..7], commit [0..1] */
};

typedef struct VisualSite {
	uint32_t offset; /* eboot vaddr of the first patched byte */
	uint8_t size;    /* bytes covered by the patch */
	uint8_t patch;   /* VIS_* */
	uint8_t plan;    /* VIS_PLAN_* */
} VisualSite;

#define VISUAL_SITE_COUNT 18
#define VISUAL_PAGE_SIZE 0x4000u /* every site lives in one of the eboot's 16 KiB text pages */

/* ControlBlock.visual_magic: written by the loader once all visual_sites[] pages are RWX. */
#define LEONIDA_VISUAL_MAGIC UINT32_C(0x56495332) /* "VIS2" */

static const VisualSite visual_sites[VISUAL_SITE_COUNT] = {
	{0x00a722af, 6,  VIS_NO_VIGNETTE,       VIS_PLAN_JCC_LO},
	{0x00a724cd, 6,  VIS_NO_VIGNETTE,       VIS_PLAN_JCC_HI},
	{0x064b7466, 8,  VIS_NO_DARK_EDGES,     VIS_PLAN_DESC},
	{0x064b7481, 8,  VIS_NO_DARK_EDGES,     VIS_PLAN_DESC},
	{0x064b748f, 9,  VIS_NO_DARK_EDGES,     VIS_PLAN_DESC},
	{0x064b754b, 8,  VIS_NO_DARK_EDGES,     VIS_PLAN_DESC},
	{0x064b7559, 9,  VIS_NO_DARK_EDGES,     VIS_PLAN_DESC},
	{0x040252bb, 1,  VIS_NO_DEPTH_OF_FIELD, VIS_PLAN_BYTE},
	{0x00a727e9, 23, VIS_NO_LENS_FLARE,     VIS_PLAN_FLARE},
	{0x00a72ff4, 4,  VIS_NO_LENS_FLARE,     VIS_PLAN_IMM32},
	{0x00a7300e, 4,  VIS_NO_LENS_FLARE,     VIS_PLAN_IMM32_LO},
	/* VI-Patch No Motion Blur (0x03cec0ef / 0x03cec232, non-conflicting with gtavi_fps.elf) */
	{0x038ec0ef, 5,  VIS_NO_MOTION_BLUR,    VIS_PLAN_PARK5},
	{0x038ec232, 5,  VIS_NO_MOTION_BLUR,    VIS_PLAN_PARK5},
	/* VI-Patch No Camera Shake (0x012c6c40, 0x04a7bfa1, 0x04a7c614) */
	{0x00ec6c40, 4,  VIS_NO_CAM_SHAKE,      VIS_PLAN_IMM32},
	{0x0467bfa1, 6,  VIS_NO_CAM_SHAKE,      VIS_PLAN_PARK6},
	{0x0467c614, 5,  VIS_NO_CAM_SHAKE,      VIS_PLAN_PARK5},
	/* VI-Patch Uncensored AU/NZ uncut restoration (0x0887b8a4) */
	{0x0847b8a4, 8,  VIS_UNCENSORED,        VIS_PLAN_PARK8},
	/* EizoVoid Close Game CE-108255-1 hang fix (0x069743b2) */
	{0x065743b2, 1,  VIS_CLOSE_GAME_FIX,    VIS_PLAN_BYTE},
};
_Static_assert(sizeof visual_sites / sizeof visual_sites[0] == VISUAL_SITE_COUNT, "site count");

#endif
