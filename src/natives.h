#ifndef LEONIDA_NATIVES_H
#define LEONIDA_NATIVES_H

#include <stdint.h>

/* Kyty charge le jeu a 0x900000000 ; sur PS5 c est 0x400000. */
#ifndef GTA_DELTA
#define GTA_DELTA UINT64_C(0x8FFC00000)
#endif

#include <stdbool.h>
#include <stddef.h>

/* GTA VI PPSA38500 01.002.001 direct-handler ABI. Arguments are 64-bit
 * slots, not source-level parameters: Entity values occupy two slots. */
typedef struct NativeCtx {
	const uint64_t* args;     /* 0x00 */
	void* result;             /* 0x08 */
	int32_t arg_count;        /* 0x10: slot count */
	uint32_t data_count;      /* 0x14: cleared by the menu */
	unsigned char data[0x30]; /* 0x18: zeroed context scratch */
} NativeCtx;

_Static_assert(offsetof(NativeCtx, args) == 0x00, "native args offset");
_Static_assert(offsetof(NativeCtx, result) == 0x08, "native result offset");
_Static_assert(offsetof(NativeCtx, arg_count) == 0x10, "native count offset");
_Static_assert(offsetof(NativeCtx, data_count) == 0x14, "native data count offset");
_Static_assert(offsetof(NativeCtx, data) == 0x18, "native scratch offset");
_Static_assert(sizeof(NativeCtx) == 0x48, "native context size");

typedef struct NativeResult {
	uint64_t slot[4];
} NativeResult;
typedef struct NativeVector3 {
	float x, y, z, w;
} NativeVector3;

/* Result storage is 32 zeroed bytes, sufficient for the observed results.
 * In particular, do not use nat_call for a two-slot Entity result. */
static inline NativeResult nat_result(uintptr_t handler, const uint64_t* args, int n)
{
	uint64_t empty_args[4] = {0};
	NativeResult result = {{0}};
	NativeCtx ctx = {.args = args ? args : empty_args, .result = &result, .arg_count = n};
	((void (*)(NativeCtx*))handler)(&ctx);
	return result;
}
static inline uint64_t nat_call(uintptr_t handler, const uint64_t* args, int n)
{
	return nat_result(handler, args, n).slot[0];
}
static inline uint64_t nat0(uintptr_t h)
{
	return nat_call(h, NULL, 0);
}
static inline uint64_t nat1(uintptr_t h, uint64_t a)
{
	return nat_call(h, (uint64_t[]){a}, 1);
}
static inline uint64_t nat2(uintptr_t h, uint64_t a, uint64_t b)
{
	return nat_call(h, (uint64_t[]){a, b}, 2);
}
static inline uint64_t nat3(uintptr_t h, uint64_t a, uint64_t b, uint64_t c)
{
	return nat_call(h, (uint64_t[]){a, b, c}, 3);
}
static inline uint64_t nat4(uintptr_t h, uint64_t a, uint64_t b, uint64_t c, uint64_t d)
{
	return nat_call(h, (uint64_t[]){a, b, c, d}, 4);
}
static inline uint64_t nat5(uintptr_t h, uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e)
{
	return nat_call(h, (uint64_t[]){a, b, c, d, e}, 5);
}
static inline uint64_t nat6(uintptr_t h, uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e, uint64_t f)
{
	return nat_call(h, (uint64_t[]){a, b, c, d, e, f}, 6);
}

/* The menu puts the IEEE binary32 bits in the low half of a zeroed slot. */
static inline uint64_t nat_float(float value)
{
	union {
		float f;
		uint32_t u;
	} bits = {.f = value};
	return bits.u;
}
static inline float nat_as_float(uint64_t value)
{
	union {
		uint32_t u;
		float f;
	} bits = {.u = (uint32_t)value};
	return bits.f;
}
static inline uint64_t nat_vec_xy(float x, float y)
{
	float xy[2] = {x, y};
	uint64_t bits;
	__builtin_memcpy(&bits, xy, sizeof(bits));
	return bits;
}
/* This build's handler writes four contiguous floats directly to result;
 * there is no post-call vector fixup at the observed menu call sites. */
