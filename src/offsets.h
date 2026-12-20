#ifndef LEONIDA_OFFSETS_H
#define LEONIDA_OFFSETS_H

/*
 * Game addresses used by the menu, merged from the former per-module
 * src/offsets/<Module>.h headers.  Each game address appears exactly once,
 * under the most descriptive evidence-backed name.  Direct native handlers
 * keep their GTA VI native-database identity from natives.h and are aliased
 * here under the name the calling subsystem uses.
 *
 * Game addresses are GTA VI PPSA38500 01.002.001 runtime addresses (eboot
 * vaddr + 0x400000, no ASLR).  The UI_* values are this menu's own fixed
 * state page inside the game process.
 */

#include <stdint.h>

#include "natives.h"

/* ---- entity, ped and vehicle access ------------------------------- */

#define GAME_WARDROBE_ITEM_LOOKUP (UINT64_C(0x0082deb0) + GTA_DELTA) /* definition in GAME_WARDROBE_REGISTRY */
#define GAME_VEHICLE_DATA_LOOKUP (UINT64_C(0x00a9cb50) + GTA_DELTA)  /* vehicle handle -> data object */
#define GAME_ENTITY_FROM_HANDLE (UINT64_C(0x00accc70) + GTA_DELTA)   /* Entity handle -> entity object */
#define GAME_HANDLE_FROM_ENTITY (UINT64_C(0x00c962f0) + GTA_DELTA)   /* entity object -> Entity handle */
#define GAME_ENTITY_DELETE (UINT64_C(0x02cca6b0) + GTA_DELTA)
#define GAME_VEHICLE_SEATS (UINT64_C(0x04029d0) + GTA_DELTA)  /* seat occupancy array for a vehicle handle */
#define GAME_VEHICLE_LAYOUT (UINT64_C(0x0422430) + GTA_DELTA) /* vehicle info/layout for a vehicle handle */
#define GAME_PED_CREATE (UINT64_C(0x057a8970) + GTA_DELTA)    /* run the 0x400-byte ped creation block */
#define GAME_REQUEST_VALID (UINT64_C(0x060383b0) + GTA_DELTA) /* validate an appearance request slot */
#define GAME_VEHICLE_CREATE_REQUEST (UINT64_C(0x071dd370) + GTA_DELTA)

/* ---- vehicle item registries -------------------------------------- */

#define GAME_PAD_CALLBACK_SLOT UINT64_C(0x0a3ea780) /* game input callback slot */
#define GAME_VEHICLE_PAINT_REF_B (UINT64_C(0x0a5141b8) + GTA_DELTA)
#define GAME_VEHICLE_PAINT_REF_A (UINT64_C(0x0a514238) + GTA_DELTA)
#define GAME_VEHICLE_ITEM_VTABLE (UINT64_C(0x0a515b30) + GTA_DELTA)
#define GAME_VEHICLE_PAINT_VTABLE (UINT64_C(0x0a515be0) + GTA_DELTA)
#define GAME_VEHICLE_COMPONENT_VTABLE (UINT64_C(0x0a516330) + GTA_DELTA)
#define GAME_VEHICLE_PRESET_VTABLE (UINT64_C(0x0a5167a0) + GTA_DELTA)

/* ---- HUD, blips and notification objects -------------------------- */

#define GAME_HUD_READY (UINT64_C(0x0b3a9500) + GTA_DELTA)
#define GAME_WAYPOINT_BLIP (UINT64_C(0x0b392958) + GTA_DELTA) /* current waypoint blip entry */
#define GAME_OBJECTIVE_HANDLE (UINT64_C(0x0b393110) + GTA_DELTA)
#define GAME_HUD_OBJECT (UINT64_C(0x0b3b1b18) + GTA_DELTA)
#define GAME_ENTITY_STATES (UINT64_C(0x0b4f6398) + GTA_DELTA)    /* per-ped state bytes */
#define GAME_APPEARANCE_SLOTS (UINT64_C(0x0b506570) + GTA_DELTA) /* 0x80-byte appearance request slots */
#define GAME_APPEARANCE_COUNT (UINT64_C(0x0b5065bc) + GTA_DELTA)
#define GAME_APPEARANCE_ITEMS (UINT64_C(0x0b5065c0) + GTA_DELTA)
#define GAME_OUTFIT_TABLE (UINT64_C(0x0b50c730) + GTA_DELTA) /* hash table of ready outfits */

#define GAME_SOUND_BANK UINT64_C(0x0c39b8368)
#define GAME_WATER_GRID (UINT64_C(0x0c54ef98) + GTA_DELTA)
#define GAME_OBJECTIVE_MANAGER (UINT64_C(0x0c71fce0) + GTA_DELTA)
#define GAME_DRAW_BUFFER_0 (UINT64_C(0x0c742ee0) + GTA_DELTA)
#define GAME_DRAW_COUNT_0 (UINT64_C(0x0c74abe0) + GTA_DELTA)
#define GAME_DRAW_BUFFER_1 (UINT64_C(0x0c74abe8) + GTA_DELTA)
#define GAME_DRAW_COUNT_1 (UINT64_C(0x0c7528e8) + GTA_DELTA)
#define GAME_ESP_ANCHOR_BUFFER (UINT64_C(0x0c7528f0) + GTA_DELTA)
#define GAME_ESP_ANCHOR_COUNT (UINT64_C(0x0c752cf0) + GTA_DELTA)

