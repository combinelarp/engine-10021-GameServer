#include "ServerPacketSender.h"
#include "Network/ServerNetwork.h"
#include "Network/MobileProtocol.h"
#include "Server.h"
#include <list>
std::vector<String> ServerPacketSender::splitLines(const String& message) {
    std::vector<String> lines;
    std::istringstream stream(message);
    String line;
    
    while (std::getline(stream, line, '\n')) {
        // Remove carriage return if present (for \r\n line endings)
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines.push_back(line);
    }
    
    // If message doesn't end with newline, the last line might be missed
    if (!message.empty() && message.back() != '\n' && lines.empty()) {
        lines.push_back(message);
    }
    
    return lines;
}

ServerPacketSender::ServerPacketSender()
{

}

ServerPacketSender::~ServerPacketSender()
{

}

void ServerPacketSender::sendPacketToTrackingPlayers(int trackedEntityId, std::shared_ptr<DataPacket> packet, bool includeSelf/* = false*/)
{
    /*auto network = Server::Instance()->getNetwork();
	if (includeSelf) {
		EntityPlayerMP* self = dynamic_cast<EntityPlayerMP*>(Server::Instance()->getWorld()->getPlayerEntity(trackedEntityId));
		if (self) {
			network->sendPacket(packet, self->getRaknetID(), true);
		}
	}

	const auto& targetPlayers = EntityTracker::Instance()->getTrackingPlayersOf(trackedEntityId);
	for (const auto& pair : targetPlayers)
	{
		network->sendPacket(packet, dynamic_cast<EntityPlayerMP*>(pair.second)->getRaknetID(), true);
	}*/
}

void ServerPacketSender::sendGameInfo(ui64 rakssid, int runtimeID, const Vector3i& spawnPos, 
	/*const vector<String>& recipes, */bool isTimeStopped, int32_t sex, String gameType, int32_t defaultIdle)
{
	auto packet = std::make_shared<S2CPacketGameInfo>();
	packet->m_playerRuntimeId = runtimeID;
	//packet->spawnPos = spawnPos;
	packet->spawnPos = {
        spawnPos.x,
        spawnPos.y,
        spawnPos.z
    };
	//packet->recipes = recipes;
	packet->recipes.clear();
	packet->isTimeStopped = isTimeStopped;
	packet->sex = sex;
	packet->m_gameType = gameType;
	packet->m_defaultIdle = defaultIdle;
	packet->m_coinMapping.clear();
	/*std::map<int, int> coinMapping = CoinManager::Instance()->m_coinMapping;
	for (std::map<int, int>::iterator it = coinMapping.begin(); it != coinMapping.end(); ++it)
	{
		packet->m_coinMapping.push_back({ it->first, it->second });
	}*/

	ServerNetwork::Instance()->sendPacket(packet, rakssid, true);
}

void ServerPacketSender::sendSystemsChat(String key, String playerName, int chatType)
{
	/*auto packet = std::make_shared<S2CPacketChatTranslation>();
	auto chatComponentTranslation = std::make_shared<ChatComponentTranslation>();
	FormatArgs args = FormatArgs(playerName);
	chatComponentTranslation->key = key;
	chatComponentTranslation->formatArgs.push_back(args);
	packet->m_chatType = chatType;
	packet->m_chatComponent = chatComponentTranslation;
	Server::Instance()->getNetwork()->broadCastEntityPacket(packet);*/
}

