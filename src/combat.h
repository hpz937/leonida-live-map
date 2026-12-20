#ifndef LEONIDA_COMBAT_H
#define LEONIDA_COMBAT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
	CB_CRIM_TIER_PRO = 0,          /* 专业     (engine tier 7, val > -11.0,  crack = 0) */
	CB_CRIM_TIER_COLD = 1,         /* 冷酷     (engine tier 5, -41 < val <= -11, crack = 0) */
	CB_CRIM_TIER_VIOLENT = 2,      /* 暴力     (engine tier 4, -71 < val <= -41, crack = 0) */
	CB_CRIM_TIER_MANIAC = 3,       /* 疯狂     (engine tier 2, val <= -71.0, crack = 0) */
	CB_CRIM_TIER_IRREDEEMABLE = 4, /* 不可救药 (engine tier 2, val = -100.0, crack = 3) */
	CB_CRIM_TIER_COUNT = 5,
};

static inline int32_t cb_crim_clamp_val(int32_t val)
{
	if (val < -100) return -100;
	if (val > 10) return 10;
	return val;
}

static inline int32_t cb_crim_val_for_tier(int32_t tier)
{
	switch (tier) {
	case CB_CRIM_TIER_PRO: return 10;
	case CB_CRIM_TIER_COLD: return -25;
	case CB_CRIM_TIER_VIOLENT: return -55;
	case CB_CRIM_TIER_MANIAC: return -85;
	case CB_CRIM_TIER_IRREDEEMABLE: return -100;
	default: return -25;
	}
}

static inline int32_t cb_crim_crack_for_tier(int32_t tier)
{
	return tier == CB_CRIM_TIER_IRREDEEMABLE ? 3 : 0;
}

static inline int32_t cb_crim_tier_from_state(float val, int32_t crack_stage)
{
	if (crack_stage == 3) return CB_CRIM_TIER_IRREDEEMABLE;
	if (val <= -71.0f) return CB_CRIM_TIER_MANIAC;
	if (val <= -41.0f) return CB_CRIM_TIER_VIOLENT;
	if (val <= -11.0f) return CB_CRIM_TIER_COLD;
	return CB_CRIM_TIER_PRO;
}

static inline void cb_hsv_hue_to_rgb(int32_t hue_deg, int32_t* out_r, int32_t* out_g, int32_t* out_b)
{
	int32_t h = hue_deg % 360;
	if (h < 0) h += 360;
	int32_t region = h / 60;
	int32_t rem = h % 60;
	int32_t asc = (rem * 255) / 60;
	int32_t desc = 255 - asc;
	int32_t r = 255, g = 0, b = 0;
	switch (region) {
	case 0: r = 255; g = asc; b = 0; break;
	case 1: r = desc; g = 255; b = 0; break;
	case 2: r = 0; g = 255; b = asc; break;
	case 3: r = 0; g = desc; b = 255; break;
	case 4: r = asc; g = 0; b = 255; break;
	default: r = 255; g = 0; b = desc; break;
	}
	if (out_r) *out_r = r;
	if (out_g) *out_g = g;
	if (out_b) *out_b = b;
}

static inline float cb_veh_gravity_value(int32_t mode)
{
	switch (mode) {
	case 1: return 0.0f;  /* 失重悬浮 */
	case 2: return 1.6f;  /* 月球低重力 */
	case 3: return 22.0f; /* 超强抓地下压力 */
	default: return 9.8f; /* 游戏默认 */
	}
}

/* Camera basis in GAME_CAMERA_FRAME_BASE: +0x40 = right, +0x60 = backward (look = -cam_fwd). */
static inline void cb_noclip_step_delta(const float cam_right[3], const float cam_fwd[3], uint32_t pad_bits,
                                        int32_t speed_setting, float out_delta[3])
{
	out_delta[0] = 0.0f;
	out_delta[1] = 0.0f;
	out_delta[2] = 0.0f;
	if (!cam_right || !cam_fwd) return;
	for (int i = 0; i < 3; ++i) {
		if (!(cam_right[i] == cam_right[i]) || !(cam_fwd[i] == cam_fwd[i])) return;
	}

	float fwd_in = 0.0f, right_in = 0.0f, up_in = 0.0f;
	if (pad_bits & 0x0010u) fwd_in += 1.0f;   /* D-Pad Up */
	if (pad_bits & 0x0040u) fwd_in -= 1.0f;   /* D-Pad Down */
	if (pad_bits & 0x0020u) right_in += 1.0f; /* D-Pad Right */
	if (pad_bits & 0x0080u) right_in -= 1.0f; /* D-Pad Left */
	if (pad_bits & 0x0200u) up_in += 1.0f;    /* R2 ascend */
	if (pad_bits & 0x0100u) up_in -= 1.0f;    /* L2 descend */

	if (fwd_in == 0.0f && right_in == 0.0f && up_in == 0.0f) return;

	if (speed_setting < 1) speed_setting = 1;
	if (speed_setting > 100) speed_setting = 100;
	float step = (float)speed_setting * 0.025f;
	if (pad_bits & 0x0800u) step *= 3.0f; /* R1 boost */

	out_delta[0] = (-cam_fwd[0] * fwd_in + cam_right[0] * right_in) * step;
	out_delta[1] = (-cam_fwd[1] * fwd_in + cam_right[1] * right_in) * step;
	out_delta[2] = (-cam_fwd[2] * fwd_in + cam_right[2] * right_in + up_in) * step;
}

