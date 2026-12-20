#include "visual.h"

#include "globals.h"
#include "runtime.h"
#include "visual_sites.h"

/*
 * Live-verified VI-Patch & EizoVoid (PPSA38500.xml, GTA VI 01.002.001) post-effect
 * and stability toggles.  Every site's original bytes were read back directly from
 * the running PPSA38500 eboot.bin process on FW 13.60.
 */

#define VIS_SOUND_DENIED UINT32_C(0xc9206cac)

/* ---- original bytes (eboot 01.002.001, read at the site) -------------------------------- */

static const uint8_t vis_orig_vignette_a[6] = {0x0f, 0x85, 0xa3, 0x00, 0x00, 0x00};
static const uint8_t vis_orig_vignette_b[6] = {0x0f, 0x85, 0x30, 0x01, 0x00, 0x00};

static const uint8_t vis_orig_dark_a[8] = {0xc5, 0xf8, 0x10, 0x05, 0xfe, 0x2b, 0x2e, 0x07};
static const uint8_t vis_orig_dark_b[8] = {0xc5, 0xfa, 0x10, 0x05, 0xff, 0x2b, 0x2e, 0x07};
static const uint8_t vis_orig_dark_c[9] = {0xc5, 0xf8, 0xc6, 0x05, 0xf4, 0x2b, 0x2e, 0x07, 0x4c};
static const uint8_t vis_orig_dark_d[8] = {0xc5, 0xfa, 0x10, 0x05, 0x8d, 0x2b, 0x2e, 0x07};
static const uint8_t vis_orig_dark_e[9] = {0xc5, 0xf8, 0xc6, 0x05, 0x82, 0x2b, 0x2e, 0x07, 0x4c};

static const uint8_t vis_orig_dof[1] = {0x02};

static const uint8_t vis_orig_flare_a[23] = {0xc4, 0xc1, 0x7a, 0x10, 0x86, 0xf4, 0x01, 0x00, 0x00, 0xc5, 0xf0, 0x57,
                                             0xc9, 0xc5, 0xf8, 0x2e, 0xc1, 0x0f, 0x87, 0xec, 0x07, 0x00, 0x00};
static const uint8_t vis_orig_flare_b[4] = {0x2c, 0x5e, 0x92, 0x4b};
static const uint8_t vis_orig_flare_c[4] = {0x2c, 0x5e, 0x92, 0x4b};

/* `call 0x3ced9f0` at 0x03cec0ef and 0x03cec232 (motion blur strength evaluation) */
static const uint8_t vis_orig_mblur_a[5] = {0xe8, 0xfc, 0x18, 0x00, 0x00};
static const uint8_t vis_orig_mblur_b[5] = {0xe8, 0xb9, 0x17, 0x00, 0x00};

/* Camera shake entry & multipliers at 0x012c6c40, 0x04a7bfa1, 0x04a7c614 */
static const uint8_t vis_orig_shake_a[4] = {0xc5, 0xf0, 0x57, 0xc9};
static const uint8_t vis_orig_shake_b[6] = {0xc4, 0xc1, 0x72, 0x59, 0x4e, 0x30};
static const uint8_t vis_orig_shake_c[5] = {0xc5, 0xfa, 0x59, 0x47, 0x30};

/* AU/NZ censorship flag setup at 0x0887b8a4: `mov ecx, edi; or ecx, 0x1000` */
static const uint8_t vis_orig_uncens[8] = {0x89, 0xf9, 0x81, 0xc9, 0x00, 0x10, 0x00, 0x00};

/* Close-game shutdown flag immediate at 0x069743b2 */
static const uint8_t vis_orig_closefix[1] = {0x20};

/* ---- patched bytes ---------------------------------------------------------------------- */

static const uint8_t vis_patch_vignette_a[6] = {0xe9, 0xa4, 0x00, 0x00, 0x00, 0x90};
static const uint8_t vis_patch_vignette_b[6] = {0xe9, 0x31, 0x01, 0x00, 0x00, 0x90};

