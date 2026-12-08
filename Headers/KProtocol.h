#ifndef KPROTOCOL_H
#define KPROTOCOL_H

#ifndef __linux
#ifdef _STANDALONE
#include "GameDataDef.h"
#else
#include "../sources/Core/src/GameDataDef.h"
#endif
#else
#include "GameDataDef.h"
#include <string.h>
#endif

#include "KProtocolDef.h"
#include "KRelayProtocol.h"

#pragma pack(push, enter_protocol)
#pragma	pack(1)

#define	PROTOCOL_MSG_TYPE	BYTE
#define PROTOCOL_MSG_SIZE	(sizeof(PROTOCOL_MSG_TYPE))
#define	MAX_PROTOCOL_NUM	200

// Current Release/Client wire layouts. Unknown fields are sent as zero.
// Legacy structures below remain available to the original source client.
// Current 86: state is at +7; optional sentence starts after the 12-byte prefix.
struct GAME_NPC_MENU_STATE_SYNC
{
	BYTE ProtocolType;
	WORD Length;
	DWORD NpcID;
	BYTE State;
	DWORD unknown_1;
};

static_assert(sizeof(GAME_NPC_MENU_STATE_SYNC) == 12, "86 menu state prefix");
static_assert(offsetof(GAME_NPC_MENU_STATE_SYNC, State) == 7, "86 menu state byte");

struct GAME_TEAM_LEAVE_SYNC
{
	BYTE ProtocolType;
	DWORD m_dwNpcID;
};

struct GAME_TEAM_CHANGE_CAPTAIN_SYNC
{
	BYTE ProtocolType;
	DWORD m_dwCaptainID;
	DWORD m_dwMemberID;
	BYTE State; // Current team admission state, retained across captain changes.
};

static_assert(sizeof(GAME_TEAM_LEAVE_SYNC) == 5, "6A team leave");
static_assert(sizeof(GAME_TEAM_CHANGE_CAPTAIN_SYNC) == 10, "6B captain change");

struct GAME_WORLD_SYNC
{
	BYTE ProtocolType;
	DWORD SubWorld;
	DWORD Region;
	BYTE Weather;
	DWORD Frame;
	LONG ResourceId;
	DWORD MapX;
	DWORD MapY;
};

// Current client: 60 wire slots, ordinary teams use at most 12.
struct GAME_TEAM_SELF_SYNC
{
	BYTE ProtocolType;
	BYTE State;
	BYTE unknown_1;
	DWORD NpcID[60];
	char Name[60][32];
	DWORD TeamID;
	DWORD unknown_2;
	BYTE Level[60];
	DWORD unknown_3[60];
	BYTE LargeTeamFlag;
};

// F8/1A: WORD length includes subtype, followed by 16-byte positions.
struct GAME_TEAM_POSITION_ENTRY
{
	DWORD NpcID;
	DWORD MapID;
	DWORD X;
	DWORD Y;
};

struct GAME_TEAM_POSITION_SYNC
{
	BYTE ProtocolType;
	WORD Length;
	BYTE SubType;
	GAME_TEAM_POSITION_ENTRY Member[MAX_TEAM_MEMBER + 1];
};

static_assert(sizeof(GAME_TEAM_POSITION_ENTRY) == 16, "F8/1A team position entry");
static_assert(offsetof(GAME_TEAM_POSITION_SYNC, Member) == 4, "F8/1A entries offset");

// B8 is a variable-length list: WORD payload length, then 12-byte entries.
// The current client reads maximum life before current life (not the reverse).
struct GAME_TEAM_HEALTH_ENTRY
{
	DWORD NpcID;
	DWORD LifeMax;
	DWORD Life;
};

struct GAME_TEAM_HEALTH_SYNC
{
	BYTE ProtocolType;
	WORD Length;
	GAME_TEAM_HEALTH_ENTRY Member[MAX_TEAM_MEMBER + 1];
};

static_assert(sizeof(GAME_TEAM_HEALTH_ENTRY) == 12, "B8 team life entry");
static_assert(offsetof(GAME_TEAM_HEALTH_SYNC, Member) == 3, "B8 entries offset");

struct GAME_TEAM_MEMBER_SYNC
{
	BYTE ProtocolType;
	BYTE Level;
	DWORD NpcID;
	char Name[32];
	DWORD unknown_1;
};

static_assert(sizeof(GAME_TEAM_SELF_SYNC) == 2472, "63 team snapshot");
static_assert(offsetof(GAME_TEAM_SELF_SYNC, TeamID) == 2163, "63 team ID");
static_assert(offsetof(GAME_TEAM_SELF_SYNC, Level) == 2171, "63 levels");
static_assert(sizeof(GAME_TEAM_MEMBER_SYNC) == 42, "69 team member");

// F3 is a forced relocation, not the periodic 4E movement snapshot.
struct GAME_NPC_POSITION_SYNC
{
	BYTE ProtocolType;
	DWORD ID;
	DWORD MapX;
	DWORD MapY;
	WORD OffX;
	WORD OffY;
	BYTE unknown_1[3];
	DWORD PositionSyncToken;
};

static_assert(sizeof(GAME_NPC_POSITION_SYNC) == 24, "F3 forced position sync");
static_assert(offsetof(GAME_NPC_POSITION_SYNC, PositionSyncToken) == 20, "F3 echoed token");

struct GAME_TIMED_SYNC_END
{
	BYTE ProtocolType;
	DWORD TimeBase;
	DWORD TimeOffset;
	BYTE Mode;
	DWORD ModeValue;
};

static_assert(sizeof(GAME_TIMED_SYNC_END) == 14, "43 timed sync end");
static_assert(offsetof(GAME_TIMED_SYNC_END, ModeValue) == 10, "43 mode value offset");

struct GAME_NPC_SYNC
{
	BYTE ProtocolType;
	WORD m_wLength;
	BYTE Camp;
	BYTE CurrentCamp;
	BYTE m_bySeries;
	BYTE LifePerCent;
	BYTE m_btMenuState;
	BYTE m_Doing;
	BYTE m_btKind;
	DWORD ID;
	DWORD NpcSettingIdx;
	WORD unknown_1;
	DWORD OwnerId; // Kind 6: summoning player entity ID; otherwise zero.
	DWORD unknown_3;
	WORD unknown_4;
	WORD unknown_5;
	DWORD RebirthState; // 4C+32: high bit 0x80 is initialized, low 7 bits player rebirth count.
	DWORD LifeMax;
	BYTE unknown_7;
	WORD MapX;
	WORD MapY;
	BYTE MapHigh;
	WORD OffX;
	WORD OffY;
	WORD TargetX;
	WORD TargetY;
	BYTE TargetHigh;
	WORD unknown_8;
	WORD SnapshotX;
	WORD SnapshotY;
	BYTE SnapshotHigh;
	BYTE unknown_9;
	DWORD unknown_10; // 2026-12-03: message offset 0x3F, zero in the observed sessions.
	char m_szName[35]; // NUL name, zero state flag, empty NUL title.
};


struct GAME_SUMMON_SYNC
{
	BYTE ProtocolType;
	WORD SkillId;
	WORD LifeMax;
	WORD Life;
	WORD DamageMax;
	WORD DamageMin;
	WORD Dodge;
	WORD AttackRating;
	WORD Defense;
	BYTE AttackMode; // 1 active, 0 passive.
	short AttackSpeed;
	short CastSpeed;
};
static_assert(sizeof(GAME_SUMMON_SYNC) == 22, "C4 summon attributes");

struct GAME_PLAYER_SYNC
{
	BYTE ProtocolType;
	WORD m_wLength;
	BYTE WalkSpeed;
	BYTE RunSpeed;
	SHORT AttackSpeed;
	SHORT CastSpeed;
	BYTE HelmType;
	BYTE ArmorType;
	WORD WeaponType;
	BYTE HorseType;
	BYTE ShoulderType;
	BYTE unknown_1;
	BYTE RankID;
	DWORD ID;
	BYTE m_btSomeFlag;
	DWORD Portrait;
};

struct GAME_PLAYER_NORMAL_SYNC
{
	BYTE ProtocolType;
	BYTE unknown_1;
	DWORD ID;
	BYTE RunSpeed;
	SHORT AttackSpeed;
	SHORT CastSpeed;
	BYTE HelmType;
	BYTE ArmorType;
	WORD WeaponType;
	BYTE HorseType;
	BYTE ShoulderType;
	BYTE unknown_2;
	BYTE RankID;
	BYTE m_btSomeFlag;
	BYTE AppearanceFlags;
	WORD AppearanceType;
	WORD unknown_5;
};

struct GAME_TONG_SELF_INFO_SYNC
{
	BYTE ProtocolType;
	WORD m_wLength;
	BYTE m_btMsgId;
	BYTE m_btJoinFlag;
	BYTE m_btFigure;
	BYTE m_btCamp;
	BYTE unknown_1;
	char m_szTongName[32];
	char m_szTitle[32];
	char m_szMaster[32];
};

struct GAME_CURPLAYER_SYNC
{
	BYTE ProtocolType;
	BYTE unknown_1;
	DWORD ID;
	BYTE Level;
	BYTE Sex;
	BYTE unknown_2;
	BYTE Series;
	WORD LifeMax;
	WORD StaminaMax;
	WORD ManaMax;
	DWORD Portrait;
	WORD unknown_4;
	WORD Strength;
	WORD Dexterity;
	WORD Vitality;
	WORD Energy;
	WORD Defense;
	DWORD Exp;
	DWORD unknown_5;
	BYTE unknown_6;
	BYTE unknown_7;
	DWORD unknown_8;
	WORD WorldRank;
	WORD unknown_9;
	LONG Money;
	LONG TongBei;
	DWORD Reputation;
	DWORD WeightMax;
	WORD unknown_10;
	DWORD unknown_11;
	BYTE unknown_12[10];
	DWORD unknown_13;
	DWORD unknown_14;
	DWORD unknown_15;
	DWORD ServerTime;
};

// Current client: 0xBA updates reputation without reinitializing player/items.
struct GAME_REPUTATION_SYNC
{
	BYTE ProtocolType;
	DWORD Reputation;
};

// Official 20261130 weight exchange: 0xBB carries the final maximum weight.
struct GAME_MAXIMUM_WEIGHT_SYNC
{
	BYTE ProtocolType;
	DWORD MaximumWeight;
};

struct GAME_CURPLAYER_NORMAL_SYNC
{
	BYTE ProtocolType;
	LONG m_shLife;
	SHORT m_shStamina;
	SHORT m_shMana;
	WORD unknown_1;
	BYTE m_btTeamData;
};

// 当前客户端 F8/48：冻结开关，+8按有符号字节读取；正式服样本为0/1。
struct GAME_NPC_FREEZE_SYNC
{
	BYTE ProtocolType;
	WORD Length;
	BYTE SubType;
	DWORD ID;
	char State;
};

struct GAME_NPC_NORMAL_SYNC
{
	BYTE ProtocolType;
	BYTE WarState;
	BYTE unknown_1;
	BYTE Camp;
	DWORD ID;
	DWORD MapX;
	DWORD MapY;
	DWORD unknown_2;
	BYTE LifePerCent;
	DWORD LifeMax;
	BYTE Doing;
	BYTE unknown_3;
	BYTE unknown_4;
	BYTE unknown_5;
};

struct GAME_NPC_PLAYER_NORMAL_SYNC
{
	BYTE ProtocolType;
	DWORD m_dwNpcID;
	DWORD m_dwMapX;
	DWORD m_dwMapY;
	WORD m_wOffX;
	WORD m_wOffY;
	BYTE unknown_1[7];
};

struct GAME_SKILL_SYNC_DATA
{
	WORD SkillId;
	BYTE SkillLevel;
	BYTE unknown_1;			// 客户端 7C5F60 写入 NPCSKILL+0x44；法器主动技能改由 0xF8 0x06/0x07 同步到 +0x40。
	BYTE SkillStatus;
	DWORD TotalExp;
};

// 当前客户端扩展技能冷却：F8/2D为相对剩余帧，F8/4B为绝对世界帧列表。
struct GAME_SKILL_COOLDOWN_SYNC
{
	BYTE ProtocolType;
	WORD Length;
	BYTE SubType;
	DWORD SkillId;
	BYTE unknown_1; // 正式服为1，客户端以该字段大于0作为处理条件。
	WORD RemainingFrames;
};

struct GAME_SKILL_COOLDOWN_RECORD
{
	WORD SkillId;
	DWORD NextCastFrame;
};

struct GAME_SKILL_COOLDOWN_LIST_HEADER
{
	BYTE ProtocolType;
	WORD Length;
	BYTE SubType;
	BYTE Count;
};

// 扩展特殊/法器主动技能同步：F8/06 添加或更新（写入 NPCSKILL+0x40），F8/07 移除并清除。
struct GAME_SPECIAL_SKILL_SYNC
{
	BYTE ProtocolType;		// 0xF8
	WORD Length;			// sizeof(GAME_SPECIAL_SKILL_SYNC) - 1 = 12
	BYTE SubType;			// 0x06=添加/更新, 0x07=移除
	WORD SkillId;			// +4
	BYTE SkillLevel;		// +6
	BYTE SkillStatus;		// +7 (0x06 填 3)
	BYTE SkillCategory;		// +8 (1 或 2；2=法器主动技能)
	DWORD NextCastFrame;	// +9 (0x06 冷却目标世界帧或 0)
};

