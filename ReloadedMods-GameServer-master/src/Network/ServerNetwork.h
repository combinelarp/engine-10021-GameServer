#pragma once
#include <memory>
#include <unordered_map>
#include <functional>

#include "TypeDef.h"
#include "Network/ServerNetworkCore.h"
#include "Network/ServerNetworkRecver.h"
#include "Network/ServerPacketSender.h"
#include "Network/ClientPeer.h"

class MobileProtocol;

class ServerNetwork {
public:
    static ServerNetwork* Instance();
    ServerNetwork(const char* ip, ui16 port);
    ~ServerNetwork();

    // lifecycle
    void host(ui32 maxSession);
    void logicTick();
    void flush();

    // players
    std::shared_ptr<ClientPeer> findPlayerByRakssid(ui64 sid);
    void foreachPlayer(std::function<void(std::shared_ptr<ClientPeer>)> cb);
    int getPlayerNumber() const;
    std::shared_ptr<ServerPacketSender> getSender() { return m_packetSender; }
    std::unordered_map<ui64, std::shared_ptr<ClientPeer>> getPlayers() { return m_players; }
    std::shared_ptr<MobileProtocol> getMobileProtocol() { return m_mobileProtocol; }

    // send
    void sendPacket(std::shared_ptr<DataPacket> packet, ui64 sid, bool immediate = true);
    void broadcastPacket(std::shared_ptr<DataPacket> packet);
    void broadCastEntityPacket(std::shared_ptr<DataPacket> packet) {
        broadcastPacket(packet);
    }

    // session
    void closeSession(std::shared_ptr<ClientPeer>& peer);

    // Packet-id numbering announced by the client during the version check.
    void setLegacyPacketIds(ui64 sid, bool legacy);

private:
    bool onConnect(ui64 sid);
    bool onDisconnect(ui64 sid);

private:
    std::shared_ptr<ServerNetworkCore> m_networkCore;
    std::shared_ptr<ServerNetworkRecver> m_networkRecver;
    std::shared_ptr<ServerPacketSender> m_packetSender;
    std::shared_ptr<MobileProtocol> m_mobileProtocol;

    std::unordered_map<ui64, std::shared_ptr<ClientPeer>> m_players;
    
    static ServerNetwork* s_instance;
};