#ifndef __S2C_PACKETS_H__
#define __S2C_PACKETS_H__

#include <array>
#include "Network/protocol/PacketDefine.h"
#include "Network/NetworkDefine.h"
#include "Chat/ChatComponent.h"
#include "Entity/EntityPlayerMP.h"
#include <list>
#include <cmath>
/*struct Vector3 { float x, y, z; };
struct Vector3i { int x, y, z; };*/
struct Vector3;
struct Vector3i;


namespace S2CPACKET_DETAIL
{
	using Vector3 = std::array<real32, 3>;
	using Vector3i = std::array<i32, 3>;
}

namespace NETWORK_DEFINE
{
    class S2CPacketUpdateBlockInfo{
	public:
		i16 x, y, z;
		ui16 blockMetaAndId;

		S2CPacketUpdateBlockInfo() {}
		S2CPacketUpdateBlockInfo(const Vector3i& pos, int blockId, int blockMeta = 0)
			: x((i16)pos.x)
			, y((i16)pos.y)
			, z((i16)pos.z)
			, blockMetaAndId(blockMeta << 12 | blockId & 0xFFF)
		{
		}
		DEFINE_NETWORK_SERIALIZER(x, y, z, blockMetaAndId);
		ui16 getBlockId() const { return blockMetaAndId & 0xFFF; }
		ui8 getBlockMeta() const { return (blockMetaAndId >> 12) & 15; }
	};
	struct CoinMapping
	{
		i32 coinId;
		i32 itemId;
		DEFINE_NETWORK_SERIALIZER(coinId, itemId);

		CoinMapping() = default;
		CoinMapping(int coinId, int itemId)
		{
			this->coinId = coinId;
			this->itemId = itemId;
		}
	};
	
	struct EnchantmentInfo
	{
		i16 id;
		i16 level;
		DEFINE_NETWORK_SERIALIZER(id, level);
	};
	
	struct Goods
	{
		i32 uniqueId = 0;
		i32 index = 0;
		i32 itemId = 0;
		i32 itemMeta = 0;
		i32 itemNum = 0;
		i32 coinId = 0;
		i32 blockymodsPrice = 0;
		i32 blockmanPrice = 0;
		i32 limit = -1;
		std::string icon;
		std::string desc;
		DEFINE_NETWORK_SERIALIZER(uniqueId, index, itemId, itemMeta, itemNum, coinId, blockymodsPrice, blockmanPrice, limit, icon, desc);
		Goods() = default;
	};
	struct GoodsGroup
	{
		i32 m_index = 0;
		i32 m_category = 0;
		std::string m_icon;
		std::string m_name;
		std::vector<Goods> m_goods;
		DEFINE_NETWORK_SERIALIZER(m_index, m_category, m_icon, m_name, m_goods);
		GoodsGroup() = default;
	};
	struct RespawnGoods
	{
		i32 uniqueId = -1;
		i32 index = 0;
		i32 time = 0;
		i32 coinId = 0;
		i32 blockymodsPrice = 0;
		i32 blockmanPrice = 0;
		i32 times = 0;
		DEFINE_NETWORK_SERIALIZER(uniqueId, index, time, coinId, blockymodsPrice, blockmanPrice, times);
		RespawnGoods() = default;
	};
	struct ItemStackInfo
	{
		bool8 valid;
		i32 id;
		i32 size;
		i32 damage;
		i32 curClipBullet;
		i32 totalBullet;
		i32 index;
		i32 maxDamage;
		bool8 needAdjustStackIndex;
		std::vector<EnchantmentInfo> enchantments;
		DEFINE_NETWORK_SERIALIZER(valid, id, size, damage, curClipBullet, totalBullet, index, maxDamage, needAdjustStackIndex, enchantments);

		ItemStackInfo() = default;
		
	};
}

//S2CPacketAnimate
_BEGIN_PACKET_S2C(S2CPacketType::Animate, DataPacket::emNormal, S2CPacketAnimate)
_SERIALIZE_MEMBER(i32, m_entityRuntimeId)
_SERIALIZE_MEMBER(NETWORK_DEFINE::PacketAnimateType, m_animateType)
_SERIALIZE_MEMBER(i32, m_value)
_END_PACKET