static const uint8_t vis_patch_dark_a[8] = {0xc5, 0xf8, 0x10, 0x05, 0xe2, 0x76, 0x7c, 0x03};
static const uint8_t vis_patch_dark_b[8] = {0xc5, 0xfa, 0x10, 0x05, 0x57, 0xf7, 0x7d, 0x03};
static const uint8_t vis_patch_dark_c[9] = {0xc5, 0xf8, 0xc6, 0x05, 0x48, 0xf7, 0x7d, 0x03, 0x4c};
static const uint8_t vis_patch_dark_d[8] = {0xc5, 0xfa, 0x10, 0x05, 0x8d, 0xf6, 0x7d, 0x03};
static const uint8_t vis_patch_dark_e[9] = {0xc5, 0xf8, 0xc6, 0x05, 0x7e, 0xf6, 0x7d, 0x03, 0x4c};

static const uint8_t vis_patch_dof[1] = {0x00};

static const uint8_t vis_patch_flare_a[23] = {0xc5, 0xfa, 0x10, 0x05, 0x77, 0xa3, 0x45, 0x09, 0xe9, 0xf6, 0x07, 0x00,
                                              0x00, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90};
static const uint8_t vis_patch_flare_b[4] = {0x94, 0xad, 0xe9, 0x17};
static const uint8_t vis_patch_flare_c[4] = {0x94, 0xad, 0xe9, 0x17};

static const uint8_t vis_patch_mblur_a[5] = {0xc5, 0xf8, 0x57, 0xc0, 0x90};
static const uint8_t vis_patch_mblur_b[5] = {0xc5, 0xf8, 0x57, 0xc0, 0x90};

static const uint8_t vis_patch_shake_a[4] = {0xc3, 0x90, 0x90, 0x90};
static const uint8_t vis_patch_shake_b[6] = {0xe9, 0xf1, 0x05, 0x00, 0x00, 0x90};
static const uint8_t vis_patch_shake_c[5] = {0xe9, 0x0f, 0x06, 0x00, 0x00};

static const uint8_t vis_patch_uncens[8] = {0x40, 0x0f, 0xb6, 0xcf, 0x80, 0xcd, 0x10, 0x90};
static const uint8_t vis_patch_closefix[1] = {0x01};

typedef struct VisBytes {
	const uint8_t* original;
	const uint8_t* patched;
} VisBytes;

static const VisBytes vis_bytes[VISUAL_SITE_COUNT] = {
    {vis_orig_vignette_a, vis_patch_vignette_a},
    {vis_orig_vignette_b, vis_patch_vignette_b},
    {vis_orig_dark_a, vis_patch_dark_a},
    {vis_orig_dark_b, vis_patch_dark_b},
    {vis_orig_dark_c, vis_patch_dark_c},
    {vis_orig_dark_d, vis_patch_dark_d},
    {vis_orig_dark_e, vis_patch_dark_e},
    {vis_orig_dof, vis_patch_dof},
    {vis_orig_flare_a, vis_patch_flare_a},
    {vis_orig_flare_b, vis_patch_flare_b},
    {vis_orig_flare_c, vis_patch_flare_c},
    {vis_orig_mblur_a, vis_patch_mblur_a},
    {vis_orig_mblur_b, vis_patch_mblur_b},
    {vis_orig_shake_a, vis_patch_shake_a},
    {vis_orig_shake_b, vis_patch_shake_b},
    {vis_orig_shake_c, vis_patch_shake_c},
    {vis_orig_uncens, vis_patch_uncens},
    {vis_orig_closefix, vis_patch_closefix},
};

static int32_t* const vis_value[VIS_PATCH_COUNT] = {
    &g_visVignette,
    &g_visDarkEdges,
    &g_visDof,
    &g_visLensFlare,
    &g_visMotionBlur,
    &g_visNoCamShake,
    &g_visUncensored,
    &g_visCloseFix,
};

/* ---- writers ---------------------------------------------------------------------------- */

static inline uint8_t* vis_mem(uint32_t offset)
{
	return (uint8_t*)(uintptr_t)(g_args->game_base + offset);
}

static void vis_word3(uint8_t* site, const uint8_t* to)
{
	unsigned shift = (unsigned)((uintptr_t)site & 7) * 8;
	if (shift > 40) {
		for (unsigned i = 3; i-- > 0;) site[i] = to[i];
		return;
	}
	volatile uint64_t* word = (volatile uint64_t*)((uintptr_t)site & ~(uintptr_t)7);
	uint64_t value = (uint64_t)(to[0] | to[1] << 8 | to[2] << 16) << shift;
	*word = (*word & ~(UINT64_C(0xffffff) << shift)) | value;
}

