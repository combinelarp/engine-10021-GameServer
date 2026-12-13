#ifndef __PACKETSENDER_H__
#define __PACKETSENDER_H__
#include "TypeDef.h"
#include "Core.h"
//#include "Network/CommonPacketSender.h"
#include "Chat/ChatComponent.h"
#include "Network/protocol/S2CPackets.h"
#include "Network/NetworkDefine.h"

struct Vector3i;
class ServerPacketSender
{
public:
	ServerPacketSender();
	~ServerPacketSender();

	void sendPacketToTrackingPlayers(int trackedEntityId, std::shared_ptr<DataPacket> packet, bool includeSelf = false);

	//void sendPlayerActionToTrackingPlayers(NETWORK_DEFINE::PacketPlayerActionType action, int entityId, bool includeSelf = false);
	//virtual void sendEntityAnimateToTackingPlayers(NETWORK_DEFINE::PacketAnimateType animateType, int entityId, int32_t value = 0);
	/*void broadCastUpdateBlock(int x, int y, int z, int entityId = -1)
	{
		broadCastUpdateBlock(Vector3i(x, y, z), entityId);
	}*/
	//void broadCastUpdateBlock(Vector3i position, int entityId = -1);
	// runtimeID 
	void sendGameInfo(ui64 rakssid, int runtimeID, const Vector3i& spawnPos,/* const vector<String>& recipes, */bool isTimeStopped, int32_t sex, String gameType, int32_t defaultIdle);
	//void sendUserAttr(ui64 rakssid, int runtimeID, const UserAttrInfo& attr);
	//void sendUserAttrToTrackingPlayers(int entityId, const UserAttrInfo& attr);
	void sendSystemsChat(String key, String playerName, int chatType = 0);
	void sendPlaySoundByType(ui64 rakssId, uint soundType);
	void sendChat(std::shared_ptr<ChatComponentString> chatString);
	void sendChat(ui64 targetPlayerId, std::shared_ptr<ChatComponentString> chatString);
	void sendNotification(std::shared_ptr<ChatComponentNotification> notification);
	void sendNotification(ui64 rakssid, std::shared_ptr<ChatComponentNotification> notification);
	void sendUserIn(ui64 rakssId, ui64 platformUserId, String nickName, int teamId, String teamName, int curPlayer, int maxPlayer);
	void sendUserOut(ui64 platformUserId);
	void sendLoginResult(ui64 rakssId, int32_t resultCode);
	void sendPing(ui64 rakssId, ui32 sendTime);
	void sendEntityMovementToTrackingPlayers(ui64 rakssId, EntityPlayerMP*player, bool immediate = true);
	void sendEntityAnimateToTackingPlayers(NETWORK_DEFINE::PacketAnimateType animateType, int entityId, int32_t value/* = 0*/);
	void sendMessage(ui64 rakssid, const String& message);
    void sendRequestResult(ui64 rakssId, i32 itemId, i32 resultCode, const String& resultMessage);
    void sendMessage(ui64 rakssid, i32 type, i32 time, const String& message);
    void sendMessageToAll(const String& message);
    	void sendMessageToAllWithType(i32 type, i32 time, const String& message);
    void sendGameTipNotification(ui64 rakssId, int msgType, std::shared_ptr<ChatComponentNotification> notification);
    void syncEntityHurtTime(ui64 rakssId, int entityId, float time);
    void syncEntityHealth(ui64 rakssId, i32 entityId, float health, float maxHealth);

