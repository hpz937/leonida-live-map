/* Simplified Chinese menu tables for OpenLeonidaLoader (All-in-One RAGE 9 Edition). */
#include "tables.h"
#include "globals.h"

const char *const kQuality[4] __attribute__((section(".table.kQuality"), used)) = {
    "Low",
    "Medium",
    "High",
    "Very high",
};

const char *const kSeats[2] __attribute__((section(".table.kSeats"), used)) = {
    "Driver",
    "Passenger",
};

const char *const kEspCol[9] __attribute__((section(".table.kEspCol"), used)) = {
    "White",
    "Red",
    "Green",
    "Blue",
    "Yellow",
    "Pink",
    "Cyan",
    "Orange",
    "Black",
};

const char *const kWxWind[7] __attribute__((section(".table.kWxWind"), used)) = {
    "Default",
    "No wind",
    "Breeze",
    "Medium wind",
    "Strong wind",
    "Storm",
    "Hurricane",
};

const char *const kWxClouds[10] __attribute__((section(".table.kWxClouds"), used)) = {
    "Default",
    "No clouds",
    "Clear",
    "Scattered clouds",
    "Thin clouds",
    "Thick clouds",
    "Hurricane clouds",
    "Mixed clouds",
    "Thick mixed",
    "Tropical storm",
};

const char *const kWxSeason[5] __attribute__((section(".table.kWxSeason"), used)) = {
    "Automatic",
    "Winter",
    "Spring",
    "Summer",
    "Autumn",
};

const char *const kWaterLook[11] __attribute__((section(".table.kWaterLook"), used)) = {
    "Default",
    "Crystal clear",
    "Murky",
    "Blood red",
    "Tropical green",
    "Deep blue",
    "Dark",
    "Swamp",
    "Toxic green",
    "Oil",
    "Milky",
};

const char *const kRgbZone[6] __attribute__((section(".table.kRgbZone"), used)) = {
    "Whole body",
    "Zone 1 (main)",
    "Zone 2",
    "Zone 3",
    "Zone 4 (stripes)",
    "Zone 5",
};

const char *const kWdSex[3] __attribute__((section(".table.kWdSex"), used)) = {
    "Male",
    "Female",
    "Other",
};

const char *const kPaintFam[16] __attribute__((section(".table.kPaintFam"), used)) = {
    "Black",
    "Grey",
    "Silver",
    "White",
    "Red",
    "Orange",
    "Brown",
    "Beige",
    "Yellow",
    "Gold",
    "Green",
    "Blue",
    "Purple",
    "Pink",
    "Other",
    "Other",
};

const char *const kCrimTier[5] __attribute__((section(".table.kCrimTier"), used)) = {
    "Professional",
    "Cold",
    "Violent",
    "Crazy",
    "Unrecoverable",
};

const char *const kCashTarget[6] __attribute__((section(".table.kCashTarget"), used)) = {
    "Character cash",
    "Bank - checking",
    "Bank - savings",
    "Stash",
    "Jason's cash",
    "Lucia's cash",
};

const char *const kVehClassCn[24] __attribute__((section(".table.kVehClassCn"), used)) = {
    "Supercars",
    "Sports",
    "Sports classics",
    "Muscle cars",
    "Coupes",
    "Sedans",
    "Compacts",
    "SUVs",
    "Pickups",
    "Off-road",
    "Vans",
    "Motorcycles",
    "Bicycles",
    "Boats",
    "Helicopters",
    "Planes",
    "Emergency",
    "Military",
    "Trucks",
    "Buses",
    "Construction",
    "Utility",
    "Trailers",
    "Trains",
};

const char *const kVehGravity[4] __attribute__((section(".table.kVehGravity"), used)) = {
    "Default",
    "Zero gravity",
    "Moon",
    "Super grip",
};

const char *const kVehDoorLock[2] __attribute__((section(".table.kVehDoorLock"), used)) = {
    "Unlocked",
    "Locked",
};

const char *const kBookmarkSlots[5] __attribute__((section(".table.kBookmarkSlots"), used)) = {
    "Waypoint 1",
    "Waypoint 2",
    "Waypoint 3",
    "Waypoint 4",
    "Waypoint 5",
};

const char *const kQgpsMode[2] __attribute__((section(".table.kQgpsMode"), used)) = {
    "Set route",
    "Teleport",
};

