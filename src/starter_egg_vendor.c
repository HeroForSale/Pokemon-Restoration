// Pokémon Center service vendor, service 3: starter Eggs for shards.
// Green Shard = Grass, Red Shard = Fire, Blue Shard = Water. One shard buys one Egg, drawn at random
// from the starters of that type in one generation band (Gen 1-3, 4-6 or 7-9). Repeats are possible.
// The player's own starter is never drawn.
// Bands unlock in order starting from the band of the player's starter (VAR_STARTER_GEN, 0 = Gen 3),
// wrapping around: home band from the start, next band at STARTER_EGG_BADGES_BAND_2 badges, last at
// STARTER_EGG_BADGES_BAND_3. Example: a Gen 5 starter opens 4-6, then 7-9, then 1-3.
// Shards: the vendor hands out one Red/Green/Blue set to start and one more per badge (VAR_STARTER_EGG_SHARD_SETS
// counts sets already given), so it also works on saves that already have badges.
#include "global.h"
#include "daycare.h"
#include "event_data.h"
#include "item.h"
#include "list_menu.h"
#include "malloc.h"
#include "pokedex.h"
#include "pokemon.h"
#include "random.h"
#include "script_menu.h"
#include "starter_choose.h"
#include "string_util.h"
#include "constants/items.h"
#include "constants/pokedex.h"

#define STARTER_EGG_BAND_COUNT      3
#define STARTER_EGG_BADGES_BAND_2   2
#define STARTER_EGG_BADGES_BAND_3   5
#define STARTER_EGG_HATCH_CYCLES    5   // ~640 steps with Gen 8+ cycle length (vanilla starters: 20 cycles)
#define STARTER_EGG_LOCKED_ID       10  // band menu ids >= this are locked bands; id - this = badges needed
#define STARTER_EGG_CANCEL_ID       3

static const u8 sBandUnlockBadges[STARTER_EGG_BAND_COUNT] = {0, STARTER_EGG_BADGES_BAND_2, STARTER_EGG_BADGES_BAND_3};

static const u16 sShardForSlot[3] = {ITEM_GREEN_SHARD, ITEM_RED_SHARD, ITEM_BLUE_SHARD};

static const u8 *const sTypeNameForSlot[3] =
{
    COMPOUND_STRING("Grass"),
    COMPOUND_STRING("Fire"),
    COMPOUND_STRING("Water"),
};

static const u8 *const sBandNames[STARTER_EGG_BAND_COUNT] =
{
    COMPOUND_STRING("Gen 1-3"),
    COMPOUND_STRING("Gen 4-6"),
    COMPOUND_STRING("Gen 7-9"),
};

static u32 CountBadges(void)
{
    u32 i, count = 0;
    for (i = 0; i < 8; i++)
    {
        if (FlagGet(FLAG_BADGE01_GET + i))
            count++;
    }
    return count;
}

static u32 GetHomeGen(void)
{
    u32 gen = VarGet(VAR_STARTER_GEN);
    if (gen <= STARTER_GEN_DEFAULT || gen >= STARTER_GEN_COUNT)
        gen = STARTER_GEN_3;
    return gen;
}

static u32 GetHomeBand(void)
{
    return (GetHomeGen() - 1) / 3;
}

static u16 GetOwnStarter(void)
{
    return GetStarterMonByGen(GetHomeGen(), VarGet(VAR_STARTER_MON) % 3);
}

// Badges needed before band (0-2) opens.
static u32 GetBandUnlockBadges(u32 band)
{
    u32 step = (band + STARTER_EGG_BAND_COUNT - GetHomeBand()) % STARTER_EGG_BAND_COUNT;
    return sBandUnlockBadges[step];
}