static inline NativeVector3 nat_vec3(uintptr_t handler, const uint64_t* args, int n)
{
	union {
		NativeResult raw;
		NativeVector3 vector;
	} result;
	result.raw = nat_result(handler, args, n);
	return result.vector;
}

#define NATIVE_0x61E3F9C208A4F29D (UINT64_C(0x6eed140) + GTA_DELTA)    /* 0x61E3F9C208A4F29D: () -> Any */
#define NATIVE_GET_VEHICLE_PED_IS_IN (UINT64_C(0x6eeeb50) + GTA_DELTA) /* 0xE5D157829F6B52FE: (Entity ped, BOOL includeLast) -> Entity */
#define NATIVE_SET_CLOCK_TIME                                                                                          \
	(UINT64_C(0x6f144d0) + GTA_DELTA) /* 0x04D21127C5AD3A60: (int hour, int minute, int second, BOOL fireEvent) -> void */
#define NATIVE_GET_ENTITY_COORDS (UINT64_C(0x6f5d2e0) + GTA_DELTA)     /* 0x6C660BB25792A0F9: (Entity p0, BOOL alive) -> Vector3 */
#define NATIVE_SET_ENTITY_INVINCIBLE (UINT64_C(0x6f63a70) + GTA_DELTA) /* 0x3BD903475A3C78C9: (Entity p0, BOOL toggle) -> void */
#define NATIVE_0xEC63BA54940423B9 (UINT64_C(0x6f73ed0) + GTA_DELTA)    /* 0xEC63BA54940423B9: () -> Any */
#define NATIVE_0xA3DF0FC3F6E71CA9 (UINT64_C(0x6f753e0) + GTA_DELTA)    /* 0xA3DF0FC3F6E71CA9: () -> Any */
#define NATIVE_0x9F47B86CD5A28148 (UINT64_C(0x6f7f5f0) + GTA_DELTA)    /* 0x9F47B86CD5A28148: () -> Any */
#define NATIVE_0xC55C0C33D58CEC75 (UINT64_C(0x6f7f960) + GTA_DELTA)    /* 0xC55C0C33D58CEC75: () -> Any */
#define NATIVE_0x29CB6E04F1C0B50D (UINT64_C(0x6f84040) + GTA_DELTA)    /* 0x29CB6E04F1C0B50D: () -> Any */
#define NATIVE_0xDF6B189FEBC2F881 (UINT64_C(0x6f87970) + GTA_DELTA)    /* 0xDF6B189FEBC2F881: () -> Any */
#define NATIVE_0x3AB3C0C80248B363 (UINT64_C(0x6f88150) + GTA_DELTA)    /* 0x3AB3C0C80248B363: () -> Any */
#define NATIVE_0x33E80177B03DA5B6 (UINT64_C(0x6facbf0) + GTA_DELTA)    /* 0x33E80177B03DA5B6: () -> Any */
#define NATIVE_0xFCB8DFE9665755DB (UINT64_C(0x6fadd30) + GTA_DELTA)    /* 0xFCB8DFE9665755DB: () -> Any */
#define NATIVE_0x8D7FC24751107432 (UINT64_C(0x6faeea0) + GTA_DELTA)    /* 0x8D7FC24751107432: () -> Any */
#define NATIVE_0xF3C87E2F9F2FF6B1 (UINT64_C(0x6faefa0) + GTA_DELTA)    /* 0xF3C87E2F9F2FF6B1: (Any out) -> void */
#define NATIVE_0x702229C7017811F7 (UINT64_C(0x6faf1d0) + GTA_DELTA)    /* 0x702229C7017811F7: () -> Any */
#define NATIVE_0x015459341C6A1F83 (UINT64_C(0x6fb1940) + GTA_DELTA)    /* 0x015459341C6A1F83: () -> Any */
#define NATIVE_0xB50C7619AE6B8700 (UINT64_C(0x6fb2990) + GTA_DELTA)    /* 0xB50C7619AE6B8700: (Entity ped, Hash requestHandle) -> void */
#define NATIVE_0x720E1FEEB8C2F549 (UINT64_C(0x6fc45c0) + GTA_DELTA)    /* 0x720E1FEEB8C2F549: () -> Any */
#define NATIVE_0x01F6A4A5A6E8B0E5 (UINT64_C(0x6fc52e0) + GTA_DELTA)    /* 0x01F6A4A5A6E8B0E5: (Hash weather, Any p1) -> void */
#define NATIVE_0xECE1B51627A201A3 (UINT64_C(0x6fcc050) + GTA_DELTA)    /* 0xECE1B51627A201A3: () -> Any */
#define NATIVE_0x2BA240376BEA9F2D (UINT64_C(0x6fd76d0) + GTA_DELTA)    /* 0x2BA240376BEA9F2D: () -> Any */
#define NATIVE_0xA3B96F8F322C9361 (UINT64_C(0x6fd8050) + GTA_DELTA)    /* 0xA3B96F8F322C9361: () -> Any */
#define NATIVE_0x4097FE9742C2CC15 (UINT64_C(0x6fd81e0) + GTA_DELTA)    /* 0x4097FE9742C2CC15: () -> Any */
#define NATIVE_0x11D6124E121B891A (UINT64_C(0x7031c70) + GTA_DELTA)    /* 0x11D6124E121B891A: () -> Any */
#define NATIVE_0x066C9A3A33F10EBF (UINT64_C(0x7033b20) + GTA_DELTA)    /* 0x066C9A3A33F10EBF: () -> Any */
#define NATIVE_SET_PED_CONFIG_FLAG (UINT64_C(0x703ee80) + GTA_DELTA)   /* 0x40BE3B9CE6EC01B3: (Entity ped, int flagId, BOOL p2) -> void */
#define NATIVE_PLAYER_PED_ID (UINT64_C(0x707c1d0) + GTA_DELTA)         /* 0x6471F11FF69D8A77: () -> Entity */
#define NATIVE_0xDA47D31E9BE29968 (UINT64_C(0x707c390) + GTA_DELTA)    /* 0xDA47D31E9BE29968: () -> Any */
#define NATIVE_CHANGE_PLAYER_PED                                                                                       \
	(UINT64_C(0x707c7a0) + GTA_DELTA) /* 0x0AB768C90340657C: (Any player, Entity ped, BOOL p2, BOOL p3, BOOL p4) -> BOOL */