// 当前客户端 7BE0E0 / 712450：状态、累计熟练度、技能号、永久等级。
struct GAME_SKILL_LEVEL_SYNC
{
	BYTE ProtocolType;
	BYTE SkillStatus;
	DWORD TotalExp;
	DWORD SkillId;
	DWORD SkillLevel;
};

// 20261103 客户端 7C4F80：仅同步技能号和累计熟练度。
struct GAME_SKILL_EXP_SYNC
{
	BYTE ProtocolType;
	DWORD SkillId;
	DWORD TotalExp;
};

struct GAME_SKILL_BUFF_DATA
{
	int RemainingSeconds;
	BYTE BuffKind;
	WORD Value1;
	WORD Value2;
};

struct GAME_SKILL_BUFF_SYNC
{
	BYTE ProtocolType;
	WORD Length;
	BYTE SubType;
	BYTE Count;
	GAME_SKILL_BUFF_DATA Buffs[16];
};

struct GAME_SKILL_BUFF_CHANGE
{
	BYTE ProtocolType;
	WORD Length;
	BYTE SubType;
	BYTE ApplyEffect;
	GAME_SKILL_BUFF_DATA Buff;
};

// Game.unpacked.20261103: F7 -> 7C4F00 -> 707260。
// 增加记录为15字节，记录之后为DWORD实例标识的删除列表；Length不含协议字节。
struct GAME_IB_BUFF_DATA
{
	WORD TemplateId;
	DWORD InstanceId;		// +2，客户端删除分支按此DWORD匹配实例。
	DWORD RemainingSeconds;
	BYTE unknown_1;			// +10，客户端属性计算参数；单层临仙露固定为1。
	DWORD unknown_2;
};

struct GAME_SKILL_SYNC
{
	BYTE ProtocolType;
	WORD m_wProtocolLong;
	GAME_SKILL_SYNC_DATA m_sAllSkill[80];
};

// Current client 7C5380: fixed 65-byte F4 update, after the item has been created.
struct GAME_ITEM_SOCKET_SYNC_DATA
{
	WORD GemID;
	WORD TypeID;
};

struct GAME_ITEM_SOCKETS_SYNC
{
	BYTE ProtocolType;
	DWORD ID;
	DWORD GrowthSpiritData;	// +5, detail14 instrument growth/spirit (low16=spirit, bits16..23=growth%); consumed by 73F690.
	DWORD unknown_2;		// +9, not read by current 7C5380.
	GAME_ITEM_SOCKET_SYNC_DATA Sockets[4];	// +13, gem ID then socket type ID.
	DWORD GemSeeds[4];	// +29, independent gem attribute seeds.
	DWORD unknown_3;		// +45, copied through 73ECD0; current generated items have no such extension.
	BYTE unknown_4[16];	// +49, extra jade-pendant generation state, not a socket attribute array.
};

struct GAME_ITEM_SYNC
{
	BYTE ProtocolType;
	DWORD m_ID;
	BYTE m_Genre;
	WORD m_Detail;
	WORD m_Particur;
	BYTE m_Series;
	BYTE m_Level;
	BYTE m_btPlace;
	BYTE m_btX;
	BYTE m_btY;
	BYTE m_Luck;
	BYTE m_MagicLevel[6];
	WORD m_Version;
	WORD m_Durability;
	DWORD m_RandomSeed;
	DWORD unknown_1;
	BYTE unknown_2;
	BYTE Count;
	BYTE unknown_3;
	DWORD unknown_4;
	BYTE unknown_5;
	DWORD ValidityStartTime;
	BYTE StateFlags;
	BYTE unknown_6;
	DWORD unknown_7;
	BYTE unknown_8;
	BYTE BindingMode;
	DWORD unknown_9;
};

// 当前客户端战斗请求，字段与 VsFsbServer 的实际线格式对应。
struct GAME_ITEM_COUNT_SYNC
{
	BYTE ProtocolType;
	DWORD ItemID;
	BYTE Count;
	DWORD unknown_1;
	BYTE unknown_2;
};

// 正式服 20261104：EF 按原物品 ID 移动，三个未确认字节固定清零。
struct GAME_ITEM_POSITION_SYNC
{
	BYTE ProtocolType;
	BYTE unknown_1[3];
	DWORD ItemID;
	int Place;
	int X;
	int Y;
};

struct GAME_SHOP_ITEM_RESULT
{
	BYTE ProtocolType;
	DWORD ItemID;
};

static_assert(sizeof(GAME_ITEM_POSITION_SYNC) == 20, "EF item position sync");
static_assert(sizeof(GAME_SHOP_ITEM_RESULT) == 5, "ED/EE shop item result");

struct GAME_SKILL_COMMAND
{
	BYTE ProtocolType;
	DWORD SimulationFrame;
	WORD SkillId;
	LONG TargetX;
	LONG TargetY;
	LONG ElapsedMovementFrames;
	WORD MapX;
	WORD MapY;
	BYTE MapHigh;
	WORD OffX;
	WORD OffY;
	WORD AimX;
	WORD AimY;
	BYTE AimHigh;
	WORD TargetMapX;
	WORD TargetMapY;
	BYTE TargetMapHigh;
	BYTE unknown_2;
};

// Current client 6FDB2D/6F2118: B8 subtype 5, independent of the old 51 request.
struct GAME_BUY_ITEM_COMMAND
{
	BYTE ProtocolType;
	WORD Length;
	BYTE SubType;
	BYTE unknown_1;
	BYTE ItemIndex;
	BYTE Place;
	BYTE X;
	BYTE Y;
	int ShopIndex;
	DWORD unknown_2;
};

static_assert(sizeof(GAME_BUY_ITEM_COMMAND) == 17, "B8/5 shop purchase request");

// 20261104 official capture: B8/38 wraps an operation and its byte-counted payload.
struct GAME_MALL_COMMAND
{
	BYTE ProtocolType;
	WORD Length;
	BYTE SubType;
	BYTE Operation;
	DWORD DataLength;
};

struct GAME_MALL_BUY_COMMAND
{
	GAME_MALL_COMMAND Header;
	BYTE Currency;
	WORD GoodsID;
	WORD Count;
	WORD unknown_1;
};

struct GAME_MALL_GOODS
{
	BYTE Tabs;
	BYTE Flags;
	BYTE StackCount;
	WORD GoodsID;
	int Genre;
	int Detail;
	int Particular;
	int Level;
	int CopperPrice;
	int CopperDiscount;
	int YuanBaoPrice;
	int YuanBaoDiscount;
	int MoneyPrice;
	int MoneyDiscount;
};

// CC only displays a currency change notice; it does not update the balance.
// Current client: +1=0 loss, +2=1 copper, +3=actual number of coins.
struct GAME_CURRENCY_NOTICE_SYNC
{
	BYTE ProtocolType;
	BYTE ChangeType;
	BYTE Currency;
	DWORD Amount;
};

static_assert(sizeof(GAME_CURRENCY_NOTICE_SYNC) == 7 &&
	offsetof(GAME_CURRENCY_NOTICE_SYNC, Amount) == 3, "CC currency notice wire layout");

static_assert(sizeof(GAME_MALL_COMMAND) == 9, "B8/38 mall request header");
static_assert(sizeof(GAME_MALL_BUY_COMMAND) == 16, "B8/38 mall purchase");
static_assert(sizeof(GAME_MALL_GOODS) == 45, "F8/55 mall goods entry");

// 20261106 official new-compound capture: nine positions, followed by a fixed zero.
// 当前客户端DB宠物协议。init后附GBK名字，normal后附1字节标志。
struct GAME_PET_SYNC
{
	BYTE ProtocolType;
	WORD Length;
	BYTE Subtype;
	DWORD OwnerID;
	BYTE TypeAndReleased;
	BYTE Honor;
	BYTE Color;
	WORD FunctionAuthority;
	WORD FunctionActive;
	DWORD PickMask;
	DWORD SellMask;
};

static_assert(sizeof(GAME_PET_SYNC) == 23, "DB pet prefix");

// 当前客户端DB/14全量、DB/8增量；38字节消息，不含外层2字节帧头。
struct GAME_IMMORTAL_PET_SYNC
{
	BYTE ProtocolType;
	WORD Length;
	BYTE Subtype;
	BYTE Enabled;
	DWORD Rebirth;
	DWORD Level;
	DWORD Exp;
	DWORD NextExp;
	BYTE Talent;
	DWORD Strength;
	DWORD Dexterity;
	DWORD Constitution;
	DWORD Intellect;
};
static_assert(sizeof(GAME_IMMORTAL_PET_SYNC) == 38, "DB/14,8 immortal pet state");
static_assert(offsetof(GAME_IMMORTAL_PET_SYNC, Strength) == 22, "DB immortal attributes offset");

// 20261108正式服91/45拾取、91/46出售：名称和颜色串分别以零结尾。
struct GAME_PET_ITEM_NOTICE_SYNC
{
	BYTE ProtocolType;
	WORD Length;
	WORD MessageID;
	DWORD unknown_1;
	DWORD unknown_2;
	char Content[96];
};
static_assert(offsetof(GAME_PET_ITEM_NOTICE_SYNC, Content) == 13, "91 pet item notice prefix");

// DB/13 kind4：普通宠物的已学权限和启用状态。A4/7由客户端请求切换。
struct GAME_PET_FUNCTION_SYNC
{
	BYTE ProtocolType;
	WORD Length;
	BYTE Subtype;
	DWORD OwnerID;
	BYTE Kind;
	WORD Authority;
	WORD Active;
};

struct GAME_PET_FUNCTION_COMMAND
{
	BYTE ProtocolType;
	WORD Length;
	BYTE Subtype;
	BYTE Function;
	BYTE Enabled;
};

// A4/4 设置弃物清理，A4/5 设置拾金捡宝；配置值从偏移4开始。
struct GAME_PET_FILTER_COMMAND
{
	BYTE ProtocolType;
	WORD Length;
	BYTE Subtype;
	DWORD Mask;
};

static_assert(sizeof(GAME_PET_FILTER_COMMAND) == 8, "A4/4,5 pet filter request");
static_assert(sizeof(GAME_PET_FUNCTION_SYNC) == 13, "DB/13 pet functions");
static_assert(sizeof(GAME_PET_FUNCTION_COMMAND) == 6, "A4/7 pet function request");

struct GAME_COMPOUND_ITEM_POS
{
	int Place;
	int X;
	int Y;
};

struct GAME_COMPOUND_COMMAND
{
	BYTE ProtocolType;
	GAME_COMPOUND_ITEM_POS Materials[9];
	// +109：打孔/装饰为需求组ID，镶嵌为0起始孔序，剥离为0。
	int unknown_1;
};

struct GAME_COMPOUND_RESULT
{
	BYTE ProtocolType;
	DWORD unknown_1;
	int Result;
};

static_assert(sizeof(GAME_COMPOUND_COMMAND) == 113, "89 compound request");
static_assert(sizeof(GAME_COMPOUND_RESULT) == 9, "AB compound result");

struct GAME_USE_ITEM_COMMAND
{
	BYTE ProtocolType;
	BYTE Place;
	BYTE X;
	BYTE Y;
	DWORD ItemId;
	BYTE UseMode;
};

struct GAME_PICKUP_COMMAND
{
	BYTE ProtocolType;
	DWORD ObjectId;
	BYTE Place;
	BYTE X;
	BYTE Y;
	BYTE PickupMode;
};

// Current client 6FFC50: 94 + source position + count + fixed 1 + mode 0.
struct GAME_SPLIT_ITEM_COMMAND
{
	BYTE ProtocolType;
	BYTE Place;
	BYTE X;
	BYTE Y;
	DWORD Count;
	DWORD unknown_1;
	BYTE Mode;
};

// 20261104 official capture: 85/A7 are 14 bytes; +7 is 0=mount, 1=dismount.
struct GAME_MOUNT_STATE_COMMAND
{
	BYTE ProtocolType;
	BYTE unknown_1[6];
	char DismountFlag;
	BYTE unknown_2[6];
};

struct GAME_MOUNT_STATE_SYNC
{
	BYTE ProtocolType;
	BYTE unknown_1[6];
	char DismountFlag;
	BYTE unknown_2[6];
};

static_assert(sizeof(GAME_MOUNT_STATE_COMMAND) == 14, "85 mount state request");
static_assert(sizeof(GAME_MOUNT_STATE_SYNC) == 14, "A7 mount state sync");
static_assert(offsetof(GAME_MOUNT_STATE_COMMAND, DismountFlag) == 7, "85 mount flag");
static_assert(offsetof(GAME_MOUNT_STATE_SYNC, DismountFlag) == 7, "A7 mount flag");

struct GAME_AURA_COMMAND
{
	BYTE ProtocolType;
	DWORD SkillId;
	DWORD EncodedCheck;
};

struct GAME_SKILL_CAST_SYNC
{
	BYTE ProtocolType;
	DWORD ID;
	WORD nSkillID;
	BYTE nSkillLevel;
	LONG nMpsX;
	LONG nMpsY;
	WORD MapX;
	WORD MapY;
	BYTE MapHigh;
	WORD OffX;
	WORD OffY;
};

struct GAME_NPC_STATE_SYNC
{
	BYTE ProtocolType;
	BYTE StateGraphics[8];
	DWORD ID;
};