/* ---- vehicle, paint and wardrobe registries ----------------------- */

#define GAME_VEHICLE_COMPONENT_REGISTRY (UINT64_C(0x0d065208) + GTA_DELTA)
#define GAME_VEHICLE_PAINT_REGISTRY (UINT64_C(0x0d065210) + GTA_DELTA)
#define GAME_VEHICLE_ITEM_REGISTRY (UINT64_C(0x0d065280) + GTA_DELTA)
#define GAME_SOUND_MANAGER (UINT64_C(0x0d12ad40) + GTA_DELTA)

/* ---- weather, water and clock ------------------------------------- */

#define GAME_WEATHER_COUNT (UINT64_C(0x0db96a00) + GTA_DELTA)
#define GAME_WEATHER_CLOUD_TABLE (UINT64_C(0x0db96a18) + GTA_DELTA)
#define GAME_WEATHER_ROWS (UINT64_C(0x0db96a38) + GTA_DELTA)
#define GAME_WEATHER_SLOT_CURRENT (UINT64_C(0x0db96d10) + GTA_DELTA)
#define GAME_WEATHER_SLOT_NEXT (UINT64_C(0x0db96d14) + GTA_DELTA)
#define GAME_WEATHER_SLOT_EXTRA (UINT64_C(0x0db96d4c) + GTA_DELTA)
#define GAME_WEATHER_PARAM_INDEX (UINT64_C(0x0db97188) + GTA_DELTA)
#define GAME_WEATHER_PARAM_COUNT (UINT64_C(0x0db97190) + GTA_DELTA)

#define GAME_VEHICLE_POOL (UINT64_C(0x0dc27180) + GTA_DELTA) /* shared vehicle entity pool */
#define GAME_FLOOD_HEIGHT (UINT64_C(0x0e08b864) + GTA_DELTA)
#define GAME_CAMERA_FRAME_BASE (UINT64_C(0x0e0c83d0) + GTA_DELTA) /* two 0x730-byte camera frames */
#define GAME_LOCAL_PED_POINTER (UINT64_C(0x0e0dbcb0) + GTA_DELTA)
#define GAME_CLOCK_HOUR (UINT64_C(0x0e0ec6e0) + GTA_DELTA)
#define GAME_CLOCK_MINUTE (UINT64_C(0x0e0ec6e4) + GTA_DELTA)
#define GAME_CLOCK_SECOND (UINT64_C(0x0e0ec6e8) + GTA_DELTA)
#define GAME_VEHICLE_PRESET_REGISTRY (UINT64_C(0x0e0ecdd8) + GTA_DELTA)
#define GAME_VEHICLE_LABEL_REGISTRY (UINT64_C(0x0e0edb10) + GTA_DELTA)
#define GAME_PED_POOL (UINT64_C(0x0e0ece80) + GTA_DELTA)
#define GAME_WARDROBE_REGISTRY (UINT64_C(0x0e95fb08) + GTA_DELTA)
#define GAME_WARDROBE_RECORDS (UINT64_C(0x0e95fb18) + GTA_DELTA)
#define GAME_WARDROBE_BUCKET_COUNT (UINT64_C(0x0e95fb20) + GTA_DELTA)
#define GAME_WARDROBE_BUCKETS (UINT64_C(0x0e95fb28) + GTA_DELTA)
#define GAME_WARDROBE_CATEGORY_RECORDS (UINT64_C(0x0e95fc38) + GTA_DELTA)
#define GAME_WARDROBE_CATEGORY_COUNT (UINT64_C(0x0e95fc40) + GTA_DELTA)
#define GAME_MODEL_REGISTRY_COUNT (UINT64_C(0x0e961804) + GTA_DELTA)
#define GAME_MODEL_REGISTRY_BUCKETS (UINT64_C(0x0e961808) + GTA_DELTA)
#define GAME_RESOURCE_BASE (UINT64_C(0x0ea7dac0) + GTA_DELTA)
#define GAME_FRAME_BUFFER_INDEX (UINT64_C(0x0eab6fe8) + GTA_DELTA) /* 0/1 double-buffer selector */
#define GAME_BLIP_POOL (UINT64_C(0x0eb69488) + GTA_DELTA)
#define GAME_TXD_POOL_DATA (UINT64_C(0x0eb923e8) + GTA_DELTA)
#define GAME_TXD_POOL_STRIDE (UINT64_C(0x0eb923f0) + GTA_DELTA)
#define GAME_TXD_POOL_COUNT (UINT64_C(0x0eb923f4) + GTA_DELTA)
#define GAME_TXD_POOL_OCCUPIED (UINT64_C(0x0eb92408) + GTA_DELTA)
#define GAME_TXD_POOL_ENTRIES (UINT64_C(0x0eb92428) + GTA_DELTA)
#define GAME_HUMAN_MODEL_TYPE UINT64_C(0xf6a70676)

/* ---- game functions (non-native) ---------------------------------- */

/* Scaleform movie interface: resolve-and-set member, resolve-and-get
 * member, create an ActionScript object, invoke a method, find a child. */