// S2CPacketEntityMovement
_BEGIN_PACKET_S2C(S2CPacketType::EntityMovement, DataPacket::emNormal, S2CPacketEntityMovement)
public:
    // Existing constructors (KEEP THEM)
    S2CPacket(int etyid)
        : m_entityId(etyid)
        , m_x(0)
        , m_y(0)
        , m_z(0)
        , m_yaw(0.0f)
        , m_pitch(0.0f)
        , m_moving(false)
        , m_rotating(false)
    {}

    S2CPacket(int etyid, i16 x, i16 y, i16 z)
        : m_entityId(etyid)
        , m_x(x)
        , m_y(y)
        , m_z(z)
        , m_yaw(0.0f)
        , m_pitch(0.0f)
        , m_moving(true)
        , m_rotating(false)
    {}

    S2CPacket(int etyid, real32 yaw, real32 pitch)
        : m_entityId(etyid)
        , m_x(0)
        , m_y(0)
        , m_z(0)
        , m_yaw(yaw)
        , m_pitch(pitch)
        , m_moving(false)
        , m_rotating(true)
    {}

    S2CPacket(int etyid, i16 x, i16 y, i16 z, real32 yaw, real32 pitch)
        : m_entityId(etyid)
        , m_x(x)
        , m_y(y)
        , m_z(z)
        , m_yaw(yaw)
        , m_pitch(pitch)
        , m_moving(true)
        , m_rotating(true)
    {}

    S2CPacket(Entity* ent)
    {
        EntityPlayerMP* p = static_cast<EntityPlayerMP*>(ent);
        m_entityId = p->entityId;
    
        double dx = p->position.x - p->prevPosition.x;
        double dy = p->position.y - p->prevPosition.y;
        double dz = p->position.z - p->prevPosition.z;
    
        m_x = (i16)(dx * 32.0);
        m_y = (i16)(dy * 32.0);
        m_z = (i16)(dz * 32.0);
    
        m_yaw   = p->yaw;
        m_pitch = p->pitch;
    
        m_moving   = (dx != 0 || dy != 0 || dz != 0);
        m_rotating = true;
    }
_SERIALIZE_MEMBER(i32,    m_entityId)
_SERIALIZE_MEMBER(i16,    m_x)
_SERIALIZE_MEMBER(i16,    m_y)
_SERIALIZE_MEMBER(i16,    m_z)
_SERIALIZE_MEMBER(real32, m_yaw)
_SERIALIZE_MEMBER(real32, m_pitch)
_SERIALIZE_MEMBER(bool8,  m_moving)
_SERIALIZE_MEMBER(bool8,  m_rotating)
_END_PACKET

// S2CPacketUserIn
_BEGIN_PACKET_S2C(S2CPacketType::UserIn, DataPacket::emNormal, S2CPacketUserIn)
_SERIALIZE_MEMBER(ui64, m_platformUserId)
_SERIALIZE_MEMBER(String, m_nickName)
_SERIALIZE_MEMBER(i32, m_teamId)
_SERIALIZE_MEMBER(String, m_teamName)
_SERIALIZE_MEMBER(i32, m_curPlayer)
_SERIALIZE_MEMBER(i32, m_maxPlayer)
_END_PACKET

// S2CPacketUserOut
_BEGIN_PACKET_S2C(S2CPacketType::UserOut, DataPacket::emNormal, S2CPacketUserOut)
_SERIALIZE_MEMBER(ui64, m_platformUserId)
_END_PACKET

// S2CPacketLoginResult
_BEGIN_PACKET_S2C(S2CPacketType::LoginFailure, DataPacket::emNormal, S2CPacketLoginResult)
_SERIALIZE_MEMBER(i32, m_resultCode)
_END_PACKET

// S2CPacketPing
_BEGIN_PACKET_S2C(S2CPacketType::Ping, DataPacket::emNormal, S2CPacketPing)
_SERIALIZE_MEMBER(ui32, m_sendTime)
_END_PACKET

// S2CPacketCheckCSVersionResult
_BEGIN_PACKET_S2C(S2CPacketType::CheckCSVersionResult, DataPacket::emNormal, S2CPacketCheckCSVersionResult)
_SERIALIZE_MEMBER(bool8, m_success)
_SERIALIZE_MEMBER(int, m_serverVersion)
_END_PACKET

