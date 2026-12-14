#include "MobileProtocol.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iomanip>
#include <sstream>
#include <thread>

#include "Core.h"
#include "Server.h"
#include "World/World.h"
#include "ServerConfig.h"
#include "Network/C2SPacketHandles/C2SInitPacketHandles.h"
#include "Lua/LuaEngine.h"
#include "Lua/LuaStubs.h"
#include "Api/PluginManager.h"
#include "Api/ChestGUI/ChestGUI.h"
#include "Network/protocol/S2CPackets.h"
#include "DB/SqliteDB.h"
#include "json.hpp"

using json = nlohmann::json;

// Stable key for a block position (used by the scripted-chest cache).
static std::string chestKey(int x, int y, int z)
{
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%d,%d,%d", x, y, z);
    return std::string(buf);
}

// Persisted player data (money, diamonds, golds, inventory) stored in the
// SQLite game_data table under subKey 1, keyed by platform user id.
static constexpr int DB_SUBKEY_PLAYER_DATA = 1;
static constexpr const char* DB_GAME_TYPE = "mobilegame";

// Serialize a peer's wallet + inventory into a JSON string for the DB.
static std::string serializePlayerData(const MobileProtocol::Peer& p)
{
    json j;
    j["money"] = (long long)p.money;
    j["diamonds"] = (long long)p.diamonds;
    j["golds"] = (long long)p.golds;
    json inv = json::array();
    for (int s = 0; s < 36; ++s)
    {
        if (p.invItem[s] != 0 && p.invCount[s] > 0)
            inv.push_back(json::array({s, p.invItem[s], p.invCount[s]}));
    }
    j["inv"] = inv;
    return j.dump();
}

// Deserialize a JSON player-data blob back into a peer. Returns true on
// success; clears the inventory first so a stale partial load cannot stack.
static bool deserializePlayerData(const std::string& s, MobileProtocol::Peer& p)
{
    for (int s = 0; s < 36; ++s)
    {
        p.invItem[s] = 0;
        p.invCount[s] = 0;
        p.invClip[s] = 0;
        p.invTotal[s] = 0;
    }
    try
    {
        json j = json::parse(s);
        p.money = j.value("money", 0LL);
        p.diamonds = j.value("diamonds", 0LL);
        p.golds = j.value("golds", 0LL);
        if (j.contains("inv") && j["inv"].is_array())
        {
            for (auto& e : j["inv"])
            {
                int slot = e[0].get<int>();
                int id = e[1].get<int>();
                int count = e[2].get<int>();
                if (slot >= 0 && slot < 36 && id != 0 && count > 0)
                {
                    p.invItem[slot] = id;
                    p.invCount[slot] = count;
                    p.invClip[slot] = 0;
                    p.invTotal[slot] = 0;
                }
            }
        }
        return true;
    }
    catch (const std::exception&)
    {
        return false;
    }
}

// Deduct a shop price from the player's wallet.
// bcubes/diamonds are the premium currency and are checked first; cash is the
// fallback. Returns false when the player cannot afford it (no deduction made).
// `usedDiamonds` is set to true when diamonds were deducted.
static bool tryPay(MobileProtocol::Peer& peer, i32 /*coinId*/, i32 price, bool& usedDiamonds)
{
    usedDiamonds = false;
    if (price <= 0) return true;
    // Premium currency (bcubes/diamonds) first — this is what diamond-shop
    // items cost, and it's what the player actually has (999M starting grant).
    if (peer.diamonds >= price)
    {
        peer.diamonds -= price;
        usedDiamonds = true;
        return true;
    }
    // Fall back to cash.
    if (peer.money >= price)
    {
        peer.money -= price;
        usedDiamonds = false;
        return true;
    }
    usedDiamonds = true; // default for the error message
    return false;
}

namespace {

    // ---------------------------------------------------------------------------
    // Game packet ids (same values as the Python responder / mobile client v34_1)
    // ---------------------------------------------------------------------------
    constexpr ui8 ID_LOGIN                 = 0x01; // C2S/S2C login + spawn info
    constexpr ui8 ID_POSITION              = 0x07; // C2S PlayerMovement
    constexpr ui8 ID_PLAYER_ACTION         = 0x0a; // C2S PlayerAction
    constexpr ui8 ID_ANIMATE               = 0x06; // C2S Animate
    constexpr ui8 ID_BLOCK_BREAK           = 0x14; // C2S StartBreakBlock
    constexpr ui8 ID_BLOCK_ABORT           = 0x15; // C2S AbortBreakBlock
    constexpr ui8 ID_BLOCK_FINISH          = 0x16; // C2S FinishBreakBlock
    constexpr ui8 ID_BLOCK_PLACE           = 0x17; // C2S PlaceBlock
    constexpr ui8 ID_CHAT                  = 0x18; // C2S ChatMessageString
    constexpr ui8 ID_BLOCK_UPDATE          = 0x04; // S2C UpdateBlocks
    constexpr ui8 ID_PLAYER_SPAWN          = 0x0c; // S2C SpawnPlayer
    constexpr ui8 ID_POSITION_UPDATE       = 0x08; // S2C EntityTeleport / position update
    constexpr ui8 ID_CHAT_S2C              = 0x1b; // S2C ChatMessageString
    constexpr ui8 ID_PING_C2S              = 0x1d; // C2S keepalive
    constexpr ui8 ID_LOGIN_SUCC            = 34;   // S2C LoginSuccEvent (raw int32)
    constexpr ui8 ID_CHAT_NOTIFICATION     = 0x27; // S2C ChatMessageNotification

    // 1/32 block fixed point used by the mobile S2C position packets.
    constexpr float POS_SCALE   = 32.0f;
    // 360 / 256: the client converts the raw short with (raw * 360) / 256.
    constexpr float ANGLE_SCALE = 1.40625f;

    // ---------------------------------------------------------------------------
    // Convert server color markers (▢AARRGGBB▥) to client format (^RRGGBB)
    // The client's GUIRenderText::ParseEscapeChar expects ^XXXXXX format
    // (caret + 6 hex digits for RGB), not the server's ▢AARRGGBB▥ format.
    std::string convertColorMarkers(const std::string& in)
    {
        std::string out;
        out.reserve(in.size());
        for (size_t i = 0; i < in.size();)
        {
            if (i + 2 < in.size()
                && (ui8)in[i] == 0xE2 && (ui8)in[i + 1] == 0x96)
            {
                const ui8 third = (ui8)in[i + 2];
                if (third == 0xA2) // colour start: convert ▢AARRGGBB to ^RRGGBB
                {
                    i += 3; // skip marker
                    // Read 8 hex digits (AARRGGBB), convert to ^RRGGBB (drop alpha)
                    if (i + 8 <= in.size())
                    {
                        bool allHex = true;
                        for (size_t n = 0; n < 8; ++n)
                        {
                            const char c = in[i + n];
                            if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')))
                            {
                                allHex = false;
                                break;
                            }
                        }
                        if (allHex)
                        {
                            out.push_back('^');
                            // Skip first 2 hex digits (alpha), use remaining 6 (RRGGBB)
                            out.append(in.substr(i + 2, 6));
                            i += 8;
                            continue;
                        }
                    }
                    // If not valid hex, just skip the marker
                    continue;
                }
                if (third == 0xA5) // colour end: remove
                {
                    i += 3;
                    continue;
                }
            }
            out.push_back(in[i++]);
        }
        return out;
    }

    // ---------------------------------------------------------------------------
    // varint helpers (mirroring encode_uvarint / encode_svarint from the python)
    // ---------------------------------------------------------------------------
    void putUvarint(std::vector<ui8>& out, ui32 value)
    {
        for (;;)
        {
            ui8 b = (ui8)(value & 0x7f);
            value >>= 7;
            if (value != 0)
                out.push_back((ui8)(b | 0x80));
            else
            {
                out.push_back(b);
                break;
            }
        }
    }

    void putSvarint(std::vector<ui8>& out, i32 value)
    {
        // zigzag(n) = (n << 1) ^ (n >> 31), then plain uvarint
        ui32 zigzag = ((ui32)value << 1) ^ (ui32)(value >> 31);
        putUvarint(out, zigzag);
    }

    void putUvarint64(std::vector<ui8>& out, ui64 value)
    {
        for (;;)
        {
            ui8 b = (ui8)(value & 0x7f);
            value >>= 7;
            if (value != 0)
                out.push_back((ui8)(b | 0x80));
            else
            {
                out.push_back(b);
                break;
            }
        }
    }

    void putSvarint64(std::vector<ui8>& out, i64 value)
    {
        ui64 zigzag = ((ui64)value << 1) ^ (ui64)(value >> 63);
        putUvarint64(out, zigzag);
    }

    void putFloat(std::vector<ui8>& out, float value)
    {
        ui8 bytes[sizeof(value)];
        std::memcpy(bytes, &value, sizeof(value));
        out.insert(out.end(), bytes, bytes + sizeof(value));
    }

    // Every string in this protocol is length * 2 (the client shifts the length
    // right by one bit when reading), followed by raw UTF-8 bytes.
    void putString(std::vector<ui8>& out, const std::string& text)
    {
        putUvarint(out, (ui32)text.size() * 2);
        out.insert(out.end(), text.begin(), text.end());
    }

    bool getUvarint(const ui8* data, size_t len, size_t& offset, ui32& value)
    {
        value = 0;
        int shift = 0;
        while (offset < len)
        {
            ui8 b = data[offset++];
            value |= (ui32)(b & 0x7f) << shift;
            if ((b & 0x80) == 0)
                return true;
            shift += 7;
            if (shift > 28)
                return false; // longer than 32 bits, malformed for this protocol
        }
        return false;
    }

    bool getSvarint(const ui8* data, size_t len, size_t& offset, i32& value)
    {
        ui32 zigzag;
        if (!getUvarint(data, len, offset, zigzag))
            return false;
        value = (i32)(zigzag >> 1) ^ -(i32)(zigzag & 1);
        return true;
    }

    bool getUvarint64(const ui8* data, size_t len, size_t& offset, ui64& value)
    {
        value = 0;
        int shift = 0;
        while (offset < len && shift < 64)
        {
            ui8 b = data[offset++];
            value |= (ui64)(b & 0x7f) << shift;
            if ((b & 0x80) == 0)
                return true;
            shift += 7;
        }
        return false;
    }

    // The 2018 Serializer stores every integral field (ui16, ui64, ...) zigzag.
    i64 unzigzag64(ui64 raw)
    {
        return (i64)(raw >> 1) ^ -(i64)(raw & 1);
    }

    bool getString(const ui8* data, size_t len, size_t& offset, std::string& value)
    {
        ui32 rawLen;
        if (!getUvarint(data, len, offset, rawLen))
            return false;
        ui32 stringLen = rawLen >> 1; // low bit is reserved, always 0 for lengths
        if (offset + stringLen > len)
            return false;
        value.assign((const char*)data + offset, stringLen);
        offset += stringLen;
        return true;
    }

    std::string hexDump(const ui8* data, size_t len)
    {
        if (!data || len == 0)
            return "(empty)";
        std::ostringstream out;
        for (size_t i = 0; i < len; ++i)
        {
            out << std::hex << std::setw(2) << std::setfill('0') << (int)data[i];
            if (i + 1 < len)
                out << ' ';
        }
        return out.str();
    }

    bool isPrintable(ui8 c)
    {
        return c >= 32 && c < 127;
    }

    std::string printablePrefix(const ui8* data, size_t len)
    {
        size_t end = 0;
        while (end < len && isPrintable(data[end]))
            ++end;
        return std::string((const char*)data, end);
    }

    // ---------------------------------------------------------------------------
    // ChatComponentString
    //   extra: uvarint list count (0 for plain chat)
    //   flag:  svarint
    //   text:  uvarint(len * 2) + UTF-8
    //   textB: uvarint(len * 2) + UTF-8
    // ---------------------------------------------------------------------------
    struct MobileChatComponent
    {
        ui32 extraCount = 0;
        i32 flag = 0;
        std::string text;
        std::string textB;
    };

    bool readChatComponent(const ui8* data, size_t len, size_t& offset, MobileChatComponent& chat)
    {
        if (!getUvarint(data, len, offset, chat.extraCount))
            return false;
        if (!getSvarint(data, len, offset, chat.flag))
            return false;
        if (!getString(data, len, offset, chat.text))
            return false;
        if (!getString(data, len, offset, chat.textB))
            return false;
        return true;
    }

    void writeChatComponent(std::vector<ui8>& out, const MobileChatComponent& chat)
    {
        putUvarint(out, (ui32)chat.extraCount * 2); // vector count (zigzag)
        putSvarint(out, chat.flag);
        putString(out, chat.text);
        putString(out, chat.textB);
    }

    // ---------------------------------------------------------------------------
    // Packet builders
    // ---------------------------------------------------------------------------

    // S2CPacketType1: entityId, spawn[x,y,z], playerNames, flag
    std::vector<ui8> buildLoginResponse(int entityId, const int spawn[3],
                                        const std::vector<std::string>& playerNames)
    {
        std::vector<ui8> out;
        out.push_back(ID_LOGIN);

        putSvarint(out, entityId);
        for (int i = 0; i < 3; ++i)
            putSvarint(out, spawn[i]);

        putUvarint(out, (ui32)playerNames.size() * 2); // vector count (zigzag)
        for (const std::string& name : playerNames)
            putString(out, name);

        putUvarint(out, 1); // flag
        return out;
    }

    // 2018 S2CPacketGameInfo (id 1): runtimeId, spawn, recipes, timeStopped,
    // sex, gameType, defaultIdle, coinMapping. Ints are zigzag varints.
    std::vector<ui8> buildGameInfo2018(int entityId, const int spawn[3],
                                       const std::string& gameType)
    {
        std::vector<ui8> out;
        out.push_back(ID_LOGIN); // GameInfo = 1 in the 2018 enum

        putSvarint(out, entityId);
        for (int i = 0; i < 3; ++i)
            putSvarint(out, spawn[i]);

        putUvarint(out, 0);          // recipes: empty vector (count * 2)
        putUvarint(out, 0);          // isTimeStopped = false
        putSvarint(out, 0);          // sex
        putString(out, gameType);    // m_gameType
        putSvarint(out, 0);          // m_defaultIdle
        putUvarint(out, 0);          // coinMapping: empty vector (count * 2)
        // Trailing zero padding: older mobile builds decode GameInfo into a
        // slightly different/larger field set. Extra trailing bytes are ignored
        // by the decoder, while missing fields cause a decode exception that
        // silently drops the packet (leaving the client on "User data checking").
        out.insert(out.end(), 128, 0);
        return out;
    }

    // 2018 S2CPacketUserAttr (id 54): entity id + appearance ids + skin colour.
    std::vector<ui8> buildUserAttr2018(const MobileProtocol::Peer& peer)
    {
        std::vector<ui8> out;
        out.push_back(0x36); // UserAttr = 54 in the 2018 enum

        putSvarint(out, peer.entityId);
        // faceId, hairId, topsId, pantsId, shoesId, glassesId, scarfId, wingId,
        // hatId, decoratehatId, armId, tailId, extrawingId, footHaloId,
        // backEffectId, crownId, bagId, headEffectId
        putSvarint(out, peer.faceId);
        putSvarint(out, peer.hairId);
        putSvarint(out, peer.topsId);
        putSvarint(out, peer.pantsId);
        putSvarint(out, peer.shoesId);
        putSvarint(out, peer.glassesId);
        putSvarint(out, peer.scarfId);
        putSvarint(out, peer.wingId);
        putSvarint(out, peer.hatId);
        putSvarint(out, peer.decorateHatId);
        putSvarint(out, peer.armId);
        putSvarint(out, peer.tailId);
        putSvarint(out, peer.extraWingId);
        putSvarint(out, peer.footHaloId);
        putSvarint(out, peer.backEffectId);
        putSvarint(out, peer.crownId);
        putSvarint(out, peer.bagId);
        putSvarint(out, peer.headEffectId);

        // skinColor (r, g, b, a), raw float32
        putFloat(out, peer.skinR);
        putFloat(out, peer.skinG);
        putFloat(out, peer.skinB);
        putFloat(out, peer.skinA);
        return out;
    }

    // 2018 S2CPacketChatString (id 27): chatType + ChatComponentString.
    std::vector<ui8> buildChat2018(int senderEntityId, const std::string& text,
                                  const std::string& senderName)
    {
        std::vector<ui8> out;
        out.push_back(0x1b); // ChatMessageString = 27
        putSvarint(out, 0);  // m_chatType
        putUvarint(out, 0);   // ChatComponentString siblings (empty list)
        putSvarint(out, senderEntityId); // sendId
        putString(out, text);            // msg
        putString(out, senderName);      // payerNickName
        return out;
    }

    // 2018 S2CPacketChatNotification (id 39): chatType + ChatComponentNotification.
    std::vector<ui8> buildNotification2018(i32 chatType, const std::string& message)
    {
        i32 type = 0;
        if (chatType == 1) type = 1; // TIMING_TOP
        else if (chatType == 2) type = 2; // TIMING_BOTTOM
        else if (chatType == 3) type = 3; // TIMING_CENTER

        std::vector<ui8> out;
        out.push_back(0x27); // ChatMessageNotification = 39
        putSvarint(out, chatType); // m_chatType
        putUvarint(out, 0);        // ChatComponentNotification siblings (empty list)
        putUvarint(out, (ui32)type); // Type (ui8 zigzag)
        putSvarint(out, 5);        // keepTime
        putString(out, message);   // msgContext
        return out;
    }

