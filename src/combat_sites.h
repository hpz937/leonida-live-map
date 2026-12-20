#ifndef LEONIDA_COMBAT_SITES_H
#define LEONIDA_COMBAT_SITES_H

#include <stdint.h>

/*
 * Native eboot.bin (GTA VI PPSA38500 01.002.001) code-cave & hook sites for
 * the Combat, Money & Weapon Menu toggles.  Shared by LeonidaMenu (src/combat.c)
 * and LeonidaLoader (source/main.c), which unlocks every containing 16 KiB page
 * via ps5debug-NG CMD_PROC_PROTECT (prot = 7) before setting
 * ControlBlock.combat_magic.
 *
 * All offsets are RVAs relative to eboot image base (0x400000, no ASLR).
 * Caves are placed strictly inside 0x08F6A100..0x08F6A7FF so they never collide
 * with gtavi_fps.elf (0x08F69500..0x08F69570), VI-Patch caves (0x08F692E0..0x08F69FE6),
 * or external trainers at >= 0x08F6A800.
 */

enum {
	COMBAT_PATCH_GOD_MODE,
	COMBAT_PATCH_STAMINA,
	COMBAT_PATCH_NEVER_WANTED,
	COMBAT_PATCH_INF_AMMO,
	COMBAT_PATCH_NO_MONEY_DEC,
	COMBAT_PATCH_DISMEMBER_100,
	COMBAT_PATCH_EXPL_DISMEMBER,
	COMBAT_PATCH_GORE_BODIES,
	COMBAT_PATCH_INF_FOCUS,
	COMBAT_PATCH_COUNT
};

typedef struct CombatSite {
	uint32_t offset; /* eboot RVA (runtime VA = g_args->game_base + offset) */
	uint32_t size;   /* byte length */
	uint8_t patch;   /* COMBAT_PATCH_* */
	uint8_t is_hook; /* 1 = code/imm patch site, 0 = zeroed code cave */
} CombatSite;

#define COMBAT_SITE_COUNT 26
#define COMBAT_PAGE_SIZE 0x4000u

/* Written to ControlBlock.combat_magic once all combat_sites[] pages are RWX. */
#define LEONIDA_COMBAT_MAGIC UINT32_C(0x434d4233) /* "CMB3" */

static const CombatSite combat_sites[COMBAT_SITE_COUNT] = {
	/* Unlimited Health (God Mode): 3 caves + 2 aligned 6-byte prologue hooks */
	{0x08f6a100u, 210u, COMBAT_PATCH_GOD_MODE, 0},
	{0x08f6a1e0u, 79u,  COMBAT_PATCH_GOD_MODE, 0},
	{0x08f6a240u, 69u,  COMBAT_PATCH_GOD_MODE, 0},
	{0x01ffb4c0u, 6u,   COMBAT_PATCH_GOD_MODE, 1},
	{0x01ffa050u, 6u,   COMBAT_PATCH_GOD_MODE, 1},
	/* Unlimited Stamina: 1 cave + 1 aligned 6-byte prologue hook */
	{0x08f6a720u, 98u,  COMBAT_PATCH_STAMINA, 0},
	{0x02e5d930u, 6u,   COMBAT_PATCH_STAMINA, 1},
	/* Clear Wanted Level (Never Wanted): 1 cave + 1 aligned 7-byte hook */
	{0x08f6a600u, 257u, COMBAT_PATCH_NEVER_WANTED, 0},
	{0x023e3fe8u, 7u,   COMBAT_PATCH_NEVER_WANTED, 1},
	/* Infinite Ammo: 1 cave + 1 aligned 5-byte hook */
	{0x08f6a300u, 229u, COMBAT_PATCH_INF_AMMO, 0},
	{0x02427c08u, 5u,   COMBAT_PATCH_INF_AMMO, 1},
	/* No Money Decrease & No Arrest Confiscation: 3 relocated caves (0x08f6a400..0x08f6a49d) + 3 hooks */
	{0x08f6a400u, 54u,  COMBAT_PATCH_NO_MONEY_DEC, 0},
	{0x08f6a440u, 34u,  COMBAT_PATCH_NO_MONEY_DEC, 0},
	{0x08f6a470u, 45u,  COMBAT_PATCH_NO_MONEY_DEC, 0},
	{0x026a1507u, 8u,   COMBAT_PATCH_NO_MONEY_DEC, 1},
	{0x026a2317u, 7u,   COMBAT_PATCH_NO_MONEY_DEC, 1},
	{0x026a231eu, 5u,   COMBAT_PATCH_NO_MONEY_DEC, 1},
	/* 100% Limb/Head Dismemberment (NPC-only guard): 1 relocated cave (0x08f6a4b0..0x08f6a4eb) + 2 sites */
	{0x08f6a4b0u, 59u,  COMBAT_PATCH_DISMEMBER_100, 0},
	{0x050f3bb8u, 4u,   COMBAT_PATCH_DISMEMBER_100, 1},
	{0x050f36d2u, 8u,   COMBAT_PATCH_DISMEMBER_100, 1},
	/* Explosion Dismemberment: 1-byte jae -> jmp */
	{0x05d7a657u, 1u,   COMBAT_PATCH_EXPL_DISMEMBER, 1},
	/* Gore Dead Bodies (post-mortem dismemberment window -> INT32_MAX): 4-byte imm32 */
	{0x0603702eu, 4u,   COMBAT_PATCH_GORE_BODIES, 1},
	/* Infinite Focus (Special Ability): 2 caves (0x08f6a500..0x08f6a55c) + 2 7-byte drain hooks */
	{0x08f6a500u, 38u,  COMBAT_PATCH_INF_FOCUS, 0},
	{0x08f6a530u, 45u,  COMBAT_PATCH_INF_FOCUS, 0},
	{0x05e087f1u, 7u,   COMBAT_PATCH_INF_FOCUS, 1},
	{0x05e07eb6u, 7u,   COMBAT_PATCH_INF_FOCUS, 1},
};
_Static_assert(sizeof combat_sites / sizeof combat_sites[0] == COMBAT_SITE_COUNT, "combat site count");

#endif
