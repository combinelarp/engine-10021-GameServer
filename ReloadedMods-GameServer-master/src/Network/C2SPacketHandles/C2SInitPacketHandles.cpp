#include "C2SInitPacketHandles.h"
#include "Network/ClientPeer.h"
#include "Network/MobileProtocol.h"
#include "Network/ServerNetwork.h"
#include "Core.h"
#include "Network/protocol/S2CPackets.h"
#include "Server.h"
#include "Entity/Entity.h"
#include "World/World.h"
#include "Enums/ItemID.h"
#include "Enums/BlockID.h"

#include "Lua/LuaEngine.h"
#include "Lua/LuaStubs.h"

extern "C" {
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
}

#define I64FMT "%lld"
#define U64FMT "%llu"

// First engine version that ships the post-2018 packet enum (the one this
// server uses).  Older clients need the PlayerInventory..ChangePlayerInfo ids
// shifted down by two (see RaknetInstance::mapLegacyS2CPacketId).
static const int MODERN_CLIENT_MIN_VERSION = 10039;

static int lua_nop(lua_State* L) { return 0; }

static void pushInventoryProxy(lua_State* L, ui64 rakssid) {
    lua_newtable(L);
    lua_newtable(L);
    lua_pushcclosure(L, lua_nop, 0);
    lua_setfield(L, -2, "__index");
    lua_setmetatable(L, -2);

    // addItem(id, num, damage): delegate to the mobile protocol.
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        int base = lua_istable(L, 1) ? 2 : 1;
        int itemId = (int)luaL_optinteger(L, base, 0);
        int count = (int)luaL_optinteger(L, base + 1, 1);
        if (count <= 0) count = 1;
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (mp) { mp->giveItemTo(id, itemId, count); mp->sendInventoryTo(id); }
        return 0;
    }, 1);
    lua_setfield(L, -2, "addItem");

    // addItemStackToInventory(itemStack, isReverse): extract id/size from table.
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        // arg table location: skip leading self when called as a method
        int tblIdx = (lua_istable(L, 1) && lua_istable(L, 2)) ? 2 : 1;
        int itemId = 0, count = 1;
        if (lua_istable(L, tblIdx)) {
            lua_getfield(L, tblIdx, "id"); itemId = (int)lua_tointeger(L, -1); lua_pop(L, 1);
            lua_getfield(L, tblIdx, "size");
            if (lua_isnil(L, -1)) { lua_pop(L, 1); lua_getfield(L, tblIdx, "num"); }
            count = (int)lua_tointeger(L, -1); lua_pop(L, 1);
            if (count <= 0) count = 1;
        }
        if (itemId != 0) {
            auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
            if (mp) { mp->giveItemTo(id, itemId, count); mp->sendInventoryTo(id); }
        }
        return 0;
    }, 1);
    lua_setfield(L, -2, "addItemStackToInventory");

    // addItemToInventory(id, num, damage)
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        int base = lua_istable(L, 1) ? 2 : 1;
        int itemId = (int)luaL_optinteger(L, base, 0);
        int count = (int)luaL_optinteger(L, base + 1, 1);
        if (count <= 0) count = 1;
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (mp) { mp->giveItemTo(id, itemId, count); mp->sendInventoryTo(id); }
        return 0;
    }, 1);
    lua_setfield(L, -2, "addItemToInventory");

    // clear: wipe the mobile peer's 36-slot inventory and push it.
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (mp) { mp->clearInventory(id); mp->sendInventoryTo(id); }
        return 0;
    }, 1);
    lua_setfield(L, -2, "clear");

    const char* methods[] = {
        "getItemNum", "removeItem", "getInventoryEnderChest",
        "setItemStackInfo", "setItem", "getItem", NULL
    };
    for (int i = 0; methods[i]; i++) {
        lua_pushcclosure(L, lua_nop, 0);
        lua_setfield(L, -2, methods[i]);
    }
    // getItemStackInfo(index) must return a table; InventoryUtil reads fields
    // from it unconditionally. An empty slot is id=0, meta=0, num=0.
    lua_pushcclosure(L, [](lua_State* L) -> int {
        lua_newtable(L);
        lua_pushinteger(L, 0); lua_setfield(L, -2, "id");
        lua_pushinteger(L, 0); lua_setfield(L, -2, "meta");
        lua_pushinteger(L, 0); lua_setfield(L, -2, "num");
        return 1;
    }, 0);
    lua_setfield(L, -2, "getItemStackInfo");
}