void ServerPacketSender::sendPlaySoundByType(ui64 rakssId, uint soundType)
{
	auto packet = std::make_shared<S2CPacketPlaySound>();
	packet->m_soundType = soundType;
	packet->m_entityId = 0;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendChat(std::shared_ptr<ChatComponentString> chatString)
{
	auto packet = std::make_shared<S2CPacketChatString>();
	packet->m_chatType = 1;
	packet->m_chatComponent = chatString;
	Server::Instance()->getNetwork()->broadCastEntityPacket(packet);

	// Relay to mobile clients too.
	auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
	if (mp && chatString) {
		mp->sendChatRelay(chatString->payerNickName, chatString->msg);
	}
}

void ServerPacketSender::sendUserIn(ui64 rakssId, ui64 platformUserId, String nickName, int teamId, String teamName, int curPlayer, int maxPlayer)
{
	auto packet = std::make_shared<S2CPacketUserIn>();
	packet->m_nickName = nickName;
	packet->m_platformUserId = platformUserId;
	packet->m_teamId = teamId;
	packet->m_teamName = teamName;
	packet->m_curPlayer = curPlayer;
	packet->m_maxPlayer = maxPlayer;

	if (rakssId == 0)
	{
		Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
	}
	else
	{
		Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
	}

}

void ServerPacketSender::sendUserOut(ui64 platformUserId)
{
	auto packet = std::make_shared<S2CPacketUserOut>();
	packet->m_platformUserId = platformUserId;
	Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
}

void ServerPacketSender::sendLoginResult(ui64 rakssId, int32_t resultCode)
{
	auto packet = std::make_shared<S2CPacketLoginResult>();
	packet->m_resultCode = resultCode;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendPing(ui64 rakssId, ui32 sendTime)
{
	auto packet = std::make_shared<S2CPacketPing>();
	packet->m_sendTime = sendTime;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendEntityMovementToTrackingPlayers(ui64 rakssId, EntityPlayerMP*player, bool immediate) {
    auto packet = std::make_shared<S2CPacketEntityMovement>(player);
	for (auto it : Server::Instance()->getEntityTracker()->getEntityPlayers())
	{
		EntityPlayerMP* pPlayer = (EntityPlayerMP*)(it);
		if (pPlayer->getRaknetID() == rakssId) continue;
		Server::Instance()->getNetwork()->sendPacket(packet, pPlayer->getRaknetID(), immediate);
	}
}

void ServerPacketSender::sendEntityAnimateToTackingPlayers(NETWORK_DEFINE::PacketAnimateType animateType, int entityId, int32_t value/* = 0*/)
{
	auto animatePacket = std::make_shared<S2CPacketAnimate>();
	animatePacket->m_animateType = animateType;
	animatePacket->m_entityRuntimeId = entityId;
	animatePacket->m_value = value;
	for (auto it : Server::Instance()->getEntityTracker()->getEntityPlayers())
	{
		EntityPlayerMP* pPlayer = (EntityPlayerMP*)(it);
		if (pPlayer->entityId == entityId) continue;
		Server::Instance()->getNetwork()->sendPacket(animatePacket, pPlayer->getRaknetID(), true);
	}
}

void ServerPacketSender::sendNotificationInternal(ui64 rakssid, std::shared_ptr<ChatComponentNotification> chatNotification) {
    auto packet = std::make_shared<S2CPacketChatNotification>();
    packet->m_chatType = 0;
    packet->m_chatComponent = chatNotification;
    Server::Instance()->getNetwork()->sendPacket(packet, rakssid, true);
}

void ServerPacketSender::sendNotificationToAllInternal(std::shared_ptr<ChatComponentNotification> chatNotification) {
    auto packet = std::make_shared<S2CPacketChatNotification>();
    packet->m_chatType = 0;
    packet->m_chatComponent = chatNotification;
    
    for (auto& [sid, peer] : Server::Instance()->getNetwork()->getPlayers()) {
        Server::Instance()->getNetwork()->sendPacket(packet, peer->getRakssid(), true);
    }

    // Relay to mobile clients too.
    auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
    if (mp && chatNotification) {
        i32 type = (i32)chatNotification->type;
        if (type == 0) {
            mp->sendChatRelay("SERVER", chatNotification->msgContext);
        } else {
            mp->sendSystemNotificationToAll(type, chatNotification->msgContext);
        }
    }
}

void ServerPacketSender::sendNotification(ui64 rakssid, std::shared_ptr<ChatComponentNotification> chatNotification) {
    if (!chatNotification) {
        return;
    }

    // Mobile clients do not understand the C++ ChatNotification packet; their
    // chat/system messages arrive through the mobile chat relay instead.
    auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
    if (mp && mp->hasPeer(rakssid)) {
        i32 type = (i32)chatNotification->type;
        if (type == 0) {
            for (const String& line : splitLines(chatNotification->msgContext)) {
                mp->sendChatRelayTo(rakssid, "SERVER", line);
            }
        } else {
            mp->sendSystemNotification(rakssid, type, chatNotification->msgContext);
        }
        return;
    }
    
    std::vector<String> lines = splitLines(chatNotification->msgContext);
    
    if (lines.size() <= 1) {
        sendNotificationInternal(rakssid, chatNotification);
    } else {
        for (const String& line : lines) {
            auto lineNotification = std::make_shared<ChatComponentNotification>();
            lineNotification->msgContext = line;
            sendNotificationInternal(rakssid, lineNotification);
        }
    }
}

void ServerPacketSender::sendNotification(std::shared_ptr<ChatComponentNotification> chatNotification) {
    if (!chatNotification) {
        return;
    }
    
    std::vector<String> lines = splitLines(chatNotification->msgContext);
    
    if (lines.size() <= 1) {
        sendNotificationToAllInternal(chatNotification);
    } else {
        for (const String& line : lines) {
            auto lineNotification = std::make_shared<ChatComponentNotification>();
            lineNotification->msgContext = line;
            sendNotificationToAllInternal(lineNotification);
        }
    }
}

void ServerPacketSender::sendMessage(ui64 rakssid, const String& message) {
    auto chatNotification = std::make_shared<ChatComponentNotification>();
    chatNotification->msgContext = message;
    sendNotification(rakssid, chatNotification);
}

void ServerPacketSender::sendRequestResult(ui64 rakssId, i32 itemId, i32 resultCode, const String& resultMessage) {
    auto packet = std::make_shared<S2CPacketRequestResult>();
    packet->itemId = itemId;
    packet->resultCode = resultCode;
    packet->resultMessage = resultMessage;
    LogInfo("[sendRequestResult] rakssId=%llu itemId=%d resultCode=%d msg=%s", rakssId, itemId, resultCode, resultMessage.c_str());
    Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendMessage(ui64 rakssid, i32 type, i32 time, const String& message) {
    auto chatNotification = std::make_shared<ChatComponentNotification>();
    chatNotification->type = static_cast<ChatComponentNotification::Type>(type);
    chatNotification->keepTime = time;
    chatNotification->msgContext = message;
    sendNotification(rakssid, chatNotification);
}

void ServerPacketSender::sendGameTipNotification(ui64 rakssId, int msgType, std::shared_ptr<ChatComponentNotification> notification) {
    auto packet = std::make_shared<S2CPacketGameTipNotification>();
    packet->m_tipType = msgType;
    packet->m_chatComponent = notification;
    if (rakssId == 0) {
        for (auto& [sid, peer] : Server::Instance()->getNetwork()->getPlayers()) {
            Server::Instance()->getNetwork()->sendPacket(packet, peer->getRakssid(), true);
        }
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (mp && notification) {
            i32 type = (i32)notification->type;
            if (type == 0) {
                mp->sendChatRelay("SERVER", notification->msgContext);
            } else {
                mp->sendSystemNotificationToAll(type, notification->msgContext);
            }
        }
    } else {
        Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
    }
}

void ServerPacketSender::sendMessageToAllWithType(i32 type, i32 time, const String& message) {
    auto chatNotification = std::make_shared<ChatComponentNotification>();
    chatNotification->type = static_cast<ChatComponentNotification::Type>(type);
    chatNotification->keepTime = time;
    chatNotification->msgContext = message;
    sendNotification(chatNotification);
}

void ServerPacketSender::sendMessageToAll(const String& message) {
    auto chatNotification = std::make_shared<ChatComponentNotification>();
    chatNotification->msgContext = message;
    sendNotification(chatNotification);
}

void ServerPacketSender::syncEntityHurtTime(ui64 rakssId, int entityId, float time)
{
	auto packet = std::make_shared<S2CPacketEntityHurtTime>();
	packet->entityId = entityId;
	packet->time = time;
	if (rakssId == 0) {
		for (auto& [sid, peer] : Server::Instance()->getNetwork()->getPlayers()) {
			Server::Instance()->getNetwork()->sendPacket(packet, peer->getRakssid(), true);
		}
	} else {
		Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
	}
}

// ===========================================================================
// 2018-compatible HostApi packet senders
// ===========================================================================

void ServerPacketSender::broadcastPlaySoundByType(uint soundType)
{
	auto packet = std::make_shared<S2CPacketPlaySound>();
	packet->m_soundType = soundType;
	packet->m_entityId = 0;
	Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
}

void ServerPacketSender::sendEntityTeleport(ui64 rakssId, int entityId, float x, float y, float z, float yaw, float pitch)
{
	auto packet = std::make_shared<S2CPacketEntityTeleport>(
		entityId, (int)std::floor(x * 32.0f), (int)std::floor(y * 32.0f), (int)std::floor(z * 32.0f), yaw, pitch);
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendSettlement(ui64 rakssId, String gameType, String gameResult)
{
	auto packet = std::make_shared<S2CPacketSettlement>();
	packet->m_gameType = gameType;
	packet->m_gameResult = gameResult;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendGameover(ui64 rakssId, String overMessage, int code)
{
	auto packet = std::make_shared<S2CPacketGameover>();
	packet->m_overMessage = overMessage;
	packet->m_code = code;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendPlayerSettlement(ui64 rakssId, String result, bool isNextServer)
{
	auto packet = std::make_shared<S2CPacketPlayerSettlement>();
	packet->m_result = result;
	packet->m_isNextServer = isNextServer;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendGameSettlement(ui64 rakssId, String result, bool isNextServer)
{
	auto packet = std::make_shared<S2CPacketGameSettlement>();
	packet->m_result = result;
	packet->m_isNextServer = isNextServer;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::broadCastPlayerLifeStatus(ui64 platformUserId, bool isLife)
{
	auto packet = std::make_shared<S2CPacketPlayerLifeStatus>();
	packet->m_platformUserId = platformUserId;
	packet->m_isLife = isLife;
	Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
}

void ServerPacketSender::broadCastBedDestroy(int teamId)
{
	auto packet = std::make_shared<S2CPacketBedDestroy>();
	packet->m_teamId = teamId;
	Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
}

void ServerPacketSender::sendRespawnCountdown(ui64 rakssId, ui32 second)
{
	auto packet = std::make_shared<S2CPacketRespawnCountdown>();
	packet->m_second = (i32)second;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendGameStatus(ui64 rakssId, int status)
{
	auto packet = std::make_shared<S2CPacketGameStatus>();
	packet->m_status = status;
	if (rakssId == 0)
		Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
	else
		Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::broadAllPlayerTeamInfo(String result)
{
	auto packet = std::make_shared<S2CPacketAllPlayerTeamInfo>();
	packet->m_result = result;
	Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
}

void ServerPacketSender::sendChangePlayerTeam(ui64 rakssId, ui64 platformUserId, int teamId)
{
	auto packet = std::make_shared<S2CPacketChangePlayerTeam>();
	packet->m_platformUserId = platformUserId;
	packet->m_teamId = teamId;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::broadCastChangePlayerTeam(ui64 platformUserId, int teamId)
{
	auto packet = std::make_shared<S2CPacketChangePlayerTeam>();
	packet->m_platformUserId = platformUserId;
	packet->m_teamId = teamId;
	Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
}

void ServerPacketSender::sendSelectRoleData(ui64 rakssId, String result)
{
	auto packet = std::make_shared<S2CPacketSelectRoleData>();
	packet->result = result;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::notifyGetItem(ui64 rakssId, int itemId, int meta, int count)
{
	auto packet = std::make_shared<S2CPacketNotifyGetItem>();
	packet->itemId = itemId;
	packet->meta = meta;
	packet->count = count;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId);
}

void ServerPacketSender::sendShowBuyRespawn(ui64 rakssId, i32 times)
{
	auto packet = std::make_shared<S2CPacketShowBuyRespawn>();
	packet->times = times;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendBuyRespawnResult(ui64 rakssId, i32 code, String result)
{
	auto packet = std::make_shared<S2CPacketBuyRespawnResult>();
	packet->code = code;
	packet->result = result;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendShowGoNpcMerchant(ui64 rakssId, i32 entityId, float x, float y, float z, float yaw)
{
	auto packet = std::make_shared<S2CPacketShowGoNpcMerchant>();
	packet->entityId = entityId;
	packet->x = x;
	packet->y = y;
	packet->z = z;
	packet->yaw = yaw;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendRankData(ui64 rakssId, i32 entityId, String result)
{
	auto packet = std::make_shared<S2CPacketRankData>();
	packet->entityId = entityId;
	packet->result = result;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendChangeAircraftUI(ui64 rakssId, bool isShowUI)
{
	auto packet = std::make_shared<S2CPacketChangeAircraftUI>();
	packet->isShowUI = isShowUI;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId);
}

void ServerPacketSender::broadCastChangeAircraftUI(bool isShowUI)
{
	auto packet = std::make_shared<S2CPacketChangeAircraftUI>();
	packet->isShowUI = isShowUI;
	Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
}

void ServerPacketSender::sendMemberLeftAndKill(ui64 rakssId, int left, int kill)
{
	auto packet = std::make_shared<S2CPacketMemberLeftAndKill>();
	packet->m_left = left;
	packet->m_kill = kill;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendSkillType(ui64 rakssId, int skillType, float duration, float coldDownTime)
{
	auto packet = std::make_shared<S2CPacketSkillType>();
	packet->skillType = skillType;
	packet->duration = duration;
	packet->coldDownTime = coldDownTime;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendShowHideAndSeekBtnStatus(i64 rakssId, bool isActoBtnStatus, bool isCameraBtnStatus, bool isOtherBtnStatus)
{
	auto packet = std::make_shared<S2CPacketHideAndSeekBtnStatus>();
	packet->isShowChangeActorBtn = isActoBtnStatus;
	packet->isShowChangeCameraBtn = isCameraBtnStatus;
	packet->isShowOtherBtn = isOtherBtnStatus;
	Server::Instance()->getNetwork()->sendPacket(packet, (ui64)rakssId, true);
}

void ServerPacketSender::sendPickUpItemOrder(ui64 rakssId, i32 itemEntityId, i32 itemId, i32 pickUpPrice, i32 moneyType)
{
	auto packet = std::make_shared<S2CPacketPickUpItemOrder>();
	packet->itemId = itemId;
	packet->pickUpPrice = pickUpPrice;
	packet->moneyType = moneyType;
	packet->itemEntityId = itemEntityId;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendSyncGameTimeShowUi(ui64 rakssId, bool isShowUI, int time)
{
	auto packet = std::make_shared<S2CPacketSyncGameTimeShowUi>();
	packet->isShowUI = isShowUI;
	packet->time = time;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId);
}

void ServerPacketSender::broadCastGameTimeShowUi(bool isShowUI, int time)
{
	auto packet = std::make_shared<S2CPacketSyncGameTimeShowUi>();
	packet->isShowUI = isShowUI;
	packet->time = time;
	Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
}

void ServerPacketSender::createArrowTipMark(ui64 rakssId, Vector3 sourcePostion, Vector3 targetPostion, int destoryTime, float distances)
{
	auto packet = std::make_shared<S2CPacketSyncCreateArrowTipMark>();
	packet->destoryTime = destoryTime;
	packet->sourcePostion = { sourcePostion.x, sourcePostion.y, sourcePostion.z };
	packet->targetPostion = { targetPostion.x, targetPostion.y, targetPostion.z };
	packet->distances = distances;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId);
}

void ServerPacketSender::sendChangeEntityPerspece(ui64 rakssId, int view)
{
	auto packet = std::make_shared<S2CPacketSyncChangeEntityPerspece>();
	packet->View = view;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendUpdateRealTimeRankInfo(ui64 rakssId, String result)
{
	auto packet = std::make_shared<S2CPacketUpdateRealTimeRankInfo>();
	packet->result = result;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::broadCastGameMonsterInfo(int currCheckPointNum, int surplusMonsterNum, int surplusCheckPointNum)
{
	auto packet = std::make_shared<S2CPacketUpdateGameMonsterInfo>();
	packet->currCheckPointNum = currCheckPointNum;
	packet->surplusMonsterNum = surplusMonsterNum;
	packet->surplusCheckPointNum = surplusCheckPointNum;
	Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
}

void ServerPacketSender::broadCastBossBloodStrip(int currBloodStrip, int maxBloodStrip)
{
	auto packet = std::make_shared<S2CPacketUpdateBossBloodStrip>();
	packet->currBloodStrip = currBloodStrip;
	packet->maxBloodStrip = maxBloodStrip;
	Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
}

void ServerPacketSender::showUpgradeResourceUI(ui64 rakssId, int costItemId, int costItemNum, int resourceId, String tipStr)
{
	auto packet = std::make_shared<S2CPacketShowUpgradeResourceUI>();
	packet->itemId = costItemId;
	packet->itemNum = costItemNum;
	packet->resourceId = resourceId;
	packet->tipString = tipStr;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendManorBtnVisible(ui64 rakssId, bool visible)
{
	auto packet = std::make_shared<S2CPacketManorBtnVisible>();
	packet->visible = visible;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendCallOnManorResetClient(ui64 rakssId, ui64 targetUserId)
{
	auto packet = std::make_shared<S2CPacketCallOnManorResetClient>();
	packet->m_targetUserId = targetUserId;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::broadCastBasementLife(float curLife, float maxLife)
{
	auto packet = std::make_shared<S2CPacketUpdateBasementLife>();
	packet->curLife = curLife;
	packet->maxLife = maxLife;
	Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
}

void ServerPacketSender::sendBuildWarBlockBtn(ui64 rakssId, bool isNeedOpen)
{
	auto packet = std::make_shared<S2CPacketShowBuildWarBlockBtn>();
	packet->isNeedOpen = isNeedOpen;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendbroadcastBuildWarPlayNum(ui8 cur_num, ui8 max_num)
{
	auto packet = std::make_shared<S2CPacketShowBuildWarPlayNum>();
	packet->cur_num = cur_num;
	packet->max_num = max_num;
	Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
}

void ServerPacketSender::sendbroadcastBuildWarLeftTime(ui64 rakssId, bool show, ui16 left_time, String theme)
{
	auto packet = std::make_shared<S2CPacketShowBuildWarLeftTime>();
	packet->show = show;
	packet->left_time = left_time;
	packet->theme = theme;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendShowBuildGrade(ui64 rakssId, bool openOrClose, bool show, String msg, ui8 left_time)
{
	auto packet = std::make_shared<S2CPacketShowGrade>();
	packet->openOrClose = openOrClose;
	packet->show = show;
	packet->msg = msg;
	packet->left_time = left_time;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendShowBuildGuessResult(ui64 rakssId, bool right, int rank)
{
	auto packet = std::make_shared<S2CPacketShowGuessResult>();
	packet->right = right;
	packet->rank = rank;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::showBuildGuessUi(ui64 rakssId, int guess_room_id, String info)
{
	auto packet = std::make_shared<S2CPacketShowGuessUi>();
	packet->info = info;
	packet->guess_room_id = guess_room_id;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendGameSettlementExtra(ui64 rakssId, bool guess_right, String guess_name, int guess_reward)
{
	auto packet = std::make_shared<S2CPacketGameSettlementExtra>();
	packet->guess_right = guess_right;
	packet->guess_name = guess_name;
	packet->guess_reward = guess_reward;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendCustomTipMsg(ui64 rakssId, String messageLang, String extra)
{
	auto packet = std::make_shared<S2CPacketCustomTipMsg>();
	packet->messageLang = messageLang;
	packet->extra = extra;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendTeamResourcesUpdate(String data)
{
	auto packet = std::make_shared<S2CPacketTeamResourcesUpdate>();
	packet->m_data = data;
	Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
}

void ServerPacketSender::sendCloseBGM(ui64 rakssId)
{
	auto packet = std::make_shared<S2CPacketCloseBGM>();
	if (rakssId == 0)
		Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
	else
		Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::broadCastBuildProgress(String name, int curProgress, int maxProgress)
{
	auto packet = std::make_shared<S2CPacketBuildProgress>();
	packet->name = name;
	packet->curProgress = curProgress;
	packet->maxProgress = maxProgress;
	packet->iconPath = "";
	Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
}

void ServerPacketSender::sendConsumeCoinTip(ui64 rakssId, String message, int coinId, int price, String extra)
{
	auto packet = std::make_shared<S2CPacketConsumeCoinTip>();
	packet->message = message;
	packet->coinId = coinId;
	packet->price = price;
	packet->extra = extra;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendEnterOtherGame(ui64 rakssId, String gameType, ui64 targetId, String mapId)
{
	auto packet = std::make_shared<S2CPacketEnterOtherGame>();
	packet->gameType = gameType;
	packet->targetId = targetId;
	packet->mapId = mapId;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendKillMsg(ui64 rakssId, String data)
{
	auto packet = std::make_shared<S2CPacketKillMsg>();
	packet->data = data;
	if (rakssId == 0)
		Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
	else
		Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendShowPersonalShop(ui64 rakssId)
{
	auto packet = std::make_shared<S2CPacketShowPersonalShop>();
	if (rakssId == 0)
		Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
	else
		Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendShowPlayerOperation(ui64 rakssId, ui64 targetUserId)
{
	auto packet = std::make_shared<S2CPacketShowPlayerOperation>();
	packet->m_targetUserId = targetUserId;
	packet->m_targetUserName = "";
	for (auto& kv : Server::Instance()->getNetwork()->getPlayers())
	{
		if (kv.second && kv.second->getPlatformUserId() == targetUserId)
		{
			packet->m_targetUserName = kv.second->getName();
			break;
		}
	}
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendGotoOtherGame(ui64 rakssId, ui64 targetUserId, String gameType, String mapId)
{
	auto packet = std::make_shared<S2CPacketGotoOtherGame>();
	packet->targetUserId = targetUserId;
	packet->gameType = gameType;
	packet->mapId = mapId;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::sendChangeGuideArrowStatus(ui64 rakssId, Vector3 arrowPos, bool flag)
{
	auto packet = std::make_shared<S2CPacketChangeGuideArrowStatus>();
	packet->arrowPos = { arrowPos.x, arrowPos.y, arrowPos.z };
	packet->flag = flag;
	Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
}

void ServerPacketSender::broadCastAddWallText(String text, Vector3 textPos, float scale, float yaw, float pitch, float r, float g, float b, float a)
{
	auto packet = std::make_shared<S2CPacketAddWallText>();
	packet->text = text;
	packet->textPos = { textPos.x, textPos.y, textPos.z };
	packet->scale = scale;
	packet->yaw = yaw;
	packet->pitch = pitch;
	packet->r = r;
	packet->g = g;
	packet->b = b;
	packet->a = a;
	Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
}

void ServerPacketSender::broadCastDeleteWallText(Vector3 textPos)
{
	auto packet = std::make_shared<S2CPacketDeleteWallText>();
	packet->textPos = { textPos.x, textPos.y, textPos.z };
	Server::Instance()->getNetwork()->broadCastEntityPacket(packet);
}

void ServerPacketSender::syncEntityHealth(ui64 rakssId, i32 entityId, float health, float maxHealth)
{
	auto packet = std::make_shared<S2CPacketSyncEntityHealth>();
	packet->entityId = entityId;
	packet->health = health;
	packet->maxHealth = maxHealth;

	if (rakssId != 0)
	{
		Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
	}
	else
	{
		for (auto& [sid, peer] : Server::Instance()->getNetwork()->getPlayers()) {
			Server::Instance()->getNetwork()->sendPacket(packet, peer->getRakssid(), true);
		}
	}
}