#define NATIVE_0xAEF704E212175383 (UINT64_C(0x70cf0a0) + GTA_DELTA) /* 0xAEF704E212175383: () -> Any */
#define NATIVE_0x5CE1AA79C886F927 (UINT64_C(0x70d06f0) + GTA_DELTA) /* 0x5CE1AA79C886F927: () -> Any */
#define NATIVE_0x1B6C104179335083 (UINT64_C(0x70d0b30) + GTA_DELTA) /* 0x1B6C104179335083: () -> Any */
#define NATIVE_0x622A2E49ED7C4747 (UINT64_C(0x70d0cd0) + GTA_DELTA) /* 0x622A2E49ED7C4747: () -> Any */
#define NATIVE_0xAF2E76B07C5728E9 (UINT64_C(0x70d1280) + GTA_DELTA) /* 0xAF2E76B07C5728E9: () -> Any */
#define NATIVE_0x99BABF1DDA091077 (UINT64_C(0x70d1af0) + GTA_DELTA) /* 0x99BABF1DDA091077: () -> Any */
#define NATIVE_0xF848F103C6D37271 (UINT64_C(0x70d1c90) + GTA_DELTA) /* 0xF848F103C6D37271: (Hash model) -> Any */
#define NATIVE_REQUEST_MODEL (UINT64_C(0x70d1e10) + GTA_DELTA)      /* 0x9DB903CF05D701C5: (Hash model) -> void */
#define NATIVE_IS_MODEL_A_PED (UINT64_C(0x70d2250) + GTA_DELTA)     /* 0x292E82253C0F6216: (Hash model) -> Any */
#define NATIVE_0xD742B065B5269106 (UINT64_C(0x70d6590) + GTA_DELTA) /* 0xD742B065B5269106: () -> Any */
#define NATIVE_0x34DBCCABDC3002B3 (UINT64_C(0x70dc760) + GTA_DELTA) /* 0x34DBCCABDC3002B3: () -> Any */
#define NATIVE_0x0AEFBBF666EBA88C (UINT64_C(0x71104a0) + GTA_DELTA) /* 0x0AEFBBF666EBA88C: () -> Any */
#define NATIVE_0xDBAB40D05DCF1C47 (UINT64_C(0x7110690) + GTA_DELTA) /* 0xDBAB40D05DCF1C47: () -> Any */
#define NATIVE_0x4B9BA7B224E42F80 (UINT64_C(0x71193b0) + GTA_DELTA) /* 0x4B9BA7B224E42F80: () -> Any */
#define NATIVE_0xD462AAF772414BFB (UINT64_C(0x7152620) + GTA_DELTA) /* 0xD462AAF772414BFB: () -> Any */
#define NATIVE_0xD884BE07200F2BE8 (UINT64_C(0x7162180) + GTA_DELTA) /* 0xD884BE07200F2BE8: () -> Any */
#define NATIVE_0x2138E9FF1666FAAD (UINT64_C(0x7162260) + GTA_DELTA) /* 0x2138E9FF1666FAAD: () -> Any */
#define NATIVE_0xE1CEBD1DD4CBAE05 (UINT64_C(0x71739e0) + GTA_DELTA) /* 0xE1CEBD1DD4CBAE05: () -> Any */
#define NATIVE_0x64F3F1110638A77E (UINT64_C(0x7191510) + GTA_DELTA) /* 0x64F3F1110638A77E: () -> Any */
#define NATIVE_0xF8D9720AB9633C40 (UINT64_C(0x7193a60) + GTA_DELTA) /* 0xF8D9720AB9633C40: (Entity veh, int token) -> void */
#define NATIVE_0x116EA2F58A73CB9F (UINT64_C(0x719e2b0) + GTA_DELTA) /* 0x116EA2F58A73CB9F: () -> Any */
#define NATIVE_0x4696A1E656B0C1F5 (UINT64_C(0x719f040) + GTA_DELTA) /* 0x4696A1E656B0C1F5: () -> Any */
#define NATIVE_0xBAF45734DD937C4E (UINT64_C(0x71a0790) + GTA_DELTA) /* 0xBAF45734DD937C4E: (Entity veh, int token) -> void */
#define NATIVE_0xCAEF901A142F5B16 (UINT64_C(0x71aa5b0) + GTA_DELTA) /* 0xCAEF901A142F5B16: () -> Any */
#define NATIVE_0xFE1F80AD8D9CCCDA (UINT64_C(0x71b2690) + GTA_DELTA) /* 0xFE1F80AD8D9CCCDA: () -> Any */
#define NATIVE_0x6641A3E95C5A9BCF (UINT64_C(0x71b2df0) + GTA_DELTA) /* 0x6641A3E95C5A9BCF: (Entity veh, int preset) -> void */