static void pushEntityProxy(lua_State* L, ui64 rakssid) {
    lua_newtable(L);
    lua_newtable(L);
    lua_pushcclosure(L, lua_nop, 0);
    lua_setfield(L, -2, "__index");
    lua_setmetatable(L, -2);

    // getInventory
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        pushInventoryProxy(L, id);
        return 1;
    }, 1);
    lua_setfield(L, -2, "getInventory");

    // getInventoryEnderChest
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        pushInventoryProxy(L, id);
        return 1;
    }, 1);
    lua_setfield(L, -2, "getInventoryEnderChest");

    // getFoodStats
    lua_pushcclosure(L, [](lua_State* L) -> int {
        lua_newtable(L);
        lua_pushcclosure(L, lua_nop, 0);
        lua_setfield(L, -2, "setFoodLevel");
        lua_pushcclosure(L, [](lua_State* L) -> int { lua_pushinteger(L, 20); return 1; }, 0);
        lua_setfield(L, -2, "getFoodLevel");
        return 1;
    }, 0);
    lua_setfield(L, -2, "getFoodStats");

    // hashCode / entityId
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        lua_pushinteger(L, (lua_Integer)lua_tointeger(L, lua_upvalueindex(1)));
        return 1;
    }, 1);
    lua_setfield(L, -2, "hashCode");

    // addItem(id, num, damage): grant an item to the mobile player's inventory
    // and push the updated inventory (packet 26) so it shows up in the hotbar.
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        int base = lua_istable(L, 1) ? 2 : 1;
        int itemId = (int)luaL_optinteger(L, base, 0);
        int count = (int)luaL_optinteger(L, base + 1, 1);
        if (count <= 0) count = 1;
        LogInfo("[MobileGame] entityProxy:addItem sid=%llu itemId=%d count=%d",
                (unsigned long long)id, itemId, count);
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (mp)
        {
            mp->giveItemTo(id, itemId, count);
            mp->sendInventoryTo(id);
        }
        return 0;
    }, 1);
    lua_setfield(L, -2, "addItem");

    // addGunItem(id, num, damage, bullets, isReverse): grant a gun with ammo.
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        int base = lua_istable(L, 1) ? 2 : 1;
        int itemId = (int)luaL_optinteger(L, base, 0);
        int count = (int)luaL_optinteger(L, base + 1, 1);
        if (count <= 0) count = 1;
        int bullets = (int)luaL_optinteger(L, base + 3, 0);
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (mp)
        {
            mp->giveGunItemTo(id, itemId, count, bullets);
            mp->sendInventoryTo(id);
        }
        return 0;
    }, 1);
    lua_setfield(L, -2, "addGunItem");

    // equipArmor(id, damage): grant an armor piece as an item.
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        int base = lua_istable(L, 1) ? 2 : 1;
        int itemId = (int)luaL_optinteger(L, base, 0);
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (mp && itemId != 0)
        {
            mp->giveItemTo(id, itemId, 1);
            mp->sendInventoryTo(id);
        }
        return 0;
    }, 1);
    lua_setfield(L, -2, "equipArmor");

    // clearInv(): wipe the mobile inventory.
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (mp) { mp->clearInventory(id); mp->sendInventoryTo(id); }
        return 0;
    }, 1);
    lua_setfield(L, -2, "clearInv");

    // changeClothes / resetClothes: update the peer's appearance and broadcast
    // S2CPacketUserAttr (id 54) so other clients see the new skin/uniform.
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        const char* part = luaL_optstring(L, 2, "");
        int actorId = (int)luaL_optinteger(L, 3, 0);
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (mp && part) mp->changeClothes(id, part, actorId);
        return 0;
    }, 1);
    lua_setfield(L, -2, "changeClothes");

    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (mp) mp->resetClothes(id);
        return 0;
    }, 1);
    lua_setfield(L, -2, "resetClothes");

    // setTeam: update the peer's team and broadcast ChangePlayerTeam (id 62)
    // so the client sets its own (and others') teamId, which gates door
    // access (door.csv Camp/KeyId).
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        int team = (int)luaL_optinteger(L, 2, 0);
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (mp) mp->setPlayerTeam(id, team);
        return 0;
    }, 1);
    lua_setfield(L, -2, "setTeam");

    // getCurrency: return the peer's stored in-game money.
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        long long money = 0;
        if (mp) money = mp->getPlayerMoney(id);
        lua_pushinteger(L, (lua_Integer)money);
        return 1;
    }, 1);
    lua_setfield(L, -2, "getCurrency");

    // setCurrency: store and push money to the client.
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        long long money = (long long)luaL_optinteger(L, 2, 0);
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (mp) mp->setPlayerMoney(id, money);
        return 0;
    }, 1);
    lua_setfield(L, -2, "setCurrency");

    // addCurrency: add to stored money and push.
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        long long delta = (long long)luaL_optinteger(L, 2, 0);
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (mp) mp->addPlayerMoney(id, delta);
        return 0;
    }, 1);
    lua_setfield(L, -2, "addCurrency");

    // subCurrency: take money away and push the new balance. Clamped at 0 so a
    // script can never put the wallet into the negative (the client hides the
    // cash icon when it is negative).
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        long long delta = (long long)luaL_optinteger(L, 2, 0);
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (mp) {
            long long next = mp->getPlayerMoney(id) - delta;
            if (next < 0) next = 0;
            mp->setPlayerMoney(id, next);
        }
        return 0;
    }, 1);
    lua_setfield(L, -2, "subCurrency");

    // generic no-op methods
    const char* methods[] = {
        "addNightVisionPotionEffect",
        "removeItem", "setEntityHealth", "heal", "updateExp",
        "getPosition", "getYaw", "setPositionAndRotation", "getSex",
        "isWatchMode", "setAllowFlying", "changeMaxHealth", "getMaxHealth",
        "getDiamond", "getGold", "setUnlockedCommodities", "addBackpackCapacity",
        "subBackpackCapacity", "resetBackpack", "setArmItem", "fillInvetory",
        "fillEnderInvetory", "addEffect", "removeEffect", "clearEffects",
        "setRespawnPos", "teleportPos", "teleportPosWithYaw", "playSkillEffect", "sendSkillEffect", "getDefence",
        "getAttack",         "addVehicles", "addOwnVehicle", "syncOwnVehicle", "leaveVehicle", "consumeDiamonds",
        "isVisitor", "setPersonalShopArea", "setOnFrozen", "setOnFire",
        "addCustomEffect", "getRanch", "getBirdSimulator", "setBagInfo",
        "setBirdConvert", "addEchantmentItem", "addEchantmentsItem",
        "replaceItem", "addGunDamage", "addGunBulletNum", "subGunRecoil",
        "changeHeart", "setSpeedAddition", "setSpeedAdditionLevel", "changeSwitchableProps", "changeUpgradeProps", "getItemNumById", "getHeldItemId",
        "getFoodLevel", "setFoodLevel",         "setShowName", NULL
    };
    for (int i = 0; methods[i]; i++) {
        lua_pushcclosure(L, lua_nop, 0);
        lua_setfield(L, -2, methods[i]);
    }

    // getHealth must return a number (BasePlayer:getHealth uses it every tick).
    lua_pushcclosure(L, [](lua_State* L) -> int {
        lua_pushnumber(L, 20.0);
        return 1;
    }, 0);
    lua_setfield(L, -2, "getHealth");

    // getPosition returns a table
    lua_pushcclosure(L, [](lua_State* L) -> int {
        lua_newtable(L);
        lua_pushinteger(L, 0); lua_setfield(L, -2, "x");
        lua_pushinteger(L, 0); lua_setfield(L, -2, "y");
        lua_pushinteger(L, 0); lua_setfield(L, -2, "z");
        return 1;
    }, 0);
    lua_setfield(L, -2, "getPosition");
}