    // S2CPacketType12: creates EntityOtherPlayerMP on the client.
    // entityId, name, nameB, x*32, y*32, z*32, yaw, pitch, flag
    std::vector<ui8> buildPlayerSpawn(int entityId, const std::string& name,
                                      float x, float y, float z,
                                      float yaw, float pitch, ui8 flag)
    {
        std::vector<ui8> out;
        out.push_back(ID_PLAYER_SPAWN);

        putSvarint(out, entityId);
        putString(out, name);
        putString(out, ""); // second string, decoded but unused by the client
        putSvarint(out, (i32)std::lround(x * POS_SCALE));
        putSvarint(out, (i32)std::lround(y * POS_SCALE));
        putSvarint(out, (i32)std::lround(z * POS_SCALE));
        putSvarint(out, (i32)std::lround(yaw / ANGLE_SCALE));
        putSvarint(out, (i32)std::lround(pitch / ANGLE_SCALE));
        putUvarint(out, flag);
        return out;
    }

    // S2CPacketType8: moves an EntityOtherPlayerMP that already exists.
    std::vector<ui8> buildPositionUpdate(int entityId, float x, float y, float z,
                                         float yaw, float pitch)
    {
        std::vector<ui8> out;
        out.push_back(ID_POSITION_UPDATE);

        putSvarint(out, entityId);
        putSvarint(out, (i32)std::lround(x * POS_SCALE));
        putSvarint(out, (i32)std::lround(y * POS_SCALE));
        putSvarint(out, (i32)std::lround(z * POS_SCALE));
        putSvarint(out, (i32)std::lround(yaw / ANGLE_SCALE));
        putSvarint(out, (i32)std::lround(pitch / ANGLE_SCALE));
        return out;
    }

    // Block update / block break confirmation (mobile client pid 0x0b).
    std::vector<ui8> buildBlockUpdate(int x, int y, int z, int blockId, int blockData)
    {
        std::vector<ui8> out;
        out.push_back(ID_BLOCK_UPDATE);

        // S2CPacketUpdateBlocks serializes vector<S2CPacketUpdateBlockInfo>:
        // vector count (length * 2, same as other protocol vectors), then
        // i16 x, i16 y, i16 z, ui16 (meta << 12 | id) per entry.
        putUvarint(out, 2); // one entry (vector count is zigzag: 1 -> 2)
        putSvarint(out, x);
        putSvarint(out, y);
        putSvarint(out, z);
        // ui16 is integral-encoded by the 2018 Serializer with 16-bit zigzag:
        //   temp = (temp << 1) ^ (temp >> 15)
        // The high bit is the door "upper half" meta bit (meta 8), so skipping
        // the XOR made the upper door half decode with the wrong meta and it
        // rendered as a copy of the lower half.
        ui16 packed = (ui16)(((blockData & 0xF) << 12) | (blockId & 0xFFF));
        ui16 zigzag = (ui16)((packed << 1) ^ (packed >> 15));
        putUvarint(out, (ui32)zigzag);
        return out;
    }

    // ---------------------------------------------------------------------------
    // Player data persistence uses the local SQLite DB only. The old HTTP
    // (dbDataServer) client was dead code and is removed: saving no longer
    // needs a network service.
    // ---------------------------------------------------------------------------

} // namespace

MobileProtocol::MobileProtocol(Sender sender)
: m_send(std::move(sender))
{
}

void MobileProtocol::getSpawn(int& x, int& y, int& z) const
{
    Server* server = Server::Instance();
    if (server && server->m_cfg)
    {
        x = server->m_cfg->spawnPosX;
        y = server->m_cfg->spawnPosY;
        z = server->m_cfg->spawnPosZ;
        return;
    }

    // Fallback used by the standalone python responder (verified map spawn).
    x = 14;
    y = 63;
    z = 14;
}

void MobileProtocol::send(ui64 sid, const std::vector<ui8>& packet, bool ordered)
{
    if (!m_send || packet.empty())
        return;
    m_send(sid, packet.data(), packet.size(), ordered);
}

void MobileProtocol::onDisconnect(ui64 sid)
{
    // Persist the player's wallet and inventory before the session state is
    // dropped, so rejoining the server restores their progress.
    savePlayerData(sid);

    auto it = m_peers.find(sid);

    // If the player was driving a vehicle, remove it and tell everyone.
    if (it != m_peers.end() && it->second.vehicleId != 0)
    {
        auto vit = m_vehicles.find(it->second.vehicleId);
        if (vit != m_vehicles.end())
        {
            std::vector<ui8> despawn;
            despawn.push_back(0x0f); // RemoveEntity = 15
            putSvarint(despawn, vit->second.entityId);
            for (auto& entry : m_peers)
                if (entry.first != sid && entry.second.entityId != 0)
                    send(entry.first, despawn, true);
            m_vehicles.erase(vit);
        }
    }

    m_peers.erase(sid);
}

// Store the player's wallet + inventory in the local SQLite DB, keyed by the
// platform user id. Logs on success.
void MobileProtocol::savePlayerData(ui64 sid)
{
    auto it = m_peers.find(sid);
    // entityId == 0 means login did not finish; do not overwrite real data
    // with a half-initialised peer.
    if (it == m_peers.end() || it->second.entityId == 0 || it->second.platformUserId == 0)
        return;
    if (SqliteDB::getInstance()->setDBData(DB_GAME_TYPE,
                                          (long long)it->second.platformUserId,
                                          DB_SUBKEY_PLAYER_DATA,
                                          serializePlayerData(it->second)))
    {
        LogInfo("[MobileGame] saved player data for %llu: money=%lld diamonds=%lld",
                (unsigned long long)sid, (long long)it->second.money,
                (long long)it->second.diamonds);
    }
}

// Restore the player's wallet + inventory from the local SQLite DB. Returns
// true when saved data existed and was applied.
bool MobileProtocol::loadPlayerData(ui64 sid)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end() || it->second.platformUserId == 0)
        return false;
    bool found = false;
    std::string saved = SqliteDB::getInstance()->getDBData(DB_GAME_TYPE,
                                                           (long long)it->second.platformUserId,
                                                           DB_SUBKEY_PLAYER_DATA, found);
    if (!found)
        return false;
    return deserializePlayerData(saved, it->second);
}

void MobileProtocol::handlePacket(ui64 sid, const ui8* data, size_t len)
{
    if (!data || len == 0)
        return;

    const ui8 pid = data[0];
    const ui8* body = data + 1;
    const size_t bodyLen = len - 1;

    switch (pid)
    {
        case ID_LOGIN:
            // 2018+ clients send the engine-version check on the same id as the
            // legacy login, distinguished by length: a short body is the
            // version, the full login is much larger.
            if (bodyLen < 34)
                handleCheckCSVersion(sid, body, bodyLen);
            else
                handleLogin(sid, body, bodyLen);
            break;
        case 0x02: // 2018 C2S Login
            handleLogin2018(sid, body, bodyLen);
            break;
        case ID_POSITION:
            handlePosition(sid, body, bodyLen);
            break;
        case ID_CHAT:
            handleChat(sid, body, bodyLen);
            break;
        case ID_PLAYER_ACTION:
            handlePlayerAction(sid, body, bodyLen);
            break;
        case ID_ANIMATE:
            // Arm swing / animation; no server-side state needed.
            break;
        case 0x2c: // C2S SelectRole (DataPacket::SelectRole = 44)
            handleSelectRole(sid, body, bodyLen);
            break;
        case 0x04: // C2S ClientReady (id 4): world is fully loaded
            // Re-send the scripted blocks (doors) and the shop list now that the
            // client world exists. The cart button (toolbar) shows when
            // Shop::getGoods() is not empty.
            for (const ScriptedBlock& b : m_scriptedBlocks)
                send(sid, buildBlockUpdate(b.x, b.y, b.z, b.id, b.meta), true);
            sendShopTo(sid);
            sendInventoryTo(sid);
            // The toolbar hides the cash icon while the wallet currency is
            // negative. UpdateCurrency (73) sets it, so the icon shows on join.
            sendCurrency(sid);
            LogInfo("[MobileGame] client ready from %llu -> re-sent %zu blocks, shop+inventory+cash",
                    (unsigned long long)sid, m_scriptedBlocks.size());
            break;
        case ID_BLOCK_BREAK:
            handleBlockBreak(sid, body, bodyLen);
            break;
        case ID_BLOCK_ABORT:
            // Start/abort carry no block data; the actual break is confirmed
            // either by the coordinates in StartBreakBlock or on finish.
            break;
        case ID_BLOCK_FINISH:
            confirmBlockBreak(sid, m_peers[sid]);
            break;
        case ID_BLOCK_PLACE:
            handleBlockAction(sid, body, bodyLen);
            break;
        case 0x1a: // C2S ActivateBlock (door/button/lever) = 26
            handleActivateBlock(sid, body, bodyLen);
            break;
        case 0x1b: // C2S ExchangeItemStack = 27 (take/put item in a chest)
            handleExchangeItemStack(sid, body, bodyLen);
            break;
        case 0x31: // C2S GoNpcMerchant = 49 (yaw, x, y, z as float32)
        {
            if (bodyLen >= 16)
            {
                float v[4];
                std::memcpy(v, body, sizeof(v));
                const float px = v[1], py = v[2], pz = v[3];
                const MerchantSpawn* nearest = nullptr;
                float best = 1e9f;
                for (const MerchantSpawn& m : m_merchants)
                {
                    const float dx = m.x - px, dy = m.y - py, dz = m.z - pz;
                    const float d = dx * dx + dy * dy + dz * dz;
                    if (d < best) { best = d; nearest = &m; }
                }
                if (nearest)
                {
                    sendMerchantShopTo(sid, nearest->entityId, nearest->name);
                    LogInfo("[MobileGame] -> merchant shop %d on GoNpcMerchant from %llu",
                            nearest->entityId, (unsigned long long)sid);
                }
            }
            break;
        }
        case 0x26: // C2S BuyCommodity = 38
            handleBuyCommodity(sid, body, bodyLen, false);
            break;
        case 0x2a: // C2S BuyGoods = 42 (app shop)
            handleBuyGoods(sid, body, bodyLen);
            break;
        case 0x5e: // C2S GetCommodity = 94
            handleBuyCommodity(sid, body, bodyLen, true);
            break;
        case 0x55: // C2S NeedUpdateMerchantCommodities = 85
        {
            size_t off = 0;
            i32 merchantId = 0;
            getSvarint(body, bodyLen, off, merchantId);
            bool sent = false;
            for (const MerchantSpawn& m : m_merchants)
            {
                if (m.entityId == merchantId)
                {
                    sendMerchantShopTo(sid, m.entityId, m.name);
                    sent = true;
                    break;
                }
            }
            if (!sent)
                sendMerchantsTo(sid);
            LogInfo("[MobileGame] merchant commodities requested by %llu (id=%d)",
                    (unsigned long long)sid, merchantId);
            break;
        }
        case 0x20: // C2S SpawnVehicle = 32
            handleSpawnVehicle(sid, body, bodyLen);
            break;
        case 0x08: // C2S VehicleMovement = 8
            handleVehicleMovement(sid, body, bodyLen);
            break;
        case 0x27: // C2S TakeVehicle = 39
            handleTakeVehicle(sid, body, bodyLen);
            break;
        case 0x2d: // C2S BuyVehicle = 45
            handleBuyVehicle(sid, body, bodyLen);
            break;
        case 0x2e: // C2S LockVehicle = 46
            handleLockVehicle(sid, body, bodyLen);
            break;
        case 0x2f: // C2S VehicleAction = 47
            handleVehicleAction(sid, body, bodyLen);
            break;
        case 0x33: // C2S LeaveAircraft / LeaveVehicle = 51
            handleLeaveVehicle(sid, body, bodyLen);
            break;
        case 0x21: // C2S GunFireResult = 33 (shot fired / hit result)
            handleGunFire(sid, body, bodyLen);
            break;
        case 0x50: // C2S WatchRespawn = 80 (no server state needed)
        case 0x51: // C2S MovementInput = 81 (client-side movement only)
        case 0x52: // C2S SendJumpChanged = 82 (client-side jump only)
            break;
        case 0x53: // C2S SendPlayerRotation = 83 (head yaw + pitch)
            handlePlayerRotation(sid, body, bodyLen);
            break;
        case ID_PING_C2S: // 2018 C2S Ping (id 29)
        {
            size_t off = 0;
            i32 sendTime = 0;
            getSvarint(body, bodyLen, off, sendTime);
            std::vector<ui8> pong;
            pong.push_back(0x25); // S2C Ping = 37
            putSvarint(pong, sendTime);
            send(sid, pong, true);
            break;
        }
        default:
            LogInfo("[MobileGame] unhandled C2S 0x%02x from %llu (%zu bytes): %s",
                    (unsigned)pid, (unsigned long long)sid, len, hexDump(data, len).c_str());
            break;
    }
}

// ---------------------------------------------------------------------------
// Login
//   [marker '@'][32 byte openId][name length byte][name ascii][tail]
// ---------------------------------------------------------------------------
void MobileProtocol::handleLogin(ui64 sid, const ui8* body, size_t len)
{
    Peer& peer = m_peers[sid];

    // Layout needs at least marker + 32 byte openId + 1 length byte.
    if (len < 34)
    {
        LogInfo("[MobileGame] short login packet from %llu (%zu bytes): %s",
                (unsigned long long)sid, len, hexDump(body, len).c_str());
        return;
    }

    const ui8 marker = body[0];
    const std::string openId((const char*)body + 1, 32);
    const ui8 nameLen = body[33];
    const std::string name = printablePrefix(body + 34, len - 34);

    LogInfo("[MobileGame] login from %llu: openId=%s name=%s"
    " (marker=0x%02x nameLenByte=%u realNameLen=%zu)",
            (unsigned long long)sid, openId.c_str(), name.c_str(),
            (unsigned)marker, (unsigned)nameLen, name.size());

    if (nameLen != name.size())
    {
        LogWarn("[MobileGame] login name length byte (%u) does not match parsed name"
        " length (%zu) for %s", (unsigned)nameLen, name.size(), name.c_str());
    }

    completeLogin(sid, openId, name);
}

// 2018+ engine version check: the client sends its version as a zigzag varint
// and expects CheckCSVersionResult back. The check is bypassed (always success)
// and the client's own version is echoed, matching the C++ handler behaviour.
void MobileProtocol::handleCheckCSVersion(ui64 sid, const ui8* body, size_t len)
{
    // Any client that sends the engine-version check is a 2018+ client: it
    // uses the 2018 packet enum and the matching GameInfo/LoginResult layout.
    m_peers[sid].modern2018 = true;

    size_t offset = 0;
    i32 clientVersion = 0;
    if (!getSvarint(body, len, offset, clientVersion))
    {
        if (len >= 4)
            std::memcpy(&clientVersion, body, sizeof(clientVersion));
        else
        {
            LogWarn("[MobileGame] failed to parse version check from %llu (%zu bytes): %s",
                    (unsigned long long)sid, len, hexDump(body, len).c_str());
            return;
        }
    }

    LogInfo("[MobileGame] version check from %llu: clientVersion=%d accepted (bypass)",
            (unsigned long long)sid, clientVersion);

    // S2CPacketCheckCSVersionResult (2018 enum id 59): success + version.
    std::vector<ui8> result;
    result.push_back(0x3b);
    result.push_back(1); // success
    putSvarint(result, clientVersion);
    send(sid, result, true);

    LogInfo("[MobileGame] -> version check result to %llu (success, version=%d)",
            (unsigned long long)sid, clientVersion);
}

// 2018 C2S Login: gameToken and player name are length*2-prefixed strings
// (same encoding as the rest of the mobile protocol). The remaining fields are
// not needed to spawn; the platform id is derived from the token like the
// legacy mobile path does.
void MobileProtocol::handleLogin2018(ui64 sid, const ui8* body, size_t len)
{
    LogInfo("[MobileGame] 2018 login from %llu (%zu bytes): %s",
            (unsigned long long)sid, len, hexDump(body, len).c_str());

    size_t offset = 0;
    std::string token;
    std::string name;
    if (!getString(body, len, offset, token) || !getString(body, len, offset, name))
    {
        LogWarn("[MobileGame] failed to parse 2018 login from %llu", (unsigned long long)sid);
        return;
    }

    if (name.empty())
        name = "Player";

    // Remaining C2SPacketLogin fields (2018 layout):
    //   ui16 netVersion, ui64 platformUserId, ui64 gameTimestamp, String lang.
    // The old code ignored them and hashed the token into a 64-bit id, which
    // made AllPlayerTeamInfo userIds unrepresentable as the int32 the client
    // parses, so the team roster always came out empty.
    // Both fields are written by C2SPacketLogin through the 2018 Serializer,
    // which zigzag-encodes integral types. Reading them raw made the server use
    // 2000002 when the client's real id is 1000001, so ChangePlayerTeam never
    // matched the local player and every team door asked for a key.
    ui64 netVersionRaw = 0;
    ui64 platformRaw = 0;
    if (getUvarint64(body, len, offset, netVersionRaw) &&
        getUvarint64(body, len, offset, platformRaw))
    {
        ui32 netVersion = (ui32)unzigzag64(netVersionRaw);
        ui64 platformId = (ui64)unzigzag64(platformRaw);
        m_peers[sid].platformUserId = platformId;
        LogInfo("[MobileGame] 2018 login platformUserId=%llu netVersion=%u",
                (unsigned long long)platformId, netVersion);
    }

    LogInfo("[MobileGame] 2018 login parsed: tokenLen=%zu name=%s",
            token.size(), name.c_str());

    completeLogin(sid, token, name);
}