// Fills out[] with the starters of slot (type) in band that can be drawn. Returns how many.
static u32 GetBandCandidates(u32 slot, u32 band, u16 *out)
{
    u32 i, count = 0;
    u16 own = GetOwnStarter();
    for (i = 0; i < 3; i++)
    {
        u16 species = GetStarterMonByGen(band * 3 + 1 + i, slot);
        if (species != SPECIES_NONE && species != own)
            out[count++] = species;
    }
    return count;
}

static void AppendOrdinal(u8 *dest, u32 n)
{
    u8 *end = ConvertIntToDecimalStringN(dest, n, STR_CONV_MODE_LEFT_ALIGN, 1);
    if (n == 1)
        StringCopy(end, COMPOUND_STRING("st"));
    else if (n == 2)
        StringCopy(end, COMPOUND_STRING("nd"));
    else if (n == 3)
        StringCopy(end, COMPOUND_STRING("rd"));
    else
        StringCopy(end, COMPOUND_STRING("th"));
}

// Hands out the shard sets the player is owed (one to start, one per badge).
// VAR_RESULT = sets given now, gStringVar1 = that number.
void StarterEggs_GiveOwedShards(void)
{
    u32 owed = CountBadges() + 1;
    u32 given = VarGet(VAR_STARTER_EGG_SHARD_SETS);
    u32 n = 0, i;

    if (owed > given)
    {
        n = owed - given;
        for (i = 0; i < 3; i++)
            AddBagItem(sShardForSlot[i], n);
        VarSet(VAR_STARTER_EGG_SHARD_SETS, owed);
    }
    gSpecialVar_Result = n;
    ConvertIntToDecimalStringN(gStringVar1, n, STR_CONV_MODE_LEFT_ALIGN, 2);
}

// Pushes "Green Shard x2 (Grass)" etc. (id = slot 0-2) and "Cancel" (STARTER_EGG_CANCEL_ID).
void StarterEggs_PushShardOptions(void)
{
    u32 i;
    for (i = 0; i < 3; i++)
    {
        struct ListMenuItem item;
        u8 *name = Alloc(32);
        u8 *end = CopyItemName(sShardForSlot[i], name);
        end = StringAppend(end, COMPOUND_STRING(" x"));
        end = ConvertIntToDecimalStringN(end, CountTotalItemQuantityInBag(sShardForSlot[i]), STR_CONV_MODE_LEFT_ALIGN, 3);
        end = StringAppend(end, COMPOUND_STRING(" ("));
        end = StringAppend(end, sTypeNameForSlot[i]);
        StringAppend(end, COMPOUND_STRING(")"));
        item.name = name;
        item.id = i;
        MultichoiceDynamic_PushElement(item);
    }
    {
        struct ListMenuItem item;
        u8 *name = Alloc(8);
        StringCopy(name, COMPOUND_STRING("Cancel"));
        item.name = name;
        item.id = STARTER_EGG_CANCEL_ID;
        MultichoiceDynamic_PushElement(item);
    }
}

// Pushes the bands in unlock order. Open band: "Gen 4-6", id = band.
// Locked band: "Gen 7-9 - 5th Badge", id = STARTER_EGG_LOCKED_ID + badges needed.
void StarterEggs_PushBandOptions(void)
{
    u32 step, badges = CountBadges();
    for (step = 0; step < STARTER_EGG_BAND_COUNT; step++)
    {
        struct ListMenuItem item;
        u32 band = (GetHomeBand() + step) % STARTER_EGG_BAND_COUNT;
        u32 need = sBandUnlockBadges[step];
        u8 *name = Alloc(32);
        u8 *end = StringCopy(name, sBandNames[band]);
        if (badges >= need)
        {
            item.id = band;
        }
        else
        {
            end = StringAppend(end, COMPOUND_STRING(" - "));
            AppendOrdinal(end, need);
            StringAppend(end, COMPOUND_STRING(" Badge"));
            item.id = STARTER_EGG_LOCKED_ID + need;
        }
        item.name = name;
        MultichoiceDynamic_PushElement(item);
    }
}