struct GAME_AURA_SKILL_SYNC
{
	BYTE ProtocolType;
	DWORD ID;
	WORD nSkillID;
	BYTE nSkillLevel;
	LONG nMpsX;
	LONG nMpsY;
	// Current client 0x90 advances 25 bytes; its handler reads the first 16.
	BYTE unknown_1[9];
};

struct GAME_PLAYER_LEVEL_UP_SYNC
{
	BYTE ProtocolType;
	BYTE Level;
	LONG LifeAdd;
	LONG ManaAdd;
	LONG LifeMax;
	LONG ManaMax;
	LONG AttributeAdd[4];
	DWORD unknown_1;
	DWORD RebirthState; // 71+38, same 0x80 | count as 4C+32.
};

struct GAME_NPC_HURT_SYNC
{
	BYTE ProtocolType;
	DWORD ID;
	WORD unknown_1;
	WORD HurtFrames;
	WORD MapX;
	WORD MapY;
	BYTE MapHigh;
	WORD OffX;
	WORD OffY;
};

// Current client: 7E 00 returns to town; the paid local-revival button sends 7E 05.
// Wire choices are different from the internal REMOTE/LOCAL_REVIVE_TYPE values.
enum GAME_REVIVE_CHOICE
{
	GAME_REVIVE_RETURN = 0,
	GAME_REVIVE_COPPER = 5,
};
struct GAME_REVIVE_COMMAND
{
	BYTE ProtocolType;
	BYTE Type;
};

struct GAME_NPC_REVIVE_SYNC
{
	BYTE ProtocolType;
	DWORD ID;
	BYTE Type;
	DWORD SyncToken;
};

// B8/21 acknowledges 5C position and token; it does not supply an authoritative position.
struct GAME_DEATH_ACK_COMMAND
{
	BYTE ProtocolType;
	WORD Length;
	BYTE SubType;
	DWORD SimulationFrame;
	WORD MapX;
	WORD MapY;
	BYTE MapHigh;
	WORD OffX;
	WORD OffY;
	DWORD DeathSyncToken;
};

struct GAME_NPC_DEATH_SYNC
{
	BYTE ProtocolType;
	DWORD ID;
	BYTE DeathKind;
	DWORD DeathExpLoss;
	DWORD unknown_1;
	WORD unknown_2;
	WORD MapX;
	WORD MapY;
	BYTE MapHigh;
	WORD OffX;
	WORD OffY;
	DWORD DeathSyncToken;
};

// F0/0A requests the local player death dialog after the death animation.
struct GAME_NPC_DEATH_DIALOG_SYNC
{
	BYTE ProtocolType;
	WORD Length;
	BYTE SubType;
	DWORD ID;
};

struct GAME_DAMAGE_SYNC
{
	BYTE ProtocolType;
	BYTE DamageFlags;
	LONG Damage;
	DWORD ID;
	BYTE LifeRatio;			// +10: 生命比例低八位。
	BYTE PackedLife;			// +11: 比例高三位及当前阵营。
	LONG LifeMax;
};

// 当前客户端受击文字，不包含攻击方EA中的目标生命字段。
struct GAME_RECEIVE_DAMAGE_SYNC
{
	BYTE ProtocolType;
	BYTE DamageFlags;
	LONG Damage;
	DWORD AttackerID;
};

// F8/51：Flags位0x10表示自身闪避，位0x20表示自身召唤物。
struct GAME_DODGE_SYNC
{
	BYTE ProtocolType;
	WORD Length;
	BYTE Subtype;
	BYTE Flags;
	DWORD OtherID;
	WORD Reason;
};

struct GAME_STATE_ATTRIBUTE
{
	LONG Type;
	LONG Value[3];
	DWORD unknown_1[9];
};

struct GAME_STATE_EFFECT_SYNC
{
	BYTE ProtocolType;
	WORD Length;
	DWORD SkillId;
	LONG Level;
	LONG Time;
	GAME_STATE_ATTRIBUTE Attributes[MAX_SKILL_STATE];
};

// F8/04 replaces one native IB graphic bitmap. Effect 1 is group 0 bit 0.
struct GAME_IB_STATE_GRAPHICS_SYNC
{
	BYTE ProtocolType;
	WORD Length;
	BYTE SubType;
	BYTE Group;
	DWORD EntityId;
	DWORD Graphics;
};

static_assert(sizeof(GAME_IB_STATE_GRAPHICS_SYNC) == 13, "F8/04 IB graphics");

// Current target state list: F8/45 add, F8/46 remove; time is simulation frames.
// These packets have no entity ID and are sent only to the selecting observer.
struct GAME_TARGET_STATE_SYNC
{
	BYTE ProtocolType;
	WORD Length;
	BYTE SubType;
	LONG SkillId;
	LONG Level;
	LONG Time;
};

struct GAME_TARGET_SELECTION_COMMAND
{
	BYTE ProtocolType;
	WORD Length;
	BYTE SubType;
	BYTE unknown_1;
	DWORD TargetId;
	BYTE unknown_2;
};

static_assert(sizeof(GAME_TARGET_STATE_SYNC) == 16, "F8/45,46 target state");
static_assert(sizeof(GAME_TARGET_SELECTION_COMMAND) == 10, "B8/1C target selection");

struct GAME_OBJECT_ADD_SYNC
{
	BYTE ProtocolType;
	WORD Length;
	BYTE State;
	LONG ID;
	LONG TemplateId;
	LONG MapX;
	LONG MapY;
	LONG Money;
	LONG ItemId;
	BYTE Direction;
	BYTE Width;
	WORD Frame;
	BYTE Height;
	BYTE Color;
	BYTE Flags;
	DWORD unknown_1;
	char Name[80];
};

static_assert(sizeof(GAME_SKILL_COMMAND) == 39, "51 skill request");
static_assert(sizeof(GAME_USE_ITEM_COMMAND) == 9, "61 item request");
static_assert(sizeof(GAME_PICKUP_COMMAND) == 9, "62 pickup request");
static_assert(sizeof(GAME_SPLIT_ITEM_COMMAND) == 13, "94 split request");
static_assert(sizeof(GAME_AURA_COMMAND) == 9, "78 aura request");
static_assert(sizeof(GAME_SKILL_CAST_SYNC) == 25, "5F skill cast");
static_assert(sizeof(GAME_PLAYER_LEVEL_UP_SYNC) == 42, "71 level up");
static_assert(sizeof(GAME_NPC_HURT_SYNC) == 18, "5B hurt");
static_assert(sizeof(GAME_NPC_DEATH_SYNC) == 29, "5C death");
static_assert(sizeof(GAME_NPC_DEATH_DIALOG_SYNC) == 8, "F0/0A death dialog");
static_assert(sizeof(GAME_REVIVE_COMMAND) == 2, "7E revive request");
static_assert(sizeof(GAME_NPC_REVIVE_SYNC) == 10, "94 revive sync");
static_assert(sizeof(GAME_DEATH_ACK_COMMAND) == 21, "B8/21 death acknowledgement");
static_assert(sizeof(GAME_DAMAGE_SYNC) == 16, "EA damage");
static_assert(sizeof(GAME_RECEIVE_DAMAGE_SYNC) == 10, "EB received damage");
static_assert(offsetof(GAME_RECEIVE_DAMAGE_SYNC, AttackerID) == 6, "EB attacker offset");
static_assert(sizeof(GAME_DODGE_SYNC) == 11, "F8/51 dodge");
static_assert(offsetof(GAME_DODGE_SYNC, Flags) == 4, "F8/51 direction offset");
static_assert(offsetof(GAME_DODGE_SYNC, OtherID) == 5, "F8/51 other entity offset");
static_assert(offsetof(GAME_DODGE_SYNC, Reason) == 9, "F8/51 reason offset");
static_assert(sizeof(GAME_STATE_ATTRIBUTE) == 52, "92 state attribute");
static_assert(sizeof(GAME_OBJECT_ADD_SYNC) - 80 == 39, "4F object prefix");

static_assert(sizeof(GAME_WORLD_SYNC) == 26, "49 map sync");
static_assert(offsetof(GAME_NPC_SYNC, unknown_10) == 63, "4C additional field");
static_assert(offsetof(GAME_NPC_SYNC, m_szName) == 67, "4C entity prefix");
static_assert(sizeof(GAME_PLAYER_SYNC) == 26, "4A appearance");
static_assert(sizeof(GAME_PLAYER_NORMAL_SYNC) == 25, "4B appearance");
static_assert(sizeof(GAME_CURPLAYER_SYNC) == 98, "44 current player");
static_assert(sizeof(GAME_REPUTATION_SYNC) == 5, "BA reputation");
static_assert(sizeof(GAME_MAXIMUM_WEIGHT_SYNC) == 5, "BB maximum weight");
static_assert(offsetof(GAME_MAXIMUM_WEIGHT_SYNC, MaximumWeight) == 1, "BB weight offset");
static_assert(offsetof(GAME_REPUTATION_SYNC, Reputation) == 1, "BA reputation offset");
static_assert(sizeof(GAME_CURPLAYER_NORMAL_SYNC) == 12, "46 resources");
static_assert(sizeof(GAME_NPC_NORMAL_SYNC) == 29, "4D entity update");
static_assert(sizeof(GAME_NPC_PLAYER_NORMAL_SYNC) == 24, "4E player position");
static_assert(sizeof(GAME_SKILL_LEVEL_SYNC) == 14, "74 skill update");
static_assert(sizeof(GAME_SKILL_EXP_SYNC) == 9, "B9 skill experience");
static_assert(sizeof(GAME_SKILL_BUFF_DATA) == 9, "E5 timed buff record");
static_assert(sizeof(GAME_SKILL_SYNC_DATA) == 9, "45 skill record");
static_assert(sizeof(GAME_SKILL_COOLDOWN_SYNC) == 11, "F8/2D skill cooldown");
static_assert(sizeof(GAME_SKILL_COOLDOWN_RECORD) == 6, "F8/4B cooldown record");
static_assert(sizeof(GAME_SKILL_COOLDOWN_LIST_HEADER) == 5, "F8/4B cooldown header");
static_assert(sizeof(GAME_SPECIAL_SKILL_SYNC) == 13, "F8/06-07 special skill sync");
static_assert(sizeof(GAME_ITEM_SYNC) == 58, "CB item sync");
static_assert(sizeof(GAME_ITEM_SOCKET_SYNC_DATA) == 4, "F4 socket record");
struct GAME_INSTRUMENT_SPIRIT_SYNC
{
	BYTE ProtocolType;		// 0xF8
	WORD Length;			// sizeof - 1 = 12
	BYTE Subtype;			// 0x4D
	DWORD ItemID;
	DWORD DeltaSpirit;
	BYTE ByItemID;			// 0 = equipped instrument, 1 = lookup by ItemID
};

static_assert(sizeof(GAME_ITEM_SOCKETS_SYNC) == 65, "F4 item sockets");
static_assert(offsetof(GAME_ITEM_SOCKETS_SYNC, GrowthSpiritData) == 5, "F4 growth spirit offset");
static_assert(offsetof(GAME_ITEM_SOCKETS_SYNC, Sockets) == 13, "F4 socket offset");
static_assert(offsetof(GAME_ITEM_SOCKETS_SYNC, GemSeeds) == 29, "F4 seed offset");
static_assert(sizeof(GAME_INSTRUMENT_SPIRIT_SYNC) == 13, "F8 4D instrument spirit sync");
static_assert(sizeof(GAME_AURA_SKILL_SYNC) == 25, "90 aura skill sync");
static_assert(sizeof(GAME_NPC_STATE_SYNC) == 13, "8A state graphics sync");
static_assert(offsetof(GAME_NPC_STATE_SYNC, ID) == 9, "8A entity offset");
static_assert(sizeof(GAME_ITEM_COUNT_SYNC) == 11, "AD item count sync");
static_assert(sizeof(GAME_TONG_SELF_INFO_SYNC) == 104, "FD/4 guild self");

typedef struct
{
	BYTE	ProtocolType;
	BYTE	WalkSpeed;
	BYTE	RunSpeed;
	BYTE	AttackSpeed;
	BYTE	CastSpeed;
	BYTE	HelmType;
	BYTE	ArmorType;
	BYTE	WeaponType;
	BYTE	HorseType;
	BYTE	RankID;
	DWORD	ID;
	BYTE	m_btSomeFlag;	// 0x01 PKFlag 0x02 FightModeFlag 0x04 SleepModeFlag
//	BYTE	m_btPKFlag;
//	BYTE	m_btFightMode;
//	BYTE	m_SleepMode;
//	char	Name[32];	
} PLAYER_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	DWORD	ID;
	BYTE	WalkSpeed;			// 是否只要传一份就够了（只改变一个或是同时改变）
	BYTE	RunSpeed;
	BYTE	AttackSpeed;
	BYTE	CastSpeed;			// 是否考虑不改变施法速度，或施法速度等于攻击速度
	BYTE	HelmType;
	BYTE	ArmorType;
	BYTE	WeaponType;
	BYTE	HorseType;
	BYTE	RankID;
	BYTE	m_btSomeFlag;	// 0x01 PKFlag 0x02 FightModeFlag 0x04 SleepModeFlag 0x08 TongOpenFlag