#define GAME_UI_GET_MEMBER (UINT64_C(0x2149810) + GTA_DELTA)
#define GAME_UI_SET_MEMBER (UINT64_C(0x214c170) + GTA_DELTA)
#define GAME_UI_CREATE_OBJECT (UINT64_C(0x214f9b0) + GTA_DELTA)
#define GAME_UI_INVOKE_METHOD (UINT64_C(0x21516d0) + GTA_DELTA)
#define GAME_UI_FIND_OBJECT (UINT64_C(0x91df110) + GTA_DELTA)

#define GAME_PED_REQUEST_RELEASE (UINT64_C(0x01c32910) + GTA_DELTA)
#define GAME_APPEARANCE_START (UINT64_C(0x01d07e80) + GTA_DELTA)
#define GAME_PLAY_SOUND (UINT64_C(0x02312970) + GTA_DELTA) /* (manager, hash, bank, 0, 0, volume) */
#define GAME_PED_INIT (UINT64_C(0x023cd9a0) + GTA_DELTA)
#define GAME_APPEARANCE_CREATE (UINT64_C(0x02ec0430) + GTA_DELTA)
#define GAME_APPEARANCE_RELEASE (UINT64_C(0x02eee7d0) + GTA_DELTA)
#define GAME_OBJECTIVE_TEXT (UINT64_C(0x0367a5c0) + GTA_DELTA)
#define GAME_LABEL_LOOKUP (UINT64_C(0x03d1dc90) + GTA_DELTA) /* (0xffffffff00000000, hash) -> UTF-8 */
#define GAME_CENTRAL_MESSAGE (UINT64_C(0x05711c60) + GTA_DELTA)
#define GAME_NOTIFICATION_BANNER (UINT64_C(0x05711eb0) + GTA_DELTA)
#define GAME_HELP_TEXT (UINT64_C(0x05712040) + GTA_DELTA)
#define GAME_TIMED_HELP (UINT64_C(0x05712480) + GTA_DELTA)
#define GAME_TICKER_TEXT (UINT64_C(0x05712b80) + GTA_DELTA)
#define GAME_TOAST (UINT64_C(0x05712bc0) + GTA_DELTA)
#define GAME_VEHICLE_NODE (UINT64_C(0x070dc760) + GTA_DELTA)
#define GAME_GROUND_PROBE (UINT64_C(0x071739e0) + GTA_DELTA)

/* Native handlers aliased to their use in the menu. */
#define GAME_SCENE_READY NATIVE_0x2BA240376BEA9F2D
#define GAME_SCENE_START NATIVE_0xA3B96F8F322C9361
#define GAME_SCENE_LOAD NATIVE_0x4097FE9742C2CC15
#define GAME_SCENE_STOP NATIVE_0x1B6C104179335083
#define GAME_ENTITY_SET_POSITION NATIVE_0xA3DF0FC3F6E71CA9
#define GAME_VEHICLE_RESET_MOTION NATIVE_0xFE1F80AD8D9CCCDA
#define GAME_COLLISION_READY NATIVE_0xEC63BA54940423B9
#define GAME_REQUEST_STREAMING NATIVE_0xAF2E76B07C5728E9
#define GAME_BLIP_SPRITE_DRAW NATIVE_0x9F47B86CD5A28148

/* ---- menu UI control page (this menu's own state) ----------------- */

#define UI_EXT_POINTER_ADDRESS UINT64_C(0x2A0000000800)     /* -> 64 KiB scratch allocation */
#define UI_EXTERNAL_STATUS_ADDRESS UINT64_C(0x2A0000000810) /* pad hook status words */
#define UI_CONTROL_BASE UINT64_C(0x2A0000001000)
#define UI_GENERATION_ADDRESS UINT64_C(0x2A0000001008)
#define UI_ROOT_ADDRESS UINT64_C(0x2A0000001038)
#define UI_SCRATCH_ADDRESS UINT64_C(0x2A00000010a8)
#define UI_ANIM_TEXT_ADDRESS UINT64_C(0x2A0000001128) /* footer text object */
#define UI_TEXT_FIELDS_ADDRESS UINT64_C(0x2A0000001168)
#define UI_SLIDER_HIGHLIGHT_ADDRESS UINT64_C(0x2A00000014c8)
#define UI_SELECTED_ADDRESS UINT64_C(0x2A00000014f8)
#define UI_POSITION_TEXT_ADDRESS UINT64_C(0x2A0000001590)
#define UI_VALUE_FIELDS_ADDRESS UINT64_C(0x2A0000001620)
#define UI_SLIDER_BACKGROUND_ADDRESS UINT64_C(0x2A0000001980)
#define UI_SLIDER_BAR_ADDRESS UINT64_C(0x2A0000001b60)
#define UI_WIDGET_SLOTS_ADDRESS UINT64_C(0x2A0000001d40)
#define UI_SEPARATOR_ADDRESS UINT64_C(0x2A0000001e78)
#define UI_PREVIEW_HEADER_ADDRESS UINT64_C(0x2A0000002180)
#define UI_PREVIEW_TITLE_ADDRESS UINT64_C(0x2A00000021b0)
#define UI_PREVIEW_BODY_ADDRESS UINT64_C(0x2A00000021e0)
#define UI_PREVIEW_FOOTER_ADDRESS UINT64_C(0x2A0000002210)
#define UI_PREVIEW_DETAIL_ADDRESS UINT64_C(0x2A0000002240)
#define UI_SLIDER_FILL_ADDRESS UINT64_C(0x2A00000022a0)
#define UI_SLIDER_KNOB_ADDRESS UINT64_C(0x2A0000002480)
#define UI_SLIDER_KNOB_INNER_ADDRESS UINT64_C(0x2A0000002660)
#define UI_SCROLL_BAR_ADDRESS UINT64_C(0x2A0000002870)

