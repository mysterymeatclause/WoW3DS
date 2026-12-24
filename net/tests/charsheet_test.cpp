// The character window's numbers (UI stage 14): stats from the player's update fields, the average item level of the
// worn gear (two-hander in both hands, shirt / tabard / empty ranged slot not counted), durability.
#include <cstdio>
#include <cstring>

#define private public   // the 3.3.5a part sets the session's version flag

#include "charsheet.hpp"
#include "game.hpp"

using namespace w3n;
static int g_fail = 0, g_ok = 0;
#define CHECK(c, ...) do { if (c) ++g_ok; else { ++g_fail; std::printf("FAIL line %d: ", __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static void setF(WorldObject* o, uint16_t f, uint32_t v) { if (o->fields.size() <= f) o->fields.resize(f + 1u, 0); o->fields[f] = v; }
static uint32_t asBits(float x) { uint32_t u; memcpy(&u, &x, 4); return u; }

int main() {
    GameSession s;
    const uint64_t me = 0x77;
    auto create = [&](uint64_t guid, uint8_t type, bool self, uint32_t entry) {
        Writer w;
        w.u32(1); w.u8(0); w.u8(2); w.packedGuid(guid); w.u8(type);
        if (type == 4) {
            w.u8(self ? 0x71 : 0x70); w.u32(0); w.u32(0); w.f32(0); w.f32(0); w.f32(0); w.f32(0); w.f32(0);
            for (int k = 0; k < 6; ++k) w.f32(7);
            w.u32(1);
        } else {
            w.u8(0x10); w.u32(1);
        }
        w.u8(1);
        w.u32(0xF);
        w.u32((uint32_t)guid); w.u32((uint32_t)(guid >> 32)); w.u32(type == 4 ? 0x19u : 0x3u); w.u32(entry);
        s.handle(0x0A9, w.b, 1);
    };
    create(me, 4, true, 0);
    s.objects.setSelf(me);
    WorldObject* p = s.objects.find(me);
    setF(p, UF::UNIT_LEVEL, 30);
    const SheetFields& C = sheetFields(false);
    setF(p, C.stat0 + 0, 120); setF(p, C.stat0 + 2, 150);
    setF(p, C.posStat0 + 0, 20); setF(p, C.negStat0 + 2, (uint32_t)-5);
    setF(p, C.resistance0, 1850); setF(p, C.resistance0 + 2, 15);
    setF(p, C.minDamage, asBits(34.4f)); setF(p, C.maxDamage, asBits(61.6f));
    setF(p, C.attackPower, 300); setF(p, C.attackPowerMods, 40u | (10u << 16));   // +40 -10
    setF(p, C.crit, asBits(5.25f)); setF(p, C.dodge, asBits(4.5f)); setF(p, C.block, asBits(12.0f));
    setF(p, C.modDamageDonePos + 3, 45);
    // gear: entry, slot, item level
    struct G { uint32_t entry; int slot; uint32_t ilvl, invType; };
    const G gear[] = {{1001, 0, 30, 1}, {1002, 4, 32, 5}, {1003, 3, 99, 4},   // head, chest, shirt (not counted)
                      {1004, 15, 40, 17}};                                     // a two-hander
    uint64_t g = 0x4000000000000100ull;
    for (const G& it : gear) {
        create(g, 1, false, it.entry);
        WorldObject* o = s.objects.find(g);
        setF(o, UF::ITEM_FIELD_DURABILITY, 50); setF(o, UF::ITEM_FIELD_MAXDURABILITY, 100);
        setF(p, UF::PLAYER_FIELD_INV_SLOT_HEAD + 2u * it.slot, (uint32_t)g);
        setF(p, UF::PLAYER_FIELD_INV_SLOT_HEAD + 2u * it.slot + 1, (uint32_t)(g >> 32));
        ItemInfo i;
        i.entry = it.entry; i.name = "x"; i.itemLevel = it.ilvl; i.inventoryType = it.invType;
        s.testSetItemInfo(i);
        ++g;
    }
    CharSheet c = buildCharSheet(s);
    CHECK(c.valid && c.level == 30, "level");
    CHECK(c.stat[0] == 120 && c.stat[2] == 150 && c.statBonus[0] == 20 && c.statBonus[2] == -5, "stats and their bonuses");
    CHECK(c.armor == 1850 && c.resist[1] == 15, "armor and resistances (fire is index 1 after holy) armor %d fire %d", c.armor, c.resist[1]);
    CHECK(c.dmgMin == 34 && c.dmgMax == 62, "damage %d-%d", c.dmgMin, c.dmgMax);
    CHECK(c.attackPower == 330, "attack power with its two-short mods (%d)", c.attackPower);
    CHECK(c.crit > 5.2f && c.crit < 5.3f && c.dodge > 4.4f && c.parry == 0 && c.block > 11.9f, "percentages");
    CHECK(c.spellPower == 45, "spell power (%d)", c.spellPower);
    // slots counted: head, neck, shoulder, back, chest, wrist, hands, waist, legs, feet, 2 rings, 2 trinkets, main hand, off hand = 16
    // (no ranged); the two-hander fills the off hand: (30 + 32 + 40 + 40) / 16 = 8.875 -> 9
    CHECK(c.itemsWorn == 4 && c.itemsKnown == 4, "items worn %d known %d", c.itemsWorn, c.itemsKnown);
    CHECK(c.itemLevel == 9, "average item level (%d)", c.itemLevel);
    CHECK(c.durabilityPct == 50, "durability %u", c.durabilityPct);
    // 3.3.5a: the same window reads other fields. A level 1 hunter as AzerothCore sends him, with the appearance bytes at
    // 153 / 154 - which the 1.12 numbers showed as intellect and spirit.
    UF::select(true);
    s.wotlk_ = true;
    p->fields.assign(UF::PLAYER_END, 0);
    setF(p, UF::UNIT_LEVEL, 1);
    setF(p, UF::PLAYER_BYTES, 0x01060102u); setF(p, UF::PLAYER_BYTES_2, 0x02000005u);
    const uint32_t stats[5] = {21, 23, 22, 20, 21};
    for (int i = 0; i < 5; ++i) setF(p, (uint16_t)(84 + i), stats[i]);      // UNIT_FIELD_STAT0
    setF(p, 89 + 1, 3); setF(p, 94 + 2, (uint32_t)-4);                      // POSSTAT / NEGSTAT
    setF(p, 99, 42); setF(p, 99 + 2, 10);                                   // armor, fire
    setF(p, 70, asBits(4.4f)); setF(p, 71, asBits(6.6f));                   // main hand damage
    setF(p, 123, 25); setF(p, 124, 40u | (0xFFF6u << 16)); setF(p, 125, asBits(0.1f));   // +40 -10, +10%
    setF(p, 126, 30); setF(p, 129, asBits(7.0f)); setF(p, 130, asBits(9.0f));
    setF(p, 1025, asBits(3.5f)); setF(p, 1029, asBits(5.0f)); setF(p, 1030, asBits(6.0f));
    setF(p, 1171 + 4, 12);
    const CharSheet w = buildCharSheet(s);
    CHECK(w.stat[0] == 21 && w.stat[1] == 23 && w.stat[2] == 22 && w.stat[3] == 20 && w.stat[4] == 21, "3.3.5a stats %d %d %d %d %d",
          w.stat[0], w.stat[1], w.stat[2], w.stat[3], w.stat[4]);
    CHECK(w.statBonus[1] == 3 && w.statBonus[2] == -4, "3.3.5a bonuses");
    CHECK(w.armor == 42 && w.resist[1] == 10, "3.3.5a armor %d fire %d", w.armor, w.resist[1]);
    CHECK(w.dmgMin == 4 && w.dmgMax == 7 && w.rangedMin == 7 && w.rangedMax == 9, "3.3.5a damage");
    CHECK(w.attackPower == 61 && w.rangedAttackPower == 30, "3.3.5a attack power %d / %d", w.attackPower, w.rangedAttackPower);
    CHECK(w.dodge > 3.4f && w.crit == 5.0f && w.rangedCrit == 6.0f && w.spellPower == 12, "3.3.5a percentages and spell power");
    UF::select(false);
    std::printf("CHARSHEET: %d checks, %d failed -> %s\n", g_ok + g_fail, g_fail, g_fail ? "FAIL" : "PASS");
    return g_fail ? 1 : 0;
}