void MobileProtocol::completeLogin(ui64 sid, const std::string& openId, const std::string& name)
{
    Peer& peer = m_peers[sid];
    peer.openId = openId;
    peer.name = name.empty() ? "Player" : name;

    if (peer.entityId == 0)
        peer.entityId = m_nextEntityId++;

    // Prefer the platform id the client actually sent; only fall back to a
    // token hash for legacy logins that do not carry one.
    ui64 platformUserId = peer.platformUserId;
    if (platformUserId == 0)
    {
        platformUserId = 1469598103934665603ull;
        for (unsigned char c : openId)
        {
            platformUserId ^= c;
            platformUserId *= 1099511628211ull;
        }
    }

    // Save and load must use the same id. For legacy logins the id is the
    // hash computed above, so store it on the peer or the saved data is keyed
    // to 0 and is never found again.
    peer.platformUserId = platformUserId;

    // Load the player's persisted wallet + inventory (money, diamonds, golds,
    // item slots). New players get the starting diamond grant instead.
    if (loadPlayerData(sid))
    {
        LogInfo("[MobileGame] loaded player data for %llu: money=%lld diamonds=%lld",
                (unsigned long long)platformUserId, (long long)peer.money,
                (long long)peer.diamonds);
    }
    else
    {
        peer.diamonds = 999000000LL;
        peer.golds = 0LL;
        LogInfo("[MobileGame] new player %llu granted %lld diamonds",
                (unsigned long long)platformUserId, peer.diamonds);
    }

    std::vector<std::string> otherNames;
    for (const auto& entry : m_peers)
    {
        if (entry.first != sid && entry.second.entityId != 0)
            otherNames.push_back(entry.second.name);
    }

    if (peer.modern2018)
    {
        int spawn[3];
        getSpawn(spawn[0], spawn[1], spawn[2]);

        std::vector<ui8> gameInfo = buildGameInfo2018(
            peer.entityId, spawn, std::string(Server::Instance()->getGameType().c_str()));
        send(sid, gameInfo, true);
        LogInfo("[MobileGame] -> 2018 GameInfo to %llu (entityId=%d spawn=%d,%d,%d)",
                (unsigned long long)sid, peer.entityId, spawn[0], spawn[1], spawn[2]);

        // The client waits on the role data before it finishes loading.
        send(sid, buildUserAttr2018(peer), true);
        LogInfo("[MobileGame] -> 2018 UserAttr to %llu (entityId=%d)",
                (unsigned long long)sid, peer.entityId);

        // ClientPeer::sendLoginResult(true) in the 2018 server sends
        // S2CPacketLoginResult (id 0x24) with resultCode emSucc = 0, followed
        // by S2CPacketUserIn (id 0x22) broadcast to everyone including self.
        // The mobile loading screen waits for the success result, otherwise it
        // ends with "user data check failed".
        {
            std::vector<ui8> loginResult;
            loginResult.push_back(0x24);
            putSvarint(loginResult, 0); // PacketLoginResult::emSucc
            send(sid, loginResult, true);
            LogInfo("[MobileGame] -> LoginResult to %llu (id=36, success)",
                    (unsigned long long)sid);
        }
        {
            std::vector<ui8> userIn;
            userIn.push_back(0x22);
            putSvarint64(userIn, (i64)platformUserId);
            putString(userIn, peer.name);      // ui64 platformUserId + nickName
            putSvarint(userIn, 0);              // teamId
            putString(userIn, std::string());   // teamName
            putSvarint(userIn, 1);              // curPlayer
            putSvarint(userIn, 20);             // maxPlayer
            send(sid, userIn, true);
            LogInfo("[MobileGame] -> UserIn to %llu (name=%s)",
                    (unsigned long long)sid, peer.name.c_str());
        }

        // SyncWorldTime (id 38): i64 world time = 0. Sent by the 2018 server
        // right after GameInfo; some clients wait for it before finishing.
        {
            std::vector<ui8> syncTime;
            syncTime.push_back(0x26);
            syncTime.insert(syncTime.end(), 8, 0);
            send(sid, syncTime, true);
            LogInfo("[MobileGame] -> SyncWorldTime to %llu (id=38)",
                    (unsigned long long)sid);
        }
    }
    else
    {
        sendLoginResponse(sid, peer, otherNames);
    }

    // NOTE: the 2018 server sends InitMoney from the rebirth/loadUserMoney
    // completion, not during the initial login. Sending it here desyncs the
    // client and crashes it on join, so it is deferred until the player is
    // actually spawned and the wallet request has returned.

    // Tell the players that were already connected about the newcomer, and
    // tell the newcomer about everyone that was already connected.
    broadcastNewPlayer(sid, peer);
    notifyNewPeerOfExistingPlayers(sid);

    // The old BCubes HTTP grant was removed: it used libcurl from a detached
    // thread and crashed the server on every login. Money now comes only from
    // the InitMoney packet below, which is what the client uses.

    // Register the player with the Lua game layer as well, otherwise scripts
    // never see them and none of their messages/timers target this session.
    C2SInitPacketHandles::handleMobileLogin(sid, String(peer.name.c_str()), platformUserId);

    // Replay scripted world content (doors and other blocks set by Lua) only
    // after the game layer has spawned the entity; sending it earlier makes
    // the mobile client touch an uninitialized world and crash.
    for (const ScriptedBlock& b : m_scriptedBlocks)
        send(sid, buildBlockUpdate(b.x, b.y, b.z, b.id, b.meta), true);
    if (!m_scriptedBlocks.empty())
        LogInfo("[MobileGame] -> replayed %zu blocks to %llu", m_scriptedBlocks.size(), (unsigned long long)sid);
    sendMerchantsTo(sid);
    sendEntitiesTo(sid);
    // The client shows its shop button only after it receives UpdateShop.
    sendShopTo(sid);

    // Doors and shop are re-sent from the ClientReady (0x04) handler once the
    // client says its world is loaded. A detached timer thread used to do this,
    // but it called send() concurrently with the network thread and crashed the
    // server, so the replay now runs on the normal packet path.

    // InitMoney (id 69): grant 999,000,000 diamonds (BCubes) to the joining
    // player, matching the 2018 server's loadUserMoney() result. The client
    // usually has no wallet yet here, so it is sent again on ClientReady.
    sendInitMoney(sid);
}

void MobileProtocol::sendInitMoney(ui64 sid)
{
    auto it = m_peers.find(sid);
    long long d = 0, g = 0;
    if (it != m_peers.end())
    {
        d = it->second.diamonds;
        g = it->second.golds;
    }
    std::vector<ui8> money;
    money.push_back(69);
    putSvarint64(money, d >= 0 ? d : 0);
    putSvarint64(money, g >= 0 ? g : 0);
    send(sid, money, true);
    LogInfo("[MobileGame] -> InitMoney diamonds=%lld golds=%lld to %llu",
            (long long)d, (long long)g, (unsigned long long)sid);
}

void MobileProtocol::sendDiamonds(ui64 sid)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
        return;
    // Re-send InitMoney (id 69) with the live diamond/gcube balance so the
    // client wallet updates after a purchase.
    std::vector<ui8> pkt;
    pkt.push_back(69);
    putSvarint64(pkt, it->second.diamonds >= 0 ? it->second.diamonds : 0);
    putSvarint64(pkt, it->second.golds >= 0 ? it->second.golds : 0);
    send(sid, pkt, true);
    LogInfo("[MobileGame] -> diamonds=%lld golds=%lld to %llu",
            (long long)it->second.diamonds, (long long)it->second.golds,
            (unsigned long long)sid);
}

void MobileProtocol::sendLoginResponse(ui64 sid, Peer& peer,
                                       const std::vector<std::string>& playerNames)
{
    int spawn[3];
    getSpawn(spawn[0], spawn[1], spawn[2]);

    std::vector<ui8> login = buildLoginResponse(peer.entityId, spawn, playerNames);
    send(sid, login, true);
    LogInfo("[MobileGame] -> login response to %llu (entityId=%d spawn=%d,%d,%d players=%zu)",
            (unsigned long long)sid, peer.entityId, spawn[0], spawn[1], spawn[2],
            playerNames.size());

    // S2CPacketType34: LoginSuccEvent, a single raw int32 (0 = success).
    // The python responder writes it little endian, not as a varint.
    std::vector<ui8> loginSucc;
    loginSucc.push_back(ID_LOGIN_SUCC);
    loginSucc.push_back(0);
    loginSucc.push_back(0);
    loginSucc.push_back(0);
    loginSucc.push_back(0);
    send(sid, loginSucc, true);
    LogInfo("[MobileGame] -> LoginSuccEvent to %llu", (unsigned long long)sid);
}

void MobileProtocol::broadcastNewPlayer(ui64 newSid, Peer& newPeer)
{
    int spawn[3];
    getSpawn(spawn[0], spawn[1], spawn[2]);

    const int x = newPeer.hasPosition ? (int)std::lround(newPeer.x) : spawn[0];
    const int y = newPeer.hasPosition ? (int)std::lround(newPeer.y) : spawn[1];
    const int z = newPeer.hasPosition ? (int)std::lround(newPeer.z) : spawn[2];
    const float yaw = newPeer.hasPosition ? newPeer.yaw : 0.f;
    const float pitch = newPeer.hasPosition ? newPeer.pitch : 0.f;

    for (auto& entry : m_peers)
    {
        if (entry.first == newSid || entry.second.entityId == 0)
            continue;

        std::vector<ui8> packet = buildPlayerSpawn(
            newPeer.entityId, newPeer.name,
            (float)x, (float)y, (float)z, yaw, pitch, 1);
        send(entry.first, packet, true);
        newPeer.introducedTo.insert(entry.first);

        LogInfo("[MobileGame] -> spawn of %s (entityId=%d) to %llu",
                newPeer.name.c_str(), newPeer.entityId,
                (unsigned long long)entry.first);
    }
}

void MobileProtocol::notifyNewPeerOfExistingPlayers(ui64 newSid)
{
    int spawn[3];
    getSpawn(spawn[0], spawn[1], spawn[2]);

    for (auto& entry : m_peers)
    {
        Peer& other = entry.second;
        if (entry.first == newSid || other.entityId == 0)
            continue;

        const int x = other.hasPosition ? (int)std::lround(other.x) : spawn[0];
        const int y = other.hasPosition ? (int)std::lround(other.y) : spawn[1];
        const int z = other.hasPosition ? (int)std::lround(other.z) : spawn[2];
        const float yaw = other.hasPosition ? other.yaw : 0.f;
        const float pitch = other.hasPosition ? other.pitch : 0.f;

        std::vector<ui8> packet = buildPlayerSpawn(
            other.entityId, other.name,
            (float)x, (float)y, (float)z, yaw, pitch, 1);
        send(newSid, packet, true);
        other.introducedTo.insert(newSid);

        LogInfo("[MobileGame] -> existing player %s (entityId=%d) to %llu",
                other.name.c_str(), other.entityId, (unsigned long long)newSid);
    }
}

// ---------------------------------------------------------------------------
// Position / rotation
//   [unknown 0x00][x][y][z][yaw][pitch] as little endian float32
// ---------------------------------------------------------------------------
void MobileProtocol::handlePosition(ui64 sid, const ui8* body, size_t len)
{
    // body[0] is the unidentified 0x00 byte that follows the pid, then 5 floats.
    if (len < 21)
    {
        LogInfo("[MobileGame] short position packet from %llu (%zu bytes)",
                (unsigned long long)sid, len);
        return;
    }

    float values[5];
    std::memcpy(values, body + 1, sizeof(values));
    const float x = values[0];
    const float y = values[1];
    const float z = values[2];
    const float yaw = values[3];
    const float pitch = values[4];

    Peer& peer = m_peers[sid];

    // First movement packet means the client is inside the world and its shop
    // object exists. Send the shop list now, so the toolbar shop button shows.
    if (!peer.shopSent && peer.entityId != 0)
    {
        peer.shopSent = true;
        sendShopTo(sid);
        LogInfo("[MobileGame] -> shop sent on first movement to %llu",
                (unsigned long long)sid);
    }

    // The client sometimes emits x=y=z=0 in the middle of valid movement.
    // Storing that would teleport the player to the world origin for everyone.
    if (x == 0.f && y == 0.f && z == 0.f)
        return;

    peer.x = x;
    peer.y = y;
    peer.z = z;
    peer.yaw = yaw;
    peer.pitch = pitch;
    peer.hasPosition = true;

    if (peer.entityId == 0)
        return; // not logged in yet

        // First time another peer sees this player, send S2CPacket<12> (create
        // entity). Later updates use S2CPacket<8> (move entity) to avoid spawning
        // duplicate ghost players.
        for (auto& entry : m_peers)
        {
            if (entry.first == sid || entry.second.entityId == 0)
                continue;
            if (peer.introducedTo.count(entry.first) != 0)
                continue;

            std::vector<ui8> spawnPacket = buildPlayerSpawn(
                peer.entityId, peer.name, x, y, z, yaw, pitch, 1);
            send(entry.first, spawnPacket, true);
            peer.introducedTo.insert(entry.first);
        }

        broadcastPositionUpdate(sid, peer);
}

void MobileProtocol::broadcastPositionUpdate(ui64 movingSid, Peer& movingPeer)
{
    if (movingPeer.entityId == 0 || !movingPeer.hasPosition)
        return;

    std::vector<ui8> packet = buildPositionUpdate(
        movingPeer.entityId,
        movingPeer.x, movingPeer.y, movingPeer.z,
        movingPeer.yaw, movingPeer.pitch);

    for (auto& entry : m_peers)
    {
        if (entry.first == movingSid || entry.second.entityId == 0)
            continue;
        if (movingPeer.introducedTo.count(entry.first) == 0)
            continue; // no spawn packet sent to this peer yet
            send(entry.first, packet, true);
    }
}

// ---------------------------------------------------------------------------
// Chat: [i32 leading id][ChatComponentString]
// ---------------------------------------------------------------------------
void MobileProtocol::handleChat(ui64 sid, const ui8* body, size_t len)
{
    size_t offset = 0;
    i32 leadingInt = 0;
    MobileChatComponent chat;

    if (!getSvarint(body, len, offset, leadingInt) ||
        !readChatComponent(body, len, offset, chat))
    {
        LogWarn("[MobileGame] failed to parse chat from %llu (%zu bytes): %s",
                (unsigned long long)sid, len, hexDump(body, len).c_str());
        return;
    }

    Peer& peer = m_peers[sid];
    const int senderEntityId = peer.entityId != 0 ? peer.entityId : 1;

    LogInfo("[MobileGame] chat from %s: \"%s\" (leading=%d flag=%d textB=\"%s\")",
            peer.name.c_str(), chat.text.c_str(), leadingInt, chat.flag,
            chat.textB.c_str());

    MobileChatComponent outChat;
    outChat.extraCount = 0;
    // In ChatComponentString the second int is sendId (the speaking entity).
    outChat.flag = senderEntityId;
    outChat.text = chat.text;
    // The client builds "<%s> %s" with textB as the name when the sender entity
    // is not found in its player list.
    outChat.textB = peer.name;

    std::vector<ui8> packet;
    packet.push_back(ID_CHAT_S2C);
    putSvarint(packet, 1); // S2CPacketChatString.m_chatType (normal chat)
    writeChatComponent(packet, outChat);

    std::vector<ui8> packet2018 = buildChat2018(senderEntityId, chat.text, peer.name);

    for (auto& entry : m_peers)
    {
        if (entry.second.entityId == 0)
            continue;
        if (entry.second.modern2018)
            send(entry.first, packet2018, true);
        else
            send(entry.first, packet, true);
    }

    LogInfo("[MobileGame] -> chat \"%s\" relayed to %zu peer(s)",
            chat.text.c_str(), m_peers.size());
}

// ---------------------------------------------------------------------------
// System chat relay to all mobile peers
// ---------------------------------------------------------------------------
void MobileProtocol::sendChatRelay(const std::string& senderName, const std::string& message)
{
    MobileChatComponent outChat;
    outChat.extraCount = 0;
    outChat.flag = 0;
    outChat.text = convertColorMarkers(message);  // Convert color markers for client GUI
    // Empty sender = server message: leave the name empty so the client does
    // not prefix it with "<SERVER>".
    outChat.textB = senderName;
    outChat.flag = 0; // sendId = 0 for server/system messages

    std::vector<ui8> packet;
    packet.push_back(ID_CHAT_S2C);
    putSvarint(packet, 1);
    writeChatComponent(packet, outChat);

    std::vector<ui8> packet2018 = buildChat2018(0, outChat.text, senderName);

    for (auto& entry : m_peers)
    {
        if (entry.second.entityId == 0)
            continue;
        if (entry.second.modern2018)
            send(entry.first, packet2018, true);
        else
            send(entry.first, packet, true);
    }

    LogInfo("[MobileGame] -> chat relay \"%s\" from %s to %zu peer(s)",
            message.c_str(), senderName.c_str(), m_peers.size());
}

bool MobileProtocol::hasPeer(ui64 sid) const
{
    auto it = m_peers.find(sid);
    return it != m_peers.end() && it->second.entityId != 0;
}