/* ---- No clothing (VI-Patch "No clothing" v1.1) --------------------- */

/* The lock object every PLAYER_PED_ID-style handler loads into rdi, and the
 * generic acquire/release pair that operates on it. */
#define GAME_SCRIPT_LOCK (UINT64_C(0x0eab6f10) + GTA_DELTA)
#define GAME_LOCK (UINT64_C(0x00401050) + GTA_DELTA)   /* (void *lock_object) acquire */
#define GAME_UNLOCK (UINT64_C(0x00401000) + GTA_DELTA) /* (void *lock_object) release */

/* Pad state array: four 0x5c0-byte pads, +0x30 held bits, +0x34 latched
 * (already consumed) bits.  D-pad Down = 0x4000, R3 = 0x0400. */
#define GAME_PAD_STATE (UINT64_C(0x0e463630) + GTA_DELTA)
#define GAME_PAD_STRIDE 0x5c0u

/* Streaming asset registry: 64-bit asset name -> 22-bit streaming slot, and
 * the request builder that appends a typed dependency to it. */
#define GAME_ASSET_LOOKUP (UINT64_C(0x031509d0) + GTA_DELTA)
#define GAME_ASSET_REQUEST (UINT64_C(0x01d08520) + GTA_DELTA)

/* Appearance requests: the 0x80-byte slot table (GAME_APPEARANCE_SLOTS) with
 * its entry count four bytes before the table, its lock, and the engine bodies
 * behind the appearance natives.  (GAME_APPEARANCE_COUNT/ITEMS are per-slot
 * fields at +0x4c/+0x50, not this count.) */
#define GAME_APPEARANCE_LOCK (UINT64_C(0x0b4f8b50) + GTA_DELTA)
#define GAME_APPEARANCE_SLOT_COUNT (UINT64_C(0x0b50656c) + GTA_DELTA)
#define GAME_APPEARANCE_ALLOC (UINT64_C(0x02da9870) + GTA_DELTA)    /* (&handle, &shared, kind) */
#define GAME_APPEARANCE_FILL (UINT64_C(0x02dac4b0) + GTA_DELTA)     /* (ped, handle, mode) 0 = body only, 2 = full outfit */
#define GAME_APPEARANCE_SET_ITEM (UINT64_C(0x060349e0) + GTA_DELTA) /* (&{item, variant}, handle, 0, 0) */
#define GAME_APPEARANCE_FREE (UINT64_C(0x02dabd90) + GTA_DELTA)
#define GAME_APPEARANCE_APPLY (UINT64_C(0x06048470) + GTA_DELTA) /* (handle, 1, two callback contexts, four callbacks, noops) */
#define GAME_REQUEST_BUSY (UINT64_C(0x03b764f0) + GTA_DELTA)     /* (token, type) -> resource still loading */
#define GAME_APPEARANCE_CB_PED (UINT64_C(0x080b09d0) + GTA_DELTA)    /* load callback reading the ped handle */
#define GAME_APPEARANCE_CB_COPY8 (UINT64_C(0x049ec6e0) + GTA_DELTA)  /* copy an eight-byte handle */
#define GAME_APPEARANCE_CB_NOOP (UINT64_C(0x004012d0) + GTA_DELTA)   /* empty callback */
#define GAME_APPEARANCE_CB_COMMIT (UINT64_C(0x080af3b0) + GTA_DELTA) /* submit the applied request */
#define GAME_APPEARANCE_CB_COPY4 (UINT64_C(0x00896e40) + GTA_DELTA)  /* copy a four-byte handle */
#define GAME_HASH_LOOKUP (UINT64_C(0x03c0a220) + GTA_DELTA)          /* (table, hash) -> entry */
#define GAME_MANDY_OUTFIT (UINT64_C(0x0e95fb70) + GTA_DELTA)         /* table pointer for outfit 0x8241e9c0 */

/* ---- data constants (hashes, not addresses) ----------------------- */

#define GAME_WARDROBE_BASE_VARIANT UINT64_C(0x44e21c90) /* "base" variant hash */
#define GAME_CPED_TYPE_HASH UINT64_C(0x94821659)        /* joaat("CPed") for the ped vtable test */
#define GAME_MANDY_MODEL_HASH UINT64_C(0xd7c0cdff)      /* cs_mandy model hash */
#define GAME_MANDY_CHARACTER_ID UINT64_C(0x95460bfdb3907738) /* cs_mandy 64-bit asset name */
#define GAME_MANDY_STREAM_HASH UINT64_C(0xefe7506b)     /* appearance entry added to the stream request */
#define GAME_MANDY_OUTFIT_HASH UINT64_C(0x8241e9c0)     /* Mandy's default outfit item */
#define GAME_NC_BODY_ITEM UINT64_C(0xde172cc1)          /* body drawable used by the strip path */