//S2CPacketGameInfo
_BEGIN_PACKET_S2C(S2CPacketType::GameInfo, DataPacket::emNormal, S2CPacketGameInfo)
_SERIALIZE_MEMBER(i32, m_playerRuntimeId)
_SERIALIZE_MEMBER(S2CPACKET_DETAIL::Vector3i, spawnPos)
_SERIALIZE_MEMBER(std::vector<String>, recipes)
_SERIALIZE_MEMBER(bool8, isTimeStopped)
_SERIALIZE_MEMBER(i32, sex)
_SERIALIZE_MEMBER(String, m_gameType)
_SERIALIZE_MEMBER(i32, m_defaultIdle)
_SERIALIZE_MEMBER(std::vector<NETWORK_DEFINE::CoinMapping>, m_coinMapping)
_END_PACKET

_BEGIN_PACKET_S2C(S2CPacketType::PlaySound, DataPacket::emNormal, S2CPacketPlaySound)
_SERIALIZE_MEMBER(uint, m_soundType)
_SERIALIZE_MEMBER(i32, m_entityId)
//_SERIALIZE_MEMBER(String, m_soundName)
//_SERIALIZE_MEMBER(real32, m_volumn)
//_SERIALIZE_MEMBER(real32, m_pitch)
_END_PACKET

//S2CPacketSetAllowFlying
_BEGIN_PACKET_S2C(S2CPacketType::SetAllowFlying, DataPacket::emNormal, S2CPacketSetAllowFlying)
_SERIALIZE_MEMBER(bool8, allowFlying)
_END_PACKET

// S2CPacketUpdateBlocks
_BEGIN_PACKET_S2C(S2CPacketType::UpdateBlocks, DataPacket::emNormal, S2CPacketUpdateBlocks)
_SERIALIZE_MEMBER(std::vector<NETWORK_DEFINE::S2CPacketUpdateBlockInfo>, updates)
_END_PACKET

_BEGIN_PACKET_S2C(S2CPacketType::GameStatus, DataPacket::emNormal, S2CPacketGameStatus)
_SERIALIZE_MEMBER(i32, m_status)
_END_PACKET

// S2CPacketChatString
_BEGIN_PACKET_S2C(S2CPacketType::ChatMessageString, DataPacket::emNormal, S2CPacketChatString)
_SERIALIZE_MEMBER(i32, m_chatType)
_SERIALIZE_MEMBER(std::shared_ptr<ChatComponentString>, m_chatComponent)
_END_PACKET

// ChatComponentNotification
_BEGIN_PACKET_S2C(S2CPacketType::ChatMessageNotification, DataPacket::emNormal, S2CPacketChatNotification)
_SERIALIZE_MEMBER(i32, m_chatType)
_SERIALIZE_MEMBER(std::shared_ptr<ChatComponentNotification>, m_chatComponent)
_END_PACKET

// S2CPacketSpawnPlayer
_BEGIN_PACKET_S2C(S2CPacketType::SpawnPlayer, DataPacket::emNormal, S2CPacketSpawnPlayer)
public:
    S2CPacket(Entity* ent)
    {
        EntityPlayerMP* p =
            static_cast<EntityPlayerMP*>(ent);
        m_entityID = p->entityId;

        m_name      = p->getCommandSenderName();
        m_showName = p->getShowName();

        m_posX = (i32)(p->position.x * 32.0f);
        m_posY = (i32)(p->position.y * 32.0f);
        m_posZ = (i32)(p->position.z * 32.0f);

        m_yaw   = p->yaw;
        m_pitch = p->pitch;

        m_invisible = p->isInvisible();
        m_sex       = p->sex;
        m_teamId    = p->getTeamId();
        m_teamName  = p->getTeamName();

        m_platformUserId = p->getPlatformUserId();
        m_defaultIdle    = p->defaultIdle;

        m_isSpYaw        = p->spYaw;
        m_SpYawRadian    = p->spYawRadian;

        m_isNamePerspective = p->namePerspective;
    }
_SERIALIZE_MEMBER(i32, m_entityID)
_SERIALIZE_MEMBER(String, m_name)
_SERIALIZE_MEMBER(String, m_showName)
_SERIALIZE_MEMBER(i32, m_posX)
_SERIALIZE_MEMBER(i32, m_posY)
_SERIALIZE_MEMBER(i32, m_posZ)
_SERIALIZE_MEMBER(real32, m_yaw)
_SERIALIZE_MEMBER(real32, m_pitch)
_SERIALIZE_MEMBER(bool8, m_invisible)
_SERIALIZE_MEMBER(i32, m_sex)
_SERIALIZE_MEMBER(i32, m_teamId)
_SERIALIZE_MEMBER(String, m_teamName)
_SERIALIZE_MEMBER(ui64, m_platformUserId)
_SERIALIZE_MEMBER(i32, m_defaultIdle)
_SERIALIZE_MEMBER(bool8, m_isSpYaw)
_SERIALIZE_MEMBER(real32, m_SpYawRadian)
_SERIALIZE_MEMBER(bool8, m_isNamePerspective)
_END_PACKET