const MenuItem kMain[12] __attribute__((section(".table.kMain"), used)) = {
    {1, 45, 0, 0, 0, "Combat", 0, 0, 0, 0, 0, 0, 0},
    {1, 50, 0, 0, 0, "Weapons and dismemberment", 0, 0, 0, 0, 0, 0, 0},
    {1, 46, 0, 0, 0, "Character and stats", 0, 0, 0, 0, 0, 0, 0},
    {1, 48, 0, 0, 0, "Money", 0, 0, 0, 0, 0, 0, 0},
    {1, 37, 0, 0, 0, "Vehicles", 0, 0, 0, 0, 0, 0, 0},
    {1, 11, 0, 0, 0, "Teleport and GPS", 0, 0, 0, 0, 0, 0, 0},
    {1, 51, 0, 0, 0, "Chaos", 0, 0, 0, 0, 0, 0, 0},
    {1, 19, 0, 0, 0, "Character and outfits", 0, 0, 0, 0, 0, 0, 0},
    {1, 29, 0, 0, 0, "World, weather, seasons", 0, 0, 0, 0, 0, 0, 0},
    {1, 33, 0, 0, 0, "Display and system", 0, 0, 0, 0, 0, 0, 0},
    {1, 1, 0, 0, 0, "Debug and ESP", 0, 0, 0, 0, 0, 0, 0},
    {5, 0, 0, 0, 0, "Author and version", 0, 0, 0, 0, 0, 0, "a0yark · v2.0"},
};