/* ---- Combat & Character Stats engine functions/globals (PPSA38500 01.002.001) ---- */
/* Runtime VAs = eboot RVA + 0x400000 (no ASLR), verified live on running PPSA38500. */
#define GAME_GET_HEALTH_HOLDER (UINT64_C(0x009f3320) + GTA_DELTA) /* (uint32_t pedHandle) -> holder; [[holder+0x20]+0x68] = CHealthComp* */
#define GAME_GET_PLAYER_COMP   (UINT64_C(0x01a37050) + GTA_DELTA) /* RVA 0x01637050: (uint32_t pedHandle) -> CPlayerInfo* */
#define GAME_GET_CRIM_PROFILE  (UINT64_C(0x01a42400) + GTA_DELTA) /* (uintptr_t ped) -> CriminalProfile*; -8 = charHash, +0x144 = val, +0x148 = crack */
#define GAME_GET_CRIM_STATE    (UINT64_C(0x01a42630) + GTA_DELTA) /* (float val) -> int tier (2=疯狂, 4=暴力, 5=冷酷, 7=专业) */
#define GAME_FIND_CRIM_PROFILE (UINT64_C(0x06235e30) + GTA_DELTA) /* (uint32_t charHash) -> CriminalProfile* in mgr+0x150 SwissTable */
#define GAME_CHAR_HASH_JASON   UINT32_C(0x257e5bac) /* joaat("jason"), verified live in mgr+0x150 */
#define GAME_CHAR_HASH_LUCIA   UINT32_C(0x2fe5af54) /* joaat("lucia"), verified live in mgr+0x150 */
#define GAME_MODIFY_HEALTH     (UINT64_C(0x023fb4c0) + GTA_DELTA) /* (CHealthComp*, float delta) -> void */
#define GAME_CLEAR_WANTED_COMP (UINT64_C(0x033549c0) + GTA_DELTA) /* (CPlayerInfo*, int reason, int skipImmediate) -> void */
#define GAME_CALC_CRIM_XP      (UINT64_C(0x03e66910) + GTA_DELTA) /* (uint32_t timeKey, float baseVal) -> float targetXp */
#define GAME_HEALTH_RESTORE    (UINT64_C(0x0530c3b0) + GTA_DELTA) /* RVA 0x04f0c3b0: (uint32_t pedHandle) -> void */
#define GAME_CHEAT_HEAL_REPAIR (UINT64_C(0x057775c0) + GTA_DELTA) /* RVA 0x053775c0: () -> void (heal + armor + repair) */
#define GAME_CHEAT_WANTED_UP   (UINT64_C(0x05777ac0) + GTA_DELTA) /* RVA 0x05377ac0: () -> void (+1 wanted star) */
#define GAME_CHEAT_WANTED_DOWN (UINT64_C(0x05777d50) + GTA_DELTA) /* RVA 0x05377d50: () -> void (-1 wanted star) */
#define GAME_SET_PLAYER_WANTED (UINT64_C(0x057acd60) + GTA_DELTA) /* RVA 0x053acd60: (pedPtr, level, 1, 1, 1) -> void */
#define GAME_CLEAR_WANTED_SUB  (UINT64_C(0x057adc80) + GTA_DELTA) /* (CPlayerInfo*, uint32_t softMode) -> void (0 = immediate full clear) */
#define GAME_CLEAR_WANTED_CHASE (UINT64_C(0x05952660) + GTA_DELTA) /* (pedPtr, pedPtr, 0, 0) -> void (clears police chase/bounty) */
#define GAME_CLEAR_WANTED_ALERT (UINT64_C(0x059529c0) + GTA_DELTA) /* (pedPtr, int flag) -> void (clears active police alert flags) */
#define GAME_VEHICLE_FIX       (UINT64_C(0x084fef80) + GTA_DELTA) /* RVA 0x080fef80: (vehPtr) -> void */
#define GAME_GET_VEH_COMP01    (UINT64_C(0x00574910) + GTA_DELTA) /* (uint32_t vehHandle) -> comp01 (+0x450 topSpeedMod%) */
#define GAME_GET_VEH_COMP09    (UINT64_C(0x0068bd60) + GTA_DELTA) /* (uint32_t vehHandle) -> comp09 (+0x18 tracker/PV flags, +0x9c..+0xa8) */
#define GAME_SET_VEH_GRAVITY   (UINT64_C(0x00a42160) + GTA_DELTA) /* (uintptr_t comp01, float gravity) -> void */
#define GAME_PSCRIPT_HEAP_BASE (UINT64_C(0x0ebc5210) + GTA_DELTA) /* uintptr_t* pscript managed heap base (e.g. 0xf000000000) */
#define GAME_PSCRIPT_HEAP_USED (UINT64_C(0x0ebc5220) + GTA_DELTA) /* uint64_t* pscript managed heap bytes used */
#define GAME_AMMO_INFO_TABLE   (UINT64_C(0x0dc27218) + GTA_DELTA) /* ResourceRegistry* of 33 CAmmoInfo entries (+0x1c hash) */
#define GAME_REL_MANAGER       (UINT64_C(0x0c71f340) + GTA_DELTA) /* ptr to relationship/progression mgr (+0x17c cur, +0x188 max) */
#define GAME_LOCAL_VEH_POINTER (UINT64_C(0x0e0ebce0) + GTA_DELTA) /* RVA 0x0dcebce0: current player vehicle ptr */
#define GAME_CRIM_TIME_MGR     (UINT64_C(0x0e0ecde8) + GTA_DELTA) /* ptr to time mgr (+0x40 u32 time field) */