static void pushClientPeer(lua_State* L, ui64 rakssid) {
    lua_newtable(L);

    // getRakssid
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        lua_pushinteger(L, lua_tointeger(L, lua_upvalueindex(1)));
        return 1;
    }, 1);
    lua_setfield(L, -2, "getRakssid");

    // getPlatformUserId
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        auto cp = Server::Instance()->getNetwork()->findPlayerByRakssid(id);
        if (cp) lua_pushinteger(L, (lua_Integer)cp->getPlatformUserId());
        else lua_pushinteger(L, 0);
        return 1;
    }, 1);
    lua_setfield(L, -2, "getPlatformUserId");

    // getName
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        auto cp = Server::Instance()->getNetwork()->findPlayerByRakssid(id);
        if (cp) lua_pushstring(L, cp->getName().c_str());
        else lua_pushstring(L, "");
        return 1;
    }, 1);
    lua_setfield(L, -2, "getName");

    // getEntityPlayer
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        pushEntityProxy(L, id);
        return 1;
    }, 1);
    lua_setfield(L, -2, "getEntityPlayer");

    // sendLoginResult
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        auto cp = Server::Instance()->getNetwork()->findPlayerByRakssid(id);
        if (cp) {
            bool suc = lua_toboolean(L, 1);
            int teamId = (int)luaL_optinteger(L, 2, 0);
            const char* teamName = luaL_optstring(L, 3, "");
            int curPlayer = (int)luaL_optinteger(L, 4, 0);
            int maxPlayer = (int)luaL_optinteger(L, 5, 16);
            cp->sendLoginResult(suc, teamId, teamName, curPlayer, maxPlayer);
        }
        return 0;
    }, 1);
    lua_setfield(L, -2, "sendLoginResult");

    // setShowName
    lua_pushinteger(L, (lua_Integer)rakssid);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 id = (ui64)lua_tointeger(L, lua_upvalueindex(1));
        auto cp = Server::Instance()->getNetwork()->findPlayerByRakssid(id);
        if (cp) {
            // Called as clientPeer:setShowName(name, targetId), so skip self.
            int nameIdx = lua_istable(L, 1) ? 2 : 1;
            const char* name = luaL_optstring(L, nameIdx, "");
            ui64 targetId = (ui64)luaL_optinteger(L, nameIdx + 1, 0);
            cp->setShowName(name, targetId);
        }
        return 0;
    }, 1);
    lua_setfield(L, -2, "setShowName");

    // setRespawnPos (no-op to avoid crash)
    lua_pushcclosure(L, lua_nop, 0);
    lua_setfield(L, -2, "setRespawnPos");
}