const MenuItem kCombat[24] __attribute__((section(".table.kCombat"), used)) = {
    {6, 0, 0, 0, 0, "Survival and weapons", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Invincible", &g_cbGod, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Infinite stamina", &g_cbStamina, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Infinite focus", &g_cbInfFocus, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Infinite ammo", &g_cbAmmo, 0, 0, 0, 0, 0, 0},
    {1, 50, 0, 0, 0, "Weapons and dismemberment", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 31, 0, 0, "Heal + armor + repair", 0, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Attacks", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 34, 0, 0, "Explosion ahead (15 m)", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 35, 0, 0, "Explode nearby NPCs", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 36, 0, 0, "Kill nearby NPCs", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 37, 0, 0, "Shockwave", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Super jump (Square)", &g_cbSuperJump, 0, 0, 0, 0, 0, 0},
    {1, 51, 0, 0, 0, "Chaos (meteors, black hole, clone)", 0, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Police and vehicle", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Never wanted", &g_cbNeverWanted, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Blind police", &g_cbPoliceIgnore, 0, 0, 0, 0, 0, 0},
    {3, 0, 0, 0, 0, "Stars", &g_cbWanted, 0, 6, 1, 0, 0, 0},
    {0, 0, 32, 0, 0, "+1 star", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 68, 0, 0, "-1 star", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 33, 0, 0, "Clear stars", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Invincible vehicle", &g_vGod, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Auto repair", &g_cbAutoRepair, 0, 0, 0, 0, 0, 0},
    {0, 0, 38, 0, 0, "Nitro", 0, 0, 0, 0, 0, 0, 0},
};

const MenuItem kCharStats[29] __attribute__((section(".table.kCharStats"), used)) = {
    {6, 0, 0, 0, 0, "Character and status", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 64, 0, 0, "Switch Jason / Lucia", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 69, 0, 0, "Max all stats", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Infinite stamina", &g_cbStamina, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Infinite focus", &g_cbInfFocus, 0, 0, 0, 0, 0, 0},
    {0, 0, 65, 0, 0, "Remove blood and dirt", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Always clean", &g_cbAutoClean, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Infinite oxygen", &g_cbInfBreath, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "No fall damage", &g_cbNoFall, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Flight and super moves", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Fly through anything (arrows + L2/R2)", &g_cbNoClip, 0, 0, 0, 0, 0, 0},
    {3, 0, 0, 0, 0, "Flight speed (R1 = x3)", &g_cbNoClipSpeed, 5, 60, 5, 0, 0, 0},
    {2, 0, 0, 0, 0, "Super sprint (X)", &g_cbSuperSprint, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Moon gravity", &g_cbMoonGrav, 0, 0, 0, 0, 0, 0},
    {3, 0, 0, 0, 0, "Run speed (%)", &g_cbRunSpeed, 100, 250, 10, 0, 0, 0},
    {2, 0, 0, 0, 0, "Invisible", &g_cbInvisible, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Freeze position", &g_cbFreezePos, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Health and police", 0, 0, 0, 0, 0, 0, 0},
    {3, 0, 0, 0, 0, "Max health", &g_cbMaxHealth, 150, 1000, 50, 0, 0, 0},
    {0, 0, 39, 0, 0, "Apply and heal", 0, 0, 0, 0, 0, 0, 0},
    {3, 0, 0, 0, 0, "Max stars", &g_cbMaxWanted, 0, 6, 1, 0, 0, 0},
    {6, 0, 0, 0, 0, "Progress", 0, 0, 0, 0, 0, 0, 0},
    {3, 0, 0, 0, 0, "Relationship", &g_cbRelLevel, 0, 100, 5, 0, 0, 0},
    {0, 0, 40, 0, 0, "Max relationship", 0, 0, 0, 0, 0, 0, 0},
    {1, 47, 0, 0, 0, "Criminal profile (details)", 0, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Appearance", 0, 0, 0, 0, 0, 0, 0},
    {1, 27, 0, 0, 0, "Body and muscles", 0, 0, 0, 0, 0, 0, 0},
    {1, 17, 0, 0, 0, "Switch character", 0, 0, 0, 0, 0, 0, 0},
    {1, 22, 0, 0, 0, "Change clothes", 0, 0, 0, 0, 0, 0, 0},
};

const MenuItem kWeapon[15] __attribute__((section(".table.kWeapon"), used)) = {
    {6, 0, 0, 0, 0, "Ammo", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "No reload", &g_wpnNoReload, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Infinite reserve", &g_cbAmmo, 0, 0, 0, 0, 0, 0},
    {0, 0, 59, 0, 0, "Fill magazine", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 60, 0, 0, "Fill all ammo", 0, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Dismemberment", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "100 % per bullet (NPCs)", &g_cbDismember100, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Stronger explosions", &g_cbExplDismember, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Dismemberable bodies", &g_cbGoreBodies, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Weapon control", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 61, 0, 0, "Disarm NPCs (45 m)", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 62, 0, 0, "Remove weapon in hand", 0, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Fire support", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 34, 0, 0, "Explosion ahead (15 m)", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 63, 0, 0, "Triple airstrike ahead", 0, 0, 0, 0, 0, 0, 0},
};

const MenuItem kCrimProfile[10] __attribute__((section(".table.kCrimProfile"), used)) = {
    {6, 0, 0, 0, 0, "Jason", 0, 0, 0, 0, 0, 0, 0},
    {4, 0, 0, 0, 0, "Jason - level", &g_cbCrimJasonTier, 0, 4, 0, 0, kCrimTier, 0},
    {3, 0, 0, 0, 0, "Jason - value", &g_cbCrimJasonVal, -100, 10, 5, 0, 0, 0},
    {6, 0, 0, 0, 0, "Lucia", 0, 0, 0, 0, 0, 0, 0},
    {4, 0, 0, 0, 0, "Lucia - level", &g_cbCrimLuciaTier, 0, 4, 0, 0, kCrimTier, 0},
    {3, 0, 0, 0, 0, "Lucia - value", &g_cbCrimLuciaVal, -100, 10, 5, 0, 0, 0},
    {6, 0, 0, 0, 0, "Lock", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Lock both profiles", &g_cbCrimLock, 0, 0, 0, 0, 0, 0},
    {0, 0, 41, 0, 0, "Both Professional", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 42, 0, 0, "Unlock Unrecoverable", 0, 0, 0, 0, 0, 0, 0},
};

const MenuItem kMoney[16] __attribute__((section(".table.kMoney"), used)) = {
    {6, 0, 0, 0, 0, "Balance and wallet", 0, 0, 0, 0, 0, 0, 0},
    {5, 0, 0, 0, 0, "Current balance", 0, 0, 0, 0, 0, 0, g_cbCashText},
    {4, 0, 0, 0, 0, "Target wallet", &g_cbCashTarget, 0, 5, 0, 0, kCashTarget, 0},
    {2, 0, 0, 0, 0, "Spend without losing", &g_cbNoMoneyDec, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Add", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 43, 0, 0, "+ $10,000", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 44, 0, 0, "+ $100,000", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 45, 0, 0, "+ $1,000,000", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 46, 0, 0, "+ $10,000,000", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 47, 0, 0, "+ $100,000,000", 0, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Manage", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 48, 0, 0, "Set 1 billion", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 49, 0, 0, "+ $1,000,000 everywhere", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 50, 0, 0, "- $10,000", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 51, 0, 0, "- $1,000,000", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 52, 0, 0, "Empty this wallet", 0, 0, 0, 0, 0, 0, 0},
};

const MenuItem kChaos[10] __attribute__((section(".table.kChaos"), used)) = {
    {6, 0, 0, 0, 0, "Continuous chaos", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Meteor shower", &g_cbMeteorShower, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Vehicle black hole", &g_cbBlackHole, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Instant chaos", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 71, 0, 0, "Create a clone of you", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 37, 0, 0, "Shockwave (35 m)", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 72, 0, 0, "Explode vehicles (45 m)", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 35, 0, 0, "Explode NPCs (45 m)", 0, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Emergency", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 73, 0, 0, "TURN EVERYTHING OFF", 0, 0, 0, 0, 0, 0, 0},
};

const MenuItem kQuickGps[13] __attribute__((section(".table.kQuickGps"), used)) = {
    {6, 0, 0, 0, 0, "Mode", 0, 0, 0, 0, 0, 0, 0},
    {4, 0, 0, 0, 0, "When I pick a place", &g_qgpsMode, 0, 1, 0, 0, kQgpsMode, 0},
    {0, 0, 77, 0, 0, "Clear route", 0, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Nearest places", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 78, 0, 0, "Garage / paint", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 79, 0, 0, "Stash / motel", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 80, 0, 0, "Gun shop / range", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 81, 0, 0, "Gas station", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 82, 0, 0, "Mission", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 83, 0, 0, "Loans / store / ATM", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 84, 0, 0, "Clothes", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 85, 0, 0, "Barber / tattoo", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 86, 0, 0, "Race / bar / club", 0, 0, 0, 0, 0, 0, 0},
};

const MenuItem kDebug[10] __attribute__((section(".table.kDebug"), used)) = {
    {1, 4, 0, 0, 0, "Controls preview", 0, 0, 0, 0, 0, 0, 0},
    {1, 21, 0, 0, 0, "Notification test", 0, 0, 0, 0, 0, 0, 0},
    {1, 28, 0, 0, 0, "NPC ESP", 0, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Fonts", 0, 0, 0, 0, 0, 0, 0},
    {1, 2, 0, 0, 0, "Title font", (int32_t *)((char *)&g_font + 0), 0, 0, 0, 0, 0, 0},
    {1, 2, 0, 0, 1, "Footer font", (int32_t *)((char *)&g_font + 4), 0, 0, 0, 0, 0, 0},
    {1, 2, 0, 0, 2, "Options font", (int32_t *)((char *)&g_font + 8), 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Media", 0, 0, 0, 0, 0, 0, 0},
    {1, 3, 0, 0, 0, "Game sounds", (int32_t *)((char *)&g_soundCount + 0), 0, 0, 0, 0, 0, 0},
    {1, 6, 0, 0, 0, "Textures and icons", 0, 0, 0, 0, 0, 0, 0},
};

const MenuItem kPreview[14] __attribute__((section(".table.kPreview"), used)) = {
    {6, 0, 0, 0, 0, "Examples", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Toggle", (int32_t *)((char *)&g_pv + 0), 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Toggle (on)", (int32_t *)((char *)&g_pv + 4), 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Slider examples", 0, 0, 0, 0, 0, 0, 0},
    {3, 0, 0, 0, 0, "Integer slider", (int32_t *)((char *)&g_pv + 8), 0, 100, 5, 0, 0, 0},
    {3, 0, 0, 2, 0, "Decimal slider", (int32_t *)((char *)&g_pv + 12), 0, 100, 5, 0, 0, 0},
    {3, 0, 0, 0, 0, "+/- slider", (int32_t *)((char *)&g_pv + 16), -10, 10, 1, 0, 0, 0},
    {6, 0, 0, 0, 0, "List examples", 0, 0, 0, 0, 0, 0, 0},
    {4, 0, 0, 0, 0, "List", (int32_t *)((char *)&g_pv + 20), 0, 3, 0, 0, kQuality, 0},
    {6, 0, 0, 0, 0, "Other", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 3, 0, 0, "Action (sound)", 0, 0, 0, 0, 0, 0, 0},
    {1, 5, 0, 0, 0, "Submenu", 0, 0, 0, 0, 0, 0, 0},
    {5, 0, 0, 0, 0, "Version", 0, 0, 0, 0, 0, 0, "BC Trainer 1.0 · LeonidaX 2.0"},
    {0, 0, 4, 0, 0, "Reset", 0, 0, 0, 0, 0, 0, 0},
};

const MenuItem kNested[2] __attribute__((section(".table.kNested"), used)) = {
    {2, 0, 0, 0, 0, "Nested toggle", (int32_t *)((char *)&g_pv + 24), 0, 0, 0, 0, 0, 0},
    {5, 0, 0, 0, 0, "Menu level", 0, 0, 0, 0, 0, 0, "2"},
};

const MenuItem kTextures[3] __attribute__((section(".table.kTextures"), used)) = {
    {1, 7, 0, 0, 0, "Map icons", (int32_t *)((char *)&g_blipCount + 0), 0, 0, 0, 0, 0, 0},
    {1, 8, 0, 0, 0, "Texture dictionaries", (int32_t *)((char *)&g_imgDictCount + 0), 0, 0, 0, 0, 0, 0},
    {1, 10, 0, 0, 0, "Animated icons", (int32_t *)((char *)&g_animCount + 0), 0, 0, 0, 0, 0, 0},
};

const MenuItem kTeleport[14] __attribute__((section(".table.kTeleport"), used)) = {
    {0, 0, 11, 0, 0, "Go to my waypoint", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 12, 0, 0, "Go to objective", 0, 0, 0, 0, 0, 0, 0},
    {1, 52, 0, 0, 0, "Quick GPS", 0, 0, 0, 0, 0, 0, 0},
    {4, 0, 9, 0, 0, "Go to nearby vehicle", (int32_t *)((char *)&g_tpSeat + 0), 0, 1, 0, 0, kSeats, 0},
    {4, 0, 10, 0, 0, "Go to last vehicle", (int32_t *)((char *)&g_tpSeat + 0), 0, 1, 0, 0, kSeats, 0},
    {1, 16, 0, 0, 0, "Personal vehicle", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 8, 0, 0, "Move forward 25 m", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 74, 0, 0, "Go up 50 m", 0, 0, 0, 0, 0, 0, 0},
    {1, 12, 0, 0, 0, "Known places", 0, 0, 0, 0, 0, 0, 0},
    {1, 14, 0, 0, 0, "Secret places", 0, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "My waypoints", 0, 0, 0, 0, 0, 0, 0},
    {4, 0, 0, 0, 0, "Selected waypoint", &g_tpSlotIdx, 0, 4, 0, 0, kBookmarkSlots, 0},
    {0, 0, 6, 0, 0, "Save here", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 7, 0, 0, "Go to waypoint", 0, 0, 0, 0, 0, 0, 0},
};

const MenuItem kPlayer[3] __attribute__((section(".table.kPlayer"), used)) = {
    {1, 17, 0, 0, 0, "Switch character", 0, 0, 0, 0, 0, 0, 0},
    {1, 22, 0, 0, 0, "Clothes and body", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 30, 0, 0, "Undress / dress", 0, 0, 0, 0, 0, 0, 0},
};

const MenuItem kNotify[15] __attribute__((section(".table.kNotify"), used)) = {
    {6, 0, 0, 0, 0, "Top left", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 18, 0, 1, "Help text", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 18, 0, 2, "10-second help", 0, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Right feed", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 18, 0, 3, "Ticker", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 18, 0, 4, "Notification", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 18, 0, 5, "Narrow notification", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 18, 0, 6, "Special notification", 0, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Screen center", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 18, 0, 7, "Banner", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 18, 0, 8, "Big message", 0, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Bottom of screen", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 18, 0, 9, "Objective text", 0, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Cleanup", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 18, 0, 10, "Clear texts", 0, 0, 0, 0, 0, 0, 0},
};

const MenuItem kEsp[19] __attribute__((section(".table.kEsp"), used)) = {
    {2, 0, 0, 0, 0, "Turn on ESP", (int32_t *)((char *)&g_espOn + 0), 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Shown items", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Lines", (int32_t *)((char *)&g_espLines + 0), 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Boxes", (int32_t *)((char *)&g_espBox + 0), 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Skeletons", (int32_t *)((char *)&g_espBones + 0), 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Head circles", (int32_t *)((char *)&g_espHead + 0), 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Colors", 0, 0, 0, 0, 0, 0, 0},
    {4, 0, 0, 0, 0, "Line color", (int32_t *)((char *)&g_espColLine + 0), 0, 8, 0, 0, kEspCol, 0},
    {4, 0, 0, 0, 0, "Box color", (int32_t *)((char *)&g_espColBox + 0), 0, 8, 0, 0, kEspCol, 0},
    {4, 0, 0, 0, 0, "Skeleton color", (int32_t *)((char *)&g_espColBone + 0), 0, 8, 0, 0, kEspCol, 0},
    {3, 0, 0, 0, 0, "Thickness", (int32_t *)((char *)&g_espPx + 0), 1, 6, 1, 0, 0, 0},
    {6, 0, 0, 0, 0, "Filters", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Animals", (int32_t *)((char *)&g_espAnimals + 0), 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Dead NPCs", (int32_t *)((char *)&g_espDead + 0), 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "On screen only", (int32_t *)((char *)&g_espVisible + 0), 0, 0, 0, 0, 0, 0},
    {3, 0, 0, 0, 0, "Max distance (m)", (int32_t *)((char *)&g_espDist + 0), 10, 500, 10, 0, 0, 0},
    {6, 0, 0, 0, 0, "Sync", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Anchor to world", (int32_t *)((char *)&g_espAnchor + 0), 0, 0, 0, 0, 0, 0},
    {3, 0, 0, 1, 0, "Compensation (frames)", (int32_t *)((char *)&g_espLead + 0), 0, 30, 1, 0, 0, 0},
};

const MenuItem kWorld[3] __attribute__((section(".table.kWorld"), used)) = {
    {1, 30, 0, 0, 0, "Weather and seasons", 0, 0, 0, 0, 0, 0, 0},
    {1, 32, 0, 0, 0, "Time", 0, 0, 0, 0, 0, 0, 0},
    {1, 36, 0, 0, 0, "Water and waves", 0, 0, 0, 0, 0, 0, 0},
};

const MenuItem kWeatherPage[22] __attribute__((section(".table.kWeatherPage"), used)) = {
    {0, 0, 21, 0, 0, "Natural weather", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 21, 0, 2, "Unlock mission weather", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Fix stuck sun", &g_wxAutoFix, 0, 0, 0, 0, 0, 0},
    {4, 0, 0, 0, 0, "Season", &g_wxSeason, 0, 4, 0, 0, kWxSeason, 0},
    {2, 0, 0, 0, 0, "Lock this weather", (int32_t *)((char *)&g_wxHold + 0), 0, 0, 0, 0, 0, 0},
    {4, 0, 0, 0, 0, "Wind and waves", (int32_t *)((char *)&g_wxWind + 0), 0, 6, 0, 0, kWxWind, 0},
    {4, 0, 0, 0, 0, "Clouds", (int32_t *)((char *)&g_wxClouds + 0), 0, 9, 0, 0, kWxClouds, 0},
    {6, 0, 0, 0, 0, "Weather", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 20, 0, 0, "Sunny", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 20, 0, 1, "Clear", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 20, 0, 2, "Cloudy", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 20, 0, 3, "Overcast", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 20, 0, 4, "Dark clouds", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 20, 0, 5, "Haze", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 20, 0, 6, "Fog", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 20, 0, 7, "Drizzle", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 20, 0, 8, "Shower", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 20, 0, 9, "Heavy rain", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 20, 0, 10, "Thunderstorm", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 20, 0, 11, "Big thunderstorm", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 20, 0, 12, "Hurricane", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 20, 0, 13, "Sandstorm", 0, 0, 0, 0, 0, 0, 0},
};

const MenuItem kTime[16] __attribute__((section(".table.kTime"), used)) = {
    {2, 0, 0, 0, 0, "Real time", (int32_t *)((char *)&g_tmSync + 0), 0, 0, 0, 0, 0, 0},
    {5, 0, 0, 0, 0, "Machine time", 0, 0, 0, 0, 0, 0, (const char *)((char *)&g_tmConsole + 0)},
    {3, 0, 0, 0, 0, "Hour", (int32_t *)((char *)&g_tmH + 0), 0, 23, 1, 0, 0, 0},
    {3, 0, 0, 0, 0, "Minute", (int32_t *)((char *)&g_tmM + 0), 0, 59, 1, 0, 0, 0},
    {2, 0, 0, 0, 0, "Freeze time", (int32_t *)((char *)&g_tmFreeze + 0), 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Speed up time", &g_tmTimelapse, 0, 0, 0, 0, 0, 0},
    {0, 0, 22, 0, 100, "+1 hour", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 22, 0, 101, "-1 hour", 0, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Time presets", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 22, 0, 1, "Midnight 00:00", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 22, 0, 6, "Dawn 05:00", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 22, 0, 9, "Morning 08:00", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 22, 0, 13, "Noon 12:00", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 22, 0, 17, "Afternoon 16:00", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 22, 0, 20, "Sunset 19:00", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 22, 0, 23, "Night 22:00", 0, 0, 0, 0, 0, 0, 0},
};

const MenuItem kMisc[1] __attribute__((section(".table.kMisc"), used)) = {
    {1, 34, 0, 0, 0, "Effects, camera and system", 0, 0, 0, 0, 0, 0, 0},
};

const MenuItem kPostFx[14] __attribute__((section(".table.kPostFx"), used)) = {
    {0, 0, 24, 0, 0, "Remove effects", 0, 0, 0, 0, 0, 0, 0},
    {1, 35, 0, 0, 0, "Effect list", 0, 0, 0, 0, 0, 0, 0},
    {1, 35, 0, 0, 1, "Camera and colors", 0, 0, 0, 0, 0, 0, 0},
    {1, 35, 0, 0, 2, "Haze", 0, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Sharper image", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "No vignette", (int32_t *)&g_visVignette, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "No dark edges", (int32_t *)&g_visDarkEdges, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "No background blur", (int32_t *)&g_visDof, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "No lens flare", (int32_t *)&g_visLensFlare, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "No motion blur", &g_visMotionBlur, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "No camera shake", &g_visNoCamShake, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "System", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Uncensored version", &g_visUncensored, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Fix game closing", &g_visCloseFix, 0, 0, 0, 0, 0, 0},
};

const MenuItem kWater[3] __attribute__((section(".table.kWater"), used)) = {
    {3, 0, 0, 0, 0, "Sea level (m)", (int32_t *)((char *)&g_wFlood + 0), -50, 300, 1, 0, 0, 0},
    {4, 0, 0, 0, 0, "Water look", (int32_t *)((char *)&g_wLook + 0), 0, 10, 0, 0, kWaterLook, 0},
    {3, 0, 0, 1, 0, "Wave height", (int32_t *)((char *)&g_wWave + 0), 0, 120, 5, 0, 0, 0},
};

const MenuItem kVehicle[24] __attribute__((section(".table.kVehicle"), used)) = {
    {1, 38, 0, 0, 0, "Spawn", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Get in", (int32_t *)((char *)&g_vsInside + 0), 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Delete previous", (int32_t *)((char *)&g_vsReplace + 0), 0, 0, 0, 0, 0, 0},
    {0, 0, 26, 0, 0, "Delete last", 0, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Trackers and upkeep", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 66, 0, 0, "Remove all trackers", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Remove on entry", &g_vAutoClearTracker, 0, 0, 0, 0, 0, 0},
    {0, 0, 67, 0, 0, "Become owner", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 78, 0, 0, "Nearest garage", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 53, 0, 0, "Repair, refuel and wash", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 54, 0, 0, "Flip upright", 0, 0, 0, 0, 0, 0, 0},
    {1, 49, 0, 0, 0, "Engine, stunts and doors", 0, 0, 0, 0, 0, 0, 0},
    {5, 0, 0, 0, 0, "Current speed", 0, 0, 0, 0, 0, 0, g_vSpeedoText},
    {2, 0, 0, 0, 0, "On-screen speedometer", &g_vSpeedoHud, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Invincible vehicle", (int32_t *)((char *)&g_vGod + 0), 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Auto repair", &g_cbAutoRepair, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Infinite fuel", &g_vInfFuel, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Bulletproof tires", (int32_t *)((char *)&g_vTyres + 0), 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Appearance", 0, 0, 0, 0, 0, 0, 0},
    {1, 40, 0, 0, 0, "Modify vehicle", 0, 0, 0, 0, 0, 0, 0},
    {1, 42, 0, 0, 0, "Paint", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Rainbow paint", &g_vRainbow, 0, 0, 0, 0, 0, 0},
    {3, 0, 0, 0, 0, "Dirt (%)", (int32_t *)((char *)&g_vDirt + 0), 0, 100, 10, 0, 0, 0},
    {0, 0, 27, 0, 0, "Wash", 0, 0, 0, 0, 0, 0, 0},
};

const MenuItem kVehExtra[15] __attribute__((section(".table.kVehExtra"), used)) = {
    {6, 0, 0, 0, 0, "Power and gravity", 0, 0, 0, 0, 0, 0, 0},
    {3, 0, 0, 0, 0, "Extra power (%)", &g_vPowerMult, 0, 300, 25, 0, 0, 0},
    {4, 0, 0, 0, 0, "Gravity", &g_vGravityMode, 0, 3, 0, 0, kVehGravity, 0},
    {2, 0, 0, 0, 0, "Nitro with L3", &g_vHornBoost, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Jump with R3", &g_vJumpKey, 0, 0, 0, 0, 0, 0},
    {0, 0, 56, 0, 0, "Jump now", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 55, 0, 0, "Instant stop", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 70, 0, 0, "Engine on / off", 0, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Doors and lights", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Lowered suspension", &g_vLowStance, 0, 0, 0, 0, 0, 0},
    {4, 0, 0, 0, 0, "Lock", &g_vDoorLock, 0, 1, 0, 0, kVehDoorLock, 0},
    {0, 0, 57, 0, 0, "Open all", 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 58, 0, 0, "Close all", 0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "Siren lights", &g_vSiren, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 0, 0, "High beams", &g_vFullBeam, 0, 0, 0, 0, 0, 0},
};

const MenuItem kVehPaint[12] __attribute__((section(".table.kVehPaint"), used)) = {
    {1, 41, 0, 0, -2, "Whole body", 0, 0, 0, 0, 0, 0, 0},
    {1, 41, 0, 0, -3, "Zone 1 (main)", 0, 0, 0, 0, 0, 0, 0},
    {1, 41, 0, 0, -4, "Zone 2", 0, 0, 0, 0, 0, 0, 0},
    {1, 41, 0, 0, -5, "Zone 3", 0, 0, 0, 0, 0, 0, 0},
    {1, 41, 0, 0, -6, "Zone 4 (stripes)", 0, 0, 0, 0, 0, 0, 0},
    {1, 41, 0, 0, -7, "Zone 5", 0, 0, 0, 0, 0, 0, 0},
    {6, 0, 0, 0, 0, "Custom color (RGB)", 0, 0, 0, 0, 0, 0, 0},
    {3, 0, 0, 0, 0, "Red", (int32_t *)((char *)&g_rgbR + 0), 0, 255, 5, 0, 0, 0},
    {3, 0, 0, 0, 0, "Green", (int32_t *)((char *)&g_rgbG + 0), 0, 255, 5, 0, 0, 0},
    {3, 0, 0, 0, 0, "Blue", (int32_t *)((char *)&g_rgbB + 0), 0, 255, 5, 0, 0, 0},
    {4, 0, 0, 0, 0, "Area to paint", (int32_t *)((char *)&g_rgbZone + 0), 0, 5, 0, 0, kRgbZone, 0},
    {0, 0, 29, 0, 0, "Apply color", 0, 0, 0, 0, 0, 0, 0},
};

const MenuPage kPages[53] __attribute__((section(".table.kPages"), used)) = {
    { kMain, 12u },
    { kDebug, 10u },
    { 0, 31u },
    { 0, 68u },
    { kPreview, 14u },
    { kNested, 2u },
    { kTextures, 3u },
    { 0, 1609u },
    { 0, 54u },
    { 0, 0u },
    { 0, 36u },
    { kTeleport, 14u },
    { 0, 48u },
    { 0, 0u },
    { 0, 26u },
    { 0, 0u },
    { 0, 0u },
    { 0, 17u },
    { 0, 0u },
    { kPlayer, 3u },
    { 0, 0u },
    { kNotify, 15u },
    { 0, 13u },
    { 0, 0u },
    { 0, 3u },
    { 0, 0u },
    { 0, 0u },
    { 0, 39u },
    { kEsp, 19u },
    { kWorld, 3u },
    { kWeatherPage, 22u },
    { 0, 0u },
    { kTime, 16u },
    { kMisc, 1u },
    { kPostFx, 14u },
    { 0, 0u },
    { kWater, 3u },
    { kVehicle, 24u },
    { 0, 24u },
    { 0, 0u },
    { 0, 0u },
    { 0, 0u },
    { kVehPaint, 12u },
    { 0, 0u },
    { 0, 0u },
    { kCombat, 24u },
    { kCharStats, 29u },
    { kCrimProfile, 10u },
    { kMoney, 16u },
    { kVehExtra, 15u },
    { kWeapon, 15u },
    { kChaos, 10u },
    { kQuickGps, 13u },
};