//	BYTE	FightMode;
//	BYTE	m_btPKFlag;
//	BYTE	m_btSleepMode;
} PLAYER_NORMAL_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	Camp;				// 阵营
	BYTE	CurrentCamp;		// 当前阵营
	BYTE	m_bySeries;			// 五行系
	BYTE	LifePerCent;		// 生命百分比
	BYTE	m_btMenuState;		// 组队、交易等状态
	BYTE	m_Doing;			// 行为
	BYTE	m_btKind;			// npc类型
	DWORD	MapX;				// 位置信息
	DWORD	MapY;				// 位置信息
	DWORD	ID;					// Npc的唯一ID
	int		NpcSettingIdx;		// 客户端用于加载玩家资源及基础数值设定
	WORD	NpcEnchant;			// 加强的NPC（后面的bit表示加强类型，名字是否金色之类的由加强的数目在客户端确定）
	char	m_szName[32];		// 名字
} NPC_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	DWORD	ID;
	DWORD	MapX;
	DWORD	MapY;
	BYTE	Camp;
	BYTE	LifePerCent;
	BYTE	Doing;
	BYTE	State;
} NPC_NORMAL_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	//int		m_nRegionID;
	DWORD	m_dwNpcID;
	DWORD	m_dwMapX;
	DWORD	m_dwMapY;
	WORD	m_wOffX;
	WORD	m_wOffY;
	BYTE	m_byDoing;
	BYTE	m_btCamp;
	BYTE	m_btLifePerCent;	
} NPC_PLAYER_TYPE_NORMAL_SYNC;
                 
typedef struct
{
	BYTE	ProtocolType;
	DWORD	ID;
} NPC_REMOVE_SYNC, NPC_SIT_SYNC, NPC_DEATH_SYNC, NPC_REQUEST_COMMAND, NPC_REQUEST_FAIL;

typedef struct
{
	BYTE	ProtocolType;
	DWORD	ID;
	int		nMpsX;
	int		nMpsY;
} NPC_WALK_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	DWORD	ID;
	BYTE	Type;
} NPC_REVIVE_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	DWORD	ID;
	int		nMpsX;
	int		nMpsY;
} NPC_JUMP_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	DWORD	ID;
	int		nMpsX;
	int		nMpsY;
} NPC_RUN_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	DWORD	ID;
	int		nFrames;
	int		nX;
	int		nY;
} NPC_HURT_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	DWORD	ID;
	BYTE	Camp;
} NPC_CHGCURCAMP_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	DWORD	ID;
	BYTE	Camp;
} NPC_CHGCAMP_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	DWORD	ID;
	int		nSkillID;
	int		nSkillLevel;
	int		nMpsX;
	int		nMpsY;
} NPC_SKILL_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	int		nSkillID;
	int		nMpsX;
	int		nMpsY;
} NPC_SKILL_COMMAND;

typedef struct
{
	BYTE	ProtocolType;
	int		nMpsX;
	int		nMpsY;
} NPC_WALK_COMMAND;

typedef struct
{
	BYTE	ProtocolType;
//	BYTE	ReviveType;
} NPC_REVIVE_COMMAND;

typedef struct
{
	BYTE	ProtocolType;
	int		nMpsX;
	int		nMpsY;
} NPC_RUN_COMMAND;

typedef struct
{
	BYTE	ProtocolType;
	BYTE	ShopType;
	int		nShopIndex;
} SALE_BOX_SYNC;

static_assert(sizeof(SALE_BOX_SYNC) == 6, "current 8F shop entry");

typedef struct 
{
	BYTE	ProtocolType;
	int		nNpcId;
} PLAYER_DIALOG_NPC_COMMAND;

// 新客户端 NPC 点击为 9 字节，末 DWORD 用途未确认；原 5 字节结构作兼容前缀。
typedef struct
{
	BYTE	ProtocolType;
	DWORD	NpcId;
	DWORD	unknown_1;
} GAME_DIALOG_NPC_COMMAND;
 //主角与nNpcId对话的请求

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	int		m_nExp;				// 当前经验
} PLAYER_EXP_SYNC;				// 玩家同步经验

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
} PLAYER_APPLY_CREATE_TEAM;		// 客户端玩家创建队伍，向服务器发请求

struct PLAYER_SEND_CREATE_TEAM_SUCCESS
{
	BYTE	ProtocolType;		// 协议名称
	DWORD	nTeamServerID;		// 队伍在服务器上的唯一标识
	PLAYER_SEND_CREATE_TEAM_SUCCESS() {nTeamServerID = -1;}
};	// 服务器通知玩家队伍创建成功

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	BYTE	m_btErrorID;		// 队伍创建不成功原因：0 同名 1 玩家本身已经属于某一支队伍 3 当前处于不能组队状态
} PLAYER_SEND_CREATE_TEAM_FALSE;// 服务器通知客户端队伍创建不成功

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	DWORD	m_dwTarNpcID;		// 查询目标 npc id
} PLAYER_APPLY_TEAM_INFO;		// 客户端向服务器申请查询某个npc的组队情况

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
} PLAYER_APPLY_TEAM_INFO_FALSE;	// 服务器告知客户端申请查询某个npc的组队情况失败

typedef struct PLAYER_SEND_TEAM_INFO_DATA
{
	BYTE	ProtocolType;		// 协议名称
	int		m_nCaptain;			// 队长 npc id
	int		m_nMember[MAX_TEAM_MEMBER];	// 所有队员 npc id
	DWORD	nTeamServerID;		// 队伍在服务器上的唯一标识
	PLAYER_SEND_TEAM_INFO_DATA() {nTeamServerID = -1;};
} PLAYER_SEND_TEAM_INFO;		// 服务器向客户端发送某个队伍的信息数据

typedef struct PLAYER_SEND_SELF_TEAM_INFO_DATA
{
	BYTE	ProtocolType;							// 协议名称
	BYTE	m_btState;								// 队伍状态
	DWORD	m_dwNpcID[MAX_TEAM_MEMBER + 1];			// 每名成员的npc id （队长放在第一位）
	char	m_szNpcName[MAX_TEAM_MEMBER + 1][32];	// 每名成员的名字（队长放在第一位）
	DWORD	nTeamServerID;							// 队伍在服务器上的唯一标识
	DWORD	m_dwLeadExp;							// 玩家的统率力经验
	BYTE	m_btLevel[MAX_TEAM_MEMBER + 1];			// 每名成员的等级（队长放在第一位）
	PLAYER_SEND_SELF_TEAM_INFO_DATA() {memset(m_szNpcName, 0, 32 * (MAX_TEAM_MEMBER + 1)); nTeamServerID = -1;};
} PLAYER_SEND_SELF_TEAM_INFO;						// 服务器向客户端发送客户端自身队伍的信息数据

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	BYTE	m_btOpenClose;		// 打开或关闭
} PLAYER_TEAM_OPEN_CLOSE;		// 队伍队长向服务器申请开放、关闭队伍是否允许接收成员状态

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	DWORD	m_dwTarNpcID;		// 目标队伍队长npc id 或者 申请人 npc id
} PLAYER_APPLY_ADD_TEAM;		// 玩家向服务器申请加入某个队伍或者服务器向某个队长转发某个玩家的加入申请

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	DWORD	m_dwNpcID;			// 被接受入队伍的npc id
} PLAYER_ACCEPT_TEAM_MEMBER;	// 玩家通知服务器接受某个玩家入队伍

typedef struct PLAYER_TEAM_ADD_MEMBER_DATA
{
	BYTE	ProtocolType;		// 协议名称
	BYTE	m_btLevel;			// 加入者等级
	DWORD	m_dwNpcID;			// 加入者npc id
	char	m_szName[32];		// 加入者姓名
	PLAYER_TEAM_ADD_MEMBER_DATA() {memset(m_szName, 0, 32);};
} PLAYER_TEAM_ADD_MEMBER;		// 服务器通知队伍中的各个玩家有新成员加入

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
} PLAYER_APPLY_LEAVE_TEAM;		// 客户端玩家申请离队

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	DWORD	m_dwNpcID;			// 离队npc id
} PLAYER_LEAVE_TEAM;			// 服务器通知各队员某人离队

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	DWORD	m_dwNpcID;			// 离队npc id
} PLAYER_TEAM_KICK_MEMBER;		// 队长踢除某个队员

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	DWORD	m_dwNpcID;			// 目标npc id
} PLAYER_APPLY_TEAM_CHANGE_CAPTAIN;// 队长向服务器申请把自己的队长身份交给别的队员

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	DWORD	m_dwCaptainID;		// 新队长npc id
	DWORD	m_dwMemberID;		// 新队员npc id
} PLAYER_TEAM_CHANGE_CAPTAIN;	// 服务器通知各队员更换队长

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
} PLAYER_APPLY_TEAM_DISMISS;	// 向服务器申请解散队伍

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	BYTE	m_btPKFlag;			// pk 开关
} PLAYER_SET_PK;				// 向服务器申请打开、关闭PK

typedef struct
{
	BYTE	ProtocolType;			// 协议名称
	BYTE	m_btCamp;				// 新阵营
	BYTE	m_btCurFaction;			// 当前门派
	BYTE	m_btFirstFaction;		// 首次加入门派
	int		m_nAddTimes;			// 加入门派次数
} PLAYER_FACTION_DATA;				// 服务器发给客户端门派信息

typedef struct
{
	BYTE	ProtocolType;			// 协议名称
} PLAYER_LEAVE_FACTION;				// 服务器通知玩家离开门派

typedef struct
{
	BYTE	ProtocolType;			// 协议名称
	BYTE	m_btCurFactionID;		// 当前门派id
	BYTE	m_btLevel;				// 技能开放等级
} PLAYER_FACTION_SKILL_LEVEL;		// 服务器通知玩家开放当前门派技能到某个等级

typedef struct
{
	BYTE	ProtocolType;			// 协议名称
} PLAYER_APPLY_FACTION_DATA;		// 客户端申请更新门派数据

typedef struct PLAYER_SEND_CHAT_DATA_COMMAND
{
	BYTE	ProtocolType;		// 协议名称
	WORD	m_wLength;
	BYTE	m_btCurChannel;		// 当前聊天频道
	BYTE	m_btType;			// MSG_G_CHAT 或 MSG_G_CMD 或……
	BYTE	m_btChatPrefixLen;	// 格式控制字符长度
	WORD	m_wSentenceLen;		// 聊天语句长度
	DWORD	m_dwTargetID;		// 聊天对象 id
	int		m_nTargetIdx;		// 聊天对象在服务器端的 idx
	char	m_szSentence[MAX_SENTENCE_LENGTH + CHAT_MSG_PREFIX_MAX_LEN];	// 聊天语句内容
	PLAYER_SEND_CHAT_DATA_COMMAND() {memset(m_szSentence, 0, sizeof(m_szSentence));};
} PLAYER_SEND_CHAT_COMMAND;		// 客户端聊天内容发送给服务器

typedef struct PLAYER_SEND_CHAT_DATA_SYNC
{
	BYTE	ProtocolType;		// 协议名称
	WORD	m_wLength;
	BYTE	m_btCurChannel;		// 当前聊天状态
	BYTE	m_btNameLen;		// 名字长度
	BYTE	m_btChatPrefixLen;	// 控制字符长度
	WORD	m_wSentenceLen;		// 聊天语句长度
	DWORD	m_dwSourceID;		// 
	char	m_szSentence[32 + CHAT_MSG_PREFIX_MAX_LEN + MAX_SENTENCE_LENGTH];	// 聊天语句内容
	PLAYER_SEND_CHAT_DATA_SYNC() { memset(m_szSentence, 0, sizeof(m_szSentence)); };
} PLAYER_SEND_CHAT_SYNC;		// 客户端聊天内容发送给服务器

typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btState;
	int		m_nID;
	int		m_nDataID;
	int		m_nXpos;
	int		m_nYpos;
	int		m_nMoneyNum;
	int		m_nItemID;
	BYTE	m_btDir;
	BYTE	m_btItemWidth;
	WORD	m_wCurFrame;
	BYTE	m_btItemHeight;
	BYTE	m_btColorID;
	BYTE	m_btFlag;
	char	m_szName[32];
} OBJ_ADD_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	BYTE	m_btState;
	int		m_nID;
} OBJ_SYNC_STATE;

typedef struct
{
	BYTE	ProtocolType;
	BYTE	m_btDir;
	int		m_nID;
} OBJ_SYNC_DIR;

typedef struct
{
	BYTE	ProtocolType;
	int		m_nID;
	BYTE	m_btSoundFlag;
} OBJ_SYNC_REMOVE;

typedef struct
{
	BYTE	ProtocolType;
	int		m_nID;
	int		m_nTarX;
	int		m_nTarY;
} OBJ_SYNC_TRAP_ACT;