/* Combat & Character Stat natives (PPSA38500 01.002.001, eboot RVA + 0x400000,
 * all verified via live disassembly on running PPSA38500 eboot.bin) */
#define NATIVE_ADD_OWNED_EXPLOSION         (UINT64_C(0x6f54b00) + GTA_DELTA) /* 0x9B2B2FE927B56E85: (Entity, Vec3, int, float, BOOL, BOOL, float) */
#define NATIVE_SET_ENTITY_VELOCITY         (UINT64_C(0x6f61490) + GTA_DELTA) /* 0x91692E90E3664484: (Entity, Vec3) -> void */
#define NATIVE_GET_ENTITY_SPEED_VECTOR     (UINT64_C(0x6f64340) + GTA_DELTA) /* 0x95BE623A0D24F67E: (Entity, BOOL) -> Vec3 */
#define NATIVE_SET_ENTITY_CAN_BE_DAMAGED   (UINT64_C(0x6f65820) + GTA_DELTA) /* 0x46F179E0F2F92ADD: (Entity, BOOL) -> void */
#define NATIVE_GET_ENTITY_FORWARD_VECTOR   (UINT64_C(0x6f67370) + GTA_DELTA) /* 0xA44F6468DBED263F: (Entity) -> Vec3 */
#define NATIVE_SET_ENTITY_VISIBLE          (UINT64_C(0x6f70e60) + GTA_DELTA) /* 0x7CD027BC15860A21: (Entity, BOOL, BOOL) -> void */
#define NATIVE_FREEZE_ENTITY_POSITION      (UINT64_C(0x6f721a0) + GTA_DELTA) /* 0x2142081B5B71B7FE: (Entity, BOOL) -> void */
#define NATIVE_SET_PLAYER_WANTED_LEVEL     (UINT64_C(0x6fb9f60) + GTA_DELTA) /* 0x88C97E5E37D82C5F: (Entity ped, int level) -> void */
#define NATIVE_SET_PLAYER_INVINCIBLE       (UINT64_C(0x6fba9d0) + GTA_DELTA) /* 0x3CDC5451252F7504: (Entity, BOOL) -> void */
#define NATIVE_CLEAR_PLAYER_WANTED_LEVEL   (UINT64_C(0x6fbad60) + GTA_DELTA) /* 0x6D738559B1B46693: (Entity ped) -> void */
#define NATIVE_SET_MAX_WANTED_LEVEL        (UINT64_C(0x6fbbea0) + GTA_DELTA) /* 0x11DC91E6D75B42D3: (int level) -> void */
#define NATIVE_SET_PED_STAMINA_FULL_FRACTION (UINT64_C(0x7041890) + GTA_DELTA) /* 0x76405DE098A97F2F: (Entity, float) -> void */
#define NATIVE_MAX_CRIMINAL_PROFILE        (UINT64_C(0x70add50) + GTA_DELTA) /* 0x4FA3A918D3A62600: (uint32 handle, float xp) -> void */
#define NATIVE_SET_RELATIONSHIP            (UINT64_C(0x70afbc0) + GTA_DELTA) /* 0xE511D254B392363D: (int value, uint32 reason) -> void */
#define NATIVE_VEHICLE_FORWARD_SPEED       (UINT64_C(0x71adf50) + GTA_DELTA) /* 0xD264EE6C33562751: (Entity veh, float speed) -> void */