/* ---- Inventory & Cash (PPSA38500 01.002.001, verified live on running PID) ---- */
#define GAME_INVENTORY_MANAGER    (UINT64_C(0x0e0dbca8) + GTA_DELTA) /* CInventoryManager* global */
#define GAME_INVENTORY_GET        (UINT64_C(0x020681d0) + GTA_DELTA) /* (CInventoryManager*, uint32_t invId) -> CInventory* */
#define GAME_GET_PED_INV_COMP     (UINT64_C(0x022dbbc0) + GTA_DELTA) /* (uint32_t pedHandle) -> invComp; *(CInventory**)(comp+0x10) */
#define GAME_INV_SUBMIT_TXN       (UINT64_C(0x022c3c60) + GTA_DELTA) /* (CInventory*, void *txn) -> bool */
#define GAME_INV_EXEC_ADD_TXN     (UINT64_C(0x024d7950) + GTA_DELTA) /* (int32_t *outTxnId, CInventory*, const void *desc) -> void */
#define GAME_INV_ADD_DESC_DTOR    (UINT64_C(0x024d4be0) + GTA_DELTA) /* (void *desc) -> void (destroys 0x1c0 InvAddItemFullDesc) */
#define GAME_INV_ADD_DESC_INIT    (UINT64_C(0x07003f60) + GTA_DELTA) /* (void *desc) -> void (inits 0x1c0 InvAddItemFullDesc) */
#define GAME_INV_ADD_DESC_SET_ITEM (UINT64_C(0x05abeb20) + GTA_DELTA) /* (void *desc, uint32_t itemDefHash, uint32_t flag) -> void */
#define GAME_INV_BUILD_REM_TXN    (UINT64_C(0x03cb3970) + GTA_DELTA) /* (CInventory*, uint32_t zero, const void *desc) -> void *txn */
#define GAME_INV_REM_DESC_VTABLE  (UINT64_C(0x0a65d680) + GTA_DELTA) /* InvRemoveItemDesc vtable (verified in 0x06fde900) */
#define GAME_INV_INVALID_TXN_ID   (UINT64_C(0x0db96260) + GTA_DELTA) /* sentinel int32_t returned by 0x024d7950 on failure */
#define GAME_INV_ITEM_DB          (UINT64_C(0x0e0edb10) + GTA_DELTA) /* item DB (+0x58 sorted 0x68-byte entries, +0x60 u16 count) */
#define GAME_INV_ID_LUCIA         UINT32_C(0xc0000002) /* Lucia CInventory id (+0x0c slot 0xdea71bfa) */
#define GAME_INV_ID_JASON         UINT32_C(0xc0000003) /* Jason CInventory id (+0x0c slot 0xd07c7f8d) */
#define GAME_INV_SLOT_LUCIA       UINT32_C(0xdea71bfa) /* root child slot for Lucia */
#define GAME_INV_SLOT_JASON       UINT32_C(0xd07c7f8d) /* root child slot for Jason */
#define GAME_INV_SLOT_BANK_GROUP   UINT32_C(0x7802a00f) /* root child slot for safehouse cash stash group */
#define GAME_INV_DEF_BANK_GROUP    UINT32_C(0xbad2e902) /* safehouse cash stash group def hash */
#define GAME_INV_SLOT_POCKETS      UINT32_C(0xc83ae766) /* character pockets / root bank account slot */
#define GAME_INV_DEF_POCKETS       UINT32_C(0x7b78a969) /* character pockets/bag def hash */
#define GAME_INV_DEF_BANK_CHECKING UINT32_C(0x33d93b8c) /* joaat("bank_checking"): 元交活期账户 container */
#define GAME_INV_DEF_BANK_SAVINGS  UINT32_C(0x3cc125de) /* joaat("bank_savings"): 元交家庭储蓄账户 container */
#define GAME_INV_SLOT_WALLET       UINT32_C(0x58dd14da) /* wallet container slot */
#define GAME_INV_DEF_WALLET_CASH   UINT32_C(0xed7f9a66) /* protagonist pocket wallet def hash */
#define GAME_INV_DEF_WALLET_BANK   UINT32_C(0xf03af3b9) /* safehouse stash primary wallet def hash */
#define GAME_INV_DEF_CURRENCY      UINT32_C(0x7c407083) /* joaat("currency_cash") */
#define GAME_INV_SLOT_CURRENCY     UINT32_C(0xf8248dc6) /* cash item slot inside pocket / safehouse wallet */
#define GAME_INV_SLOT_CURR_CHECKING UINT32_C(0x006854cf) /* currency_cash slot in tier-1 bank_checking wallet (0x26457c8e) */
#define GAME_INV_SLOT_CURR_SAVINGS UINT32_C(0x937a1270) /* currency_cash slot in tier-1 bank_savings wallet (0xcfefdcf1) */
#define GAME_MODEL_HASH_LUCIA     UINT32_C(0xe472b687) /* Lucia Caminos model+0x21c hash */
#define GAME_MODEL_HASH_JASON     UINT32_C(0xae2449ef) /* Jason Duval model+0x21c hash */
#define GAME_INV_TYPE_VEHICLE     UINT32_C(0xdd245b9c) /* GAME_INV_ITEM_DB entry+0x18 vehicle item type */
#define GAME_INV_DEF_VEH_ROOT     UINT32_C(0x87c367a9) /* protagonist CInventory vehicles root def */
#define GAME_INV_SLOT_VEH_ROOT    UINT32_C(0x54952067) /* protagonist CInventory vehicles root slot */
#define GAME_INV_DEF_PV_CONTAINER UINT32_C(0x9d966c16) /* personal vehicles container def */
#define GAME_INV_SLOT_PV_CONTAINER UINT32_C(0x55a21112) /* personal vehicles container slot */
#define GAME_INV_SLOT_PV_ITEM     UINT32_C(0x2255fa35) /* personal vehicle item slot inside 0x9d966c16 */