// S2CPacketUpdateShop
_BEGIN_PACKET_S2C(S2CPacketType::UpdateShop, DataPacket::emNormal, S2CPacketUpdateShop)
_SERIALIZE_MEMBER(std::vector<NETWORK_DEFINE::GoodsGroup>, m_goods)
_SERIALIZE_MEMBER(std::vector<NETWORK_DEFINE::RespawnGoods>, m_respawnGoods)
_END_PACKET

// S2CPacketChestInventory
_BEGIN_PACKET_S2C(S2CPacketType::ChestInventory, DataPacket::emNormal, S2CPacketChestInventory)
_SERIALIZE_MEMBER(i32, entityId)
_SERIALIZE_MEMBER(i16, blockPosX)
_SERIALIZE_MEMBER(i16, blockPosY)
_SERIALIZE_MEMBER(i16, blockPosZ)
_SERIALIZE_MEMBER(i32, face)
_SERIALIZE_MEMBER(S2CPACKET_DETAIL::Vector3, hitPos)
_SERIALIZE_MEMBER(std::vector<NETWORK_DEFINE::ItemStackInfo>, chestInventory)
_END_PACKET

//S2CPacketSyncEntityHealth
_BEGIN_PACKET_S2C(S2CPacketType::SyncEntityHealth, DataPacket::emNormal, S2CPacketSyncEntityHealth)
_SERIALIZE_MEMBER(i32, entityId)
_SERIALIZE_MEMBER(float, health)
_SERIALIZE_MEMBER(float, maxHealth)
_END_PACKET

//S2CPacketEntityHurtTime
_BEGIN_PACKET_S2C(S2CPacketType::EntityHurtTime, DataPacket::emNormal, S2CPacketEntityHurtTime)
_SERIALIZE_MEMBER(i32, entityId)
_SERIALIZE_MEMBER(float, time)
_END_PACKET

// S2CPacketRequestResult
_BEGIN_PACKET_S2C(S2CPacketType::RequestResult, DataPacket::emNormal, S2CPacketRequestResult)
_SERIALIZE_MEMBER(i32, itemId)
_SERIALIZE_MEMBER(i32, resultCode)
_SERIALIZE_MEMBER(String, resultMessage)
_END_PACKET

// S2CPacketGameTipNotification
_BEGIN_PACKET_S2C(S2CPacketType::GameTipNotification, DataPacket::emNormal, S2CPacketGameTipNotification)
_SERIALIZE_MEMBER(i32, m_tipType)
_SERIALIZE_MEMBER(std::shared_ptr<ChatComponentNotification>, m_chatComponent)
_END_PACKET

// S2CPacketEntityTeleport (absolute position, used by resetPos / respawn)
_BEGIN_PACKET_S2C(S2CPacketType::EntityTeleport, DataPacket::emNormal, S2CPacketEntityTeleport)
public:
	S2CPacket(int eid, int x, int y, int z, real32 yaw, real32 pitch)
		: m_entityId(eid)
		, m_x(x)
		, m_y(y)
		, m_z(z)
		, m_yaw(yaw)
		, m_pitch(pitch)
	{}
_SERIALIZE_MEMBER(i32, m_entityId)
_SERIALIZE_MEMBER(i32, m_x)
_SERIALIZE_MEMBER(i32, m_y)
_SERIALIZE_MEMBER(i32, m_z)
_SERIALIZE_MEMBER(real32, m_yaw)
_SERIALIZE_MEMBER(real32, m_pitch)
_END_PACKET

// S2CPacketSettlement
_BEGIN_PACKET_S2C(S2CPacketType::Settlement, DataPacket::emNormal, S2CPacketSettlement)
_SERIALIZE_MEMBER(String, m_gameType)
_SERIALIZE_MEMBER(String, m_gameResult)
_END_PACKET