void MobileProtocol::sendChatRelayTo(ui64 sid, const std::string& senderName, const std::string& message)
{
    if (!hasPeer(sid))
        return;
    MobileChatComponent outChat;
    outChat.extraCount = 0;
    outChat.flag = 0;
    outChat.text = convertColorMarkers(message);  // Convert color markers for client GUI
    // Empty sender = server message: leave the name empty so the client does
    // not prefix it with "<SERVER>".
    outChat.textB = senderName;
    outChat.flag = 0;

    if (m_peers[sid].modern2018)
    {
        std::vector<ui8> packet2018 = buildChat2018(0, outChat.text, senderName);
        send(sid, packet2018, true);
    }
    else
    {
        std::vector<ui8> packet;
        packet.push_back(ID_CHAT_S2C);
        putSvarint(packet, 1);
        writeChatComponent(packet, outChat);
        send(sid, packet, true);
    }

    LogInfo("[MobileGame] -> chat relay \"%s\" from %s to %llu",
            message.c_str(), senderName.c_str(), (unsigned long long)sid);
}

// ---------------------------------------------------------------------------
// System notification to mobile clients
//   chatType: 0 = chat message (shown in chat),
//           1 = top notification, 2 = bottom notification,
//           3 = center notification.
//   These appear in the GUI notification area, not in the chat.
// ---------------------------------------------------------------------------
void MobileProtocol::sendSystemNotification(ui64 sid, i32 chatType, const std::string& message)
{
    if (!hasPeer(sid))
        return;

    // Find the peer name for logging (or use empty string)
    const std::string& peerNameStr = m_peers[sid].name;

    // The mobile client's ChatComponentNotification format (pid 0x25) is:
    //   chatType (i32 zigzag varint)  -- m_chatType
    //   siblings count (uvarint, count*2) -- 0 for empty
    //   type (u8 * 2, uvarint)         -- TIMING_TOP/BOTTOM/CENTER
    //   keepTime (i32 zigzag varint)
    //   msgContext (string, len*2 + bytes)
    if (m_peers[sid].modern2018)
    {
        std::vector<ui8> packet2018 = buildNotification2018(chatType, message);
        send(sid, packet2018, true);
    }
    else
    {
        std::vector<ui8> packet;
        packet.push_back(ID_CHAT_NOTIFICATION);
        putSvarint(packet, chatType);  // m_chatType (0 = chat, but we use 1/2/3)
        putUvarint(packet, 0);          // siblings count (0)
        // ChatComponentNotification::Type: NATURE=0, TIMING_TOP=1,
        // TIMING_BOTTOM=2, TIMING_CENTER=3. Pass it through unchanged.
        putUvarint(packet, (ui32)chatType);
        putSvarint(packet, 5);          // keepTime (5 seconds)
        putString(packet, message);     // msgContext
        send(sid, packet, true);
    }

    LogInfo("[MobileGame] -> system notification chatType=%d to %s: %s",
            chatType, peerNameStr.c_str(), message.c_str());
}

void MobileProtocol::sendSystemNotificationToAll(i32 chatType, const std::string& message)
{
    for (auto& entry : m_peers)
    {
        if (entry.second.entityId == 0)
            continue;
        sendSystemNotification(entry.first, chatType, message);
    }
}

void MobileProtocol::sendSelectRoleData(ui64 sid, const std::string& result)
{
    // S2C SelectRoleData = 74. Mobile string encoding: uvarint(length*2) + bytes.
    std::vector<ui8> pkt;
    pkt.push_back(74);
    putString(pkt, result);
    send(sid, pkt, true);
    LogInfo("[MobileGame] -> SelectRoleData to %llu", (unsigned long long)sid);
}

void MobileProtocol::teleportPlayer(ui64 sid, float x, float y, float z, float yaw, float pitch)
{
    if (m_peers.find(sid) == m_peers.end())
        return;
    Peer& peer = m_peers[sid];
    peer.x = x; peer.y = y; peer.z = z;
    peer.yaw = yaw; peer.pitch = pitch;

    // Don't push a position update to a client that hasn't spawned/moved yet:
    // sending 0x08 before the entity exists on the client freezes it. The spawn
    // position is already delivered via the GameInfo packet.
    if (!peer.hasPosition)
    {
        LogInfo("[MobileGame] -> teleport deferred for %llu (%.1f,%.1f,%.1f) (client not ready)",
                (unsigned long long)sid, x, y, z);
        return;
    }

    // Self teleport: S2CPacketEntityPlayerTeleport (id 138). Unlike the
    // EntityTeleport (id 8) used for other entities, this carries absolute
    // float32 coordinates and is what moves the local player. Sending id 8
    // with scaled varints here desyncs the client and freezes it.
    {
        std::vector<ui8> pkt;
        pkt.push_back(0x8a); // 138
        putSvarint(pkt, peer.entityId != 0 ? peer.entityId : 1);
        auto putFloat = [&pkt](float v) {
            ui8 bytes[sizeof(float)];
            std::memcpy(bytes, &v, sizeof(float));
            pkt.insert(pkt.end(), bytes, bytes + sizeof(float));
        };
        putFloat(x);
        putFloat(y);
        putFloat(z);
        send(sid, pkt, true);
    }

    // Let the other players see the teleport too (EntityTeleport id 8).
    {
        std::vector<ui8> pkt;
        pkt.push_back(0x08);
        putSvarint(pkt, peer.entityId != 0 ? peer.entityId : 1);
        putSvarint(pkt, (i32)std::lround(x * 32.0f));
        putSvarint(pkt, (i32)std::lround(y * 32.0f));
        putSvarint(pkt, (i32)std::lround(z * 32.0f));
        putSvarint(pkt, (i32)std::lround(yaw / 1.40625f));
        putSvarint(pkt, (i32)std::lround(pitch / 1.40625f));
        for (auto& entry : m_peers)
        {
            if (entry.first == sid || entry.second.entityId == 0)
                continue;
            send(entry.first, pkt, true);
        }
    }

    LogInfo("[MobileGame] -> teleport to %llu (%.1f,%.1f,%.1f) [EntityPlayerTeleport]", (unsigned long long)sid, x, y, z);
}

void MobileProtocol::sendTeamInfo(const std::string& json)
{
    std::vector<ui8> packet;
    packet.push_back(0x3d); // S2CPacketAllPlayerTeamInfo = 61
    putString(packet, json);
    for (auto& entry : m_peers)
    {
        if (entry.second.entityId == 0)
            continue;
        send(entry.first, packet, true);
    }
    LogInfo("[MobileGame] -> team info (%s) to %zu peer(s)", json.c_str(), m_peers.size());
}

void MobileProtocol::addScriptedBlock(int x, int y, int z, int id, int meta)
{
    // Keep one entry per position. Lua calls setBlock again when it updates a
    // block (for example the second half of a door), and storing a second copy
    // would replay both the old and the new metadata to joining players.
    ScriptedBlock* existing = nullptr;
    for (ScriptedBlock& b : m_scriptedBlocks)
    {
        if (b.x == x && b.y == y && b.z == z)
        {
            existing = &b;
            break;
        }
    }

    if (existing)
    {
        existing->id = id;
        existing->meta = meta;
    }
    else if (id != 0)
    {
        m_scriptedBlocks.push_back({ x, y, z, id, meta });
    }

    // Air removes the entry, so a broken block does not come back when the
    // player rejoins or the block list is replayed.
    if (id == 0)
    {
        for (size_t i = 0; i < m_scriptedBlocks.size(); ++i)
        {
            const ScriptedBlock& b = m_scriptedBlocks[i];
            if (b.x == x && b.y == y && b.z == z)
            {
                m_scriptedBlocks.erase(m_scriptedBlocks.begin() + i);
                break;
            }
        }
    }

    LogInfo("[MobileGame] scripted block (%d,%d,%d) id=%d meta=%d (total=%zu)",
            x, y, z, id, meta, m_scriptedBlocks.size());

    std::vector<ui8> packet = buildBlockUpdate(x, y, z, id, meta);
    for (auto& entry : m_peers)
    {
        if (entry.second.entityId == 0)
            continue;
        send(entry.first, packet, true);
    }
}

// S2CEntitySpawnCommonPacket (S2CPacketType::SpawnVehicle, id 11).
// The client's serializer stores the two vectors as std::array<real32,3>, so
// every vector element is a raw 4-byte float, not a scaled integer. The old
// code wrote x*32 as zigzag varints, so the client read garbage and no entity
// (merchant, monster, NPC) ever appeared.
std::vector<ui8> MobileProtocol::buildSpawnCommon(int entityId, int type, float x, float y,
                                                  float z, float yaw, int param) const
{
    std::vector<ui8> pkt;
    pkt.push_back(0x0b);

    putSvarint(pkt, entityId);       // m_entityID
    putSvarint(pkt, 0);              // m_itemID
    putSvarint(pkt, 0);              // m_itemDamage

    putFloat(pkt, x);                // m_pos
    putFloat(pkt, y);
    putFloat(pkt, z);

    putFloat(pkt, 0.f);              // m_motion
    putFloat(pkt, 0.f);
    putFloat(pkt, 0.f);

    putFloat(pkt, 0.f);              // m_pitch
    putFloat(pkt, yaw);              // m_yaw

    putSvarint(pkt, 0);              // m_count
    putSvarint(pkt, type);           // m_type (ENTITY_CREATE_TYPE_*)
    putSvarint(pkt, param);          // m_throwerID (creature id / vehicle id)
    putUvarint(pkt, 0);              // m_enchanted
    putUvarint(pkt, 0);              // m_onFire
    putSvarint(pkt, 0);              // potionId
    putSvarint(pkt, 0);              // amplifier
    putSvarint(pkt, 0);              // duration
    putUvarint(pkt, 0);              // isAmbient
    putUvarint(pkt, 0);              // isSplashPotion
    putUvarint(pkt, 0);              // isPotionDurationMax
    return pkt;
}

int MobileProtocol::addMerchant(float x, float y, float z, float yaw, const std::string& name)
{
    MerchantSpawn m;
    m.entityId = m_nextNpcEntityId++;
    m.x = x; m.y = y; m.z = z; m.yaw = yaw; m.name = name;
    m_merchants.push_back(m);

    // ENTITY_CREATE_TYPE_MERCHANT = 11.
    std::vector<ui8> pkt = buildSpawnCommon(m.entityId, 11, x, y, z, yaw, 0);
    for (auto& entry : m_peers)
    {
        if (entry.second.entityId == 0)
            continue;
        send(entry.first, pkt, true);
    }
    LogInfo("[MobileGame] -> merchant npc %d at (%.1f,%.1f,%.1f) to %zu peer(s)",
            m.entityId, x, y, z, m_peers.size());

    for (auto& entry : m_peers)
    {
        if (entry.second.entityId == 0)
            continue;
        sendMerchantShopTo(entry.first, m.entityId, m.name);
    }
    return m.entityId;
}

void MobileProtocol::sendMerchantsTo(ui64 sid)
{
    for (const MerchantSpawn& m : m_merchants)
    {
        send(sid, buildSpawnCommon(m.entityId, 11, m.x, m.y, m.z, m.yaw, 0), true);
        sendMerchantShopTo(sid, m.entityId, m.name);
    }
    if (!m_merchants.empty())
        LogInfo("[MobileGame] -> replayed %zu merchants to %llu", m_merchants.size(), (unsigned long long)sid);
}

int MobileProtocol::addEntity(int type, float x, float y, float z, float yaw, int param, const std::string& name)
{
    EntitySpawn e;
    e.entityId = m_nextNpcEntityId++;
    e.type = type;
    e.param = param;
    e.x = x; e.y = y; e.z = z; e.yaw = yaw;
    e.name = name;
    m_entities.push_back(e);

    std::vector<ui8> pkt = buildSpawnCommon(e.entityId, type, x, y, z, yaw, param);
    for (auto& entry : m_peers)
    {
        if (entry.second.entityId == 0)
            continue;
        send(entry.first, pkt, true);
    }

    LogInfo("[MobileGame] -> entity %d type=%d param=%d at (%.1f,%.1f,%.1f) to %zu peer(s)",
            e.entityId, type, param, x, y, z, m_peers.size());
    return e.entityId;
}

void MobileProtocol::sendEntitiesTo(ui64 sid)
{
    for (const EntitySpawn& e : m_entities)
        send(sid, buildSpawnCommon(e.entityId, e.type, e.x, e.y, e.z, e.yaw, e.param), true);
    if (!m_entities.empty())
        LogInfo("[MobileGame] -> replayed %zu entities to %llu", m_entities.size(), (unsigned long long)sid);
}

// S2CPacketPlayerInventory (id 26): vector<ItemStackInfo>.
// Phone ItemStackInfo: u8 valid, i32 id, size, damage, curClipBullet,
// totalBullet, index, vector<EnchantmentInfo>.
void MobileProtocol::sendInventoryTo(ui64 sid)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
        return;
    Peer& peer = it->second;

    std::vector<ui8> pkt;
    pkt.push_back(26); // PlayerInventory
    putUvarint(pkt, 36u * 2); // vector count (zigzag)
    for (int slot = 0; slot < 36; ++slot)
    {
        const bool valid = peer.invItem[slot] != 0 && peer.invCount[slot] > 0;
        // The MOBILE ItemStackInfo is shorter than the desktop one: valid(u8),
        // id, size, damage, curClipBullet, totalBullet, index, enchantments.
        // (There is no maxDamage/needAdjustStackIndex on the phone build.)
        putUvarint(pkt, valid ? 2u : 0u); // valid (zigzag: true -> 2)
        putSvarint(pkt, peer.invItem[slot]); // id
        putSvarint(pkt, peer.invCount[slot]); // size
        putSvarint(pkt, 0); // damage
        putSvarint(pkt, peer.invClip[slot]); // curClipBullet
        putSvarint(pkt, peer.invTotal[slot]); // totalBullet
        putSvarint(pkt, slot); // index
        putUvarint(pkt, 0); // enchantments count
    }
    send(sid, pkt, true);
}

bool MobileProtocol::giveItem(Peer& peer, int itemId, int count)
{
    if (itemId == 0 || count <= 0)
    {
        LogWarn("[MobileGame] giveItem: invalid itemId=%d count=%d", itemId, count);
        return false;
    }
    // Stack onto an existing stack of the same item.
    for (int slot = 0; slot < 36; ++slot)
        if (peer.invItem[slot] == itemId && peer.invCount[slot] > 0)
        {
            peer.invCount[slot] += count;
            peer.invClip[slot] = 0;
            peer.invTotal[slot] = 0;
            LogInfo("[MobileGame] giveItem: stacked itemId=%d count=%d on slot %d",
                    itemId, count, slot);
            return true;
        }
    // Find a free slot: itemId == 0 OR count <= 0 (a stale/empty slot).
    int fullSlots = 0;
    for (int slot = 0; slot < 36; ++slot)
    {
        if (peer.invItem[slot] == 0 || peer.invCount[slot] <= 0)
        {
            peer.invItem[slot] = itemId;
            peer.invCount[slot] = count;
            peer.invClip[slot] = 0;
            peer.invTotal[slot] = 0;
            LogInfo("[MobileGame] giveItem: put itemId=%d count=%d in free slot %d",
                    itemId, count, slot);
            return true;
        }
        ++fullSlots;
    }
    LogWarn("[MobileGame] giveItem: inventory FULL (%d slots used), cannot add itemId=%d count=%d",
            fullSlots, itemId, count);
    return false;
}

void MobileProtocol::giveItemTo(ui64 sid, int itemId, int count)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
    {
        LogWarn("[MobileGame] giveItemTo: no peer for sid=%llu", (unsigned long long)sid);
        return;
    }
    LogInfo("[MobileGame] giveItemTo sid=%llu itemId=%d count=%d",
            (unsigned long long)sid, itemId, count);
    giveItem(it->second, itemId, count);
}

void MobileProtocol::giveGunItemTo(ui64 sid, int itemId, int count, int clipBullet)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
    {
        LogWarn("[MobileGame] giveGunItemTo: no peer for sid=%llu", (unsigned long long)sid);
        return;
    }
    Peer& peer = it->second;
    int total = clipBullet;
    auto mit = m_gunMaxBullet.find(itemId);
    if (mit != m_gunMaxBullet.end() && mit->second > 0)
        total = mit->second;
    if (total <= 0) total = clipBullet > 0 ? clipBullet : 1;
    int clip = clipBullet > 0 ? clipBullet : total;
    if (clip > total) clip = total;

    LogInfo("[MobileGame] giveGunItemTo sid=%llu itemId=%d count=%d clip=%d total=%d",
            (unsigned long long)sid, itemId, count, clip, total);

    for (int slot = 0; slot < 36; ++slot)
        if (peer.invItem[slot] == itemId)
        {
            peer.invCount[slot] += count;
            peer.invClip[slot] = clip;
            peer.invTotal[slot] = total;
            return;
        }
    for (int slot = 0; slot < 36; ++slot)
        if (peer.invItem[slot] == 0)
        {
            peer.invItem[slot] = itemId;
            peer.invCount[slot] = count > 0 ? count : 1;
            peer.invClip[slot] = clip;
            peer.invTotal[slot] = total;
            return;
        }
}

void MobileProtocol::clearInventory(ui64 sid)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end()) return;
    Peer& peer = it->second;
    for (int slot = 0; slot < 36; ++slot)
    {
        peer.invItem[slot] = 0;
        peer.invCount[slot] = 0;
        peer.invClip[slot] = 0;
        peer.invTotal[slot] = 0;
    }
}

