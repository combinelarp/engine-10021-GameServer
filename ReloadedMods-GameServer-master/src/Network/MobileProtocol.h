#pragma once
#ifndef __MOBILE_PROTOCOL_H__
#define __MOBILE_PROTOCOL_H__

#include <cstddef>
#include <functional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <map>
#include <vector>

#include "TypeDef.h"

// Game layer for the Blockman GO mobile client (v34_1), ported from
// raknet_offline_responder_celular_34_1.py.
//
// The transport (offline handshake, ACKs, splitting, reliability) is handled by
// the real RakNet library. This class only implements the application packets
// that the Python responder was handling manually:
//
//   <0x87> <pid> <payload>
//
// 0x87 is RaknetInstance::emNormalData (ID_USER_PACKET_ENUM + 1), i.e. it is the
// RakNet application packet id, not a second wrapper. RaknetInstance strips it
// before calling handlePacket() and re-adds it in sendGame(), so the bytes this
// class reads/writes start at <pid>. The legacy C++ protocol also uses 0x87 but
// writes the pid as two bytes (big endian); the mobile client writes one byte.
// RaknetInstance detects which one a session speaks and routes accordingly.
class MobileProtocol {
public:
    // data/len point at "<pid> <payload>" (the 0x87 wrapper is added by RakNet).
    using Sender = std::function<void(ui64 sid, const ui8* data, size_t len, bool ordered)>;

    explicit MobileProtocol(Sender sender);

    // Called for every game packet of a session that uses the mobile framing.
    void handlePacket(ui64 sid, const ui8* data, size_t len);

    // Drops per-player state (entity id, position, open id...).
    void onDisconnect(ui64 sid);

    // Relay a chat/system message to all mobile peers.
    void sendChatRelay(const std::string& senderName, const std::string& message);

    // Relay a chat/system message to one mobile peer.
    void sendChatRelayTo(ui64 sid, const std::string& senderName, const std::string& message);

    // Send a system notification (top/bottom/center) to a mobile peer.
    // chatType: 0 = chat message (shown in chat),
    //           1 = top notification, 2 = bottom notification,
    //           3 = center notification.
    void sendSystemNotification(ui64 sid, i32 chatType, const std::string& message);

    // Send a system notification to all mobile peers.
    void sendSystemNotificationToAll(i32 chatType, const std::string& message);
    void sendSelectRoleData(ui64 sid, const std::string& result);
    void teleportPlayer(ui64 sid, float x, float y, float z, float yaw = 0.f, float pitch = 0.f);
    // Team roster JSON for S2CPacketAllPlayerTeamInfo (id 61).
    void sendTeamInfo(const std::string& json);
    // Scripted world content that must be replayed to every joining client.
    void addScriptedBlock(int x, int y, int z, int id, int meta);
    int addMerchant(float x, float y, float z, float yaw, const std::string& name);
    void sendMerchantsTo(ui64 sid);
    // Spawn any other entity type (creature/monster, NPC, vehicle). `type` is
    // ENTITY_CREATE_TYPE_* and `param` is the creature id / vehicle id that the
    // client reads from the throwerId field.
    int addEntity(int type, float x, float y, float z, float yaw, int param, const std::string& name);
    void sendEntitiesTo(ui64 sid);
    void sendChestInventory(ui64 sid, i32 x, i32 y, i32 z);
    void sendEmptyChestInventory(ui64 sid, i32 x, i32 y, i32 z);
    // Shop tables. Mobile clients ignore UpdateShop (they use the merchant
    // CommodityGroups below), but the tables are kept for the legacy client.
    // The same tables are also translated into the merchant shop packet.
    struct Good { i32 uniqueId = 0; i32 index = 0; i32 itemId = 0; i32 itemMeta = 0; i32 itemNum = 0; i32 coinId = 0; i32 blockymodsPrice = 0; i32 blockmanPrice = 0; i32 limit = -1; std::string icon; std::string desc; };
    struct GoodsGroup { i32 index = 0; i32 category = 0; std::string icon; std::string name; std::vector<Good> goods; };
    struct RespawnGood { i32 uniqueId = -1; i32 index = 0; i32 time = 0; i32 coinId = 0; i32 blockymodsPrice = 0; i32 blockmanPrice = 0; i32 times = 0; };
    void addGoodsGroup(int category, const std::string& icon, const std::string& name);
    void addGoods(int category, const Good& good);
    void addRespawnGoods(const RespawnGood& good);
    void sendShopTo(ui64 sid);