enum {
	CB_CASH_TARGET_ACTIVE = 0,    /* 当前角色随身现金 */
	CB_CASH_TARGET_CHECKING = 1,  /* 元交 - 活期账户 (bank_checking) */
	CB_CASH_TARGET_SAVINGS = 2,   /* 元交 - 家庭储蓄 (bank_savings) */
	CB_CASH_TARGET_SAFEHOUSE = 3, /* 安全屋藏匿处现金 (0xbad2e902 -> 0xf03af3b9) */
	CB_CASH_TARGET_JASON = 4,     /* 杰森随身现金 */
	CB_CASH_TARGET_LUCIA = 5,     /* 露西娅随身现金 */
	CB_CASH_TARGET_COUNT = 6,
};

static inline uint32_t cb_cash_target_fallback_slot(int32_t target)
{
	switch (target) {
	case CB_CASH_TARGET_CHECKING: return UINT32_C(0x006854cf);
	case CB_CASH_TARGET_SAVINGS: return UINT32_C(0x937a1270);
	default: return UINT32_C(0xf8248dc6);
	}
}

/* ---- Vehicle Tracker & Personal Vehicle pure helpers (PPSA38500 01.002.001) ---- */

#define CB_COMP09_FLAG_ALARM   UINT32_C(0x00000001) /* comp09+0x18 bit 0: car alarm */
#define CB_COMP09_FLAG_TRACKER UINT32_C(0x01000000) /* comp09+0x18 bit 24: active tracker */
#define CB_COMP09_FLAG_PV      UINT32_C(0x10000000) /* comp09+0x18 bit 28: personal vehicle */
#define CB_COMP09_FLAG1C_IMP   UINT32_C(0x00002000) /* comp09+0x1c bit 13: player-interacted vehicle */

static inline uint32_t cb_buf_rd32(const uint8_t* p)
{
	uint32_t v;
	__builtin_memcpy(&v, p, sizeof(v));
	return v;
}

static inline void cb_buf_wr32(uint8_t* p, uint32_t v)
{
	__builtin_memcpy(p, &v, sizeof(v));
}

static inline uint64_t cb_buf_rd64(const uint8_t* p)
{
	uint64_t v;
	__builtin_memcpy(&v, p, sizeof(v));
	return v;
}

static inline void cb_buf_wr64(uint8_t* p, uint64_t v)
{
	__builtin_memcpy(p, &v, sizeof(v));
}

static inline void cb_comp09_clear_tracker_flags(uint8_t* comp09)
{
	if (!comp09) return;
	uint32_t f18 = cb_buf_rd32(comp09 + 0x18u);
	f18 &= ~(CB_COMP09_FLAG_TRACKER | CB_COMP09_FLAG_ALARM);
	cb_buf_wr32(comp09 + 0x18u, f18);
}

static inline uint32_t cb_comp09_claim_pv_flags(uint8_t* comp09, uint32_t fallback_hash)
{
	if (!comp09) return 0;
	uint32_t f18 = cb_buf_rd32(comp09 + 0x18u);
	f18 &= ~(CB_COMP09_FLAG_TRACKER | CB_COMP09_FLAG_ALARM);
	f18 |= CB_COMP09_FLAG_PV;
	cb_buf_wr32(comp09 + 0x18u, f18);

	uint32_t f1c = cb_buf_rd32(comp09 + 0x1cu);
	f1c |= CB_COMP09_FLAG1C_IMP;
	cb_buf_wr32(comp09 + 0x1cu, f1c);

	uint32_t inst_hash = cb_buf_rd32(comp09 + 0x9cu);
	if (inst_hash == 0u || inst_hash == UINT32_C(0x077e9145) || inst_hash == UINT32_C(0xebe23568)) {
		inst_hash = (fallback_hash ^ UINT32_C(0x5bd1e995)) | 1u;
		cb_buf_wr32(comp09 + 0x9cu, inst_hash);
	}
	cb_buf_wr32(comp09 + 0xa0u, 3u);
	cb_buf_wr32(comp09 + 0xa4u, 1u);
	cb_buf_wr32(comp09 + 0xa8u, 3u);
	return inst_hash;
}