void C2SInitPacketHandles::handlePacket(std::shared_ptr<ClientPeer>& clientPeer, std::shared_ptr<C2SPacketLogin>& packet)
{
    if (!clientPeer) {
        LogError("C2SPacketLogin clientPeer is nullptr, platform uid " U64FMT ", name %s",
            packet->m_platformUserId, packet->m_gameToken.c_str());
        return;
    }

    if (clientPeer->hasLogon() && clientPeer->getPlatformUserId() == packet->m_platformUserId) {
        LogError("C2SPacketLogin , recv same login packet twice, session id " U64FMT ", platform uid " U64FMT ", name %s",
            clientPeer->getRakssid(), packet->m_platformUserId, packet->m_gameToken.c_str());
        return;
    }

    {
        clientPeer->setPlatformUserId(packet->m_platformUserId);
        if (!packet->m_language.empty())
            clientPeer->setLanguage(packet->m_language);
        clientPeer->setShowName(packet->m_gameToken);
        clientPeer->setName(packet->m_gameToken);

        EntityPlayerMP *pPlayer = new EntityPlayerMP(packet->m_gameToken.c_str(), clientPeer->getPlatformUserId(), clientPeer->getRakssid());
        auto cfg = Server::Instance()->m_cfg;
        auto world = Server::Instance()->getWorld();
        pPlayer->position.set(cfg->spawnPosX, cfg->spawnPosY, cfg->spawnPosZ);
        pPlayer->world = world;
        world->addEntity(pPlayer);

        clientPeer->setEntityPlayer(pPlayer);
        if (pPlayer->firstSpawn) {
            pPlayer->clearLoadedChunks();
            pPlayer->firstSpawn = false;
        }
        Server::Instance()->getEntityTracker()->trackEntity(pPlayer);
        auto sender = Server::Instance()->getNetwork()->getSender();
        sender->sendGameInfo(clientPeer->getRakssid(), pPlayer->entityId, { cfg->spawnPosX, cfg->spawnPosY, cfg->spawnPosZ },
            false, 0, Server::Instance()->getGameType(), 0);
        // GameInfo creates the client-side world, so terrain must follow it.
        // Sending UpdateBlocks first made the client discard/ignore the ground
        // and fall through the empty world.
        world->updatePlayerChunks(pPlayer);
        LogInfo("C2SPacketLogin token correct, session id " U64FMT ", platform uid " U64FMT ", name %s",
            clientPeer->getRakssid(), packet->m_platformUserId, packet->m_gameToken.c_str());

        clientPeer->login();

        // Trigger Lua dynamic attr + login + first spawn, matching the 2018 flow
        // where ClientPeer::login() invokes PlayerLoginEvent and the handler then
        // fires PlayerFirstSpawnEvent.
        {
            lua_State* L = LuaEngine::getInstance()->getLuaState();
            int team = (Server::Instance()->getNetwork()->getPlayers().size() % 2) + 1;

            if (luaEventBegin(L, "PlayerDynamicAttrEvent")) {
                lua_pushinteger(L, (lua_Integer)packet->m_platformUserId);
                lua_pushinteger(L, 0);
                lua_pushinteger(L, team);
                lua_pushinteger(L, 1001);
                lua_pushboolean(L, 1);
                lua_pushinteger(L, 0);
                luaEventEnd(L, 6);
            }

            if (luaEventBegin(L, "PlayerLoginEvent")) {
                pushClientPeer(L, clientPeer->getRakssid());
                luaEventEnd(L, 1);
            }

            if (luaEventBegin(L, "PlayerFirstSpawnEvent")) {
                pushClientPeer(L, clientPeer->getRakssid());
                luaEventEnd(L, 1);
            }

            // Without Lua scripts nothing would ever confirm the login.
            if (!LuaEngine::getInstance()->isLoadSuc()) {
                sender->sendLoginResult(clientPeer->getRakssid(), 0);
            }
        }

        auto gs = std::make_shared<S2CPacketGameStatus>();
        gs->m_status = 1;
        ServerNetwork::Instance()->sendPacket(gs, clientPeer->getRakssid(), true);
        auto af = std::make_shared<S2CPacketSetAllowFlying>();
        af->allowFlying = 1;
        ServerNetwork::Instance()->sendPacket(af, clientPeer->getRakssid(), true);
    }
}

