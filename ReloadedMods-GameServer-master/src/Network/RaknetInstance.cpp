#include "Core.h"
#include "RaknetInstance.h"
#include "protocol/DataPacketFactory.h"
#include <cstring>
#include <iostream>
#include <arpa/inet.h>
#include <unistd.h>

using namespace RakNet;

namespace {
// The bundled 1.2.4 C++ client predates the 2018 packet enum.  Its
// PlayerInventory..ChangePlayerInfo ids are exactly two lower than the 2018
// server ids (the 2018 enum inserted ChangeItemInHand and ChangeCurrentItem
// before PlayerInventory).  HostApi messages therefore landed on the wrong
// handlers on that client, e.g. Gameover(41) was decoded as CloseContainer(39).
// Translate ids on the legacy wire only; mobile sessions have their own framing.
// A 2018+ client already uses the current enum, so applying this shift to it
// corrupts e.g. UserIn(34)/LoginResult(36) during the join and crashes it.
// Session::legacyPacketIds records which numbering the client speaks.
ui16 mapLegacyS2CPacketId(ui16 pid)
{
    if (pid >= static_cast<ui16>(S2CPacketType::PlayerInventory) &&
        pid <= static_cast<ui16>(S2CPacketType::ChangePlayerInfo))
        return static_cast<ui16>(pid - 2);
    return pid;
}

ui16 mapS2CPacketId(ui16 pid, const Session& session)
{
    return session.legacyPacketIds ? mapLegacyS2CPacketId(pid) : pid;
}
}

RaknetInstance::RaknetInstance(const char* ip, ui16 port) {
    strcpy(m_ip, ip);
    m_port = port;
    m_peer = RakPeerInterface::GetInstance();
}

RaknetInstance::~RaknetInstance() {
    m_peer->Shutdown(0);
    RakPeerInterface::DestroyInstance(m_peer);
}

bool RaknetInstance::listen(int maxPlayers) {
    SocketDescriptor sd(m_port, m_ip[0] ? m_ip : nullptr);
    if (m_peer->Startup(maxPlayers, &sd, 1) != RAKNET_STARTED)
        return false;

    m_peer->SetMaximumIncomingConnections(maxPlayers);

    // The mobile client punishes long server-side silence: keep RakNet pinging
    // on its own and give a busy client more than the default timeout before
    // dropping the connection.
    m_peer->SetOccasionalPing(true);
    m_peer->SetTimeoutTime(30000, UNASSIGNED_SYSTEM_ADDRESS);
    return true;
}

void RaknetInstance::recv(std::function<void(std::shared_ptr<DataPacket>)> cb) {
    m_recvCallback = cb;
}

void RaknetInstance::tick() {
    for (Packet* p = m_peer->Receive(); p; m_peer->DeallocatePacket(p), p = m_peer->Receive()) {
        handlePacket(p);
    }
}

void RaknetInstance::handlePacket(Packet* p) {
    ui64 sid = addrToSid(p->systemAddress);
    switch (p->data[0]) {
        case ID_NEW_INCOMING_CONNECTION: {
            Session s;
            s.addr = p->systemAddress;
            m_sessions[sid] = s;
            if (m_onConnect) m_onConnect(sid);
            LogInfo("[New Connection] session id -> %llu", (unsigned long long)sid);
            break;
            }

        case ID_DISCONNECTION_NOTIFICATION:
        case ID_CONNECTION_LOST:
            m_sessions.erase(sid);
            if (m_onDisconnect) m_onDisconnect(sid);
            LogInfo("[Disconnected] session id -> %llu", (unsigned long long)sid);
            break;

        case emNormalData:
            // Mobile (v34_1) clients write one byte of pid. The legacy protocol
            // writes two bytes big endian, so its first byte after the wrapper is
            // always 0x00 (all known pids are < 256). Use that to tell them apart.
            if (p->length >= 2 && p->data[1] != 0) {
                auto it = m_sessions.find(sid);
                if (it != m_sessions.end()) it->second.mobile = true;
                if (m_gameCallback)
                    m_gameCallback(sid, p->data + 1, (size_t)p->length - 1);
            } else {
                handleNormal(p);
            }
            break;

        case emCompressData:
            handleCompressed(p);
            break;
    }
}

#define GET_PID(data) ntohs(*(ui16*)(data + 1))

