#include "combat.h"

#include "combat_sites.h"
#include "globals.h"
#include "natives.h"
#include "offsets.h"
#include "runtime.h"
#include "scan.h"

typedef float cb_v4f __attribute__((__vector_size__(16)));

/*
 * Combat Menu (Page 45) & Character & Stats Menu (Page 46) for GTA VI
 * (PPSA38500 01.002.001).  Every native handler address, argument slot layout,
 * engine function prologue, and eboot patch site was verified against the live
 * PPSA38500 process on FW 13.60.
 */

#define CB_SOUND_OK     UINT32_C(0x45021b6f) /* select */
#define CB_SOUND_HEAL   UINT32_C(0x81d1c4a0) /* cheat_heal */
#define CB_SOUND_LAW    UINT32_C(0xd8599be1) /* cheat_law */
#define CB_SOUND_POWER  UINT32_C(0x43b53327) /* cheat_powerup */
#define CB_SOUND_DENIED UINT32_C(0xc9206cac) /* error */

/* Verified structure offsets (PPSA38500 01.002.001) */
#define CB_PED_HANDLE_OFF       0x9cu
#define CB_COMP_FLAGS16_OFF     0x10u
#define CB_COMP_RUN_SPEED_OFF   0x56b4u
#define CB_COMP_WANTED_OFF      0x5efcu
#define CB_HCOMP_CAP_OFF        0x4cu
#define CB_HCOMP_MAX_OFF        0x50u
#define CB_REL_CUR_OFF          0x17cu
#define CB_REL_MAX_OFF          0x188u
#define CB_REL_FLAG_A_OFF       0x190u
#define CB_REL_FLAG_B_OFF       0x191u

#define CB_PAD_L3               0x0002u
#define CB_PAD_R3               0x0004u
#define CB_PAD_DPAD_DOWN        0x0040u
#define CB_PAD_CROSS            0x4000u
#define CB_PAD_SQUARE           0x8000u

/* ---- Verified PPSA38500 01.002.001 patch bytes (relocated caves 0x08F6A100..0x08F6A7FF) ---- */

static const uint8_t cb_health_cave0[210] = {
	0x4c, 0x8b, 0x0d, 0xa9, 0x1b, 0xd7, 0x04, 0x4d, 0x85, 0xc9, 0x0f, 0x84, 0xbd, 0x00, 0x00, 0x00,
	0x4d, 0x8b, 0x41, 0x20, 0x4d, 0x85, 0xc0, 0x0f, 0x84, 0xb0, 0x00, 0x00, 0x00, 0x45, 0x8b, 0x80,
	0x1c, 0x02, 0x00, 0x00, 0x41, 0x81, 0xf8, 0xef, 0x49, 0x24, 0xae, 0x74, 0x0d, 0x41, 0x81, 0xf8,
	0x87, 0xb6, 0x72, 0xe4, 0x0f, 0x85, 0x93, 0x00, 0x00, 0x00, 0x41, 0x8b, 0x89, 0x9c, 0x00, 0x00,
	0x00, 0x89, 0xc8, 0x25, 0x00, 0x00, 0x3e, 0x00, 0x3d, 0x00, 0x00, 0x06, 0x00, 0x75, 0x7e, 0x48,
	0x8d, 0x15, 0x42, 0x5c, 0x80, 0x05, 0x8b, 0x42, 0x14, 0x85, 0xc0, 0x74, 0x70, 0x44, 0x0f, 0xb6,
	0x42, 0x4d, 0x41, 0x81, 0xf8, 0xff, 0x00, 0x00, 0x00, 0x74, 0x62, 0x81, 0xe1, 0xff, 0xff, 0x01,
	0x00, 0x0f, 0xaf, 0xc8, 0x44, 0x01, 0xc1, 0x48, 0x8b, 0x42, 0x20, 0x48, 0x85, 0xc0, 0x74, 0x4d,
	0x0f, 0xb7, 0x04, 0x48, 0x3d, 0xff, 0xff, 0x00, 0x00, 0x74, 0x42, 0x48, 0x8b, 0x52, 0x30, 0x48,
	0x85, 0xd2, 0x74, 0x39, 0x41, 0xc1, 0xe0, 0x04, 0x4a, 0x83, 0x7c, 0x02, 0x08, 0x00, 0x74, 0x2d,
	0x4a, 0x83, 0x3c, 0x02, 0x00, 0x74, 0x26, 0x4a, 0x0f, 0xaf, 0x44, 0x02, 0x08, 0x4a, 0x03, 0x04,
	0x02, 0x48, 0x85, 0xc0, 0x74, 0x17, 0x48, 0x8b, 0x40, 0x20, 0x48, 0x85, 0xc0, 0x74, 0x0e, 0x4c,
	0x3b, 0x0d, 0xea, 0x1a, 0xd7, 0x04, 0x75, 0x05, 0x48, 0x3b, 0x78, 0x68, 0xc3, 0x31, 0xc0, 0xff,
	0xc0, 0xc3,
};

static const uint8_t cb_health_cave1[79] = {
	0x9c, 0x50, 0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x8b, 0x47, 0x50, 0x85, 0xc0, 0x7e, 0x2d, 0x3d,
	0x00, 0x00, 0x80, 0x7f, 0x73, 0x26, 0x66, 0x0f, 0x7e, 0xc1, 0x81, 0xf9, 0x00, 0x00, 0x00, 0x80,
	0x76, 0x1a, 0x81, 0xe1, 0xff, 0xff, 0xff, 0x7f, 0x39, 0xc1, 0x73, 0x10, 0xe8, 0xef, 0xfe, 0xff,
	0xff, 0x75, 0x09, 0x41, 0x59, 0x41, 0x58, 0x5a, 0x59, 0x58, 0x9d, 0xc3, 0x41, 0x59, 0x41, 0x58,
	0x5a, 0x59, 0x58, 0x9d, 0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0xe9, 0x97, 0x12, 0x09, 0xf9,
};

static const uint8_t cb_health_cave2[69] = {
	0x9c, 0x50, 0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x8b, 0x47, 0x50, 0x85, 0xc0, 0x7e, 0x23, 0x3d,
	0x00, 0x00, 0x80, 0x7f, 0x73, 0x1c, 0x66, 0x0f, 0x7e, 0xc1, 0x85, 0xc9, 0x7e, 0x14, 0x39, 0xc1,
	0x73, 0x10, 0xe8, 0x99, 0xfe, 0xff, 0xff, 0x75, 0x09, 0x41, 0x59, 0x41, 0x58, 0x5a, 0x59, 0x58,
	0x9d, 0xc3, 0x41, 0x59, 0x41, 0x58, 0x5a, 0x59, 0x58, 0x9d, 0x55, 0x48, 0x89, 0xe5, 0x41, 0x56,
	0xe9, 0xd1, 0xfd, 0x08, 0xf9,
};

static const uint8_t cb_health_hook1_orig[6]  = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57};
static const uint8_t cb_health_hook1_patch[6] = {0xe9, 0x1b, 0xed, 0xf6, 0x06, 0x90};

static const uint8_t cb_health_hook2_orig[6]  = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x56};
static const uint8_t cb_health_hook2_patch[6] = {0xe9, 0xeb, 0x01, 0xf7, 0x06, 0x90};

static const uint8_t cb_stamina_cave[98] = {
	0x9c, 0x50, 0x52, 0x66, 0x0f, 0x7e, 0xc0, 0x3d, 0x00, 0x00, 0x00, 0x80, 0x76, 0x46, 0x3d, 0x00,
	0x00, 0x80, 0xff, 0x73, 0x3f, 0x48, 0x8b, 0x47, 0x08, 0x48, 0x83, 0xe0, 0xf0, 0x74, 0x35, 0x48,
	0x3b, 0x05, 0x6a, 0x15, 0xd7, 0x04, 0x75, 0x2c, 0x48, 0x8b, 0x50, 0x20, 0x48, 0x85, 0xd2, 0x74,
	0x23, 0x8b, 0x92, 0x1c, 0x02, 0x00, 0x00, 0x81, 0xfa, 0xef, 0x49, 0x24, 0xae, 0x74, 0x08, 0x81,
	0xfa, 0x87, 0xb6, 0x72, 0xe4, 0x75, 0x0d, 0x48, 0x3b, 0x05, 0x42, 0x15, 0xd7, 0x04, 0x75, 0x04,
	0x5a, 0x58, 0x9d, 0xc3, 0x5a, 0x58, 0x9d, 0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0xe9, 0xb4, 0x31,
	0xef, 0xf9,
};
static const uint8_t cb_stamina_hook_orig[6]  = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57};
static const uint8_t cb_stamina_hook_patch[6] = {0xe9, 0xeb, 0xcd, 0x10, 0x06, 0x90};

static const uint8_t cb_wanted_cave[257] = {
	0x9c, 0x50, 0x51, 0x52, 0x56, 0x57, 0x41, 0x50, 0x41, 0x51, 0x41, 0x52, 0x41, 0x53, 0x41, 0x83,
	0x7e, 0x5c, 0x00, 0x0f, 0x84, 0xce, 0x00, 0x00, 0x00, 0x4d, 0x85, 0xed, 0x0f, 0x84, 0xc5, 0x00,
	0x00, 0x00, 0x4c, 0x3b, 0x2d, 0x87, 0x16, 0xd7, 0x04, 0x0f, 0x85, 0xb8, 0x00, 0x00, 0x00, 0x41,
	0x80, 0x7d, 0x30, 0x03, 0x0f, 0x85, 0xad, 0x00, 0x00, 0x00, 0x49, 0x8b, 0x45, 0x20, 0x48, 0x85,
	0xc0, 0x0f, 0x84, 0xa0, 0x00, 0x00, 0x00, 0x8b, 0x80, 0x1c, 0x02, 0x00, 0x00, 0x3d, 0xef, 0x49,
	0x24, 0xae, 0x74, 0x0b, 0x3d, 0x87, 0xb6, 0x72, 0xe4, 0x0f, 0x85, 0x88, 0x00, 0x00, 0x00, 0x41,
	0x8b, 0xbd, 0x9c, 0x00, 0x00, 0x00, 0xe8, 0xe5, 0xc9, 0x6c, 0xf8, 0x48, 0x85, 0xc0, 0x74, 0x77,
	0x83, 0xb8, 0xfc, 0x5e, 0x00, 0x00, 0x00, 0x7e, 0x6e, 0x48, 0x8b, 0x50, 0x08, 0x48, 0x83, 0xe2,
	0xf0, 0x4c, 0x39, 0xea, 0x75, 0x61, 0x4c, 0x3b, 0x2d, 0x23, 0x16, 0xd7, 0x04, 0x75, 0x58, 0x48,
	0x89, 0xc7, 0xbe, 0x05, 0x00, 0x00, 0x00, 0x31, 0xd2, 0xe8, 0x22, 0xa3, 0xfe, 0xf9, 0x4c, 0x3b,
	0x2d, 0x0b, 0x16, 0xd7, 0x04, 0x75, 0x40, 0x41, 0x8b, 0xbd, 0x9c, 0x00, 0x00, 0x00, 0xe8, 0x9d,
	0xc9, 0x6c, 0xf8, 0x48, 0x85, 0xc0, 0x74, 0x2f, 0x48, 0x83, 0xb8, 0xf8, 0x5e, 0x00, 0x00, 0x00,
	0x75, 0x25, 0x48, 0x8b, 0x50, 0x08, 0x48, 0x83, 0xe2, 0xf0, 0x4c, 0x39, 0xea, 0x75, 0x18, 0x4c,
	0x3b, 0x2d, 0xda, 0x15, 0xd7, 0x04, 0x75, 0x0f, 0x4c, 0x89, 0xef, 0x4c, 0x89, 0xee, 0x31, 0xd2,
	0x31, 0xc9, 0xe8, 0x79, 0x7f, 0x5e, 0xfc, 0x41, 0x5b, 0x41, 0x5a, 0x41, 0x59, 0x41, 0x58, 0x5f,
	0x5e, 0x5a, 0x59, 0x58, 0x9d, 0x48, 0x8d, 0x3d, 0x34, 0x15, 0xd7, 0x04, 0xe9, 0xee, 0x98, 0x47,
	0xf9,
};
static const uint8_t cb_wanted_hook_orig[7]  = {0x48, 0x8d, 0x3d, 0x41, 0x7c, 0x8f, 0x0b};
static const uint8_t cb_wanted_hook_patch[7] = {0xe9, 0x13, 0x66, 0xb8, 0x06, 0x90, 0x90};

static const uint8_t cb_ammo_cave[229] = {
	0x51, 0x52, 0x31, 0xd2, 0x48, 0x8d, 0x05, 0xd4, 0xc6, 0x4b, 0xf9, 0x48, 0x39, 0x44, 0x24, 0x48,
	0x75, 0x0a, 0x4c, 0x89, 0xe0, 0xba, 0x01, 0x00, 0x00, 0x00, 0xeb, 0x2d, 0x83, 0xf9, 0x02, 0x0f,
	0x85, 0xb4, 0x00, 0x00, 0x00, 0x48, 0x8b, 0x83, 0x48, 0x03, 0x00, 0x00, 0x48, 0x85, 0xc0, 0x0f,
	0x84, 0xa4, 0x00, 0x00, 0x00, 0x48, 0x8b, 0x40, 0xf8, 0x48, 0x85, 0xc0, 0x0f, 0x84, 0x97, 0x00,
	0x00, 0x00, 0x48, 0x8b, 0x80, 0x38, 0x01, 0x00, 0x00, 0x48, 0x85, 0xc0, 0x0f, 0x84, 0x87, 0x00,
	0x00, 0x00, 0x48, 0x3b, 0x05, 0x57, 0x19, 0xd7, 0x04, 0x75, 0x7e, 0x80, 0x78, 0x30, 0x03, 0x75,
	0x78, 0x48, 0x8b, 0x40, 0x20, 0x48, 0x85, 0xc0, 0x74, 0x6f, 0x8b, 0x80, 0x1c, 0x02, 0x00, 0x00,
	0x3d, 0xef, 0x49, 0x24, 0xae, 0x74, 0x07, 0x3d, 0x87, 0xb6, 0x72, 0xe4, 0x75, 0x5b, 0xf6, 0x83,
	0xbb, 0x11, 0x00, 0x00, 0x02, 0x75, 0x10, 0x85, 0xd2, 0x74, 0x4e, 0x66, 0x83, 0xbb, 0x1a, 0x03,
	0x00, 0x00, 0x00, 0x7f, 0x3d, 0xeb, 0x42, 0x8b, 0x8b, 0x38, 0x03, 0x00, 0x00, 0x0f, 0xb7, 0x83,
	0x30, 0x03, 0x00, 0x00, 0x39, 0xc1, 0x73, 0x31, 0x48, 0x8b, 0x83, 0x28, 0x03, 0x00, 0x00, 0x48,
	0x85, 0xc0, 0x74, 0x25, 0x48, 0x8d, 0x0c, 0x89, 0x48, 0x8d, 0x04, 0x88, 0x83, 0x78, 0x10, 0x00,
	0x7e, 0x17, 0x85, 0xd2, 0x75, 0x0c, 0x8b, 0x48, 0x0c, 0x85, 0xc9, 0x7e, 0x0c, 0x39, 0x48, 0x10,
	0x7c, 0x07, 0x5a, 0x59, 0xe9, 0x27, 0xd9, 0x4b, 0xf9, 0x5a, 0x59, 0xb8, 0x00, 0x00, 0x00, 0x02,
	0xe9, 0x28, 0xd8, 0x4b, 0xf9,
};
static const uint8_t cb_ammo_hook_orig[5]  = {0xb8, 0x00, 0x00, 0x00, 0x02};
static const uint8_t cb_ammo_hook_patch[5] = {0xe9, 0xf3, 0x26, 0xb4, 0x06};

/* Relocated No Money Decrease & No Confiscation caves (0x08f6a400..0x08f6a49d) */
static const uint8_t cb_nomoney_cave1[54] = {
	0x48, 0x8d, 0x64, 0x24, 0x80, 0x9c, 0x52, 0x49, 0x8b, 0x55, 0x38, 0x48,
	0x85, 0xd2, 0x74, 0x0f, 0x81, 0x7a, 0x08, 0x83, 0x70, 0x40, 0x7c, 0x75,
	0x06, 0x49, 0x3b, 0x45, 0x18, 0x7e, 0x04, 0x49, 0x89, 0x45, 0x18, 0x5a,
	0x9d, 0x48, 0x8d, 0xa4, 0x24, 0x80, 0x00, 0x00, 0x00, 0x41, 0x8a, 0x4d,
	0x44, 0xe9, 0xd9, 0x70, 0x73, 0xf9,
};
static const uint8_t cb_noconfisc_cave[34] = {
	0x9c, 0x41, 0x81, 0xf8, 0x76, 0x8b, 0x98, 0x73, 0x75, 0x12, 0x50, 0x48,
	0x8b, 0x45, 0x00, 0x48, 0x81, 0x78, 0x08, 0x90, 0xa0, 0x2d, 0x02, 0x58,
	0x75, 0x02, 0x9d, 0xc3, 0x9d, 0xe9, 0x5e, 0x73, 0x73, 0xf9,
};
static const uint8_t cb_nomoney_cave2[45] = {
	0xc7, 0x04, 0x24, 0x00, 0x00, 0x00, 0x00, 0x9c, 0x41, 0x81, 0xf8, 0x9d,
	0xc3, 0xa6, 0x05, 0x75, 0x16, 0x50, 0x48, 0x8b, 0x45, 0x00, 0x48, 0x81,
	0x78, 0x08, 0x90, 0xa0, 0x2d, 0x02, 0x58, 0x75, 0x06, 0x9d, 0xe9, 0x8c,
	0x7e, 0x73, 0xf9, 0x9d, 0xe9, 0x81, 0x7e, 0x73, 0xf9,
};
static const uint8_t cb_nomoney_hook1_orig[8]  = {0x49, 0x89, 0x45, 0x18, 0x41, 0x8a, 0x4d, 0x44};
static const uint8_t cb_nomoney_hook1_patch[8] = {0xe9, 0xf4, 0x8e, 0x8c, 0x06, 0x90, 0x90, 0x90};
static const uint8_t cb_nomoney_hook2_orig[7]  = {0xc7, 0x04, 0x24, 0x00, 0x00, 0x00, 0x00};
static const uint8_t cb_nomoney_hook2_patch[7] = {0xe9, 0x54, 0x81, 0x8c, 0x06, 0x90, 0x90};
static const uint8_t cb_noconfisc_hook_orig[5]  = {0xe8, 0x9d, 0xf4, 0xff, 0xff};
static const uint8_t cb_noconfisc_hook_patch[5] = {0xe8, 0x1d, 0x81, 0x8c, 0x06};

/* Relocated 100% Dismemberment cave (0x08f6a4b0..0x08f6a4eb, NPC-only guard) */
static const uint8_t cb_dismem_cave[59] = {
	0x48, 0x8d, 0x64, 0x24, 0x80, 0x50, 0x48, 0x8b, 0x85, 0xb0, 0xfe, 0xff,
	0xff, 0x48, 0x85, 0xc0, 0x74, 0x13, 0x83, 0x78, 0x78, 0x00, 0x74, 0x0d,
	0xb8, 0x00, 0x00, 0x80, 0x3f, 0xc5, 0xf9, 0x6e, 0xc8, 0xc5, 0xfa, 0x5f,
	0xc1, 0x58, 0x48, 0x8d, 0xa4, 0x24, 0x80, 0x00, 0x00, 0x00, 0xc5, 0xf0,
	0x57, 0xc9, 0xc5, 0xf8, 0x2e, 0xc1, 0xe9, 0xef, 0x91, 0x18, 0xfc,
};
static const uint8_t cb_dismem_hook_a_orig[4]  = {0x48, 0x21, 0x4d, 0x80};
static const uint8_t cb_dismem_hook_a_patch[4] = {0x0f, 0x1f, 0x40, 0x00};
static const uint8_t cb_dismem_hook_b_orig[8]  = {0xc5, 0xf0, 0x57, 0xc9, 0xc5, 0xf8, 0x2e, 0xc1};
static const uint8_t cb_dismem_hook_b_patch[8] = {0xe9, 0xd9, 0x6d, 0xe7, 0x03, 0x90, 0x90, 0x90};

static const uint8_t cb_expl_dismem_orig[1]  = {0x73};
static const uint8_t cb_expl_dismem_patch[1] = {0xeb};

static const uint8_t cb_gore_bodies_orig[4]  = {0x10, 0x27, 0x00, 0x00};
static const uint8_t cb_gore_bodies_patch[4] = {0xff, 0xff, 0xff, 0x7f};

/* Relocated Infinite Focus caves (0x08f6a500..0x08f6a55c, LocalPed-only guard) */
static const uint8_t cb_focus_cave_a[38] = {
	0x48, 0x8b, 0x83, 0x18, 0x01, 0x00, 0x00, 0x48, 0x85, 0xc0, 0x74, 0x0e,
	0x48, 0x3b, 0x05, 0x9d, 0x17, 0xd7, 0x04, 0x75, 0x05, 0xe9, 0x7a, 0xe4,
	0xe9, 0xfc, 0x48, 0x8b, 0x43, 0x70, 0x48, 0x85, 0xc0, 0xe9, 0xd2, 0xe2,
	0xe9, 0xfc,
};
static const uint8_t cb_focus_cave_b[45] = {
	0xc5, 0xf8, 0x28, 0xc1, 0x48, 0x8b, 0xbb, 0x18, 0x01, 0x00, 0x00, 0x48,
	0x85, 0xff, 0x74, 0x15, 0x48, 0x3b, 0x3d, 0x69, 0x17, 0xd7, 0x04, 0x75,
	0x0c, 0xc5, 0xf9, 0x7e, 0xce, 0x85, 0xf6, 0x79, 0x04, 0xc5, 0xf8, 0x57,
	0xc0, 0x4c, 0x89, 0xff, 0xe9, 0x60, 0xd9, 0xe9, 0xfc,
};
static const uint8_t cb_focus_hook_a_orig[7]  = {0x48, 0x8b, 0x43, 0x70, 0x48, 0x85, 0xc0};
static const uint8_t cb_focus_hook_a_patch[7] = {0xe9, 0x0a, 0x1d, 0x16, 0x03, 0x90, 0x90};
static const uint8_t cb_focus_hook_b_orig[7]  = {0x4c, 0x89, 0xff, 0xc5, 0xf8, 0x28, 0xc1};
static const uint8_t cb_focus_hook_b_patch[7] = {0xe9, 0x75, 0x26, 0x16, 0x03, 0x90, 0x90};