    // --- 2018 HostApi packet senders ---
    void sendEntityTeleport(ui64 rakssId, int entityId, float x, float y, float z, float yaw, float pitch);
    void sendSettlement(ui64 rakssId, String gameType, String gameResult);
    void sendGameover(ui64 rakssId, String overMessage, int code);
    void sendPlayerSettlement(ui64 rakssId, String result, bool isNextServer = true);
    void sendGameSettlement(ui64 rakssId, String result, bool isNextServer = true);
    void broadCastPlayerLifeStatus(ui64 platformUserId, bool isLife);
    void broadCastBedDestroy(int teamId);
    void sendRespawnCountdown(ui64 rakssId, ui32 second);
    void sendGameStatus(ui64 rakssId, int status);
    void broadAllPlayerTeamInfo(String result);
    void sendChangePlayerTeam(ui64 rakssId, ui64 platformUserId, int teamId);
    void broadCastChangePlayerTeam(ui64 platformUserId, int teamId);
    void sendSelectRoleData(ui64 rakssId, String result);
    void notifyGetItem(ui64 rakssId, int itemId, int meta, int count);
    void sendShowBuyRespawn(ui64 rakssId, i32 times);
    void sendBuyRespawnResult(ui64 rakssId, i32 code, String result);
    void sendShowGoNpcMerchant(ui64 rakssId, i32 entityId, float x, float y, float z, float yaw);
    void sendRankData(ui64 rakssId, i32 entityId, String result);
    void sendChangeAircraftUI(ui64 rakssId, bool isShowUI);
    void broadCastChangeAircraftUI(bool isShowUI);
    void sendMemberLeftAndKill(ui64 rakssId, int left, int kill);
    void sendSkillType(ui64 rakssId, int skillType, float duration, float coldDownTime);
    void sendShowHideAndSeekBtnStatus(i64 rakssId, bool isActoBtnStatus, bool isCameraBtnStatus, bool isOtherBtnStatus);
    void sendPickUpItemOrder(ui64 rakssId, i32 itemEntityId, i32 itemId, i32 pickUpPrice, i32 moneyType);
    void sendSyncGameTimeShowUi(ui64 rakssId, bool isShowUI, int time);
    void broadCastGameTimeShowUi(bool isShowUI, int time);
    void createArrowTipMark(ui64 rakssId, Vector3 sourcePostion, Vector3 targetPostion, int destoryTime, float distances);
    void sendChangeEntityPerspece(ui64 rakssId, int view);
    void sendUpdateRealTimeRankInfo(ui64 rakssId, String result);
    void broadCastGameMonsterInfo(int currCheckPointNum, int surplusMonsterNum, int surplusCheckPointNum);
    void broadCastBossBloodStrip(int currBloodStrip, int maxBloodStrip);
    void showUpgradeResourceUI(ui64 rakssId, int costItemId, int costItemNum, int resourceId, String tipStr);
    void sendManorBtnVisible(ui64 rakssId, bool visible);
    void sendCallOnManorResetClient(ui64 rakssId, ui64 targetUserId);
    void broadCastBasementLife(float curLife, float maxLife);
    void sendBuildWarBlockBtn(ui64 rakssId, bool isNeedOpen);
    void sendbroadcastBuildWarPlayNum(ui8 cur_num, ui8 max_num);
    void sendbroadcastBuildWarLeftTime(ui64 rakssId, bool show, ui16 left_time, String theme);
    void sendShowBuildGrade(ui64 rakssId, bool openOrClose, bool show, String msg, ui8 left_time);
    void sendShowBuildGuessResult(ui64 rakssId, bool right, int rank);
    void showBuildGuessUi(ui64 rakssId, int guess_room_id, String info);
    void sendGameSettlementExtra(ui64 rakssId, bool guess_right, String guess_name, int guess_reward);
    void sendCustomTipMsg(ui64 rakssId, String messageLang, String extra);
    void sendTeamResourcesUpdate(String data);
    void sendCloseBGM(ui64 rakssId);
    void broadCastBuildProgress(String name, int curProgress, int maxProgress);
    void sendConsumeCoinTip(ui64 rakssId, String message, int coinId, int price, String extra);
    void sendEnterOtherGame(ui64 rakssId, String gameType, ui64 targetId, String mapId);
    void sendKillMsg(ui64 rakssId, String data);
    void sendShowPersonalShop(ui64 rakssId);
    void sendShowPlayerOperation(ui64 rakssId, ui64 targetUserId);
    void sendGotoOtherGame(ui64 rakssId, ui64 targetUserId, String gameType, String mapId);
    void sendChangeGuideArrowStatus(ui64 rakssId, Vector3 arrowPos, bool flag);
    void broadCastAddWallText(String text, Vector3 textPos, float scale, float yaw, float pitch, float r, float g, float b, float a);
    void broadCastDeleteWallText(Vector3 textPos);
    void broadcastPlaySoundByType(uint soundType);
private:
    std::vector<String> splitLines(const String& message);
    void sendNotificationInternal(ui64 rakssid, std::shared_ptr<ChatComponentNotification> chatNotification);
    void sendNotificationToAllInternal(std::shared_ptr<ChatComponentNotification> chatNotification);

};

#endif