// S2CPacketGameover
_BEGIN_PACKET_S2C(S2CPacketType::Gameover, DataPacket::emNormal, S2CPacketGameover)
_SERIALIZE_MEMBER(String, m_overMessage)
_SERIALIZE_MEMBER(i32, m_code)
_END_PACKET

// S2CPacketPlayerSettlement
_BEGIN_PACKET_S2C(S2CPacketType::PlayerSettlement, DataPacket::emNormal, S2CPacketPlayerSettlement)
_SERIALIZE_MEMBER(String, m_result)
_SERIALIZE_MEMBER(bool8, m_isNextServer)
_END_PACKET

// S2CPacketGameSettlement
_BEGIN_PACKET_S2C(S2CPacketType::GameSettlement, DataPacket::emNormal, S2CPacketGameSettlement)
_SERIALIZE_MEMBER(String, m_result)
_SERIALIZE_MEMBER(bool8, m_isNextServer)
_END_PACKET

// S2CPacketPlayerLifeStatus
_BEGIN_PACKET_S2C(S2CPacketType::PlayerLifeStatus, DataPacket::emNormal, S2CPacketPlayerLifeStatus)
_SERIALIZE_MEMBER(ui64, m_platformUserId)
_SERIALIZE_MEMBER(bool8, m_isLife)
_END_PACKET

// S2CPacketBedDestroy
_BEGIN_PACKET_S2C(S2CPacketType::BedDestroy, DataPacket::emNormal, S2CPacketBedDestroy)
_SERIALIZE_MEMBER(i32, m_teamId)
_END_PACKET

// S2CPacketRespawnCountdown
_BEGIN_PACKET_S2C(S2CPacketType::RespawnCountdown, DataPacket::emNormal, S2CPacketRespawnCountdown)
_SERIALIZE_MEMBER(i32, m_second)
_END_PACKET

// S2CPacketAllPlayerTeamInfo
_BEGIN_PACKET_S2C(S2CPacketType::AllPlayerTeamInfo, DataPacket::emNormal, S2CPacketAllPlayerTeamInfo)
_SERIALIZE_MEMBER(String, m_result)
_END_PACKET

// S2CPacketChangePlayerTeam
_BEGIN_PACKET_S2C(S2CPacketType::ChangePlayerTeam, DataPacket::emNormal, S2CPacketChangePlayerTeam)
_SERIALIZE_MEMBER(ui64, m_platformUserId)
_SERIALIZE_MEMBER(i32, m_teamId)
_END_PACKET

// S2CPacketSelectRoleData
_BEGIN_PACKET_S2C(S2CPacketType::SelectRoleData, DataPacket::emNormal, S2CPacketSelectRoleData)
_SERIALIZE_MEMBER(String, result)
_END_PACKET

// S2CPacketNotifyGetItem
_BEGIN_PACKET_S2C(S2CPacketType::NotifyGetItem, DataPacket::emNormal, S2CPacketNotifyGetItem)
_SERIALIZE_MEMBER(i32, itemId)
_SERIALIZE_MEMBER(i32, meta)
_SERIALIZE_MEMBER(i32, count)
_END_PACKET

// S2CPacketShowBuyRespawn
_BEGIN_PACKET_S2C(S2CPacketType::ShowBuyRespawn, DataPacket::emNormal, S2CPacketShowBuyRespawn)
_SERIALIZE_MEMBER(i32, times)
_END_PACKET

// S2CPacketBuyRespawnResult
_BEGIN_PACKET_S2C(S2CPacketType::BuyRespawnResult, DataPacket::emNormal, S2CPacketBuyRespawnResult)
_SERIALIZE_MEMBER(i32, code)
_SERIALIZE_MEMBER(String, result)
_END_PACKET

// S2CPacketShowGoNpcMerchant
_BEGIN_PACKET_S2C(S2CPacketType::ShowGoNpcMerchant, DataPacket::emNormal, S2CPacketShowGoNpcMerchant)
_SERIALIZE_MEMBER(i32, entityId)
_SERIALIZE_MEMBER(float, x)
_SERIALIZE_MEMBER(float, y)
_SERIALIZE_MEMBER(float, z)
_SERIALIZE_MEMBER(float, yaw)
_END_PACKET

// S2CPacketRankData
_BEGIN_PACKET_S2C(S2CPacketType::RankData, DataPacket::emNormal, S2CPacketRankData)
_SERIALIZE_MEMBER(i32, entityId)
_SERIALIZE_MEMBER(String, result)
_END_PACKET