typedef struct CombatBytes {
	const uint8_t* original;
	const uint8_t* patched;
} CombatBytes;

static const CombatBytes cb_bytes[COMBAT_SITE_COUNT] = {
	{NULL, cb_health_cave0},
	{NULL, cb_health_cave1},
	{NULL, cb_health_cave2},
	{cb_health_hook1_orig, cb_health_hook1_patch},
	{cb_health_hook2_orig, cb_health_hook2_patch},
	{NULL, cb_stamina_cave},
	{cb_stamina_hook_orig, cb_stamina_hook_patch},
	{NULL, cb_wanted_cave},
	{cb_wanted_hook_orig, cb_wanted_hook_patch},
	{NULL, cb_ammo_cave},
	{cb_ammo_hook_orig, cb_ammo_hook_patch},
	{NULL, cb_nomoney_cave1},
	{NULL, cb_noconfisc_cave},
	{NULL, cb_nomoney_cave2},
	{cb_nomoney_hook1_orig, cb_nomoney_hook1_patch},
	{cb_nomoney_hook2_orig, cb_nomoney_hook2_patch},
	{cb_noconfisc_hook_orig, cb_noconfisc_hook_patch},
	{NULL, cb_dismem_cave},
	{cb_dismem_hook_a_orig, cb_dismem_hook_a_patch},
	{cb_dismem_hook_b_orig, cb_dismem_hook_b_patch},
	{cb_expl_dismem_orig, cb_expl_dismem_patch},
	{cb_gore_bodies_orig, cb_gore_bodies_patch},
	{NULL, cb_focus_cave_a},
	{NULL, cb_focus_cave_b},
	{cb_focus_hook_a_orig, cb_focus_hook_a_patch},
	{cb_focus_hook_b_orig, cb_focus_hook_b_patch},
};

static int32_t* const cb_toggle_var[COMBAT_PATCH_COUNT] = {
	&g_cbGod,
	&g_cbStamina,
	&g_cbNeverWanted,
	&g_cbAmmo,
	&g_cbNoMoneyDec,
	&g_cbDismember100,
	&g_cbExplDismember,
	&g_cbGoreBodies,
	&g_cbInfFocus,
};

/* ---- helpers ---------------------------------------------------------------------------- */

static inline bool cb_valid_ptr(uintptr_t p)
{
	return p >= UINT64_C(0x10000) && p <= UINT64_C(0x7fffffffffff);
}

static inline uint8_t* cb_mem(uint32_t offset)
{
	return (uint8_t*)(uintptr_t)(g_args->game_base + offset);
}

static inline float cb_sqrt(float x)
{
	float out;
	__asm__("vsqrtss %1, %1, %0" : "=x"(out) : "x"(x));
	return out;
}

static inline uintptr_t cb_local_ped(void)
{
	uintptr_t ped = *(const volatile uintptr_t*)(uintptr_t)GAME_LOCAL_PED_POINTER;
	return cb_valid_ptr(ped) ? ped : 0;
}

static inline uintptr_t cb_local_veh(void)
{
	uintptr_t veh = *(const volatile uintptr_t*)(uintptr_t)GAME_LOCAL_VEH_POINTER;
	return cb_valid_ptr(veh) ? veh : 0;
}

static inline uint32_t cb_ped_handle(uintptr_t ped)
{
	return ped ? *(const volatile uint32_t*)(ped + CB_PED_HANDLE_OFF) : 0;
}

static inline uintptr_t cb_player_comp(uintptr_t ped)
{
	uint32_t handle = cb_ped_handle(ped);
	if (((handle >> 17) & 0x1fu) != 3u) return 0;
	uintptr_t comp = ((uintptr_t (*)(uint32_t))(uintptr_t)GAME_GET_PLAYER_COMP)(handle);
	return cb_valid_ptr(comp) ? comp : 0;
}

static inline uintptr_t cb_health_comp(uint32_t ped_handle)
{
	if (!ped_handle) return 0;
	uintptr_t holder = ((uintptr_t (*)(uint32_t))(uintptr_t)GAME_GET_HEALTH_HOLDER)(ped_handle);
	if (!cb_valid_ptr(holder)) return 0;
	uintptr_t sub = *(const volatile uintptr_t*)(holder + 0x20u);
	if (!cb_valid_ptr(sub)) return 0;
	uintptr_t hcomp = *(const volatile uintptr_t*)(sub + 0x68u);
	return cb_valid_ptr(hcomp) ? hcomp : 0;
}

static inline Entity cb_player_entity(void)
{
	NativeResult r = nat_result(NATIVE_PLAYER_PED_ID, 0, 0);
	return (Entity){{r.slot[0], r.slot[1]}};
}

static inline bool cb_entity_valid(Entity e)
{
	return (e.slot[0] | e.slot[1]) != 0;
}

static void cb_refill_stamina_full(uintptr_t ped)
{
	typedef uintptr_t (*GetCompFn)(uint32_t);
	typedef void (*ModStamFn)(uintptr_t, int32_t, float);

	uint32_t ph = cb_ped_handle(ped);
	if (((ph >> 17) & 0x1fu) != 3u) return;
	uintptr_t scomp = ((GetCompFn)(uintptr_t)GAME_GET_STAMINA_COMP)(ph);
	if (!cb_valid_ptr(scomp)) return;
	float max_stam = *(const volatile float*)(scomp + 0x60u);
	float cur_stam = *(const volatile float*)(scomp + 0x68u);
	if (max_stam > 0.0f && max_stam < 10000.0f && !(cur_stam >= max_stam - 0.01f)) {
		((ModStamFn)(uintptr_t)GAME_MODIFY_STAMINA)(scomp, 0, max_stam);
	}
}

static void cb_refill_focus_full(uintptr_t ped, Entity ped_ent)
{
	typedef uintptr_t (*GetCompFn)(uint32_t);
	typedef bool (*IsUnlockedFn)(uintptr_t);
	typedef void (*FillMeterFn)(uintptr_t, float);
	typedef float (*GetMaxTimerFn)(uintptr_t);

	uint32_t ph = cb_ped_handle(ped);
	if (((ph >> 17) & 0x1fu) != 3u) return;
	uintptr_t acomp = ((GetCompFn)(uintptr_t)GAME_GET_SPECIAL_ABILITY_COMP)(ph);
	if (!cb_valid_ptr(acomp)) return;

	uintptr_t slot0 = *(const volatile uintptr_t*)(acomp + 0x70u);
	for (uint32_t slot = 0; slot < 2u; ++slot) {
		uintptr_t ab = *(const volatile uintptr_t*)(acomp + 0x70u + (uintptr_t)slot * 8u);
		if (!cb_valid_ptr(ab)) continue;
		if (*(const volatile uintptr_t*)(ab + 0x118u) != ped) continue;

		if (slot == 0u && cb_entity_valid(ped_ent)) {
			uintptr_t vtbl = *(const volatile uintptr_t*)ab;
			if (vtbl >= GAME_LOCK && vtbl <= UINT64_C(0x0e000000) + GTA_DELTA) {
				uintptr_t fn_unlocked = *(const volatile uintptr_t*)(vtbl + 0x28u);
				if (fn_unlocked >= GAME_LOCK && fn_unlocked <= UINT64_C(0x09369000) + GTA_DELTA) {
					if (!((IsUnlockedFn)fn_unlocked)(ab)) {
						(void)nat4(NATIVE_SPECIAL_ABILITY_UNLOCK, ped_ent.slot[0], ped_ent.slot[1], 0u, 1u);
					}
				}
			}
		}

		if (*(const volatile float*)(ab + 0x60u) <= 0.0f) *(volatile float*)(ab + 0x60u) = 1.0f;
		if (*(const volatile float*)(ab + 0x64u) <= 0.0f) *(volatile float*)(ab + 0x64u) = 1.0f;
		if (*(const volatile float*)(ab + 0x68u) <= 0.0f) *(volatile float*)(ab + 0x68u) = 1.0f;

		uintptr_t owner = ab;
		if ((*(const volatile uint8_t*)(owner + 0xbcu) & 0x10u) != 0u && cb_valid_ptr(slot0)) {
			owner = slot0;
		}
		float max_cap = *(const volatile float*)(owner + 0x50u);
		float cur_val = *(const volatile float*)(owner + 0x58u);
		if (max_cap > 0.0f && max_cap < 10000.0f) {
			if (!(cur_val >= max_cap - 0.01f)) {
				((FillMeterFn)(uintptr_t)GAME_FILL_ABILITY_METER)(owner + 0x08u, 1.0f);
			}
		} else if (cb_valid_ptr(*(const volatile uintptr_t*)(ab + 0x70u))) {
			float max_t = ((GetMaxTimerFn)(uintptr_t)GAME_GET_ABILITY_MAX_TIMER)(ab);
			float cur_t = *(const volatile float*)(ab + 0xd4u);
			if (max_t > 0.0f && max_t < 10000.0f && !(cur_t >= max_t - 0.01f)) {
				*(volatile float*)(ab + 0xd4u) = max_t;
			}
		}
	}
}

static inline void cb_entity_pos(const uint8_t* ent, float out[3])
{
	const float* m = (const float*)(ent + 0x40);
	out[0] = (float)(*(const int16_t*)(ent + 0x7c)) * 32.0f + m[12];
	out[1] = (float)(*(const int16_t*)(ent + 0x7e)) * 32.0f + m[13];
	out[2] = m[14];
}