/* ---- Vehicle Parts, Physics, Stats, Weather, Chaos & Quick GPS (PPSA38500 01.002.001) ---- */
#define GAME_GET_PLAYER_STATE_COMP    (UINT64_C(0x004788d0) + GTA_DELTA) /* RVA 0x00788d0: (uint32_t pedHandle) -> CPedPlayerStateComp* (ECS 0x40) */
#define GAME_GET_VEH_PARTS_COMP       (UINT64_C(0x0068bdb0) + GTA_DELTA) /* RVA 0x028bdb0: (uint32_t vehHandle) -> partsComp* (+0xc4 cnt, +0xc8 parts) */
#define GAME_GET_PHYS_COLLIDER        (UINT64_C(0x00897140) + GTA_DELTA) /* RVA 0x0497140: (uint32_t entHandle) -> collider* */
#define GAME_GET_SPECIAL_ABILITY_COMP (UINT64_C(0x009856f0) + GTA_DELTA) /* RVA 0x05856f0: (uint32_t pedHandle) -> CPedSpecialAbilityComp* (ECS 0x41; +0x70/+0x78) */
#define GAME_GET_STAMINA_COMP         (UINT64_C(0x00cf7fa0) + GTA_DELTA) /* RVA 0x08f7fa0: (uint32_t pedHandle) -> CPedStaminaComp* (ECS 0x44; +0x60 max, +0x68 cur) */
#define GAME_GET_ABILITY_MAX_TIMER    (UINT64_C(0x00f88fd0) + GTA_DELTA) /* RVA 0x0b88fd0: (uintptr_t ability) -> float maxDuration (+0xd4 timer cap) */
#define GAME_SYNC_ENT_LOOKUP          (UINT64_C(0x011fb600) + GTA_DELTA) /* RVA 0x0dfb600: (uint32_t entHandle) -> syncObj* */
#define GAME_SET_STAT_VALUE           (UINT64_C(0x01e4aa80) + GTA_DELTA) /* RVA 0x1a4aa80: (void* statObj, int32_t value) -> void */
#define GAME_SET_COLLIDER_VEL         (UINT64_C(0x0227c8a0) + GTA_DELTA) /* RVA 0x1e7c8a0: (void* sub10, __m128 vel) -> void */
#define GAME_SET_ENTITY_FLAG          (UINT64_C(0x023d29e0) + GTA_DELTA) /* RVA 0x1fd29e0: (void* ent, uint32_t flagId, int32_t val) -> void */
#define GAME_SET_VEH_ENGINE_ON_DIRECT (UINT64_C(0x02bfb7c0) + GTA_DELTA) /* RVA 0x27fb7c0: (void* veh, bool on, bool inst, bool noAuto, float) */
#define GAME_REMOVE_VEH_CUSTOM_ITEM   (UINT64_C(0x03144e80) + GTA_DELTA) /* RVA 0x2d44e80: (void* customComp, uint32_t itemHash, int zero) */
#define GAME_MODIFY_STAMINA           (UINT64_C(0x0325d930) + GTA_DELTA) /* RVA 0x2e5d930: (uintptr_t staminaComp, int32_t mode, float val) -> void */
#define GAME_SYNC_ENT_APPLY           (UINT64_C(0x03b61070) + GTA_DELTA) /* RVA 0x3761070: (void* syncObj) -> void */
#define GAME_CLEAR_WAYPOINT_DIRECT    (UINT64_C(0x0564d6e0) + GTA_DELTA) /* RVA 0x524d6e0: (void* wpMgr, int slot0, int a2, int a3) */
#define GAME_SET_NEW_WAYPOINT_DIRECT  (UINT64_C(0x0568f9e0) + GTA_DELTA) /* RVA 0x528f9e0: (void* wpMgr, const void* opts, __m128 xy, float z) */
#define GAME_CHEAT_WEATHER            (UINT64_C(0x057780c0) + GTA_DELTA) /* RVA 0x53780c0: () -> void */
#define GAME_FILL_ABILITY_METER       (UINT64_C(0x057941a0) + GTA_DELTA) /* RVA 0x53941a0: (uintptr_t abilityMeter, float fraction) -> void */
#define GAME_SPAWN_PED_CLONE          (UINT64_C(0x057a8d20) + GTA_DELTA) /* RVA 0x53a8d20: (void* ped, int, int, int, int, int, void*, void*) */
#define GAME_SPAWN_EXPLOSION          (UINT64_C(0x086538d0) + GTA_DELTA) /* RVA 0x82538d0: (void* desc0x140, int one, int six) */
#define GAME_CLONE_VTBL_A             (UINT64_C(0x004012d0) + GTA_DELTA) /* RVA 0x00012d0 */
#define GAME_CLONE_VTBL_B             (UINT64_C(0x0087cb90) + GTA_DELTA) /* RVA 0x047cb90 */