// S2CPacketChangeAircraftUI
_BEGIN_PACKET_S2C(S2CPacketType::ChangeAircraftUI, DataPacket::emNormal, S2CPacketChangeAircraftUI)
_SERIALIZE_MEMBER(bool8, isShowUI)
_END_PACKET

// S2CPacketMemberLeftAndKill
_BEGIN_PACKET_S2C(S2CPacketType::MemberLeftAndKill, DataPacket::emNormal, S2CPacketMemberLeftAndKill)
_SERIALIZE_MEMBER(i32, m_left)
_SERIALIZE_MEMBER(i32, m_kill)
_END_PACKET

// S2CPacketSkillType
_BEGIN_PACKET_S2C(S2CPacketType::SkillType, DataPacket::emNormal, S2CPacketSkillType)
_SERIALIZE_MEMBER(i32, skillType)
_SERIALIZE_MEMBER(float, duration)
_SERIALIZE_MEMBER(float, coldDownTime)
_END_PACKET

// S2CPacketHideAndSeekBtnStatus
_BEGIN_PACKET_S2C(S2CPacketType::SyncHideAndSeekBtnStatus, DataPacket::emNormal, S2CPacketHideAndSeekBtnStatus)
_SERIALIZE_MEMBER(bool, isShowChangeActorBtn)
_SERIALIZE_MEMBER(bool, isShowChangeCameraBtn)
_SERIALIZE_MEMBER(bool, isShowOtherBtn)
_END_PACKET

// S2CPacketPickUpItemOrder
_BEGIN_PACKET_S2C(S2CPacketType::PickUpItemOrder, DataPacket::emNormal, S2CPacketPickUpItemOrder)
_SERIALIZE_MEMBER(i32, itemId)
_SERIALIZE_MEMBER(i32, pickUpPrice)
_SERIALIZE_MEMBER(i32, moneyType)
_SERIALIZE_MEMBER(i32, itemEntityId)
_END_PACKET

// S2CPacketSyncGameTimeShowUi
_BEGIN_PACKET_S2C(S2CPacketType::SyncGameTimeShowUi, DataPacket::emNormal, S2CPacketSyncGameTimeShowUi)
_SERIALIZE_MEMBER(int, time)
_SERIALIZE_MEMBER(bool, isShowUI)
_END_PACKET

// S2CPacketSyncCreateArrowTipMark
_BEGIN_PACKET_S2C(S2CPacketType::SyncCreateArrowTipMark, DataPacket::emNormal, S2CPacketSyncCreateArrowTipMark)
_SERIALIZE_MEMBER(int, destoryTime)
_SERIALIZE_MEMBER(S2CPACKET_DETAIL::Vector3, sourcePostion)
_SERIALIZE_MEMBER(S2CPACKET_DETAIL::Vector3, targetPostion)
_SERIALIZE_MEMBER(float, distances)
_END_PACKET

// S2CPacketSyncChangeEntityPerspece
_BEGIN_PACKET_S2C(S2CPacketType::SyncChangeEntityPerspece, DataPacket::emNormal, S2CPacketSyncChangeEntityPerspece)
_SERIALIZE_MEMBER(int, View)
_END_PACKET

// S2CPacketUpdateRealTimeRankInfo
_BEGIN_PACKET_S2C(S2CPacketType::UpdateRealTimeRankInfo, DataPacket::emNormal, S2CPacketUpdateRealTimeRankInfo)
_SERIALIZE_MEMBER(String, result)
_END_PACKET

// S2CPacketUpdateGameMonsterInfo
_BEGIN_PACKET_S2C(S2CPacketType::UpdateGameMonsterInfo, DataPacket::emNormal, S2CPacketUpdateGameMonsterInfo)
_SERIALIZE_MEMBER(i32, currCheckPointNum)
_SERIALIZE_MEMBER(i32, surplusMonsterNum)
_SERIALIZE_MEMBER(i32, surplusCheckPointNum)
_END_PACKET

// S2CPacketUpdateBossBloodStrip
_BEGIN_PACKET_S2C(S2CPacketType::UpdateBossBloodStrip, DataPacket::emNormal, S2CPacketUpdateBossBloodStrip)
_SERIALIZE_MEMBER(i32, currBloodStrip)
_SERIALIZE_MEMBER(i32, maxBloodStrip)
_END_PACKET