static void cb_apply_phys_vel(uintptr_t ent_ptr, float vx, float vy, float vz)
{
	typedef void (*LockFn)(void*);
	typedef uint8_t* (*GetPhysFn)(uint32_t);
	typedef void (*SetSubVelFn)(uint8_t*, cb_v4f);
	if (!cb_valid_ptr(ent_ptr)) return;
	uint32_t handle = *(const volatile uint32_t*)(ent_ptr + CB_PED_HANDLE_OFF);
	if (!handle) return;

	((LockFn)(uintptr_t)GAME_LOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	uint8_t* phys = ((GetPhysFn)(uintptr_t)GAME_GET_PHYS_COLLIDER)(handle);
	if (cb_valid_ptr((uintptr_t)phys)) {
		cb_v4f vel = {vx, vy, vz, 0.0f};
		uintptr_t sub_ptr = (uintptr_t)(*(const volatile uint64_t*)(phys + 0x08u) & ~UINT64_C(0x0f));
		if (cb_valid_ptr(sub_ptr)) {
			uint8_t* sub = *(uint8_t* const volatile*)(sub_ptr + 0x38u);
			if (cb_valid_ptr((uintptr_t)sub) && *(const volatile int32_t*)(sub + 0x10u) != 0) {
				((SetSubVelFn)(uintptr_t)GAME_SET_COLLIDER_VEL)(sub, vel);
			}
		}
		uintptr_t vtbl = *(const volatile uintptr_t*)phys;
		if (cb_valid_ptr(vtbl)) {
			uintptr_t fn = *(const volatile uintptr_t*)(vtbl + 0x150u);
			if (cb_valid_ptr(fn)) ((SetSubVelFn)fn)(phys, vel);
		}
	}
	((LockFn)(uintptr_t)GAME_UNLOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
}

static void cb_apply_entity_xform(uintptr_t ent_ptr, uint8_t* xform, float wx, float wy, float wz)
{
	typedef void (*LockFn)(void*);
	typedef void (*SetXformFn)(void*, const void*, int, int, int);
	typedef void* (*SyncLookupFn)(uint32_t);
	typedef void (*SyncApplyFn)(void*);
	if (!cb_valid_ptr(ent_ptr) || !xform) return;

	int nsx = (int)(wx * 0.03125f);
	int nsy = (int)(wy * 0.03125f);
	if (wx < 0.0f && (float)nsx * 32.0f > wx) --nsx;
	if (wy < 0.0f && (float)nsy * 32.0f > wy) --nsy;
	*(float*)(xform + 0x30u) = wx - (float)nsx * 32.0f;
	*(float*)(xform + 0x34u) = wy - (float)nsy * 32.0f;
	*(float*)(xform + 0x38u) = wz;
	*(int16_t*)(xform + 0x3cu) = (int16_t)nsx;
	*(int16_t*)(xform + 0x3eu) = (int16_t)nsy;

	((LockFn)(uintptr_t)GAME_LOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	uintptr_t vtbl = *(const volatile uintptr_t*)ent_ptr;
	if (cb_valid_ptr(vtbl)) {
		uintptr_t fn = *(const volatile uintptr_t*)(vtbl + 0x178u);
		if (cb_valid_ptr(fn)) ((SetXformFn)fn)((void*)ent_ptr, xform, 1, 1, 0);
	}
	if (*(const volatile uint8_t*)(ent_ptr + 0x30u) == 2u) {
		uint32_t handle = *(const volatile uint32_t*)(ent_ptr + CB_PED_HANDLE_OFF);
		void* sync_obj = handle ? ((SyncLookupFn)(uintptr_t)GAME_SYNC_ENT_LOOKUP)(handle) : NULL;
		if (cb_valid_ptr((uintptr_t)sync_obj)) ((SyncApplyFn)(uintptr_t)GAME_SYNC_ENT_APPLY)(sync_obj);
	}
	((LockFn)(uintptr_t)GAME_UNLOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
}

static void cb_restore_veh_parts(uintptr_t veh)
{
	typedef uint8_t* (*GetPartsFn)(uint32_t);
	if (!cb_valid_ptr(veh)) return;
	uint32_t vh = *(const volatile uint32_t*)(veh + CB_PED_HANDLE_OFF);
	if (!vh || ((vh >> 17) & 0x1fu) != 2u) return;
	uint8_t* comp = ((GetPartsFn)(uintptr_t)GAME_GET_VEH_PARTS_COMP)(vh);
	if (!cb_valid_ptr((uintptr_t)comp)) return;
	uint32_t cnt = *(const volatile uint32_t*)(comp + 0xc4u);
	uint8_t* arr = *(uint8_t* const volatile*)(comp + 0xc8u);
	if (!cb_valid_ptr((uintptr_t)arr) || cnt == 0 || cnt > 256u) return;
	for (uint32_t i = 0; i < cnt; ++i) {
		uint8_t* p = arr + (uintptr_t)i * 20u;
		float max_hp = *(const volatile float*)(p + 0x00u);
		if (max_hp < 0.0f) max_hp = 0.0f;
		float cur_hp = *(const volatile float*)(p + 0x04u);
		if (max_hp > cur_hp) p[0x11u] = 1u;
		*(volatile float*)(p + 0x04u) = max_hp;
	}
}

static uint32_t s_fall_protect_until_frame;

static void cb_grant_fall_protection(uintptr_t ped, uint32_t frames)
{
	if (cb_valid_ptr(ped)) {
		((void (*)(void*, uint32_t, int32_t))(uintptr_t)GAME_SET_ENTITY_FLAG)((void*)ped, GAME_ENT_FLAG_PED_NO_FALL, 1);
	}
	uint32_t target = (uint32_t)g_frame + frames;
	if ((int32_t)(target - s_fall_protect_until_frame) > 0) s_fall_protect_until_frame = target;
}

static void cb_set_velocity(Entity ent, float vx, float vy, float vz)
{
	uint64_t args[4] = {ent.slot[0], ent.slot[1], nat_vec_xy(vx, vy), nat_float(vz)};
	(void)nat_call(NATIVE_SET_ENTITY_VELOCITY, args, 4);
	uintptr_t p = cb_entity_valid(ent) ? ((uintptr_t (*)(Entity*))(uintptr_t)GAME_ENTITY_FROM_HANDLE)(&ent) : 0;
	if (cb_valid_ptr(p)) cb_apply_phys_vel(p, vx, vy, vz);
}

static void cb_add_explosion(Entity owner, float x, float y, float z, int32_t type)
{
	uint64_t args[9] = {
		owner.slot[0], owner.slot[1],
		nat_vec_xy(x, y), nat_float(z),
		(uint64_t)(uint32_t)type,
		nat_float(1.0f),
		1u, /* audible */
		0u, /* invisible = false */
		nat_float(0.5f),
	};
	(void)nat_call(NATIVE_ADD_OWNED_EXPLOSION, args, 9);
}

static void cb_apply_police_ignore(uintptr_t ped, bool on)
{
	uintptr_t comp = cb_player_comp(ped);
	if (!comp) return;
	volatile uint32_t* flags = (volatile uint32_t*)(comp + CB_COMP_FLAGS16_OFF);
	uint32_t v = *flags;
	if (on) {
		v |= (1u << 4);
		v &= ~(1u << 5);
	} else {
		v &= ~(1u << 4);
		v |= (1u << 5);
	}
	*flags = v;
}

static void cb_apply_run_speed(uintptr_t ped, float mult)
{
	uintptr_t comp = cb_player_comp(ped);
	if (!comp) return;
	*(volatile float*)(comp + CB_COMP_RUN_SPEED_OFF) = mult;
}

static void cb_clear_wanted(uintptr_t ped, bool full_event)
{
	typedef void (*LockFn)(void*);
	if (!ped) return;

	Entity ent = cb_player_entity();
	if (full_event && cb_entity_valid(ent)) {
		/* Official CLEAR_PLAYER_WANTED_LEVEL native: runs 0x033549c0(comp, 5, 0)
		 * on old_stars->0 transition and dispatches the 0x1ed44d0 HUD/law event. */
		(void)nat2(NATIVE_CLEAR_PLAYER_WANTED_LEVEL, ent.slot[0], ent.slot[1]);
		/* Also run SET_PLAYER_WANTED_LEVEL(ped, 0) so active cops in the dispatch
		 * pool get their stand-down flag (+0x1a0 = 1) and helper timers reset. */
		(void)nat3(NATIVE_SET_PLAYER_WANTED_LEVEL, ent.slot[0], ent.slot[1], 0u);
	}

	((LockFn)(uintptr_t)GAME_LOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	uintptr_t comp = cb_player_comp(ped);
	if (comp) {
		if (!full_event) {
			((void (*)(uintptr_t, int32_t, int32_t))(uintptr_t)GAME_CLEAR_WANTED_COMP)(comp, 5, 0);
		}
		/* softMode = 0 forces 0x033549c0(comp, 4, 0) with skipImmediate = 0 and
		 * wipes pending crimes, witness SwissTable, and dispatch timers. */
		((void (*)(uintptr_t, uint32_t))(uintptr_t)GAME_CLEAR_WANTED_SUB)(comp, 0u);
	}
	((void (*)(uintptr_t, int32_t))(uintptr_t)GAME_CLEAR_WANTED_ALERT)(ped, 1);
	((LockFn)(uintptr_t)GAME_UNLOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);

	/* Release GAME_SCRIPT_LOCK before 0x05952660 (which takes its own 0x0e0dbc30 lock)
	 * to prevent any lock-order inversion while clearing active police chase/bounty. */
	((void (*)(uintptr_t, uintptr_t, int32_t, int32_t))(uintptr_t)GAME_CLEAR_WANTED_CHASE)(ped, ped, 0, 0);
}

static void cb_set_wanted(uintptr_t ped, int32_t stars)
{
	if (!ped) return;
	if (stars <= 0) {
		cb_clear_wanted(ped, true);
		return;
	}
	if (stars > 6) stars = 6;
	Entity ent = cb_player_entity();
	if (cb_entity_valid(ent)) {
		(void)nat3(NATIVE_SET_PLAYER_WANTED_LEVEL, ent.slot[0], ent.slot[1], (uint64_t)(uint32_t)stars);
	}
	((void (*)(uintptr_t, uint64_t, uint64_t, uint64_t, uint64_t))(uintptr_t)GAME_SET_PLAYER_WANTED)(
		ped, (uint64_t)(uint32_t)stars, 1u, 1u, 1u);
}

/* ---- Offense & Character Stat actions --------------------------------------------------- */

static bool cb_explode_ahead(uintptr_t ped)
{
	if (!ped) return false;
	Entity owner = cb_player_entity();
	if (!cb_entity_valid(owner)) return false;

	const float* fwd = (const float*)(ped + 0x50);
	float len = cb_sqrt(fwd[0] * fwd[0] + fwd[1] * fwd[1]);
	if (len < 0.01f) return false;
	float pos[3];
	cb_entity_pos((const uint8_t*)ped, pos);
	cb_add_explosion(owner, pos[0] + (fwd[0] / len) * 15.0f, pos[1] + (fwd[1] / len) * 15.0f, pos[2] + 0.5f, 2);
	return true;
}

static bool cb_explode_corridor(uintptr_t ped)
{
	if (!ped) return false;
	Entity owner = cb_player_entity();
	if (!cb_entity_valid(owner)) return false;

	const float* fwd = (const float*)(ped + 0x50);
	float len = cb_sqrt(fwd[0] * fwd[0] + fwd[1] * fwd[1]);
	if (len < 0.01f) return false;
	float nx = fwd[0] / len, ny = fwd[1] / len;
	float pos[3];
	cb_entity_pos((const uint8_t*)ped, pos);
	cb_add_explosion(owner, pos[0] + nx * 12.0f, pos[1] + ny * 12.0f, pos[2] + 0.5f, 2);
	cb_add_explosion(owner, pos[0] + nx * 22.0f, pos[1] + ny * 22.0f, pos[2] + 0.5f, 2);
	cb_add_explosion(owner, pos[0] + nx * 32.0f, pos[1] + ny * 32.0f, pos[2] + 0.5f, 2);
	return true;
}

static bool cb_affect_nearby_npcs(uintptr_t local_ped, int mode)
{
	/* mode 0 = explode nearby (<=45m, max 12), mode 1 = kill nearby via CHealthComp (<=45m, max 24),
	 * mode 2 = blast wave launch NPCs + vehicles (<=35m) */
	if (!local_ped) return false;
	Entity owner = cb_player_entity();
	if (!cb_entity_valid(owner)) return false;

	uint8_t* pool = *(uint8_t**)(uintptr_t)GAME_PED_POOL;
	if (!cb_valid_ptr((uintptr_t)pool)) return false;
	uint8_t* base = *(uint8_t**)pool;
	uint32_t stride = *(uint32_t*)(pool + 8);
	uint32_t cap = *(uint32_t*)(pool + 0x0c);
	uint32_t* slots = *(uint32_t**)(pool + 0x20);
	if (!cb_valid_ptr((uintptr_t)base) || !cb_valid_ptr((uintptr_t)slots) || !stride || cap == 0 || cap > 4096u)
		return false;

	uint8_t* states = *(uint8_t**)(uintptr_t)GAME_ENTITY_STATES;
	uintptr_t local_hcomp = cb_health_comp(cb_ped_handle(local_ped));
	float origin[3];
	cb_entity_pos((const uint8_t*)local_ped, origin);

	float max_r = (mode == 2) ? 35.0f : 45.0f;
	float max_r2 = max_r * max_r;
	int limit = (mode == 0) ? 12 : 24;
	int hits = 0;

	for (uint32_t i = 0; i < cap && hits < limit; ++i) {
		if ((~slots[i] & 0x1ffffu) != 0u) continue;
		uint8_t* npc = base + (uintptr_t)stride * i;
		if ((uintptr_t)npc == local_ped) continue;
		uint8_t* model = *(uint8_t**)(npc + 0x20);
		if (!cb_valid_ptr((uintptr_t)model) || *(uint32_t*)(model + 0x264) != GAME_HUMAN_MODEL_TYPE) continue;
		uint32_t h = *(uint32_t*)(npc + CB_PED_HANDLE_OFF);
		if (cb_valid_ptr((uintptr_t)states) && (uint8_t)(states[h & 0x1ffffu] - 5u) < 2u) continue;

		float p[3];
		cb_entity_pos(npc, p);
		float dx = p[0] - origin[0], dy = p[1] - origin[1], dz = p[2] - origin[2];
		float d2 = dx * dx + dy * dy + dz * dz;
		if (d2 < 2.25f || d2 > max_r2) continue;

		if (mode == 0) {
			cb_add_explosion(owner, p[0], p[1], p[2] + 0.3f, 2);
			++hits;
		} else if (mode == 1) {
			uintptr_t hcomp = cb_health_comp(h);
			if (hcomp && hcomp != local_hcomp) {
				((void (*)(uintptr_t, float))(uintptr_t)GAME_MODIFY_HEALTH)(hcomp, -9999.0f);
				++hits;
			}
		} else if (mode == 3) {
			uint64_t ent_id[4] = {0};
			((void (*)(void*, uint64_t*, int))(uintptr_t)GAME_HANDLE_FROM_ENTITY)(npc, ent_id, 2);
			Entity e = {{ent_id[0], ent_id[1]}};
			if (cb_entity_valid(e)) {
				for (uint32_t ft = 0; ft < 6u; ++ft) {
					(void)nat3(NATIVE_REMOVE_WEAPONS_BY_FIRE_TYPE, e.slot[0], e.slot[1], ft);
				}
				++hits;
			}
		} else {
			uint64_t ent_id[4] = {0};
			((void (*)(void*, uint64_t*, int))(uintptr_t)GAME_HANDLE_FROM_ENTITY)(npc, ent_id, 2);
			Entity e = {{ent_id[0], ent_id[1]}};
			if (cb_entity_valid(e)) {
				float dist = cb_sqrt(dx * dx + dy * dy);
				float nx = dist > 0.1f ? dx / dist : 1.0f;
				float ny = dist > 0.1f ? dy / dist : 0.0f;
				cb_set_velocity(e, nx * 24.0f, ny * 24.0f, 15.0f);
				++hits;
			}
		}
	}

	if (mode == 2) {
		/* Also launch nearby unoccupied/other vehicles within 35m */
		uintptr_t local_veh = cb_local_veh();
		uint8_t* vpool = *(uint8_t**)(uintptr_t)GAME_VEHICLE_POOL;
		if (cb_valid_ptr((uintptr_t)vpool)) {
			uint8_t* vbase = *(uint8_t**)vpool;
			uint32_t vstride = *(uint32_t*)(vpool + 8);
			uint32_t vcap = *(uint32_t*)(vpool + 0x0c);
			uint32_t* vslots = *(uint32_t**)(vpool + 0x20);
			int vhits = 0;
			if (cb_valid_ptr((uintptr_t)vbase) && cb_valid_ptr((uintptr_t)vslots) && vstride && vcap <= 4096u) {
				for (uint32_t i = 0; i < vcap && vhits < 12; ++i) {
					if ((vslots[i] & 0x1ffffu) != 0x1ffffu) continue;
					uint8_t* v = vbase + (uintptr_t)vstride * i;
					if ((uintptr_t)v == local_veh || v[0x30] != 2) continue;
					float p[3];
					cb_entity_pos(v, p);
					float dx = p[0] - origin[0], dy = p[1] - origin[1], dz = p[2] - origin[2];
					float d2 = dx * dx + dy * dy + dz * dz;
					if (d2 < 4.0f || d2 > max_r2) continue;
					uint64_t ent_id[4] = {0};
					((void (*)(void*, uint64_t*, int))(uintptr_t)GAME_HANDLE_FROM_ENTITY)(v, ent_id, 2);
					Entity e = {{ent_id[0], ent_id[1]}};
					if (cb_entity_valid(e)) {
						float dist = cb_sqrt(dx * dx + dy * dy);
						float nx = dist > 0.1f ? dx / dist : 1.0f;
						float ny = dist > 0.1f ? dy / dist : 0.0f;
						cb_set_velocity(e, nx * 28.0f, ny * 28.0f, 14.0f);
						++vhits;
						++hits;
					}
				}
			}
		}
	}
	return hits > 0;
}

static bool cb_boost_vehicle(void)
{
	Entity ped = cb_player_entity();
	if (!cb_entity_valid(ped)) return false;
	uint64_t args[3] = {ped.slot[0], ped.slot[1], 0};
	NativeResult vr = nat_result(NATIVE_GET_VEHICLE_PED_IS_IN, args, 3);
	Entity veh = {{vr.slot[0], vr.slot[1]}};
	if (!cb_entity_valid(veh)) return false;

	nat3(NATIVE_VEHICLE_FORWARD_SPEED, veh.slot[0], veh.slot[1], nat_float(45.0f));
	NativeVector3 fwd = nat_vec3(NATIVE_GET_ENTITY_FORWARD_VECTOR, veh.slot, 2);
	uint64_t sargs[3] = {veh.slot[0], veh.slot[1], 0};
	NativeVector3 vel = nat_vec3(NATIVE_GET_ENTITY_SPEED_VECTOR, sargs, 3);
	cb_set_velocity(veh, vel.x + fwd.x * 25.0f, vel.y + fwd.y * 25.0f, vel.z + fwd.z * 2.0f);
	return true;
}

/* ---- Expanded Vehicle, Weapon & Character helpers --------------------------------------- */

static inline Entity cb_current_veh_entity(Entity ped)
{
	if (!cb_entity_valid(ped)) return (Entity){{0, 0}};
	uint64_t args[3] = {ped.slot[0], ped.slot[1], 0};
	NativeResult vr = nat_result(NATIVE_GET_VEHICLE_PED_IS_IN, args, 3);
	return (Entity){{vr.slot[0], vr.slot[1]}};
}

static inline uintptr_t cb_veh_comp01(uintptr_t veh)
{
	if (!veh) return 0;
	uint32_t handle = *(const volatile uint32_t*)(veh + CB_PED_HANDLE_OFF);
	if (!handle) return 0;
	uintptr_t comp = ((uintptr_t (*)(uint32_t))(uintptr_t)GAME_GET_VEH_COMP01)(handle);
	return cb_valid_ptr(comp) ? comp : 0;
}

static inline uintptr_t cb_veh_comp09(uintptr_t veh)
{
	if (!veh) return 0;
	uint32_t handle = *(const volatile uint32_t*)(veh + CB_PED_HANDLE_OFF);
	if (!handle) return 0;
	uintptr_t comp = ((uintptr_t (*)(uint32_t))(uintptr_t)GAME_GET_VEH_COMP09)(handle);
	return cb_valid_ptr(comp) ? comp : 0;
}

static void cb_hud_ticker(const char* msg)
{
	if (!msg) return;
	uintptr_t hud = *(const volatile uintptr_t*)(uintptr_t)GAME_HUD_OBJECT;
	if (!cb_valid_ptr(hud) || !*(const volatile uint8_t*)(uintptr_t)GAME_HUD_READY) return;
	((void (*)(uintptr_t, const char*))(uintptr_t)GAME_TICKER_TEXT)(hud, msg);
}

static bool cb_veh_perfect_fix(uintptr_t veh)
{
	Entity ped = cb_player_entity();
	Entity car = cb_current_veh_entity(ped);
	uintptr_t vptr = veh;
	if (!vptr && cb_entity_valid(car)) {
		uintptr_t p = ((uintptr_t (*)(Entity*))(uintptr_t)GAME_ENTITY_FROM_HANDLE)(&car);
		if (cb_valid_ptr(p)) vptr = p;
	}
	if (!cb_entity_valid(car) && !vptr) return false;

	if (cb_entity_valid(car)) {
		(void)nat2(NATIVE_SET_VEHICLE_FIXED, car.slot[0], car.slot[1]);
		(void)nat2(NATIVE_0x64F3F1110638A77E, car.slot[0], car.slot[1]);
		(void)nat3(NATIVE_SET_VEHICLE_FUEL_FRACTION, car.slot[0], car.slot[1], nat_float(1.0f));
		(void)nat3(NATIVE_SET_VEHICLE_UNDRIVEABLE, car.slot[0], car.slot[1], 0u);
		(void)nat5(NATIVE_SET_VEHICLE_ENGINE_ON, car.slot[0], car.slot[1], 1u, 1u, 0u);
	}
	if (vptr) {
		cb_restore_veh_parts(vptr);
		((void (*)(uintptr_t))(uintptr_t)GAME_VEHICLE_FIX)(vptr);
	}
	if (g_vDirt != 0) {
		g_vDirt = 0;
		++g_rev;
	}
	return true;
}

static bool cb_veh_flip_upright(uintptr_t veh_hint)
{
	Entity car = {{0, 0}};
	Entity ped_ent = cb_player_entity();
	car = cb_current_veh_entity(ped_ent);
	uintptr_t vptr = 0;
	if (cb_entity_valid(car)) {
		uintptr_t p = ((uintptr_t (*)(Entity*))(uintptr_t)GAME_ENTITY_FROM_HANDLE)(&car);
		if (cb_valid_ptr(p)) vptr = p;
	}
	if (!vptr && cb_valid_ptr(veh_hint)) vptr = veh_hint;
	if (!cb_entity_valid(car) && !vptr) return false;

	if (vptr) {
		float pos[3];
		cb_entity_pos((const uint8_t*)vptr, pos);
		uint8_t xform[0x40];
		__builtin_memcpy(xform, (const void*)(vptr + 0x40u), 0x40u);
		float* xf = (float*)(void*)xform;
		float fx = xf[4], fy = xf[5];
		float len = cb_sqrt(fx * fx + fy * fy);
		float hx = len > 0.01f ? (fx / len) : 0.0f;
		float hy = len > 0.01f ? (fy / len) : 1.0f;
		xf[0] = hy;   xf[1] = -hx; xf[2] = 0.0f;
		xf[4] = hx;   xf[5] = hy;  xf[6] = 0.0f;
		xf[8] = 0.0f; xf[9] = 0.0f; xf[10] = 1.0f;
		cb_apply_entity_xform(vptr, xform, pos[0], pos[1], pos[2] + 0.6f);
		cb_apply_phys_vel(vptr, 0.0f, 0.0f, -0.5f);
	}
	if (cb_entity_valid(car)) {
		uint64_t h_bits = (uint32_t)nat2(NATIVE_GET_ENTITY_HEADING, car.slot[0], car.slot[1]);
		(void)nat6(NATIVE_SET_ENTITY_ROTATION, car.slot[0], car.slot[1], nat_vec_xy(0.0f, 0.0f), h_bits, 2u, 1u);
		(void)nat4(NATIVE_SET_ENTITY_ANGULAR_VELOCITY, car.slot[0], car.slot[1], 0u, 0u);
	}
	return true;
}

static bool cb_veh_instant_stop(void)
{
	Entity car = cb_current_veh_entity(cb_player_entity());
	if (!cb_entity_valid(car)) return false;
	(void)nat4(NATIVE_SET_VEHICLE_FORWARD_SPEED_XY, car.slot[0], car.slot[1], nat_float(0.0f), 0u);
	(void)nat2(GAME_VEHICLE_RESET_MOTION, car.slot[0], car.slot[1]);
	cb_set_velocity(car, 0.0f, 0.0f, 0.0f);
	return true;
}

static bool cb_veh_jump(void)
{
	Entity car = cb_current_veh_entity(cb_player_entity());
	if (!cb_entity_valid(car)) return false;
	uint64_t sargs[3] = {car.slot[0], car.slot[1], 0};
	NativeVector3 vel = nat_vec3(NATIVE_GET_ENTITY_SPEED_VECTOR, sargs, 3);
	if (vel.z < 12.0f) cb_set_velocity(car, vel.x, vel.y, vel.z + 10.5f);
	return true;
}

static bool cb_veh_open_all_doors(void)
{
	Entity car = cb_current_veh_entity(cb_player_entity());
	if (!cb_entity_valid(car)) return false;
	for (uint32_t d = 0; d < 8u; ++d) {
		if (nat3(NATIVE_IS_VEHICLE_DOOR_VALID, car.slot[0], car.slot[1], d) & 1u) {
			(void)nat5(NATIVE_SET_VEHICLE_DOOR_OPEN, car.slot[0], car.slot[1], d, 0u, 0u);
		}
	}
	return true;
}

static bool cb_veh_close_all_doors(void)
{
	Entity car = cb_current_veh_entity(cb_player_entity());
	if (!cb_entity_valid(car)) return false;
	(void)nat3(NATIVE_SET_VEHICLE_DOORS_SHUT, car.slot[0], car.slot[1], 0u);
	return true;
}

static void cb_veh_apply_inf_fuel(Entity car, bool on)
{
	if (!cb_entity_valid(car)) return;
	(void)nat3(NATIVE_SET_VEHICLE_FUEL_MIN_FRAC, car.slot[0], car.slot[1], nat_float(on ? 1.0f : 0.0f));
	(void)nat3(NATIVE_SET_VEHICLE_FUEL_CONS_EN, car.slot[0], car.slot[1], on ? 0u : 1u);
	if (on) (void)nat3(NATIVE_SET_VEHICLE_FUEL_FRACTION, car.slot[0], car.slot[1], nat_float(1.0f));
}

static void cb_veh_apply_power(Entity car, uintptr_t veh, int32_t pct)
{
	uintptr_t comp = cb_veh_comp01(veh);
	if (!comp) return;
	if (pct < 0) pct = 0;
	if (pct > 300) pct = 300;
	*(volatile float*)(comp + 0x450u) = (float)pct;
	if (pct > 0 && cb_entity_valid(car)) {
		(void)nat3(NATIVE_SET_VEHICLE_MAX_SPEED, car.slot[0], car.slot[1], nat_float(-1.0f));
	}
}

static void cb_veh_apply_gravity(uintptr_t veh, int32_t mode)
{
	uintptr_t comp = cb_veh_comp01(veh);
	if (!comp) return;
	((void (*)(uintptr_t, float))(uintptr_t)GAME_SET_VEH_GRAVITY)(comp, cb_veh_gravity_value(mode));
}

static bool cb_wpn_refill_all_ammo(void)
{
	Entity ped = cb_player_entity();
	if (!cb_entity_valid(ped)) return false;

	int filled = 0;
	uintptr_t reg = *(const volatile uintptr_t*)(uintptr_t)GAME_AMMO_INFO_TABLE;
	uintptr_t base = *(const volatile uintptr_t*)(uintptr_t)GAME_RESOURCE_BASE;
	if (cb_valid_ptr(reg) && cb_valid_ptr(base)) {
		uint32_t count = *(const volatile uint32_t*)(reg + 0x14u);
		const uint32_t* offsets = *(const uint32_t* const*)(reg + 0x18u);
		if (cb_valid_ptr((uintptr_t)offsets) && count > 0 && count <= 128u) {
			for (uint32_t i = 0; i < count; ++i) {
				uint32_t off = offsets[i];
				if (!off) continue;
				uint32_t hash = *(const volatile uint32_t*)(base + off + 0x1cu);
				if (!hash) continue;
				(void)nat5(NATIVE_SET_PED_AMMO_BY_TYPE, ped.slot[0], ped.slot[1], hash, 9999u, 0u);
				++filled;
			}
		}
	}
	if (filled == 0) {
		static const uint32_t kFallbackAmmo[11] = {
			0x743d4f54u, 0x64356159u, 0x6c7d23b8u, 0x0d05319fu, 0x6aa1343fu, 0x90083d3bu,
			0x4c98087bu, 0x7bcb8955u, 0x9fc5c882u, 0x5633f9d5u, 0x7e2caa45u,
		};
		for (unsigned i = 0; i < 11u; ++i) {
			(void)nat5(NATIVE_SET_PED_AMMO_BY_TYPE, ped.slot[0], ped.slot[1], kFallbackAmmo[i], 9999u, 0u);
		}
	}
	(void)nat2(NATIVE_REFILL_AMMO_INSTANTLY, ped.slot[0], ped.slot[1]);
	return true;
}

static bool cb_wpn_remove_current(void)
{
	Entity ped = cb_player_entity();
	if (!cb_entity_valid(ped)) return false;

	int removed = 0;
	for (uint32_t ap = 0; ap < 3u; ++ap) {
		_Alignas(16) uint64_t guid[2] = {0, 0};
		(void)nat5(NATIVE_GET_PED_WEAPON_GUID_ATTACH, ped.slot[0], ped.slot[1], (uintptr_t)guid, ap, 0u);
		if ((guid[0] | guid[1]) != 0u) {
			(void)nat4(NATIVE_REMOVE_ITEM_BY_GUID, ped.slot[0], ped.slot[1], (uintptr_t)guid, 0u);
			++removed;
		}
	}
	return removed > 0;
}

static bool cb_clean_ped_now(void)
{
	Entity ped = cb_player_entity();
	if (!cb_entity_valid(ped)) return false;
	(void)nat2(NATIVE_CLEAR_PED_BLOOD_DAMAGE, ped.slot[0], ped.slot[1]);
	(void)nat2(NATIVE_CLEAR_PED_WETNESS, ped.slot[0], ped.slot[1]);
	return true;
}

static void cb_noclip_restore(Entity* ent)
{
	if (!cb_entity_valid(*ent)) return;
	(void)nat3(NATIVE_FREEZE_ENTITY_POSITION, ent->slot[0], ent->slot[1], 0u);
	(void)nat4(NATIVE_SET_ENTITY_COLLISION, ent->slot[0], ent->slot[1], 1u, 1u);
	cb_set_velocity(*ent, 0.0f, 0.0f, 0.0f);
	ent->slot[0] = 0;
	ent->slot[1] = 0;
}

static void cb_noclip_tick(uintptr_t ped, uintptr_t veh, uint32_t pad)
{
	static Entity active_ent;
	static float active_pos[3];
	static int active;

	if (!g_cbNoClip) {
		if (active) {
			cb_noclip_restore(&active_ent);
			cb_grant_fall_protection(ped, 360u);
			active = 0;
		}
		return;
	}

	Entity ped_ent = cb_player_entity();
	if (!cb_entity_valid(ped_ent) || !ped) return;
	Entity car_ent = cb_current_veh_entity(ped_ent);
	bool in_car = cb_entity_valid(car_ent) && veh != 0;
	Entity target_ent = in_car ? car_ent : ped_ent;
	uintptr_t target_ptr = in_car ? veh : ped;

	if (!active || target_ent.slot[0] != active_ent.slot[0] || target_ent.slot[1] != active_ent.slot[1]) {
		if (active) cb_noclip_restore(&active_ent);
		cb_entity_pos((const uint8_t*)target_ptr, active_pos);
		active_ent = target_ent;
		active = 1;
		(void)nat3(NATIVE_FREEZE_ENTITY_POSITION, active_ent.slot[0], active_ent.slot[1], 1u);
		(void)nat4(NATIVE_SET_ENTITY_COLLISION, active_ent.slot[0], active_ent.slot[1], 0u, 0u);
		cb_set_velocity(active_ent, 0.0f, 0.0f, 0.0f);
	}

	if (g_open || g_ui_active) return;

	uint32_t frame = *(const volatile uint32_t*)(uintptr_t)GAME_FRAME_BUFFER_INDEX;
	if (frame >= 2u) return;
	const uint8_t* cam = (const uint8_t*)(uintptr_t)GAME_CAMERA_FRAME_BASE + (uintptr_t)frame * 0x730u;
	float delta[3];
	cb_noclip_step_delta((const float*)(cam + 0x40u), (const float*)(cam + 0x60u), pad, g_cbNoClipSpeed, delta);
	if (delta[0] == 0.0f && delta[1] == 0.0f && delta[2] == 0.0f) return;

	float nx = active_pos[0] + delta[0];
	float ny = active_pos[1] + delta[1];
	float nz = active_pos[2] + delta[2];
	if (nx < -25000.0f || nx > 25000.0f || ny < -25000.0f || ny > 25000.0f || nz < -500.0f || nz > 5000.0f) return;

	active_pos[0] = nx;
	active_pos[1] = ny;
	active_pos[2] = nz;
	uint64_t args[8] = {
		active_ent.slot[0], active_ent.slot[1],
		nat_vec_xy(nx, ny), nat_float(nz),
		nat_float(1e9f), 0u, 0u, 0u,
	};
	(void)nat_call(GAME_ENTITY_SET_POSITION, args, 8);
}

static bool cb_apply_max_health(uintptr_t ped, int32_t target_hp)
{
	if (!ped) return false;
	if (target_hp < 150) target_hp = 150;
	if (target_hp > 1000) target_hp = 1000;
	uint32_t handle = cb_ped_handle(ped);
	uintptr_t hcomp = cb_health_comp(handle);
	if (!hcomp) return false;

	float f = (float)target_hp;
	volatile float* cap = (volatile float*)(hcomp + CB_HCOMP_CAP_OFF);
	volatile float* max = (volatile float*)(hcomp + CB_HCOMP_MAX_OFF);
	if (*cap < f) *cap = f;
	*max = f;
	((void (*)(uint32_t))(uintptr_t)GAME_HEALTH_RESTORE)(handle);
	return true;
}

static bool cb_set_relationship(int32_t level)
{
	uintptr_t mgr = *(const volatile uintptr_t*)(uintptr_t)GAME_REL_MANAGER;
	if (!cb_valid_ptr(mgr)) return false;
	if (*(const volatile uint8_t*)(mgr + CB_REL_FLAG_A_OFF) != 0 ||
	    *(const volatile uint8_t*)(mgr + CB_REL_FLAG_B_OFF) != 0)
		return false;
	if (level < 0) level = 0;
	if (level > 100) level = 100;
	nat2(NATIVE_SET_RELATIONSHIP, (uint64_t)(uint32_t)level, 0);
	return true;
}

/* Criminal Profile (犯罪侧写) per-character helpers.
 * Verified on PPSA38500 01.002.001:
 *   GAME_FIND_CRIM_PROFILE(char_hash) looks up Jason (0x257e5bac) / Lucia (0x2fe5af54)
 *   in *(GAME_REL_MANAGER)+0x148/+0x150 SwissTable and returns entry+8 (prof):
 *     prof - 0x08 : uint32_t char_hash
 *     prof + 0x144: float value in [-100.0, +10.0]
 *     prof + 0x148: int32_t crack/irredeemable state (0 = normal, 3 = 不可救药)
 */
static bool cb_read_crim_profile(uint32_t char_hash, int32_t* out_tier, int32_t* out_val)
{
	typedef void (*LockFn)(void*);
	typedef uintptr_t (*FindFn)(uint32_t);
	uintptr_t mgr = *(const volatile uintptr_t*)(uintptr_t)GAME_REL_MANAGER;
	if (!cb_valid_ptr(mgr) || *(const volatile uint32_t*)(mgr + 0x148u) == 0 ||
	    !cb_valid_ptr(*(const volatile uintptr_t*)(mgr + 0x150u)))
		return false;

	((LockFn)(uintptr_t)GAME_LOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	bool ok = false;
	uintptr_t prof = ((FindFn)(uintptr_t)GAME_FIND_CRIM_PROFILE)(char_hash);
	if (cb_valid_ptr(prof) && *(const volatile uint32_t*)(prof - 8u) == char_hash) {
		float v = *(const volatile float*)(prof + 0x144u);
		int32_t crack = *(const volatile int32_t*)(prof + 0x148u);
		union {
			float f;
			uint32_t u;
		} bits = {.f = v};
		if ((bits.u & 0x7f800000u) != 0x7f800000u) {
			int32_t iv = (int32_t)(v >= 0.0f ? (v + 0.5f) : (v - 0.5f));
			iv = cb_crim_clamp_val(iv);
			if (out_val) *out_val = iv;
			if (out_tier) *out_tier = cb_crim_tier_from_state(v, crack);
			ok = true;
		}
	}
	((LockFn)(uintptr_t)GAME_UNLOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	return ok;
}

static bool cb_write_crim_profile(uint32_t char_hash, int32_t val_i32, int32_t crack_stage)
{
	typedef void (*LockFn)(void*);
	typedef uintptr_t (*FindFn)(uint32_t);
	uintptr_t mgr = *(const volatile uintptr_t*)(uintptr_t)GAME_REL_MANAGER;
	if (!cb_valid_ptr(mgr) || *(const volatile uint32_t*)(mgr + 0x148u) == 0 ||
	    !cb_valid_ptr(*(const volatile uintptr_t*)(mgr + 0x150u)))
		return false;

	val_i32 = cb_crim_clamp_val(val_i32);
	int32_t stage = (crack_stage == 3) ? 3 : 0;

	((LockFn)(uintptr_t)GAME_LOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	bool ok = false;
	uintptr_t prof = ((FindFn)(uintptr_t)GAME_FIND_CRIM_PROFILE)(char_hash);
	if (cb_valid_ptr(prof) && *(const volatile uint32_t*)(prof - 8u) == char_hash) {
		*(volatile float*)(prof + 0x144u) = (float)val_i32;
		*(volatile int32_t*)(prof + 0x148u) = stage;
		ok = true;
	}
	((LockFn)(uintptr_t)GAME_UNLOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	return ok;
}

/* ---- Inventory & Cash (Page 48, offline SP transaction pipeline) ------------------------ */

#define CB_CASH_MAX        INT64_C(2000000000) /* strict < INT32_MAX so HUD/RAGEVM never overflow */
#define CB_CASH_CAP_PRESET INT64_C(1000000000) /* $1B preset for one-click max money */

typedef struct InvRemoveItemDesc {
	uint64_t vtable;        /* +0x00: GAME_INV_REM_DESC_VTABLE (0x0a65d680) */
	uint64_t unk08;         /* +0x08: 0 */
	uint32_t reason_hash;   /* +0x10: 0 */
	uint8_t check_reason;   /* +0x14: 0 bypasses CheckReason ban list */
	uint8_t pad15[3];       /* +0x15 */
	uint64_t item_guid_hi;  /* +0x18: cash_item->guid_hi */
	uint64_t item_guid_lo;  /* +0x20: cash_item->guid_lo */
	int64_t quantity;       /* +0x28: positive amount to remove */
	uint32_t item_def_hash; /* +0x30: GAME_INV_DEF_CURRENCY (0x7c407083) */
	uint32_t pad34;         /* +0x34 */
} InvRemoveItemDesc;

_Static_assert(sizeof(InvRemoveItemDesc) == 0x38, "InvRemoveItemDesc size");
_Static_assert(__builtin_offsetof(InvRemoveItemDesc, item_guid_hi) == 0x18, "InvRemoveItemDesc item_guid_hi");
_Static_assert(__builtin_offsetof(InvRemoveItemDesc, quantity) == 0x28, "InvRemoveItemDesc quantity");
_Static_assert(__builtin_offsetof(InvRemoveItemDesc, item_def_hash) == 0x30, "InvRemoveItemDesc item_def_hash");

typedef struct CashSlot {
	uintptr_t cinv;
	uintptr_t wallet;
	uintptr_t cash_item;
	int64_t balance;
	uint32_t currency_slot;
} CashSlot;

static int64_t cb_cash_clamp_add(int64_t cur, int64_t delta)
{
	if (cur < 0) cur = 0;
	if (delta <= 0 || cur >= CB_CASH_MAX) return 0;
	int64_t room = CB_CASH_MAX - cur;
	return delta > room ? room : delta;
}

static int64_t cb_cash_clamp_sub(int64_t cur, int64_t delta)
{
	if (cur <= 0 || delta <= 0) return 0;
	return delta > cur ? cur : delta;
}

static void cb_format_cash(char* out, uint32_t cap, int64_t amount)
{
	if (!out || cap < 4u) return;
	char rev[32];
	uint32_t rn = 0;
	bool neg = amount < 0;
	uint64_t u = neg ? (uint64_t)(-(amount + 1)) + 1u : (uint64_t)amount;
	uint32_t digits = 0;
	do {
		if (digits && (digits % 3u) == 0u && rn < sizeof(rev) - 1u) rev[rn++] = ',';
		if (rn < sizeof(rev) - 1u) rev[rn++] = (char)('0' + (u % 10u));
		u /= 10u;
		++digits;
	} while (u && rn < sizeof(rev) - 1u);

	uint32_t pos = 0;
	if (neg && pos + 1u < cap) out[pos++] = '-';
	if (pos + 1u < cap) out[pos++] = '$';
	while (rn > 0 && pos + 1u < cap) out[pos++] = rev[--rn];
	out[pos] = '\0';
}

static uintptr_t cb_inv_find_child(uintptr_t parent, uint32_t want_def, uint32_t want_slot)
{
	if (!cb_valid_ptr(parent)) return 0;
	uintptr_t children = *(const volatile uintptr_t*)(parent + 0x08u);
	uint16_t count = *(const volatile uint16_t*)(parent + 0x10u);
	if (!cb_valid_ptr(children) || count == 0 || count > 256u) return 0;

	for (uint16_t i = 0; i < count; ++i) {
		uintptr_t ch = *(const volatile uintptr_t*)(children + (uintptr_t)i * 8u);
		if (!cb_valid_ptr(ch)) continue;
		if (want_slot && *(const volatile uint32_t*)(ch + 0x40u) != want_slot) continue;
		if (want_def) {
			uintptr_t def = *(const volatile uintptr_t*)(ch + 0x38u);
			if (!cb_valid_ptr(def) || *(const volatile uint32_t*)(def + 8u) != want_def) continue;
		}
		return ch;
	}
	return 0;
}

static uintptr_t cb_inv_active_cinv(uintptr_t mgr, uintptr_t ped)
{
	typedef uintptr_t (*GetInvFn)(uintptr_t, uint32_t);
	typedef uintptr_t (*GetPedInvCompFn)(uint32_t);

	if (ped) {
		uint32_t handle = cb_ped_handle(ped);
		if (handle) {
			uintptr_t comp = ((GetPedInvCompFn)(uintptr_t)GAME_GET_PED_INV_COMP)(handle);
			if (cb_valid_ptr(comp)) {
				uintptr_t cinv = *(const volatile uintptr_t*)(comp + 0x10u);
				if (cb_valid_ptr(cinv)) {
					uint32_t id = *(const volatile uint32_t*)(cinv + 8u);
					if (id == GAME_INV_ID_JASON || id == GAME_INV_ID_LUCIA) return cinv;
				}
			}
		}
		uintptr_t model = *(const volatile uintptr_t*)(ped + 0x20u);
		if (cb_valid_ptr(model)) {
			uint32_t mh = *(const volatile uint32_t*)(model + 0x21cu);
			uint32_t inv_id = (mh == GAME_MODEL_HASH_LUCIA) ? GAME_INV_ID_LUCIA : GAME_INV_ID_JASON;
			uintptr_t cinv = ((GetInvFn)(uintptr_t)GAME_INVENTORY_GET)(mgr, inv_id);
			if (cb_valid_ptr(cinv)) return cinv;
		}
	}
	uintptr_t fallback = ((GetInvFn)(uintptr_t)GAME_INVENTORY_GET)(mgr, GAME_INV_ID_JASON);
	return cb_valid_ptr(fallback) ? fallback : 0;
}

static uintptr_t cb_inv_db_find_entry_locked(uint32_t def_hash)
{
	uintptr_t db = *(const volatile uintptr_t*)(uintptr_t)GAME_INV_ITEM_DB;
	if (!cb_valid_ptr(db)) return 0;
	uint16_t cnt = *(const volatile uint16_t*)(db + 0x60u);
	uintptr_t arr = *(const volatile uintptr_t*)(db + 0x58u);
	if (!cb_valid_ptr(arr) || cnt == 0 || cnt > 60000u) return 0;

	uint32_t lo = 0, hi = (uint32_t)cnt;
	while (lo < hi) {
		uint32_t mid = lo + ((hi - lo) >> 1);
		uintptr_t ent = arr + (uintptr_t)mid * 0x68u;
		uint32_t h = *(const volatile uint32_t*)ent;
		if (h == def_hash) return ent;
		if (h < def_hash)
			lo = mid + 1u;
		else
			hi = mid;
	}
	return 0;
}

static uint32_t cb_inv_wallet_currency_slot_locked(uintptr_t wallet, uintptr_t cash_item, uint32_t fallback_slot)
{
	if (cb_valid_ptr(cash_item)) {
		uint32_t s = *(const volatile uint32_t*)(cash_item + 0x40u);
		if (s) return s;
	}
	if (cb_valid_ptr(wallet)) {
		uintptr_t def_ptr = *(const volatile uintptr_t*)(wallet + 0x38u);
		if (cb_valid_ptr(def_ptr)) {
			uint32_t wallet_def = *(const volatile uint32_t*)(def_ptr + 8u);
			uintptr_t ent = cb_inv_db_find_entry_locked(wallet_def);
			if (cb_valid_ptr(ent)) {
				uintptr_t dobj = *(const volatile uintptr_t*)(ent + 0x08u);
				if (cb_valid_ptr(dobj)) {
					uintptr_t slot_arr = *(const volatile uintptr_t*)(dobj + 0x18u);
					uint16_t slot_cnt = *(const volatile uint16_t*)(dobj + 0x20u);
					if (cb_valid_ptr(slot_arr) && slot_cnt > 0 && slot_cnt <= 16u) {
						uint32_t s = *(const volatile uint32_t*)slot_arr;
						if (s) return s;
					}
				}
			}
		}
	}
	return fallback_slot;
}

static bool cb_cash_locate_locked(uintptr_t ped, int32_t target, CashSlot* out)
{
	typedef uintptr_t (*GetInvFn)(uintptr_t, uint32_t);
	uintptr_t mgr = *(const volatile uintptr_t*)(uintptr_t)GAME_INVENTORY_MANAGER;
	if (!cb_valid_ptr(mgr)) return false;

	if (target < 0 || target >= CB_CASH_TARGET_COUNT) target = CB_CASH_TARGET_ACTIVE;

	uintptr_t cinv = 0;
	uint32_t char_slot = 0;
	if (target == CB_CASH_TARGET_JASON) {
		cinv = ((GetInvFn)(uintptr_t)GAME_INVENTORY_GET)(mgr, GAME_INV_ID_JASON);
		char_slot = GAME_INV_SLOT_JASON;
	} else if (target == CB_CASH_TARGET_LUCIA) {
		cinv = ((GetInvFn)(uintptr_t)GAME_INVENTORY_GET)(mgr, GAME_INV_ID_LUCIA);
		char_slot = GAME_INV_SLOT_LUCIA;
	} else {
		cinv = cb_inv_active_cinv(mgr, ped);
		if (cb_valid_ptr(cinv)) char_slot = *(const volatile uint32_t*)(cinv + 0x0cu);
	}
	if (!cb_valid_ptr(cinv)) return false;

	uintptr_t tree = *(const volatile uintptr_t*)(cinv + 0x10u);
	if (!cb_valid_ptr(tree)) return false;
	uintptr_t root = *(const volatile uintptr_t*)(tree + 0x70u);
	if (!cb_valid_ptr(root)) return false;

	uintptr_t wallet = 0;
	if (target == CB_CASH_TARGET_CHECKING) {
		uintptr_t bank = cb_inv_find_child(root, GAME_INV_DEF_BANK_CHECKING, GAME_INV_SLOT_POCKETS);
		if (!bank) bank = cb_inv_find_child(root, GAME_INV_DEF_BANK_CHECKING, 0u);
		wallet = cb_inv_find_child(bank, 0u, GAME_INV_SLOT_WALLET);
	} else if (target == CB_CASH_TARGET_SAVINGS) {
		uintptr_t bank = cb_inv_find_child(root, GAME_INV_DEF_BANK_SAVINGS, GAME_INV_SLOT_POCKETS);
		if (!bank) bank = cb_inv_find_child(root, GAME_INV_DEF_BANK_SAVINGS, 0u);
		wallet = cb_inv_find_child(bank, 0u, GAME_INV_SLOT_WALLET);
	} else if (target == CB_CASH_TARGET_SAFEHOUSE) {
		uintptr_t bank_grp = cb_inv_find_child(root, GAME_INV_DEF_BANK_GROUP, GAME_INV_SLOT_BANK_GROUP);
		wallet = cb_inv_find_child(bank_grp, GAME_INV_DEF_WALLET_BANK, GAME_INV_SLOT_WALLET);
	} else {
		if (char_slot != GAME_INV_SLOT_JASON && char_slot != GAME_INV_SLOT_LUCIA) return false;
		uintptr_t char_node = cb_inv_find_child(root, 0u, char_slot);
		uintptr_t pockets = cb_inv_find_child(char_node, GAME_INV_DEF_POCKETS, GAME_INV_SLOT_POCKETS);
		wallet = cb_inv_find_child(pockets, GAME_INV_DEF_WALLET_CASH, GAME_INV_SLOT_WALLET);
	}
	if (!cb_valid_ptr(wallet)) return false;

	uintptr_t cash_item = cb_inv_find_child(wallet, GAME_INV_DEF_CURRENCY, 0u);
	int64_t bal = cash_item ? *(const volatile int64_t*)(cash_item + 0x18u) : 0;
	uint32_t curr_slot = cb_inv_wallet_currency_slot_locked(wallet, cash_item, cb_cash_target_fallback_slot(target));

	out->cinv = cinv;
	out->wallet = wallet;
	out->cash_item = cash_item;
	out->balance = bal;
	out->currency_slot = curr_slot;
	return true;
}

static void cb_cash_raise_slot_cap_locked(uint32_t currency_slot)
{
	if (!currency_slot) return;
	uintptr_t ent = cb_inv_db_find_entry_locked(GAME_INV_DEF_CURRENCY);
	if (!cb_valid_ptr(ent)) return;
	uintptr_t limits = *(const volatile uintptr_t*)(ent + 0x48u);
	uint16_t lcnt = *(const volatile uint16_t*)(ent + 0x50u);
	if (!cb_valid_ptr(limits) || lcnt == 0 || lcnt > 128u) return;
	for (uint16_t i = 0; i < lcnt; ++i) {
		uintptr_t row = limits + (uintptr_t)i * 0x10u;
		if (*(const volatile uint32_t*)(row + 8u) == currency_slot) {
			int64_t cur_cap = *(const volatile int64_t*)row;
			if (cur_cap >= 0 && cur_cap < CB_CASH_MAX) {
				*(volatile int64_t*)row = CB_CASH_MAX;
			}
			return;
		}
	}
}

static bool cb_cash_submit_add_locked(const CashSlot* slot, int64_t add_amt)
{
	typedef void (*DescInitFn)(void*);
	typedef void (*DescSetItemFn)(void*, uint32_t, uint32_t);
	typedef void (*ExecAddFn)(int32_t*, uintptr_t, const void*);
	typedef void (*DescDtorFn)(void*);

	if (add_amt <= 0 || !slot->currency_slot) return false;
	uint64_t p_hi = *(const volatile uint64_t*)(slot->wallet + 0x20u);
	uint64_t p_lo = *(const volatile uint64_t*)(slot->wallet + 0x28u);
	if (!p_hi || !p_lo) return false;

	cb_cash_raise_slot_cap_locked(slot->currency_slot);

	_Alignas(16) uint8_t desc[0x1c0];
	((DescInitFn)(uintptr_t)GAME_INV_ADD_DESC_INIT)(desc);
	*(uint32_t*)(desc + 0x10u) = 0u;                      /* reason_hash */
	*(uint8_t*)(desc + 0x14u) = 0u;                       /* check_reason = 0 (bypass ban check) */
	*(int64_t*)(desc + 0x18u) = add_amt;                  /* positive quantity to add */
	*(uint64_t*)(desc + 0x90u) = p_hi;                    /* target parent wallet guid_hi */
	*(uint64_t*)(desc + 0x98u) = p_lo;                    /* target parent wallet guid_lo */
	*(uint32_t*)(desc + 0xa0u) = slot->currency_slot;     /* wallet-specific currency_cash slot */
	((DescSetItemFn)(uintptr_t)GAME_INV_ADD_DESC_SET_ITEM)(desc, GAME_INV_DEF_CURRENCY, 1u);

	int32_t invalid_id = *(const volatile int32_t*)(uintptr_t)GAME_INV_INVALID_TXN_ID;
	int32_t txn_id = invalid_id;
	((ExecAddFn)(uintptr_t)GAME_INV_EXEC_ADD_TXN)(&txn_id, slot->cinv, desc);
	((DescDtorFn)(uintptr_t)GAME_INV_ADD_DESC_DTOR)(desc);
	return txn_id != invalid_id;
}

static bool cb_cash_submit_rem_locked(const CashSlot* slot, int64_t rem_amt)
{
	typedef void* (*BuildRemFn)(uintptr_t, uint32_t, const InvRemoveItemDesc*);
	typedef bool (*SubmitFn)(uintptr_t, void*);
	typedef void (*FreeTxnFn)(void*);

	if (rem_amt <= 0 || !cb_valid_ptr(slot->cash_item)) return false;
	uint64_t i_hi = *(const volatile uint64_t*)(slot->cash_item + 0x20u);
	uint64_t i_lo = *(const volatile uint64_t*)(slot->cash_item + 0x28u);
	if (!i_hi || !i_lo) return false;

	InvRemoveItemDesc desc = {
		.vtable = GAME_INV_REM_DESC_VTABLE,
		.unk08 = 0,
		.reason_hash = 0,
		.check_reason = 0,
		.item_guid_hi = i_hi,
		.item_guid_lo = i_lo,
		.quantity = rem_amt,
		.item_def_hash = GAME_INV_DEF_CURRENCY,
		.pad34 = 0,
	};

	void* txn = ((BuildRemFn)(uintptr_t)GAME_INV_BUILD_REM_TXN)(slot->cinv, 0u, &desc);
	if (!cb_valid_ptr((uintptr_t)txn)) return false;
	if (!((SubmitFn)(uintptr_t)GAME_INV_SUBMIT_TXN)(slot->cinv, txn)) {
		uintptr_t vt = *(const volatile uintptr_t*)txn;
		if (cb_valid_ptr(vt)) {
			uintptr_t free_fn = *(const volatile uintptr_t*)(vt + 0x20u);
			if (cb_valid_ptr(free_fn)) ((FreeTxnFn)free_fn)(txn);
		}
		return false;
	}
	return true;
}

static bool cb_cash_modify(uintptr_t ped, int32_t target, int64_t delta)
{
	typedef void (*LockFn)(void*);
	((LockFn)(uintptr_t)GAME_LOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	CashSlot slot = {0};
	bool ok = false;
	if (cb_cash_locate_locked(ped, target, &slot)) {
		if (delta > 0) {
			int64_t add_amt = cb_cash_clamp_add(slot.balance, delta);
			ok = add_amt > 0 && cb_cash_submit_add_locked(&slot, add_amt);
		} else if (delta < 0) {
			int64_t rem_amt = cb_cash_clamp_sub(slot.balance, -delta);
			ok = rem_amt > 0 && cb_cash_submit_rem_locked(&slot, rem_amt);
		}
	}
	((LockFn)(uintptr_t)GAME_UNLOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	return ok;
}

static bool cb_cash_set_exact(uintptr_t ped, int32_t target, int64_t desired)
{
	typedef void (*LockFn)(void*);
	if (desired < 0) desired = 0;
	if (desired > CB_CASH_MAX) desired = CB_CASH_MAX;
	((LockFn)(uintptr_t)GAME_LOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	CashSlot slot = {0};
	bool ok = false;
	if (cb_cash_locate_locked(ped, target, &slot)) {
		if (slot.balance == desired) {
			ok = true;
		} else if (desired > slot.balance) {
			int64_t add_amt = cb_cash_clamp_add(slot.balance, desired - slot.balance);
			ok = add_amt > 0 && cb_cash_submit_add_locked(&slot, add_amt);
		} else {
			int64_t rem_amt = cb_cash_clamp_sub(slot.balance, slot.balance - desired);
			ok = rem_amt > 0 && cb_cash_submit_rem_locked(&slot, rem_amt);
		}
	}
	((LockFn)(uintptr_t)GAME_UNLOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	return ok;
}

static void cb_cash_refresh_text(uintptr_t ped, int32_t target)
{
	typedef void (*LockFn)(void*);
	char buf[32];
	((LockFn)(uintptr_t)GAME_LOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	CashSlot slot = {0};
	bool found = cb_cash_locate_locked(ped, target, &slot);
	((LockFn)(uintptr_t)GAME_UNLOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);

	if (found) {
		cb_format_cash(buf, sizeof(buf), slot.balance);
	} else {
		static const char kMissing[] = "Not ready";
		uint32_t i = 0;
		for (; kMissing[i] && i + 1u < sizeof(buf); ++i) buf[i] = kMissing[i];
		buf[i] = '\0';
	}

	bool changed = false;
	for (uint32_t i = 0; i < sizeof(buf); ++i) {
		if (g_cbCashText[i] != buf[i]) changed = true;
		g_cbCashText[i] = buf[i];
		if (buf[i] == '\0') break;
	}
	if (changed) ++g_rev;
}

/* ---- Vehicle Tracker Removal & Claim Personal Vehicle (Page 37) ------------------------- */

static uintptr_t cb_resolve_current_veh(Entity ped_ent, Entity* out_car, uintptr_t fallback_veh)
{
	Entity car = cb_current_veh_entity(ped_ent);
	uintptr_t resolved = 0;
	if (cb_entity_valid(car)) {
		uintptr_t p = ((uintptr_t (*)(Entity*))(uintptr_t)GAME_ENTITY_FROM_HANDLE)(&car);
		if (cb_valid_ptr(p)) resolved = p;
	}
	if (!resolved && cb_valid_ptr(fallback_veh)) {
		resolved = fallback_veh;
		uint64_t scr[2] = {0, 0};
		((void (*)(uintptr_t, uint64_t*, int))(uintptr_t)GAME_HANDLE_FROM_ENTITY)(resolved, scr, 2);
		car.slot[0] = scr[0];
		car.slot[1] = scr[1];
	}
	if (out_car) *out_car = car;
	return resolved;
}

static bool cb_inv_try_add_pv_locked(uintptr_t ped, uint32_t rec_b0, uint8_t* rec_ptr)
{
	typedef void (*DescInitFn)(void*);
	typedef void (*DescSetItemFn)(void*, uint32_t, uint32_t);
	typedef void (*ExecAddFn)(int32_t*, uintptr_t, const void*);
	typedef void (*DescDtorFn)(void*);

	if (!rec_b0) return false;
	uintptr_t db = *(const volatile uintptr_t*)(uintptr_t)GAME_INV_ITEM_DB;
	if (!cb_valid_ptr(db)) return false;
	uint16_t db_cnt = *(const volatile uint16_t*)(db + 0x60u);
	uintptr_t db_arr = *(const volatile uintptr_t*)(db + 0x58u);
	if (!cb_valid_ptr(db_arr) || db_cnt == 0 || db_cnt > 60000u) return false;

	uint32_t veh_def = cb_inv_find_veh_def_in_db((const uint8_t*)db_arr, db_cnt, rec_b0);
	if (!veh_def) return false;

	uintptr_t mgr = *(const volatile uintptr_t*)(uintptr_t)GAME_INVENTORY_MANAGER;
	if (!cb_valid_ptr(mgr)) return false;
	uintptr_t cinv = cb_inv_active_cinv(mgr, ped);
	if (!cb_valid_ptr(cinv)) return false;
	uintptr_t tree = *(const volatile uintptr_t*)(cinv + 0x10u);
	if (!cb_valid_ptr(tree)) return false;
	uintptr_t root = *(const volatile uintptr_t*)(tree + 0x70u);
	if (!cb_valid_ptr(root)) return false;

	uintptr_t veh_root = cb_inv_find_child(root, GAME_INV_DEF_VEH_ROOT, GAME_INV_SLOT_VEH_ROOT);
	if (!veh_root) veh_root = cb_inv_find_child(root, GAME_INV_DEF_VEH_ROOT, 0u);
	uintptr_t pv_cont = cb_inv_find_child(veh_root, GAME_INV_DEF_PV_CONTAINER, GAME_INV_SLOT_PV_CONTAINER);
	if (!pv_cont) pv_cont = cb_inv_find_child(veh_root, GAME_INV_DEF_PV_CONTAINER, 0u);
	if (!cb_valid_ptr(pv_cont)) return false;

	/* Never overwrite an existing story Personal Vehicle item in slot 0x2255fa35. */
	uintptr_t existing = cb_inv_find_child(pv_cont, 0u, GAME_INV_SLOT_PV_ITEM);
	if (cb_valid_ptr(existing)) return false;

	uint64_t p_hi = *(const volatile uint64_t*)(pv_cont + 0x20u);
	uint64_t p_lo = *(const volatile uint64_t*)(pv_cont + 0x28u);
	if (!p_hi || !p_lo) return false;

	_Alignas(16) uint8_t desc[0x1c0];
	((DescInitFn)(uintptr_t)GAME_INV_ADD_DESC_INIT)(desc);
	*(uint32_t*)(desc + 0x10u) = 0u;
	*(uint8_t*)(desc + 0x14u) = 0u;
	*(int64_t*)(desc + 0x18u) = 1;
	*(uint64_t*)(desc + 0x90u) = p_hi;
	*(uint64_t*)(desc + 0x98u) = p_lo;
	*(uint32_t*)(desc + 0xa0u) = GAME_INV_SLOT_PV_ITEM;
	((DescSetItemFn)(uintptr_t)GAME_INV_ADD_DESC_SET_ITEM)(desc, veh_def, 1u);

	int32_t invalid_id = *(const volatile int32_t*)(uintptr_t)GAME_INV_INVALID_TXN_ID;
	int32_t txn_id = invalid_id;
	((ExecAddFn)(uintptr_t)GAME_INV_EXEC_ADD_TXN)(&txn_id, cinv, desc);
	((DescDtorFn)(uintptr_t)GAME_INV_ADD_DESC_DTOR)(desc);
	if (txn_id == invalid_id) return false;

	uintptr_t added = cb_inv_find_child(pv_cont, veh_def, GAME_INV_SLOT_PV_ITEM);
	if (!cb_valid_ptr(added) || !rec_ptr) return false;
	cb_buf_wr64(rec_ptr + 0xb8u, *(const volatile uint64_t*)(added + 0x20u));
	cb_buf_wr64(rec_ptr + 0xc0u, *(const volatile uint64_t*)(added + 0x28u));
	return true;
}

/* Kyty : lire *(tp + 0x10) pour chaque valeur du tas peut tomber dans une zone interdite, et le jeu plante.
 * inject.py cherche donc les 4 types utiles au moment ou il pose le menu et les ecrit ici (0 : pas trouve) :
 * adresse du type, empreinte. Le menu compare les adresses sans jamais les lire. */
#define KYTY_TYPES UINT64_C(0x2A0030000000)
static uint64_t kyty_type_hash(uint64_t tp)
{
	const uint64_t* t = (const uint64_t*)(uintptr_t)KYTY_TYPES;
	for (int i = 0; i < 4; ++i)
		if (t[i * 2] && t[i * 2] == tp) return t[i * 2 + 1];
	return 0;
}

/* Scan pscript heap under GAME_SCRIPT_LOCK using live RAGE RTTI TypeInfo hashes (*(uint64_t*)(tp + 0x10)). */
static uint8_t* cb_pscript_scan_locked(Entity car, uint8_t** out_pv_table, int* out_trk_cleared)
{
	if (out_pv_table) *out_pv_table = NULL;
	if (out_trk_cleared) *out_trk_cleared = 0;

	uintptr_t base = *(const volatile uintptr_t*)(uintptr_t)GAME_PSCRIPT_HEAP_BASE;
	uint64_t used = *(const volatile uint64_t*)(uintptr_t)GAME_PSCRIPT_HEAP_USED;
	if (!cb_valid_ptr(base) || used < 0x1f8u || used > 0x2000000u) return NULL;

	uint8_t* heap = (uint8_t*)base;
	uint8_t* found_rec = NULL;
	for (size_t off = 0; off + 0x40u <= (size_t)used; off += 8u) {
		uint8_t* obj = heap + off;
		uint64_t tp = cb_buf_rd64(obj);
		if (tp < UINT64_C(0x80000000000) || tp >= UINT64_C(0x82000000000) || (tp & 7u) != 0u) continue;
		uint64_t thash = kyty_type_hash(tp);
		if (thash == GAME_PSCRIPT_THASH_VEH_RECORD && off + 0x1f4u <= (size_t)used) {
			if (cb_buf_rd64(obj + 0xf8u) == car.slot[0] && cb_buf_rd64(obj + 0x100u) == car.slot[1]) {
				found_rec = obj;
			}
		} else if (thash == GAME_PSCRIPT_THASH_PV_TABLE && out_pv_table && !*out_pv_table) {
			*out_pv_table = obj;
		} else if ((thash == GAME_PSCRIPT_THASH_TRK_TASK || thash == GAME_PSCRIPT_THASH_TRK_CTRL) && out_trk_cleared) {
			/* Clear active script tracker target if pointing at our 128-bit vehicle handle. */
			for (size_t f = 0x08u; f + 16u <= 0x60u && off + f + 16u <= (size_t)used; f += 8u) {
				if (cb_buf_rd64(obj + f) == car.slot[0] && cb_buf_rd64(obj + f + 8u) == car.slot[1]) {
					cb_buf_wr64(obj + f, 0u);
					cb_buf_wr64(obj + f + 8u, 0u);
					++(*out_trk_cleared);
				}
			}
		}
	}
	if (!found_rec) found_rec = cb_find_unique_veh_record(heap, (size_t)used, car.slot);
	return found_rec;
}

static void cb_request_tracker_off(Entity car)
{
	(void)nat3(NATIVE_SET_VEHICLE_HAS_TRACKER, car.slot[0], car.slot[1], 0u);
	(void)nat3(NATIVE_SET_VEHICLE_ALARM, car.slot[0], car.slot[1], 0u);
}

/* Strip installed tracker VehicleItem entries (category == 0x8c570222 or any of the 6 verified tracker hashes)
 * via RemoveVehCustomItem (0x03144e80) + NATIVE_0xBAF45734DD937C4E + comp09 + pscript cleanup. */
static bool cb_veh_strip_trackers_ex(uintptr_t veh_hint, bool silent_when_clean)
{
	typedef void (*LockFn)(void*);
	typedef uint8_t* (*GetCustomCompFn)(uint32_t);
	typedef void (*RemoveCustomFn)(uint8_t*, uint32_t, int);

	Entity car = {{0, 0}};
	uintptr_t veh_ptr = cb_resolve_current_veh(cb_player_entity(), &car, veh_hint);
	if (!veh_ptr || !cb_entity_valid(car)) {
		if (!silent_when_clean) cb_hud_ticker("Failed: get in a vehicle or move closer");
		return false;
	}

	uint32_t vh = *(const volatile uint32_t*)(veh_ptr + CB_PED_HANDLE_OFF);
	if (!vh || ((vh >> 17) & 0x1fu) != 2u) {
		if (!silent_when_clean) cb_hud_ticker("Failed: invalid target");
		return false;
	}

	uint32_t removed_hashes[16] = {0};
	uint32_t removed_cnt = 0;
	uint32_t primary_hash = 0;
	int script_cleared = 0;

	((LockFn)(uintptr_t)GAME_LOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	uint8_t* custom_comp = ((GetCustomCompFn)(uintptr_t)GAME_VEHICLE_DATA_LOOKUP)(vh);
	if (cb_valid_ptr((uintptr_t)custom_comp)) {
		uint32_t n = *(const volatile uint32_t*)(custom_comp + 0x304u);
		uint8_t* const* items = *(uint8_t* const* const volatile*)(custom_comp + 0x308u);
		if (cb_valid_ptr((uintptr_t)items) && n > 0u && n <= 1024u) {
			for (uint32_t i = 0; i < n && removed_cnt < 16u; ++i) {
				const uint8_t* def = items[i];
				if (!cb_valid_ptr((uintptr_t)def)) continue;
				uint32_t ih = *(const volatile uint32_t*)(def + 0x1cu);
				const uint8_t* cat_obj = *(const uint8_t* const volatile*)(def + 0x10u);
				uint32_t cat_h = cb_valid_ptr((uintptr_t)cat_obj) ? *(const volatile uint32_t*)(cat_obj + 0x0cu) : 0u;
				if (cat_h == GAME_VEH_CAT_TRACKER || cb_is_tracker_item_hash(ih)) {
					bool dup = false;
					for (uint32_t k = 0; k < removed_cnt; ++k) {
						if (removed_hashes[k] == ih) { dup = true; break; }
					}
					if (!dup && ih) {
						removed_hashes[removed_cnt++] = ih;
						if (!primary_hash) primary_hash = ih;
					}
				}
			}
		}
		for (uint32_t k = 0; k < removed_cnt; ++k) {
			((RemoveCustomFn)(uintptr_t)GAME_REMOVE_VEH_CUSTOM_ITEM)(custom_comp, removed_hashes[k], 0);
		}
		if (removed_cnt == 0u && !silent_when_clean) {
			/* Manual sweep fallback across all 6 verified tracker item definitions */
			static const uint32_t kAll6[6] = {
				GAME_TRACKER_BASIC, GAME_TRACKER_ADVANCED, GAME_TRACKER_ALARM,
				GAME_TRACKER_MILITARY, GAME_TRACKER_AIRCRAFT, GAME_TRACKER_VARIANT6,
			};
			for (unsigned k = 0; k < 6u; ++k) {
				((RemoveCustomFn)(uintptr_t)GAME_REMOVE_VEH_CUSTOM_ITEM)(custom_comp, kAll6[k], 0);
			}
		}
	}

	cb_comp09_clear_tracker_flags((uint8_t*)cb_veh_comp09(veh_ptr));
	uint8_t* rec = cb_pscript_scan_locked(car, NULL, &script_cleared);
	if (rec) rec[0x10eu] = 0u;
	((LockFn)(uintptr_t)GAME_UNLOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);

	for (uint32_t k = 0; k < removed_cnt; ++k) {
		(void)nat3(NATIVE_0xBAF45734DD937C4E, car.slot[0], car.slot[1], removed_hashes[k]);
	}
	cb_request_tracker_off(car);

	if (removed_cnt > 0u) {
		char msg[96];
		static const char kPfx[] = "Trackers removed: ";
		const char* nm = cb_tracker_item_cn_name(primary_hash);
		uint32_t p = 0;
		for (uint32_t i = 0; kPfx[i] && p + 1u < sizeof(msg); ++i) msg[p++] = kPfx[i];
		for (uint32_t i = 0; nm[i] && p + 1u < sizeof(msg); ++i) msg[p++] = nm[i];
		msg[p] = '\0';
		cb_hud_ticker(msg);
		return true;
	}
	if (!silent_when_clean) {
		cb_hud_ticker("Tracker and alarm cleared (nothing left)");
		return true;
	}
	return script_cleared > 0;
}

static bool cb_veh_clear_tracker(uintptr_t veh_hint)
{
	return cb_veh_strip_trackers_ex(veh_hint, false);
}

static uint32_t cb_active_protag_owner_hash(uintptr_t ped)
{
	if (!cb_valid_ptr(ped)) return GAME_CHAR_HASH_JASON;
	uintptr_t model = *(const volatile uintptr_t*)(ped + 0x20u);
	if (cb_valid_ptr(model) && *(const volatile uint32_t*)(model + 0x21cu) == GAME_MODEL_HASH_LUCIA) {
		return GAME_CHAR_HASH_LUCIA;
	}
	return GAME_CHAR_HASH_JASON;
}

static bool cb_veh_claim_personal(uintptr_t ped, uintptr_t veh_hint)
{
	typedef void (*LockFn)(void*);
	Entity ped_ent = cb_player_entity();
	Entity car = {{0, 0}};
	uintptr_t veh_ptr = cb_resolve_current_veh(ped_ent, &car, veh_hint);
	if (!ped || !veh_ptr || !cb_entity_valid(car) || !cb_entity_valid(ped_ent)) {
		cb_hud_ticker("Failed: get in the vehicle first");
		return false;
	}

	/* 1. Strip any installed tracker item & alarm first so the claimed vehicle is clean. */
	(void)cb_veh_strip_trackers_ex(veh_ptr, true);

	/* 2. Apply comp09 PV flags, pscript VehRecord + PVSlotTable Slot 0 promotion, and optional CInventory entry. */
	uint32_t owner_hash = cb_active_protag_owner_hash(ped);
	((LockFn)(uintptr_t)GAME_LOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	(void)cb_comp09_claim_pv_flags((uint8_t*)cb_veh_comp09(veh_ptr),
	    *(const volatile uint32_t*)(veh_ptr + CB_PED_HANDLE_OFF));

	uint8_t* pv_tbl = NULL;
	uint8_t* rec = cb_pscript_scan_locked(car, &pv_tbl, NULL);
	if (rec) {
		(void)cb_inv_try_add_pv_locked(ped, cb_buf_rd32(rec + 0xb0u), rec);
		cb_veh_record_apply_pv(rec, owner_hash);
	}
	if (pv_tbl) {
		cb_pscript_promote_pv_slot0(pv_tbl, car.slot);
	}
	((LockFn)(uintptr_t)GAME_UNLOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);

	/* 3. Always run engine ownership & player-vehicle registration natives! */
	(void)nat3(NATIVE_SET_VEHICLE_DOORS_LOCKED, car.slot[0], car.slot[1], 1u);
	(void)nat4(NATIVE_SET_VEHICLE_OWNER_PED, car.slot[0], car.slot[1], ped_ent.slot[0], ped_ent.slot[1]);
	(void)nat4(NATIVE_REGISTER_PLAYER_VEHICLE, 0u, car.slot[0], car.slot[1], 1u);
	(void)pv_scan();

	cb_hud_ticker("Vehicle registered to you (use a garage to save it)");
	return true;
}

/* ---- Extra Features: Max All Stats, Engine Toggle, Chaos, Bookmarks & Quick GPS --------- */

static bool cb_apply_max_all_stats(uintptr_t ped)
{
	typedef void (*SetStatFn)(void*, int32_t);
	int updated = 0;

	uintptr_t mgr = *(const volatile uintptr_t*)(uintptr_t)GAME_STAT_MGR_GLOBAL;
	if (cb_valid_ptr(mgr)) {
		uint8_t* arr = *(uint8_t* const volatile*)mgr;
		uint32_t stride = *(const volatile uint32_t*)(mgr + 0x08u);
		if (cb_valid_ptr((uintptr_t)arr) && stride >= 0x138u && stride <= 0x1000u) {
			static const uint16_t kOff100[5] = {0x30u, 0x120u, 0x118u, 0x38u, 0x128u};
			static const uint16_t kOff75[2]  = {0x40u, 0x130u};
			for (uint32_t i = 0; i < 2u; ++i) {
				uint8_t* ch = arr + (uintptr_t)i * stride;
				if (*(const volatile uint64_t*)(ch + 0x08u) == 0u) continue;
				for (unsigned k = 0; k < 5u; ++k) {
					void* sub = *(void* const volatile*)(ch + kOff100[k]);
					if (cb_valid_ptr((uintptr_t)sub)) {
						((SetStatFn)(uintptr_t)GAME_SET_STAT_VALUE)(sub, 100);
						++updated;
					}
				}
				for (unsigned k = 0; k < 2u; ++k) {
					void* sub = *(void* const volatile*)(ch + kOff75[k]);
					if (cb_valid_ptr((uintptr_t)sub)) {
						((SetStatFn)(uintptr_t)GAME_SET_STAT_VALUE)(sub, 75);
						++updated;
					}
				}
			}
		}
	}

	if (cb_set_relationship(100)) {
		g_cbRelLevel = 100;
		++updated;
	}
	if (cb_write_crim_profile(GAME_CHAR_HASH_JASON, 10, 0)) {
		g_cbCrimJasonTier = CB_CRIM_TIER_PRO;
		g_cbCrimJasonVal = 10;
		++updated;
	}
	if (cb_write_crim_profile(GAME_CHAR_HASH_LUCIA, 10, 0)) {
		g_cbCrimLuciaTier = CB_CRIM_TIER_PRO;
		g_cbCrimLuciaVal = 10;
		++updated;
	}
	if (ped && cb_apply_max_health(ped, 1000)) {
		g_cbMaxHealth = 1000;
		++updated;
	}
	if (updated > 0) {
		++g_rev;
		cb_hud_ticker("Jason and Lucia: all stats maxed");
		return true;
	}
	return false;
}

static bool cb_veh_toggle_engine(uintptr_t veh_hint)
{
	typedef void (*SetEngFn)(void*, bool, bool, bool, float);
	static uintptr_t last_veh;
	static bool engine_off;

	Entity car = {{0, 0}};
	uintptr_t vptr = cb_resolve_current_veh(cb_player_entity(), &car, veh_hint);
	if (!vptr || !cb_entity_valid(car)) return false;

	if (vptr != last_veh) {
		last_veh = vptr;
		engine_off = true;
	} else {
		engine_off = !engine_off;
	}
	bool want_on = !engine_off;
	((SetEngFn)(uintptr_t)GAME_SET_VEH_ENGINE_ON_DIRECT)((void*)vptr, want_on, true, !want_on, 0.0f);
	(void)nat5(NATIVE_SET_VEHICLE_ENGINE_ON, car.slot[0], car.slot[1], want_on ? 1u : 0u, 1u, want_on ? 0u : 1u);
	cb_hud_ticker(want_on ? "Engine started" : "Engine stopped");
	return true;
}

typedef struct CloneArg {
	uint64_t zero_buf, vtbl_a, vtbl_b, vtbl_a2;
} CloneArg;

static bool cb_spawn_player_clone(uintptr_t ped)
{
	typedef uint32_t (*SpawnCloneFn)(void*, int, int, int, int, int, CloneArg, CloneArg);
	static uint8_t clone_buf[64];
	if (!cb_valid_ptr(ped)) return false;
	for (unsigned i = 0; i < sizeof(clone_buf); ++i) clone_buf[i] = 0;
	CloneArg c = {(uint64_t)(uintptr_t)clone_buf, GAME_CLONE_VTBL_A, GAME_CLONE_VTBL_B, GAME_CLONE_VTBL_A};
	uint32_t h = ((SpawnCloneFn)(uintptr_t)GAME_SPAWN_PED_CLONE)((void*)ped, 1, 0, 0, 0, 0x21, c, c);
	if (h != 0u && (h & 0x1ffffu) != 0x1ffffu) {
		cb_hud_ticker("Clone created");
		return true;
	}
	return false;
}

static void cb_spawn_meteor_explosion(float x, float y, float z, int32_t type)
{
	typedef void (*ExplodeFn)(void*, int, int);
	typedef void (*ExplodeRelFn)(void*, void**);
	_Alignas(32) uint8_t desc[0x150];
	for (unsigned i = 0; i < sizeof(desc); ++i) desc[i] = 0;
	*(int32_t*)(desc + 0x00u) = type;
	*(float*)(desc + 0x10u) = x;
	*(float*)(desc + 0x14u) = y;
	*(float*)(desc + 0x18u) = z;
	*(float*)(desc + 0x3cu) = 1.0f;
	*(float*)(desc + 0x40u) = 1.0f;
	*(uint64_t*)(desc + 0x48u) = UINT64_C(0xbf8000003f800000);
	*(float*)(desc + 0x68u) = 1.0f;
	*(uint64_t*)(desc + 0x84u) = UINT64_C(0x00000000ffffffff);
	*(uint64_t*)(desc + 0x90u) = UINT64_C(0x27f25c0e00000000);
	*(uint32_t*)(desc + 0xa8u) = UINT32_C(0xfffcffff);
	*(int32_t*)(desc + 0xb4u) = -1;
	*(int32_t*)(desc + 0xb8u) = -1;
	*(int32_t*)(desc + 0xbcu) = -1;
	*(uint64_t*)(desc + 0xc0u) = UINT64_C(0x00000008ffffffff);
	*(float*)(desc + 0x10cu) = 1.0f;
	*(float*)(desc + 0x110u) = 1.0f;
	*(float*)(desc + 0x114u) = 1.0f;
	*(int8_t*)(desc + 0x128u) = -1;
	*(uint8_t*)(desc + 0x137u) = 1u;
	*(int32_t*)(desc + 0x13cu) = -1;

	((ExplodeFn)(uintptr_t)GAME_SPAWN_EXPLOSION)(desc, 1, 6);
	static const uint16_t kRelSlots[4] = {0x20u, 0x28u, 0x30u, 0x70u};
	for (unsigned i = 0; i < 4u; ++i) {
		void** slot = (void**)(void*)(desc + kRelSlots[i]);
		if (*slot) ((ExplodeRelFn)(uintptr_t)GAME_PED_REQUEST_RELEASE)(*slot, slot);
	}
}

static bool cb_explode_nearby_vehicles(uintptr_t ped, uintptr_t skip_veh)
{
	if (!cb_valid_ptr(ped)) return false;
	Entity owner = cb_player_entity();
	if (!cb_entity_valid(owner)) return false;

	uint8_t* vpool = *(uint8_t**)(uintptr_t)GAME_VEHICLE_POOL;
	if (!cb_valid_ptr((uintptr_t)vpool)) return false;
	uint8_t* vbase = *(uint8_t**)vpool;
	uint32_t vstride = *(uint32_t*)(vpool + 8u);
	uint32_t vcap = *(uint32_t*)(vpool + 0x0cu);
	uint32_t* vslots = *(uint32_t**)(vpool + 0x20u);
	if (!cb_valid_ptr((uintptr_t)vbase) || !cb_valid_ptr((uintptr_t)vslots) || !vstride || vcap > 4096u) return false;

	float origin[3];
	cb_entity_pos((const uint8_t*)ped, origin);
	int hits = 0;
	for (uint32_t i = 0; i < vcap && hits < 14; ++i) {
		if ((vslots[i] & 0x1ffffu) != 0x1ffffu) continue;
		uint8_t* v = vbase + (uintptr_t)vstride * i;
		if ((uintptr_t)v == skip_veh || v[0x30u] != 2u) continue;
		float p[3];
		cb_entity_pos(v, p);
		float dx = p[0] - origin[0], dy = p[1] - origin[1], dz = p[2] - origin[2];
		float d2 = dx * dx + dy * dy + dz * dz;
		if (d2 < 9.0f || d2 > 45.0f * 45.0f) continue;
		cb_add_explosion(owner, p[0], p[1], p[2] + 0.4f, 7);
		++hits;
	}
	return hits > 0;
}

static void cb_chaos_tick(uintptr_t ped, uintptr_t veh)
{
	static uint32_t rng = UINT32_C(0x9e3779b9);
	if (!cb_valid_ptr(ped)) return;

	if (g_cbMeteorShower && ((uint32_t)g_frame % 18u) == 0u) {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		float origin[3];
		cb_entity_pos((const uint8_t*)ped, origin);
		float rx = (float)((int32_t)(rng % 84u) - 42);
		float ry = (float)((int32_t)((rng >> 8) % 84u) - 42);
		if (rx * rx + ry * ry < 144.0f) rx += (rx >= 0.0f ? 15.0f : -15.0f);
		cb_spawn_meteor_explosion(origin[0] + rx, origin[1] + ry, origin[2] + 1.2f, 0);
	}

	if (g_cbBlackHole && ((uint32_t)g_frame % 3u) == 0u) {
		uint8_t* vpool = *(uint8_t**)(uintptr_t)GAME_VEHICLE_POOL;
		if (!cb_valid_ptr((uintptr_t)vpool)) return;
		uint8_t* vbase = *(uint8_t**)vpool;
		uint32_t vstride = *(uint32_t*)(vpool + 8u);
		uint32_t vcap = *(uint32_t*)(vpool + 0x0cu);
		uint32_t* vslots = *(uint32_t**)(vpool + 0x20u);
		if (!cb_valid_ptr((uintptr_t)vbase) || !cb_valid_ptr((uintptr_t)vslots) || !vstride || vcap > 4096u) return;

		float origin[3];
		cb_entity_pos((const uint8_t*)ped, origin);
		const float* fwd = (const float*)(ped + 0x50u);
		float tx = origin[0] + fwd[0] * 15.0f;
		float ty = origin[1] + fwd[1] * 15.0f;
		float tz = origin[2] + 5.0f;

		int pulled = 0;
		for (uint32_t i = 0; i < vcap && pulled < 12; ++i) {
			if ((vslots[i] & 0x1ffffu) != 0x1ffffu) continue;
			uint8_t* v = vbase + (uintptr_t)vstride * i;
			if ((uintptr_t)v == veh || v[0x30u] != 2u) continue;
			float vp[3];
			cb_entity_pos(v, vp);
			float dx = vp[0] - origin[0], dy = vp[1] - origin[1], dz = vp[2] - origin[2];
			if (dx * dx + dy * dy + dz * dz > 65.0f * 65.0f) continue;

			float vx = tx - vp[0], vy = ty - vp[1], vz = tz - vp[2];
			float d = cb_sqrt(vx * vx + vy * vy + vz * vz);
			if (d > 2.5f) {
				float inv = 26.0f / d;
				cb_apply_phys_vel((uintptr_t)v, vx * inv, vy * inv, vz * inv);
			} else {
				cb_apply_phys_vel((uintptr_t)v, 0.0f, 0.0f, 2.0f);
			}
			++pulled;
		}
	}
}

static bool cb_warp_up_50m(uintptr_t ped)
{
	Entity ped_ent = cb_player_entity();
	if (!cb_entity_valid(ped_ent) || !cb_valid_ptr(ped)) return false;
	uint64_t cargs[3] = {ped_ent.slot[0], ped_ent.slot[1], 1u};
	NativeVector3 pos = nat_vec3(NATIVE_GET_ENTITY_COORDS, cargs, 3);
	cb_grant_fall_protection(ped, 600u);
	Entity car = cb_current_veh_entity(ped_ent);
	Entity tgt = cb_entity_valid(car) ? car : ped_ent;
	uint64_t sargs[8] = {
		tgt.slot[0], tgt.slot[1],
		nat_vec_xy(pos.x, pos.y), nat_float(pos.z + 50.0f),
		nat_float(1e9f), 0u, 0u, 0u,
	};
	(void)nat_call(GAME_ENTITY_SET_POSITION, sargs, 8);
	return true;
}

static bool cb_clear_native_waypoint(void)
{
	typedef void (*LockFn)(void*);
	typedef void (*ClearWpFn)(void*, int, int, int);
	void* wp_mgr = *(void* const volatile*)(uintptr_t)GAME_WAYPOINT_MGR;
	if (!cb_valid_ptr((uintptr_t)wp_mgr)) return false;
	((LockFn)(uintptr_t)GAME_LOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	*(volatile uint8_t*)(uintptr_t)GAME_MAP_SCRIPT_FLAG = 1u;
	((ClearWpFn)(uintptr_t)GAME_CLEAR_WAYPOINT_DIRECT)(wp_mgr, 0, 0, 0);
	((LockFn)(uintptr_t)GAME_UNLOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	cb_hud_ticker("GPS route cleared");
	return true;
}

static bool cb_match_blip_cat(uint32_t st, uint32_t h110, uint32_t base_h, int cat)
{
	switch (cat) {
	case 0: /* 改车行 / 喷漆行 */
		return st == 0x40523e2eu || st == 0x79b23f08u || st == 0x81d65f88u ||
		       st == 0x483bbfabu || st == 0x4fdc4a20u || st == 0x0f7779e7u || h110 == 0xa7bce98fu;
	case 1: /* 安全屋 / 旅馆 */
		return st == 0x9386a142u || st == 0x2acf9578u || h110 == 0xfc265f46u;
	case 2: /* 武器店 / 靶场 */
		return st == 0x66db6f9du || st == 0x018af01du;
	case 3: /* 加油站 / 充电桩 */
		return st == 0x6a226e4eu || st == 0x9e25e68du;
	case 4: /* 主线 / 支线任务点 */
		return base_h == 0xf888671cu || h110 == 0xd747071fu || h110 == 0xb73ea7d6u || h110 == 0x59f93835u;
	case 5: /* 典当行 / 超市 / ATM */
		return st == 0x6a1df6abu || st == 0x9af6be37u || st == 0xb3bc59b5u ||
		       st == 0x48b01986u || st == 0xd78f60f5u || st == 0x51b0943eu ||
		       st == 0xb3a91e6du || h110 == 0x1f5e72fdu;
	case 6: /* 服装店 */
		return st == 0xb6f0d362u || st == 0x65faedadu || st == 0x31e11456u ||
		       st == 0x3b82b0c7u || st == 0xf33ec03au;
	case 7: /* 理发 / 纹身店 */
		return st == 0x93b89d7cu || st == 0xb634c66cu;
	case 8: /* 街头赛事 / 夜店酒吧 */
		return st == 0x65ac0c8eu || st == 0x306259fbu || st == 0x05eae21eu ||
		       st == 0xea1316fdu || st == 0xae979184u || st == 0x9bc02faau ||
		       st == 0x7fec961bu || st == 0x9fb3e473u || st == 0x7ae756e4u ||
		       st == 0x2466d4d8u || st == 0x202ededfu || st == 0xe23eaedcu ||
		       st == 0x7602fcd1u || st == 0xa0363997u || st == 0xfbe40359u;
	default:
		return false;
	}
}

static bool cb_quick_gps_act(uintptr_t ped, int cat)
{
	typedef void (*LockFn)(void*);
	typedef void (*SetWpFn)(void*, const void*, cb_v4f, float);

	if (!cb_valid_ptr(ped)) return false;
	uintptr_t pool = *(const volatile uintptr_t*)(uintptr_t)GAME_BLIP_POOL;
	uintptr_t mgr  = *(const volatile uintptr_t*)(uintptr_t)GAME_BLIP_MANAGER;
	if (!cb_valid_ptr(pool) || !cb_valid_ptr(mgr)) return false;

	uintptr_t arr = *(const volatile uintptr_t*)(pool + 0x00u);
	uint32_t stride = *(const volatile uint32_t*)(pool + 0x08u);
	uint32_t cap = *(const volatile uint32_t*)(pool + 0x0cu);
	const uint32_t* pflags = *(const uint32_t* const volatile*)(pool + 0x20u);
	uint32_t amask = *(const volatile uint32_t*)(pool + 0x28u);
	if (!cb_valid_ptr(arr) || !cb_valid_ptr((uintptr_t)pflags) || stride < 0x150u || stride > 0x400u ||
	    cap == 0u || cap > 4096u)
		return false;

	const uint32_t* vis_bits = (const uint32_t*)(mgr + 0xa98u);
	float ppos[3];
	cb_entity_pos((const uint8_t*)ped, ppos);

	bool found = false;
	float best_d2 = 1e30f;
	float bx_best = 0.0f, by_best = 0.0f, bz_best = 0.0f;

	for (uint32_t i = 0; i < cap; ++i) {
		if ((vis_bits[i >> 5] & (1u << (i & 31u))) == 0u) continue;
		if (((~pflags[i]) & amask) != 0u) continue;
		const uint8_t* blip = (const uint8_t*)(arr + (uintptr_t)i * stride);
		if (blip[0x14au] != 0u) continue;
		uint32_t col = *(const uint32_t*)(blip + 0xf0u);
		if (col == UINT32_C(0xff404040)) continue;

		float bx = *(const float*)(blip + 0xd0u);
		float by = *(const float*)(blip + 0xd4u);
		float bz = *(const float*)(blip + 0xd8u);
		if (!(bx > -20000.0f && bx < 20000.0f && by > -20000.0f && by < 20000.0f)) continue;
		if (bx > -1.0f && bx < 1.0f && by > -1.0f && by < 1.0f) continue;

		uint32_t st = *(const uint32_t*)(blip + 0x100u);
		uint32_t h110 = *(const uint32_t*)(blip + 0x110u);
		uintptr_t sp = *(const uintptr_t*)(blip + 0xe0u);
		uint32_t base_h = cb_valid_ptr(sp) ? *(const uint32_t*)(sp + 0x54u) : 0u;
		if (!cb_match_blip_cat(st, h110, base_h, cat)) continue;

		float dx = bx - ppos[0], dy = by - ppos[1];
		float d2 = dx * dx + dy * dy;
		if (d2 < best_d2) {
			best_d2 = d2;
			bx_best = bx;
			by_best = by;
			bz_best = bz;
			found = true;
		}
	}

	if (!found) {
		cb_hud_ticker("Quick GPS: no place of this type unlocked");
		return false;
	}

	if (g_qgpsMode == 1) {
		g_tpSaved[0] = bx_best;
		g_tpSaved[1] = by_best;
		g_tpSaved[2] = bz_best;
		g_tpReq = 16;
		cb_hud_ticker("Quick GPS: teleporting");
		return true;
	}

	void* wp_mgr = *(void* const volatile*)(uintptr_t)GAME_WAYPOINT_MGR;
	if (!cb_valid_ptr((uintptr_t)wp_mgr)) return false;
	((LockFn)(uintptr_t)GAME_LOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	*(volatile uint8_t*)(uintptr_t)GAME_MAP_SCRIPT_FLAG = 1u;
	cb_v4f xy = {bx_best, by_best, 0.0f, 0.0f};
	((SetWpFn)(uintptr_t)GAME_SET_NEW_WAYPOINT_DIRECT)(wp_mgr, NULL, xy, bz_best);
	((LockFn)(uintptr_t)GAME_UNLOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	cb_hud_ticker("Quick GPS: route set on the map");
	return true;
}

static void cb_disable_all_cheats(void)
{
	g_cbGod = 0;
	g_cbStamina = 0;
	g_cbInfFocus = 0;
	g_cbAmmo = 0;
	g_cbNeverWanted = 0;
	g_cbNoMoneyDec = 0;
	g_cbDismember100 = 0;
	g_cbExplDismember = 0;
	g_cbGoreBodies = 0;
	g_cbPoliceIgnore = 0;
	g_cbAutoRepair = 0;
	g_cbSuperJump = 0;
	g_cbSuperSprint = 0;
	g_cbMoonGrav = 0;
	g_cbNoFall = 0;
	g_cbInvisible = 0;
	g_cbFreezePos = 0;
	g_cbRunSpeed = 100;
	g_cbNoClip = 0;
	g_cbInfBreath = 0;
	g_cbAutoClean = 0;
	g_cbMeteorShower = 0;
	g_cbBlackHole = 0;
	g_wpnNoReload = 0;
	g_vGod = 0;
	g_vTyres = 0;
	g_vInfFuel = 0;
	g_vPowerMult = 0;
	g_vGravityMode = 0;
	g_vHornBoost = 0;
	g_vJumpKey = 0;
	g_vLowStance = 0;
	g_vRainbow = 0;
	g_vAutoClearTracker = 0;
	g_vSpeedoHud = 0;
	g_tmFreeze = 0;
	g_tmTimelapse = 0;
	++g_rev;
	cb_hud_ticker("All cheats turned off");
}

/* ---- atomic eboot patch manager --------------------------------------------------------- */

static int cb_patch_state(int patch)
{
	int seen_patched = 0, seen_original = 0;
	for (int i = 0; i < COMBAT_SITE_COUNT; ++i) {
		const CombatSite* site = &combat_sites[i];
		if (site->patch != patch) continue;
		const uint8_t* mem = cb_mem(site->offset);
		if (!site->is_hook) {
			int all_zero = 1, matches_ours = 1;
			for (uint32_t b = 0; b < site->size; ++b) {
				if (mem[b] != 0) all_zero = 0;
				if (mem[b] != cb_bytes[i].patched[b]) matches_ours = 0;
			}
			if (!all_zero && !matches_ours) return -1;
			continue;
		}
		int patched = 1, original = 1;
		for (uint32_t b = 0; b < site->size; ++b) {
			if (mem[b] != cb_bytes[i].patched[b]) patched = 0;
			if (mem[b] != cb_bytes[i].original[b]) original = 0;
		}
		if (!patched && !original) return -1;
		if (patched)
			seen_patched = 1;
		else
			seen_original = 1;
	}
	if (seen_patched && seen_original) return -1;
	return seen_patched;
}

static bool cb_write_hook_site(uint8_t* site, const uint8_t* to, uint32_t size)
{
	if (!site || !to || size == 0 || size > 8u) return false;
	if (((uintptr_t)site & 7u) == 0u) {
		volatile uint64_t* word = (volatile uint64_t*)site;
		uint64_t cur = *word;
		uint64_t mask = (size == 8u) ? ~UINT64_C(0) : ((UINT64_C(1) << (size * 8u)) - 1u);
		uint64_t val = 0;
		for (uint32_t b = 0; b < size; ++b) val |= (uint64_t)to[b] << (b * 8u);
		*word = (cur & ~mask) | val;
		return true;
	}
	if (size == 1u) {
		*(volatile uint8_t*)site = to[0];
		return true;
	}
	if (size == 4u && ((uintptr_t)site & 3u) == 0u) {
		*(volatile uint32_t*)site = (uint32_t)to[0] | ((uint32_t)to[1] << 8) |
		                            ((uint32_t)to[2] << 16) | ((uint32_t)to[3] << 24);
		return true;
	}
	if (size == 4u && ((uintptr_t)site & 1u) == 0u) {
		*(volatile uint16_t*)(site + 2u) = (uint16_t)(to[2] | ((uint16_t)to[3] << 8));
		__asm__ volatile("mfence" ::: "memory");
		*(volatile uint16_t*)site = (uint16_t)(to[0] | ((uint16_t)to[1] << 8));
		return true;
	}
	/* 5..8 byte unaligned instruction block: park `eb <size-2>` (`jmp short` over block),
	 * rewrite dead tail [2..size-1], then commit [0..1] in one 16-bit store. */
	uint16_t jmp_over = (uint16_t)(0xebu | ((size - 2u) << 8));
	*(volatile uint16_t*)site = jmp_over;
	__asm__ volatile("mfence" ::: "memory");
	for (uint32_t b = 2u; b < size; ++b) site[b] = to[b];
	__asm__ volatile("mfence" ::: "memory");
	*(volatile uint16_t*)site = (uint16_t)(to[0] | ((uint16_t)to[1] << 8));
	return true;
}

static bool cb_apply_patch(int patch, bool on)
{
	typedef void (*LockFn)(void*);
	if (g_args->combat_magic != LEONIDA_COMBAT_MAGIC) return false;
	int cur = cb_patch_state(patch);
	if (cur < 0) return false;
	if ((cur > 0) == on) return true;

	((LockFn)(uintptr_t)GAME_LOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	bool ok = true;
	if (on) {
		for (int i = 0; i < COMBAT_SITE_COUNT; ++i) {
			const CombatSite* site = &combat_sites[i];
			if (site->patch != patch || site->is_hook) continue;
			uint8_t* dst = cb_mem(site->offset);
			const uint8_t* src = cb_bytes[i].patched;
			for (uint32_t b = 0; b < site->size; ++b) dst[b] = src[b];
		}
		__asm__ volatile("mfence" ::: "memory");
		for (int i = 0; i < COMBAT_SITE_COUNT; ++i) {
			const CombatSite* site = &combat_sites[i];
			if (site->patch != patch || !site->is_hook) continue;
			if (!cb_write_hook_site(cb_mem(site->offset), cb_bytes[i].patched, site->size)) {
				ok = false;
				break;
			}
		}
		__asm__ volatile("mfence" ::: "memory");
	} else {
		for (int i = 0; i < COMBAT_SITE_COUNT; ++i) {
			const CombatSite* site = &combat_sites[i];
			if (site->patch != patch || !site->is_hook) continue;
			if (!cb_write_hook_site(cb_mem(site->offset), cb_bytes[i].original, site->size)) {
				ok = false;
				break;
			}
		}
		__asm__ volatile("mfence" ::: "memory");
	}
	((LockFn)(uintptr_t)GAME_UNLOCK)((void*)(uintptr_t)GAME_SCRIPT_LOCK);
	return ok;
}

/* ---- script-thread tick ----------------------------------------------------------------- */

__attribute__((noinline)) void combat_tick(void)
{
	static int ready;
	static int32_t patch_applied[COMBAT_PATCH_COUNT];
	static uintptr_t god_ped;
	static int god_applied;
	static uint32_t last_alive_state;
	static int has_alive_state;
	static int fall_flag_applied;
	static uint32_t last_auto_trk_vh;
	static int speedo_hud_shown;
	static int32_t prev_speed_kmh = -1;
	static int32_t prev_police_ignore;
	static int32_t prev_invisible;
	static int32_t prev_freeze;
	static int32_t prev_run_speed = 100;
	static int32_t prev_wanted;
	static int32_t prev_max_wanted = 6;
	static int32_t prev_max_hp = 200;
	static int32_t prev_rel = 50;
	static int32_t prev_j_tier = 1;
	static int32_t prev_j_val = -25;
	static int32_t prev_l_tier = 1;
	static int32_t prev_l_val = -25;
	static int32_t prev_cash_target = -1;
	static int32_t cash_refresh_ticks;
	static int32_t wanted_clear_ticks;
	static int32_t prev_page = -1;
	static uint32_t prev_pad;
	static int32_t prev_wpn_no_reload;
	static int32_t prev_inf_breath;
	static int32_t prev_v_inf_fuel;
	static int32_t prev_v_power;
	static int32_t prev_v_grav;
	static int32_t prev_v_stance;
	static int32_t prev_v_lock;
	static int32_t prev_v_siren;
	static int32_t prev_v_beam;

	if (!g_args) return;

	uintptr_t ped = cb_local_ped();
	uintptr_t veh = cb_local_veh();
	Entity ped_ent = cb_player_entity();
	Entity active_car = cb_current_veh_entity(ped_ent);
	bool in_car = cb_entity_valid(active_car);
	uintptr_t active_veh = 0;
	if (in_car) {
		uintptr_t resolved = ((uintptr_t (*)(Entity*))(uintptr_t)GAME_ENTITY_FROM_HANDLE)(&active_car);
		active_veh = cb_valid_ptr(resolved) ? resolved : veh;
	}
	uintptr_t veh_or_last = active_veh ? active_veh : veh;

	if (!ready) {
		ready = 1;
		for (int p = 0; p < COMBAT_PATCH_COUNT; ++p) {
			int state = cb_patch_state(p);
			patch_applied[p] = state > 0;
			*cb_toggle_var[p] = patch_applied[p];
		}
		prev_police_ignore = g_cbPoliceIgnore;
		prev_invisible = g_cbInvisible;
		prev_freeze = g_cbFreezePos;
		prev_run_speed = g_cbRunSpeed;
		prev_wanted = g_cbWanted;
		prev_max_wanted = g_cbMaxWanted;
		prev_max_hp = g_cbMaxHealth;
		prev_rel = g_cbRelLevel;
		if (cb_read_crim_profile(GAME_CHAR_HASH_JASON, &g_cbCrimJasonTier, &g_cbCrimJasonVal)) {
			prev_j_tier = g_cbCrimJasonTier;
			prev_j_val = g_cbCrimJasonVal;
		}
		if (cb_read_crim_profile(GAME_CHAR_HASH_LUCIA, &g_cbCrimLuciaTier, &g_cbCrimLuciaVal)) {
			prev_l_tier = g_cbCrimLuciaTier;
			prev_l_val = g_cbCrimLuciaVal;
		}
		cb_format_speed_kmh(g_vSpeedoText, sizeof(g_vSpeedoText), 0, 0);
	}

	/* Sync live Character & Stats sliders when user enters Page 46 (read-only snapshot). */
	if (g_page == 46 && prev_page != 46) {
		uintptr_t mgr = *(const volatile uintptr_t*)(uintptr_t)GAME_REL_MANAGER;
		if (cb_valid_ptr(mgr)) {
			int32_t cur = *(const volatile int32_t*)(mgr + CB_REL_CUR_OFF);
			if (cur >= 0 && cur <= 100) {
				g_cbRelLevel = cur;
				prev_rel = cur;
			}
		}
		if (ped) {
			uintptr_t hcomp = cb_health_comp(cb_ped_handle(ped));
			if (hcomp) {
				int32_t hp = (int32_t)(*(const volatile float*)(hcomp + CB_HCOMP_MAX_OFF) + 0.5f);
				if (hp >= 150 && hp <= 1000) {
					g_cbMaxHealth = hp;
					prev_max_hp = hp;
				}
			}
		}
		++g_rev;
	}

	/* Sync live Criminal Profile values when user enters Page 47 (unless lock is active). */
	if (g_page == 47 && prev_page != 47 && !g_cbCrimLock) {
		if (cb_read_crim_profile(GAME_CHAR_HASH_JASON, &g_cbCrimJasonTier, &g_cbCrimJasonVal)) {
			prev_j_tier = g_cbCrimJasonTier;
			prev_j_val = g_cbCrimJasonVal;
		}
		if (cb_read_crim_profile(GAME_CHAR_HASH_LUCIA, &g_cbCrimLuciaTier, &g_cbCrimLuciaVal)) {
			prev_l_tier = g_cbCrimLuciaTier;
			prev_l_val = g_cbCrimLuciaVal;
		}
		++g_rev;
	}

	/* Sync live Cash balance text when user enters Page 48 or switches wallet target. */
	if (g_page == 48 && (prev_page != 48 || g_cbCashTarget != prev_cash_target)) {
		prev_cash_target = g_cbCashTarget;
		cb_cash_refresh_text(ped, g_cbCashTarget);
	}
	prev_page = g_page;

	/* 1. Handle one-shot actions (pad.c cases 31..90 -> g_cbReq 1..60). */
	int32_t req = g_cbReq;
	if (req) {
		g_cbReq = 0;
		switch (req) {
		case 1: /* Heal + Armor + Fix Vehicle */
			((void (*)(void))(uintptr_t)GAME_CHEAT_HEAL_REPAIR)();
			if (ped) {
				uint32_t handle = cb_ped_handle(ped);
				if (handle) ((void (*)(uint32_t))(uintptr_t)GAME_HEALTH_RESTORE)(handle);
				cb_refill_stamina_full(ped);
				cb_refill_focus_full(ped, ped_ent);
			}
			if (veh_or_last) {
				cb_restore_veh_parts(veh_or_last);
				((void (*)(uintptr_t))(uintptr_t)GAME_VEHICLE_FIX)(veh_or_last);
			}
			sound_hash(CB_SOUND_HEAL);
			break;
		case 2: /* Wanted +1 Star */
			wanted_clear_ticks = 0;
			if (g_cbNeverWanted || patch_applied[COMBAT_PATCH_NEVER_WANTED]) {
				g_cbNeverWanted = 0;
				if (cb_apply_patch(COMBAT_PATCH_NEVER_WANTED, false)) patch_applied[COMBAT_PATCH_NEVER_WANTED] = 0;
				if (g_cbMaxWanted == 0) {
					g_cbMaxWanted = 6;
					prev_max_wanted = 6;
					nat1(NATIVE_SET_MAX_WANTED_LEVEL, 6);
				}
				++g_rev;
			}
			((void (*)(void))(uintptr_t)GAME_CHEAT_WANTED_UP)();
			sound_hash(CB_SOUND_LAW);
			break;
		case 3: /* Clear Wanted Now */
			if (ped) {
				cb_clear_wanted(ped, true);
				wanted_clear_ticks = 15;
				if (g_cbWanted != 0) {
					g_cbWanted = 0;
					prev_wanted = 0;
					++g_rev;
				}
				sound_hash(CB_SOUND_LAW);
			} else {
				sound_hash(CB_SOUND_DENIED);
			}
			break;
		case 4: /* Explode Ahead (15m) */
			sound_hash(cb_explode_ahead(ped) ? CB_SOUND_POWER : CB_SOUND_DENIED);
			break;
		case 5: /* Explode Nearby NPCs */
			sound_hash(cb_affect_nearby_npcs(ped, 0) ? CB_SOUND_POWER : CB_SOUND_DENIED);
			break;
		case 6: /* Kill Nearby NPCs */
			sound_hash(cb_affect_nearby_npcs(ped, 1) ? CB_SOUND_POWER : CB_SOUND_DENIED);
			break;
		case 7: /* Blast Wave (Launch Nearby NPCs + Vehicles) */
			sound_hash(cb_affect_nearby_npcs(ped, 2) ? CB_SOUND_POWER : CB_SOUND_DENIED);
			break;
		case 8: /* Vehicle Nitro Boost */
			sound_hash(cb_boost_vehicle() ? CB_SOUND_POWER : CB_SOUND_DENIED);
			break;
		case 9: /* Apply Max Health & Heal */
			if (cb_apply_max_health(ped, g_cbMaxHealth)) {
				prev_max_hp = g_cbMaxHealth;
				((void (*)(void))(uintptr_t)GAME_CHEAT_HEAL_REPAIR)();
				sound_hash(CB_SOUND_HEAL);
			} else {
				sound_hash(CB_SOUND_DENIED);
			}
			break;
		case 10: /* Max Relationship */
			if (cb_set_relationship(100)) {
				uintptr_t mgr = *(const volatile uintptr_t*)(uintptr_t)GAME_REL_MANAGER;
				int32_t cur = cb_valid_ptr(mgr) ? *(const volatile int32_t*)(mgr + CB_REL_CUR_OFF) : 100;
				if (cur >= 0 && cur <= 100) {
					g_cbRelLevel = cur;
					prev_rel = cur;
					++g_rev;
				}
				sound_hash(CB_SOUND_POWER);
			} else {
				sound_hash(CB_SOUND_DENIED);
			}
			break;
		case 11: { /* Set both Jason & Lucia to Professional (+10, crack=0) */
			bool ok_j = cb_write_crim_profile(GAME_CHAR_HASH_JASON, 10, 0);
			bool ok_l = cb_write_crim_profile(GAME_CHAR_HASH_LUCIA, 10, 0);
			if (ok_j) {
				g_cbCrimJasonTier = CB_CRIM_TIER_PRO;
				g_cbCrimJasonVal = 10;
				prev_j_tier = CB_CRIM_TIER_PRO;
				prev_j_val = 10;
			}
			if (ok_l) {
				g_cbCrimLuciaTier = CB_CRIM_TIER_PRO;
				g_cbCrimLuciaVal = 10;
				prev_l_tier = CB_CRIM_TIER_PRO;
				prev_l_val = 10;
			}
			if (ok_j || ok_l) ++g_rev;
			sound_hash((ok_j || ok_l) ? CB_SOUND_POWER : CB_SOUND_DENIED);
			break;
		}
		case 12: { /* Clear Irredeemable lock (prof+0x148 = 0) for both Jason & Lucia */
			int32_t jt = g_cbCrimJasonTier, jv = g_cbCrimJasonVal;
			int32_t lt = g_cbCrimLuciaTier, lv = g_cbCrimLuciaVal;
			bool ok_j = cb_read_crim_profile(GAME_CHAR_HASH_JASON, &jt, &jv) &&
			            cb_write_crim_profile(GAME_CHAR_HASH_JASON, jv, 0);
			bool ok_l = cb_read_crim_profile(GAME_CHAR_HASH_LUCIA, &lt, &lv) &&
			            cb_write_crim_profile(GAME_CHAR_HASH_LUCIA, lv, 0);
			if (ok_j) {
				g_cbCrimJasonVal = jv;
				g_cbCrimJasonTier = cb_crim_tier_from_state((float)jv, 0);
				prev_j_val = jv;
				prev_j_tier = g_cbCrimJasonTier;
			}
			if (ok_l) {
				g_cbCrimLuciaVal = lv;
				g_cbCrimLuciaTier = cb_crim_tier_from_state((float)lv, 0);
				prev_l_val = lv;
				prev_l_tier = g_cbCrimLuciaTier;
			}
			if (ok_j || ok_l) ++g_rev;
			sound_hash((ok_j || ok_l) ? CB_SOUND_HEAL : CB_SOUND_DENIED);
			break;
		}
		case 13: /* Cash +$10,000 */
		case 14: /* Cash +$100,000 */
		case 15: /* Cash +$1,000,000 */
		case 16: /* Cash +$10,000,000 */
		case 17: { /* Cash +$100,000,000 */
			static const int64_t kAddAmounts[5] = {
				INT64_C(10000),
				INT64_C(100000),
				INT64_C(1000000),
				INT64_C(10000000),
				INT64_C(100000000),
			};
			bool ok = cb_cash_modify(ped, g_cbCashTarget, kAddAmounts[req - 13]);
			cash_refresh_ticks = 30;
			cb_cash_refresh_text(ped, g_cbCashTarget);
			sound_hash(ok ? CB_SOUND_POWER : CB_SOUND_DENIED);
			break;
		}
		case 18: { /* Set target wallet to $1,000,000,000 */
			bool ok = cb_cash_set_exact(ped, g_cbCashTarget, CB_CASH_CAP_PRESET);
			cash_refresh_ticks = 30;
			cb_cash_refresh_text(ped, g_cbCashTarget);
			sound_hash(ok ? CB_SOUND_POWER : CB_SOUND_DENIED);
			break;
		}
		case 19: { /* All accounts +$1,000,000 (元交活期 + 元交家庭储蓄 + 安全屋 + 杰森 + 露西娅) */
			bool any_ok = false;
			any_ok |= cb_cash_modify(ped, CB_CASH_TARGET_CHECKING, INT64_C(1000000));
			any_ok |= cb_cash_modify(ped, CB_CASH_TARGET_SAVINGS, INT64_C(1000000));
			any_ok |= cb_cash_modify(ped, CB_CASH_TARGET_SAFEHOUSE, INT64_C(1000000));
			any_ok |= cb_cash_modify(ped, CB_CASH_TARGET_JASON, INT64_C(1000000));
			any_ok |= cb_cash_modify(ped, CB_CASH_TARGET_LUCIA, INT64_C(1000000));
			cash_refresh_ticks = 30;
			cb_cash_refresh_text(ped, g_cbCashTarget);
			sound_hash(any_ok ? CB_SOUND_POWER : CB_SOUND_DENIED);
			break;
		}
		case 20: { /* Cash -$10,000 */
			bool ok = cb_cash_modify(ped, g_cbCashTarget, -INT64_C(10000));
			cash_refresh_ticks = 30;
			cb_cash_refresh_text(ped, g_cbCashTarget);
			sound_hash(ok ? CB_SOUND_OK : CB_SOUND_DENIED);
			break;
		}
		case 21: { /* Cash -$1,000,000 */
			bool ok = cb_cash_modify(ped, g_cbCashTarget, -INT64_C(1000000));
			cash_refresh_ticks = 30;
			cb_cash_refresh_text(ped, g_cbCashTarget);
			sound_hash(ok ? CB_SOUND_OK : CB_SOUND_DENIED);
			break;
		}
		case 22: { /* Clear target wallet to $0 */
			bool ok = cb_cash_set_exact(ped, g_cbCashTarget, 0);
			cash_refresh_ticks = 30;
			cb_cash_refresh_text(ped, g_cbCashTarget);
			sound_hash(ok ? CB_SOUND_OK : CB_SOUND_DENIED);
			break;
		}
		case 23: /* Vehicle Perfect Fix (repair + parts + wash + full fuel + start engine) */
			sound_hash(cb_veh_perfect_fix(veh_or_last) ? CB_SOUND_HEAL : CB_SOUND_DENIED);
			break;
		case 24: /* Vehicle Flip Upright */
			sound_hash(cb_veh_flip_upright(veh_or_last) ? CB_SOUND_OK : CB_SOUND_DENIED);
			break;
		case 25: /* Vehicle Instant Stop */
			sound_hash(cb_veh_instant_stop() ? CB_SOUND_OK : CB_SOUND_DENIED);
			break;
		case 26: /* Vehicle Jump */
			sound_hash(cb_veh_jump() ? CB_SOUND_POWER : CB_SOUND_DENIED);
			break;
		case 27: /* Open All Vehicle Doors */
			sound_hash(cb_veh_open_all_doors() ? CB_SOUND_OK : CB_SOUND_DENIED);
			break;
		case 28: /* Close All Vehicle Doors */
			sound_hash(cb_veh_close_all_doors() ? CB_SOUND_OK : CB_SOUND_DENIED);
			break;
		case 29: { /* Refill Current Clip Instantly */
			if (cb_entity_valid(ped_ent)) {
				(void)nat2(NATIVE_REFILL_AMMO_INSTANTLY, ped_ent.slot[0], ped_ent.slot[1]);
				sound_hash(CB_SOUND_POWER);
			} else {
				sound_hash(CB_SOUND_DENIED);
			}
			break;
		}
		case 30: /* Refill All 33 Ammo Types + Current Clip */
			sound_hash(cb_wpn_refill_all_ammo() ? CB_SOUND_POWER : CB_SOUND_DENIED);
			break;
		case 31: /* Disarm Nearby NPCs (45m) */
			sound_hash(cb_affect_nearby_npcs(ped, 3) ? CB_SOUND_POWER : CB_SOUND_DENIED);
			break;
		case 32: /* Remove Current Weapon in Hand */
			sound_hash(cb_wpn_remove_current() ? CB_SOUND_OK : CB_SOUND_DENIED);
			break;
		case 33: /* Triple Explosion Corridor Ahead (12m / 22m / 32m) */
			sound_hash(cb_explode_corridor(ped) ? CB_SOUND_POWER : CB_SOUND_DENIED);
			break;
		case 34: /* Switch Protagonist (Jason <-> Lucia) */
			g_mdlReq = 1;
			sound_hash(CB_SOUND_OK);
			break;
		case 35: /* Clean Blood & Wetness */
			sound_hash(cb_clean_ped_now() ? CB_SOUND_HEAL : CB_SOUND_DENIED);
			break;
		case 36: /* Clear Vehicle Tracker & Alarm (All 6 Types) */
			sound_hash(cb_veh_clear_tracker(veh_or_last) ? CB_SOUND_LAW : CB_SOUND_DENIED);
			break;
		case 37: /* Claim Current Vehicle as Personal Vehicle */
			sound_hash(cb_veh_claim_personal(ped, veh_or_last) ? CB_SOUND_POWER : CB_SOUND_DENIED);
			break;
		case 38: /* Wanted -1 Star */
			((void (*)(void))(uintptr_t)GAME_CHEAT_WANTED_DOWN)();
			sound_hash(CB_SOUND_LAW);
			break;
		case 39: /* Max All Protagonist Stats (Jason & Lucia) */
			if (cb_apply_max_all_stats(ped)) {
				if (ped) {
					cb_refill_stamina_full(ped);
					cb_refill_focus_full(ped, ped_ent);
				}
				prev_rel = g_cbRelLevel;
				prev_max_hp = g_cbMaxHealth;
				prev_j_tier = g_cbCrimJasonTier;
				prev_j_val = g_cbCrimJasonVal;
				prev_l_tier = g_cbCrimLuciaTier;
				prev_l_val = g_cbCrimLuciaVal;
				sound_hash(CB_SOUND_POWER);
			} else {
				sound_hash(CB_SOUND_DENIED);
			}
			break;
		case 40: /* Toggle Vehicle Engine On / Off */
			sound_hash(cb_veh_toggle_engine(veh_or_last) ? CB_SOUND_OK : CB_SOUND_DENIED);
			break;
		case 41: /* Spawn Protagonist Clone */
			sound_hash(cb_spawn_player_clone(ped) ? CB_SOUND_POWER : CB_SOUND_DENIED);
			break;
		case 42: /* Explode All Nearby Vehicles (45m) */
			sound_hash(cb_explode_nearby_vehicles(ped, active_veh) ? CB_SOUND_POWER : CB_SOUND_DENIED);
			break;
		case 43: /* Disable All Active Cheats */
			cb_disable_all_cheats();
			sound_hash(CB_SOUND_OK);
			break;
		case 44: /* Warp Up 50m (with automatic fall protection) */
			sound_hash(cb_warp_up_50m(ped) ? CB_SOUND_POWER : CB_SOUND_DENIED);
			break;
		case 47: /* Clear Active Minimap Waypoint */
			sound_hash(cb_clear_native_waypoint() ? CB_SOUND_OK : CB_SOUND_DENIED);
			break;
		case 48:
		case 49:
		case 50:
		case 51:
		case 52:
		case 53:
		case 54:
		case 55:
		case 56: /* Quick GPS POI Categories 0..8 (route or warp per g_qgpsMode) */
			sound_hash(cb_quick_gps_act(ped, req - 48) ? CB_SOUND_OK : CB_SOUND_DENIED);
			break;
		default:
			break;
		}
	}

	/* 2. Sync sliders on change. */
	if (g_cbWanted != prev_wanted) {
		int32_t target = g_cbWanted;
		prev_wanted = target;
		if (target > 0) {
			wanted_clear_ticks = 0;
			if (g_cbNeverWanted || patch_applied[COMBAT_PATCH_NEVER_WANTED]) {
				g_cbNeverWanted = 0;
				if (cb_apply_patch(COMBAT_PATCH_NEVER_WANTED, false)) patch_applied[COMBAT_PATCH_NEVER_WANTED] = 0;
				++g_rev;
			}
			if (target > g_cbMaxWanted) {
				g_cbMaxWanted = target;
				prev_max_wanted = target;
				nat1(NATIVE_SET_MAX_WANTED_LEVEL, (uint64_t)(uint32_t)target);
				++g_rev;
			}
		} else {
			wanted_clear_ticks = 15;
		}
		if (ped) cb_set_wanted(ped, target);
	}

	if (g_cbMaxWanted != prev_max_wanted) {
		prev_max_wanted = g_cbMaxWanted;
		nat1(NATIVE_SET_MAX_WANTED_LEVEL, (uint64_t)(uint32_t)g_cbMaxWanted);
	}

	if (g_cbMaxHealth != prev_max_hp) {
		prev_max_hp = g_cbMaxHealth;
		(void)cb_apply_max_health(ped, g_cbMaxHealth);
	}

	if (g_cbRelLevel != prev_rel) {
		prev_rel = g_cbRelLevel;
		(void)cb_set_relationship(g_cbRelLevel);
	}

	/* 2b. Bidirectional Criminal Profile sync (Jason & Lucia independently). */
	if (g_cbCrimJasonTier != prev_j_tier) {
		int32_t tier = g_cbCrimJasonTier;
		int32_t val = cb_crim_val_for_tier(tier);
		int32_t crack = cb_crim_crack_for_tier(tier);
		g_cbCrimJasonVal = val;
		prev_j_tier = tier;
		prev_j_val = val;
		(void)cb_write_crim_profile(GAME_CHAR_HASH_JASON, val, crack);
		++g_rev;
	} else if (g_cbCrimJasonVal != prev_j_val) {
		int32_t val = cb_crim_clamp_val(g_cbCrimJasonVal);
		int32_t tier = cb_crim_tier_from_state((float)val, 0);
		g_cbCrimJasonVal = val;
		g_cbCrimJasonTier = tier;
		prev_j_val = val;
		prev_j_tier = tier;
		(void)cb_write_crim_profile(GAME_CHAR_HASH_JASON, val, 0);
		++g_rev;
	}

	if (g_cbCrimLuciaTier != prev_l_tier) {
		int32_t tier = g_cbCrimLuciaTier;
		int32_t val = cb_crim_val_for_tier(tier);
		int32_t crack = cb_crim_crack_for_tier(tier);
		g_cbCrimLuciaVal = val;
		prev_l_tier = tier;
		prev_l_val = val;
		(void)cb_write_crim_profile(GAME_CHAR_HASH_LUCIA, val, crack);
		++g_rev;
	} else if (g_cbCrimLuciaVal != prev_l_val) {
		int32_t val = cb_crim_clamp_val(g_cbCrimLuciaVal);
		int32_t tier = cb_crim_tier_from_state((float)val, 0);
		g_cbCrimLuciaVal = val;
		g_cbCrimLuciaTier = tier;
		prev_l_val = val;
		prev_l_tier = tier;
		(void)cb_write_crim_profile(GAME_CHAR_HASH_LUCIA, val, 0);
		++g_rev;
	}

	/* 3. Native eboot patches (God, Stamina, Never Wanted, Ammo, NoMoneyDec, Dismemberment/Gore). */
	for (int p = 0; p < COMBAT_PATCH_COUNT; ++p) {
		int32_t want = *cb_toggle_var[p] != 0;
		if (want == patch_applied[p]) continue;
		if (!cb_apply_patch(p, want != 0)) {
			*cb_toggle_var[p] = patch_applied[p];
			++g_rev;
			sound_hash(CB_SOUND_DENIED);
			continue;
		}
		patch_applied[p] = want;
		if (p == COMBAT_PATCH_INF_AMMO && cb_entity_valid(ped_ent)) {
			(void)nat3(NATIVE_SET_PED_INFINITE_AMMO, ped_ent.slot[0], ped_ent.slot[1], want ? 1u : 0u);
		}
		if (p == COMBAT_PATCH_STAMINA && want && ped) {
			cb_refill_stamina_full(ped);
		}
		if (p == COMBAT_PATCH_INF_FOCUS && want && ped) {
			cb_refill_focus_full(ped, ped_ent);
		}
		if (p == COMBAT_PATCH_NEVER_WANTED) {
			nat1(NATIVE_SET_MAX_WANTED_LEVEL, want ? 0u : (uint64_t)(uint32_t)g_cbMaxWanted);
			if (want && ped) {
				cb_set_wanted(ped, 0);
				if (g_cbWanted != 0) {
					g_cbWanted = 0;
					prev_wanted = 0;
					++g_rev;
				}
			}
		}
	}

	/* 4. Player God Mode (entity flag 0x21c + HealthRestore + death-state 5/6 revival). */
	if (ped != god_ped) {
		god_ped = ped;
		god_applied = 0;
	}
	if (g_cbGod && ped) {
		uint32_t ph = cb_ped_handle(ped);
		if (!god_applied) {
			((void (*)(void*, uint32_t, int32_t))(uintptr_t)GAME_SET_ENTITY_FLAG)(
			    (void*)ped, GAME_ENT_FLAG_PED_GOD, 1);
			god_applied = 1;
		}
		if (ph) {
			((void (*)(uint32_t))(uintptr_t)GAME_HEALTH_RESTORE)(ph);
			uintptr_t holder = ((uintptr_t (*)(uint32_t))(uintptr_t)GAME_GET_HEALTH_HOLDER)(ph);
			if (cb_valid_ptr(holder)) {
				uintptr_t st_ptr = *(const volatile uintptr_t*)(holder + 0x20u);
				if (cb_valid_ptr(st_ptr)) {
					volatile uint32_t* st = (volatile uint32_t*)(st_ptr + 0xa8u);
					uint32_t cur_st = *st;
					if (cur_st == 5u || cur_st == 6u) {
						if (has_alive_state) {
							*st = last_alive_state;
							((void (*)(uint32_t))(uintptr_t)GAME_HEALTH_RESTORE)(ph);
						}
					} else {
						last_alive_state = cur_st;
						has_alive_state = 1;
					}
				}
			}
		}
	} else if (!g_cbGod && god_applied) {
		if (ped) {
			((void (*)(void*, uint32_t, int32_t))(uintptr_t)GAME_SET_ENTITY_FLAG)(
			    (void*)ped, GAME_ENT_FLAG_PED_GOD, 0);
		}
		if (cb_entity_valid(ped_ent)) {
			nat3(NATIVE_SET_PLAYER_INVINCIBLE, ped_ent.slot[0], ped_ent.slot[1], 0);
			nat3(NATIVE_SET_ENTITY_INVINCIBLE, ped_ent.slot[0], ped_ent.slot[1], 0);
			nat3(NATIVE_SET_ENTITY_CAN_BE_DAMAGED, ped_ent.slot[0], ped_ent.slot[1], 1);
		}
		god_applied = 0;
	}

	/* 4a. Infinite Stamina & Infinite Focus (60Hz direct engine meter clamp + eboot drain hooks). */
	if (g_cbStamina && ped) {
		cb_refill_stamina_full(ped);
	}
	if (g_cbInfFocus && ped) {
		cb_refill_focus_full(ped, ped_ent);
	}

	/* 4b. Immediate edge transitions for native/field toggles. */
	if (g_cbPoliceIgnore != prev_police_ignore) {
		if (ped) cb_apply_police_ignore(ped, g_cbPoliceIgnore != 0);
		prev_police_ignore = g_cbPoliceIgnore;
	}

	if (g_cbInvisible != prev_invisible) {
		if (cb_entity_valid(ped_ent)) {
			nat4(NATIVE_SET_ENTITY_VISIBLE, ped_ent.slot[0], ped_ent.slot[1], g_cbInvisible == 0 ? 1u : 0u, 0u);
		}
		prev_invisible = g_cbInvisible;
	}

	if (g_cbFreezePos != prev_freeze) {
		if (cb_entity_valid(ped_ent)) {
			nat3(NATIVE_FREEZE_ENTITY_POSITION, ped_ent.slot[0], ped_ent.slot[1], g_cbFreezePos != 0 ? 1u : 0u);
		}
		prev_freeze = g_cbFreezePos;
	}

	if (g_cbRunSpeed != prev_run_speed) {
		if (ped) cb_apply_run_speed(ped, (float)g_cbRunSpeed * 0.01f);
		prev_run_speed = g_cbRunSpeed;
	}

	if (g_wpnNoReload != prev_wpn_no_reload) {
		if (cb_entity_valid(ped_ent)) {
			(void)nat3(NATIVE_SET_PED_INFINITE_AMMO_CLIP, ped_ent.slot[0], ped_ent.slot[1], g_wpnNoReload != 0 ? 1u : 0u);
		}
		prev_wpn_no_reload = g_wpnNoReload;
	}

	if (g_cbInfBreath != prev_inf_breath) {
		if (cb_entity_valid(ped_ent)) {
			(void)nat3(NATIVE_SET_PED_MAX_TIME_UNDERWATER, ped_ent.slot[0], ped_ent.slot[1],
			           nat_float(g_cbInfBreath ? 50.0f : 10.0f));
			if (g_cbInfBreath) (void)nat1(NATIVE_RESET_PLAYER_UNDERWATER, 0u);
		}
		prev_inf_breath = g_cbInfBreath;
	}

	if (g_vInfFuel != prev_v_inf_fuel) {
		cb_veh_apply_inf_fuel(active_car, g_vInfFuel != 0);
		prev_v_inf_fuel = g_vInfFuel;
	}
	if (g_vPowerMult != prev_v_power) {
		cb_veh_apply_power(active_car, active_veh, g_vPowerMult);
		prev_v_power = g_vPowerMult;
	}
	if (g_vGravityMode != prev_v_grav) {
		cb_veh_apply_gravity(active_veh, g_vGravityMode);
		prev_v_grav = g_vGravityMode;
	}
	if (g_vLowStance != prev_v_stance) {
		if (in_car) {
			(void)nat3(NATIVE_SET_VEHICLE_REDUCE_SUSP, active_car.slot[0], active_car.slot[1], g_vLowStance != 0 ? 1u : 0u);
		}
		prev_v_stance = g_vLowStance;
	}
	if (g_vDoorLock != prev_v_lock) {
		if (in_car) {
			(void)nat3(NATIVE_SET_VEHICLE_DOORS_LOCKED, active_car.slot[0], active_car.slot[1], g_vDoorLock ? 2u : 1u);
		}
		prev_v_lock = g_vDoorLock;
	}
	if (g_vSiren != prev_v_siren) {
		if (in_car) {
			(void)nat3(NATIVE_SET_VEHICLE_SIREN, active_car.slot[0], active_car.slot[1], g_vSiren != 0 ? 1u : 0u);
		}
		prev_v_siren = g_vSiren;
	}
	if (g_vFullBeam != prev_v_beam) {
		if (in_car) {
			(void)nat3(NATIVE_SET_VEHICLE_FULLBEAM, active_car.slot[0], active_car.slot[1], g_vFullBeam != 0 ? 1u : 0u);
		}
		prev_v_beam = g_vFullBeam;
	}

	/* 4c. Auto-clear vehicle tracker upon entering any vehicle. */
	if (g_vAutoClearTracker && in_car && active_veh) {
		uint32_t vh = *(const volatile uint32_t*)(active_veh + CB_PED_HANDLE_OFF);
		if (vh && vh != last_auto_trk_vh) {
			last_auto_trk_vh = vh;
			(void)cb_veh_strip_trackers_ex(active_veh, true);
		}
	} else if (!in_car) {
		last_auto_trk_vh = 0;
	}

	/* 5. No-Clip, Super Jump, Super Sprint, Moon Gravity, Fall Protection, Horn Boost, Veh Jump & Chaos. */
	uint32_t pad = g_args->pad_status;
	cb_noclip_tick(ped, active_veh, pad);

	if (ped && g_cbRunSpeed > 100) {
		cb_apply_run_speed(ped, (float)g_cbRunSpeed * 0.01f);
	}
	if (in_car && active_veh && g_vGravityMode != 0) {
		cb_veh_apply_gravity(active_veh, g_vGravityMode);
	}

	if (!g_cbNoClip && !g_open && !g_ui_active) {
		if (!in_car && ped && cb_entity_valid(ped_ent)) {
			if (g_cbSuperJump) {
				bool sq_now = (pad & CB_PAD_SQUARE) != 0 && (pad & CB_PAD_L3) == 0;
				bool sq_prev = (prev_pad & CB_PAD_SQUARE) != 0;
				if (sq_now && !sq_prev) {
					cb_grant_fall_protection(ped, 480u);
					uint64_t sargs[3] = {ped_ent.slot[0], ped_ent.slot[1], 0};
					NativeVector3 vel = nat_vec3(NATIVE_GET_ENTITY_SPEED_VECTOR, sargs, 3);
					const float* fwd = (const float*)(ped + 0x50u);
					if (vel.z < 13.0f) {
						cb_set_velocity(ped_ent, vel.x + fwd[0] * 4.0f, vel.y + fwd[1] * 4.0f, 15.5f);
					}
				}
			}
			if (g_cbSuperSprint && (pad & CB_PAD_CROSS) != 0 && ((uint32_t)g_frame % 3u) == 0u) {
				uint64_t sargs[3] = {ped_ent.slot[0], ped_ent.slot[1], 0};
				NativeVector3 vel = nat_vec3(NATIVE_GET_ENTITY_SPEED_VECTOR, sargs, 3);
				if (vel.x * vel.x + vel.y * vel.y > 2.0f) {
					const float* fwd = (const float*)(ped + 0x50u);
					float vz = vel.z;
					if (vz > 4.0f) vz = 4.0f;
					if (vz < -20.0f) vz = -20.0f;
					cb_apply_phys_vel(ped, fwd[0] * 15.0f, fwd[1] * 15.0f, vz);
				}
			}
		}
		if (in_car && active_veh) {
			if (g_vHornBoost && (pad & CB_PAD_L3) != 0 && (pad & CB_PAD_SQUARE) == 0) {
				uint64_t sargs[3] = {active_car.slot[0], active_car.slot[1], 0};
				NativeVector3 vel = nat_vec3(NATIVE_GET_ENTITY_SPEED_VECTOR, sargs, 3);
				float cur_xy = cb_sqrt(vel.x * vel.x + vel.y * vel.y);
				float target = cur_xy < 35.0f ? 35.0f : (cur_xy + 1.8f > 85.0f ? 85.0f : cur_xy + 1.8f);
				(void)nat4(NATIVE_SET_VEHICLE_FORWARD_SPEED_XY, active_car.slot[0], active_car.slot[1], nat_float(target), 0u);
				if (((uint32_t)g_frame & 1u) == 0u) {
					const float* fwd = (const float*)(active_veh + 0x50u);
					cb_apply_phys_vel(active_veh, fwd[0] * target, fwd[1] * target, vel.z + fwd[2] * 1.2f);
				}
			}
			if (g_vJumpKey) {
				bool r3_now = (pad & CB_PAD_R3) != 0 && (pad & CB_PAD_DPAD_DOWN) == 0;
				bool r3_prev = (prev_pad & CB_PAD_R3) != 0;
				if (r3_now && !r3_prev) (void)cb_veh_jump();
			}
		}
	}
	prev_pad = pad;

	/* 5b. Moon Gravity (ped on foot or active vehicle) & Fall Protection. */
	if (g_cbMoonGrav && !g_cbNoClip && ((uint32_t)g_frame % 2u) == 0u) {
		Entity m_ent = in_car ? active_car : ped_ent;
		uintptr_t m_ptr = in_car ? active_veh : ped;
		if (cb_entity_valid(m_ent) && cb_valid_ptr(m_ptr)) {
			uint64_t sargs[3] = {m_ent.slot[0], m_ent.slot[1], 0};
			NativeVector3 vel = nat_vec3(NATIVE_GET_ENTITY_SPEED_VECTOR, sargs, 3);
			if (vel.z > 1.2f || vel.z < -1.2f) {
				float new_vz = vel.z + 0.24f;
				if (new_vz < -6.5f) new_vz = -6.5f;
				cb_apply_phys_vel(m_ptr, vel.x, vel.y, new_vz);
			}
		}
	}

	if (ped) {
		bool want_fall = g_cbGod || g_cbNoFall || g_cbMoonGrav || g_cbNoClip ||
		                 ((int32_t)(s_fall_protect_until_frame - (uint32_t)g_frame) > 0);
		if (want_fall) {
			if (!fall_flag_applied || ((uint32_t)g_frame % 30u) == 0u) {
				((void (*)(void*, uint32_t, int32_t))(uintptr_t)GAME_SET_ENTITY_FLAG)(
				    (void*)ped, GAME_ENT_FLAG_PED_NO_FALL, 1);
				fall_flag_applied = 1;
			}
			if ((g_cbNoFall || g_cbSuperJump || g_cbMoonGrav) && !g_cbGod && !g_cbNoClip && !in_car &&
			    cb_entity_valid(ped_ent) && ((uint32_t)g_frame % 4u) == 0u) {
				uint64_t sargs[3] = {ped_ent.slot[0], ped_ent.slot[1], 0};
				NativeVector3 vel = nat_vec3(NATIVE_GET_ENTITY_SPEED_VECTOR, sargs, 3);
				if (vel.z < -16.0f) {
					cb_apply_phys_vel(ped, vel.x, vel.y, -8.0f);
				}
			}
		} else if (fall_flag_applied) {
			((void (*)(void*, uint32_t, int32_t))(uintptr_t)GAME_SET_ENTITY_FLAG)(
			    (void*)ped, GAME_ENT_FLAG_PED_NO_FALL, 0);
			fall_flag_applied = 0;
		}
	}

	/* 5c. Chaos effects & Live Speedometer. */
	cb_chaos_tick(ped, active_veh);

	if (((uint32_t)g_frame % 4u) == 0u) {
		bool want_menu_spd = (g_open && g_page == 37);
		bool want_hud_spd = (g_vSpeedoHud != 0 && in_car);
		if (want_menu_spd || want_hud_spd) {
			int32_t kmh = 0, mph = 0;
			if (in_car) {
				uint64_t sargs[3] = {active_car.slot[0], active_car.slot[1], 0};
				NativeVector3 vel = nat_vec3(NATIVE_GET_ENTITY_SPEED_VECTOR, sargs, 3);
				float spd = cb_sqrt(vel.x * vel.x + vel.y * vel.y + vel.z * vel.z);
				kmh = (int32_t)(spd * 3.6f + 0.5f);
				mph = (int32_t)(spd * 2.2369363f + 0.5f);
			}
			if (kmh != prev_speed_kmh) {
				prev_speed_kmh = kmh;
				cb_format_speed_kmh(g_vSpeedoText, sizeof(g_vSpeedoText), kmh, mph);
				if (want_menu_spd) ++g_rev;
			}
			if (want_hud_spd) {
				uintptr_t obj_mgr = *(const volatile uintptr_t*)(uintptr_t)GAME_OBJECTIVE_MANAGER;
				if (cb_valid_ptr(obj_mgr)) {
					char hud_line[64];
					static const char kSpdPfx[] = "Speed: ~b~";
					uint32_t p = 0;
					for (uint32_t i = 0; kSpdPfx[i] && p + 1u < sizeof(hud_line); ++i) hud_line[p++] = kSpdPfx[i];
					for (uint32_t i = 0; g_vSpeedoText[i] && p + 4u < sizeof(hud_line); ++i) hud_line[p++] = g_vSpeedoText[i];
					hud_line[p++] = '~';
					hud_line[p++] = 's';
					hud_line[p++] = '~';
					hud_line[p] = '\0';
					((void (*)(uintptr_t, const char*))(uintptr_t)GAME_OBJECTIVE_TEXT)(obj_mgr, hud_line);
					(void)nat1(NATIVE_0x2138E9FF1666FAAD, 0);
					speedo_hud_shown = 1;
				}
			} else if (speedo_hud_shown) {
				(void)nat0(NATIVE_0xD884BE07200F2BE8);
				speedo_hud_shown = 0;
			}
		} else if (speedo_hud_shown) {
			(void)nat0(NATIVE_0xD884BE07200F2BE8);
			speedo_hud_shown = 0;
		}
	}

	/* 6. Periodic script-thread maintenance. */
	if (wanted_clear_ticks > 0) {
		--wanted_clear_ticks;
		if (ped) cb_clear_wanted(ped, false);
	}
	if (cash_refresh_ticks > 0) {
		--cash_refresh_ticks;
		if (g_page == 48 && ((cash_refresh_ticks & 3) == 0)) {
			cb_cash_refresh_text(ped, g_cbCashTarget);
		}
	}

	if (((uint32_t)g_frame % 15u) != 0u) return;

	if (g_page == 48 && g_open) {
		cb_cash_refresh_text(ped, g_cbCashTarget);
	}

	if (ped) {
		if (g_cbNeverWanted) {
			uintptr_t comp = cb_player_comp(ped);
			if (comp && *(const volatile int32_t*)(comp + CB_COMP_WANTED_OFF) > 0) cb_clear_wanted(ped, false);
		}
		if (g_cbPoliceIgnore) cb_apply_police_ignore(ped, true);
	}

	if (active_veh && (g_vGod || g_cbAutoRepair)) {
		cb_restore_veh_parts(active_veh);
		if (g_cbAutoRepair) ((void (*)(uintptr_t))(uintptr_t)GAME_VEHICLE_FIX)(active_veh);
	}

	if (in_car && active_veh &&
	    (g_vInfFuel || g_vPowerMult > 0 || g_vGravityMode != 0 || g_vLowStance || g_vDoorLock || g_vSiren ||
	     g_vFullBeam)) {
		if (g_vInfFuel) cb_veh_apply_inf_fuel(active_car, true);
		if (g_vPowerMult > 0) cb_veh_apply_power(active_car, active_veh, g_vPowerMult);
		if (g_vGravityMode != 0) cb_veh_apply_gravity(active_veh, g_vGravityMode);
		if (g_vLowStance) (void)nat3(NATIVE_SET_VEHICLE_REDUCE_SUSP, active_car.slot[0], active_car.slot[1], 1u);
		if (g_vDoorLock) (void)nat3(NATIVE_SET_VEHICLE_DOORS_LOCKED, active_car.slot[0], active_car.slot[1], 2u);
		if (g_vSiren) (void)nat3(NATIVE_SET_VEHICLE_SIREN, active_car.slot[0], active_car.slot[1], 1u);
		if (g_vFullBeam) (void)nat3(NATIVE_SET_VEHICLE_FULLBEAM, active_car.slot[0], active_car.slot[1], 1u);
	}

	if (g_cbCrimLock) {
		(void)cb_write_crim_profile(
		    GAME_CHAR_HASH_JASON, g_cbCrimJasonVal, cb_crim_crack_for_tier(g_cbCrimJasonTier));
		(void)cb_write_crim_profile(
		    GAME_CHAR_HASH_LUCIA, g_cbCrimLuciaVal, cb_crim_crack_for_tier(g_cbCrimLuciaTier));
	}

	if (cb_entity_valid(ped_ent) &&
	    (g_cbGod || g_cbStamina || g_cbInfFocus || g_cbInvisible || g_cbFreezePos || g_wpnNoReload || g_cbAmmo ||
	     g_cbInfBreath || g_cbAutoClean)) {
		if (g_cbGod) {
			nat3(NATIVE_SET_PLAYER_INVINCIBLE, ped_ent.slot[0], ped_ent.slot[1], 1);
			nat3(NATIVE_SET_ENTITY_INVINCIBLE, ped_ent.slot[0], ped_ent.slot[1], 1);
			nat3(NATIVE_SET_ENTITY_CAN_BE_DAMAGED, ped_ent.slot[0], ped_ent.slot[1], 0);
		}
		if (g_cbStamina) {
			nat3(NATIVE_SET_PED_STAMINA_FULL_FRACTION, ped_ent.slot[0], ped_ent.slot[1], nat_float(1.0f));
		}
		if (g_cbInfFocus) {
			(void)nat3(NATIVE_SPECIAL_ABILITY_FILL_METER, ped_ent.slot[0], ped_ent.slot[1], 0u);
		}
		if (g_cbInvisible) {
			nat4(NATIVE_SET_ENTITY_VISIBLE, ped_ent.slot[0], ped_ent.slot[1], 0u, 0u);
		}
		if (g_cbFreezePos && !g_cbNoClip) {
			nat3(NATIVE_FREEZE_ENTITY_POSITION, ped_ent.slot[0], ped_ent.slot[1], 1u);
		}
		if (g_wpnNoReload) {
			(void)nat3(NATIVE_SET_PED_INFINITE_AMMO_CLIP, ped_ent.slot[0], ped_ent.slot[1], 1u);
		}
		if (g_cbAmmo) {
			(void)nat3(NATIVE_SET_PED_INFINITE_AMMO, ped_ent.slot[0], ped_ent.slot[1], 1u);
		}
		if (g_cbInfBreath) {
			(void)nat3(NATIVE_SET_PED_MAX_TIME_UNDERWATER, ped_ent.slot[0], ped_ent.slot[1], nat_float(50.0f));
			(void)nat1(NATIVE_RESET_PLAYER_UNDERWATER, 0u);
		}
		if (g_cbAutoClean) {
			(void)nat2(NATIVE_CLEAR_PED_BLOOD_DAMAGE, ped_ent.slot[0], ped_ent.slot[1]);
			(void)nat2(NATIVE_CLEAR_PED_WETNESS, ped_ent.slot[0], ped_ent.slot[1]);
		}
	}
}