void MobileProtocol::setGunMaxBullet(int gunId, int maxBullet)
{
    if (gunId == 0) return;
    m_gunMaxBullet[gunId] = maxBullet;
}

void MobileProtocol::setBulletCapacity(int bulletId, int capacity)
{
    if (bulletId == 0) return;
    m_bulletCapacity[bulletId] = capacity;
}

bool MobileProtocol::hasInventoryItems(ui64 sid)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
        return false;
    for (int slot = 0; slot < 36; ++slot)
        if (it->second.invItem[slot] != 0 && it->second.invCount[slot] > 0)
            return true;
    return false;
}

void MobileProtocol::handleBuyCommodity(ui64 sid, const ui8* body, size_t bodyLen, bool freeCommodity)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end() || bodyLen == 0)
        return;
    Peer& peer = it->second;

    size_t off = 0;
    i32 merchantId = 0, groupIndex = 0, commodityIndex = 0, commodityId = 0;
    if (!getSvarint(body, bodyLen, off, merchantId) ||
        !getSvarint(body, bodyLen, off, groupIndex) ||
        !getSvarint(body, bodyLen, off, commodityIndex) ||
        !getSvarint(body, bodyLen, off, commodityId))
        return;

    // Search the list this merchant actually showed to this player. Looking
    // only at the global shop matched a different group (for example the
    // diamond shop) and gave the wrong item, often a currency stack.
    const std::vector<GoodsGroup>* groupsPtr = &m_goodsGroups;
    auto eit = m_merchantCommodityIndex.find(merchantId);
    if (eit != m_merchantCommodityIndex.end())
    {
        auto sit = eit->second.find(sid);
        if (sit != eit->second.end())
        {
            auto cit = m_merchantCommodities.find(sit->second);
            if (cit != m_merchantCommodities.end() && !cit->second.empty())
                groupsPtr = &cit->second;
        }
    }

    const Good* found = nullptr;
    const GoodsGroup* foundGroup = nullptr;
    for (const GoodsGroup& g : *groupsPtr)
    {
        if (g.index != groupIndex)
            continue;
        for (const Good& gd : g.goods)
        {
            if (gd.uniqueId == commodityId || gd.index == commodityIndex)
            {
                found = &gd;
                foundGroup = &g;
                break;
            }
        }
        if (found)
            break;
    }

    auto sendResult = [this, sid](int code, const std::string& text)
    {
        std::vector<ui8> pkt;
        pkt.push_back(81); // BuyCommodityResult
        putSvarint(pkt, code);
        putString(pkt, text);
        send(sid, pkt, true);
    };

    if (!found)
    {
        sendResult(2, std::string());
        LogInfo("[MobileGame] buy: unknown commodity group=%d index=%d id=%d from %llu",
                groupIndex, commodityIndex, commodityId, (unsigned long long)sid);
        return;
    }

    i32 price = found->blockymodsPrice != 0 ? found->blockymodsPrice : found->blockmanPrice;
    // Free claims (GetCommodity) cost nothing; normal merchant purchases deduct
    // from bcubes/diamonds first, then cash.
    bool usedDiamonds = false;
    if (!freeCommodity && !tryPay(peer, found->coinId, price, usedDiamonds))
    {
        const char* msg = usedDiamonds ? "Not enough diamonds" : "Not enough cash";
        sendResult(2, msg);
        LogInfo("[MobileGame] buy: insufficient funds merchant=%d group=%d index=%d id=%d price=%d money=%lld diamonds=%lld from %llu",
                merchantId, groupIndex, commodityIndex, commodityId, price,
                (long long)peer.money, (long long)peer.diamonds, (unsigned long long)sid);
        return;
    }

    // App-currency goods (itemId >= 10000, e.g. the cash packs) are not real
    // items. Put the amount into the wallet cash instead of the inventory;
    // the client has no item definition for them and crashes on the stack.
    if (found->itemId >= 10000)
    {
        peer.money += found->itemNum;
        // Notify the client they received cash, otherwise nothing shows up.
        {
            std::vector<ui8> ntf;
            ntf.push_back(80); // NotifyGetItem = 80
            putSvarint(ntf, found->itemId);   // itemId
            putSvarint(ntf, found->itemMeta); // meta
            putSvarint(ntf, found->itemNum > 0 ? found->itemNum : 1); // count
            send(sid, ntf, true);
        }
        sendCurrency(sid);
        sendDiamonds(sid);
        notifyCurrencyChange(sid);
        sendResult(1, std::string());
        savePlayerData(sid);
        LogInfo("[MobileGame] buy cash: merchant=%d +%d -> %lld to %llu",
                merchantId, found->itemNum, (long long)peer.money,
                (unsigned long long)sid);
        return;
    }

    // Make sure there's room in the inventory BEFORE taking the money, so a
    // full inventory never costs the player anything.
    if (found->itemId == 0)
    {
        sendResult(2, "Invalid item");
        LogInfo("[MobileGame] buy: itemId=0 for merchant=%d group=%d index=%d id=%d from %llu",
                merchantId, groupIndex, commodityIndex, commodityId, (unsigned long long)sid);
        return;
    }
    if (!giveItem(peer, found->itemId, found->itemNum > 0 ? found->itemNum : 1))
    {
        // Refund the payment since we can't give the item.
        if (usedDiamonds) peer.diamonds += price; else peer.money += price;
        sendResult(2, "Inventory full");
        LogInfo("[MobileGame] buy: inventory full for %llu (refunded %d)",
                (unsigned long long)sid, price);
        return;
    }

    sendInventoryTo(sid);
    // Tell the client what item was received.
    {
        std::vector<ui8> ntf;
        ntf.push_back(80); // NotifyGetItem = 80
        putSvarint(ntf, found->itemId);   // itemId
        putSvarint(ntf, found->itemMeta); // meta
        putSvarint(ntf, found->itemNum > 0 ? found->itemNum : 1); // count
        send(sid, ntf, true);
    }
    sendCurrency(sid);
    sendDiamonds(sid);
    notifyCurrencyChange(sid);
    sendResult(1, std::string());
    savePlayerData(sid);
    LogInfo("[MobileGame] buy OK: merchant=%d group=%d(%d) item=%d x%d to %llu%s",
            merchantId, foundGroup ? foundGroup->index : -1, groupIndex,
            found->itemId, found->itemNum, (unsigned long long)sid,
            freeCommodity ? " (get)" : "");
}

// C2S BuyGoods = 42 (app shop): i32 groupIndex, goodsIndex, goodsId.
// Answer with ShoppingResult (68). Code 6 means success without the client
// asking to resume an order.
void MobileProtocol::handleBuyGoods(ui64 sid, const ui8* body, size_t bodyLen)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end() || bodyLen == 0)
        return;
    Peer& peer = it->second;

    size_t off = 0;
    i32 groupIndex = 0, goodsIndex = 0, goodsId = 0;
    if (!getSvarint(body, bodyLen, off, groupIndex) ||
        !getSvarint(body, bodyLen, off, goodsIndex) ||
        !getSvarint(body, bodyLen, off, goodsId))
        return;

    const Good* found = nullptr;
    for (const GoodsGroup& g : m_goodsGroups)
    {
        if (g.index != groupIndex)
            continue;
        for (const Good& gd : g.goods)
        {
            if (gd.uniqueId == goodsId || gd.index == goodsIndex)
            {
                found = &gd;
                break;
            }
        }
        if (found)
            break;
    }

    std::vector<ui8> res;
    res.push_back(0x44); // ShoppingResult = 68
    if (!found)
    {
        putSvarint(res, 5); // failed by plugin
        putString(res, "Unknown goods");
        send(sid, res, true);
        LogInfo("[MobileGame] shop buy: unknown goods group=%d index=%d id=%d from %llu",
                groupIndex, goodsIndex, goodsId, (unsigned long long)sid);
        return;
    }

    // App-currency goods (itemId >= 10000, e.g. the cash packs) are not real
    // items. Put the amount into the wallet cash instead of the inventory;
    // the client has no item definition for them and crashes on the stack.
    i32 price = found->blockymodsPrice != 0 ? found->blockymodsPrice : found->blockmanPrice;
    bool usedDiamonds = false;
    if (!tryPay(peer, found->coinId, price, usedDiamonds))
    {
        putSvarint(res, 5); // failed by plugin / insufficient funds
        const char* msg = usedDiamonds ? "Not enough diamonds" : "Not enough cash";
        putString(res, msg);
        send(sid, res, true);
        LogInfo("[MobileGame] shop buy: insufficient funds group=%d index=%d id=%d price=%d money=%lld diamonds=%lld from %llu",
                groupIndex, goodsIndex, goodsId, price,
                (long long)peer.money, (long long)peer.diamonds, (unsigned long long)sid);
        return;
    }

    if (found->itemId >= 10000)
    {
        peer.money += found->itemNum;
        // Notify the client they received cash, otherwise nothing shows up.
        {
            std::vector<ui8> ntf;
            ntf.push_back(80); // NotifyGetItem = 80
            putSvarint(ntf, found->itemId);   // itemId
            putSvarint(ntf, found->itemMeta); // meta
            putSvarint(ntf, found->itemNum > 0 ? found->itemNum : 1); // count
            send(sid, ntf, true);
        }
        sendCurrency(sid);
        sendDiamonds(sid);
        notifyCurrencyChange(sid);
        putSvarint(res, 6); // success
        putString(res, std::string());
        send(sid, res, true);
        savePlayerData(sid);
        LogInfo("[MobileGame] shop buy cash: group=%d +%d -> %lld to %llu",
                groupIndex, found->itemNum, (long long)peer.money,
                (unsigned long long)sid);
        return;
    }

    // Make sure there's room in the inventory BEFORE taking the money.
    if (found->itemId == 0)
    {
        putSvarint(res, 5); // failed by plugin
        putString(res, "Invalid item");
        send(sid, res, true);
        LogInfo("[MobileGame] shop buy: itemId=0 for group=%d index=%d id=%d from %llu",
                groupIndex, goodsIndex, goodsId, (unsigned long long)sid);
        return;
    }
    if (!giveItem(peer, found->itemId, found->itemNum > 0 ? found->itemNum : 1))
    {
        if (usedDiamonds) peer.diamonds += price; else peer.money += price;
        putSvarint(res, 4); // inventory full
        putString(res, "Inventory full");
        send(sid, res, true);
        LogInfo("[MobileGame] shop buy: inventory full for %llu (refunded %d)",
                (unsigned long long)sid, price);
        return;
    }

    sendInventoryTo(sid);
    // Tell the client what item was received.
    {
        std::vector<ui8> ntf;
        ntf.push_back(80); // NotifyGetItem = 80
        putSvarint(ntf, found->itemId);   // itemId
        putSvarint(ntf, found->itemMeta); // meta
        putSvarint(ntf, found->itemNum > 0 ? found->itemNum : 1); // count
        send(sid, ntf, true);
    }
    sendCurrency(sid);
    sendDiamonds(sid);
    notifyCurrencyChange(sid);
    putSvarint(res, 6); // success
    putString(res, std::string());
    send(sid, res, true);
    savePlayerData(sid);
    LogInfo("[MobileGame] shop buy OK: group=%d item=%d x%d to %llu",
            groupIndex, found->itemId, found->itemNum, (unsigned long long)sid);
}

// ---------------------------------------------------------------------------
// Vehicles (cars)
// ---------------------------------------------------------------------------

void MobileProtocol::handleTakeVehicle(ui64 sid, const ui8* body, size_t bodyLen)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
        return;
    Peer& peer = it->second;

    // Client C2SPacketTakeVehicle: onoff (bool varint), vehicleId (int varint).
    size_t off = 0;
    i32 onoff = 0, vehicleId = 0;
    if (!getSvarint(body, bodyLen, off, onoff) ||
        !getSvarint(body, bodyLen, off, vehicleId))
    {
        LogWarn("[MobileGame] take vehicle from %llu: failed to parse (%zu bytes)",
                (unsigned long long)sid, bodyLen);
        return;
    }

    // Tell everyone the player entered/left the vehicle.
    LogInfo("[MobileGame] take vehicle from %llu: onoff=%d vehicleId=%d peer.vehicleId=%d",
            (unsigned long long)sid, onoff, vehicleId, peer.vehicleId);

    std::vector<ui8> sync;
    sync.push_back(0x47); // SyncTakeVehicle = 71
    // The client looks the player up by the server entity id it got in the
    // spawn packet, not by the platform user id.
    putSvarint(sync, (i32)peer.entityId);       // playerId
    putSvarint(sync, onoff);                    // onoff
    putSvarint(sync, vehicleId);                // vehicleId (server entity id)
    putSvarint(sync, onoff ? 1 : 0);            // isDriver
    for (auto& entry : m_peers)
        if (entry.second.entityId != 0)
            send(entry.first, sync, true);

    if (onoff != 0)
    {
        // Player is entering the vehicle.
        if (peer.vehicleId != 0 && peer.vehicleId != vehicleId)
        {
            // Already in a different vehicle; leave it first (just detach,
            // don't despawn the vehicle).
            peer.vehicleId = 0;
        }

        auto vit = m_vehicles.find(vehicleId);
        if (vit != m_vehicles.end())
        {
            // Vehicle already exists — just get in it, no new spawn.
            vit->second.ownerSid = sid;
            peer.vehicleId = vehicleId;
            LogInfo("[MobileGame] %s entered existing vehicle %d (entityId=%d)",
                    peer.name.c_str(), vehicleId, vit->second.entityId);
            return;
        }

        // No existing vehicle with this entity ID — try fallback: find any
        // vehicle owned by this player (client may send carId instead of entId).
        for (auto& kv : m_vehicles)
        {
            if (kv.second.ownerSid == sid)
            {
                peer.vehicleId = kv.first;
                LogInfo("[MobileGame] %s re-entered own vehicle %d (entityId=%d, requested=%d)",
                        peer.name.c_str(), kv.first, kv.second.entityId, vehicleId);
                return;
            }
        }

        // No existing vehicle — spawn a new one.
        int entId = m_nextVehicleEntityId++;
        Vehicle v;
        v.entityId = entId;
        v.carId = vehicleId;
        v.ownerSid = sid;
        v.x = peer.x; v.y = peer.y; v.z = peer.z; v.yaw = peer.yaw;
        v.locked = false;
        m_vehicles[entId] = v;
        peer.vehicleId = vehicleId;

        // Spawn the vehicle entity so everyone can see it.
        // ENTITY_CREATE_TYPE_VEHICLE = 5.
        std::vector<ui8> spawn = buildSpawnCommon(entId, 5, v.x, v.y, v.z, v.yaw, entId);
        for (auto& entry : m_peers)
            if (entry.second.entityId != 0)
                send(entry.first, spawn, true);

        LogInfo("[MobileGame] %s spawned+entered vehicle %d (entityId=%d)",
                peer.name.c_str(), vehicleId, entId);
    }
    else
    {
        // Player is leaving the vehicle — just detach, don't despawn.
        if (peer.vehicleId == vehicleId)
            peer.vehicleId = 0;

        LogInfo("[MobileGame] %s left vehicle %d", peer.name.c_str(), vehicleId);
    }
}

void MobileProtocol::handleLeaveVehicle(ui64 sid, const ui8* body, size_t bodyLen)
{
    // LeaveVehicle is the same wire packet as TakeVehicle with onoff = 0.
    handleTakeVehicle(sid, body, bodyLen);
}

void MobileProtocol::handleVehicleMovement(ui64 sid, const ui8* body, size_t bodyLen)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
        return;
    Peer& peer = it->second;

    if (peer.vehicleId == 0)
        return; // not driving

    // Client C2SPacketVehicleMovement (PID 8):
    //   vehicleId (varint)         — server entity ID
    //   x, y, z, yaw (4 floats)    — position
    //   onGround (bool varint)
    //   moved (bool varint)
    //   rotated (bool varint)
    size_t off = 0;
    i32 vehicleId = 0;
    if (!getSvarint(body, bodyLen, off, vehicleId))
        return;

    float values[4] = {0.f, 0.f, 0.f, 0.f};
    if (off + sizeof(values) > bodyLen)
    {
        LogWarn("[MobileGame] vehicle movement from %llu: short payload (%zu bytes)",
                (unsigned long long)sid, bodyLen);
        return;
    }
    std::memcpy(values, body + off, sizeof(values));
    off += sizeof(values);

    i32 onGround = 0, moving = 0, rotating = 0;
    getSvarint(body, bodyLen, off, onGround);
    getSvarint(body, bodyLen, off, moving);
    getSvarint(body, bodyLen, off, rotating);

    auto vit = m_vehicles.find(vehicleId);
    if (vit == m_vehicles.end())
    {
        peer.vehicleId = 0;
        return;
    }

    Vehicle& v = vit->second;
    v.x = values[0];
    v.y = values[1];
    v.z = values[2];
    v.yaw = values[3];

    // Broadcast vehicle position to all players.
    std::vector<ui8> pkt = buildPositionUpdate(v.entityId, v.x, v.y, v.z, v.yaw, 0.f);
    for (auto& entry : m_peers)
        if (entry.second.entityId != 0)
            send(entry.first, pkt, true);
}