/* Expanded Vehicle, Weapon & Character natives (PPSA38500 01.002.001, all slot layouts disassembled) */
#define NATIVE_SET_ENTITY_COLLISION        (UINT64_C(0x6f54310) + GTA_DELTA) /* 0x3BF3E1677C6F8AE2: (Entity, BOOL toggle, BOOL keepPhysics) */
#define NATIVE_GET_ENTITY_HEADING          (UINT64_C(0x6f5eaf0) + GTA_DELTA) /* 0x91D0AAF83DCF226A: (Entity) -> float */
#define NATIVE_SET_ENTITY_ROTATION         (UINT64_C(0x6f61090) + GTA_DELTA) /* 0x0121BBE16337CEB2: (Entity, Vec3 euler, int order, BOOL p3) */
#define NATIVE_SET_ENTITY_ANGULAR_VELOCITY (UINT64_C(0x6f64820) + GTA_DELTA) /* 0x6C024422F1CAC1EA: (Entity, Vec3 angVel) -> void */
#define NATIVE_CLEAR_PED_WETNESS           (UINT64_C(0x70380a0) + GTA_DELTA) /* 0xB8CCDA65DF27B438: (Entity ped) -> void */
#define NATIVE_CLEAR_PED_BLOOD_DAMAGE      (UINT64_C(0x703c290) + GTA_DELTA) /* 0x05A500B2E294D50D: (Entity ped) -> void */
#define NATIVE_SET_PED_MAX_TIME_UNDERWATER (UINT64_C(0x704c920) + GTA_DELTA) /* 0x76D8DF1CA5F2D215: (Entity ped, float sec) -> void */
#define NATIVE_RESET_PLAYER_UNDERWATER     (UINT64_C(0x7084600) + GTA_DELTA) /* 0x8362737567DEB4D1: (Player 0) -> void */
#define NATIVE_SET_PED_AMMO_BY_TYPE        (UINT64_C(0x717a720) + GTA_DELTA) /* 0xEE189281A02E1E0F: (Entity ped, Hash ammo, int amt, BOOL p3) */
#define NATIVE_SET_PED_INFINITE_AMMO       (UINT64_C(0x717cbc0) + GTA_DELTA) /* 0xB97496400434A90C: (Entity ped, BOOL on) -> void */
#define NATIVE_REFILL_AMMO_INSTANTLY       (UINT64_C(0x717eb00) + GTA_DELTA) /* 0x543FAA0BF5D54848: (Entity ped) -> BOOL */
#define NATIVE_REMOVE_WEAPONS_BY_FIRE_TYPE (UINT64_C(0x7182f00) + GTA_DELTA) /* 0xEA2BB98924C11E6C: (Entity ped, int fireType) -> BOOL */
#define NATIVE_SET_PED_INFINITE_AMMO_CLIP  (UINT64_C(0x7183800) + GTA_DELTA) /* 0x494358BE0455E1F9: (Entity ped, BOOL on) -> void */
#define NATIVE_REMOVE_ITEM_BY_GUID         (UINT64_C(0x7188ca0) + GTA_DELTA) /* 0x6E7EEB7AAE3C48EA: (Entity ped, void* guid16, Hash p2) */
#define NATIVE_GET_PED_WEAPON_GUID_ATTACH  (UINT64_C(0x718ca90) + GTA_DELTA) /* 0xA71ADD9A96D61DDE: (Entity ped, void* outGuid16, int attach, BOOL p3) */
#define NATIVE_SET_VEHICLE_FIXED           (UINT64_C(0x7195430) + GTA_DELTA) /* 0x9F16E45485116220: (Entity veh) -> void */
#define NATIVE_SET_VEHICLE_SIREN           (UINT64_C(0x71954e0) + GTA_DELTA) /* 0xF53B75E6E7FC98E2: (Entity veh, BOOL on) -> void */
#define NATIVE_SET_VEHICLE_FUEL_FRACTION   (UINT64_C(0x719a840) + GTA_DELTA) /* 0xE67E662E83823978: (Entity veh, float frac) -> void */
#define NATIVE_SET_VEHICLE_DOOR_OPEN       (UINT64_C(0x719aa50) + GTA_DELTA) /* 0x5B98DBEDAAF31C6D: (Entity veh, int door, BOOL loose, BOOL inst) */
#define NATIVE_SET_VEHICLE_ENGINE_ON       (UINT64_C(0x719abf0) + GTA_DELTA) /* 0xC6B7EEB2BD07FB10: (Entity veh, BOOL on, BOOL inst, BOOL noAuto) */
#define NATIVE_IS_VEHICLE_DOOR_VALID       (UINT64_C(0x719b810) + GTA_DELTA) /* 0x4E89B4D540C6B28D: (Entity veh, int door) -> BOOL */
#define NATIVE_SET_VEHICLE_FUEL_MIN_FRAC   (UINT64_C(0x719e080) + GTA_DELTA) /* 0x9E95CA21C78C4A90: (Entity veh, float minFrac) -> void */
#define NATIVE_SET_VEHICLE_DOORS_SHUT      (UINT64_C(0x719e3b0) + GTA_DELTA) /* 0x3D1EE0A83CEB934A: (Entity veh, BOOL inst) -> void */
#define NATIVE_SET_VEHICLE_REDUCE_SUSP     (UINT64_C(0x71a0b80) + GTA_DELTA) /* 0x7A47DF50F0B896F0: (Entity veh, BOOL lower) -> void */
#define NATIVE_SET_VEHICLE_DOORS_LOCKED    (UINT64_C(0x71a3c20) + GTA_DELTA) /* 0xA4B9F63E022F4289: (Entity veh, int lockStatus) -> void */
#define NATIVE_SET_VEHICLE_UNDRIVEABLE     (UINT64_C(0x71a3fa0) + GTA_DELTA) /* 0x8F8C0B2C7F273C6A: (Entity veh, BOOL toggle) -> void */
#define NATIVE_SET_VEHICLE_FORWARD_SPEED_XY (UINT64_C(0x71a6830) + GTA_DELTA) /* 0xE882275A6319DE82: (Entity veh, float speed, BOOL p2) */
#define NATIVE_SET_VEHICLE_FUEL_CONS_EN    (UINT64_C(0x71b0330) + GTA_DELTA) /* 0xB029A479F4D6068E: (Entity veh, BOOL enabled) -> void */
#define NATIVE_SET_VEHICLE_MAX_SPEED       (UINT64_C(0x71b25c0) + GTA_DELTA) /* 0x5E62BE5DC58E9E06: (Entity veh, float speed) -> void */
#define NATIVE_SET_VEHICLE_FULLBEAM        (UINT64_C(0x71c5be0) + GTA_DELTA) /* 0x7B50B435B407C389: (Entity veh, BOOL on) -> void */