typedef struct
{
	BYTE	ProtocolType;
	int		m_nID;
} OBJ_CLIENT_SYNC_ADD;

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	DWORD	m_dwLeadExp;		// 统率力经验值
} PLAYER_LEAD_EXP_SYNC;			// 同步统率力经验值

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	BYTE	m_btLevel;			// 当前等级
	int		m_nExp;				// 当前经验
	int		m_nAttributePoint;	// 剩余属性点
	int		m_nSkillPoint;		// 剩余技能点
	int		m_nBaseLifeMax;		// 当前最大生命值
	int		m_nBaseStaminaMax;	// 当前最大体力值
	int		m_nBaseManaMax;		// 当前最大内力值
} PLAYER_LEVEL_UP_SYNC;			// 玩家升级

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	BYTE	m_btLevel;			// 当前等级
	DWORD	m_dwTeammateID;		// 队友 npc id
} PLAYER_TEAMMATE_LEVEL_SYNC;	// 玩家升级的时候通知队友

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	BYTE	m_btAttribute;		// 属性(0=Strength 1=Dexterity 2=Vitality 3=Engergy)
	int		m_nAddNo;			// 加的点数
} PLAYER_ADD_BASE_ATTRIBUTE_COMMAND;	// 玩家添加基本属性点

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	int		m_nSkillID;			// 技能id
	int		m_nAddPoint;		// 要加的点数
} PLAYER_ADD_SKILL_POINT_COMMAND;// 玩家申请增加某个技能的点数

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	BYTE	m_btAttribute;		// 属性(0=Strength 1=Dexterity 2=Vitality 3=Engergy)
	int		m_nBasePoint;		// 基本点数
	int		m_nCurPoint;		// 当前点数
	int		m_nLeavePoint;		// 剩余未分配属性点
} PLAYER_ATTRIBUTE_SYNC;		// 玩家同步属性点

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	int		m_nSkillID;			// 技能id
	int		m_nSkillLevel;		// 技能等级
	int		m_nLeavePoint;		// 剩余未分配技能点
} PLAYER_SKILL_LEVEL_SYNC;		// 玩家同步技能点

//typedef struct
//{
//	BYTE	ProtocolType;		// 协议名称
//	int		m_nItemID;			// 物品id
//	int		m_nSourcePos;		// 来源位置
//	int		m_nTargetPos;		// 目的位置
//} PLAYER_EQUIP_ITEM_COMMAND;	// 玩家鼠标右键点击使用物品(装备)

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	BYTE	m_btPlace;			// 药品位置
	BYTE	m_btX;				// 药品位置
	BYTE	m_btY;				// 药品位置
	int		m_nItemID;			// 物品id
} PLAYER_EAT_ITEM_COMMAND;		// 玩家鼠标右键点击使用物品(吃药)

typedef struct
{
	BYTE	ProtocolType;		// 协议名称
	int		m_nObjID;			// 鼠标点击的obj的id
	BYTE	m_btPosType;		// 位置类型
	BYTE	m_btPosX;			// 坐标 x
	BYTE	m_btPosY;			// 坐标 y
} PLAYER_PICKUP_ITEM_COMMAND;		// 玩家获得物品（鼠标点击地图上的obj）

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	int				m_ID;				// 物品的ID
	BYTE			m_Genre;			// 物品的类型
	BYTE			m_Detail;			// 物品的类别
	BYTE			m_Particur;			// 物品的详细类别
	BYTE			m_Series;			// 物品的五行
	BYTE			m_Level;			// 物品的等级
	BYTE			m_btPlace;			// 坐标
	BYTE			m_btX;				// 坐标
	BYTE			m_btY;				// 坐标
	BYTE			m_Luck;				// MF
	BYTE			m_MagicLevel[6];	// 生成参数
	WORD			m_Version;			// 装备版本
	WORD			m_Durability;		// 耐久度
	UINT			m_RandomSeed;		// 随机种子
} ITEM_SYNC;

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	int				m_ID;				// 物品的ID
} ITEM_REMOVE_SYNC;

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	int				m_ID;				// 物品的ID
} PLAYER_SELL_ITEM_COMMAND;

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	BYTE			m_BuyIdx;			// 买第几个东西
	BYTE			m_Place;			// 放在身上哪个地方
	BYTE			m_X;				// 坐标X
	BYTE			m_Y;				// 坐标Y
} PLAYER_BUY_ITEM_COMMAND;

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	int				m_nMoney1;			// 装备栏
	int				m_nMoney2;			// 贮物箱
	int				m_nMoney3;			// 交易栏
} PLAYER_MONEY_SYNC;					// 服务器通知客户端钱的数量

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	BYTE			m_btDownPos;
	BYTE			m_btDownX;
	BYTE			m_btDownY;
	BYTE			m_btUpPos;
	BYTE			m_btUpX;
	BYTE			m_btUpY;
} PLAYER_MOVE_ITEM_COMMAND;

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	BYTE			m_btDownPos;
	BYTE			m_btDownX;
	BYTE			m_btDownY;
	BYTE			m_btUpPos;
	BYTE			m_btUpX;
	BYTE			m_btUpY;
} PLAYER_MOVE_ITEM_SYNC;

// s2c_ItemAutoMove
typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	BYTE			m_btSrcPos;
	BYTE			m_btSrcX;
	BYTE			m_btSrcY;
	BYTE			m_btDestPos;
	BYTE			m_btDestX;
	BYTE			m_btDestY;
} ITEM_AUTO_MOVE_SYNC;

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
} PLAYER_THROW_AWAY_ITEM_COMMAND;

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	short			m_shLife;
	short			m_shStamina;
	short			m_shMana;
	short			m_shAngry;
	BYTE			m_btTeamData;
} CURPLAYER_NORMAL_SYNC;

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	// npc部分
	DWORD			m_dwID;				// Npc的ID
	BYTE			m_btLevel;			// Npc的等级
	BYTE			m_btSex;			// 性别
	BYTE			m_btKind;			// Npc的类型
	BYTE			m_btSeries;			// Npc的五行系
	WORD			m_wLifeMax;			// Npc的最大生命
	WORD			m_wStaminaMax;		// Npc的最大体力
	WORD			m_wManaMax;			// Npc的最大内力
	int				m_HeadImage;
	// player 部分
	WORD			m_wAttributePoint;	// 未分配属性点
	WORD			m_wSkillPoint;		// 未分配技能点
	WORD			m_wStrength;		// 玩家的基本力量（决定基本伤害）
	WORD			m_wDexterity;		// 玩家的基本敏捷（决定命中、体力）
	WORD			m_wVitality;		// 玩家的基本活力（决定生命、体力）
	WORD			m_wEngergy;			// 玩家的基本精力（决定内力）
	WORD			m_wLucky;			// 玩家的基本幸运值
	int				m_nExp;				// 当前经验值(当前等级在npc身上)
	DWORD			m_dwLeadExp;		// 统率力经验值

	// 门派
	BYTE			m_btCurFaction;		// 当前门派
	BYTE			m_btFirstFaction;	// 第一次加入的是哪个门派
	int				m_nFactionAddTimes;	// 加入各种门派的总次数
	
	// 排名
	WORD			m_wWorldStat;		// 世界排名
	WORD			m_wSectStat;		// 门派排名

	// 钱
	int				m_nMoney1;
	int				m_nMoney2;
} CURPLAYER_SYNC;

// 原服成长礼包菜单正文超过300字节（样本最长428）；仅扩大本地容量，线包仍为22字节前缀加实际正文。
#define MAX_SCIRPTACTION_BUFFERNUM 1024
#define MAX_SCRIPT_TALK_BUFFERNUM 300

typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wProtocolLong;
	BYTE	m_nOperateType;				//操作类型
	BYTE	m_bUIId, m_bOptionNum, m_bParam1, m_bParam2;// m_bParam1,主信息是数字标识还是字符串标识, m_bParam2,是否是与服务器交互的选择界面
	int		m_nParam;
	int		m_nBufferLen;
	char	m_pContent[MAX_SCIRPTACTION_BUFFERNUM];				//带控制符
} PLAYER_SCRIPTACTION_SYNC;

// 当前客户端脚本界面：固定前缀 22 字节，后接原资源的 GBK 内容。
typedef struct
{
	BYTE	ProtocolType;
	WORD	Length;
	DWORD	SourceToken;
	BYTE	Operation;
	BYTE	UIAction;
	BYTE	OptionNum;
	BYTE	Selector;
	BYTE	Feedback;
	BYTE	unknown_1;
	BYTE	unknown_2;
	int		Value;
	DWORD	DataLength;
	char	Content[MAX_SCIRPTACTION_BUFFERNUM];
} GAME_SCRIPT_ACTION_SYNC;

// 新客户端 0x93，正式服仓库打开记录共 38 字节；未知域保留原宽度。
// 当前客户端0x67脚本窗口完成：20261111两份正式服转太岁记录，完整91字节。
struct GAME_SCRIPT_UI_COMMAND
{
	BYTE ProtocolType;
	WORD Length;
	DWORD SourceToken;
	DWORD unknown_1;
	DWORD Action; // 转盘结束=4；不是中奖编号。
	BYTE unknown_2[76];
};
static_assert(sizeof(GAME_SCRIPT_UI_COMMAND) == 91, "script UI completion layout");

typedef struct
{
	BYTE	ProtocolType;
	WORD	Length;
	BYTE	unknown_1;
	BYTE	unknown_2;
	BYTE	unknown_3;
	BYTE	unknown_4[24];
	DWORD	unknown_5;
	DWORD	unknown_6;
} GAME_OPEN_STOREBOX_SYNC;

typedef struct
{
	WORD	SkillId;
	BYTE	SkillLevel;
} SKILL_SEND_ALL_SYNC_DATA;

typedef struct
{
	BYTE						ProtocolType;
	WORD						m_wProtocolLong;
	SKILL_SEND_ALL_SYNC_DATA	m_sAllSkill[80];
} SKILL_SEND_ALL_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	BYTE	WeatherID;
} SYNC_WEATHER;

typedef struct defWORLD_SYNC
{
	BYTE	ProtocolType;
	int		SubWorld;
	int		Region;
	BYTE	Weather;
	DWORD	Frame;
} WORLD_SYNC;

typedef struct 
{
	BYTE	ProtocolType;
	int		nSelectIndex;
}PLAYER_SELECTUI_COMMAND;

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	DWORD			m_dwTakeChannel;	// 订阅频道
} CHAT_SET_CHANNEL_COMMAND;				// 设定订阅频道

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	WORD			m_wLength;
	DWORD			m_dwTargetNpcID;	// 目标 npc id
	char			m_szInfo[MAX_SENTENCE_LENGTH];// 给对方的话
} CHAT_APPLY_ADD_FRIEND_COMMAND;		// 聊天添加好友

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	int				m_nSrcPlayerIdx;	// 来源 player idx
	char			m_szSourceName[32];	// 来源玩家名字
	char			m_szInfo[MAX_SENTENCE_LENGTH];// 对方给的话
} CHAT_APPLY_ADD_FRIEND_SYNC;			// 聊天添加好友

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	int				m_nTargetPlayerIdx;	// 被接受player idx
} CHAT_ADD_FRIEND_COMMAND;				// 添加某玩家为聊天好友

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	int				m_nTargetPlayerIdx;	// 被拒绝player idx
} CHAT_REFUSE_FRIEND_COMMAND;			// 拒绝添加某玩家为聊天好友

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	DWORD			m_dwID;				// 新添加好友的 id
	int				m_nIdx;				// 新添加好友在 player 数组中的位置
	char			m_szName[32];		// 新添加好友的名字
} CHAT_ADD_FRIEND_SYNC;					// 通知客户端成功添加一个聊天好友

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	WORD			m_wLength;
	char			m_szName[32];		// 拒绝者名字
} CHAT_REFUSE_FRIEND_SYNC;				// 通知客户端添加聊天好友的申请被拒绝

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	int				m_nTargetPlayerIdx;	// 出错 player idx (一般可能是此player下线或者换服务器了)
} CHAT_ADD_FRIEND_FAIL_SYNC;			// 通知客户端添加聊天好友失败

typedef struct
{
	BYTE			ProtocolType;	// c2s_viewequip
	DWORD			m_dwNpcID;
} VIEW_EQUIP_COMMAND;

struct GAME_VIEW_EQUIP_COMMAND
{
	BYTE ProtocolType; // 0xAE
	char PlayerName[32];
};

static_assert(sizeof(GAME_VIEW_EQUIP_COMMAND) == 33, "AE equipment view request");

//此结构已经被tagDBSelPlayer结构替换
/*typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	int				m_nSelect;			// 
} DB_PLAYERSELECT_COMMAND;*/

/*
 * { Add by liupeng 2003.05.10
 *
 * #pragma pack( push, 1 )
*/

/*
 * Nonstandard extension used : zero-sized array in struct/union
 */
#pragma warning(disable: 4200)

#define KSG_PASSWORD_MAX_SIZE   64

typedef struct tagKSG_PASSWORD
{
    char szPassword[KSG_PASSWORD_MAX_SIZE];    // 现在采用MD5的字符串，由于是32个字符，加上末尾'\0'，需要至少33个空间，因此使用64
} KSG_PASSWORD;

#define _NAME_LEN	32

struct tagProtoHeader
{
	BYTE	cProtocol;
};

struct tagResult : public tagProtoHeader
{
	BYTE	cResult;
};

struct tagDBSelPlayer : public tagProtoHeader
{
	char	szRoleName[_NAME_LEN];
};

struct tagDBDelPlayer : public tagProtoHeader
{
	char	        szAccountName[_NAME_LEN];
    KSG_PASSWORD    Password;
	char	        szRoleName[_NAME_LEN];
	char szPassword[KSG_PASSWORD_MAX_SIZE];
};

//删除与新建角色的返回消息带的数据
struct tagNewDelRoleResponse : public tagDBSelPlayer
{
	bool	bSucceeded;		//是否成功
};

// 2003.05.11
struct tagDBSyncPlayerInfo : public tagProtoHeader
{
	size_t	dataLength;
	char	szData[0];
};

/*
 * 2003.06.27
 * s2c_gateway_broadcast
*/

