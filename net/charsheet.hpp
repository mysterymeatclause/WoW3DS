// charsheet.hpp — what the character window (the top screen of the Equipment tab, UI stage 14) shows: the stats of the
// player object (1.12.1 or 3.3.5a update fields) and the average item level of what is worn.
// Header-only on purpose: the PC tests that link a fixed list of net sources keep building.
#pragma once
#include <math.h>
#include <stdint.h>

#include <algorithm>
#include <vector>

#include "game.hpp"
#include "objects.hpp"

namespace w3n {

// Where each number sits in the player's update fields: 1.12.1 (vMaNGOS) and 3.3.5a (12340, AzerothCore UpdateFields.h)
// differ completely. Read with the 1.12 numbers, a 3.3.5a character showed 0 strength and its hair colour as intellect.
struct SheetFields {
    uint16_t minDamage, maxDamage;
    uint16_t stat0;        // strength, agility, stamina, intellect, spirit: the total with auras and gear
    uint16_t resistance0;  // armor, then holy, fire, nature, frost, shadow, arcane
    uint16_t attackPower, attackPowerMods;                // TWO_SHORT: + / -
    uint16_t rangedAttackPower, rangedAttackPowerMods;
    uint16_t minRangedDamage, maxRangedDamage;
    uint16_t block, dodge, parry, crit, rangedCrit;       // floats (percent)
    uint16_t posStat0, negStat0;                          // what gear / auras added to / took from each stat
    uint16_t modDamageDonePos;                            // 7 schools: physical, holy, fire, nature, frost, shadow, arcane
};
inline const SheetFields& sheetFields(bool wotlk) {
    static const SheetFields classic = {134, 135, 150, 155, 165, 166, 168, 169, 171, 172, 1106, 1107, 1108, 1109, 1110, 1177, 1182, 1201};
    static const SheetFields lich = {70, 71, 84, 99, 123, 124, 126, 127, 129, 130, 1024, 1025, 1026, 1029, 1030, 89, 94, 1171};
    return wotlk ? lich : classic;
}

struct CharSheet {
    int level = 0;
    int stat[5] = {0, 0, 0, 0, 0};       // strength, agility, stamina, intellect, spirit (total)
    int statBonus[5] = {0, 0, 0, 0, 0};  // + gear / buffs, - debuffs (colours the number)
    int armor = 0;
    int resist[6] = {0, 0, 0, 0, 0, 0};  // holy, fire, nature, frost, shadow, arcane
    int dmgMin = 0, dmgMax = 0;          // main hand, per swing
    int attackPower = 0, rangedAttackPower = 0;
    int rangedMin = 0, rangedMax = 0;
    float crit = 0, rangedCrit = 0, dodge = 0, parry = 0, block = 0;   // percent
    int spellPower = 0;                  // the best of the magic schools' bonus damage
    // the average item level of the worn gear (Classic Era style: head, neck, shoulders, back, chest, wrists, hands,
    // waist, legs, feet, two rings, two trinkets, main hand, off hand, ranged; a two-hander counts for both hands;
    // shirt and tabard do not count; the ranged slot only when something is in it)
    int itemLevel = 0;                   // rounded, 0 = nothing known yet
    int itemsWorn = 0, itemsKnown = 0;   // worn items counted / of them with known data (the rest are still being asked for)
    uint32_t durabilityPct = 100;
    bool valid = false;
};

// 1.12 sends what is taken off as a positive high half, 3.3.5a as a negative one.
inline int charsheetTwoShortSum(uint32_t v, bool wotlk) {
    const int up = (int16_t)(v & 0xFFFF), down = (int16_t)(v >> 16);
    return wotlk ? up + down : up - down;
}

// The gameplay HUD's durability readout needs only this one number every frame; the rest of buildCharSheet (stats,
// resistances, the worn item levels) is for the character sheet only and costs more to build.
inline uint32_t computeDurabilityPct(const GameSession& g) {
    const WorldObject* me = g.selfObject();
    if (!me) return 100;
    uint32_t dur = 0, durMax = 0;
    for (const InvItem& it : g.inventory()) {
        if (it.bag != kBagSelf || it.slot >= 19) continue;
        dur += it.durability;
        durMax += it.maxDurability;
    }
    return durMax ? (uint32_t)(dur * 100ull / durMax) : 100;
}

// WoW's durability figure (DurabilityFrame): one percentage per part, 255 = nothing worn there / no durability.
// Order: head, shoulders, chest, wrists, hands, waist, legs, feet, main hand, off hand, ranged.
inline void computeDurabilityParts(const GameSession& g, uint8_t out[11], bool* offWeapon = nullptr) {
    static const uint8_t kSlots[11] = {0, 2, 4, 8, 9, 5, 6, 7, 15, 16, 17};
    for (int i = 0; i < 11; ++i) out[i] = 255;
    if (offWeapon) *offWeapon = false;
    if (!g.selfObject()) return;
    for (const InvItem& it : g.inventory()) {
        if (it.bag != kBagSelf || it.slot >= 19 || !it.maxDurability) continue;
        for (int i = 0; i < 11; ++i)
            if (kSlots[i] == it.slot) out[i] = (uint8_t)std::min<uint32_t>(100u, it.durability * 100u / it.maxDurability);
        if (offWeapon && it.slot == 16) if (const ItemInfo* ii = g.itemInfoIfKnown(it.entry)) *offWeapon = ii->cls == 2;   // OffhandHasWeapon
    }
}

inline CharSheet buildCharSheet(const GameSession& g) {
    CharSheet c;
    const WorldObject* me = g.selfObject();
    if (!me) return c;
    c.valid = true;
    c.level = (int)me->level();
    const bool wotlk = g.wotlk();
    const SheetFields& sf = sheetFields(wotlk);
    auto F = [&](int f) { return (int)me->field((uint16_t)f); };
    for (int i = 0; i < 5; ++i) {
        c.stat[i] = F(sf.stat0 + i);
        c.statBonus[i] = F(sf.posStat0 + i) + F(sf.negStat0 + i);   // (the negative part is already negative)
    }
    c.armor = F(sf.resistance0);
    for (int i = 0; i < 6; ++i) c.resist[i] = F(sf.resistance0 + 1 + i);
    c.dmgMin = (int)lroundf(me->fieldF(sf.minDamage));
    c.dmgMax = (int)lroundf(me->fieldF(sf.maxDamage));
    c.attackPower = F(sf.attackPower) + charsheetTwoShortSum(me->field(sf.attackPowerMods), wotlk);
    c.rangedAttackPower = F(sf.rangedAttackPower) + charsheetTwoShortSum(me->field(sf.rangedAttackPowerMods), wotlk);
    if (wotlk) {   // and a share on top (the field after the mods, 0.1 = +10%)
        c.attackPower = (int)lroundf(c.attackPower * (1.0f + me->fieldF((uint16_t)(sf.attackPowerMods + 1))));
        c.rangedAttackPower = (int)lroundf(c.rangedAttackPower * (1.0f + me->fieldF((uint16_t)(sf.rangedAttackPowerMods + 1))));
    }
    c.rangedMin = (int)lroundf(me->fieldF(sf.minRangedDamage));
    c.rangedMax = (int)lroundf(me->fieldF(sf.maxRangedDamage));
    c.crit = me->fieldF(sf.crit);
    c.rangedCrit = me->fieldF(sf.rangedCrit);
    c.dodge = me->fieldF(sf.dodge);
    c.parry = me->fieldF(sf.parry);
    c.block = me->fieldF(sf.block);
    for (int s = 1; s < 7; ++s) c.spellPower = std::max(c.spellPower, F(sf.modDamageDonePos + s));

    // item level
    uint32_t entryAt[19] = {0};
    uint32_t dur = 0, durMax = 0;
    for (const InvItem& it : g.inventory()) {
        if (it.bag != kBagSelf || it.slot >= 19) continue;
        entryAt[it.slot] = it.entry;
        dur += it.durability;
        durMax += it.maxDurability;
    }
    c.durabilityPct = durMax ? (uint32_t)(dur * 100ull / durMax) : 100;
    auto levelOf = [&](uint32_t entry, bool* known, uint32_t* invType) -> uint32_t {
        const ItemInfo* info = entry ? g.itemInfoIfKnown(entry) : nullptr;
        if (!info || info->missing) { *known = false; return 0u; }
        *known = true;
        if (invType) *invType = info->inventoryType;
        return info->itemLevel;
    };
    uint64_t sum = 0;
    int slots = 0;
    static const int kCounted[] = {0, 1, 2, 14, 4, 8, 9, 5, 6, 7, 10, 11, 12, 13, 15, 16, 17};
    for (int s : kCounted) {
        const uint32_t e = entryAt[s];
        if (s == 17 && !e) continue;                  // no ranged weapon: the slot is not counted
        uint32_t useEntry = e;
        if (s == 16 && !e && entryAt[15]) {           // a two-hander fills both hands
            bool known;
            uint32_t inv = 0;
            levelOf(entryAt[15], &known, &inv);
            if (known && inv == 17) useEntry = entryAt[15];
        }
        ++slots;
        if (!useEntry) continue;                      // an empty slot counts as 0
        ++c.itemsWorn;
        bool known;
        const uint32_t lv = levelOf(useEntry, &known, nullptr);
        if (known) { sum += lv; ++c.itemsKnown; }
        // (unknown ones are asked for by the Equipment tab of the touch screen, which draws every worn item)
    }
    if (slots && c.itemsKnown) c.itemLevel = (int)((sum + (uint64_t)slots / 2) / (uint64_t)slots);
    return c;
}

}  // namespace w3n