// VAR_0x8006 = locked band menu id. gStringVar1 = "5th".
void StarterEggs_BufferLockedBadge(void)
{
    AppendOrdinal(gStringVar1, gSpecialVar_0x8006 - STARTER_EGG_LOCKED_ID);
}

// VAR_0x8005 = slot (type), VAR_0x8006 = band.
// gStringVar1 = "Chimchar, Tepig or Fennekin", gStringVar2 = "Gen 4-6 Fire", gStringVar3 = "Red Shard".
// VAR_0x8007 = TRUE if any of them is already caught in the Pokédex, VAR_0x8008 = TRUE if the player has the shard.
void StarterEggs_BufferBandInfo(void)
{
    u16 candidates[3];
    u32 slot = gSpecialVar_0x8005 % 3;
    u32 band = gSpecialVar_0x8006 % STARTER_EGG_BAND_COUNT;
    u32 count = GetBandCandidates(slot, band, candidates);
    u32 i;
    u8 *end = gStringVar1;

    gSpecialVar_0x8007 = FALSE;
    *end = EOS;
    for (i = 0; i < count; i++)
    {
        if (i > 0)
            end = StringAppend(end, (i == count - 1) ? COMPOUND_STRING(" or ") : COMPOUND_STRING(", "));
        end = StringAppend(end, GetSpeciesName(candidates[i]));
        if (GetSetPokedexFlag(SpeciesToNationalPokedexNum(candidates[i]), FLAG_GET_CAUGHT))
            gSpecialVar_0x8007 = TRUE;
    }

    end = StringCopy(gStringVar2, sBandNames[band]);
    end = StringAppend(end, COMPOUND_STRING(" "));
    StringAppend(end, sTypeNameForSlot[slot]);

    CopyItemName(sShardForSlot[slot], gStringVar3);
    gSpecialVar_0x8008 = CheckBagHasItem(sShardForSlot[slot], 1);
}

// Same slot/band as above. gStringVar1 = the ones already caught, e.g. "Tepig" or "Turtwig and Chimchar".
void StarterEggs_BufferCaught(void)
{
    u16 candidates[3], caught[3];
    u32 count = GetBandCandidates(gSpecialVar_0x8005 % 3, gSpecialVar_0x8006 % STARTER_EGG_BAND_COUNT, candidates);
    u32 i, n = 0;
    u8 *end = gStringVar1;

    for (i = 0; i < count; i++)
    {
        if (GetSetPokedexFlag(SpeciesToNationalPokedexNum(candidates[i]), FLAG_GET_CAUGHT))
            caught[n++] = candidates[i];
    }
    *end = EOS;
    for (i = 0; i < n; i++)
    {
        if (i > 0)
            end = StringAppend(end, (i == n - 1) ? COMPOUND_STRING(" and ") : COMPOUND_STRING(", "));
        end = StringAppend(end, GetSpeciesName(caught[i]));
    }
}

// Same slot/band as above. Takes one shard and gives a random Egg from the band. VAR_RESULT = TRUE on success.
void StarterEggs_GiveEgg(void)
{
    u16 candidates[3];
    u32 slot = gSpecialVar_0x8005 % 3;
    u32 band = gSpecialVar_0x8006 % STARTER_EGG_BAND_COUNT;
    u32 count = GetBandCandidates(slot, band, candidates);
    u8 cycles = STARTER_EGG_HATCH_CYCLES;
    struct Pokemon mon;

    gSpecialVar_Result = FALSE;
    if (count == 0 || CountBadges() < GetBandUnlockBadges(band) || !RemoveBagItem(sShardForSlot[slot], 1))
        return;

    CreateEgg(&mon, candidates[Random() % count], TRUE);
    SetMonData(&mon, MON_DATA_FRIENDSHIP, &cycles);
    GiveCapturedMonToPlayer(&mon);
    gSpecialVar_Result = TRUE;
}