static inline uint32_t cb_inv_find_veh_def_in_db(const uint8_t* db_arr, uint16_t cnt, uint32_t target_b0)
{
	if (!db_arr || cnt == 0 || target_b0 == 0) return 0;
	for (uint16_t i = 0; i < cnt; ++i) {
		const uint8_t* ent = db_arr + (size_t)i * 0x68u;
		if (cb_buf_rd32(ent + 0x18u) == UINT32_C(0xdd245b9c) && cb_buf_rd32(ent + 0x30u) == target_b0) {
			return cb_buf_rd32(ent + 0x00u);
		}
	}
	return 0;
}

/* Pure helpers for all 6 live-verified GTA VI tracker VehicleItem hashes (cat 0x8c570222). */
static inline bool cb_is_tracker_item_hash(uint32_t h)
{
	return h == UINT32_C(0x8bc8be8d) || h == UINT32_C(0xbcd8a25f) ||
	       h == UINT32_C(0x2147f71c) || h == UINT32_C(0x6cfddd3e) ||
	       h == UINT32_C(0x499debec) || h == UINT32_C(0x3a402c7e);
}

static inline const char* cb_tracker_item_cn_name(uint32_t h)
{
	switch (h) {
	case UINT32_C(0x8bc8be8d): return "Basic tracker";
	case UINT32_C(0xbcd8a25f): return "Advanced tracker";
	case UINT32_C(0x2147f71c): return "Alarm tracker";
	case UINT32_C(0x6cfddd3e): return "Military tracker";
	case UINT32_C(0x499debec): return "Air tracker";
	case UINT32_C(0x3a402c7e): return "Special tracker";
	default: return "Vehicle tracker";
	}
}

static inline void cb_veh_record_apply_pv(uint8_t* rec, uint32_t fallback_owner_hash)
{
	if (!rec) return;
	cb_buf_wr32(rec + 0x108u, 1u);
	rec[0x10cu] = 1u;
	rec[0x10du] = 0u;
	rec[0x10eu] = 0u;
	if (fallback_owner_hash && cb_buf_rd32(rec + 0x128u) == 0u) {
		cb_buf_wr32(rec + 0x128u, fallback_owner_hash);
	}
	cb_buf_wr32(rec + 0x170u, UINT32_C(0x00010000));
}

static inline void cb_pscript_promote_pv_slot0(uint8_t* pv_tbl, const uint64_t handle[2])
{
	if (!pv_tbl || !handle || !handle[0] || !handle[1]) return;
	cb_buf_wr64(pv_tbl + 0x14u, handle[0]);
	cb_buf_wr64(pv_tbl + 0x1cu, handle[1]);
	cb_buf_wr32(pv_tbl + 0x24u, 1u);
}

static inline void cb_format_speed_kmh(char* out, uint32_t cap, int32_t kmh, int32_t mph)
{
	if (!out || cap < 8u) return;
	if (kmh < 0) kmh = 0;
	if (mph < 0) mph = 0;
	char d1[12], d2[12];
	uint32_t n1 = 0, n2 = 0;
	uint32_t v1 = (uint32_t)kmh, v2 = (uint32_t)mph;
	do { d1[n1++] = (char)('0' + (v1 % 10u)); v1 /= 10u; } while (v1 && n1 < 11u);
	do { d2[n2++] = (char)('0' + (v2 % 10u)); v2 /= 10u; } while (v2 && n2 < 11u);
	uint32_t p = 0;
	while (n1 && p + 1u < cap) out[p++] = d1[--n1];
	static const char kMid[] = " km/h (";
	for (uint32_t i = 0; kMid[i] && p + 1u < cap; ++i) out[p++] = kMid[i];
	while (n2 && p + 1u < cap) out[p++] = d2[--n2];
	static const char kEnd[] = " mph)";
	for (uint32_t i = 0; kEnd[i] && p + 1u < cap; ++i) out[p++] = kEnd[i];
	out[p] = '\0';
}

/* Identity guard for pscript VehRecord in offline snapshot buffers (without dereferencing tp). */
static inline uint8_t* cb_find_unique_veh_record(uint8_t* heap, size_t len,
                                                const uint64_t handle[2])
{
	const size_t record_size = 0x1f4u;
	if (!heap || !handle || !handle[0] || !handle[1] || len < record_size || len > 0x2000000u)
		return NULL;
	uint8_t* found = NULL;
	for (size_t off = 0; off <= len - record_size; off += 8u) {
		uint8_t* rec = heap + off;
		if (cb_buf_rd64(rec + 0xf8u) != handle[0] || cb_buf_rd64(rec + 0x100u) != handle[1]) continue;
		uint64_t tp = cb_buf_rd64(rec);
		if (tp < UINT64_C(0x80000000000) || tp >= UINT64_C(0x82000000000) || (tp & 7u)) continue;
		if (cb_buf_rd64(rec + 0x90u) != UINT64_C(0x0000006400000000) ||
		    cb_buf_rd64(rec + 0x98u) != UINT64_C(0x0100000001000000)) continue;
		if (found) return NULL;
		found = rec;
	}
	return found;
}

void combat_tick(void);

#endif