/* Vehicle Tracker & Personal Vehicle ownership natives (PPSA38500 01.002.001, verified live) */
#define NATIVE_SET_VEHICLE_HAS_TRACKER     (UINT64_C(0x6edadd0) + GTA_DELTA) /* 0x04D0F85B323D4C0B: (Entity veh, BOOL hasTracker) -> void */
#define NATIVE_REGISTER_PLAYER_VEHICLE     (UINT64_C(0x7084be0) + GTA_DELTA) /* 0xB75562FC1AFDD722: (Player 0, Entity veh, BOOL add) -> void */
#define NATIVE_SET_VEHICLE_ALARM           (UINT64_C(0x7195290) + GTA_DELTA) /* 0xAF1B44ADE11A2AB3: (Entity veh, BOOL state) -> void */
#define NATIVE_SET_VEHICLE_OWNER_PED       (UINT64_C(0x71ad800) + GTA_DELTA) /* 0x5FC35E2C773B430B: (Entity veh, Entity ped) -> void */

/* Protagonist Special Ability / Focus natives (PPSA38500 01.002.001, verified live via 0x009856f0 callers) */
#define NATIVE_SPECIAL_ABILITY_UNLOCK      (UINT64_C(0x7083470) + GTA_DELTA) /* 0x4FA3C27CD75EC409: (Entity ped, int slot, BOOL unlock) -> void */
#define NATIVE_SET_SPECIAL_ABILITY_FRAC    (UINT64_C(0x7087cb0) + GTA_DELTA) /* 0x74C5D2DAF356C98E: (Entity ped, int slot, float frac) -> void */
#define NATIVE_SPECIAL_ABILITY_FILL_METER  (UINT64_C(0x7089010) + GTA_DELTA) /* 0x5C6F8422C801AE63: (Entity ped, int slot) -> void */

#endif