void MobileProtocol::handleLockVehicle(ui64 sid, const ui8* body, size_t bodyLen)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
        return;
    Peer& peer = it->second;

    // Client C2SPacketLockVehicle (PID 46):
    //   onoff (bool varint)
    //   vehicleId (int varint)     — server entity ID
    size_t off = 0;
    i32 onoff = 0, vehicleId = 0;
    if (!getSvarint(body, bodyLen, off, onoff) ||
        !getSvarint(body, bodyLen, off, vehicleId))
        return;

    auto vit = m_vehicles.find(vehicleId);
    if (vit == m_vehicles.end())
        return;

    vit->second.locked = (onoff != 0);

    std::vector<ui8> pkt;
    pkt.push_back(0x4c); // SyncLockVehicle = 76
    putSvarint(pkt, (i32)peer.platformUserId); // playerId
    putSvarint(pkt, onoff);                    // onoff
    putSvarint(pkt, vehicleId);                // vehicleId (server entity id)
    for (auto& entry : m_peers)
        if (entry.second.entityId != 0)
            send(entry.first, pkt, true);

    LogInfo("[MobileGame] %s %s vehicle %d", peer.name.c_str(),
            vit->second.locked ? "locked" : "unlocked", vehicleId);
}

void MobileProtocol::handleVehicleAction(ui64 sid, const ui8* body, size_t bodyLen)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
        return;
    Peer& peer = it->second;

    // Client C2SPacketVehicleActionState: vehicleId (varint), state (int varint).
    size_t off = 0;
    i32 vehicleId = 0, action = 0;
    if (!getSvarint(body, bodyLen, off, vehicleId) ||
        !getSvarint(body, bodyLen, off, action))
        return;

    auto vit = m_vehicles.find(vehicleId);
    if (vit == m_vehicles.end())
        return;

    std::vector<ui8> pkt;
    pkt.push_back(0x4e); // SyncVehicleAction = 78
    putSvarint(pkt, vit->second.entityId);
    putSvarint(pkt, action);
    for (auto& entry : m_peers)
        if (entry.second.entityId != 0)
            send(entry.first, pkt, true);

    LogInfo("[MobileGame] %s vehicle action %d on vehicle %d",
            peer.name.c_str(), action, vehicleId);
}

void MobileProtocol::handleBuyVehicle(ui64 sid, const ui8* body, size_t bodyLen)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
        return;
    Peer& peer = it->second;

    // Client C2SPacketBuyVehicle: vehicleId (int varint). No price from client.
    size_t off = 0;
    i32 vehicleId = 0;
    if (!getSvarint(body, bodyLen, off, vehicleId))
        return;

    // Vehicles cost diamonds (bcubes).
    const i32 price = 50000;
    bool usedDiamonds = false;
    if (!tryPay(peer, 2, price, usedDiamonds))
    {
        LogInfo("[MobileGame] buy vehicle: insufficient diamonds for %d from %llu",
                vehicleId, (unsigned long long)sid);
        return;
    }

    // Spawn the vehicle for the buyer.
    int entId = m_nextVehicleEntityId++;
    Vehicle v;
    v.entityId = entId;
    v.carId = vehicleId;
    v.ownerSid = sid;
    v.x = peer.x; v.y = peer.y; v.z = peer.z; v.yaw = peer.yaw;
    v.locked = false;
    m_vehicles[entId] = v;
    peer.vehicleId = entId;

    // Tell everyone about the new vehicle (SyncTakeVehicle = 71).
    std::vector<ui8> sync;
    sync.push_back(0x47);
    putSvarint(sync, (i32)peer.entityId); // player server id
    putSvarint(sync, 1); // onoff
    putSvarint(sync, entId); // vehicleId = server entity ID
    putSvarint(sync, 1); // isDriver
    for (auto& entry : m_peers)
        if (entry.second.entityId != 0)
            send(entry.first, sync, true);

    // Spawn entity. ENTITY_CREATE_TYPE_VEHICLE = 5.
    std::vector<ui8> spawn = buildSpawnCommon(entId, 5, v.x, v.y, v.z, v.yaw, entId);
    for (auto& entry : m_peers)
        if (entry.second.entityId != 0)
            send(entry.first, spawn, true);

    // Update the player's owned vehicle list.
    {
        std::vector<ui8> own;
        own.push_back(0x4b); // SyncPlayerOwnVehicle = 75
        putUvarint(own, 2u); // vector count (1 entry * 2)
        putSvarint(own, entId);
        send(sid, own, true);
    }

    sendDiamonds(sid);
    LogInfo("[MobileGame] %s bought vehicle %d (entityId=%d)", peer.name.c_str(),
            vehicleId, entId);
}

void MobileProtocol::handleSpawnVehicle(ui64 sid, const ui8* body, size_t bodyLen)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
        return;
    Peer& peer = it->second;

    // Client C2SPacketSpawnVehicle: carID (varint), x (float), y (float),
    // z (float), yaw (float).
    size_t off = 0;
    i32 carID = 0;
    if (!getSvarint(body, bodyLen, off, carID))
        return;

    float values[4] = {0.f, 0.f, 0.f, 0.f};
    if (off + sizeof(values) <= bodyLen)
        std::memcpy(values, body + off, sizeof(values));
    else
        return;

    int entId = m_nextVehicleEntityId++;
    Vehicle v;
    v.entityId = entId;
    v.carId = carID;
    v.ownerSid = sid;
    v.x = values[0]; v.y = values[1]; v.z = values[2]; v.yaw = values[3];
    v.locked = false;
    m_vehicles[entId] = v;
    peer.vehicleId = entId;

    // ENTITY_CREATE_TYPE_VEHICLE = 5.
    std::vector<ui8> spawn = buildSpawnCommon(entId, 5, v.x, v.y, v.z, v.yaw, entId);
    for (auto& entry : m_peers)
        if (entry.second.entityId != 0)
            send(entry.first, spawn, true);

    LogInfo("[MobileGame] %s spawned vehicle %d (entityId=%d)", peer.name.c_str(),
            carID, entId);
}

// ---------------------------------------------------------------------------
// Head rotation (C2S SendPlayerRotation = 83)
//   yaw (float32), pitch (float32)
// The mobile client sends the yaw and pitch as raw floats, not as the scaled
// shorts used by the position packets. Store them and re-send the player's
// position so the other clients rotate the head of the model.
// ---------------------------------------------------------------------------
void MobileProtocol::handlePlayerRotation(ui64 sid, const ui8* body, size_t bodyLen)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end() || bodyLen < 8)
        return;

    float values[2];
    std::memcpy(values, body, sizeof(values));

    Peer& peer = it->second;
    peer.yaw = values[0];
    peer.pitch = values[1];

    if (peer.entityId == 0 || !peer.hasPosition)
        return;

    // Same shape as broadcastPositionUpdate(), but the player only turned.
    std::vector<ui8> packet = buildPositionUpdate(
        peer.entityId, peer.x, peer.y, peer.z, peer.yaw, peer.pitch);
    for (auto& entry : m_peers)
    {
        if (entry.first == sid || entry.second.entityId == 0)
            continue;
        if (peer.introducedTo.count(entry.first) == 0)
            continue;
        send(entry.first, packet, true);
    }
}

// ---------------------------------------------------------------------------
// Gun fire (C2S GunFireResult = 33)
//   origin      (Vector3 float)
//   direction   (Vector3 float)
//   result      (int)   raytrace type (0 miss, 2 block, 4 entity, ...)
//   blockPos    (Vector3i int)
//   hitPos      (Vector3 float)
//   targetId    (int)   server entity id of the hit entity (0 if none)
//   critical    (bool)
//
// S2CPacketSyncGunFireResult (70) has the same data plus the shooter and the
// gun item id. The server does not track the held item, so the gun id is sent
// as 0; the client still draws the bullet trail and the hit particles.
// ---------------------------------------------------------------------------
void MobileProtocol::handleGunFire(ui64 sid, const ui8* body, size_t bodyLen)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
        return;
    Peer& peer = it->second;

    // 12 + 12 + 4 + 12 + 12 + 4 + 1 = 57 bytes.
    if (bodyLen < 57)
    {
        LogWarn("[MobileGame] gun fire from %llu: short payload (%zu bytes)",
                (unsigned long long)sid, bodyLen);
        return;
    }

    float origin[3];
    float dir[3];
    float hit[3];
    i32 blockPos[3];
    std::memcpy(origin, body + 0, sizeof(origin));
    std::memcpy(dir, body + 12, sizeof(dir));
    i32 result = 0;
    std::memcpy(&result, body + 24, sizeof(result));
    std::memcpy(blockPos, body + 28, sizeof(blockPos));
    std::memcpy(hit, body + 40, sizeof(hit));
    i32 targetId = 0;
    std::memcpy(&targetId, body + 52, sizeof(targetId));
    const bool critical = body[56] != 0;

    std::vector<ui8> pkt;
    pkt.push_back(0x46); // SyncGunFireResult = 70
    putSvarint(pkt, (i32)peer.entityId); // shooter server id
    putSvarint(pkt, 0);                  // gun item id (not tracked)
    for (float v : origin)
        putFloat(pkt, v);
    for (float v : dir)
        putFloat(pkt, v);
    putSvarint(pkt, result);
    for (i32 v : blockPos)
        putSvarint(pkt, v);
    for (float v : hit)
        putFloat(pkt, v);
    putSvarint(pkt, targetId);

    for (auto& entry : m_peers)
    {
        if (entry.first == sid || entry.second.entityId == 0)
            continue;
        send(entry.first, pkt, true);
    }

    LogInfo("[MobileGame] %s gun fire -> relayed (result=%d target=%d critical=%d)",
            peer.name.c_str(), result, targetId, critical ? 1 : 0);
}

// S2CPacketUpdateMerchant (id 50):
//   i32 id, String nameLang, String name, vector<CommodityGroup>
// CommodityGroup: i32 index, i32 category, vector<Commodity>
// Commodity: 7 x i32, String desc, String image, i32 notify, String tipDesc
// The client reads every integer as a zigzag varint and every string length as
// a value * 2 (payload::putString), so the table is written by hand here.
void MobileProtocol::addCommodity(int index, int type, const Good& good)
{
    auto& groups = m_merchantCommodities[index];
    GoodsGroup* g = nullptr;
    for (GoodsGroup& gg : groups)
        if (gg.category == type) { g = &gg; break; }
    if (!g)
    {
        GoodsGroup ng;
        ng.index = (i32)groups.size();
        ng.category = type;
        ng.icon = "";
        ng.name = "";
        groups.push_back(ng);
        g = &groups.back();
    }
    Good gg = good;
    gg.index = (i32)g->goods.size();
    if (gg.uniqueId == 0) gg.uniqueId = m_nextGoodsUniqueId++;
    g->goods.push_back(gg);
}

void MobileProtocol::changeCommodityList(i32 entityId, ui64 sid, int index)
{
    m_merchantCommodityIndex[entityId][sid] = index;
    sendMerchantShopTo(sid, entityId, "", index);
}

void MobileProtocol::sendMerchantShopTo(ui64 sid, i32 entityId, const std::string& nameLang, int index)
{
    (void)nameLang;
    const std::vector<GoodsGroup>* groupsPtr = &m_goodsGroups;
    if (index >= 0)
    {
        auto it = m_merchantCommodities.find(index);
        if (it != m_merchantCommodities.end() && !it->second.empty())
            groupsPtr = &it->second;
    }
    else
    {
        // Look up the last index chosen for this merchant/player.
        auto eit = m_merchantCommodityIndex.find(entityId);
        if (eit != m_merchantCommodityIndex.end())
        {
            auto sit = eit->second.find(sid);
            if (sit != eit->second.end())
            {
                auto cit = m_merchantCommodities.find(sit->second);
                if (cit != m_merchantCommodities.end() && !cit->second.empty())
                    groupsPtr = &cit->second;
            }
        }
    }
    const std::vector<GoodsGroup>& groups = *groupsPtr;

    std::vector<ui8> pkt;
    pkt.push_back(0x90); // UpdateMerchantCommodities = 144
    putSvarint(pkt, entityId);

    putUvarint(pkt, (ui32)groups.size() * 2); // vector count (zigzag)
    for (const GoodsGroup& g : groups)
    {
        putSvarint(pkt, g.index);
        putSvarint(pkt, g.category);
        putUvarint(pkt, (ui32)g.goods.size() * 2); // vector count (zigzag)
        for (const Good& gd : g.goods)
        {
            putSvarint(pkt, gd.uniqueId);
            putSvarint(pkt, gd.index);
            putSvarint(pkt, gd.itemId);
            putSvarint(pkt, gd.itemMeta);
            putSvarint(pkt, gd.itemNum);
            putSvarint(pkt, gd.coinId);
            putSvarint(pkt, gd.blockymodsPrice != 0 ? gd.blockymodsPrice : gd.blockmanPrice);
            putString(pkt, gd.desc);
            putString(pkt, gd.icon);
            putSvarint(pkt, 0); // notify
            putString(pkt, gd.desc); // tipDesc
        }
    }
    send(sid, pkt, true);
    LogInfo("[MobileGame] -> merchant shop %d (%zu groups) to %llu",
            entityId, m_goodsGroups.size(), (unsigned long long)sid);
}

// ---------------------------------------------------------------------------
// Player action (0x04)
// ---------------------------------------------------------------------------
void MobileProtocol::handlePlayerAction(ui64 sid, const ui8* body, size_t len)
{
    if (len < 1)
        return;

    const ui8 actionType = body[0];
    Peer& peer = m_peers[sid];

    LogInfo("[MobileGame] player action %s: type=0x%02x",
            peer.name.c_str(), (unsigned)actionType);

    // 0x00 / 0x02 look like break completion in this client revision.
    if (actionType == 0x00 || actionType == 0x02)
    {
        if (peer.hasPosition)
            confirmBlockBreak(sid, peer);
    }
}

// ---------------------------------------------------------------------------
// Select role (0x2c): client picks police/criminal from the role menu.
// Fires PlayerSelectRoleEvent(rakssid, role) so JailBreak's onPlayerSelectRole
// runs: it triggers a DB read and, on return, teleports the player.
// ---------------------------------------------------------------------------
void MobileProtocol::handleSelectRole(ui64 sid, const ui8* body, size_t len)
{
    Peer& peer = m_peers[sid];

    size_t off = 0;
    i32 role = 0;
    if (len > 0)
    {
        if (!getSvarint(body, len, off, role))
        {
            // Fallback: single raw byte.
            role = (i32)body[0];
        }
    }
    if (role < 1 || role > 3)
        role = 2; // default criminal

    LogInfo("[MobileGame] select role from %s: role=%d (%zu bytes: %s)",
            peer.name.c_str(), role, len, hexDump(body, len).c_str());

    // Restore the last saved wallet + inventory before the team loadout runs,
    // so selecting a team works from the player's saved data. Save first so a
    // change made since login is not thrown away by the reload.
    savePlayerData(sid);
    loadPlayerData(sid);
    // The wallet is the freshest cash value: every Lua addCurrency goes through
    // it. The role data the script loads below may be older, so keep this value.
    const long long walletCash = peer.money;

    // Fire the Lua event so the game script handles DB load + teleport AND
    // gives the player their team loadout (weapons, items, etc.).
    lua_State* L = LuaEngine::getInstance()->getLuaState();
    if (luaEventBegin(L, "PlayerSelectRoleEvent"))
    {
        lua_pushinteger(L, (lua_Integer)sid);
        lua_pushinteger(L, (lua_Integer)role);
        luaEventEnd(L, 2, 0, "PlayerSelectRoleEvent");
    }

    // The script sets the currency from its saved role data. If that copy is
    // older than the wallet (cash bought in the app shop, for example), put the
    // wallet value back: otherwise the purchase is shown as 0 and saved as 0.
    if (peer.money != walletCash)
    {
        const long long scriptCash = peer.money;
        peer.money = walletCash;
        sendCurrency(sid);
        notifyCurrencyChange(sid);
        LogInfo("[MobileGame] role select: kept wallet cash %lld for %llu (script had %lld)",
                walletCash, (unsigned long long)sid, scriptCash);
    }

    // Sync the inventory to the client so it reflects whatever the Lua
    // loadout script just gave (or removed). Do NOT wipe inventory here —
    // that would delete items the Lua script just gave for the new team.
    sendInventoryTo(sid);

    // If the player was in a vehicle, kick them out when changing teams.
    if (peer.vehicleId != 0)
    {
        auto vit = m_vehicles.find(peer.vehicleId);
        if (vit != m_vehicles.end())
        {
            std::vector<ui8> despawn;
            despawn.push_back(0x0f); // RemoveEntity = 15
            putSvarint(despawn, vit->second.entityId);
            for (auto& entry : m_peers)
                if (entry.first != sid && entry.second.entityId != 0)
                    send(entry.first, despawn, true);
            m_vehicles.erase(vit);
        }
        peer.vehicleId = 0;
    }

    // The player is fully in the world after choosing a role, so the wallet
    // exists. Send the balance here as a second chance.
    sendInitMoney(sid);
}

// ---------------------------------------------------------------------------
// Block break (0x10) and block action (0x03)
// ---------------------------------------------------------------------------
void MobileProtocol::handleBlockBreak(ui64 sid, const ui8* body, size_t len)
{
    Peer& peer = m_peers[sid];

    // StartBreakBlock: i16 x, i16 y, i16 z (zigzag varints)
    size_t off = 0;
    i32 x = 0, y = 0, z = 0;
    if (!getSvarint(body, len, off, x) ||
        !getSvarint(body, len, off, y) ||
        !getSvarint(body, len, off, z))
    {
        LogInfo("[MobileGame] block break from %s (invalid payload, %zu bytes): %s",
                peer.name.c_str(), len, hexDump(body, len).c_str());
        return;
    }

    // 2018 only records the start here; the block is removed when the client
    // sends FinishBreakBlock. Broadcasting air on start made blocks vanish
    // instantly (and then the client restored them from its own prediction).
    peer.hasBreakPos = true;
    peer.breakX = x;
    peer.breakY = y;
    peer.breakZ = z;

    LogInfo("[MobileGame] start break from %s at (%d,%d,%d)",
            peer.name.c_str(), x, y, z);
}

