#pragma once

#include <functional>
#include <unordered_map>
#include <memory>

#include <RakPeerInterface.h>
#include <MessageIdentifiers.h>
#include <BitStream.h>

#include "Session.h"
#include "Network/protocol/DataPacket.h"
#include "TypeDef.h"

class RaknetInstance {
public:
    enum GAME_DATA_ID {
        emNormalData   = ID_USER_PACKET_ENUM + 1,
        emCompressData
    };

public:
    RaknetInstance(const char* ip, ui16 port);
    ~RaknetInstance();

    bool listen(int maxPlayers);
    void tick();

    void send(std::shared_ptr<DataPacket> packet, ui64 sid, bool immediate = true);
    void flush(ui64 sid = 0);

    void recv(std::function<void(std::shared_ptr<DataPacket>)> cb);

    // Mobile (v34_1) game packets: "<0x87><pid byte><payload>".
    // data/len exclude the 0x87 wrapper.
    void setGameCallback(std::function<void(ui64, const ui8*, size_t)> cb) {
        m_gameCallback = std::move(cb);
    }
    void sendGame(ui64 sid, const void* data, size_t len, bool ordered = true);
    bool isMobileSession(ui64 sid) const;

    // Selects the packet numbering used for C++ (non-mobile) sessions.
    // Legacy clients (1.2.4) need the ids in PlayerInventory..ChangePlayerInfo
    // shifted down by two; 2018+ clients use the current enum as-is.
    void setLegacyPacketIds(ui64 sid, bool legacy);
    
    std::function<bool(ui64)> m_onConnect;
    std::function<bool(ui64)> m_onDisconnect;
    
    void setConnectCallback(std::function<bool(ui64)> cb) {
        m_onConnect = cb;
    }
    
    void setDisconnectCallback(std::function<bool(ui64)> cb) {
        m_onDisconnect = cb;
    }
    void disconnect(ui64 sid);

private:
    void handlePacket(RakNet::Packet* p);
    void handleNormal(RakNet::Packet* p);
    void handleCompressed(RakNet::Packet* p);

    ui64 addrToSid(const RakNet::SystemAddress& addr);

private:
    RakNet::RakPeerInterface* m_peer;
    char m_ip[32];
    ui16 m_port;

    std::unordered_map<ui64, Session> m_sessions;
    std::function<void(std::shared_ptr<DataPacket>)> m_recvCallback;
    std::function<void(ui64, const ui8*, size_t)> m_gameCallback;
};