void C2SInitPacketHandles::handleMobileLogin(ui64 rakssid, const String& name, ui64 platformUserId)
{
    auto clientPeer = Server::Instance()->getNetwork()->findPlayerByRakssid(rakssid);
    if (!clientPeer || clientPeer->hasLogon())
        return;

    clientPeer->setPlatformUserId(platformUserId);
    clientPeer->setShowName(name);
    clientPeer->setName(name);

    if (!clientPeer->getEntityPlayer())
    {
        EntityPlayerMP* pPlayer = new EntityPlayerMP(name.c_str(), platformUserId, rakssid);
        auto cfg = Server::Instance()->m_cfg;
        auto world = Server::Instance()->getWorld();
        pPlayer->position.set(cfg->spawnPosX, cfg->spawnPosY, cfg->spawnPosZ);
        pPlayer->world = world;
        world->addEntity(pPlayer);
        // Mobile clients do not consume RakNet chunk packets; sending them here
        // blocks the network thread and freezes the client before spawn.
        // world->updatePlayerChunks(pPlayer);
        clientPeer->setEntityPlayer(pPlayer);
        if (pPlayer->firstSpawn) {
            pPlayer->clearLoadedChunks();
            pPlayer->firstSpawn = false;
        }
        Server::Instance()->getEntityTracker()->trackEntity(pPlayer);
    }

    // Deliberately no ClientPeer::login(): it would send C++ login/spawn
    // packets to a mobile session that speaks a different wire format.
    clientPeer->markLogon();
    LogInfo("mobile login registered in game layer, sid " U64FMT ", name %s", rakssid, name.c_str());

    lua_State* L = LuaEngine::getInstance()->getLuaState();
    int team = (Server::Instance()->getNetwork()->getPlayers().size() % 2) + 1;

    if (luaEventBegin(L, "PlayerDynamicAttrEvent")) {
        lua_pushinteger(L, (lua_Integer)platformUserId);
        lua_pushinteger(L, 0);
        lua_pushinteger(L, team);
        lua_pushinteger(L, 1001);
        lua_pushboolean(L, 1);
        lua_pushinteger(L, 0);
        luaEventEnd(L, 6, 0, "PlayerDynamicAttrEvent");
    }

    if (luaEventBegin(L, "PlayerLoginEvent")) {
        pushClientPeer(L, rakssid);
        luaEventEnd(L, 1, 0, "PlayerLoginEvent");
    }

    if (luaEventBegin(L, "PlayerFirstSpawnEvent")) {
        pushClientPeer(L, rakssid);
        luaEventEnd(L, 1, 0, "PlayerFirstSpawnEvent");
    }

    if (luaEventBegin(L, "PlayerReadyEvent")) {
        // BaseListener.onPlayerReady(rakssid) expects the rakssid (number), not
        // a client-peer table: it resolves the player via PlayerManager and only
        // then invokes the registered callback (JailBreak's onPlayerReady).
        lua_pushinteger(L, (lua_Integer)rakssid);
        luaEventEnd(L, 1, 0, "PlayerReadyEvent");
    }

    // Do not fabricate items. Send the current inventory (empty or granted by
    // the game) so the client UI initializes.
    if (auto mp = Server::Instance()->getNetwork()->getMobileProtocol())
    {
        mp->sendInventoryTo(rakssid);
    }
}