    // True once the peer has completed login (so it can receive chat).
    bool hasPeer(ui64 sid) const;
    void changeClothes(ui64 sid, const std::string& partName, int actorId);
    void resetClothes(ui64 sid);
    void sendShowPersonalShop(ui64 sid);
         void setPlayerTeam(ui64 sid, int team);
     void setPlayerMoney(ui64 sid, long long money);
     void addPlayerMoney(ui64 sid, long long delta);
     long long getPlayerMoney(ui64 sid);
     // Tells the Lua game layer that the wallet cash changed, so its own money
     // copy (which it saves to the game DB) does not go stale.
     void notifyCurrencyChange(ui64 sid);
    void addCommodity(int index, int type, const Good& good);
    void changeCommodityList(i32 entityId, ui64 sid, int index);
    void sendUserAttr(ui64 sid);
public:
    // Inventory helpers exposed to the Lua bridge.
    void sendInventoryTo(ui64 sid);
    void giveItemTo(ui64 sid, int itemId, int count);
    void giveGunItemTo(ui64 sid, int itemId, int count, int clipBullet);
    void clearInventory(ui64 sid);
    void setGunMaxBullet(int gunId, int maxBullet);
    void setBulletCapacity(int bulletId, int capacity);
    bool hasInventoryItems(ui64 sid);
    struct Peer {
        std::string name = "Player";
        std::string openId;
        int entityId = 0;               // 0 == has not logged in yet
        // Real platform user id sent in C2SPacketLogin (netVersion follows the
        // name, then this id). Team JSON needs an exact, small integer.
        ui64 platformUserId = 0;
        // True once the peer sent the engine-version check, i.e. it speaks the
        // 2018 packet enum/layout rather than the legacy v34_1 one.
        bool modern2018 = false;
        bool hasPosition = false;
        float x = 0.f;
        float y = 0.f;
        float z = 0.f;
        float yaw = 0.f;
        float pitch = 0.f;
        // Peers to which the initial S2CPacket<12> spawn of this player was sent.
        // Re-sending it on every movement tick creates ghost/duplicate players.
        std::unordered_set<ui64> introducedTo;
        // Block the client started breaking; the break is only committed on
        // FinishBreakBlock, not on StartBreakBlock (2018 behaviour).
        bool hasBreakPos = false;
        int breakX = 0;
        int breakY = 0;
        int breakZ = 0;
        // Team id (1=police, 2=criminal in JailBreak), mirrored to clients via
        // S2CPacketChangePlayerTeam (id 62).
        int teamId = 0;
        // Vehicle the player is currently driving (0 = on foot). Tracked so we
        // can broadcast vehicle movement/state to other clients.
        int vehicleId = 0;
        // In-game money (cash) for JailBreak; mirrored to the client.
        long long money = 0;
        // Set while PlayerCurrencyChangeEvent runs, so a script that answers by
        // setting the currency cannot start another event in a loop.
        bool inCurrencyNotify = false;
        // Premium currency (BCubes / diamonds). InitMoney grants the starting
        // balance; it is persisted, deducted by shop purchases and pushed to
        // the client so the diamond wallet stays in sync.
        long long diamonds = 0;
        long long golds = 0;
        // Simple inventory (36 slots, hotbar first). The mobile client shows
        // the shop item only after it receives S2CPacketPlayerInventory (26).
        int invItem[36] = {};
        int invCount[36] = {};
        int invClip[36] = {};
        int invTotal[36] = {};
        // UpdateShop is sent again once the client is in the world, because the
        // login-time packet arrives before the client creates its shop object.
        bool shopSent = false;
        // Appearance ids mirrored in S2CPacketUserAttr.
        int faceId = 0, hairId = 0, topsId = 0, pantsId = 0, shoesId = 0;
        int glassesId = 0, scarfId = 0, wingId = 0, hatId = 0, decorateHatId = 0;
        int armId = 0, tailId = 0, extraWingId = 0, footHaloId = 0;
        int backEffectId = 0, crownId = 0, headEffectId = 0, bagId = 0;
        float skinR = 1.f, skinG = 1.f, skinB = 1.f, skinA = 1.f;
    };
private:

    // pid handlers (body starts after <pid>)
    void handleLogin(ui64 sid, const ui8* body, size_t len);
    void handleCheckCSVersion(ui64 sid, const ui8* body, size_t len);
    void handleLogin2018(ui64 sid, const ui8* body, size_t len);
    void completeLogin(ui64 sid, const std::string& openId, const std::string& name);
    void handlePosition(ui64 sid, const ui8* body, size_t len);
    void handleChat(ui64 sid, const ui8* body, size_t len);
    void handlePlayerAction(ui64 sid, const ui8* body, size_t len);
    void handleSelectRole(ui64 sid, const ui8* body, size_t len);
    void handleBlockBreak(ui64 sid, const ui8* body, size_t len);
    void handleBlockAction(ui64 sid, const ui8* body, size_t len);
    void handleActivateBlock(ui64 sid, const ui8* body, size_t len);
    void toggleDoor(int x, int y, int z);
    void handleChestOpen(ui64 sid, const ui8* body, size_t len);

    // One stack inside a scripted (Lua) chest. `slot` is the 0-based index the
    // Lua inventory proxy used with initByItem.
    struct ChestItem { int slot; int id; int num; int meta; };
    bool tryOpenLuaChest(ui64 sid, i32 x, i32 y, i32 z);
    void handleExchangeItemStack(ui64 sid, const ui8* body, size_t len);
    void sendLuaChestContents(ui64 sid, i32 x, i32 y, i32 z,
                              const std::vector<ChestItem>& items);