#define	AP_WARNING_ALL_PLAYER_QUIT			1
#define	AP_NOTIFY_GAMESERVER_SAFECLOSE		2
#define	AP_NOTIFY_ALL_PLAYER				3
#define	MAX_GATEWAYBROADCAST_LEN	260
struct tagGatewayBroadCast : public tagProtoHeader
{
	UINT	uCmdType;
	char	szData[MAX_GATEWAYBROADCAST_LEN];
};

/*
 * 2003.05.22
 * s2c_syncgamesvr_roleinfo_cipher
*/
struct tagGuidableInfo : public tagProtoHeader
{
	GUID guid;
	WORD nExtPoint;			//可用的附送点
	WORD nChangePoint;		//变化的附送点
	BYTE btPortrait;			// Role metadata; not part of the persistent RoleData buffer.
	size_t	datalength;
	char	szData[0];

};

/*
 * c2s_permitplayerlogin
 */
struct tagPermitPlayerLogin : public tagProtoHeader
{
	GUID guid;

	BYTE szRoleName[_NAME_LEN];

	/*
	 * Succeeded : true
	 * Failed	 : false
	 */
	bool bPermit;
};

struct tagPermitPlayerExchange
{
	BYTE cProtocol;
	GUID guid;
	DWORD dwIp;
	WORD wPort;
	bool bPermit;
};
/*
 * c2s_notifyplayerlogin
 */
struct tagNotifyPlayerLogin : public tagPermitPlayerLogin
{
	UINT			nIPAddr;
	unsigned short	nPort;
};

/*
 * s2c_querymapinfo
 */
struct tagQueryMapInfo : public tagProtoHeader
{	
};

/*
 * s2c_querygameserverinfo
 */
struct tagQueryGameSvrInfo : public tagProtoHeader
{	
};

/*
 * s2c_notifysvrip
 */
struct tagNotifySvrIp : public tagProtoHeader
{
	WORD	pckgID;

	BYTE	cIPType;
	DWORD	dwMapID;

	DWORD	dwSvrIP;
};

/*
 * s2c_notifyplayerexchange
 */
struct tagNotifyPlayerExchange : public tagProtoHeader
{
	GUID			guid;
	UINT			nIPAddr;
	unsigned short	nPort;
};

/*
 * c2s_requestsvrip
 */

/*
 * BYTE	cIPType
 */
#define INTRANER_IP	0
#define INTERNET_IP 1

struct tagRequestSvrIp : public tagProtoHeader
{
	WORD	pckgID;

	BYTE	cIPType;
	DWORD	dwMapID;
};

/*
 * c2c_notifyexchange
 */
struct tagSearchWay : public tagProtoHeader
{
	int		lnID;
	int		nIndex;
	DWORD	dwPlayerID;
};

/*
 * c2s_updatemapinfo
 */
enum MAP_ID_FORMAT
{
	MAP_ID_FORMAT_BYTE = 0,
	MAP_ID_FORMAT_DWORD = 1,
	MAX_GAME_SERVER_MAPS = 255,
};

struct tagUpdateMapID : public tagProtoHeader
{
	/*
	 * For example : Are your clear older information when it 
	 *		update local informatin
	 */
	BYTE cReserve;

	BYTE cMapCount;

	BYTE szMapID[0];	// C4200 warning
};

/*
 * c2s_updategameserverinfo
 */
struct tagGameSvrInfo : public tagProtoHeader
{
	UINT			nIPAddr_Intraner;
	UINT			nIPAddr_Internet;

	unsigned short	nPort;
	WORD			wCapability;
};

/*
 * s2c_identitymapping
 */
struct tagIdentityMapping : public tagGameSvrInfo
{
	GUID guid;
};

/*
 * c2s_logiclogin
 * s2c_gmgateway2relaysvr
 * s2c_gmnotify
 */
struct tagLogicLogin : public tagProtoHeader
{
	GUID guid;
};

// Current client login: GUID followed by six bytes not yet used by the server.
struct tagGameLogicLogin : public tagLogicLogin
{
	DWORD unknown_1;
	WORD unknown_2;
};

/*
 * s2c_logiclogout
 */
struct tagLogicLogout : public tagProtoHeader
{
	BYTE szRoleName[_NAME_LEN];
};

/*
 * c2s_registeraccount
 */
struct tagRegisterAccount : public tagProtoHeader
{
	BYTE szAccountName[_NAME_LEN];
};

/*
 * c2s_entergame
 */
struct tagEnterGame : public tagProtoHeader
{
	/*
	 * Succeeded : content is account name
	 * Failed	 : content is null
	 */

	BYTE szAccountName[_NAME_LEN];
};

struct tagEnterGame2 : public EXTEND_HEADER
{
	char szAccountName[_NAME_LEN];
	char szCharacterName[_NAME_LEN];
	DWORD	dwNameID;
	unsigned long	lnID;
};

/*
 * c2s_leavegame
 */

/*
 * BYTE cCmdType
 */
#define NORMAL_LEAVEGAME	0x0		// lock account
#define HOLDACC_LEAVEGAME	0x1A	// clear resource but don't to unlock account 

struct tagLeaveGame : public tagProtoHeader
{
	BYTE cCmdType;
	WORD nExtPoint;        //将要扣除的附送点
	/*
	 * Succeeded : content is account name
	 * Failed	 : content is null
	 */

	char szAccountName[_NAME_LEN];
};

struct tagLeaveGame2 : public EXTEND_HEADER
{
	BYTE cCmdType;
	char szAccountName[_NAME_LEN];
};
/*
*  c2s_registerfamily
*/
struct tagRegisterFamily : public tagProtoHeader
{
	BYTE bRegister;		//1 is Register, 0 is unRegister
	BYTE nFamily;
	BYTE RelayMethod;
};

/*
 * c2s_gmsvr2gateway_saverole
 */
struct tagGS2GWSaveRole : public tagProtoHeader
{
	size_t	datalength;
	BYTE	szData[0];
};

/*
 * #pragma pack( pop )
 *
 * } End of the struct define
 */

typedef struct
{
	char	szName[32];
	BYTE	Sex;
	BYTE	Series;
	BYTE	HelmType;//
	BYTE	ArmorType;//
	BYTE	WeaponType;//
	BYTE	Level;
} RoleBaseInfo/* client */, S3DBI_RoleBaseInfo /* server */;

typedef struct
{
	BYTE				ProtocolType;
	RoleBaseInfo		m_RoleList[MAX_PLAYER_IN_ACCOUNT];
} ROLE_LIST_SYNC;

//移自RoleDBManager/kroledbheader.h
//用来替换上面的ROLE_LIST_SYNC,ROLE_LIST_SYNC结构不再需要了
struct TProcessData
{
	unsigned char	nProtoId;
	size_t			nDataLen;//TRoleNetMsg时表示该Block的实际数据长度,TProcessData时表示Stream的实际数据长度
	unsigned long	ulIdentity;
	bool			bLeave;
	char			pDataBuffer[1];//实际的数据
};

struct tagRoleEnterGame
{
	BYTE			ProtocolType;
	bool			bLock;
	char			Name[_NAME_LEN];
};

//新建角色的信息结构
//注释：新建决消息c2s_newplayer，传送的参数为TProcessData结构描述的数据，其中TProcessData::pDataBuffer要扩展为NEW_PLAYER_COMMAND
struct NEW_PLAYER_COMMAND
{
	BYTE			m_btRoleNo;			// 角色编号
	BYTE			m_btSeries;			// 五行系
	unsigned short	m_NativePlaceId;	//出生地ID
	char			m_szName[32];		// 姓名
};


typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	DWORD			m_dwID;				// 好友 id
	int				m_nPlayerIdx;		// 好友 player index
} CHAT_LOGIN_FRIEND_NONAME_SYNC;		// 玩家登录时发送玩家聊天好友数据（不带名字）

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	WORD			m_wLength;
	DWORD			m_dwID;				// 好友 id
	int				m_nPlayerIdx;		// 好友 player index
	char			m_szName[32];		// 好友名字
} CHAT_LOGIN_FRIEND_NAME_SYNC;			// 玩家登录时发送玩家聊天好友数据（带名字）

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
} CHAT_APPLY_RESEND_ALL_FRIEND_NAME_COMMAND;

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	DWORD			m_dwID;				// 好友 id
} CHAT_APPLY_SEND_ONE_FRIEND_NAME_COMMAND;	// 申请得到玩家某个聊天好友的完整数据

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	DWORD			m_dwID;				// 好友 id
	int				m_nPlayerIdx;		// 好友 player index
	char			m_szName[32];		// 好友名字
} CHAT_ONE_FRIEND_DATA_SYNC;			// 发送玩家某一个聊天好友数据（带名字）

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	DWORD			m_dwID;				// 好友 id
	int				m_nPlayerIdx;		// 好友 player index
} CHAT_FRIEND_ONLINE_SYNC;				// 通知客户端有好友上线

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	DWORD			m_dwID;				// 被删除id
} CHAT_DELETE_FRIEND_COMMAND;			// 删除某个聊天好友

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	DWORD			m_dwID;				// 删除id
} CHAT_DELETE_FRIEND_SYNC;				// 被某个聊天好友删除

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	DWORD			m_dwID;				// 被删除id
} CHAT_REDELETE_FRIEND_COMMAND;			// 删除某个聊天好友

typedef struct 
{
	BYTE			ProtocolType;
	BYTE			m_LogoutType;
} LOGOUT_COMMAND;

typedef struct
{
	BYTE			ProtocolType;
	BYTE			szAccName[32];
} LOGIN_COMMAND;

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	DWORD			m_dwID;				// 好友 id
} CHAT_FRIEND_OFFLINE_SYNC;				// 通知客户端有好友下线

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	WORD			m_wLength;
	char			m_szSentence[MAX_SENTENCE_LENGTH];
} TRADE_APPLY_OPEN_COMMAND;

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
} TRADE_APPLY_CLOSE_COMMAND;

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	BYTE			m_btState;			// if == 0 close if == 1 open if == 2 trading
	DWORD			m_dwNpcID;			// 如果是开始交易，对方的 npc id
} TRADE_CHANGE_STATE_SYNC;

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	WORD			m_wLength;
	DWORD			m_dwID;
	BYTE			m_btState;
	DWORD			unknown_1;		// Current 0x86 prefix has four additional bytes.
	char			m_szSentence[MAX_SENTENCE_LENGTH];
} NPC_SET_MENU_STATE_SYNC;

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	DWORD			m_dwID;
} TRADE_APPLY_START_COMMAND;

// 服务器转发交易申请
typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	int				m_nDestIdx;			// 申请者在服务器端的player idx
	DWORD			m_dwNpcId;			// 申请者的 npc id
} TRADE_APPLY_START_SYNC;

// 接受或拒绝别人的交易申请
typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	BYTE			m_bDecision;		// 同意 1 不同意 0
	int				m_nDestIdx;			// 交易对方在服务器端的player idx
} TRADE_REPLY_START_COMMAND;

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	int				m_nMoney;
} TRADE_MOVE_MONEY_COMMAND;		// c2s_trademovemoney

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	int				m_nMoney;
} TRADE_MONEY_SYNC;				// s2c_trademoneysync

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	BYTE			m_btDecision;		// 确定交易 1  退出交易 0  取消确定 4  锁定交易 2  取消锁定 3
} TRADE_DECISION_COMMAND;				// 交易执行或取消 c2s_tradedecision

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	BYTE			m_btDecision;		// 交易ok 1  交易取消 0  锁定 2  取消锁定 3
} TRADE_DECISION_SYNC;					// s2c_tradedecision

typedef struct
{
	BYTE			ProtocolType;		
	BYTE			m_byDir;			// 取钱的方向（0存，1取）
	DWORD			m_dwMoney;			// 钱数
} STORE_MONEY_COMMAND;

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	WORD			m_wLength;			// 长度
	BYTE			m_btError;			// 错误类型	0 对方关闭了此频道，1 找不到对方
	char			m_szName[32];		// 对方名字
} CHAT_SCREENSINGLE_ERROR_SYNC;

typedef struct 
{
	BYTE			ProtocolType;		// 协议类型
	BYTE			m_btStateInfo[MAX_NPC_RECORDER_STATE];
	DWORD			m_ID;				// Npc的GID
}	NPC_SYNC_STATEINFO;

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	DWORD			m_dwNpcID;
} TEAM_INVITE_ADD_COMMAND;

typedef struct
{
	BYTE			ProtocolType;		// 协议类型
	WORD			m_wLength;			// 长度
	int				m_nIdx;
	char			m_szName[32];
} TEAM_INVITE_ADD_SYNC;

typedef struct
{
	BYTE			ProtocolType;		//
	int				m_nAuraSkill;
} SKILL_CHANGEAURASKILL_COMMAND;		//更换光环技能

typedef struct
{
	BYTE			ProtocolType;
	BYTE			m_btResult;
	int				m_nIndex;
} TEAM_REPLY_INVITE_COMMAND;

typedef struct
{
	BYTE			ProtocolType;
	BYTE			m_btSelfLock;
	BYTE			m_btDestLock;
	BYTE			m_btSelfOk;
	BYTE			m_btDestOk;
} TRADE_STATE_SYNC;

typedef struct
{
	BYTE			ProtocolType;
	WORD			m_wLength;
	DWORD			m_dwSkillID;		// 技能
	int				m_nLevel;
	int				m_nTime;			// 时间
	KMagicAttrib	m_MagicAttrib[MAX_SKILL_STATE];
} STATE_EFFECT_SYNC;

typedef struct
{
	BYTE			ProtocolType;
	DWORD			m_dwTime;
} PING_COMMAND;