void C2SInitPacketHandles::handlePacket(std::shared_ptr<ClientPeer>& clientPeer,
    std::shared_ptr<C2SPacketRebirth>& packet)
{
    if (!clientPeer)
        return;

    EntityPlayerMP* player = clientPeer->getEntityPlayer();
    if (!player) {
        LogError("recv C2SPacketRebirth before login, session id " U64FMT, clientPeer->getRakssid());
        return;
    }

    auto cfg = Server::Instance()->m_cfg;
    player->setPosition(cfg->spawnPosX, cfg->spawnPosY, cfg->spawnPosZ);

    lua_State* L = LuaEngine::getInstance()->getLuaState();
    if (luaEventBegin(L, "PlayerRespawnEvent")) {
        pushClientPeer(L, clientPeer->getRakssid());
        luaEventEnd(L, 1);
    }
}

void C2SInitPacketHandles::handlePacket(std::shared_ptr<ClientPeer>& clientPeer,
    std::shared_ptr<C2SPacketCheckCSVersion>& packet)
{
    if (!clientPeer) {
        LogError("C2SPacketCheckCSVersion clientPeer is nullptr, return");
        return;
    }

    // Pick the packet numbering this client speaks before any join packet is
    // sent.  A 2018+ client uses the current enum and must not get the legacy
    // -2 shift, otherwise it decodes LoginResult/UserIn with the wrong layout
    // and crashes while joining.
    const int remapOverride = Server::Instance()->m_cfg->legacyPacketRemap;
    const bool legacyPacketIds = remapOverride >= 0
        ? (remapOverride != 0)
        : (packet->m_version < MODERN_CLIENT_MIN_VERSION);
    ServerNetwork::Instance()->setLegacyPacketIds(clientPeer->getRakssid(), legacyPacketIds);
    LogInfo("C2SPacketCheckCSVersion clientVersion=%d serverVersion=%d -> %s packet ids",
        packet->m_version, MODERN_CLIENT_MIN_VERSION,
        legacyPacketIds ? "legacy" : "current");

    // Engine-version check is bypassed: always succeed and echo the client's
    // own version back, so any client build proceeds to Login regardless of
    // the version it reports.
    auto resultPacket = std::make_shared<S2CPacketCheckCSVersionResult>();
    resultPacket->m_success = true;
    resultPacket->m_serverVersion = packet->m_version;
    LogInfo("C2SPacketCheckCSVersion bypass: clientVersion=%d accepted", packet->m_version);
    ServerNetwork::Instance()->sendPacket(resultPacket, clientPeer->getRakssid(), true);
}