// ---------------------------------------------------------------------------
// Door / block activation (C2S 0x1a = ActivateBlock)
//   i16 x, i16 y, i16 z, i32 face, Vector3 hitPos
// Doors in JailBreak are block id 241/242/243. Bit 0x8 marks the upper half,
// and the open state is bit 0x4 on the LOWER half (full metadata combines
// lower+upper). Only the lower half's open bit is toggled.
// ---------------------------------------------------------------------------
void MobileProtocol::handleActivateBlock(ui64 sid, const ui8* body, size_t len)
{
    Peer& peer = m_peers[sid];

    size_t off = 0;
    i32 x = 0, y = 0, z = 0;
    if (!getSvarint(body, len, off, x) ||
        !getSvarint(body, len, off, y) ||
        !getSvarint(body, len, off, z))
    {
        LogInfo("[MobileGame] activate block from %s (invalid payload, %zu bytes): %s",
                peer.name.c_str(), len, hexDump(body, len).c_str());
        return;
    }

    LogInfo("[MobileGame] activate block from %s at (%d,%d,%d)",
            peer.name.c_str(), x, y, z);

    // JailBreak chests: let the Lua game fill the chest and send its items.
    if (tryOpenLuaChest(sid, x, y, z))
        return;

    // Chests: if a ChestGUI is registered at this position, open it instead of
    // treating the block as a door.
    std::shared_ptr<ChestGUI> chestGUI = PluginManager::Instance()->getPlugin<ChestGUI>("ChestGUI");
    if (chestGUI)
    {
        std::vector<ChestGUIItem> chestItems;
        if (chestGUI->getChestItems(x, y, z, chestItems))
        {
            handleChestOpen(sid, body, len);
            return;
        }
    }

    toggleDoor(x, y, z);

    // Fire the 2018 script event so JailBreak can add threat / show the door
    // name message. Police are ignored by the Lua listener itself.
    if (peer.entityId != 0)
    {
        lua_State* L = LuaEngine::getInstance()->getLuaState();
        if (luaEventBegin(L, "PlayerOpenDoorEvent"))
        {
            lua_pushinteger(L, (lua_Integer)peer.entityId);
            lua_newtable(L);
            lua_pushinteger(L, (lua_Integer)x); lua_setfield(L, -2, "x");
            lua_pushinteger(L, (lua_Integer)y); lua_setfield(L, -2, "y");
            lua_pushinteger(L, (lua_Integer)z); lua_setfield(L, -2, "z");
            luaEventEnd(L, 2, 0, "PlayerOpenDoorEvent");
        }
    }
}

void MobileProtocol::toggleDoor(int x, int y, int z)
{
    auto findBlock = [this](int bx, int by, int bz) -> ScriptedBlock* {
        for (ScriptedBlock& b : m_scriptedBlocks)
            if (b.x == bx && b.y == by && b.z == bz)
                return &b;
        return nullptr;
    };

    ScriptedBlock* hit = findBlock(x, y, z);
    if (!hit || (hit->id != 241 && hit->id != 242 && hit->id != 243))
    {
        LogInfo("[MobileGame] activate: (%d,%d,%d) is not a door", x, y, z);
        return;
    }

    // Resolve the lower half of the door.
    int baseY = (hit->meta & 8) ? y - 1 : y;

    ScriptedBlock* lower = findBlock(x, baseY, z);
    if (!lower)
    {
        LogInfo("[MobileGame] activate: (%d,%d,%d) lower half missing", x, baseY, z);
        return;
    }

    // Resolve the upper half too. Both halves store the open state (bit 0x4)
    // in their own metadata. Toggling only the lower half leaves the upper
    // half in its closed orientation, so the door renders with one correct
    // half and one bugged half.
    ScriptedBlock* upper = findBlock(x, baseY + 1, z);

    // Toggle only the open bit. The hinge (bit 0), facing (bits 1-2) and the
    // upper marker (bit 3) stay as they are.
    lower->meta ^= 4;
    if (upper)
        upper->meta ^= 4;

    // Send both halves in one packet so the client rebuilds them together.
    std::vector<ui8> packet;
    packet.push_back(ID_BLOCK_UPDATE);
    putUvarint(packet, (upper ? 2u : 1u) * 2u); // entry count (zigzag)
    auto putEntry = [&packet](const ScriptedBlock& b) {
        putSvarint(packet, b.x);
        putSvarint(packet, b.y);
        putSvarint(packet, b.z);
        ui16 packed = (ui16)(((b.meta & 0xF) << 12) | (b.id & 0xFFF));
        // 16-bit zigzag, same as buildBlockUpdate: the open upper door half
        // has meta 12 (bit 15 set), so the XOR is required for it.
        ui16 zigzag = (ui16)((packed << 1) ^ (packed >> 15));
        putUvarint(packet, (ui32)zigzag);
    };
    putEntry(*lower);
    if (upper)
        putEntry(*upper);

    for (auto& entry : m_peers)
    {
        if (entry.second.entityId == 0)
            continue;
        send(entry.first, packet, true);
    }

    LogInfo("[MobileGame] door at (%d,%d,%d) toggled (lower meta=%d upper meta=%d)",
            x, y, z, lower->meta, upper ? upper->meta : -1);
}

void MobileProtocol::handleBlockAction(ui64 sid, const ui8* body, size_t len)
{
    Peer& peer = m_peers[sid];
    // The python responder referenced handle_block_action() but never defined
    // it, so this subtype was effectively unhandled. Log it until the real
    // payload layout is known, instead of guessing a block update that could
    // roll back legitimate placements.
    LogInfo("[MobileGame] block action from %s (%zu bytes): %s",
            peer.name.c_str(), len, hexDump(body, len).c_str());
}

// Fire the Lua ChestOpenEvent for a JailBreak-style chest. The event gives the
// script a chest inventory proxy (clearChest/initByItem/addItem); the script
// fills it, and we send the resulting stacks to the mobile client. Returns
// true only when a script actually put items into the chest.
bool MobileProtocol::tryOpenLuaChest(ui64 sid, i32 x, i32 y, i32 z)
{
    auto items = std::make_shared<std::vector<ChestItem>>();
    std::vector<ChestItem>* itemsPtr = items.get();

    lua_State* L = LuaEngine::getInstance()->getLuaState();
    if (!luaEventBegin(L, "ChestOpenEvent"))
        return false;

    // arg 1: position table
    lua_newtable(L);
    lua_pushinteger(L, (lua_Integer)x); lua_setfield(L, -2, "x");
    lua_pushinteger(L, (lua_Integer)y); lua_setfield(L, -2, "y");
    lua_pushinteger(L, (lua_Integer)z); lua_setfield(L, -2, "z");

    // arg 2: inventory proxy
    lua_newtable(L);
    lua_pushlightuserdata(L, itemsPtr);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        auto* v = (std::vector<ChestItem>*)lua_touserdata(L, lua_upvalueindex(1));
        if (v) v->clear();
        return 0;
    }, 1);
    lua_setfield(L, -2, "clearChest");

    lua_pushlightuserdata(L, itemsPtr);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        auto* v = (std::vector<ChestItem>*)lua_touserdata(L, lua_upvalueindex(1));
        if (!v) return 0;
        // Scripts call inv:initByItem(...), so the inventory table is arg 1.
        const int base = lua_istable(L, 1) ? 2 : 1;
        int slot = (int)luaL_optinteger(L, base, 0);
        int id = (int)luaL_optinteger(L, base + 1, 0);
        int num = (int)luaL_optinteger(L, base + 2, 0);
        int meta = (int)luaL_optinteger(L, base + 3, 0);
        for (auto& it : *v)
            if (it.slot == slot) { it.id = id; it.num = num; it.meta = meta; return 0; }
        v->push_back({slot, id, num, meta});
        return 0;
    }, 1);
    lua_setfield(L, -2, "initByItem");

    lua_pushlightuserdata(L, itemsPtr);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        auto* v = (std::vector<ChestItem>*)lua_touserdata(L, lua_upvalueindex(1));
        if (!v) return 0;
        const int base = lua_istable(L, 1) ? 2 : 1;
        int id = (int)luaL_optinteger(L, base, 0);
        int num = (int)luaL_optinteger(L, base + 1, 0);
        int meta = (int)luaL_optinteger(L, base + 2, 0);
        int slot = (int)v->size();
        v->push_back({slot, id, num, meta});
        return 0;
    }, 1);
    lua_setfield(L, -2, "addItem");

    // arg 3: player raknet id
    lua_pushinteger(L, (lua_Integer)sid);
    luaEventEnd(L, 3, 0, "ChestOpenEvent");

    if (items->empty())
    {
        // The Lua chest listener keeps a reset timer and does not refill on a
        // quick reopen, so send back what is already cached for this chest.
        auto cached = m_openChests.find(chestKey(x, y, z));
        if (cached != m_openChests.end())
        {
            sendLuaChestContents(sid, x, y, z, cached->second);
            return true;
        }
        return false;
    }

    // Remember the contents so a later ExchangeItemStack can change them and
    // resend the same stacks the client is looking at.
    m_openChests[chestKey(x, y, z)] = *items;
    sendLuaChestContents(sid, x, y, z, *items);

    LogInfo("[MobileGame] -> lua chest inventory to %llu at (%d,%d,%d) with %zu items",
            (unsigned long long)sid, x, y, z, items->size());
    return true;
}

void MobileProtocol::sendLuaChestContents(ui64 sid, i32 x, i32 y, i32 z,
                                          const std::vector<ChestItem>& items)
{
    // Hand-built mobile packet. The phone ItemStackInfo is the SHORT one:
    // valid(u8 zigzag), id, size, damage, curClipBullet, totalBullet, index,
    // enchantments. It has no maxDamage/needAdjustStackIndex; writing those
    // makes the client read past the item data and crash.
    std::vector<ui8> pkt;
    pkt.push_back(0x20); // ChestInventory = 32
    putSvarint(pkt, -1); // entityId
    putSvarint(pkt, x);
    putSvarint(pkt, y);
    putSvarint(pkt, z);
    putSvarint(pkt, 0); // face
    putFloat(pkt, 0.f);
    putFloat(pkt, 0.f);
    putFloat(pkt, 0.f);
    putUvarint(pkt, (ui32)items.size() * 2); // vector count (zigzag)
    for (const ChestItem& it : items)
    {
        const bool valid = it.id != 0 && it.num > 0;
        putUvarint(pkt, valid ? 2u : 0u); // valid (zigzag: true -> 2)
        putSvarint(pkt, it.id);
        putSvarint(pkt, it.num);
        putSvarint(pkt, it.meta); // damage/meta
        putSvarint(pkt, 0); // curClipBullet
        putSvarint(pkt, 0); // totalBullet
        putSvarint(pkt, it.slot); // index
        putUvarint(pkt, 0); // enchantments count
    }
    send(sid, pkt, true);
}

void MobileProtocol::handleExchangeItemStack(ui64 sid, const ui8* body, size_t len)
{
    size_t off = 0;
    i32 toChest = 0;   // bool8 is a ui8, so it is zigzag-encoded
    i32 touchTime = 0, index = 0, face = 0, x = 0, y = 0, z = 0;
    if (!getSvarint(body, len, off, toChest) ||
        !getSvarint(body, len, off, touchTime) ||
        !getSvarint(body, len, off, index) ||
        !getSvarint(body, len, off, face))
        return;
    if (off + 12 > len) // hitPos: Vector3 = three raw floats
        return;
    off += 12;
    if (!getSvarint(body, len, off, x) ||
        !getSvarint(body, len, off, y) ||
        !getSvarint(body, len, off, z))
        return;

    LogInfo("[MobileGame] exchange item from %llu: toChest=%d index=%d touch=%d at (%d,%d,%d)",
            (unsigned long long)sid, toChest, index, touchTime, x, y, z);

    auto it = m_openChests.find(chestKey(x, y, z));
    if (it == m_openChests.end())
    {
        // Player action arrived before the chest was cached; open it first.
        tryOpenLuaChest(sid, x, y, z);
        it = m_openChests.find(chestKey(x, y, z));
        if (it == m_openChests.end())
            return;
    }

    std::vector<ChestItem>& items = it->second;
    if (!toChest)
    {
        // Chest -> player inventory. Move the requested amount into the player
        // inventory, remove it from the chest, then update both client views.
        int amount = touchTime == 0 ? 1 : touchTime / 25;
        if (amount < 1)
            amount = 1;
        bool took = false;
        for (size_t i = 0; i < items.size(); ++i)
        {
            if (items[i].slot != index)
                continue;
            const int take = std::min(amount, items[i].num);
            if (take > 0)
            {
                auto pit = m_peers.find(sid);
                if (pit != m_peers.end())
                    giveItem(pit->second, items[i].id, take);
                if (items[i].num > take)
                    items[i].num -= take;
                else
                    items.erase(items.begin() + i);
                took = true;
            }
            break;
        }
        sendLuaChestContents(sid, x, y, z, items);
        if (took)
        {
            sendInventoryTo(sid);
            savePlayerData(sid);
        }
    }
    // Player -> chest needs the player inventory, which the reimplementation
    // does not model, so that direction is ignored instead of corrupting data.
}

// Mobile C2S 0x16: Chest open packet (19 bytes total: 1 pid + 18 body)
// Format: [x varint][y varint][z varint][face varint] or similar
// Used to open chests on mobile clients
void MobileProtocol::handleChestOpen(ui64 sid, const ui8* body, size_t len)
{
    Peer& peer = m_peers[sid];
    size_t offset = 0;

    // Try to parse position varints (x, y, z)
    i32 x = 0, y = 0, z = 0;
    if (getSvarint(body, len, offset, x) &&
        getSvarint(body, len, offset, y) &&
        getSvarint(body, len, offset, z))
    {
        LogInfo("[MobileGame] chest open from %s: pos=(%d,%d,%d) len=%zu",
                peer.name.c_str(), x, y, z, len);

        // Find chest items by position
        // Get ChestGUI plugin (returns shared_ptr)
        std::shared_ptr<ChestGUI> chestGUI = PluginManager::Instance()->getPlugin<ChestGUI>("ChestGUI");
        if (!chestGUI)
        {
            LogWarn("[MobileGame] ChestGUI plugin not found, sending empty chest");
            // Send empty chest inventory
            sendEmptyChestInventory(sid, x, y, z);
            return;
        }

        // Get chest items for this position
        std::vector<ChestGUIItem> chestItems;
        if (!chestGUI->getChestItems(x, y, z, chestItems))
        {
            LogInfo("[MobileGame] no chest found at (%d,%d,%d)", x, y, z);
            sendEmptyChestInventory(sid, x, y, z);
            return;
        }

        // Create S2CPacketChestInventory packet
        auto chestPkt = std::make_shared<S2CPacketChestInventory>();
        chestPkt->entityId = -1;
        chestPkt->blockPosX = (i16)x;
        chestPkt->blockPosY = (i16)y;
        chestPkt->blockPosZ = (i16)z;
        chestPkt->face = 0;
        chestPkt->hitPos = {0, 0, 0};

        // Convert chest items to network format
        std::vector<NETWORK_DEFINE::ItemStackInfo> networkItems;
        for (const auto& item : chestItems)
        {
            networkItems.push_back(chestGUI->makeItemStack(item));
        }
        chestPkt->chestInventory = networkItems;

        // Encode the packet to get serialized bytes
        chestPkt->encode();

        // Get the serialized data and number of bytes used
        const ui8* serializedData = chestPkt->GetData();
        size_t numBytes = chestPkt->GetNumberOfBytesUsed();

        // Build mobile packet: 1-byte pid (32 = ChestInventory) + serialized data
        std::vector<ui8> mobilePacket;
        mobilePacket.push_back(0x20); // pid = 32 = S2CPacketType::ChestInventory
        mobilePacket.insert(mobilePacket.end(), serializedData, serializedData + numBytes);

        // Send via mobile protocol
        send(sid, mobilePacket, true);

        LogInfo("[MobileGame] -> chest inventory to %llu at (%d,%d,%d) with %zu items",
                (unsigned long long)sid, x, y, z, networkItems.size());
    }
    else
    {
        LogInfo("[MobileGame] failed to parse chest open from %s (%zu bytes)",
                peer.name.c_str(), len);
    }
}

void MobileProtocol::sendChestInventory(ui64 sid, i32 x, i32 y, i32 z)
{
    std::shared_ptr<ChestGUI> chestGUI = PluginManager::Instance()->getPlugin<ChestGUI>("ChestGUI");
    if (!chestGUI)
    {
        sendEmptyChestInventory(sid, x, y, z);
        return;
    }

    std::vector<ChestGUIItem> chestItems;
    if (!chestGUI->getChestItems(x, y, z, chestItems))
    {
        sendEmptyChestInventory(sid, x, y, z);
        return;
    }

    auto chestPkt = std::make_shared<S2CPacketChestInventory>();
    chestPkt->entityId = -1;
    chestPkt->blockPosX = (i16)x;
    chestPkt->blockPosY = (i16)y;
    chestPkt->blockPosZ = (i16)z;
    chestPkt->face = 0;
    chestPkt->hitPos = {0, 0, 0};

    std::vector<NETWORK_DEFINE::ItemStackInfo> networkItems;
    for (const auto& item : chestItems)
        networkItems.push_back(chestGUI->makeItemStack(item));
    chestPkt->chestInventory = networkItems;
    chestPkt->encode();

    const ui8* serializedData = chestPkt->GetData();
    size_t numBytes = chestPkt->GetNumberOfBytesUsed();

    std::vector<ui8> mobilePacket;
    mobilePacket.push_back(0x20); // pid = 32 = S2CPacketType::ChestInventory
    mobilePacket.insert(mobilePacket.end(), serializedData, serializedData + numBytes);
    send(sid, mobilePacket, true);

    LogInfo("[MobileGame] -> chest inventory to %llu at (%d,%d,%d) with %zu items",
            (unsigned long long)sid, x, y, z, networkItems.size());
}

