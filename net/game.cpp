#include "game.hpp"

#include <cmath>
#include <cstring>

namespace w3n {

namespace {
enum : uint16_t {
    SMSG_NEW_WORLD = 0x03E, SMSG_TRANSFER_PENDING = 0x03F,
    SMSG_LOGIN_SETTIMESPEED = 0x042, SMSG_GAMETIME_UPDATE = 0x043, SMSG_GAMETIME_SET = 0x045, SMSG_GAMESPEED_SET = 0x047,
    SMSG_FORCE_RUN_SPEED_CHANGE = 0x0E2, CMSG_FORCE_RUN_SPEED_CHANGE_ACK = 0x0E3,
    SMSG_FORCE_RUN_BACK_SPEED_CHANGE = 0x0E4, CMSG_FORCE_RUN_BACK_SPEED_CHANGE_ACK = 0x0E5,
    SMSG_FORCE_SWIM_SPEED_CHANGE = 0x0E6, CMSG_FORCE_SWIM_SPEED_CHANGE_ACK = 0x0E7,
    SMSG_FORCE_MOVE_ROOT = 0x0E8, CMSG_FORCE_MOVE_ROOT_ACK = 0x0E9,
    SMSG_FORCE_MOVE_UNROOT = 0x0EA, CMSG_FORCE_MOVE_UNROOT_ACK = 0x0EB,
    SMSG_FORCE_WALK_SPEED_CHANGE = 0x2DA, CMSG_FORCE_WALK_SPEED_CHANGE_ACK = 0x2DB,
    SMSG_FORCE_SWIM_BACK_SPEED_CHANGE = 0x2DC, CMSG_FORCE_SWIM_BACK_SPEED_CHANGE_ACK = 0x2DD,
    // The client names the unit it moves. vMaNGOS-family cores ignore every movement packet until it
    // arrives (Player::GetConfirmedMover: "no mover client side, is this a fake client?"); the real
    // client sends it on entering the world and after every map change (WoWee does the same).
    CMSG_SET_ACTIVE_MOVER = 0x26A,
    // 7.20: the ack the 1.12 server waits for after a spline it started on us (Charge, knockback). Until it arrives
    // vMaNGOS ignores every movement packet (Unit::HasPendingSplineDone), so the player stays where the spline began
    // server-side: no attack lands (out of range), no new objects come in, and a relog puts us back at that spot.
    CMSG_MOVE_SPLINE_DONE = 0x2C9,
};

// Forced-movement packets start with the player's GUID, packed on vMaNGOS/CMaNGOS
// and a full u64 in some cores; the packet size tells which (rest = 'tail' bytes).
uint64_t readGuidBySize(Reader& r, size_t tail) {
    if (r.left() == 8 + tail) return r.u64();
    return r.packedGuid();
}
}  // namespace

void GameSession::attach(WorldClient& wc, uint32_t nowMs) {
    wc_ = &wc;
    self_ = wc.playerGuid();
    selfName.clear();
    for (const auto& c : wc.characters())
        if (c.guid == self_) selfName = c.name;
    map_ = wc.mapId();
    teleported_ = false;
    transferPending_ = false;
    transferMap_ = 0;
    transferTransportEntry_ = 0;   // 7.24
    transportSpawnPending_ = false;
    now_ = nowMs;
    objects.clear();
    objects.setSelf(self_);
    wotlk_ = wc.version().isWotlk();
    UF::select(wotlk_);
    objects.wotlk = wotlk_;
    objects.turtle = !wotlk_ && wc.version().minor >= 13;   // 6.58: a Turtle WoW clone's server (1.18.1 login): its movement layouts
    askedNames_.clear();
    rp.others.clear();
    rp.pending.clear();
    rp.out.clear();
    rp.served.clear();
    rp.lastTarget = 0;
    askedCreatures_.clear();
    askedGos_.clear();
    chat.clear();
    hits.clear();
    target_ = 0;
    attackWanted_ = attackOn_ = faceRequest_ = false;
    attackError_ = 0;
    lootGuid_ = 0;
    lootWindow = LootWindow();
    lastLoot.clear();
    pet = PetState();     // 7.07: another character (or the same one again) - its pet comes with SMSG_PET_SPELLS
    stable = StableWindow();
    petCdEnd_.clear();
    petCdLen_.clear();
    petGoneMs_ = 0;
    petMoodSeen_ = 0;
    petMoodWarnMs_ = 0;
    gossip = GossipMenu();
    corpse = CorpseInfo();
    resurrectOffer = ResurrectOffer();
    spiritHealerConfirm = 0;
    reclaimAt_ = corpseAskedMs_ = invScanMs_ = 0;
    lastLife_ = Life::Alive;
    lifeSeen_ = false;
    uiErrors.clear();
    xpGains.clear();
    channels_.clear();    // the server dropped us from every channel at logout
    autoZone_ = 0;
    autoJoined_.clear();
    autoLfg_ = false;
    itemAsked_.clear();   // the item cache (items_) survives: static data
    itemWanted_.clear();
    itemEnchantTimers_.clear();   // 7.16: enchant countdowns belong to the old session
    spells.clear();
    actionBar = {};
    actionBarSeen = false;
    cast = CastState();
    cooldownEnd_.clear();
    unitCasts_.clear();
    auraTime_ = {};
    gcdEnd_ = 0;
    lastCastFail = 0xFFFFFFFFu;
    rep = ReputationState();   // the faction table (factions.txt) stays: static data
    vendor = VendorWindow();
    questDialog = QuestDialog();
    questStatus_.clear();
    statusAskedMs_.clear();
    questAsked_.clear();      // the quest cache (quests_) survives: static data
    questWanted_.clear();
    questLogIds_.clear();
    questLogSeen_ = false;
    questLogHash_ = questLevel_ = statusRefreshMs_ = 0;
    pendingItemLines_.clear();
    pendingSells_.clear();
    pendingRepair_ = PendingRepair();
    trainer = TrainerWindow();
    binderConfirm = 0;
    party = Party();
    groupGone();
    summon = Summon();
    raidBrowser = RaidBrowser();
    dungeonDifficulty = raidDifficulty = 0;
    difficultyKnown = false;
    lockouts.clear();
    lockoutsKnown = false;
    inspectedAch = InspectedAchievements();
    equipSets.clear();
    guildBank = GuildBankWindow();
    arenaTeams.clear();
    calendar = CalendarState();
    barber = BarberShop();
    petPoints_ = 0;
    petTalents_.clear();
    arenaInviteFrom.clear();
    talentSpecs = 1;
    activeSpec = 0;
    achieved.clear(); criteria.clear(); lfg = LfgState(); meter.reset();
    groupInviteFrom.clear();
    bindPending_ = false;
    friends.clear();
    ignored.clear();
    friendsSeen = false;
    guild = GuildState();
    guildInviteFrom.clear();
    guildInviteName.clear();
    bank = BankWindow();
    taxi = TaxiWindow();
    mail = MailWindow();
    newMail = false;
    auction = AuctionWindow();
    trade = TradeState();
    mailTextAsked_.clear();
    for (MirrorTimer& m : mirror) m = MirrorTimer();
    envDamageTaken = lastEnvDamageMs = 0;
    fishBiteMs = 0;
    fishBiteGuid = 0;
    const float* p = wc.position();
    mover = Mover();   // a new session: default speeds, no water walking / walk mode from the last one
    mover.reset(p[0], p[1], p[2], wc.orientation(), nowMs);
    wc.onPacket = [this](const Packet& pk) { handle(pk.opcode, pk.data, now_); };
    sendActiveMover(nowMs);
}

const WorldObject* GameSession::selfObject() const {
    if (self_) return objects.find(self_);
    for (auto& [g, o] : objects.all())
        if (o.self) return &o;
    return nullptr;
}

void GameSession::detach() {
    if (wc_) wc_->onPacket = nullptr;
    wc_ = nullptr;
}

void GameSession::sendActiveMover(uint32_t nowMs) {
    Writer w;
    w.u64(self_);
    send(CMSG_SET_ACTIVE_MOVER, w.b, nowMs);
}

void GameSession::send(uint16_t op, const Bytes& data, uint32_t nowMs) {
    Bytes wire;
    const Bytes* out = &data;
    if (wotlk_) {
        if (!toWotlk(op, data, wire) && !toWotlkPlay(op, data, wire)) return;
        out = &wire;
    }
    if (tap) tap(nowMs, 1, op, *out);
    ++stats.packetsOut;
    if (wc_) wc_->send(op, *out);
}

namespace {
// 3.3.5a numbers the chat types differently (AzerothCore SharedDefines.h ChatMsg). 0xFF: a type the client has no use for.
uint32_t chatTypeWotlk(uint32_t t) {
    switch (t) {
        case Chat::Say: return 0x01;        case Chat::Party: return 0x02;      case Chat::Raid: return 0x03;
        case Chat::Guild: return 0x04;      case Chat::Officer: return 0x05;    case Chat::Yell: return 0x06;
        case Chat::Whisper: return 0x07;    case Chat::Emote: return 0x0A;      case Chat::Channel: return 0x11;
        case Chat::Afk: return 0x17;        case Chat::Dnd: return 0x18;        case Chat::RaidLeader: return 0x27;
        case Chat::RaidWarning: return 0x28; case Chat::Battleground: return 0x2C; case Chat::BattlegroundLeader: return 0x2D;
        default: return 0xFF;
    }
}
uint8_t chatTypeFromWotlk(uint8_t t) {
    switch (t) {
        case 0x00: return Chat::System;      case 0x01: return Chat::Say;          case 0x02: case 0x33: return Chat::Party;
        case 0x03: return Chat::Raid;        case 0x04: return Chat::Guild;        case 0x05: return Chat::Officer;
        case 0x06: return Chat::Yell;        case 0x07: case 0x08: return Chat::Whisper;
        case 0x09: return Chat::WhisperInform; case 0x0A: return Chat::Emote;      case 0x0B: return Chat::TextEmote;
        case 0x0C: case 0x0D: return Chat::MonsterSay; case 0x0E: return Chat::MonsterYell;
        case 0x0F: case 0x2A: return Chat::MonsterWhisper; case 0x10: case 0x29: return Chat::MonsterEmote;
        case 0x11: return Chat::Channel;     case 0x17: return Chat::Afk;          case 0x18: return Chat::Dnd;
        case 0x19: return Chat::Ignored;     case 0x1A: return Chat::Skill;        case 0x1B: return Chat::Loot;
        case 0x24: case 0x25: case 0x26: return Chat::System;   // battleground announcements
        case 0x27: return Chat::RaidLeader;  case 0x28: return Chat::RaidWarning;
        case 0x2C: return Chat::Battleground; case 0x2D: return Chat::BattlegroundLeader;
        default: return 0xFF;
    }
}
// The built-in channels are joined by their ChatChannels.dbc id; 0 = a channel of the player's own.
uint32_t builtinChannelId(const std::string& name) {
    if (name.rfind("General - ", 0) == 0) return 1;
    if (name.rfind("Trade - ", 0) == 0) return 2;
    if (name.rfind("LocalDefense - ", 0) == 0) return 22;
    if (name == "LookingForGroup") return 26;
    return 0;
}
}  // namespace

// 3.3.5a: the rest of the client builds 1.12 packets. Only those translated here or in game_wotlk.cpp may go out -
// anything else (quests, trade ...) would be read as something else by a 3.3.5a server, so it is dropped.
bool GameSession::toWotlk(uint16_t op, const Bytes& in, Bytes& out) const {
    if (op == MoveOp::WorldportAck || op == 0x26A /* SET_ACTIVE_MOVER */ || op == ObjOp::CMSG_NAME_QUERY ||
        op == ObjOp::CMSG_CREATURE_QUERY || op == ObjOp::CMSG_GAMEOBJECT_QUERY) {
        out = in;
        return true;
    }
    // chat: the channel commands (0x09A..0x0A8), /who and /roll are laid out as in 1.12
    if ((op >= 0x09A && op <= 0x0A8 && op != 0x09B) || op == 0x062 || op == 0x1FB) {
        out = in;
        return true;
    }
    if (op == 0x095) {   // CMSG_MESSAGECHAT: the type renumbered
        Reader cr(in);
        const uint32_t type = chatTypeWotlk(cr.u32());
        if (cr.bad || type == 0xFF) return false;
        Writer w;
        w.u32(type);
        w.raw(in.data() + 4, in.size() - 4);
        out = std::move(w.b);
        return true;
    }
    if (op == 0x097 || op == 0x098) {   // join: u32 id, u8, u8 first; leave: u32 id first
        Reader cr(in);
        const std::string name = cr.cstr();
        if (cr.bad) return false;
        Writer w;
        w.u32(builtinChannelId(name));
        if (op == 0x097) { w.u8(0); w.u8(0); }
        w.raw(in.data(), in.size());
        out = std::move(w.b);
        return true;
    }
    // client movement: the same opcodes, with our GUID in front and the movement info in 3.3.5a's form
    if (!(MoveOp::isRelayedMove(op) && op != MoveOp::Root && op != MoveOp::Unroot)) return false;
    Reader r(in);
    MovementInfo m;
    if (!readMovementInfo(r, m)) return false;
    Writer w;
    w.packedGuid(moverId());
    writeMovementInfoWotlk(w, m);
    out = std::move(w.b);
    return true;
}

// The session's part of the 3.3.5a world protocol: what the server asks of us to stay in the world and move.
bool GameSession::handleWotlk(uint16_t op, const Bytes& data, uint32_t nowMs) {
    Reader r(data);
    // sends a packet already in 3.3.5a's form
    auto reply = [&](uint16_t code, const Bytes& body) {
        if (tap) tap(nowMs, 1, code, body);
        ++stats.packetsOut;
        if (wc_) wc_->send(code, body);
    };
    auto moveAck = [&](uint16_t code, uint32_t counter, const float* speed) {
        Writer w;
        w.packedGuid(moverId());
        w.u32(counter);
        writeMovementInfoWotlk(w, mover.snapshot(nowMs));
        if (speed) w.f32(*speed);
        reply(code, w.b);
    };
    switch (op) {
        case 0x096:     // SMSG_MESSAGECHAT
        case 0x3B3: {   // SMSG_GM_MESSAGECHAT: the same, with the sender's name
            const uint8_t wire = r.u8();
            ChatLine l;
            l.ms = nowMs;
            l.type = chatTypeFromWotlk(wire);
            l.lang = r.u32();
            l.sender = r.u64();
            r.u32();   // flags
            auto sized = [&](std::string& s) {
                const uint32_t n = r.u32();
                if (r.bad || n > 4096 || n > r.left()) { r.bad = true; return; }
                s.assign((const char*)data.data() + r.pos, n);
                r.pos += n;
                while (!s.empty() && s.back() == '\0') s.pop_back();
            };
            const bool monster = (wire >= 0x0C && wire <= 0x10) || wire == 0x29 || wire == 0x2A;
            if (monster || wire == 0x08) {
                sized(l.name);
                const uint64_t to = r.u64();
                const uint32_t high = (uint32_t)(to >> 48);   // a receiver that is no player and no pet has its name too
                if (monster && to && high != 0 && high != 0xF140) { std::string skip; sized(skip); }
            } else {
                if (op == 0x3B3) sized(l.name);
                if (wire == 0x11) l.channel = r.cstr();
                r.u64();   // receiver
            }
            sized(l.text);
            r.u8();   // chat tag
            if ((wire == 0x30 || wire == 0x31) && !r.bad) {   // "%s has earned the achievement $a!" + the achievement
                const uint32_t id = r.u32();
                if (r.bad) return true;
                l.type = Chat::System;
                std::string who = l.sender == self_ ? selfName : objects.nameOf(l.sender);
                if (who.empty()) who = playerName(l.sender, nowMs);
                l.text = (who.empty() ? std::string("Someone") : who) + " has earned the achievement [" + achievementName(id) + "]";
                l.sender = 0;
                addLine(std::move(l));
                return true;
            }
            if (r.bad || l.type == 0xFF) return true;
            if (l.lang == 0xFFFFFFFFu) {
                ++stats.addonMessages;
                if (l.type == Chat::Whisper) rpReceive(l.sender, l.text, nowMs);
                return true;
            }
            if (l.type == Chat::System) l.sender = 0;
            if (l.sender && l.name.empty() && objects.nameOf(l.sender).empty() && l.sender != self_ &&
                (l.sender >> 48) == 0 && askedNames_.insert(l.sender).second) {   // a player not in range: ask
                Writer w;
                w.u64(l.sender);
                send(ObjOp::CMSG_NAME_QUERY, w.b, nowMs);
                ++stats.queries;
            }
            if (l.type == Chat::Whisper) { sound("whisper"); if (l.sender) lastWhisperGuid = l.sender; }
            addLine(std::move(l));
            return true;
        }
        case 0x47D: case 0x468: case 0x46A: case 0x49E: case 0x49F: case 0x498:   // achievements
        case 0x36F: case 0x367: case 0x368: case 0x364: case 0x363: case 0x2BB: case 0x365: case 0x361: case 0x36D:   // dungeon finder
        case 0x1FF: case 0x200: case 0x293: case 0x398:
            return handleFeatures(op, data, nowMs);
        case 0x2AB: case 0x2A4: case 0x321: case 0x322: case 0x3AE: case 0x3C6: case 0x360:   // raids, summons
            return handleRaid(op, data, nowMs);
        case 0x3E8: case 0x3EE: case 0x3FD: case 0x3FE:
            return handleGuildBank(op, data, nowMs);
        case 0x349: case 0x34C: case 0x34E: case 0x350: case 0x357: case 0x35B: case 0x376:
            return handleArena(op, data, nowMs);
        case 0x436: case 0x437: case 0x43A: case 0x43B: case 0x43C: case 0x43D: case 0x440: case 0x443: case 0x444: case 0x448:
            return handleCalendar(op, data, nowMs);
        case 0x373: case 0x427: case 0x428:
            return handleStyle(op, data, nowMs);
        case 0x2CC: case 0x329: case 0x46C: case 0x4EB:
        case 0x137: case 0x4BC: case 0x4D6:
            return handleExtras(op, data, nowMs);
        case 0x14B: case 0x2C2: case 0x2C3: case 0x2D4: case 0x2E0: case 0x2E4: case 0x2E8:   // battlegrounds
            return handleBattleground(op, data, nowMs);
        case 0x33D: {   // SMSG_MOTD: u32 lines, then the lines
            const uint32_t n = r.u32();
            for (uint32_t i = 0; i < n && i < 32; ++i) {
                const std::string t = r.cstr();
                if (r.bad) break;
                if (!t.empty()) addSystem(t, nowMs);
            }
            return true;
        }
        // laid out as in 1.12: channel notices, notifications, chat errors, /roll, server messages, /who
        case 0x099: case 0x063: case 0x1CB: case 0x1FB: case 0x219: case 0x291: case 0x2A9: case 0x2FD: case 0x32D:
            return handleSocial(op, data, nowMs);
        case 0x09B:   // SMSG_CHANNEL_LIST: one byte more in front
            return data.empty() || handleSocial(op, Bytes(data.begin() + 1, data.end()), nowMs);
        case 0x390: {   // SMSG_TIME_SYNC_REQ: the server relates our movement times to its clock with these
            const uint32_t counter = r.u32();
            Writer w;
            w.u32(counter);
            w.u32(nowMs);
            reply(0x391, w.b);
            return true;
        }
        case MoveOp::TeleportAck: {
            const uint64_t g = r.packedGuid();
            const uint32_t counter = r.u32();
            MovementInfo m;
            if (!readMovementInfoWotlk(r, m)) return true;
            if (g != self_) {
                if (WorldObject* o = objects.find(g)) { o->mv = m; o->posMs = nowMs; o->pathActive = false; }
                return true;
            }
            mover.reset(m.x, m.y, m.z, m.o, nowMs);
            Writer w;
            w.packedGuid(self_);
            w.u32(counter);
            w.u32(nowMs);
            reply(MoveOp::TeleportAck, w.b);
            if (WorldObject* o = objects.find(self_)) { o->mv = m; o->posMs = nowMs; o->pathActive = false; }
            teleported_ = true;
            ++stats.teleports;
            return true;
        }
        // 3.3.5a lays these two out as 1.12 does, ships included
        case 0x03F:
            transferPending(r);
            return true;
        case 0x03E:
            newWorld(r, nowMs);
            return true;
        case 0x39D: case 0x492: {   // SMSG_UPDATE_COMBO_POINTS: target, count; the pet form names the unit first
            if (op == 0x492 && r.packedGuid() != moverId()) return true;   // (a hunter's pet has its own: not ours)
            const uint64_t on = r.packedGuid();
            const uint8_t n = r.u8();
            if (r.bad) return true;
            comboTarget_ = n ? on : 0;
            comboPoints_ = n > 5 ? 5 : n;
            return true;
        }
        case 0x487: {   // SMSG_RESYNC_RUNES: u32 count, then type and how much of the cooldown has passed (255: ready)
            const uint32_t n = r.u32();
            for (uint32_t i = 0; i < n && i < 6 && !r.bad; ++i) {
                const uint8_t type = r.u8(), passed = r.u8();
                if (r.bad || type > 3) break;
                runes_[i].type = type;
                runes_[i].readyMs = passed == 255 ? 0 : nowMs + (255u - passed) * kRuneCooldownMs / 255u;
            }
            return true;
        }
        case 0x486: {   // SMSG_CONVERT_RUNE: index, new type
            const uint8_t i = r.u8(), type = r.u8();
            if (!r.bad && i < 6 && type <= 3) runes_[i].type = type;
            return true;
        }
        case 0x488: {   // SMSG_ADD_RUNE_POWER: a mask of runes ready again
            const uint32_t mask = r.u32();
            for (int i = 0; i < 6 && !r.bad; ++i)
                if (mask & (1u << i)) runes_[i].readyMs = 0;
            return true;
        }
        case 0x0E2: case 0x0E4: case 0x0E6: case 0x2DA: case 0x2DC: case 0x2DE: case 0x381: case 0x383: {   // SMSG_FORCE_*_SPEED_CHANGE
            const uint64_t g = r.packedGuid();
            const uint32_t counter = r.u32();
            if (op == 0x0E2) r.u8();
            const float v = r.f32();
            if (r.bad || g != moverId()) return true;
            if (op == 0x0E2) mover.speeds.run = v;
            else if (op == 0x0E4) mover.speeds.runBack = v;
            else if (op == 0x0E6) mover.speeds.swim = v;
            else if (op == 0x2DA) mover.speeds.walk = v;
            else if (op == 0x2DC) mover.speeds.swimBack = v;
            else if (op == 0x381) mover.speeds.flight = v;
            else if (op == 0x383) mover.speeds.flightBack = v;
            else mover.speeds.turn = v;
            moveAck((uint16_t)(op + 1), counter, &v);
            ++stats.speedChanges;
            return true;
        }
        case 0x343: case 0x344: {   // SMSG_MOVE_SET_CAN_FLY / UNSET: acknowledged with our movement and whether it is on
            const uint64_t g = r.packedGuid();
            const uint32_t counter = r.u32();
            if (r.bad || g != moverId()) return true;
            mover.setCanFly(op == 0x343);
            Writer w;
            w.packedGuid(g);
            w.u32(counter);
            writeMovementInfoWotlk(w, mover.snapshot(nowMs));
            w.u32(op == 0x343 ? 1 : 0);
            reply(0x345, w.b);
            return true;
        }
        case 0x0E8: case 0x0EA: {   // SMSG_FORCE_MOVE_ROOT / UNROOT
            const uint64_t g = r.packedGuid();
            const uint32_t counter = r.u32();
            if (r.bad || g != moverId()) return true;
            mover.setRooted(op == 0x0E8);
            moveAck((uint16_t)(op + 1), counter, nullptr);
            ++stats.roots;
            return true;
        }
        case 0x2AE: case 0x159:   // vehicles (game_vehicle.cpp)
            return handleVehicle(op, data, nowMs) || handleWotlkPlay(op, data, nowMs);
        default:
            return handleWotlkPlay(op, data, nowMs);   // combat, spells, loot (game_wotlk.cpp)
    }
}

void GameSession::update(uint32_t nowMs) {
    now_ = nowMs;
    for (OutPacket& p : mover.queue()) send(p.opcode, p.data, nowMs);
    mover.queue().clear();
    sendQueries(nowMs);
    updateLife(nowMs);
    if (nowMs - invScanMs_ >= 1000 || !invScanMs_) {   // names for everything we carry (the bag page)
        invScanMs_ = nowMs ? nowMs : 1;
        for (const InvItem& it : inventory())
            if (it.entry) itemInfo(it.entry);
    }
    updateQuests(nowMs);
    updateVendor(nowMs);
    updateServices(nowMs);
    updateRaid(nowMs);
    updatePet(nowMs);
    updateGuildNames(nowMs);
    updateBattleground(nowMs);
    updateRp(nowMs);
    sendItemQueries(nowMs);
    // 6.87: the fight is over when what we were hitting is dead or gone. vMaNGOS sends SMSG_ATTACKSTOP when the victim dies,
    // before the update that says it is dead: the check at ATTACKSTOP saw it alive and the wish to attack stayed on, which
    // kept the player in combat mode (ready stance, strafing camera) after every kill.
    if (attackWanted_ || attackOn_) {
        const WorldObject* t = target_ ? objects.find(target_) : nullptr;
        if (!t || (t->isUnitLike() && t->dead())) attackWanted_ = attackOn_ = false;
    }
    // 7.19: a charge landed (or we walked into reach): start the auto-attack it deferred, now the server will take it.
    // A target that died or is gone drops it; so does a cast whose answer never came (below).
    if (attackAfterCast_ && !cast.active) {
        const WorldObject* t = target_ ? objects.find(target_) : nullptr;
        const WorldObject* me = selfObject();
        if (!t || !me || me->dead() || (t->isUnitLike() && t->dead()) ||
            nowMs - attackAfterCastMs_ > 8000)   // it ran: a charge that never got us there starts nothing later
            attackAfterCast_ = 0;
        else if (!attackWanted_ && targetInMelee()) { attackAfterCast_ = 0; startAttack(nowMs); }
    }
    retryAttack(nowMs);   // 7.19: an attack the server refused from out of reach starts when we get there
    expireRolls(nowMs);   // 6.88
    // A cast whose SPELL_GO / failure never arrived must not block the bar for ever.
    if (cast.active && nowMs - cast.startMs > cast.durMs + 2000) { cast = CastState(); attackAfterCast_ = 0; }
}

bool GameSession::takeTransferPending(uint32_t* map) {
    if (!transferPending_) return false;
    transferPending_ = false;
    if (map) *map = transferMap_;
    return true;
}

// SMSG_TRANSFER_PENDING: u32 map [, u32 transport entry, u32 old map id]: a new map is being loaded
void GameSession::transferPending(Reader& r) {
    uint32_t m = r.u32();
    if (r.bad) return;
    transferMap_ = m;
    transferPending_ = true;
    transportSpawnPending_ = false;
    transferTransportEntry_ = 0;
    if (r.left() >= 4) {
        transferTransportEntry_ = r.u32();   // 7.24: a ship / zeppelin carries us to the other continent
        if (r.left() >= 4) r.u32();          // the old map id (the new world's local position is enough)
    }
}

// SMSG_NEW_WORLD, plain or aboard a ship
void GameSession::newWorld(Reader& r, uint32_t nowMs) {
    vehicle_ = 0;
    comboTarget_ = 0;
    comboPoints_ = 0;
    if (moverGuid_) { moverGuid_ = 0; mover.speeds = ownSpeeds_; }
    map_ = r.u32();
    bg.world.clear();
    bg.scores.clear();
    bg.ended = false;
    bg.spiritGuide = 0;
    bg.resurrectAtMs = 0;
    bgStatusAsked_ = false;
    float x = r.f32(), y = r.f32(), z = r.f32(), o = r.f32();
    if (r.bad) return;
    // vMaNGOS (Player::TeleportTo) puts the transport entry in SMSG_TRANSFER_PENDING only on some paths, but
    // SendNewWorld always sends the offset ON the transport while we ride one. A transfer pending without the
    // entry, while we stand on a ship / zeppelin, with a position that is plainly a deck offset: the same
    // transport carries us (Booty Bay -> Ratchet: the offset was taken for world coordinates - a fall from
    // the sky at the destination).
    if (!transferTransportEntry_ && mover.onTransport() && mover.info().transportGuid &&
        std::fabs(x) < 150.0f && std::fabs(y) < 150.0f && std::fabs(z) < 150.0f) {
        if (const WorldObject* t = objects.find(mover.info().transportGuid)) transferTransportEntry_ = t->entry();
        ++stats.transportTransfersInferred;
    }
    const bool byTransport = transferTransportEntry_ != 0;
    // The server has confirmed a passenger transfer. Keep that already-known ship even if the destination
    // map does not immediately re-announce it; discard the rest of the old world's objects as usual.
    ObjectTable::TransportMemory carriedShip;
    if (byTransport) {
        for (const auto& m : objects.transportMemory(nowMs)) {
            if (m.entry == transferTransportEntry_ && m.guid == mover.info().transportGuid) { carriedShip = m; break; }
        }
    }
    objects.clear();
    objects.setSelf(self_);
    if (carriedShip.guid) objects.restoreTransport(carriedShip, nowMs);
    triggerWatch.rearm();
    mover.queue().clear();   // anything still queued was measured in the old world / on the old transport
    if (byTransport) {
        // 7.24: on a transport the server sends the offset on it, not a world position (vMaNGOS
        // Player::SendNewWorld: m_movementInfo.GetTransportPos()). main.cpp waits for the transport object in the
        // new map, puts the offset on it and only then has a world position to load the ground around.
        transportSpawn_ = TransportSpawn{transferTransportEntry_, x, y, z, o};
        transportSpawnPending_ = true;
        teleported_ = false;
    } else {
        mover.reset(x, y, z, o, nowMs);
        transportSpawnPending_ = false;
        teleported_ = true;
    }
    transferTransportEntry_ = 0;
    send(MoveOp::WorldportAck, {}, nowMs);
    sendActiveMover(nowMs);
    ++stats.newWorlds;
}

bool GameSession::selfServerMove(uint32_t nowMs, float pos[3], float* yaw, bool* taxi) const {
    const WorldObject* me = selfObject();
    if (!me || !me->pathRunning(nowMs)) return false;
    me->positionAt(nowMs, pos, yaw);
    if (taxi) *taxi = me->taxiFlight();
    return true;
}

void GameSession::endSelfServerMove(const float pos[3], float yaw, uint32_t nowMs) {
    WorldObject* me = objects.find(self_);
    if (!me) me = objects.find(objects.self());
    const bool taxi = me && me->taxiFlight();
    const uint32_t splineId = me ? me->pathSplineId : 0;
    float end[3] = {pos[0], pos[1], pos[2]};
    float endYaw = yaw;
    if (me && me->pathActive) me->positionAt(nowMs, end, &endYaw);   // the exact end of the spline, not the last frame
    else if (me && me->hasPos) {                                    // a stop packet: the server's place
        end[0] = me->mv.x; end[1] = me->mv.y; end[2] = me->mv.z; endYaw = me->mv.o;
    }
    if (me) {
        me->mv.x = end[0]; me->mv.y = end[1]; me->mv.z = end[2];
        me->mv.o = normalizeAngle(endYaw);
        me->mv.flags &= ~(uint32_t)MoveFlag::MaskMoving;
        me->hasPos = true;
        me->posMs = nowMs;
        me->pathActive = false;
        me->pathSmooth = false;
        me->pathDurMs = 0;
        me->path.clear();
    }
    mover.reset(end[0], end[1], end[2], endYaw, nowMs);
    // 7.20: the server started the spline on us and waits for CMSG_MOVE_SPLINE_DONE. Until it arrives vMaNGOS drops
    // every movement packet (Unit::HasPendingSplineDone), so the player stays at the spline's start server-side: blows
    // cannot land there (out of range), the grid does not load, and a relog puts us back. Not for a taxi: that one the
    // server ends itself and the client had never confirmed it (1.12). 3.3.5a waits for it on a taxi too: a flight
    // that crosses to another map is teleported on only when we say the first leg's spline is done.
    if (me) me->pathSplineId = 0;
    if (wotlk_ && splineId) {
        Writer w;
        w.packedGuid(self_);
        writeMovementInfoWotlk(w, mover.snapshot(nowMs));
        w.u32(splineId);
        send(CMSG_MOVE_SPLINE_DONE, w.b, nowMs);
    } else if (!taxi && splineId) {
        Writer w;
        writeMovementInfo(w, mover.snapshot(nowMs));
        w.u32(splineId);
        w.f32(0.0f);   // the stock 1.12 client sends a float after the id; the server reads past it
        send(CMSG_MOVE_SPLINE_DONE, w.b, nowMs);
    }
}

bool GameSession::takeTeleport(float pos[3], float* orient) {
    if (!teleported_) return false;
    teleported_ = false;
    const MovementInfo& m = mover.info();
    pos[0] = m.x; pos[1] = m.y; pos[2] = m.z;
    if (orient) *orient = m.o;
    return true;
}

bool GameSession::takeTransportSpawn(TransportSpawn* out) {
    if (!transportSpawnPending_) return false;
    transportSpawnPending_ = false;
    if (out) *out = transportSpawn_;
    return true;
}

void GameSession::ackForced(uint16_t ackOp, uint64_t guid, uint32_t counter, uint32_t nowMs, const float* speed) {
    Writer w;
    w.u64(guid);
    w.u32(counter);
    writeMovementInfo(w, mover.snapshot(nowMs));
    if (speed) w.f32(*speed);
    send(ackOp, w.b, nowMs);
}

void GameSession::sendQueries(uint32_t nowMs) {
    for (uint64_t g : objects.takeCreated()) {
        const WorldObject* o = objects.find(g);
        if (!o || o->self) continue;
        Writer w;
        if (o->type == ObjType::Player) {
            if (objects.hasPlayerName(g) || !askedNames_.insert(g).second) continue;
            w.u64(g);
            send(ObjOp::CMSG_NAME_QUERY, w.b, nowMs);
        } else if (o->type == ObjType::Unit && o->entry()) {
            if (objects.hasCreatureInfo(o->entry()) || !askedCreatures_.insert(o->entry()).second) continue;
            w.u32(o->entry());
            w.u64(g);
            send(ObjOp::CMSG_CREATURE_QUERY, w.b, nowMs);
        } else if (o->type == ObjType::GameObject && o->entry()) {
            if (objects.hasGameObjectInfo(o->entry()) || !askedGos_.insert(o->entry()).second) continue;
            w.u32(o->entry());
            w.u64(g);
            send(ObjOp::CMSG_GAMEOBJECT_QUERY, w.b, nowMs);
        } else {
            continue;
        }
        ++stats.queries;
    }
}

float GameSession::gameHour(uint32_t nowMs) const {
    if (!clock.set) return -1.0f;
    double m = (double)clock.baseMinutes + (double)(uint32_t)(nowMs - clock.atMs) / 1000.0 * (double)clock.minutesPerSec;
    m = std::fmod(m, 1440.0);
    if (m < 0) m += 1440.0;
    return (float)(m / 60.0);
}

bool GameSession::handle(uint16_t op, const Bytes& data, uint32_t nowMs) {
    if (tap) tap(nowMs, 0, op, data);
    // 3.3.5a numbers some of 1.12's opcodes differently or lays them out differently: only the object layer and
    // handleWotlk see its packets.
    if (wotlk_) {
        if (op != ObjOp::SMSG_COMPRESSED_MOVES && objects.handle(op, data, nowMs)) return true;
        return handleWotlk(op, data, nowMs);
    }
    if (objects.handle(op, data, nowMs)) {
        if (!self_ && !wc_)   // replays: take our GUID from the object the server flagged as SELF
            if (const WorldObject* me = selfObject()) { self_ = me->guid; objects.setSelf(self_); }
        return true;
    }
    Reader r(data);
    switch (op) {
        case MoveOp::TeleportAck: {   // server-initiated teleport within the map
            uint64_t g = r.packedGuid();
            uint32_t counter = r.u32();
            MovementInfo m;
            const size_t movementStart = r.pos;
            if (objects.turtle) {
                if (!readMovementInfo(r, m, true) || r.left() != 0) {
                    r.pos = movementStart; r.bad = false; m = MovementInfo{};
                    if (!readMovementInfo(r, m)) return true;
                }
            } else if (!readMovementInfo(r, m)) return true;
            if (g != self_) {
                if (WorldObject* o = objects.find(g)) { o->mv = m; o->posMs = nowMs; o->pathActive = false; }
                return true;
            }
            mover.reset(m.x, m.y, m.z, m.o, nowMs);
            Writer w;
            w.u64(self_);
            w.u32(counter);
            w.u32(nowMs);
            send(MoveOp::TeleportAck, w.b, nowMs);
            // The server set our position itself and ignores movement until this ACK;
            // anything still queued was measured from the old spot.
            mover.queue().clear();
            teleported_ = true;
            transferTransportEntry_ = 0;   // 7.24: a plain teleport is no transport transfer
            transportSpawnPending_ = false;
            triggerWatch.rearm();   // we stand where the server put us: no trigger fires until we walk into one
            ++stats.teleports;
            return true;
        }
        case SMSG_NEW_WORLD:
            newWorld(r, nowMs);
            return true;
        // 6.60: the server's clock (the sky's time of day): a packed time (minute 0-5, hour 6-10, weekday 11-13, day 14-19, month 20-23,
        // year 24-28 - the realm's real time of day, vMaNGOS sends the wall clock) and, in two of them, the speed in game minutes per
        // second (1/60: the clock keeps realm time)
        case SMSG_LOGIN_SETTIMESPEED:
        case SMSG_GAMESPEED_SET:
        case SMSG_GAMETIME_UPDATE:
        case SMSG_GAMETIME_SET: {
            const uint32_t packed = r.u32();
            const bool hasSpeed = op == SMSG_LOGIN_SETTIMESPEED || op == SMSG_GAMESPEED_SET;
            const float speed = hasSpeed ? r.f32() : clock.minutesPerSec;
            if (r.bad) return true;
            const uint32_t minute = packed & 0x3F, hour = (packed >> 6) & 0x1F;
            if (minute > 59 || hour > 23) return true;
            clock.set = true;
            clock.baseMinutes = (float)(hour * 60 + minute);
            clock.atMs = nowMs;
            if (hasSpeed && speed > 0.0f && speed < 100.0f) clock.minutesPerSec = speed;
            ++clock.updates;
            return true;
        }
        case SMSG_TRANSFER_PENDING:
            transferPending(r);
            return true;
        case SMSG_FORCE_RUN_SPEED_CHANGE:
        case SMSG_FORCE_RUN_BACK_SPEED_CHANGE:
        case SMSG_FORCE_SWIM_SPEED_CHANGE:
        case SMSG_FORCE_WALK_SPEED_CHANGE:
        case SMSG_FORCE_SWIM_BACK_SPEED_CHANGE: {
            uint64_t g = readGuidBySize(r, 8);
            uint32_t counter = r.u32();
            float speed = r.f32();
            if (r.bad || !(speed > 0.1f && speed < 100.0f)) return true;
            if (g != self_) return true;
            MoveSpeeds& s = mover.speeds;
            uint16_t ack = 0;
            switch (op) {
                case SMSG_FORCE_RUN_SPEED_CHANGE: s.run = speed; ack = CMSG_FORCE_RUN_SPEED_CHANGE_ACK; break;
                case SMSG_FORCE_RUN_BACK_SPEED_CHANGE: s.runBack = speed; ack = CMSG_FORCE_RUN_BACK_SPEED_CHANGE_ACK; break;
                case SMSG_FORCE_SWIM_SPEED_CHANGE: s.swim = speed; ack = CMSG_FORCE_SWIM_SPEED_CHANGE_ACK; break;
                case SMSG_FORCE_WALK_SPEED_CHANGE: s.walk = speed; ack = CMSG_FORCE_WALK_SPEED_CHANGE_ACK; break;
                default: s.swimBack = speed; ack = CMSG_FORCE_SWIM_BACK_SPEED_CHANGE_ACK; break;
            }
            ackForced(ack, self_, counter, nowMs, &speed);
            ++stats.speedChanges;
            return true;
        }
        case SMSG_FORCE_MOVE_ROOT:
        case SMSG_FORCE_MOVE_UNROOT: {
            uint64_t g = readGuidBySize(r, 4);
            uint32_t counter = r.u32();
            if (r.bad || g != self_) return true;
            bool root = op == SMSG_FORCE_MOVE_ROOT;
            mover.setRooted(root);
            ackForced(root ? CMSG_FORCE_MOVE_ROOT_ACK : CMSG_FORCE_MOVE_UNROOT_ACK, self_, counter, nowMs, nullptr);
            ++stats.roots;
            return true;
        }
        default:
            return handle12(op, data, nowMs);
    }
}

bool GameSession::handle12(uint16_t op, const Bytes& data, uint32_t nowMs) {   // the handlers, each taking what is its own
    return handleSocial(op, data, nowMs) || handleSpells(op, data, nowMs) || handleItems(op, data, nowMs) ||
                   handleLife(op, data, nowMs) || handleFactions(op, data, nowMs) || handleVendor(op, data, nowMs) ||
                   handleQuests(op, data, nowMs) || handleGroup(op, data, nowMs) || handleFriends(op, data, nowMs) ||
                   handleServices(op, data, nowMs) || handleMail(op, data, nowMs) || handleAuction(op, data, nowMs) ||
                   handleTrade(op, data, nowMs) || handleWater(op, data, nowMs) || handlePet(op, data, nowMs);
}

// ------------------------------------------------------------------ packet log
bool PacketLog::open(const char* path) {
    close();
    f_ = fopen(path, "wb");
    if (!f_) return false;
    setvbuf(f_, nullptr, _IOFBF, 64 * 1024);   // SD card: write in big chunks
    fwrite("W3DL", 1, 4, f_);
    return true;
}

void PacketLog::write(uint32_t ms, int dir, uint16_t op, const Bytes& data) {
    if (!f_) return;
    uint8_t h[11];
    uint32_t len = (uint32_t)data.size();
    memcpy(h, &ms, 4);
    h[4] = (uint8_t)dir;
    memcpy(h + 5, &op, 2);
    memcpy(h + 7, &len, 4);
    fwrite(h, 1, sizeof h, f_);
    if (len) fwrite(data.data(), 1, len, f_);
}

void PacketLog::close() {
    if (f_) fclose(f_);
    f_ = nullptr;
}

bool readPacketLog(const char* path, std::vector<LoggedPacket>& out) {
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    char magic[4];
    bool ok = fread(magic, 1, 4, f) == 4 && memcmp(magic, "W3DL", 4) == 0;
    uint8_t h[11];
    while (ok && fread(h, 1, sizeof h, f) == sizeof h) {
        LoggedPacket p;
        uint32_t len;
        memcpy(&p.ms, h, 4);
        p.dir = h[4];
        memcpy(&p.opcode, h + 5, 2);
        memcpy(&len, h + 7, 4);
        if (len > (16u << 20)) { ok = false; break; }
        p.data.resize(len);
        if (len && fread(p.data.data(), 1, len, f) != len) { ok = false; break; }
        out.push_back(std::move(p));
    }
    fclose(f);
    return ok;
}

}  // namespace w3n