// S2CPacketShowUpgradeResourceUI
_BEGIN_PACKET_S2C(S2CPacketType::ShowUpgradeResourceUI, DataPacket::emNormal, S2CPacketShowUpgradeResourceUI)
_SERIALIZE_MEMBER(i32, itemId)
_SERIALIZE_MEMBER(i32, itemNum)
_SERIALIZE_MEMBER(i32, resourceId)
_SERIALIZE_MEMBER(String, tipString)
_END_PACKET

// S2CPacketManorBtnVisible
_BEGIN_PACKET_S2C(S2CPacketType::ManorBtnVisible, DataPacket::emNormal, S2CPacketManorBtnVisible)
_SERIALIZE_MEMBER(bool, visible)
_END_PACKET

// S2CPacketCallOnManorResetClient
_BEGIN_PACKET_S2C(S2CPacketType::CallOnManorResetClient, DataPacket::emNormal, S2CPacketCallOnManorResetClient)
_SERIALIZE_MEMBER(ui64, m_targetUserId)
_END_PACKET

// S2CPacketUpdateBasementLife
_BEGIN_PACKET_S2C(S2CPacketType::UpdateBasementLife, DataPacket::emNormal, S2CPacketUpdateBasementLife)
_SERIALIZE_MEMBER(float, curLife)
_SERIALIZE_MEMBER(float, maxLife)
_END_PACKET

// S2CPacketShowBuildWarBlockBtn
_BEGIN_PACKET_S2C(S2CPacketType::ShowBuildWarBlockBtn, DataPacket::emNormal, S2CPacketShowBuildWarBlockBtn)
_SERIALIZE_MEMBER(bool, isNeedOpen)
_END_PACKET

// S2CPacketShowBuildWarPlayNum
_BEGIN_PACKET_S2C(S2CPacketType::ShowBuildWarPlayNum, DataPacket::emNormal, S2CPacketShowBuildWarPlayNum)
_SERIALIZE_MEMBER(ui8, cur_num)
_SERIALIZE_MEMBER(ui8, max_num)
_END_PACKET

// S2CPacketShowBuildWarLeftTime
_BEGIN_PACKET_S2C(S2CPacketType::ShowBuildWarLeftNum, DataPacket::emNormal, S2CPacketShowBuildWarLeftTime)
_SERIALIZE_MEMBER(bool, show)
_SERIALIZE_MEMBER(ui16, left_time)
_SERIALIZE_MEMBER(String, theme)
_END_PACKET

// S2CPacketShowGrade
_BEGIN_PACKET_S2C(S2CPacketType::ShowBuildWarGrade, DataPacket::emNormal, S2CPacketShowGrade)
_SERIALIZE_MEMBER(bool, openOrClose)
_SERIALIZE_MEMBER(bool, show)
_SERIALIZE_MEMBER(String, msg)
_SERIALIZE_MEMBER(ui8, left_time)
_END_PACKET

// S2CPacketShowGuessResult
_BEGIN_PACKET_S2C(S2CPacketType::ShowBuildWarGuessResult, DataPacket::emNormal, S2CPacketShowGuessResult)
_SERIALIZE_MEMBER(bool, right)
_SERIALIZE_MEMBER(int, rank)
_END_PACKET

// S2CPacketShowGuessUi
_BEGIN_PACKET_S2C(S2CPacketType::ShowBuildWarGuessUi, DataPacket::emNormal, S2CPacketShowGuessUi)
_SERIALIZE_MEMBER(String, info)
_SERIALIZE_MEMBER(int, guess_room_id)
_END_PACKET

// S2CPacketGameSettlementExtra
_BEGIN_PACKET_S2C(S2CPacketType::GameSettlementExtra, DataPacket::emNormal, S2CPacketGameSettlementExtra)
_SERIALIZE_MEMBER(bool, guess_right)
_SERIALIZE_MEMBER(String, guess_name)
_SERIALIZE_MEMBER(int, guess_reward)
_END_PACKET

// S2CPacketCustomTipMsg
_BEGIN_PACKET_S2C(S2CPacketType::CustomTipMsg, DataPacket::emNormal, S2CPacketCustomTipMsg)
_SERIALIZE_MEMBER(String, messageLang)
_SERIALIZE_MEMBER(String, extra)
_END_PACKET