typedef struct
{
	BYTE			ProtocolType;
	DWORD			m_dwReplyServerTime;
	DWORD			m_dwClientTime;
} PING_CLIENTREPLY_COMMAND;

// 当前客户端 0x8D 的挑战回复。后两个 DWORD 不属于旧版客户端时钟。
typedef struct
{
	BYTE			ProtocolType;
	DWORD			ChallengeValue;
	DWORD			ResponseValue;
	DWORD			unknown_1;
} GAME_CHALLENGE_REPLY_COMMAND;

typedef struct
{
	BYTE			ProtocolType;
	WORD			Length;
	DWORD			SimulationFrame;
	WORD			ElapsedMovementFrames;
	WORD			MapX;
	WORD			MapY;
	BYTE			MapHigh;
	WORD			OffX;
	WORD			OffY;
	WORD			TargetX;
	WORD			TargetY;
	BYTE			TargetHigh;
	WORD			MovementRecordCount;
} GAME_RUN_COMMAND_PREFIX;

typedef struct
{
	BYTE			ProtocolType;
	WORD			Length;
	BYTE			Subtype;
	DWORD			SimulationFrame;
	WORD			ElapsedFrames;
	WORD			MapX;
	WORD			MapY;
	BYTE			MapHigh;
	WORD			OffX;
	WORD			OffY;
} GAME_STOP_COMMAND;

typedef struct
{
	BYTE			ProtocolType;
	DWORD			ID;
	BYTE			unknown_1;
	WORD			MapX;
	WORD			MapY;
	BYTE			MapHigh;
	WORD			OffX;
	WORD			OffY;
	WORD			TargetX;
	WORD			TargetY;
	BYTE			TargetHigh;
} GAME_NPC_MOVE_SYNC;

static_assert(sizeof(GAME_CHALLENGE_REPLY_COMMAND) == 13, "challenge reply size");
static_assert(sizeof(GAME_RUN_COMMAND_PREFIX) == 25, "run prefix size");
static_assert(sizeof(GAME_STOP_COMMAND) == 19, "stop command size");
static_assert(sizeof(GAME_NPC_MOVE_SYNC) == 20, "movement sync size");

typedef struct
{
	BYTE			ProtocolType;
	BYTE			m_btSitFlag;
} NPC_SIT_COMMAND;

typedef struct
{
	BYTE			ProtocolType;
	int				nMpsX;
	int				nMpsY;
} NPC_JUMP_COMMAND;

typedef struct
{
	BYTE			ProtocolType;
	int				m_dwRegionID;
	int				m_nObjID;
} OBJ_MOUSE_CLICK_SYNC;

typedef struct tagSHOW_MSG_SYNC
{
	BYTE			ProtocolType;
	WORD			m_wLength;
	WORD			m_wMsgID;
	LPVOID			m_lpBuf;
	tagSHOW_MSG_SYNC() {m_lpBuf = NULL;};
	~tagSHOW_MSG_SYNC() {Release();}
	void	Release() {if (m_lpBuf) delete []m_lpBuf; m_lpBuf = NULL;}
} SHOW_MSG_SYNC;

typedef struct
{
	BYTE			ProtocolType;
	BYTE			m_btFlag;
} PK_APPLY_NORMAL_FLAG_COMMAND;

typedef struct
{
	BYTE			ProtocolType;
	BYTE			m_btFlag;
} PK_NORMAL_FLAG_SYNC;

typedef struct
{
	BYTE			ProtocolType;
	DWORD			m_dwNpcID;
} PK_APPLY_ENMITY_COMMAND;

typedef struct
{
	BYTE			ProtocolType;
	WORD			m_wLength;
	BYTE			m_btState;
	DWORD			m_dwNpcID;
	char			m_szName[32];
} PK_ENMITY_STATE_SYNC;

typedef struct
{
	BYTE			ProtocolType;
	WORD			m_wLength;
	BYTE			m_btState;
	DWORD			m_dwNpcID;
	char			m_szName[32];
} PK_EXERCISE_STATE_SYNC;

typedef struct
{
	BYTE			ProtocolType;
	int				m_nPKValue;
} PK_VALUE_SYNC;

typedef struct
{
	int		m_nID;				// 物品的ID
	BYTE	m_btGenre;			// 物品的类型
	BYTE	m_btDetail;			// 物品的类别
	BYTE	m_btParticur;		// 物品的详细类别
	BYTE	m_btSeries;			// 物品的五行
	BYTE	m_btLevel;			// 物品的等级
	BYTE	m_btLuck;			// MF
	BYTE	m_btMagicLevel[6];	// 生成参数
	WORD	m_wVersion;			// 装备版本
	DWORD	m_dwRandomSeed;		// 随机种子
} SViewItemInfo;

typedef struct
{
	BYTE			ProtocolType;
	DWORD			m_dwNpcID;
	SViewItemInfo	m_sInfo[11];	// 旧查看装备协议固定11项，不随服务端内部部位扩容。
} VIEW_EQUIP_SYNC;				// s2c_viewequip

// 当前客户端 A0：固定13槽，每槽299字节；按线上封包及GUI IDA接收端核对。
typedef struct
{
	DWORD ID;
	BYTE Genre;
	WORD Detail;
	WORD Particular;
	BYTE Series;
	BYTE Level;
	BYTE GenerationFlags;
	BYTE MagicLevels[6];
	WORD Version;
	DWORD RandomSeed;
	DWORD UpgradeData;
	BYTE StateFlags;
	BYTE unknown_29;
	DWORD ValidityStartTime;
	GAME_ITEM_SOCKET_SYNC_DATA Sockets[4];
	DWORD GemSeeds[4];
	DWORD GrowthSpiritData;
	DWORD unknown_70;
	BYTE unknown_74[16];
	BYTE unknown_90[208];
	BYTE BindingMode;
} GAME_VIEW_EQUIP_RECORD;

typedef struct
{
	BYTE Talent;
	BYTE unknown_1;
	WORD Constitution;
	WORD Strength;
	WORD Intellect;
	WORD Dexterity;
	BYTE PetType;
	BYTE Enabled;
	BYTE Rebirth;
	BYTE unknown_13;
} GAME_VIEW_PET_SUMMARY;

typedef struct
{
	BYTE ProtocolType;
	DWORD NpcID;
	BYTE unknown_05;
	BYTE unknown_06;
	SHORT Portrait;
	BYTE unknown_09[17];
	char unknown_name_26[18];
	GAME_VIEW_EQUIP_RECORD Equipment[13];
	BYTE Sex;
	char PlayerName[32];
	char unknown_name_3964[32];
	GAME_VIEW_PET_SUMMARY Pet;
	BYTE PlayerSeries;
} GAME_VIEW_EQUIP_SYNC;

static_assert(sizeof(GAME_VIEW_EQUIP_RECORD) == 299, "current A0 item size");
static_assert(sizeof(GAME_VIEW_PET_SUMMARY) == 14, "current A0 pet summary size");
static_assert(sizeof(GAME_VIEW_EQUIP_SYNC) == 4011, "current A0 packet size");
static_assert(offsetof(GAME_VIEW_EQUIP_SYNC, Portrait) == 7, "current A0 portrait offset");
static_assert(offsetof(GAME_VIEW_EQUIP_SYNC, Equipment) == 44, "current A0 item offset");
static_assert(offsetof(GAME_VIEW_EQUIP_SYNC, Pet) == 3996, "current A0 pet offset");


typedef struct//该结构是所统计的玩家的基本数据
{
	char	Name[20];
	int		nValue;
	BYTE	bySort;
}TRoleList;

// 游戏统计结构
typedef struct
{
	TRoleList MoneyStat[10];			//金钱最多排名列表（十个玩家，最多可达到100个）
	TRoleList LevelStat[10];			//级别最多排名列表（十个玩家，最多可达到100个）
	TRoleList KillerStat[10];			//杀人最多排名列表
	
	//[门派号][玩家数]，其中[0]是没有加入门派的玩家
	TRoleList MoneyStatBySect[11][10];	//各门派金钱最多排名列表
	TRoleList LevelStatBySect[11][10];	//各门派级别最多排名列表

	//[门派号]，其中[0]是没有加入门派的玩家
	int SectPlayerNum[11];				//各个门派的玩家数
	int SectMoneyMost[11];				//财富排名前一百玩家中各门派所占比例数
	int SectLevelMost[11];				//级别排名前一百玩家中各门派所占比例数
}  TGAME_STAT_DATA;

typedef struct
{
	BYTE	ProtocolType;
	BYTE	bSleep;
	DWORD	NpcID;
} NPC_SLEEP_SYNC;

//////////////
//排名相关
typedef struct
{
	BYTE		ProtocolType;
	DWORD		dwLadderID;
	TRoleList	StatData[10];
} LADDER_DATA;

typedef struct
{
	BYTE		ProtocolType;
	WORD		wSize;
	int			nCount;
	DWORD		dwLadderID[0];
} LADDER_LIST;

typedef struct
{
	BYTE		ProtocolType;
	DWORD		dwLadderID;
} LADDER_QUERY;


///////////////////
//chat 相关

typedef struct
{
	BYTE	ProtocolType;
	WORD	wSize;
	DWORD	packageID;
	char	someone[_NAME_LEN];
	BYTE	sentlen;
} CHAT_SOMEONECHAT_CMD, CHAT_SOMEONECHAT_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	WORD	wSize;
	DWORD	packageID;
	BYTE	filter;
	DWORD	channelid;
	BYTE	cost;	//0: 无限制，1: 10元/句，2: <10Lv ? 不能说 : MaxMana/2/句, 3: MaxMana/10/句,4: <20Lv ? 不能说 : MaxMana*4/5/句
	BYTE	sentlen;
} CHAT_CHANNELCHAT_CMD;

typedef struct
{
	BYTE	ProtocolType;
	WORD	wSize;
	DWORD	packageID;
	char	someone[_NAME_LEN];
	DWORD	channelid;
	BYTE	sentlen;
} CHAT_CHANNELCHAT_SYNC;

// 当前客户端 FB/21：文本长度为 WORD，外层头后共 45 字节。
// 旧聊天中继结构继续用于内部通信，在客户端发送边界使用此结构。
typedef struct
{
	BYTE	ProtocolType;
	WORD	wSize;
	DWORD	packageID;
	char	someone[_NAME_LEN];
	DWORD	channelid;
	WORD	sentlen;
} GAME_CHANNELCHAT_SYNC;

enum {codeSucc, codeFail, codeStore};
typedef struct
{
	BYTE	ProtocolType;
	DWORD	packageID;
	BYTE	code;
} CHAT_FEEDBACK;

typedef struct
{
	BYTE	ProtocolType;
	WORD	wSize;
	WORD	wChatLength;
} CHAT_EVERYONE;


typedef struct
{
	BYTE	ProtocolType;
	WORD	wSize;
	WORD	wChatLength;
	BYTE	byHasIdentify;
	WORD	wPlayerCount;
} CHAT_GROUPMAN;


typedef struct
{
	BYTE	ProtocolType;
	WORD	wSize;
	DWORD	nameid;
	unsigned long lnID;
	WORD	wChatLength;
} CHAT_SPECMAN;


enum { tgtcls_team, tgtcls_fac, tgtcls_tong, tgtcls_scrn, tgtcls_bc};
typedef struct
{
	BYTE	ProtocolType;
	WORD	wSize;
	DWORD	nFromIP;
	DWORD	nFromRelayID;
	DWORD	channelid;
	BYTE	TargetCls;
	DWORD	TargetID;
	WORD	routeDateLength;
} CHAT_RELEGATE;


///////////////////////////////////////
// tong 相关

typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
} S2C_TONG_HEAD;

typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
} STONG_PROTOCOL_HEAD;

typedef struct
{
	int		m_nPlayerIdx;
	int		m_nCamp;
	char	m_szTongName[defTONG_NAME_MAX_LENGTH + 1];
} STONG_SERVER_TO_CORE_APPLY_CREATE;

typedef struct
{
	int		m_nPlayerIdx;
	DWORD	m_dwNpcID;
} STONG_SERVER_TO_CORE_APPLY_ADD;

typedef struct
{
	int		m_nSelfIdx;
	int		m_nTargetIdx;
	DWORD	m_dwNameID;
} STONG_SERVER_TO_CORE_CHECK_ADD_CONDITION;

typedef struct
{
	int		m_nCamp;
	int		m_nPlayerIdx;
	DWORD	m_dwPlayerNameID;
	char	m_szTongName[64];
} STONG_SERVER_TO_CORE_CREATE_SUCCESS;

typedef struct
{
	int		m_nSelfIdx;
	int		m_nTargetIdx;
	DWORD	m_dwNameID;
} STONG_SERVER_TO_CORE_REFUSE_ADD;

typedef struct
{
	int		m_nSelfIdx;
	int		m_nInfoID;
	int		m_nParam1;
	int		m_nParam2;
	int		m_nParam3;
	char	m_szName[32];
} STONG_SERVER_TO_CORE_GET_INFO;

typedef struct
{
	int		m_nCamp;
	int		m_nPlayerIdx;
	DWORD	m_dwPlayerNameID;
	char	m_szTongName[32];
	char	m_szMasterName[32];
	char	m_szTitleName[32];
} STONG_SERVER_TO_CORE_ADD_SUCCESS;

