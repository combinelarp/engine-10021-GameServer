#pragma once
#include "Entity/EntityTracker.h"
#include "Network/ServerNetwork.h"
#include "Object/Singleton.h"
#include "ServerConfig.h"

class World;
class Server : public Singleton<Server>
{
public:
    Server(ServerConfig* cfg/*const char* ip, ui16 port*/);

    bool start();
    void tick();
    void stop() { m_stopRequested = true; }
    bool isStopRequested() const { return m_stopRequested; }
    std::shared_ptr<ServerNetwork> getNetwork() { return m_network; }
    std::shared_ptr<EntityTracker> getEntityTracker() { return m_entityTracker; }
    ServerConfig* m_cfg;
    World* getWorld() { return m_world.get(); }

    void setGameType(const String& gameType) { m_gameType = gameType; }
    const String& getGameType() const { return m_gameType; }

private:
    std::shared_ptr<ServerNetwork> m_network;
    std::shared_ptr<EntityTracker> m_entityTracker;
    std::shared_ptr<World> m_world;
    String m_gameType = "g1014";
    bool m_stopRequested = false;
};