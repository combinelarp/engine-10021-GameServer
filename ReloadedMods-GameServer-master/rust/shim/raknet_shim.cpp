// Minimal C ABI around the vendored RakNet 4.081 library.
// The Rust server owns all game logic; this file only moves RakNet packets.
#include <RakPeerInterface.h>
#include <MessageIdentifiers.h>
#include <BitStream.h>
#include <RakNetTypes.h>

#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <vector>

using namespace RakNet;

typedef void (*rak_connect_cb)(uint64_t sid);
typedef void (*rak_disconnect_cb)(uint64_t sid);
typedef void (*rak_packet_cb)(uint64_t sid, const uint8_t* data, size_t len, int mobile);

struct ShimSession {
    SystemAddress addr;
    bool mobile = false;
};

struct RakShim {
    RakPeerInterface* peer = nullptr;
    std::unordered_map<uint64_t, ShimSession> sessions;
    rak_connect_cb onConnect = nullptr;
    rak_disconnect_cb onDisconnect = nullptr;
    rak_packet_cb onPacket = nullptr;
};

static const unsigned char EM_NORMAL = (unsigned char)(ID_USER_PACKET_ENUM + 1);
static const unsigned char EM_COMPRESS = (unsigned char)(ID_USER_PACKET_ENUM + 2);

static uint64_t sid_of(const SystemAddress& addr) {
    return (uint64_t)SystemAddress::ToInteger(addr);
}

extern "C" {

void* rak_create(const char* ip, uint16_t port, int maxPlayers) {
    RakShim* s = new RakShim();
    s->peer = RakPeerInterface::GetInstance();
    SocketDescriptor sd(port, (ip && ip[0]) ? ip : nullptr);
    if (s->peer->Startup((unsigned short)maxPlayers, &sd, 1) != RAKNET_STARTED) {
        RakPeerInterface::DestroyInstance(s->peer);
        delete s;
        return nullptr;
    }
    s->peer->SetMaximumIncomingConnections((unsigned short)maxPlayers);
    s->peer->SetOccasionalPing(true);
    s->peer->SetTimeoutTime(30000, UNASSIGNED_SYSTEM_ADDRESS);
    return s;
}

void rak_destroy(void* h) {
    RakShim* s = (RakShim*)h;
    if (!s) return;
    if (s->peer) {
        s->peer->Shutdown(0);
        RakPeerInterface::DestroyInstance(s->peer);
    }
    delete s;
}

void rak_set_callbacks(void* h, rak_connect_cb c, rak_disconnect_cb d, rak_packet_cb p) {
    RakShim* s = (RakShim*)h;
    if (!s) return;
    s->onConnect = c;
    s->onDisconnect = d;
    s->onPacket = p;
}

void rak_tick(void* h) {
    RakShim* s = (RakShim*)h;
    if (!s || !s->peer) return;
    for (Packet* p = s->peer->Receive(); p; s->peer->DeallocatePacket(p), p = s->peer->Receive()) {
        uint64_t sid = sid_of(p->systemAddress);
        switch (p->data[0]) {
            case ID_NEW_INCOMING_CONNECTION: {
                ShimSession sess;
                sess.addr = p->systemAddress;
                s->sessions[sid] = sess;
                if (s->onConnect) s->onConnect(sid);
                break;
            }
            case ID_DISCONNECTION_NOTIFICATION:
            case ID_CONNECTION_LOST: {
                s->sessions.erase(sid);
                if (s->onDisconnect) s->onDisconnect(sid);
                break;
            }
            case ID_USER_PACKET_ENUM + 1: {
                if (p->length < 2) break;
                // Mobile (v34_1/2018) framing writes one byte pid after 0x87.
                // Legacy C++ framing writes two bytes (first is 0x00).
                if (p->data[1] != 0) {
                    auto it = s->sessions.find(sid);
                    if (it != s->sessions.end()) it->second.mobile = true;
                    if (s->onPacket) s->onPacket(sid, p->data + 1, (size_t)p->length - 1, 1);
                }
                // Legacy C++ packet path is not implemented in the Rust port.
                break;
            }
            case ID_USER_PACKET_ENUM + 2:
                // Legacy compressed packets are not implemented.
                break;
            default:
                break;
        }
    }
}

void rak_send(void* h, uint64_t sid, const uint8_t* data, size_t len, int ordered) {
    RakShim* s = (RakShim*)h;
    if (!s || !data || len == 0) return;
    auto it = s->sessions.find(sid);
    if (it == s->sessions.end()) return;
    it->second.mobile = true;
    BitStream bs;
    bs.Write((char)EM_NORMAL);
    bs.Write((const char*)data, (unsigned int)len);
    PacketReliability rel = ordered ? RELIABLE_ORDERED : RELIABLE;
    s->peer->Send(&bs, HIGH_PRIORITY, rel, 0, it->second.addr, false);
}

void rak_disconnect(void* h, uint64_t sid) {
    RakShim* s = (RakShim*)h;
    if (!s || !s->peer) return;
    auto it = s->sessions.find(sid);
    if (it != s->sessions.end()) {
        s->peer->CloseConnection(it->second.addr, true);
        s->sessions.erase(it);
    }
}

} // extern "C"