typedef struct
{
	int		m_nPlayerIdx;
	BYTE	m_btFigure;
	BYTE	m_btPos;
	char	m_szTitle[32];
	char	m_szName[32];
} STONG_SERVER_TO_CORE_BE_INSTATED;

typedef struct
{
	int		m_nPlayerIdx;
	BYTE	m_btFigure;
	BYTE	m_btPos;
	char	m_szName[32];
} STONG_SERVER_TO_CORE_BE_KICKED;

typedef struct
{
	int		m_nPlayerIdx;
	BOOL	m_bSuccessFlag;
	char	m_szName[32];
} STONG_SERVER_TO_CORE_LEAVE;

typedef struct
{
	int		m_nPlayerIdx;
	BYTE	m_btFigure;
	BYTE	m_btPos;
	DWORD	m_dwTongNameID;
	char	m_szName[32];
} STONG_SERVER_TO_CORE_CHECK_GET_MASTER_POWER;

typedef struct
{
	int		m_nPlayerIdx;
	BYTE	m_btFigure;
	BYTE	m_btPos;
	DWORD	m_dwTongNameID;
	char	m_szTitle[32];
	char	m_szName[32];
} STONG_SERVER_TO_CORE_CHANGE_AS;

typedef struct
{
	DWORD	m_dwTongNameID;
	char	m_szName[32];
} STONG_SERVER_TO_CORE_CHANGE_MASTER;

typedef struct
{
	DWORD	m_dwParam;
	int		m_nFlag;
	int		m_nCamp;
	int		m_nFigure;
	int		m_nPos;
	char	m_szTongName[32];
	char	m_szTitle[32];
	char	m_szMaster[32];
	char	m_szName[32];
} STONG_SERVER_TO_CORE_LOGIN;

// 玩家申请建立帮会 用扩展协议
typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
	BYTE	m_btCamp;
	char	m_szName[defTONG_NAME_MAX_LENGTH + 1];
} TONG_APPLY_CREATE_COMMAND;

// 玩家申请加入帮会 用扩展协议
typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
	DWORD	m_dwNpcID;
} TONG_APPLY_ADD_COMMAND;

// 玩家申请加入帮会 用扩展协议
typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
	DWORD	m_dwTongNameID;
	BYTE	m_btCurFigure;
	BYTE	m_btCurPos;
	BYTE	m_btNewFigure;
	BYTE	m_btNewPos;
	char	m_szName[32];
} TONG_APPLY_INSTATE_COMMAND;

// 帮会建立失败 扩展协议
typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
	BYTE	m_btFailId;
} TONG_CREATE_FAIL_SYNC;

// 转发加入帮会申请 扩展协议
typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
	int		m_nPlayerIdx;
	char	m_szName[32];
} TONG_APPLY_ADD_SYNC;

// 通知玩家建立帮会成功 用普通协议
typedef struct
{
	BYTE	ProtocolType;
	BYTE	m_btCamp;
	char	m_szName[defTONG_NAME_MAX_LENGTH + 1];
} TONG_CREATE_SYNC;

// 通知玩家加入帮会 用扩展协议
typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
	BYTE	m_btCamp;
	char	m_szTongName[32];
	char	m_szTitle[32];
	char	m_szMaster[32];
} TONG_Add_SYNC;

// 玩家申请解散帮会 用扩展协议
typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
} TONG_APPLY_DISMISS_COMMAND;

// 玩家帮会被解散 用普通协议
typedef struct
{
	BYTE	ProtocolType;
} TONG_DISMISS_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
	int		m_nPlayerIdx;
	DWORD	m_dwNameID;
	BYTE	m_btFlag;			// 是否接受 TRUE 接受 FALSE 不接受
} TONG_ACCEPT_MEMBER_COMMAND;

typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
	BYTE	m_btInfoID;
	int		m_nParam1;
	int		m_nParam2;
	int		m_nParam3;
	char	m_szBuf[64];
} TONG_APPLY_INFO_COMMAND;

typedef struct
{
	BYTE	m_btFigure;
	BYTE	m_btPos;
	char	m_szTitle[32];
	char	m_szName[32];
} TONG_ONE_LEADER_INFO;

typedef struct
{
	char	m_szName[32];
} TONG_ONE_MEMBER_INFO;

typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
	DWORD	m_dwNpcID;
	DWORD	m_dwMoney;
	int		m_nCredit;
	BYTE	m_btCamp;
	BYTE	m_btLevel;
	BYTE	m_btDirectorNum;
	BYTE	m_btManagerNum;
	DWORD	m_dwMemberNum;
	char	m_szTongName[32];
	TONG_ONE_LEADER_INFO	m_sMember[1 + defTONG_MAX_DIRECTOR];
} TONG_HEAD_INFO_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
	DWORD	m_dwMoney;
	int		m_nCredit;
	BYTE	m_btCamp;
	BYTE	m_btLevel;
	BYTE	m_btDirectorNum;
	BYTE	m_btManagerNum;
	DWORD	m_dwMemberNum;
	BYTE	m_btStateNo;
	BYTE	m_btCurNum;
	char	m_szTongName[32];
	TONG_ONE_LEADER_INFO	m_sMember[defTONG_ONE_PAGE_MAX_NUM];
} TONG_MANAGER_INFO_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
	DWORD	m_dwMoney;
	int		m_nCredit;
	BYTE	m_btCamp;
	BYTE	m_btLevel;
	BYTE	m_btDirectorNum;
	BYTE	m_btManagerNum;
	DWORD	m_dwMemberNum;
	BYTE	m_btStateNo;
	BYTE	m_btCurNum;
	char	m_szTitle[32];
	char	m_szTongName[32];
	TONG_ONE_MEMBER_INFO	m_sMember[defTONG_ONE_PAGE_MAX_NUM];
} TONG_MEMBER_INFO_SYNC;

// 玩家自身在帮会中的信息 用扩展协议
typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
	BYTE	m_btJoinFlag;
	BYTE	m_btFigure;
	BYTE	m_btCamp;
	char	m_szTongName[32];
	char	m_szTitle[32];
	char	m_szMaster[32];
} TONG_SELF_INFO_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
	DWORD	m_dwTongNameID;
	BYTE	m_btSuccessFlag;
	BYTE	m_btOldFigure;
	BYTE	m_btOldPos;
	BYTE	m_btNewFigure;
	BYTE	m_btNewPos;
	char	m_szTitle[32];
	char	m_szName[32];
} TONG_INSTATE_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
	DWORD	m_dwTongNameID;
	BYTE	m_btFigure;
	BYTE	m_btPos;
	char	m_szName[32];
} TONG_APPLY_KICK_COMMAND;

typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
	DWORD	m_dwTongNameID;
	BYTE	m_btSuccessFlag;
	BYTE	m_btFigure;
	BYTE	m_btPos;
	char	m_szName[32];
} TONG_KICK_SYNC;

typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
	DWORD	m_dwTongNameID;
	BYTE	m_btFigure;
	BYTE	m_btPos;
	char	m_szName[32];
} TONG_APPLY_LEAVE_COMMAND;

typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
	DWORD	m_dwTongNameID;
	BYTE	m_btFigure;
	BYTE	m_btPos;
	char	m_szName[32];
} TONG_APPLY_CHANGE_MASTER_COMMAND;

typedef struct
{
	BYTE	ProtocolType;
	WORD	m_wLength;
	BYTE	m_btMsgId;
	DWORD	m_dwTongNameID;
	BYTE	m_btFailID;
	char	m_szName[32];
} TONG_CHANGE_MASTER_FAIL_SYNC;

// tong 相关 end
typedef struct
{
	BYTE	ProtocolType;
	DWORD	m_dwNpcID;
	WORD	m_wGoldFlag;
} NPC_GOLD_CHANGE_SYNC;

// 正式服20261119两份日志：创建4C后发送D2、DWORD实体ID、BYTE随机属性槽。
// 普通怪未发送；0～7由客户端原hardnpc/名称描述表解释，其他值语义未确认。
typedef struct
{
	BYTE ProtocolType;
	DWORD ID;
	BYTE Attribute;
} GAME_HARD_NPC_SYNC;

// 正式服4C（蓝怪先跟D2）之后的DD覆盖颜色，不撤销蓝怪属性和名称。
typedef struct
{
	BYTE ProtocolType;
	DWORD ID;
	BYTE Color;
} GAME_NPC_COLOR_SYNC;

static_assert(sizeof(GAME_HARD_NPC_SYNC) == 6, "D2 hard NPC state");
static_assert(sizeof(GAME_NPC_COLOR_SYNC) == 6, "DD NPC color");
static_assert(offsetof(GAME_NPC_COLOR_SYNC, ID) == 1, "DD entity offset");
static_assert(offsetof(GAME_NPC_COLOR_SYNC, Color) == 5, "DD color offset");

typedef struct
{
	BYTE	ProtocolType;
	DWORD	dwItemID;
	int		nChange;
} ITEM_DURABILITY_CHANGE;

typedef struct
{
	BYTE	ProtocolType;
	DWORD	dwItemID;
} ITEM_REPAIR;

// 在调用这支函数之前必须判断是否处于交易状态，如果正在交易，不能调用这支函数
void SendClientCmdSell(int nID);
// 在调用这支函数之前必须判断是否处于交易状态，如果正在交易，不能调用这支函数
void SendClientCmdBuy(int nBuyIdx, int nPlace, int nX, int nY);
// 在调用这支函数之前必须判断是否处于交易状态，如果正在交易，不能调用这支函数
void SendClientCmdRun(int nX, int nY);
// 在调用这支函数之前必须判断是否处于交易状态，如果正在交易，不能调用这支函数
void SendClientCmdWalk(int nX, int nY);
// 在调用这支函数之前必须判断是否处于交易状态，如果正在交易，不能调用这支函数
void SendClientCmdSkill(int nSkillID, int nX, int nY);
//void SendClientCmdPing();
void SendClientCmdSit(int nSitFlag);
void SendClientCmdMoveItem(void* pDownPos, void* pUpPos);
void SendClientCmdQueryLadder(DWORD	dwLadderID);
void SendClientCmdRequestNpc(int nID);
void SendClientCmdJump(int nX, int nY);
void SendClientCmdStoreMoney(int nDir, int nMoney);
//void SendClientCmdRevive(int nReviveType);
void SendClientCmdRevive();
void SendObjMouseClick(int nObjID, DWORD dwRegionID);
void SendClientCmdRepair(DWORD dwID);

// Current client B8/34 -> F8/4A. Attribute slots are unsigned WORDs.
struct GAME_CHARACTER_DETAILS_COMMAND
{
	BYTE ProtocolType;
	WORD Length;
	BYTE SubType;
	char Name[32];
};
struct GAME_CHARACTER_DETAILS_SYNC
{
	BYTE ProtocolType;
	WORD Length;
	BYTE SubType;
	char Name[32];
	WORD Attack[23];
	WORD Defense[20];
	WORD Other[9];
};
static_assert(sizeof(GAME_CHARACTER_DETAILS_COMMAND) == 36, "character details request size");
static_assert(sizeof(GAME_CHARACTER_DETAILS_SYNC) == 140, "character details response size");

// Current client B8/2C reports both mouse skill selections.
struct GAME_MOUSE_SKILLS_COMMAND
{
	BYTE ProtocolType;
	WORD Length;
	BYTE SubType;
	WORD LeftSkillId;
	WORD RightSkillId;
};
static_assert(sizeof(GAME_MOUSE_SKILLS_COMMAND) == 8, "mouse skills request size");

// Read-only inspection: B8/2D uses the same name layout as B8/34.
struct GAME_PUBLIC_PROFILE_COMBAT
{
	WORD Accuracy;
	WORD DamageMin;
	WORD DamageMax;
	WORD ColdMin;
	WORD ColdMax;
	WORD LightningMin;
	WORD LightningMax;
	WORD EarthMin;
	WORD EarthMax;
	WORD FireMin;
	WORD FireMax;
};

struct GAME_PUBLIC_PROFILE_SYNC
{
	BYTE ProtocolType;
	WORD Length;
	BYTE SubType;
	char Name[32];
	char Title[17];
	char Guild[32];
	BYTE Sex;
	BYTE Rebirth;
	BYTE Profession;
	WORD Level;
	WORD Portrait;
	int Strength;
	int Dexterity;
	int Constitution;
	int Intelligence;
	int MoveSpeedPercent;
	int WeaponSpeedPercent;
	int CastSpeedPercent;
	int Defense;
	int Dodge;
	int CriticalPercent;
	int ColdResist;
	int LightningResist;
	int EarthResist;
	int FireResist;
	GAME_PUBLIC_PROFILE_COMBAT Left;
	GAME_PUBLIC_PROFILE_COMBAT Right;
	DWORD PowerValue;
};
static_assert(sizeof(GAME_PUBLIC_PROFILE_COMBAT) == 22, "public profile combat size");
static_assert(offsetof(GAME_PUBLIC_PROFILE_COMBAT, LightningMin) == 10, "public profile lightning pair");
static_assert(offsetof(GAME_PUBLIC_PROFILE_COMBAT, EarthMin) == 14, "public profile earth pair");
static_assert(sizeof(GAME_PUBLIC_PROFILE_SYNC) == 196, "public profile response size");
static_assert(offsetof(GAME_PUBLIC_PROFILE_SYNC, Sex) == 85, "public profile sex offset");

extern	int	g_nProtocolSize[MAX_PROTOCOL_NUM];
#pragma pack(pop, enter_protocol)
#endif