#define GAME_MAP_SCRIPT_FLAG          (UINT64_C(0x0b308870) + GTA_DELTA) /* RVA 0xaf08870: u8 dirty flag set by waypoint ops */
#define GAME_WAYPOINT_MGR             (UINT64_C(0x0b3ab588) + GTA_DELTA) /* RVA 0xafab588: CWaypointMgr* */
#define GAME_STAT_MGR_GLOBAL          (UINT64_C(0x0b543d30) + GTA_DELTA) /* RVA 0xb143d30: StatMgr* (+0x78 array, stride 0x6b8) */
#define GAME_WEATHER_DAY_OFFSET       (UINT64_C(0x0db96cc0) + GTA_DELTA) /* RVA 0xd796cc0: u64 zeroed on season switch */
#define GAME_WEATHER_TARGET           (UINT64_C(0x0db96d30) + GTA_DELTA) /* RVA 0xd796d30: i32 scripted transition (-1 = none) */
#define GAME_WEATHER_FORCED           (UINT64_C(0x0db96d48) + GTA_DELTA) /* RVA 0xd796d48: i32 forced weather (0 = none) */
#define GAME_WEATHER_PAT_COUNT        (UINT64_C(0x0db970b0) + GTA_DELTA) /* RVA 0xd7970b0: u16 */
#define GAME_WEATHER_SETS             (UINT64_C(0x0db970b8) + GTA_DELTA) /* RVA 0xd7970b8: WeatherSetEntry* (4 entries) */
#define GAME_WEATHER_SET_COUNT        (UINT64_C(0x0db970c0) + GTA_DELTA) /* RVA 0xd7970c0: u16 (4) */
#define GAME_WEATHER_ACTIVE           (UINT64_C(0x0db970c8) + GTA_DELTA) /* RVA 0xd7970c8: u32[2] = { setIndex, cycleIndex } */
#define GAME_CLOCK_BASE               (UINT64_C(0x0e0ec6d0) + GTA_DELTA) /* RVA 0xdcec6d0: int32_t[8] wday,day,month,year,h,m,s,ms */
#define GAME_BLIP_MANAGER             (UINT64_C(0x0eb6f508) + GTA_DELTA) /* RVA 0xe76f508: CBlipManager* (+0xa98 vis bitset) */

#define GAME_ENT_FLAG_VEH_GOD         UINT32_C(0x01e2)
#define GAME_ENT_FLAG_PED_GOD         UINT32_C(0x021c)
#define GAME_ENT_FLAG_PED_NO_FALL     UINT32_C(0x0419)

#define GAME_VEH_CAT_TRACKER          UINT32_C(0x8c570222) /* joaat("tracker") */
#define GAME_TRACKER_BASIC            UINT32_C(0x8bc8be8d) /* joaat("basic_tracker") */
#define GAME_TRACKER_ADVANCED         UINT32_C(0xbcd8a25f) /* joaat("advanced_tracker") */
#define GAME_TRACKER_ALARM            UINT32_C(0x2147f71c) /* joaat("advanced_tracker_alarm") */
#define GAME_TRACKER_MILITARY         UINT32_C(0x6cfddd3e) /* joaat("military_tracker") */
#define GAME_TRACKER_AIRCRAFT         UINT32_C(0x499debec) /* joaat("aircraft_tracker") */
#define GAME_TRACKER_VARIANT6         UINT32_C(0x3a402c7e) /* 6th cat=0x8c570222 item @ VA 0x102436f080 */

#define GAME_SEASON_WINTER            UINT32_C(0x3eac282a)
#define GAME_SEASON_SPRING            UINT32_C(0x6a4fdbc9)
#define GAME_SEASON_SUMMER            UINT32_C(0x91f6d955)
#define GAME_SEASON_AUTUMN            UINT32_C(0x6c51f409)

#define GAME_PSCRIPT_THASH_VEH_RECORD UINT64_C(0x046656f7e9e93489)
#define GAME_PSCRIPT_THASH_PV_TABLE   UINT64_C(0x921d6899554e7c0d)
#define GAME_PSCRIPT_THASH_TRK_TASK   UINT64_C(0x6a87b3bc72cd1184)
#define GAME_PSCRIPT_THASH_TRK_CTRL   UINT64_C(0xa036e309abf547fc)

/* ---- preview sprite dictionary ------------------------------------ */

#define UI_PREVIEW_BLIP_DICTIONARY UINT64_C(0x6d1cc0f2d54799bb)

#endif