void MobileProtocol::sendEmptyChestInventory(ui64 sid, i32 x, i32 y, i32 z)
{
    // Send a full empty chest packet, not only the pid. The client reads the
    // block position from the body and uses it to find the chest inventory.
    auto chestPkt = std::make_shared<S2CPacketChestInventory>();
    chestPkt->entityId = -1;
    chestPkt->blockPosX = (i16)x;
    chestPkt->blockPosY = (i16)y;
    chestPkt->blockPosZ = (i16)z;
    chestPkt->face = 0;
    chestPkt->hitPos = {0, 0, 0};
    chestPkt->chestInventory.clear();
    chestPkt->encode();

    const ui8* serializedData = chestPkt->GetData();
    size_t numBytes = chestPkt->GetNumberOfBytesUsed();

    std::vector<ui8> mobilePacket;
    mobilePacket.push_back(0x20); // pid = 32 = S2CPacketType::ChestInventory
    mobilePacket.insert(mobilePacket.end(), serializedData, serializedData + numBytes);
    send(sid, mobilePacket, true);

    LogInfo("[MobileGame] -> empty chest inventory to %llu at (%d,%d,%d)",
            (unsigned long long)sid, x, y, z);
}

void MobileProtocol::broadcastBlockUpdate(int x, int y, int z, int id, int meta)
{
    std::vector<ui8> packet = buildBlockUpdate(x, y, z, id, meta);
    for (auto& entry : m_peers)
    {
        if (entry.second.entityId == 0)
            continue;
        send(entry.first, packet, true);
    }
}

void MobileProtocol::confirmBlockBreak(ui64 sid, const Peer& peer)
{
    if (!peer.hasBreakPos)
        return;

    const int x = peer.breakX;
    const int y = peer.breakY;
    const int z = peer.breakZ;

    int blockId = 0;
    int meta = 0;
    auto* world = Server::Instance()->getWorld();
    if (world)
    {
        if (auto* ch = world->getChunk(x >> 4, z >> 4))
            blockId = ch->getBlock(x & 15, y, z & 15);
    }

    // Ask the Lua game if this block may actually be broken. JailBreak's
    // BlockConfig only permits sand (id 12), so anything else is rejected
    // and the client is told to revert its prediction.
    bool allowed = true;
    lua_State* L = LuaEngine::getInstance()->getLuaState();
    if (luaEventBegin(L, "BlockBreakEvent"))
    {
        lua_pushinteger(L, (lua_Integer)sid);
        lua_pushinteger(L, (lua_Integer)blockId);
        lua_newtable(L);
        lua_pushinteger(L, (lua_Integer)x); lua_setfield(L, -2, "x");
        lua_pushinteger(L, (lua_Integer)y); lua_setfield(L, -2, "y");
        lua_pushinteger(L, (lua_Integer)z); lua_setfield(L, -2, "z");
        int msgh = -(3 + 2);
        int rc = lua_pcall(L, 3, 1, msgh);
        if (rc == 0)
        {
            allowed = lua_toboolean(L, -1) != 0;
            lua_pop(L, 1);
        }
        else
        {
            const char* err = lua_tostring(L, -1);
            LogError("[Lua event BlockBreakEvent] %s", err ? err : "unknown");
            lua_pop(L, 1);
        }
        lua_remove(L, -1); // traceback handler
    }

    if (!allowed)
    {
        // Stream the break exactly like a normal block update: air first, then
        // the original block again 0.1 s later. The mobile client ignores
        // SyncBlockDestroyeFailure (id 97), so without the second update the
        // block stays invisible until the chunk is reloaded.
        // The server world is generated on its own and does NOT match the
        // client map, so its block id must never be sent back: a denied break
        // used to restore the server's block (stone) instead of the real one.
        // Only a block that Lua set has a known correct id/meta.
        int originalId = 0;
        int originalMeta = 0;
        for (const ScriptedBlock& b : m_scriptedBlocks)
        {
            if (b.x == x && b.y == y && b.z == z)
            {
                originalId = b.id;
                originalMeta = b.meta;
                break;
            }
        }

        if (originalId != 0)
        {
            broadcastBlockUpdate(x, y, z, 0, 0);

            const std::string breaker = peer.name;
            std::thread([this, x, y, z, originalId, originalMeta, breaker]() {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                broadcastBlockUpdate(x, y, z, originalId, originalMeta);
                LogInfo("[MobileGame] block at (%d,%d,%d) respawned as id=%d meta=%d after denied break from %s",
                        x, y, z, originalId, originalMeta, breaker.c_str());
            }).detach();

            LogInfo("[MobileGame] break denied from %s at (%d,%d,%d) (id=%d), flashed block for 0.1 s",
                    peer.name.c_str(), x, y, z, blockId);
            return;
        }

        // Unknown block (not set by Lua): let the client revert its own
        // prediction, so the real block stays as it was.
        std::vector<ui8> fail;
        fail.push_back(0x61);
        putUvarint(fail, 0); // false
        putSvarint(fail, 1); // NOT_BREAKING
        send(sid, fail, true);
        LogInfo("[MobileGame] break denied from %s at (%d,%d,%d) (id=%d, no block data)",
                peer.name.c_str(), x, y, z, blockId);
        return;
    }

    // Use the scripted-block helper so the entry is removed from the replay
    // list as well. A plain packet leaves the old block in m_scriptedBlocks,
    // and every player that joins later sees the broken block again.
    addScriptedBlock(x, y, z, 0, 0);

    LogInfo("[MobileGame] finish break from %s at (%d,%d,%d) -> air (id=%d allowed)",
            peer.name.c_str(), x, y, z, blockId);
}

// The mobile client resolves a goods group name through its language table.
// Only the keys below exist in the client, so an alias such as
// "gui.shop.tab.diamond" (used by some map configs) is shown as raw text.
// Map it to a key the client can translate.
static std::string mobileShopGroupName(const std::string& name)
{
    if (name.empty())
        return "gui.shop.tab.others";

    // Keys defined by the mobile client language-key initializer.
    static const char* knownKeys[] = {
        "gui.shop.tab.tool",
        "gui.shop.tab.armor",
        "gui.shop.tab.arms",
        "gui.shop.tab.block",
        "gui.shop.tab.food",
        "gui.shop.tab.others",
        "gui.shop.tab.upgrade",
        "gui.shop.tab.color",
        "gui.shop.tab.wood",
        "gui.shop.tab.stone",
        "gui.shop.tab.metal",
        "gui.shop.tab.skill.book",
        "gui.shop.tab.skill.book.fragmentation",
        "gui.shop.tab.sell",
        "gui.shop.tab.equipment.set",
        "gui.shop.tab.enchantment"
    };
    for (const char* key : knownKeys)
        if (name == key)
            return name;

    // Aliases used by the PC/server language files but missing on mobile.
    if (name == "gui.shop.tab.diamond")
        return "gui.shop.tab.others";
    if (name == "gui.shop.tab.potion")
        return "gui.shop.tab.food";
    if (name == "gui.shop.tab.suit")
        return "gui.shop.tab.equipment.set";

    // Unknown key: the client would print the raw key. Fall back to a tab name
    // that it can translate.
    return "gui.shop.tab.others";
}

void MobileProtocol::addGoodsGroup(int category, const std::string& icon, const std::string& name)
{
    GoodsGroup g;
    g.index = (i32)m_goodsGroups.size();
    g.category = category;
    g.icon = icon;
    g.name = mobileShopGroupName(name);
    m_goodsGroups.push_back(g);
    LogInfo("[MobileGame] shop: added goods group %d (category=%d icon=%s name=%s)",
            g.index, category, icon.c_str(), g.name.c_str());
}

void MobileProtocol::addGoods(int category, const Good& good)
{
    // Find the group with this category.
    for (GoodsGroup& g : m_goodsGroups)
    {
        if (g.category != category)
            continue;
        Good gg = good;
        gg.index = (i32)g.goods.size();
        if (gg.uniqueId == 0)
            gg.uniqueId = m_nextGoodsUniqueId++;
        g.goods.push_back(gg);
        LogInfo("[MobileGame] shop: added goods to group category=%d (itemId=%d)",
                category, gg.itemId);
        return;
    }
    LogWarn("[MobileGame] shop: addGoods for unknown category %d", category);
}

void MobileProtocol::addRespawnGoods(const RespawnGood& good)
{
    RespawnGood g = good;
    if (g.index == 0 && m_respawnGoods.size() > 0)
        g.index = (i32)m_respawnGoods.size();
    if (g.uniqueId == -1)
        g.uniqueId = -1;
    m_respawnGoods.push_back(g);
    LogInfo("[MobileGame] shop: added respawn goods (time=%d)", g.time);
}

void MobileProtocol::sendShopTo(ui64 sid)
{
    // Built by hand: the shared Serializer writes string lengths as len, but
    // the mobile client reads them as len * 2.
    // GoodsGroup: i32 index, i32 category, String icon, String name, goods.
    // Goods: 9 x i32, String desc. The phone build has ONE string per good
    // (the desc/name language key), not the icon+desc pair of the desktop
    // build. Writing the extra icon string shifted every group and left the
    // shop list empty, so the toolbar cart stayed hidden.
    std::vector<ui8> pkt;
    pkt.push_back(0x42); // UpdateShop = 66

    putUvarint(pkt, (ui32)m_goodsGroups.size() * 2); // vector count (zigzag)
    for (const GoodsGroup& g : m_goodsGroups)
    {
        putSvarint(pkt, g.index);
        putSvarint(pkt, g.category);
        putString(pkt, g.icon);
        putString(pkt, g.name);
        putUvarint(pkt, (ui32)g.goods.size() * 2); // vector count (zigzag)
        for (const Good& gd : g.goods)
        {
            putSvarint(pkt, gd.uniqueId);
            putSvarint(pkt, gd.index);
            putSvarint(pkt, gd.itemId);
            putSvarint(pkt, gd.itemMeta);
            putSvarint(pkt, gd.itemNum);
            putSvarint(pkt, gd.coinId);
            putSvarint(pkt, gd.blockymodsPrice);
            putSvarint(pkt, gd.blockmanPrice);
            putSvarint(pkt, gd.limit);
            putString(pkt, gd.desc);
        }
    }
    putUvarint(pkt, (ui32)m_respawnGoods.size() * 2); // vector count (zigzag)
    for (const RespawnGood& rg : m_respawnGoods)
    {
        putSvarint(pkt, rg.uniqueId);
        putSvarint(pkt, rg.index);
        putSvarint(pkt, rg.time);
        putSvarint(pkt, rg.coinId);
        putSvarint(pkt, rg.blockymodsPrice);
        putSvarint(pkt, rg.blockmanPrice);
        putSvarint(pkt, rg.times);
    }

    send(sid, pkt, true);
    LogInfo("[MobileGame] -> shop to %llu (%zu groups, %zu respawn)",
            (unsigned long long)sid, m_goodsGroups.size(), m_respawnGoods.size());
}

void MobileProtocol::changeClothes(ui64 sid, const std::string& partName, int actorId)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
        return;
    Peer& peer = it->second;
    if (partName == "custom_hair") peer.hairId = actorId;
    else if (partName == "custom_face") peer.faceId = actorId;
    else if (partName == "clothes_tops") peer.topsId = actorId;
    else if (partName == "clothes_pants") peer.pantsId = actorId;
    else if (partName == "custom_shoes") peer.shoesId = actorId;
    else if (partName == "custom_glasses") peer.glassesId = actorId;
    else if (partName == "custom_scarf") peer.scarfId = actorId;
    else if (partName == "custom_wing") peer.wingId = actorId;
    else if (partName == "custom_hat") peer.hatId = actorId;
    else if (partName == "custom_decorate_hat") peer.decorateHatId = actorId;
    else if (partName == "custom_hand") peer.armId = actorId;
    else if (partName == "custom_tail") peer.tailId = actorId;
    else if (partName == "custom_wing_flag") peer.extraWingId = actorId;
    else if (partName == "custom_foot_halo") peer.footHaloId = actorId;
    else if (partName == "custom_back_effect") peer.backEffectId = actorId;
    else if (partName == "custom_crown") peer.crownId = actorId;
    else if (partName == "custom_head_effect") peer.headEffectId = actorId;
    else if (partName == "custom_bag") peer.bagId = actorId;
    sendUserAttr(sid);
}

void MobileProtocol::resetClothes(ui64 sid)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
        return;
    Peer& peer = it->second;
    peer.faceId = 0; peer.hairId = 0; peer.topsId = 0; peer.pantsId = 0; peer.shoesId = 0;
    peer.glassesId = 0; peer.scarfId = 0; peer.wingId = 0; peer.hatId = 0; peer.decorateHatId = 0;
    peer.armId = 0; peer.tailId = 0; peer.extraWingId = 0; peer.footHaloId = 0;
    peer.backEffectId = 0; peer.crownId = 0; peer.headEffectId = 0; peer.bagId = 0;
    sendUserAttr(sid);
}

void MobileProtocol::setPlayerTeam(ui64 sid, int team)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
        return;
    Peer& peer = it->second;
    peer.teamId = team;

    // S2CPacketChangePlayerTeam (id 62): ui64 platformUserId + i32 teamId.
    std::vector<ui8> pkt;
    pkt.push_back(0x3e);
    putSvarint64(pkt, (i64)peer.platformUserId);
    putSvarint(pkt, team);
    for (auto& entry : m_peers)
    {
        if (entry.second.entityId == 0)
            continue;
        send(entry.first, pkt, true);
    }
    LogInfo("[MobileGame] -> change player team %llu -> %d to %zu peer(s)",
            (unsigned long long)peer.platformUserId, team, m_peers.size());
}

void MobileProtocol::setPlayerMoney(ui64 sid, long long money)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
        return;
    Peer& peer = it->second;
    peer.money = money;
    sendCurrency(sid);
    LogInfo("[MobileGame] -> set cash %llu -> %lld", (unsigned long long)sid, (long long)money);
}

void MobileProtocol::sendCurrency(ui64 sid)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
        return;
    // UpdateCurrency (73): i64 currency. This is the value the toolbar cash
    // icon shows. NotifyGetMoney (79) only plays a sound; it does not set it.
    std::vector<ui8> pkt;
    pkt.push_back(73);
    putSvarint64(pkt, it->second.money >= 0 ? it->second.money : 0);
    send(sid, pkt, true);
}

void MobileProtocol::addPlayerMoney(ui64 sid, long long delta)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
        return;
    setPlayerMoney(sid, it->second.money + delta);
}

// Fire PlayerCurrencyChangeEvent(rakssid, money). The game script answers with
// player:onMoneyChange(), which copies the wallet into its own money field, so
// the cash bought in the app shop is also part of the data the script saves.
void MobileProtocol::notifyCurrencyChange(ui64 sid)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end() || it->second.inCurrencyNotify)
        return;

    lua_State* L = LuaEngine::getInstance()->getLuaState();
    if (!L)
        return;
    if (!luaEventBegin(L, "PlayerCurrencyChangeEvent"))
        return;

    it->second.inCurrencyNotify = true;
    lua_pushinteger(L, (lua_Integer)sid);
    lua_pushinteger(L, (lua_Integer)it->second.money);
    luaEventEnd(L, 2, 0, "PlayerCurrencyChangeEvent");
    it->second.inCurrencyNotify = false;
}

long long MobileProtocol::getPlayerMoney(ui64 sid)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
        return 0;
    return it->second.money;
}

void MobileProtocol::sendShowPersonalShop(ui64 sid)
{
    // Push the shop contents before showing the UI, otherwise the client opens
    // an empty shop (gui_appShop has no data to render) and it never appears.
    if (m_peers.find(sid) != m_peers.end())
        sendShopTo(sid);
    else
    {
        for (auto& entry : m_peers)
            if (entry.second.entityId != 0)
                sendShopTo(entry.first);
    }

    std::vector<ui8> pkt;
    pkt.push_back(0xac); // ShowPersonalShop = 172
    if (m_peers.find(sid) != m_peers.end())
        send(sid, pkt, true);
    else
    {
        for (auto& entry : m_peers)
            if (entry.second.entityId != 0)
                send(entry.first, pkt, true);
    }
    LogInfo("[MobileGame] -> show personal shop to %llu", (unsigned long long)sid);
}

void MobileProtocol::sendUserAttr(ui64 sid)
{
    auto it = m_peers.find(sid);
    if (it == m_peers.end())
        return;
    Peer& peer = it->second;
    std::vector<ui8> packet = buildUserAttr2018(peer);
    for (auto& entry : m_peers)
    {
        if (entry.second.entityId == 0)
            continue;
        send(entry.first, packet, true);
    }
}
