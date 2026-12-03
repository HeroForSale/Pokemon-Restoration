// Pokémon Center service vendor (stands behind the counter, right of Nurse Joy, in every Hoenn Pokémon Center).
// Service 1: free nature change. Service 2 (bottom of file): free ability change. Writes the mon's hidden nature, which is the nature the game
// uses for stats, the summary screen, Synchronize, Everstone breeding and flavor likes, so the
// personality value (shininess, gender, Unown/Spinda/Wurmple forms) is never touched.
#include "global.h"
#include "event_data.h"
#include "list_menu.h"
#include "malloc.h"
#include "pokemon.h"
#include "script_menu.h"
#include "string_util.h"
#include "constants/pokemon.h"

static const u8 *const sStatAbbrevs[NUM_STATS] =
{
    [STAT_HP]    = COMPOUND_STRING("HP"),
    [STAT_ATK]   = COMPOUND_STRING("Atk"),
    [STAT_DEF]   = COMPOUND_STRING("Def"),
    [STAT_SPEED] = COMPOUND_STRING("Spe"),
    [STAT_SPATK] = COMPOUND_STRING("SpA"),
    [STAT_SPDEF] = COMPOUND_STRING("SpD"),
};

// Reads party slot VAR_0x8004. Puts its current nature in VAR_0x8005 and the name in gStringVar2.
void NatureVendor_BufferCurrentNature(void)
{
    u32 nature = GetMonData(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], MON_DATA_HIDDEN_NATURE);
    gSpecialVar_0x8005 = nature;
    StringCopy(gStringVar2, gNaturesInfo[nature].name);
}

// Pushes all 25 natures onto the dynmultichoice stack as "Rash (+SpA, -SpD)" or "Hardy (Neutral)", id = nature.
void NatureVendor_PushNatureOptions(void)
{
    u32 i;
    for (i = 0; i < NUM_NATURES; i++)
    {
        struct ListMenuItem item;
        u8 *name = Alloc(32);
        u8 *end = StringCopy(name, gNaturesInfo[i].name);
        if (gNaturesInfo[i].statUp != gNaturesInfo[i].statDown)
        {
            end = StringAppend(end, COMPOUND_STRING(" (+"));
            end = StringAppend(end, sStatAbbrevs[gNaturesInfo[i].statUp]);
            end = StringAppend(end, COMPOUND_STRING(", -"));
            end = StringAppend(end, sStatAbbrevs[gNaturesInfo[i].statDown]);
            StringAppend(end, COMPOUND_STRING(")"));
        }
        else
        {
            StringAppend(end, COMPOUND_STRING(" (Neutral)"));
        }
        item.name = name;
        item.id = i;
        MultichoiceDynamic_PushElement(item);
    }
}

// Puts the name of nature VAR_0x8006 in gStringVar2.
void NatureVendor_BufferNewNature(void)
{
    StringCopy(gStringVar2, gNaturesInfo[gSpecialVar_0x8006].name);
}

// Gives party slot VAR_0x8004 nature VAR_0x8006 and recalculates its stats right away.
void NatureVendor_SetNature(void)
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004];
    u32 nature = gSpecialVar_0x8006;
    if (nature >= NUM_NATURES)
        return;
    SetMonData(mon, MON_DATA_HIDDEN_NATURE, &nature);
    CalculateMonStats(mon);
}

// Service 2: free ability change between the mon's regular and hidden abilities.
// Each slot whose ability isn't empty or a repeat of an earlier slot becomes an option, id = slot.

static bool32 AbilityVendor_IsListedSlot(enum Species species, u32 slot)
{
    u32 i;
    enum Ability ability = GetSpeciesAbility(species, slot);
    if (ability == ABILITY_NONE)
        return FALSE;
    for (i = 0; i < slot; i++)
    {
        if (GetSpeciesAbility(species, i) == ability)
            return FALSE;
    }
    return TRUE;
}

// Reads party slot VAR_0x8004. VAR_0x8005 = slot of its current ability, VAR_0x8007 = number of
// abilities it can pick from, gStringVar2 = current ability name.
void AbilityVendor_BufferCurrentAbility(void)
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004];
    enum Species species = GetMonData(mon, MON_DATA_SPECIES);
    enum Ability current = GetMonAbility(mon);
    u32 slot, count = 0;

    gSpecialVar_0x8005 = 0;
    for (slot = 0; slot < NUM_ABILITY_SLOTS; slot++)
    {
        if (!AbilityVendor_IsListedSlot(species, slot))
            continue;
        count++;
        if (GetSpeciesAbility(species, slot) == current)
            gSpecialVar_0x8005 = slot;
    }
    gSpecialVar_0x8007 = count;
    StringCopy(gStringVar2, gAbilitiesInfo[current].name);
}

// Pushes the mon's abilities onto the dynmultichoice stack, e.g. "Chlorophyll (Hidden)".
void AbilityVendor_PushAbilityOptions(void)
{
    enum Species species = GetMonData(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], MON_DATA_SPECIES);
    u32 slot;

    for (slot = 0; slot < NUM_ABILITY_SLOTS; slot++)
    {
        struct ListMenuItem item;
        u8 *name;
        if (!AbilityVendor_IsListedSlot(species, slot))
            continue;
        name = Alloc(32);
        StringCopy(name, gAbilitiesInfo[GetSpeciesAbility(species, slot)].name);
        if (slot >= NUM_NORMAL_ABILITY_SLOTS)
            StringAppend(name, COMPOUND_STRING(" (Hidden)"));
        item.name = name;
        item.id = slot;
        MultichoiceDynamic_PushElement(item);
    }
}

// Puts the name of the ability in slot VAR_0x8006 in gStringVar2.
void AbilityVendor_BufferNewAbility(void)
{
    enum Species species = GetMonData(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], MON_DATA_SPECIES);
    StringCopy(gStringVar2, gAbilitiesInfo[GetSpeciesAbility(species, gSpecialVar_0x8006)].name);
}

// Gives party slot VAR_0x8004 the ability in slot VAR_0x8006.
void AbilityVendor_SetAbility(void)
{
    u32 slot = gSpecialVar_0x8006;
    if (slot >= NUM_ABILITY_SLOTS)
        return;
    SetMonData(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], MON_DATA_ABILITY_NUM, &slot);
}