    // outgoing packets
    void sendLoginResponse(ui64 sid, Peer& peer, const std::vector<std::string>& playerNames);
    // S2CPacketInitMoney (id 69). The client ignores it until its wallet exists,
    // so it is also sent again when the client says its world is ready.
    void sendInitMoney(ui64 sid);
    // Push the current diamond/gcube wallet to the client (re-sends InitMoney
    // with the live balance) so diamond purchases are reflected.
    void sendDiamonds(ui64 sid);
    void sendCurrency(ui64 sid);
    void broadcastNewPlayer(ui64 newSid, Peer& newPeer);
    void notifyNewPeerOfExistingPlayers(ui64 newSid);
    void broadcastPositionUpdate(ui64 movingSid, Peer& movingPeer);
    void broadcastBlockUpdate(int x, int y, int z, int id, int meta);
    void confirmBlockBreak(ui64 sid, const Peer& peer);

    // S2CPacketUpdateMerchant (mobile id 48). The mobile client builds the shop
    // tabs from the merchant's CommodityGroups, not from the UpdateShop table,
    // so every merchant needs this packet or the shop has no buttons.
         void sendMerchantShopTo(ui64 sid, i32 entityId, const std::string& nameLang, int index = -1);
    bool giveItem(Peer& peer, int itemId, int count);
    void handleBuyCommodity(ui64 sid, const ui8* body, size_t bodyLen, bool freeCommodity);
    void handleBuyGoods(ui64 sid, const ui8* body, size_t bodyLen);

    // Vehicle (car) handling. The mobile client sends these on the same pid
    // numbers as the 2018 C2SPacketType enum.
    void handleVehicleMovement(ui64 sid, const ui8* body, size_t bodyLen);
    void handleTakeVehicle(ui64 sid, const ui8* body, size_t bodyLen);
    void handleLeaveVehicle(ui64 sid, const ui8* body, size_t bodyLen);
    void handleLockVehicle(ui64 sid, const ui8* body, size_t bodyLen);
    void handleVehicleAction(ui64 sid, const ui8* body, size_t bodyLen);
    void handleBuyVehicle(ui64 sid, const ui8* body, size_t bodyLen);
    void handleSpawnVehicle(ui64 sid, const ui8* body, size_t bodyLen);
    // C2S SendPlayerRotation (83): the left/right and up/down head angles
    // as two float32 values. Broadcast them so other players see the head turn.
    void handlePlayerRotation(ui64 sid, const ui8* body, size_t bodyLen);
    // C2S GunFireResult (33): relay the shot to the other players as
    // S2CPacketSyncGunFireResult (70) so they see the bullets and hit effects.
    void handleGunFire(ui64 sid, const ui8* body, size_t bodyLen);
    // Save/load the player's wallet + inventory in the local SQLite DB.
    void savePlayerData(ui64 sid);
    bool loadPlayerData(ui64 sid);

    // expected MTU / position fallbacks
    void getSpawn(int& x, int& y, int& z) const;

    void send(ui64 sid, const std::vector<ui8>& packet, bool ordered = true);

private:
    Sender m_send;
    std::unordered_map<ui64, Peer> m_peers;
    std::unordered_map<int, int> m_gunMaxBullet;
    std::unordered_map<int, int> m_bulletCapacity;
    int m_nextEntityId = 1;             // entity ids are handed out per login

    struct ScriptedBlock { int x, y, z, id, meta; };
    std::vector<ScriptedBlock> m_scriptedBlocks;
    struct MerchantSpawn { int entityId; float x, y, z, yaw; std::string name; };
    std::vector<MerchantSpawn> m_merchants;
    struct EntitySpawn { int entityId; int type; int param; float x, y, z, yaw; std::string name; };
    std::vector<EntitySpawn> m_entities;
    int m_nextNpcEntityId = 100000;

    // Tracked vehicles spawned by players. Keyed by server entity ID (entId),
    // which is what the client sends in TakeVehicle/LockVehicle/VehicleMovement
    // (via DataCache::getServerId).
    struct Vehicle { int entityId = 0; int carId = 0; ui64 ownerSid = 0; float x = 0, y = 0, z = 0, yaw = 0; bool locked = false; };
    std::map<int, Vehicle> m_vehicles;
    int m_nextVehicleEntityId = 50000;

    // S2CEntitySpawnCommonPacket (S2CPacketType::SpawnVehicle, id 11).
    std::vector<ui8> buildSpawnCommon(int entityId, int type, float x, float y,
                                      float z, float yaw, int param) const;
    // Shop state (global shop, UpdateShop id 66).
    std::vector<GoodsGroup> m_goodsGroups;
    std::vector<RespawnGood> m_respawnGoods;
    int m_nextGoodsUniqueId = 1;
    // Per-commodity-list goods (keyed by index from changeCommodityList).
    std::map<int, std::vector<GoodsGroup>> m_merchantCommodities;
    // Last commodity index chosen per (merchant entityId, player sid).
    std::map<int, std::map<ui64, int>> m_merchantCommodityIndex;
    // Contents of scripted chests, keyed by block position, so taking an item
    // (C2S ExchangeItemStack) updates what the player sees.
    std::map<std::string, std::vector<ChestItem>> m_openChests;
};

#endif // __MOBILE_PROTOCOL_H__