static void vis_pair(uint8_t* site, const uint8_t* to)
{
	*(volatile uint16_t*)site = (uint16_t)(to[0] | to[1] << 8);
}

static void vis_jcc(uint8_t* site, const uint8_t* to, int on, unsigned park, int wide)
{
	if (on) {
		site[park] = to[park];
		if (wide)
			vis_word3(site, to);
		else
			vis_pair(site, to);
		site[5] = to[5];
	} else {
		site[5] = to[5];
		if (wide)
			vis_word3(site, to);
		else
			vis_pair(site, to);
		site[park] = to[park];
	}
}

static void vis_disp(uint8_t* site, const uint8_t* to, unsigned size)
{
	for (unsigned i = size; i-- > 0;)
		if (site[i] != to[i]) site[i] = to[i];
}

static void vis_park_block(uint8_t* site, const uint8_t* to, unsigned size)
{
	uint16_t jmp_over = (uint16_t)(0xeb | ((size - 2u) << 8));
	*(volatile uint16_t*)site = jmp_over;
	__asm__ volatile("mfence" ::: "memory");
	for (unsigned i = 2; i < size; ++i) site[i] = to[i];
	__asm__ volatile("mfence" ::: "memory");
	*(volatile uint16_t*)site = (uint16_t)(to[0] | (to[1] << 8));
}

static void vis_apply(const VisualSite* site, const VisBytes* bytes, int on)
{
	uint8_t* mem = vis_mem(site->offset);
	const uint8_t* to = on ? bytes->patched : bytes->original;
	switch (site->plan) {
	case VIS_PLAN_JCC_LO: vis_jcc(mem, to, on, 2, 0); break;
	case VIS_PLAN_JCC_HI: vis_jcc(mem, to, on, 3, 1); break;
	case VIS_PLAN_DESC: vis_disp(mem, to, site->size); break;
	case VIS_PLAN_BYTE: *mem = *to; break;
	case VIS_PLAN_FLARE: vis_park_block(mem, to, 23u); break;
	case VIS_PLAN_IMM32:
		*(volatile uint32_t*)mem = (uint32_t)(to[0] | to[1] << 8 | to[2] << 16 | (uint32_t)to[3] << 24);
		break;
	case VIS_PLAN_IMM32_LO:
		*(volatile uint16_t*)(mem + 2) = (uint16_t)(to[2] | to[3] << 8);
		*(volatile uint16_t*)mem = (uint16_t)(to[0] | to[1] << 8);
		break;
	case VIS_PLAN_PARK5: vis_park_block(mem, to, 5u); break;
	case VIS_PLAN_PARK6: vis_park_block(mem, to, 6u); break;
	case VIS_PLAN_PARK8: vis_park_block(mem, to, 8u); break;
	}
}

static int vis_state(int patch)
{
	int seen_patched = 0, seen_original = 0;
	for (int i = 0; i < VISUAL_SITE_COUNT; ++i) {
		const VisualSite* site = &visual_sites[i];
		if (site->patch != patch) continue;
		const uint8_t* mem = vis_mem(site->offset);
		int patched = 1, original = 1;
		for (unsigned b = 0; b < site->size; ++b) {
			if (mem[b] != vis_bytes[i].patched[b]) patched = 0;
			if (mem[b] != vis_bytes[i].original[b]) original = 0;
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

/* inlined into script_hook */
void visual_tick(void)
{
	static int32_t applied[VIS_PATCH_COUNT];
	static int ready;
	if (!g_args) return;
	if (!ready) {
		ready = 1;
		for (int patch = 0; patch < VIS_PATCH_COUNT; ++patch) {
			int state = vis_state(patch);
			applied[patch] = state > 0;
			*vis_value[patch] = applied[patch];
		}
	}
	for (int patch = 0; patch < VIS_PATCH_COUNT; ++patch) {
		int32_t want = *vis_value[patch] != 0;
		if (want == applied[patch]) continue;
		if (g_args->visual_magic != LEONIDA_VISUAL_MAGIC || vis_state(patch) != applied[patch]) {
			*vis_value[patch] = applied[patch];
			sound_hash(VIS_SOUND_DENIED);
			continue;
		}
		for (int i = 0; i < VISUAL_SITE_COUNT; ++i)
			if (visual_sites[i].patch == patch) vis_apply(&visual_sites[i], &vis_bytes[i], want);
		applied[patch] = want;
	}
}