// S2CPacketTeamResourcesUpdate
_BEGIN_PACKET_S2C(S2CPacketType::TeamResourcesUpdate, DataPacket::emNormal, S2CPacketTeamResourcesUpdate)
_SERIALIZE_MEMBER(String, m_data)
_END_PACKET

// S2CPacketCloseBGM
_BEGIN_PACKET_S2C(S2CPacketType::CloseBGM, DataPacket::emNormal, S2CPacketCloseBGM)
_END_PACKET

// S2CPacketBuildProgress
_BEGIN_PACKET_S2C(S2CPacketType::BuildProgress, DataPacket::emNormal, S2CPacketBuildProgress)
_SERIALIZE_MEMBER(String, name)
_SERIALIZE_MEMBER(int, curProgress)
_SERIALIZE_MEMBER(int, maxProgress)
_SERIALIZE_MEMBER(String, iconPath)
_END_PACKET

// S2CPacketConsumeCoinTip
_BEGIN_PACKET_S2C(S2CPacketType::ConsumeCoinTip, DataPacket::emNormal, S2CPacketConsumeCoinTip)
_SERIALIZE_MEMBER(String, message)
_SERIALIZE_MEMBER(int, coinId)
_SERIALIZE_MEMBER(int, price)
_SERIALIZE_MEMBER(String, extra)
_END_PACKET

// S2CPacketEnterOtherGame
_BEGIN_PACKET_S2C(S2CPacketType::EnterOtherGame, DataPacket::emNormal, S2CPacketEnterOtherGame)
_SERIALIZE_MEMBER(String, gameType)
_SERIALIZE_MEMBER(ui64, targetId)
_SERIALIZE_MEMBER(String, mapId)
_END_PACKET

// S2CPacketKillMsg
_BEGIN_PACKET_S2C(S2CPacketType::KillMsg, DataPacket::emNormal, S2CPacketKillMsg)
_SERIALIZE_MEMBER(String, data)
_END_PACKET

// S2CPacketShowPersonalShop
_BEGIN_PACKET_S2C(S2CPacketType::ShowPersonalShop, DataPacket::emNormal, S2CPacketShowPersonalShop)
_END_PACKET

// S2CPacketShowPlayerOperation
_BEGIN_PACKET_S2C(S2CPacketType::ShowPlayerOperation, DataPacket::emNormal, S2CPacketShowPlayerOperation)
_SERIALIZE_MEMBER(ui64, m_targetUserId)
_SERIALIZE_MEMBER(String, m_targetUserName)
_END_PACKET

// S2CPacketGotoOtherGame
_BEGIN_PACKET_S2C(S2CPacketType::GotoOtherGame, DataPacket::emNormal, S2CPacketGotoOtherGame)
_SERIALIZE_MEMBER(ui64, targetUserId)
_SERIALIZE_MEMBER(String, gameType)
_SERIALIZE_MEMBER(String, mapId)
_END_PACKET

// S2CPacketChangeGuideArrowStatus
_BEGIN_PACKET_S2C(S2CPacketType::ChangeGuideArrowStatus, DataPacket::emNormal, S2CPacketChangeGuideArrowStatus)
_SERIALIZE_MEMBER(S2CPACKET_DETAIL::Vector3, arrowPos)
_SERIALIZE_MEMBER(bool, flag)
_END_PACKET

// S2CPacketAddWallText
_BEGIN_PACKET_S2C(S2CPacketType::AddWallText, DataPacket::emNormal, S2CPacketAddWallText)
_SERIALIZE_MEMBER(String, text)
_SERIALIZE_MEMBER(S2CPACKET_DETAIL::Vector3, textPos)
_SERIALIZE_MEMBER(float, scale)
_SERIALIZE_MEMBER(float, yaw)
_SERIALIZE_MEMBER(float, pitch)
_SERIALIZE_MEMBER(float, r)
_SERIALIZE_MEMBER(float, g)
_SERIALIZE_MEMBER(float, b)
_SERIALIZE_MEMBER(float, a)
_END_PACKET

// S2CPacketDeleteWallText
_BEGIN_PACKET_S2C(S2CPacketType::DeleteWallText, DataPacket::emNormal, S2CPacketDeleteWallText)
_SERIALIZE_MEMBER(S2CPACKET_DETAIL::Vector3, textPos)
_END_PACKET

#endif