void RaknetInstance::handleNormal(Packet* p) {
    ui16 pid = GET_PID(p->data);

    auto packet = std::shared_ptr<DataPacket>(
    C2SDataPacketFactory::getInstance()->create(pid)
    );
    if (!packet){
        LogWarn("packet is nullptr; the pid -> %d", pid);
        return;}

    packet->Write((char*)p->data + 3, p->length - 3);
    packet->decode();
    packet->setSender(addrToSid(p->systemAddress));

    if (m_recvCallback) {
        m_recvCallback(packet);
    }
}

void RaknetInstance::handleCompressed(Packet* p) {
    uint32_t pos = 1;

    while (pos < p->length) {
        ui16 pid = ntohs(*(ui16*)(p->data + pos));
        pos += 2;

        ui16 len = ntohs(*(ui16*)(p->data + pos));
        pos += 2;

        auto packet = std::shared_ptr<DataPacket>(
        C2SDataPacketFactory::getInstance()->create(pid)
        );
        if (!packet) break;

        packet->Write((char*)p->data + pos, len);
        packet->decode();
        packet->setSender(addrToSid(p->systemAddress));

        if (m_recvCallback)
            m_recvCallback(packet);

        pos += len;
    }
}

void RaknetInstance::send(std::shared_ptr<DataPacket> packet, ui64 sid, bool immediate) {
    auto it = m_sessions.find(sid);
    if (it == m_sessions.end()) return;

    // Mobile sessions speak their own framing and packet numbering.  Writing a
    // C++ S2C packet here would hand the mobile client a one/two byte id plus a
    // payload it parses with a different layout (e.g. EntityTeleport id 8 is
    // the mobile position-update id), which corrupts its state / crashes it.
    // Everything the mobile client should receive goes through MobileProtocol.
    if (it->second.mobile)
        return;

    if (immediate) {
        BitStream bs;
        bs.Write((char)emNormalData);
        bs.Write(mapS2CPacketId((ui16)packet->pid(), it->second));
        bs.Write((const char *)packet->GetData(), packet->GetNumberOfBytesUsed());

        PacketReliability rel = packet->channel() == 0 ? RELIABLE : RELIABLE_ORDERED;
        m_peer->Send(&bs, HIGH_PRIORITY, rel, packet->channel(), it->second.addr, false);
    } else {
        it->second.sendQueue.push_back(packet);
    }
}

void RaknetInstance::flush(ui64 sid) {
    for (auto& [id, session] : m_sessions) {
        if (sid != 0 && id != sid) continue;

        BitStream bs;
        bs.Write((char)emCompressData);

        if (session.mobile) {
            session.sendQueue.clear();
            continue;
        }

        for (auto& pk : session.sendQueue) {
            bs.Write(mapS2CPacketId((ui16)pk->pid(), session));
            bs.Write((ui16)pk->GetNumberOfBytesUsed());
            bs.Write((const char *)pk->GetData(), pk->GetNumberOfBytesUsed());
        }

        if (bs.GetNumberOfBytesUsed() > 1)
            m_peer->Send(&bs, HIGH_PRIORITY, RELIABLE_ORDERED, 0, session.addr, false);

        session.sendQueue.clear();
    }
}

void RaknetInstance::disconnect(ui64 sid) {
    auto it = m_sessions.find(sid);
    if (it != m_sessions.end()) {
        m_peer->CloseConnection(it->second.addr, true);
        m_sessions.erase(it);
    }
}

void RaknetInstance::sendGame(ui64 sid, const void* data, size_t len, bool ordered) {
    auto it = m_sessions.find(sid);
    if (it == m_sessions.end() || !data || len == 0)
        return;

    // From this point the session speaks the mobile framing.
    it->second.mobile = true;

    BitStream bs;
    bs.Write((char)emNormalData);
    bs.Write((const char*)data, (unsigned int)len);

    PacketReliability rel = ordered ? RELIABLE_ORDERED : RELIABLE;
    m_peer->Send(&bs, HIGH_PRIORITY, rel, 0, it->second.addr, false);
}

bool RaknetInstance::isMobileSession(ui64 sid) const
{
    auto it = m_sessions.find(sid);
    return it != m_sessions.end() && it->second.mobile;
}

void RaknetInstance::setLegacyPacketIds(ui64 sid, bool legacy)
{
    auto it = m_sessions.find(sid);
    if (it != m_sessions.end())
        it->second.legacyPacketIds = legacy;
}

ui64 RaknetInstance::addrToSid(const SystemAddress& addr) {
    return SystemAddress::ToInteger(addr);
}