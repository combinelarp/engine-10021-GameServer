#pragma once
#include <vector>
#include <memory>
#include <RakNetTypes.h>

class DataPacket;

struct Session {
    RakNet::SystemAddress addr;
    bool disconnected = false;
    // true for sessions that speak the mobile v34_1 framing (single byte pid).
    bool mobile = false;
    // True while the session uses the pre-2018 packet numbering (the 1.2.4
    // client).  Cleared when the client reports a 2018+ engine version so its
    // packets keep their original ids.  Defaults to true so a client that never
    // sends the version check keeps the behaviour this server was built for.
    bool legacyPacketIds = true;
    std::vector<std::shared_ptr<DataPacket>> sendQueue;
};