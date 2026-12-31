//-----------------------------------------------------------------------
//	Sword3 KNpc.cpp
//-----------------------------------------------------------------------
#include "KCore.h"
#include <time.h>
//#include <crtdbg.h>
#include "KNpcAI.h"
#include "KSkills.h"
#include "KObj.h"
#include "KObjSet.h"
#include "KMath.h"
#include "KPlayer.h"
#include "KNpc.h"
#include "GameDataDef.h"
#include "KSubWorldSet.h"
#include "KRegion.h"
#include "KNpcTemplate.h"
#include "KItemSet.h"
#include "KItemGenerator.h"
#include "KSortScript.h"
#ifdef _SERVER
//#include "KNetServer.h"
//#include "../MultiServer/Heaven/Interface/iServer.h"
#include "KPlayerSet.h"
#include "KSkillManager.h"
#else
#include "../../Headers/IClient.h"
#include "CoreShell.h"
#include "Scene/KScenePlaceC.h"
#include "KIme.h"
#include "../../Represent/iRepresent/iRepresentshell.h"
#include "ImgRef.h"
#include "Text.h"
#endif
#include "KNpcAttribModify.h"
#include "CoreUseNameDef.h"
#include "KSubWorld.h"
#include "Scene/ObstacleDef.h"
#include "KThiefSkill.h"
#ifdef _STANDALONE
#include "KThiefSkill.cpp"
#endif

#ifndef max
#define max(a,b)    (((a) > (b)) ? (a) : (b))
#endif

extern KLuaScript		*g_pNpcLevelScript;

#define	ATTACKACTION_EFFECT_PERCENT		60	// 发技能动作完成百分之多少才真正发出来
#define	MIN_JUMP_RANGE					0
#define	ACCELERATION_OF_GRAVITY			10

#define		SHOW_CHAT_WIDTH				24
#define		SHOW_CHAT_COLOR				0xffffffff
#define		SHOW_BLOOD_COLOR			0x00ff0000
#define		defMAX_SHOW_BLOOD_TIME		27
#define		defSHOW_BLOOD_MOVE_SPEED	2

#define		SHOW_LIFE_WIDTH				38
#define		SHOW_LIFE_HEIGHT			3

#define		SHOW_SPACE_HEIGHT			5

//-----------------------------------------------------------------------
#define	GAME_UPDATE_TIME		10
#define GAME_REPLENISH_TIME		(GAME_UPDATE_TIME * 10)
#define	GAME_SYNC_LOSS			100
#define	STAMINA_RECOVER_SCALE	4
// 区域的宽高（格子单位）
#define	REGIONWIDTH			SubWorld[m_SubWorldIndex].m_nRegionWidth
#define	REGIONHEIGHT		SubWorld[m_SubWorldIndex].m_nRegionHeight
// 格子的宽高（像素单位，放大了1024倍）
#define	CELLWIDTH			(SubWorld[m_SubWorldIndex].m_nCellWidth << 10)
#define	CELLHEIGHT			(SubWorld[m_SubWorldIndex].m_nCellHeight << 10)
// 当前区域
#define	CURREGION			SubWorld[m_SubWorldIndex].m_Region[m_RegionIndex]
// 相邻区域的索引
#define	LEFTREGIONIDX		CURREGION.m_nConnectRegion[2]
#define	RIGHTREGIONIDX		CURREGION.m_nConnectRegion[6]
#define	UPREGIONIDX			CURREGION.m_nConnectRegion[4]
#define	DOWNREGIONIDX		CURREGION.m_nConnectRegion[0]
#define	LEFTUPREGIONIDX		CURREGION.m_nConnectRegion[3]
#define	LEFTDOWNREGIONIDX	CURREGION.m_nConnectRegion[1]
#define	RIGHTUPREGIONIDX	CURREGION.m_nConnectRegion[5]
#define	RIGHTDOWNREGIONIDX	CURREGION.m_nConnectRegion[7]

#define	LEFTREGION			SubWorld[m_SubWorldIndex].m_Region[LEFTREGIONIDX]
#define	RIGHTREGION			SubWorld[m_SubWorldIndex].m_Region[RIGHTREGIONIDX]
#define	UPREGION			SubWorld[m_SubWorldIndex].m_Region[UPREGIONIDX]
#define	DOWNREGION			SubWorld[m_SubWorldIndex].m_Region[DOWNREGIONIDX]
#define	LEFTUPREGION		SubWorld[m_SubWorldIndex].m_Region[LEFTUPREGIONIDX]
#define	LEFTDOWNREGION		SubWorld[m_SubWorldIndex].m_Region[LEFTDOWNREGIONIDX]
#define	RIGHTUPREGION		SubWorld[m_SubWorldIndex].m_Region[RIGHTUPREGIONIDX]
#define	RIGHTDOWNREGION		SubWorld[m_SubWorldIndex].m_Region[RIGHTDOWNREGIONIDX]

#define	CONREGION(x)		SubWorld[m_SubWorldIndex].m_Region[CURREGION.m_nConnectRegion[x]]
#define	CONREGIONIDX(x)		CURREGION.m_nConnectRegion[x]
// 当前技能


//-----------------------------------------------------------------------
// Npc[0]不在游戏世界中使用，做为一个NpcSet用于添加新的NPC。
KNpc	Npc[MAX_NPC];


KNpcTemplate	* g_pNpcTemplate[MAX_NPCSTYLE][MAX_NPC_LEVEL]; //0,0为起点

//-----------------------------------------------------------------------

KNpc::KNpc()
{
#ifdef _SERVER
	m_AiSkillRadiusLoadFlag = 0;	// 只需要在构造的时候初始化一次
#endif
	Init();
}

void KNpc::Init()
{
	m_CurrentPhysicsEnhance = 0;
	m_dwID = 0;
	m_Index = 0;
	m_nPlayerIdx = 0;
	m_nMorphType = -1;
	m_bMorphCanCast = TRUE;
	m_dwMorphEndTime = 0;
	m_nMorphBuffTemplate = 0;
	m_dwMorphItemEndTime = 0;
	m_ProcessAI = 1;
	m_Kind = kind_normal;
#ifdef _SERVER
	m_dwStateSkillRevision = 0;
	m_dwLastSkillTargetSync = 0;
	ResetPlayerMovement();
	m_dwScriptSpawnEnd = 0;
	m_nHardNpcAttrib = -1;
	m_bHardNpcSpawn = FALSE;
	m_szDeathScript[0] = 0;
	m_pHardDropRate[0] = m_pHardDropRate[1] = NULL;
	m_Treasure1 = 0;
	m_nSummonOwner = m_nSummonSkill = m_nSummonIndex = 0;
	m_dwSummonTarget = 0;
	m_nSummonOwnerTarget = 0;
	m_bSummonActiveAttack = TRUE;
	m_dwSummonOwnerTarget = 0;
	m_dwSummonOwner = m_dwSummonId = 0;
#endif
	m_Series = series_metal;
	m_Camp = camp_free;
	m_CurrentCamp = camp_free;
	m_Doing = do_stand;
	m_Height = 0;
	m_Frames.nCurrentFrame = 0;
	m_Frames.nTotalFrame = 0;
	m_SubWorldIndex = 0;
	m_RegionIndex = -1;
	m_Experience = 0;
	m_ActiveSkillID = 0;
	m_SkillParam1 = 0;
	m_SkillParam2 = 0;
	m_nBarrierWidth = 0;
	m_nBarrierHeight = 0;

#ifndef _SERVER
	m_nChatContentLen = 0;
	m_nCurChatTime = 0;
	m_nChatNumLine = 0;
	m_nChatFontWidth = 0;
	m_nStature = 0;
#endif

	m_CurrentLife = 100;			// Npc的当前生命
	m_CurrentLifeMax = 100;		// Npc的当前生命最大值
	m_CurrentLifeReplenish = 0;	// Npc的当前生命回复速度
	m_CurrentMana = 100;			// Npc的当前内力
	m_CurrentManaMax = 100;		// Npc的当前最大内力
	m_CurrentManaReplenish = 0;	// Npc的当前内力回复速度
	m_CurrentStamina = 100;		// Npc的当前体力
	m_CurrentStaminaMax = 100;	// Npc的当前最大体力
	m_CurrentStaminaGain = 0;	// Npc的当前体力回复速度
	m_CurrentStaminaLoss = 0;	// Npc的当前体力下降速度
	m_CurrentAttackRating = 100;	// Npc的当前命中率
	m_CurrentDefend = 10;		// Npc的当前防御
	m_CurrentWalkSpeed = 5;		// Npc的当前走动速度
	m_CurrentRunSpeed = 10;		// Npc的当前跑动速度
	m_CurrentJumpSpeed = 12;	// Npc的当前跳跃速度
	m_CurrentJumpFrame = 40;	// Npc的当前跳跃时间
	m_CurrentAttackSpeed = 0;	// Npc的当前攻击速度
	m_CurrentCastSpeed = 0;		// Npc的当前施法速度
	m_CurrentVisionRadius = 40;	// Npc的当前视野范围
	m_CurrentAttackRadius = 30;	// Npc的当前攻击范围
	m_CurrentHitRecover = 0;	// Npc的当前受击回复速度
	m_CurrentAddPhysicsDamage = 0;
	ZeroMemory(m_CurrentAdditionalAttrib, sizeof(m_CurrentAdditionalAttrib));
	
	m_Dir = 0;					// Npc的方向
	m_JumpStep = 0;
	m_JumpDir = 0;			
	m_MapZ = 0;					// Npc的高度
	m_ShoulderType = 0;
	m_HelmType = 1;				// Npc的头盔类型
	m_ArmorType = 1;			// Npc的盔甲类型
	m_WeaponType = 1;			// Npc的武器类型
	m_HorseType = -1;			// Npc的骑马类型
	m_bRideHorse = FALSE;		// Npc是否骑马
	
	ZeroMemory(Name, 32);		// Npc的名称
	m_NpcSettingIdx = 0;		// Npc的设定文件索引
	m_CorpseSettingIdx = 0;		// Body的设定文件索引
	ZeroMemory(ActionScript,32);
	m_ActionScriptID = 0;
	m_TrapScriptID = 0;

	m_btRankId					= 0;
	m_LifeMax					= 100;		// Npc的最大生命
	m_LifeReplenish				= 0;		// Npc的生命回复速度
	m_ManaMax					= 100;		// Npc的最大内力
	m_ManaReplenish				= 0;		// Npc的内力回复速度
	m_StaminaMax				= 100;		// Npc的最大体力
	m_StaminaGain				= 0;		// Npc的体力回复速度
	m_StaminaLoss				= 0;		// Npc的体力下降速度
	m_AttackRating				= 100;		// Npc的命中率
	m_ExDefend = 0;
	m_CurrentExDefend = 0;
	m_Defend					= 10;		// Npc的防御
	m_WalkSpeed					= 6;		// Npc的行走速度
	m_RunSpeed					= 10;		// Npc的跑动速度
	m_JumpSpeed					= 12;		// Npc的跳跃速度
	m_AttackSpeed				= 0;		// Npc的攻击速度
	m_CastSpeed					= 0;		// Npc的施法速度
	m_VisionRadius				= 40;		// Npc的视野范围
	m_DialogRadius				= 124;		// Npc的对话范围
	m_HitRecover				= 12;		// Npc的受击回复速度
	m_nPeopleIdx				= 0;

	m_LoopFrames				= 0;
	m_WalkFrame					= 12;
	m_RunFrame					= 15;
	m_StandFrame				= 15;
	m_DeathFrame				= 15;
	m_HurtFrame					= 10;
	m_AttackFrame				= 20;
	m_CastFrame					= 20;
	m_SitFrame					= 15;
	m_JumpFrame					= 40;
	m_AIMAXTime					= 25;
	m_NextAITime				= 0;
	m_ProcessState				= 1;
	m_ReviveFrame				= 100;
	m_bExchangeServer			= FALSE;
	m_bActivateFlag				= FALSE;
	m_FightMode					= 0;
	m_OldFightMode				= 0;

#ifdef _SERVER
	m_nNextStatePos				= 0;
	m_pDropRate = NULL;
	m_pDropRate1 = NULL;
#endif

#ifndef _SERVER
	m_SyncSignal				= 0;
	m_sClientNpcID.m_dwRegionID	= 0;
	m_sClientNpcID.m_nNo		= -1;
	m_ResDir					= 0;
	m_nPKFlag					= 0;
	m_nSleepFlag				= 0;
	memset(&m_sSyncPos, 0, sizeof(m_sSyncPos));

	m_nBloodNo					= 0;
	m_nBloodAlpha				= 0;
	m_nBloodTime				= 0;
	m_szBloodNo[0]				= 0;

	m_nTongFlag					= 0;
#endif

	m_nLastPoisonDamageIdx = 0;
	m_nLastDamageIdx = 0;
	m_bHaveLoadedFromTemplate = FALSE;
	m_bClientOnly = FALSE;
}

ISkill* KNpc::GetActiveSkill()
{
	_ASSERT(m_ActiveSkillID < MAX_SKILL);
	int nCurLevel = m_SkillList.GetCurrentLevel(m_ActiveSkillID);
	if (nCurLevel > 0)
		return g_SkillManager.GetSkill(m_ActiveSkillID, nCurLevel);
	else 
		return NULL;
};


void KNpc::SetCurrentCamp(int nCamp)
{
	m_CurrentCamp = nCamp;

#ifdef _SERVER
	POINT	POff[8] = 
	{
		{0, 32},
		{-16, 32},
		{-16, 0},
		{-16, -32},
		{0, -32},
		{16, -32},
		{16, 0},
		{16, 32},
	};

	if (m_RegionIndex < 0)
		return;

	NPC_CHGCURCAMP_SYNC	NetCommand;
	NetCommand.ProtocolType = (BYTE)s2c_npcchgcurcamp;
	NetCommand.ID = m_dwID;
	NetCommand.Camp = (BYTE)m_CurrentCamp;

	int	nMaxCount = MAX_BROADCAST_COUNT;
	CURREGION.BroadCast(&NetCommand, sizeof(NetCommand), nMaxCount, m_MapX, m_MapY);
	int i;
	for (i = 0; i < 8; i++)
	{
		if (CONREGIONIDX(i) == -1)
			continue;
		CONREGION(i).BroadCast(&NetCommand, sizeof(NetCommand), nMaxCount, m_MapX - POff[i].x, m_MapY - POff[i].y);
	}
#endif
}

void KNpc::SetCamp(int nCamp)
{
	m_Camp = nCamp;
#ifdef _SERVER
	if (IsPlayer() && m_SkillList.m_nNpcIndex > 0)
		m_SkillList.RefreshPlayerSkillLevels();
#endif
#ifdef _SERVER
	POINT	POff[8] = 
	{
		{0, 32},
		{-16, 32},
		{-16, 0},
		{-16, -32},
		{0, -32},
		{16, -32},
		{16, 0},
		{16, 32},
	};
	if (m_RegionIndex < 0)
		return;

	NPC_CHGCAMP_SYNC	NetCommand;

	NetCommand.ProtocolType = (BYTE)s2c_npcchgcamp;
	NetCommand.ID = m_dwID;
	NetCommand.Camp = (BYTE)m_Camp;

	int nMaxCount = MAX_BROADCAST_COUNT;
	CURREGION.BroadCast(&NetCommand, sizeof(NetCommand), nMaxCount, m_MapX, m_MapY);
	int i;
	for (i = 0; i < 8; i++)
	{
		if (CONREGIONIDX(i) == -1)
			continue;
		CONREGION(i).BroadCast(&NetCommand, sizeof(NetCommand), nMaxCount, m_MapX - POff[i].x, m_MapY - POff[i].y);
	}
#endif
}

void KNpc::RestoreCurrentCamp()
{
	m_CurrentCamp = m_Camp;
#ifdef _SERVER
	POINT	POff[8] = 
	{
		{0, 32},
		{-16, 32},
		{-16, 0},
		{-16, -32},
		{0, -32},
		{16, -32},
		{16, 0},
		{16, 32},
	};
	if (m_RegionIndex < 0)
		return;

	NPC_CHGCURCAMP_SYNC	NetCommand;
	
	NetCommand.ProtocolType = (BYTE)s2c_npcchgcurcamp;
	NetCommand.ID = m_dwID;
	NetCommand.Camp = (BYTE)m_CurrentCamp;
	int nMaxCount = MAX_BROADCAST_COUNT;
	CURREGION.BroadCast(&NetCommand, sizeof(NetCommand), nMaxCount, m_MapX, m_MapY);
	int i;
	for (i = 0; i < 8; i++)
	{
		if (CONREGIONIDX(i) == -1)
			continue;
		CONREGION(i).BroadCast(&NetCommand, sizeof(NetCommand), nMaxCount, m_MapX - POff[i].x, m_MapY - POff[i].y);
	}
#endif
}

#define		NPC_SHOW_CHAT_TIME		15000
int		IR_IsTimePassed(unsigned int uInterval, unsigned int& uLastTimer);

#ifdef _SERVER
void KNpc::TraceCombat(int nStage, int nSkill, int nTarget)
{
	static const char* Stages[] = {"request", "target-missing", "action-busy", "rejected", "accepted", "effect", "interrupted", "cooldown"};
	static DWORD Ids[MAX_PLAYER] = {0};
	static DWORD Last[MAX_PLAYER][8] = {0};
	if (!IsPlayer() || m_nPlayerIdx <= 0 || m_nPlayerIdx >= MAX_PLAYER ||
		nStage < 0 || nStage >= 8 || m_SubWorldIndex < 0 || m_RegionIndex < 0)
		return;
	if (Ids[m_nPlayerIdx] != m_dwID)
	{
		Ids[m_nPlayerIdx] = m_dwID;
		memset(Last[m_nPlayerIdx], 0, sizeof(Last[m_nPlayerIdx]));
	}
	DWORD now = GetTickCount();
	DWORD& last = Last[m_nPlayerIdx][nStage];
	if (last && now - last < 2000)
		return;
	last = now;
	int x, y, tx = 0, ty = 0, distance = -1, targetLife = 0, targetRegion = -1;
	DWORD targetId = 0;
	GetMpsPos(&x, &y);
	if (nTarget > 0 && nTarget < MAX_NPC && Npc[nTarget].m_Index)
	{
		KNpc& target = Npc[nTarget];
		target.GetMpsPos(&tx, &ty);
		targetId = target.m_dwID;
		targetLife = target.m_CurrentLife;
		targetRegion = target.m_RegionIndex;
		distance = NpcSet.GetDistance(m_Index, nTarget);
	}
	const KSkill* skill = (const KSkill*)g_SkillManager.GetSkill(nSkill, m_SkillList.GetCurrentLevel(nSkill));
	SYSTEMTIME time;
	GetLocalTime(&time);
	printf("[CombatTrace] %02u:%02u:%02u.%03u stage=%s role=%s player=%d npc=%lu world=%lu region=%d active=%d skill=%d doing=%d frame=%d/%d ai=%d state=%d hp=%d mana=%d freeze=%d stun=%d pos=%d,%d target=%lu targetRegion=%d targetLife=%d targetPos=%d,%d distance=%d radius=%d worldFrame=%lu cooldown=%lu\n",
		time.wHour, time.wMinute, time.wSecond, time.wMilliseconds, Stages[nStage], Name,
		m_nPlayerIdx, m_dwID, SubWorld[m_SubWorldIndex].m_SubWorldID, m_RegionIndex,
		SubWorld[m_SubWorldIndex].m_Region[m_RegionIndex].IsActive(), nSkill, m_Doing,
		m_Frames.nCurrentFrame, m_Frames.nTotalFrame, m_ProcessAI, m_ProcessState,
		m_CurrentLife, m_CurrentMana, m_FreezeState.nTime, m_StunState.nTime,
		x, y, targetId, targetRegion, targetLife, tx, ty, distance, skill ? skill->GetAttackRadius() : -1,
		SubWorld[m_SubWorldIndex].m_dwCurrentTime, m_SkillList.GetPlayerSkillCooldownFrames(nSkill));
	fflush(stdout);
}
#endif

void KNpc::Activate()
{
	// 不存在这个NPC
	if (!m_Index)
	{
		//g_DebugLog("[DEATH] No Index: %d", m_Index);
		return;
	}

	// 切换地图中，不处理
	if (m_bExchangeServer)
	{
		//g_DebugLog("[DEATH] Change Server: %d", m_bExchangeServer);
		return;
	}

	// Check here
	if (m_bActivateFlag)
	{
		m_bActivateFlag = FALSE;	// restore flag
		return;
	}
//	m_bActivateFlag = TRUE;

#ifdef _SERVER
	if (m_dwScriptSpawnEnd && (DWORD)time(NULL) >= m_dwScriptSpawnEnd && m_Doing != do_death)
	{
		NpcSet.RemoveScriptSpawn(m_Index);
		return;
	}
	if (m_nMorphType >= 0 && GetMorphType() < 0)
		PolyMorph(-1, TRUE, 0, -1, 0);
#endif


#ifdef _SERVER
	if (m_Kind == kind_summon)
	{
		int nOwner = GetCombatOwner();
		if (!nOwner || Npc[nOwner].m_CurrentLife <= 0 || Npc[nOwner].m_bExchangeServer ||
			Npc[nOwner].m_SubWorldIndex != m_SubWorldIndex || Npc[nOwner].m_RegionIndex < 0)
		{
			NpcSet.RemoveSummon(m_Index);
			return;
		}
		m_Camp = Npc[nOwner].m_Camp;
		m_CurrentCamp = Npc[nOwner].m_CurrentCamp;
		if ((m_LoopFrames % 18) == 0)
			SyncSummon();
	}
#endif
	m_LoopFrames++;

	// Process npc special state, such as curse, etc.
	//g_DebugLog("[DEATH] m_ProcessState: %d", m_ProcessState);
	if (m_ProcessState)
	{
		if (ProcessState())
			return;
	}

	if (m_ProcessAI)
	{
		NpcAI.Activate(m_Index);
	}

	ProcCommand(m_ProcessAI);
	ProcStatus();
#ifdef _SERVER
	// 按服务器实际步进后的格子检测，移动动作期间也必须触发地面传送。
	if (!m_bExchangeServer)
		CheckTrap();
#endif

#ifdef _SERVER
	this->m_cDeathCalcExp.Active();
#endif

#ifndef _SERVER

	if (m_RegionIndex == -1)
		return;

//	HurtAutoMove();	
	int		nMpsX, nMpsY;

	m_DataRes.SetAction(m_ClientDoing);
	m_DataRes.SetRideHorse(m_bRideHorse);
	m_DataRes.SetArmor(m_ArmorType);
	m_DataRes.SetHelm(m_HelmType);
	m_DataRes.SetHorse(m_HorseType);
	m_DataRes.SetWeapon(m_WeaponType);	
	// 处理技能产生的状态的特效
	m_DataRes.SetState(&m_StateSkillList, &g_NpcResList);

	if (Player[CLIENT_PLAYER_INDEX].m_nIndex == m_Index)
	{
		SubWorld[0].Map2Mps(m_RegionIndex, m_MapX, m_MapY, m_OffX, m_OffY, &nMpsX, &nMpsY);
		m_DataRes.SetPos(m_Index, nMpsX, nMpsY, m_Height, TRUE);
	}
	else
	{
		SubWorld[0].Map2Mps(m_RegionIndex, m_MapX, m_MapY, m_OffX, m_OffY, &nMpsX, &nMpsY);
		m_DataRes.SetPos(m_Index, nMpsX, nMpsY, m_Height, FALSE);
	}

	// client npc 时间计数处理：不往后跳
	if (m_Kind == kind_bird || m_Kind == kind_mouse)
		m_SyncSignal = SubWorld[0].m_dwCurrentTime;

	if (m_nChatContentLen > 0)
	{
		if (IR_GetCurrentTime() - m_nCurChatTime > NPC_SHOW_CHAT_TIME)
		{
			m_nChatContentLen = 0;
			m_nChatNumLine = 0;
			m_nChatFontWidth = 0;
			m_nCurChatTime = 0;
		}
	}
#endif
}

void KNpc::ProcStatus()
{
	//g_DebugLog("[DEATH] m_bExchangeServer: %d", m_bExchangeServer);
	if (m_bExchangeServer)
		return;

	switch(m_Doing)
	{
	case do_stand:
		OnStand();
		break;
	case do_run:
		OnRun();
		break;
	case do_walk:
		OnWalk();
		break;
	case do_attack:
	case do_magic:
		OnSkill();
		break;
	case do_sit:
		OnSit();
		break;
	case do_jump:
		OnJump();
		break;
	case do_hurt:
		OnHurt();
		break;
	case do_revive:
		OnRevive();
		break;
	case do_death:
		OnDeath();
		break;
	case do_defense:
		OnDefense();
		break;
	case do_special1:
		OnSpecial1();
		break;
	case do_special2:
		OnSpecial2();
		break;
	case do_special3:
		OnSpecial3();
		break;
	case do_special4:
		OnSpecial4();
		break;
	case do_manyattack:
		OnManyAttack();
		break;
	case do_runattack:
		OnRunAttack();
		break;
	case do_jumpattack:
		OnJumpAttack();
		break;
	case do_idle:
		OnIdle();
	default:
		break;
	}
}

void KNpc::ProcCommand(int nAI)
{
	// CmdKind < 0 表示没有指令	交换地图也不处理
	if (m_Command.CmdKind == do_none || m_bExchangeServer)
		return;

	if (nAI)
	{
		if (m_RegionIndex < 0)
			return;
		switch (m_Command.CmdKind)
		{
		case do_stand:
			DoStand();
			break;
		case do_walk:
			Goto(m_Command.Param_X, m_Command.Param_Y);
			break;
		case do_run:
			RunTo(m_Command.Param_X, m_Command.Param_Y);
			break;
		case do_jump:
			JumpTo(m_Command.Param_X, m_Command.Param_Y);
			break;
		case do_skill:
			if (int nSkillIdx = m_SkillList.FindSame(m_Command.Param_X))
			{
				if (!m_SkillList.CanCast(m_Command.Param_X, SubWorld[m_SubWorldIndex].m_dwCurrentTime))
				{
#ifdef _SERVER
					TraceCombat(7, m_Command.Param_X, m_Command.Param_Y == -1 ? m_Command.Param_Z : 0);
					DWORD dwRemaining = m_SkillList.GetPlayerSkillCooldownFrames(m_Command.Param_X);
					// Keep only near-expiry input (at most 3 logic frames), never cast early.
					// The normal command slot lets a later move, stop or skill replace it.
					if (dwRemaining > 0 && dwRemaining <= 3 && IsPlayer() &&
						m_CurrentLife > 0 && m_nPlayerIdx > 0 && m_nPlayerIdx < MAX_PLAYER &&
						Player[m_nPlayerIdx].m_bFinishLoading && !Player[m_nPlayerIdx].m_bExchangeServer)
						return;
					if (dwRemaining)
						m_SkillList.SyncPlayerSkillCooldowns(m_Command.Param_X);
#endif
					break;
				}
				SetActiveSkill(nSkillIdx);
				DoSkill(m_Command.Param_Y, m_Command.Param_Z);
			}
			else
			{
				DoStand();
			}
			break;
		case do_sit:
			DoSit();
			break;
		case do_defense:
			DoDefense();
			break;
		case do_idle:
			DoIdle();
			break;
		case do_hurt:
			DoHurt(m_Command.Param_X, m_Command.Param_Y, m_Command.Param_Z);
			break;	
			// 因为跨地图能把ai设为1
		case do_revive:
			DoStand();
			m_ProcessAI = 1;
			m_ProcessState = 1;
#ifndef _SERVER
			this->SetInstantSpr(enumINSTANT_STATE_REVIVE);
#endif
			break;
		}
	}
	else
	{
		switch(m_Command.CmdKind)
		{
		case do_hurt:
			if (m_RegionIndex >= 0)
				DoHurt(m_Command.Param_X, m_Command.Param_Y, m_Command.Param_Z);
			break;
		case do_revive:
			DoStand();
			m_ProcessAI = 1;
			m_ProcessState = 1;
#ifndef _SERVER
			this->SetInstantSpr(enumINSTANT_STATE_REVIVE);
#endif
			break;
		default:
#ifdef _SERVER
			// 动作未结束时保留玩家最新输入；后续移动/停止仍可覆盖它。
			// 原来这里无条件清空，恰好撞上施法/受击帧的移动会永久丢失。
			if (IsPlayer() && m_CurrentLife > 0 && m_nPlayerIdx > 0 && m_nPlayerIdx < MAX_PLAYER &&
				Player[m_nPlayerIdx].m_bFinishLoading && !Player[m_nPlayerIdx].m_bExchangeServer &&
				m_Doing != do_death && m_Doing != do_revive &&
				(m_Command.CmdKind == do_run || m_Command.CmdKind == do_walk ||
				 m_Command.CmdKind == do_stand || m_Command.CmdKind == do_skill))
				return;
			if (m_Command.CmdKind == do_skill)
				TraceCombat(2, m_Command.Param_X, m_Command.Param_Y == -1 ? m_Command.Param_Z : 0);
#endif
			break;
		}
	}
	m_Command.CmdKind = do_none;
}

int KNpc::AdjustRecoveryAmount(int nAmount, BOOL bMana) const
{
	if (nAmount <= 0)
		return nAmount;
	int nReduce = min(100, max(0, m_CurrentAdditionalAttrib[bMana ? 335 : 334]));
	return (int)((__int64)nAmount * (100 - nReduce) / 100);
}

BOOL KNpc::ProcessState()
{
	int nRet = FALSE;
#ifdef _SERVER
	m_SkillList.UpdateAuraSkillExp();
#endif
	if (m_RegionIndex < 0)
		return FALSE;

	if (!(m_LoopFrames % GAME_UPDATE_TIME))
	{
// 生命、内力、体力变化只由服务器计算
#ifdef _SERVER
		// 打坐中
		if (m_Doing == do_sit)
		{
			int nLifeAdd = m_CurrentLifeMax * 3 / 1000;
			if (nLifeAdd <= 0)
				nLifeAdd = 1;
			m_CurrentLife += AdjustRecoveryAmount(nLifeAdd, FALSE);
			if (m_CurrentLife > m_CurrentLifeMax)
				m_CurrentLife = m_CurrentLifeMax;

			int nManaAdd = m_CurrentManaMax * 3 / 1000;
			if (nManaAdd <= 0)
				nManaAdd = 1;
			m_CurrentMana += AdjustRecoveryAmount(nManaAdd, TRUE);
			if (m_CurrentMana > m_CurrentManaMax)
				m_CurrentMana = m_CurrentManaMax;

//			if (m_CurrentLife >= m_CurrentLifeMax && m_CurrentMana >= m_CurrentManaMax)
//				this->SendCommand(do_stand);
		}
		// 生命自然回复
		// 自然回复独立于药品、打坐与光环计时。参考 fsb2 的 100 帧周期。
		if (!(m_LoopFrames % GAME_REPLENISH_TIME) && m_CurrentLife > 0 &&
			m_Doing != do_death && m_Doing != do_revive)
		{
			m_CurrentLife += AdjustRecoveryAmount(m_CurrentLifeReplenish + (IsPlayer() ? m_SkillList.GetPlayerBuffValue(14) + m_SkillList.GetItemBuffAttribute(88) : 0), FALSE);
			if (m_CurrentLife > m_CurrentLifeMax)
				m_CurrentLife = m_CurrentLifeMax;
			m_CurrentMana += AdjustRecoveryAmount(m_CurrentManaReplenish + (IsPlayer() ? m_SkillList.GetPlayerBuffValue(13) + m_SkillList.GetItemBuffAttribute(92) : 0), TRUE);
			if (m_CurrentMana > m_CurrentManaMax)
				m_CurrentMana = m_CurrentManaMax;
		}
		// 体力自然回复
		if (m_Doing == do_run)
			m_CurrentStamina += m_CurrentStaminaGain / STAMINA_RECOVER_SCALE;
		else
			m_CurrentStamina += m_CurrentStaminaGain;
		if (m_CurrentStamina > m_CurrentStaminaMax)
			m_CurrentStamina = m_CurrentStaminaMax;
#endif
		// 光环技能
	
		int nAuraSkillID = m_ActiveAuraID;
#ifdef _SERVER
		int AuraSkills[MAX_NPCSKILL];
		int nAuraCount = m_SkillList.GetActiveAuraSkills(AuraSkills, MAX_NPCSKILL);
		if (nAuraCount > 0)
		{
			// 正式服0x90每轮刷新一种光环，不改写右键选择或角色动作。
			if (m_SkillList.m_nAutoAuraCursor >= nAuraCount)
				m_SkillList.m_nAutoAuraCursor = 0;
			nAuraSkillID = AuraSkills[m_SkillList.m_nAutoAuraCursor++];
		}
		else
			nAuraSkillID = 0;
#endif
		if (nAuraSkillID && m_CurrentLife > 0 && m_Doing != do_death && m_Doing != do_revive)
		{
			int nLevel = m_SkillList.GetCurrentLevel(nAuraSkillID);
			if (nLevel > 0)
			{
				int nMpsX, nMpsY;
				SubWorld[m_SubWorldIndex].Map2Mps(m_RegionIndex, m_MapX, m_MapY, m_OffX, m_OffY, &nMpsX, &nMpsY);
				_ASSERT(nAuraSkillID < MAX_SKILL && nLevel < MAX_SKILLLEVEL);
#ifdef _SERVER
				GAME_AURA_SKILL_SYNC SkillCmd;
				memset(&SkillCmd, 0, sizeof(SkillCmd));
				SkillCmd.ID = this->m_dwID;
				KSkill * pOrdinSkill = (KSkill *) g_SkillManager.GetSkill(nAuraSkillID, nLevel);
				if (pOrdinSkill)
                {
			//		if (pOrdinSkill->GetSkillStyle() == SKILL_SS_Missles)
					SkillCmd.nSkillID = pOrdinSkill->GetChildSkillId();
                }
				else
                {
					SkillCmd.nSkillID = 0;
                }

				SkillCmd.nSkillLevel = nLevel;
				SkillCmd.nMpsX = -1;
				SkillCmd.nMpsY = m_dwID;
				SkillCmd.ProtocolType = s2c_castskilldirectly;

				POINT	POff[8] = 
				{
					{0, 32},
					{-16, 32},
					{-16, 0},
					{-16, -32},
					{0, -32},
					{16, -32},
					{16, 0},
					{16, 32},
				};
				
				int nMaxCount = MAX_BROADCAST_COUNT;
				CURREGION.BroadCast(&SkillCmd, sizeof(SkillCmd), nMaxCount, m_MapX, m_MapY);
				int i;
				for (i = 0; i < 8; i++)
				{
					if (CONREGIONIDX(i) == -1)
						continue;
					CONREGION(i).BroadCast(&SkillCmd, sizeof(SkillCmd), nMaxCount, m_MapX - POff[i].x, m_MapY - POff[i].y);
				}
#endif				
				KSkill * pOrdinSkill1 = (KSkill *) g_SkillManager.GetSkill(nAuraSkillID, nLevel);
				int nChildSkillId = 0;
				if (pOrdinSkill1)
				{
					nChildSkillId = pOrdinSkill1->GetChildSkillId();
                    
					KSkill * pOrdinSkill2 = (KSkill *) g_SkillManager.GetSkill(nChildSkillId, nLevel);
					if (pOrdinSkill2)
                    {
						pOrdinSkill2->ApplyAuraSkill(m_Index);
                    }
				}
			}
		}
	
	}
	
#ifdef _SERVER
	// 物理护盾
	if (m_PhysicsArmor.nTime)
	{
		m_PhysicsArmor.nTime--;
	}
	else
	{
		m_PhysicsArmor.nValue[0] = 0;
	}
	// 冰护盾
	if (m_ColdArmor.nTime)
	{
		m_ColdArmor.nTime--;
	}
	else
	{
		m_ColdArmor.nValue[0] = 0;
	}
	// 火护盾
	if (m_FireArmor.nTime)
	{
		m_FireArmor.nTime--;
	}
	else
	{
		m_FireArmor.nValue[0] = 0;
	}
	// 毒护盾
	if (m_PoisonArmor.nTime)
	{
		m_PoisonArmor.nTime--;
	}
	else
	{
		m_PoisonArmor.nValue[0] = 0;
	}
	// 电护盾
	if (m_LightArmor.nTime)
	{
		m_LightArmor.nTime--;
	}
	else
	{
		m_LightArmor.nValue[0] = 0;
	}
	// 魔法盾
	if (m_ManaShield.nTime)
	{
		m_ManaShield.nTime--;
	}
	else
	{
		m_ManaShield.nValue[0] = 0;
	}
//	m_PowerState;			// 怒火状态
	 //中毒状态
	if (m_PoisonState.nTime > 0)
	{
		m_PoisonState.nTime--;
		if (m_PoisonState.nValue[1] == 0)
		{
			m_PoisonState.nValue[1] = 1;
		}
		if (!(m_PoisonState.nTime % m_PoisonState.nValue[1]))
		{
			CalcDamage(m_nLastPoisonDamageIdx, m_PoisonState.nValue[0], m_PoisonState.nValue[0], damage_poison, FALSE, FALSE, TRUE);
		}
	}
	// 冰冻状态
	if (m_FreezeState.nTime > 0)
	{
		m_FreezeState.nTime--;
		if (!m_FreezeState.nTime)
			SendFreezeStateSync();
		// 与当前客户端78BB60一致，使用世界帧奇偶，不用剩余时长奇偶。
		if (m_FreezeState.nTime > 0 && (SubWorld[m_SubWorldIndex].m_dwCurrentTime & 1))
		{
			nRet = TRUE;
		}
	}
	// 燃烧状态
	if (m_BurnState.nTime > 0)
	{
		m_BurnState.nTime--;
		if (m_BurnState.nValue[1] == 0)
		{
			m_BurnState.nValue[1] = 1;
		}
		if (!(m_BurnState.nTime % m_BurnState.nValue[1]))
		{
			CalcDamage(m_Index, m_BurnState.nValue[0], m_BurnState.nValue[0], damage_fire, TRUE, FALSE);
		}
	}
	// 混乱状态
	if (m_ConfuseState.nTime > 0)
	{
		m_ConfuseState.nTime--;
		if (m_ConfuseState.nTime <= 0)
		{
			m_CurrentCamp = m_Camp;
		}
	}
	// 眩晕状态
	if (m_StunState.nTime > 0)
	{
		m_StunState.nTime--;
		nRet = TRUE;
	}

	// 补血状态
	if (m_LifeState.nTime > 0)
	{
		m_LifeState.nTime--;
		// 连续用药会合并并延长药效，恢复节拍不能跟着剩余时间重置。
		if (!(m_LoopFrames % GAME_UPDATE_TIME))
		{
			m_CurrentLife += AdjustRecoveryAmount(m_LifeState.nValue[0], FALSE);
			if (m_CurrentLife > m_CurrentLifeMax)
			{
				m_CurrentLife = m_CurrentLifeMax;
			}
		}
	}
	// 补MANA状态
	if (m_ManaState.nTime > 0)
	{
		m_ManaState.nTime--;
		// 与生命药使用同一独立帧节拍，避免密集用药一直推迟恢复。
		if (!(m_LoopFrames % GAME_UPDATE_TIME))
		{
			m_CurrentMana += AdjustRecoveryAmount(m_ManaState.nValue[0], TRUE);
			if (m_CurrentMana > m_CurrentManaMax)
			{
				m_CurrentMana = m_CurrentManaMax;
			}
		}
	}
	// 醉酒状态
	if (m_DrunkState.nTime > 0)
	{
		m_DrunkState.nTime--;
	}
#endif

#ifndef _SERVER
	bool bAdjustColorId = false;
	if (m_FreezeState.nTime > 0)
	{
		if (SubWorld[0].m_dwCurrentTime & 1)
			nRet = TRUE;
		m_DataRes.SetAdjustColorId(KNpcRes::adjustcolor_freeze);
		bAdjustColorId = true;
	}
	
	if (m_StunState.nTime > 0)
	{
		m_DataRes.SetAdjustColorId(KNpcRes::adjustcolor_stun);
		nRet = TRUE;
		bAdjustColorId = true;
	}

	if (m_PoisonState.nTime > 0)
	{
	//	m_PoisonState.nTime--;
		m_DataRes.SetAdjustColorId(KNpcRes::adjustcolor_poison);
		bAdjustColorId = true;
	}

	// 燃烧状态
	if (m_BurnState.nTime > 0)
	{
	//	m_BurnState.nTime--;
		m_DataRes.SetAdjustColorId(KNpcRes::adjustcolor_burn);
		bAdjustColorId = true;
	}
	// 混乱状态
	if (m_ConfuseState.nTime > 0)
	{
	//	m_ConfuseState.nTime--;
		m_DataRes.SetAdjustColorId(KNpcRes::adjustcolor_confuse);
		bAdjustColorId = true;
	}
	if (!bAdjustColorId)
		m_DataRes.SetAdjustColorId(KNpcRes::adjustcolor_physics);
#endif

	KStateNode* pNode;
	pNode = (KStateNode *)m_StateSkillList.GetHead();
	while(pNode)
	{
		KStateNode* pTempNode = pNode;
		pNode = (KStateNode *)pNode->GetNext();

		if (pTempNode->m_LeftTime == -1)	// 被动技能
			continue;

		if (pTempNode->m_LeftTime == 0)
		{
			int i;
			for (i = 0; i < MAX_SKILL_STATE; i++)
			{
				if (pTempNode->m_State[i].nAttribType)
					ModifyAttrib(m_Index, &pTempNode->m_State[i]);
			}
			_ASSERT(pTempNode != NULL);
			pTempNode->Remove();
			delete pTempNode;
#ifdef _SERVER
			UpdateNpcStateInfo();
			BroadCastState();
#endif
			pTempNode = NULL;
			continue;
		}
		else
			pTempNode->m_LeftTime --;
	}
	return nRet;

}

void KNpc::DoDeath(int nMode/* = 0*/)
{
//	_ASSERT(m_Doing != do_death);
	// do_death == 10
	//g_DebugLog("[DEATH] m_Doing: %d", m_Doing);
	_ASSERT(m_RegionIndex >= 0);
	if (m_RegionIndex < 0)
		return;

	if (m_Doing == do_death)
		return;

	if (IsPlayer() && !m_FightMode)	// 城镇内不会死亡
	{
		m_CurrentLife = 1;
		return;
	}

#ifndef _SERVER
	if (this->m_Kind == kind_normal)
		this->SetBlood(this->m_CurrentLife);
#endif

#ifdef _SERVER
	ResetPlayerMovement();
#endif
	m_Doing = do_death;
	m_ProcessAI	= 0;
	m_ProcessState = 0;
#ifdef _SERVER
	m_SkillList.ResetAuraSkillExp();
#endif

	m_Frames.nTotalFrame = m_DeathFrame;
	m_Frames.nCurrentFrame = 0;
	
	m_Height = 0;

#ifdef _SERVER
	int nPlayer = 0;
	// 杀死玩家不得经验
	if (this->m_Kind != kind_player)
	{
		nPlayer = m_cDeathCalcExp.CalcExp();
	}

	if (m_Kind == kind_normal && nPlayer > 0 && nPlayer < MAX_PLAYER &&
		Player[nPlayer].m_nIndex > 0 && Player[nPlayer].m_nIndex < MAX_NPC &&
		NpcSet.GetRelation(Player[nPlayer].m_nIndex, m_Index) == relation_enemy)
	{
		Npc[Player[nPlayer].m_nIndex].m_SkillList.AddSummonKillSkillExp();
		Player[nPlayer].CallPetEvent("PetOnKill", m_Index, 0);
		// 可选击杀奖励单独提交，失败不撤销已取得的修炼进度。
		Player[nPlayer].CallPetEvent("PetOnKillRewards", m_Index, 0);
	}
	if (IsPlayer() && m_nPlayerIdx > 0 && m_nPlayerIdx < MAX_PLAYER)
		Player[m_nPlayerIdx].m_bPetStateDirty = TRUE;
	int nOldExp = IsPlayer() ? Player[m_nPlayerIdx].m_nExp : 0;
	//丢物品
	if (m_Kind != kind_summon)
		DeathPunish(nMode, nPlayer);

	GAME_NPC_DEATH_SYNC	NetCommand;
	memset(&NetCommand, 0, sizeof(NetCommand));
	NetCommand.ProtocolType = (BYTE)s2c_npcdeath;
	NetCommand.ID = m_dwID;

	if (IsPlayer())
		NpcSet.RemoveOwnedSummon(m_Index);

	// Wire death kind is player=1 / monster=0, not the internal punishment mode.
	NetCommand.DeathKind = IsPlayer() ? 1 : 0;
	if (IsPlayer())
	{
		int nExpLoss = nOldExp - Player[m_nPlayerIdx].m_nExp;
		NetCommand.DeathExpLoss = nExpLoss > 0 ? nExpLoss : 0;
		// Official player death uses 1 at +14; the field meaning remains unknown.
		NetCommand.unknown_2 = 1;
	}
	static DWORD dwNextDeathToken = 0;
	if (++dwNextDeathToken == 0)
		++dwNextDeathToken;
	NetCommand.DeathSyncToken = dwNextDeathToken;
	int nMpsX, nMpsY;
	GetMpsPos(&nMpsX, &nMpsY);
	NetCommand.MapX = (WORD)nMpsX;
	NetCommand.MapY = (WORD)nMpsY;
	NetCommand.MapHigh = (BYTE)(((nMpsX >> 16) & 15) | ((nMpsY >> 12) & 240));
	NetCommand.OffX = (WORD)m_OffX;
	NetCommand.OffY = (WORD)m_OffY;

	POINT	POff[8] = 
	{
		{0, 32},
		{-16, 32},
		{-16, 0},
		{-16, -32},
		{0, -32},
		{16, -32},
		{16, 0},
		{16, 32},
	};

	int nMaxCount = MAX_BROADCAST_COUNT;
	CURREGION.BroadCast(&NetCommand, sizeof(NetCommand), nMaxCount, m_MapX, m_MapY);
	int i;
	for (i = 0; i < 8; i++)
	{
		if (CONREGIONIDX(i) == -1)
			continue;
		CONREGION(i).BroadCast(&NetCommand, sizeof(NetCommand), nMaxCount, m_MapX - POff[i].x, m_MapY - POff[i].y);
	}
#endif
#ifndef _SERVER
	m_ClientDoing = cdo_death;
	if (Npc[Player[CLIENT_PLAYER_INDEX].m_nIndex].m_nPeopleIdx == m_Index)
	{
		Npc[Player[CLIENT_PLAYER_INDEX].m_nIndex].m_nPeopleIdx = 0;
	}
	this->m_cGold.ClientClearState();
#endif
	if (IsPlayer())
	{
		//离队	Not Finish
	}
}

void KNpc::OnDeath()
{
	if (WaitForFrame())
	{
		g_DebugLog("[DEATH] WaitForFrame TRUE");
		m_Frames.nCurrentFrame = m_Frames.nTotalFrame - 1;		// 保证不会有重回第一帧的情况
#ifndef _SERVER
		int		nTempX, nTempY;
		KObjItemInfo	sInfo;

		SubWorld[m_SubWorldIndex].Map2Mps(m_RegionIndex, m_MapX, m_MapY, m_OffX, m_OffY, &nTempX, &nTempY);
		sInfo.m_nItemID = 0;
		sInfo.m_nItemWidth = 0;
		sInfo.m_nItemHeight = 0;
		sInfo.m_nMoneyNum = 0;
		sInfo.m_nColorID = 0;
		sInfo.m_nMovieFlag = 0;
		sInfo.m_nSoundFlag = 0;
		sInfo.m_szName[0] = 0;
		ObjSet.ClientAdd(0, m_CorpseSettingIdx, 0, m_Dir, 0, nTempX, nTempY, sInfo);
		m_ProcessAI = 1;
#else
		//如果当间死者为主角，则看有没有死亡脚本，有则运行。
		if (IsPlayer())
		{
			
			if (Player[m_nPlayerIdx].m_dwDeathScriptId)
			{
				char szNpcIndex[30];
				sprintf(szNpcIndex, "%d", m_nLastDamageIdx);
				Player[m_nPlayerIdx].ExecuteScript(Player[m_nPlayerIdx].m_dwDeathScriptId, "OnDeath", szNpcIndex);
			}
		}
		//如果死者是Npc，而打死他的是主角，并有死亡脚本则运行脚本
		else if (m_nLastDamageIdx > 0 && m_nLastDamageIdx < MAX_NPC && Npc[m_nLastDamageIdx].IsPlayer())
		{
			int nIdx = Npc[m_nLastDamageIdx].m_nPlayerIdx;
			if (nIdx)
			{
				if (m_szDeathScript[0])
					g_CallNpcDeathScript(nIdx, m_Index, m_szDeathScript);
				else if (ActionScript[0])
					Player[nIdx].ExecuteScript(ActionScript, "OnDeath", m_Index);
			}
		}

		if (!IsPlayer())
			this->m_cGold.RecoverBackData();
#endif

		// 重生点

#ifdef _SERVER
		if (m_dwScriptSpawnEnd)
		{
			NpcSet.RemoveScriptSpawn(m_Index);
			return;
		}
		if (m_Kind == kind_summon)
		{
			NpcSet.RemoveSummon(m_Index);
			return;
		}
#endif
		if (m_Kind != kind_partner)//战斗Npc时
		{
			DoRevive();
#ifdef _SERVER
			// Current clients open the dialog on F0/0A, separately from 5C.
			// Send only after natural death animation completion, not ExecuteRevive().
			if (IsPlayer() && m_CurrentLife <= 0 && m_Doing == do_revive && g_pServer)
			{
				Player[m_nPlayerIdx].SendReviveDialog();
			}
#else
			// 客户端把NPC删除
			if (m_Kind != kind_player)
			{
				SubWorld[0].m_WorldMessage.Send(GWM_NPC_DEL, m_Index);
				return;
			}
#endif		
		}
		else	// 同伴类？以后再说吧
		{
			// 以后再说Not Finish
		}
	}
	else
	{
		g_DebugLog("[DEATH] WaitForFrame FALSE");
	}
}

void KNpc::DoDefense()
{
	m_ProcessAI = 0;
}

void KNpc::OnDefense()
{
}

void KNpc::DoIdle()
{
	if (m_Doing == do_idle)
		return;
	m_Doing = do_idle;
}

void KNpc::OnIdle()
{
}

void KNpc::DoHurt(int nHurtFrames, int nX, int nY)
{
	_ASSERT(m_RegionIndex >= 0);
#ifndef _SERVER
	m_DataRes.SetBlur(FALSE);
#endif
	if (m_RegionIndex < 0)
		return;
	if (m_Doing == do_hurt || m_Doing == do_death)
		return;

	// 受击回复速度已经达到100%了，不做受伤动作
#ifdef _SERVER
	if (m_CurrentHitRecover >= 100)
		return;
#define	MIN_HURT_PERCENT	50	
	if (!g_RandPercent(MIN_HURT_PERCENT + m_CurrentHitRecover * (100 - MIN_HURT_PERCENT) / 100))
	{
		return;
	}
#endif
#ifdef _SERVER
	if (m_Doing == do_attack || m_Doing == do_magic || m_Doing == do_skill)
		TraceCombat(6, m_ActiveSkillID, m_DesX == -1 ? m_DesY : 0);
#endif
#ifdef _SERVER
	m_bPlayerMovementActive = FALSE;
#endif
	m_Doing = do_hurt;
	m_ProcessAI	= 0;

#ifdef _SERVER
	m_Frames.nTotalFrame = m_HurtFrame * (100 - m_CurrentHitRecover) / 100;
#else
	m_ClientDoing = cdo_hurt;
	m_Frames.nTotalFrame = nHurtFrames;
	m_nHurtDesX = nX;
	m_nHurtDesY = nY;
	if (m_Height > 0)
	{
		// 临时记录下来做为高度变化，在OnHurt中使用
		m_nHurtHeight = m_Height;
	}
	else
	{
		m_nHurtHeight = 0;
	}
#endif
	if (m_Frames.nTotalFrame == 0)
		m_Frames.nTotalFrame = 1;
	m_Frames.nCurrentFrame = 0;

#ifdef _SERVER	// 向周围9个Region广播发技能
	GAME_NPC_HURT_SYNC NetCommand;
	memset(&NetCommand, 0, sizeof(NetCommand));
	NetCommand.ProtocolType = 0x5B;
	NetCommand.ID = m_dwID;
	NetCommand.HurtFrames = (WORD)m_Frames.nTotalFrame;
	int nMpsX, nMpsY;
	GetMpsPos(&nMpsX, &nMpsY);
	NetCommand.MapX = (WORD)nMpsX;
	NetCommand.MapY = (WORD)nMpsY;
	NetCommand.MapHigh = (BYTE)(((nMpsX >> 16) & 15) | ((nMpsY >> 12) & 240));
	NetCommand.OffX = (WORD)m_OffX;
	NetCommand.OffY = (WORD)m_OffY;

	POINT	POff[8] = 
	{
		{0, 32},
		{-16, 32},
		{-16, 0},
		{-16, -32},
		{0, -32},
		{16, -32},
		{16, 0},
		{16, 32},
	};

	int nMaxCount = MAX_BROADCAST_COUNT;
	CURREGION.BroadCast(&NetCommand, sizeof(NetCommand), nMaxCount, m_MapX, m_MapY);
	int i;
	for (i = 0; i < 8; i++)
	{
		if (CONREGIONIDX(i) == -1)
			continue;
		CONREGION(i).BroadCast(&NetCommand, sizeof(NetCommand), nMaxCount, m_MapX - POff[i].x, m_MapY - POff[i].y);
	}
#endif
}

void KNpc::OnHurt()
{
	if (m_RegionIndex < 0)
	{
		g_DebugLog("[error]%s Region Index < 0 when hurt", Name);
		return;
	}
	int nX, nY;
	GetMpsPos(&nX, &nY);
#ifdef _SERVER
	m_Height = 0;
#endif
#ifndef _SERVER
	m_Height = m_nHurtHeight * (m_Frames.nTotalFrame - m_Frames.nCurrentFrame - 1) / m_Frames.nTotalFrame;
	nX = nX + (m_nHurtDesX - nX) * m_Frames.nCurrentFrame / m_Frames.nTotalFrame;
	nY = nY + (m_nHurtDesY - nY) * m_Frames.nCurrentFrame / m_Frames.nTotalFrame;

	int nOldRegion = m_RegionIndex;
	//SetPos(nX, nY);
	CURREGION.DecRef(m_MapX, m_MapY, obj_npc);
	int nRegion, nMapX, nMapY, nOffX, nOffY;
	nRegion = -1;
	nMapX = nMapY = nOffX = nOffY = 0;
	SubWorld[m_SubWorldIndex].Mps2Map(nX, nY, &nRegion, &nMapX, &nMapY, &nOffX, &nOffY);
	if (nRegion == -1)
	{
		SubWorld[0].m_Region[nOldRegion].RemoveNpc(m_Index);
		m_dwRegionID = 0;
	}
	else if (nOldRegion != nRegion)
	{
		m_RegionIndex = nRegion;
		m_MapX = nMapX;
		m_MapY = nMapY;
		m_OffX = nOffX;
		m_OffY = nOffY;
		SubWorld[0].NpcChangeRegion(SubWorld[0].m_Region[nOldRegion].m_RegionID, SubWorld[0].m_Region[m_RegionIndex].m_RegionID, m_Index);
		m_dwRegionID = SubWorld[0].m_Region[m_RegionIndex].m_RegionID;
	}
	if (nRegion >= 0)
		CURREGION.AddRef(m_MapX, m_MapY, obj_npc);
#endif

	if (WaitForFrame())
	{
		g_DebugLog("[DEATH]On Hurt Finished");
		DoStand();
		m_ProcessAI = 1;
	}
}

void KNpc::DoSpecial1()
{
	DoBlurAttack();
}

void KNpc::OnSpecial1()
{
	if (WaitForFrame() &&m_Frames.nTotalFrame != 0)
	{
#ifndef _SERVER
		m_DataRes.SetBlur(FALSE);
#endif
		DoStand();
		m_ProcessAI = 1;	
	}
	else if (IsReachFrame(ATTACKACTION_EFFECT_PERCENT))
	{
		KSkill * pSkill = (KSkill*)GetActiveSkill();
		if (pSkill)
		{
			int nChildSkill = pSkill->GetChildSkillId();
			int nChildSkillLevel = pSkill->m_ulLevel;
			
			if (nChildSkill > 0)
			{
				KSkill * pChildSkill = (KSkill*)g_SkillManager.GetSkill(nChildSkill, nChildSkillLevel);
				if (pChildSkill)
				{
					pChildSkill->Cast(m_Index, m_SkillParam1, m_SkillParam2);
				}
			}
		}

		if (m_Frames.nTotalFrame == 0)
		{
			m_ProcessAI = 1;
		}
	}
}

void KNpc::DoSpecial2()
{
}

void KNpc::OnSpecial2()
{

	if (WaitForFrame() &&m_Frames.nTotalFrame != 0)
	{
#ifndef _SERVER
		m_DataRes.SetBlur(FALSE);
#endif
		DoStand();
		m_ProcessAI = 1;	
	}
	else if (IsReachFrame(ATTACKACTION_EFFECT_PERCENT))
	{
		ISkill * pSkill = GetActiveSkill();
		eSkillStyle eStyle = (eSkillStyle)pSkill->GetSkillStyle();
		switch(eStyle)
		{
		case SKILL_SS_Thief:
			{
				( (KThiefSkill*)pSkill )->OnSkill(this);
			}
			break;
		} 
		
		if (m_Frames.nTotalFrame == 0)
		{
			m_ProcessAI = 1;
		}
	}
	
}

void KNpc::DoSpecial3()
{
}

void KNpc::OnSpecial3()
{
}

void KNpc::DoSpecial4()
{
}

void KNpc::OnSpecial4()
{
}

void KNpc::DoStand()
{
	m_Frames.nTotalFrame = m_StandFrame;
	if (m_Doing == do_stand)
	{
		return;
	}
	else
	{
#ifdef _SERVER
		BOOL bStopMovement = !IsPlayer() && (m_Doing == do_walk || m_Doing == do_run);
#endif
		m_Doing = do_stand;
		m_Frames.nCurrentFrame = 0;
		GetMpsPos(&m_DesX, &m_DesY);
#ifdef _SERVER
		// End the remote predictor at our real endpoint, including fixed-point offsets.
		// Compact status alone may be ignored by the client's prediction mode.
		if (bStopMovement)
			SyncMovement((BYTE)s2c_npcwalk);
#endif
#ifndef _SERVER
		if (m_FightMode)
			m_ClientDoing = cdo_fightstand;
		else if (g_Random(6) != 1)
		{
			m_ClientDoing = cdo_stand;
		}
		else
		{
			m_ClientDoing = cdo_stand1;
		}
		m_DataRes.StopSound();
#endif
	}
}


void KNpc::OnStand()
{
	if (WaitForFrame())
	{
#ifndef _SERVER
		if (m_FightMode)
		{
			m_ClientDoing = cdo_fightstand;
		}
		else if (g_Random(6) != 1)
		{
			m_ClientDoing = cdo_stand;
		}
		else
		{
			m_ClientDoing = cdo_stand1;
		}
#endif
	}
}

void KNpc::DoRevive()
{
	if (m_RegionIndex < 0)
	{
		g_DebugLog("[error]%s Region Index < 0 when dorevive", Name);
		return;
	}
	if (m_Doing == do_revive)
	{
		return;
	}
	else
	{
		m_Doing = do_revive;
		m_ProcessAI = 0;
		m_ProcessState = 0;
	
		ClearStateSkillEffect();
		ClearNormalState();

#ifdef _SERVER
		if (IsPlayer())
			return;
		m_Frames.nTotalFrame = m_ReviveFrame;
		SubWorld[m_SubWorldIndex].m_Region[m_RegionIndex].DecRef(m_MapX, m_MapY, obj_npc);
		SubWorld[m_SubWorldIndex].NpcChangeRegion(m_RegionIndex, VOID_REGION, m_Index);	// spe 03/06/28
		m_Frames.nCurrentFrame = 0;
#else
		// 客户端
		if (IsPlayer())
		{
			KSystemMessage Msg;

			Msg.byConfirmType = SMCT_UI_RENASCENCE;
			Msg.byParamSize = 0;
			Msg.byPriority = 255;
			Msg.eType = SMT_PLAYER;
			sprintf(Msg.szMessage, MSG_NPC_DEATH, Name);
			CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&Msg, NULL);
		}
		m_Frames.nTotalFrame = m_DeathFrame;
		m_ClientDoing = cdo_death;
#endif
	}
}

void KNpc::OnRevive()
{
#ifdef _SERVER
	if (!IsPlayer() && WaitForFrame())
	{
		Revive();
	}
#else	// 客户端
	m_Frames.nCurrentFrame = m_Frames.nTotalFrame - 1;
#endif
}

void KNpc::DoRun()
{
#ifdef _SERVER
	if (m_CurrentAdditionalAttrib[288] > 0 && !m_CurrentAdditionalAttrib[317])
	{
		DoStand();
		m_ProcessAI = 1;
		return;
	}
#endif
	_ASSERT(m_RegionIndex >= 0);

	if (m_CurrentRunSpeed)
		m_Frames.nTotalFrame = (m_RunFrame * m_RunSpeed) / m_CurrentRunSpeed;
	else
		m_Frames.nTotalFrame = m_RunFrame;

#ifndef _SERVER
	if (m_FightMode)
	{
		m_ClientDoing = cdo_fightrun;
	}
	else
	{
		m_ClientDoing = cdo_run;
	}
#endif

	if (IsPlayer())
	{
/*		if (!Cost(attrib_stamina, m_CurrentStaminaLoss))
		{
			DoWalk();
			return;
		}*/
	}

#ifdef _SERVER

	SyncMovement((BYTE)s2c_npcrun);
#endif

	if (m_Doing == do_run)
	{
		return;
	}
	m_Doing = do_run;

	m_Frames.nCurrentFrame = 0;
}

void KNpc::OnRun()
{
#ifdef _SERVER
	if (m_CurrentAdditionalAttrib[288] > 0 && !m_CurrentAdditionalAttrib[317])
	{
		DoStand();
		m_ProcessAI = 1;
		return;
	}
#endif
	WaitForFrame();
	ServeMove(m_CurrentRunSpeed);
}

void KNpc::DoSit()
{
	_ASSERT(m_RegionIndex >= 0);

	if (m_Doing == do_sit)
	{
//		DoStand();
		return;
	}
	
	m_Doing = do_sit;
#ifdef _SERVER	// 向周围9个Region广播发技能
	NPC_SIT_SYNC	NetCommand;
	NetCommand.ProtocolType = (BYTE)s2c_npcsit;
	NetCommand.ID = m_dwID;
		
	POINT	POff[8] = 
	{
		{0, 32},
		{-16, 32},
		{-16, 0},
		{-16, -32},
		{0, -32},
		{16, -32},
		{16, 0},
		{16, 32},
	};

	int nMaxCount = MAX_BROADCAST_COUNT;
	CURREGION.BroadCast(&NetCommand, sizeof(NetCommand), nMaxCount, m_MapX, m_MapY);
	int i;
	for (i = 0; i < 8; i++)
	{
		if (CONREGIONIDX(i) == -1)
			continue;
		CONREGION(i).BroadCast(&NetCommand, sizeof(NetCommand), nMaxCount, m_MapX - POff[i].x, m_MapY - POff[i].y);
	}
#endif

#ifndef _SERVER
		m_ClientDoing = cdo_sit;
#endif

	m_Frames.nTotalFrame = m_SitFrame;
	m_Frames.nCurrentFrame = 0;
}

void KNpc::OnSit()
{
	// 体力换内力（没有设定）
	if (WaitForFrame())
	{
		m_Frames.nCurrentFrame = m_Frames.nTotalFrame - 1;
	}
}

void KNpc::DoSkill(int nX, int nY)
{
	_ASSERT(m_RegionIndex >= 0);

	if (m_Doing == do_skill)
		return;
	
	// 非战斗状态不能发技能
	if (IsPlayer())
	{
		if (!m_FightMode
#ifdef _SERVER
			|| (GetMorphType() >= 0 && !m_bMorphCanCast)
#endif
			)
			return;
	}


	ISkill * pSkill = GetActiveSkill();
	if(pSkill)
	{
		eSkillStyle eStyle = (eSkillStyle)pSkill->GetSkillStyle();

		if (!m_SkillList.CanCast(m_ActiveSkillID, SubWorld[m_SubWorldIndex].m_dwCurrentTime))
		{
#ifdef _SERVER
			TraceCombat(7, m_ActiveSkillID, nX == -1 ? nY : 0);
			if (m_SkillList.GetPlayerSkillCooldownFrames(m_ActiveSkillID))
				m_SkillList.SyncPlayerSkillCooldowns(m_ActiveSkillID);
#endif
			return;
		}
		if (pSkill->CanCastSkill(m_Index, nX, nY)
			&& 
			( m_Kind != kind_player 
			|| Cost(pSkill->GetSkillCostType(), pSkill->GetSkillCost(this))
			)
			)
		{
#ifdef _SERVER
			TraceCombat(4, m_ActiveSkillID, nX == -1 ? nY : 0);
			// Non-player skills retain their existing effect-frame timing.
			if (!IsPlayer() && ((KSkill*)pSkill)->GetDelayPerCast(m_Index) > 0)
				m_SkillList.SetNextCastTime(m_ActiveSkillID,
					SubWorld[m_SubWorldIndex].m_dwCurrentTime + ((KSkill*)pSkill)->GetDelayPerCast(m_Index), FALSE);
			if (IsPlayer() && m_nPlayerIdx > 0)
				Player[m_nPlayerIdx].m_ItemList.Abrade(enumAbradeAttack);
#endif
		/*------------------------------------------------------------------------------------
		发技能时，当需指定目标对象时，传至Skill.Cast的两个参数第一个参数为-1,第二个为Npc index
		在S2C时，第二个参数必须由Server的NpcIndex转为NpcdwID参出去。
		在C收到该指令时，将NpcdwID转为本机的NpcIndex
			-------------------------------------------------------------------------------------*/
#ifdef _SERVER	// 向周围9个Region广播发技能
			GAME_SKILL_CAST_SYNC	NetCommand;
			memset(&NetCommand, 0, sizeof(NetCommand));
			
			NetCommand.ProtocolType = (BYTE)s2c_skillcast;
			NetCommand.ID = m_dwID;
			int nMpsX, nMpsY;
			GetMpsPos(&nMpsX, &nMpsY);
			NetCommand.MapX = (WORD)nMpsX;
			NetCommand.MapY = (WORD)nMpsY;
			NetCommand.MapHigh = (BYTE)(((nMpsX >> 16) & 15) | ((nMpsY >> 12) & 240));
			NetCommand.OffX = (WORD)m_OffX;
			NetCommand.OffY = (WORD)m_OffY;
			NetCommand.nSkillID = m_ActiveSkillID;
			NetCommand.nSkillLevel = m_SkillList.GetCurrentLevel(m_ActiveSkillID);
			
			if (nY <= 0 ) 
			{
				DoStand();
				return;
			}
			
			NetCommand.nMpsX = nX;
			if (nX == -1) //m_nDesX == -1 means attack someone whose id is DesY , and if m_nDesX == -2 means attack at somedir
			{
				NetCommand.nMpsY = Npc[nY].m_dwID;
				if (0 == NetCommand.nMpsY || Npc[nY].m_SubWorldIndex != m_SubWorldIndex)
					return;
			}
			else
			{
				NetCommand.nMpsY = nY;
			}

			if (nX == -1 && ((KSkill*)pSkill)->IsTargetEnemy())
			{
				NpcSet.NotifySummonOwnerAttack(m_Index, nY, TRUE);
			}

			m_SkillParam1 = nX;
			m_SkillParam2 = nY;
			m_DesX = nX;
			m_DesY = nY;
			
			POINT	POff[8] = 
			{
				{0, 32},
				{-16, 32},
				{-16, 0},
				{-16, -32},
				{0, -32},
				{16, -32},
				{16, 0},
				{16, 32},
			};
			int nMaxCount = MAX_BROADCAST_COUNT;
			CURREGION.BroadCast(&NetCommand, sizeof(NetCommand), nMaxCount, m_MapX, m_MapY);
			int i;
			for (i = 0; i < 8; i++)
			{
				if (CONREGIONIDX(i) == -1)
					continue;
				CONREGION(i).BroadCast(&NetCommand, sizeof(NetCommand), nMaxCount, m_MapX - POff[i].x, m_MapY - POff[i].y);
			}

#endif
			if (eStyle == SKILL_SS_Missles 
				|| eStyle == SKILL_SS_Attack
				|| eStyle == SKILL_SS_Melee 
				|| eStyle == SKILL_SS_InitiativeNpcState 
				|| eStyle == SKILL_SS_PassivityNpcState
				|| eStyle == SKILL_SS_Summon)
			{
				DoOrdinSkill((KSkill *) pSkill, nX, nY);
#ifdef _SERVER
				if (IsPlayer() && ((KSkill*)pSkill)->GetDelayPerCast(m_Index) > 0)
				{
					// ProcStatus advances the first action frame in this same activation.
					// Match the client's effect-frame endpoint: now - current + total + delay.
					// Do not count the already scheduled first tick a second time.
					int nActionFrames = max(0, m_Frames.nTotalFrame - m_Frames.nCurrentFrame - 1);
					m_SkillList.SetNextCastTime(m_ActiveSkillID,
						SubWorld[m_SubWorldIndex].m_dwCurrentTime + nActionFrames +
						((KSkill*)pSkill)->GetDelayPerCast(m_Index));
				}
#endif
			}
			else
			{
				switch(eStyle)
				{
				case SKILL_SS_Thief:
					{
						((KThiefSkill*)pSkill)->DoSkill(this, nX, nY);

					}break;
				default:
					return;
				}
			}


		}	
		else
		{
#ifdef _SERVER
			TraceCombat(3, m_ActiveSkillID, nX == -1 ? nY : 0);
#endif
			m_nPeopleIdx = 0;
			m_nObjectIdx = 0;
			DoStand();
#ifdef _SERVER
			SyncSkillRangeFailure(pSkill, nX, nY);
#endif
		}
	}
	else
	{
		_ASSERT(pSkill);
	}
} 

int KNpc::DoOrdinSkill(KSkill * pSkill, int nX, int nY)
{
	_ASSERT(pSkill);

#ifndef _SERVER		
	m_DataRes.StopSound();
	int x, y, tx, ty;
	SubWorld[m_SubWorldIndex].Map2Mps(m_RegionIndex, m_MapX, m_MapY, m_OffX, m_OffY, &x, &y);
	
	if (nY < 0)
		return 0;
	
	if (nX < 0)
	{
		if (nX != -1) 
			return 0;
		
		if (nY >= MAX_NPC || Npc[nY].m_dwID == 0 || Npc[nY].m_SubWorldIndex != m_SubWorldIndex)
			return 0;
		Npc[nY].GetMpsPos(&tx, &ty);
	}
	else
	{
		tx = nX;
		ty = nY;
	}
	
	m_SkillParam1 = nX;
	m_SkillParam2 = nY;
	m_DesX = nX;
	m_DesY = nY;
	
	m_Dir = g_GetDirIndex(x, y, tx, ty);
	if (pSkill->GetPreCastEffectFile()[0])
		m_DataRes.SetSpecialSpr((char *)pSkill->GetPreCastEffectFile());
	
	if (IsPlayer())
		pSkill->PlayPreCastSound(m_nSex,x, y);
	
	if (pSkill->IsNeedShadow())		
		m_DataRes.SetBlur(TRUE);
	else
		m_DataRes.SetBlur(FALSE);
#endif
	
	CLIENTACTION ClientDoing = pSkill->GetActionType();
	
#ifndef _SERVER
	if (ClientDoing >= cdo_count) 
		m_ClientDoing = cdo_magic;
	else if (ClientDoing != cdo_none)
		m_ClientDoing = ClientDoing;
#endif
	if (pSkill->GetSkillStyle() == SKILL_SS_Melee)
	{
		if (CastMeleeSkill(pSkill) == FALSE)
		{
			m_nPeopleIdx = 0;
			m_nObjectIdx = 0;
			m_ProcessAI = 1;
			DoStand();
			
			return 1 ;
		}
	}
	//物理技能的技能释放时间与普通技能不同，一个是AttackFrame,一个是CastFrame
	else if (pSkill->IsPhysical())
	{
		if (ClientDoing == cdo_none) 
			m_Frames.nTotalFrame = 0;
		else
			m_Frames.nTotalFrame = max(1, m_AttackFrame * 100 / max(10, 100 + m_CurrentAttackSpeed));
		
#ifndef _SERVER
		if (g_Random(3))
			m_ClientDoing = cdo_attack;
		else 
			m_ClientDoing = cdo_attack1;
#endif
		m_Doing = do_attack;
	}
	else
	{
		if (ClientDoing == cdo_none) 
			m_Frames.nTotalFrame = 0;
		else
			m_Frames.nTotalFrame = max(1, m_CastFrame * 100 / max(10, 100 + m_CurrentCastSpeed));
		m_Doing  = do_magic;
	}
	
	m_ProcessAI = 0;
	m_Frames.nCurrentFrame = 0;	
	return 1;
}



void KNpc::DoAttack()
{
	if (m_Doing == do_attack)
		return;

#ifndef _SERVER
	if (g_Random(2) == 1)
	{
		m_ClientDoing = cdo_attack;
	}
	else
	{
		m_ClientDoing = cdo_attack1;
	}
#endif

	m_ProcessAI = 0;
	m_Frames.nTotalFrame = max(1, m_AttackFrame * 100 / max(10, 100 + m_CurrentAttackSpeed));
	m_Frames.nCurrentFrame = 0;
	m_Doing = do_attack;
}


BOOL	KNpc::CastMeleeSkill(KSkill * pSkill)
{
	BOOL bSuceess = FALSE;
	_ASSERT(pSkill);
	
	switch(pSkill->GetMeleeType())
	{
	case Melee_AttackWithBlur:
		{
			bSuceess = DoBlurAttack();
		}break;
	case Melee_Jump:
		{
			if (NewJump(m_DesX, m_DesY))
			{
				DoJump();
				bSuceess = TRUE;
			}
			
		}break;
	case Melee_JumpAndAttack:
		{
			if (m_DesX < 0 && m_DesY > 0) 
			{
				int x, y;
				SubWorld[m_SubWorldIndex].Map2Mps
					(
					Npc[m_DesY].m_RegionIndex,
					Npc[m_DesY].m_MapX, 
					Npc[m_DesY].m_MapY, 
					Npc[m_DesY].m_OffX, 
					Npc[m_DesY].m_OffY, 
					&x,
					&y
					);
				
				m_DesX = x + 1;
				m_DesY = y;
			}

			if (NewJump(m_DesX, m_DesY))
			{
				DoJumpAttack();
				bSuceess = TRUE;
			}

		}break;
	case Melee_RunAndAttack:
		{
			bSuceess = DoRunAttack();

		}break;
	case Melee_ManyAttack:
		{
			bSuceess = DoManyAttack();
		}break;
	default:
		m_ProcessAI = 1;
		break;
	}
	return bSuceess;

}

BOOL KNpc::DoBlurAttack()// DoSpecail1
{
	if (m_Doing == do_special1)
		return FALSE;
	
	KSkill * pSkill = (KSkill*) GetActiveSkill();
	if (!pSkill) 
        return FALSE;
	
	_ASSERT(pSkill->GetSkillStyle() == SKILL_SS_Melee);

#ifndef _SERVER
		m_ClientDoing = pSkill->GetActionType();
		m_DataRes.SetBlur(TRUE);
#endif

	m_Frames.nTotalFrame = max(1, m_AttackFrame * 100 / max(10, 100 + m_CurrentAttackSpeed));
	m_Frames.nCurrentFrame = 0;
	m_Doing = do_special1;
	return TRUE;
}

void KNpc::DoMagic()
{
	if (m_Doing == do_magic)
		return;

	m_ProcessAI = 0;
#ifndef _SERVER
	m_ClientDoing = cdo_magic;
#endif
	m_Frames.nTotalFrame = max(1, m_CastFrame * 100 / max(10, 100 + m_CurrentCastSpeed));
	m_Frames.nCurrentFrame = 0;
	m_Doing = do_magic;
}

void KNpc::OnSkill()
{
	KSkill * pSkill = NULL;
	if (WaitForFrame() &&m_Frames.nTotalFrame != 0)
	{
		DoStand();
		m_ProcessAI = 1;	
	}
	else if (IsReachFrame(ATTACKACTION_EFFECT_PERCENT))
	{
#ifndef _SERVER
		m_DataRes.SetBlur(FALSE);
#endif

		if (m_DesX == -1) 
		{
			if (m_DesY <= 0) 
				goto Label_ProcessAI;
			
			//此时该角色已经无效时
			if (Npc[m_DesY].m_RegionIndex < 0) 
				goto Label_ProcessAI;
		}
		
		
		pSkill =(KSkill*) GetActiveSkill();
		if (pSkill)
		{
#ifdef _SERVER
			TraceCombat(5, m_ActiveSkillID, m_DesX == -1 ? m_DesY : 0);
#endif
			pSkill->Cast(m_Index, m_DesX, m_DesY);
#ifdef _SERVER
			// The player endpoint was reserved with the complete action duration.
			// Re-sending it here races the client's own effect-frame update.
			if (!IsPlayer() || pSkill->GetDelayPerCast(m_Index) <= 0)
#endif
				m_SkillList.SetNextCastTime(m_ActiveSkillID, SubWorld[m_SubWorldIndex].m_dwCurrentTime + pSkill->GetDelayPerCast(m_Index));
		}
		
Label_ProcessAI:
		if (m_Frames.nTotalFrame == 0)
		{
			m_ProcessAI = 1;
		}
	}
	
}

void KNpc::JumpTo(int nMpsX, int nMpsY)
{
	if (NewJump(nMpsX, nMpsY))
		DoJump();
	else
	{
		RunTo(nMpsX, nMpsY);
	}
}

void KNpc::RunTo(int nMpsX, int nMpsY)
{
	if (NewPath(nMpsX, nMpsY))
		DoRun();
}

void KNpc::Goto(int nMpsX, int nMpsY)
{
	if (NewPath(nMpsX, nMpsY))
		DoWalk();
}

#ifdef _SERVER
void KNpc::SyncMovement(BYTE bProtocol)
{
	if (!m_Index || m_SubWorldIndex < 0 || m_RegionIndex < 0)
		return;
	GAME_NPC_MOVE_SYNC NetCommand;
	memset(&NetCommand, 0, sizeof(NetCommand));
	NetCommand.ProtocolType = bProtocol;
	NetCommand.ID = m_dwID;
	int nMpsX, nMpsY;
	GetMpsPos(&nMpsX, &nMpsY);
	NetCommand.MapX = (WORD)nMpsX;
	NetCommand.MapY = (WORD)nMpsY;
	NetCommand.MapHigh = (BYTE)(((nMpsX >> 16) & 15) | ((nMpsY >> 12) & 240));
	NetCommand.OffX = (WORD)m_OffX;
	NetCommand.OffY = (WORD)m_OffY;
	NetCommand.TargetX = (WORD)m_DesX;
	NetCommand.TargetY = (WORD)m_DesY;
	NetCommand.TargetHigh = (BYTE)(((m_DesX >> 16) & 15) | ((m_DesY >> 12) & 240));

	POINT	POff[8] = 
	{
		{0, 32},
		{-16, 32},
		{-16, 0},
		{-16, -32},
		{0, -32},
		{16, -32},
		{16, 0},
		{16, 32},
	};
	int nMaxCount = MAX_BROADCAST_COUNT;
	CURREGION.BroadCast(&NetCommand, sizeof(NetCommand), nMaxCount, m_MapX, m_MapY);
	int i;
	for (i = 0; i < 8; i++)
	{
		if (CONREGIONIDX(i) == -1)
			continue;
		CONREGION(i).BroadCast(&NetCommand, sizeof(NetCommand), nMaxCount, m_MapX - POff[i].x, m_MapY - POff[i].y);
	}
}
#endif

void KNpc::DoWalk()
{
#ifdef _SERVER
	if (m_CurrentAdditionalAttrib[288] > 0 && !m_CurrentAdditionalAttrib[317])
	{
		DoStand();
		m_ProcessAI = 1;
		return;
	}
#endif
	_ASSERT(m_RegionIndex >= 0);

	if (m_CurrentWalkSpeed)
		m_Frames.nTotalFrame = (m_WalkFrame * m_WalkSpeed) / m_CurrentWalkSpeed + 1;
	else
		m_Frames.nTotalFrame = m_WalkFrame;

#ifdef _SERVER		// Server端的代码
	SyncMovement((BYTE)s2c_npcwalk);
#endif

	if (m_Doing == do_walk)
	{
		return;
	}
	m_Doing = do_walk;
	m_Frames.nCurrentFrame = 0;

#ifndef _SERVER
	if (m_FightMode)
	{
		m_ClientDoing = cdo_fightwalk;
	}
	else
	{
		m_ClientDoing = cdo_walk;
	}
#endif
	
}

void KNpc::DoPlayerTalk(char * szTalk)
{
#ifdef _SERVER
	_ASSERT(m_RegionIndex >= 0);
	int nTalkLen = strlen(szTalk);
	if (!nTalkLen) return;
	BYTE * pNetCommand = new  BYTE[nTalkLen + 6 + 1];
	pNetCommand[0] = (BYTE)s2c_playertalk;
	*(DWORD *)(pNetCommand + 1) = m_dwID;
	pNetCommand[5] = nTalkLen;
	strcpy((char*)(pNetCommand + 6), szTalk);
	pNetCommand[nTalkLen + 6 ] = '\0';

	POINT	POff[8] = 
	{
		{0, 32},
		{-16, 32},
		{-16, 0},
		{-16, -32},
		{0, -32},
		{16, -32},
		{16, 0},
		{16, 32},
	};
	int nMaxCount = MAX_BROADCAST_COUNT;
	CURREGION.BroadCast(pNetCommand, nTalkLen + 6 + 1, nMaxCount, m_MapX, m_MapY);
	int i;
	for (i = 0; i < 8; i++)
	{
		if (CONREGIONIDX(i) == -1)
			continue;
		CONREGION(i).BroadCast(pNetCommand, nTalkLen + 6 + 1, nMaxCount, m_MapX - POff[i].x, m_MapY - POff[i].y);
	}
	if (pNetCommand)
	{
		delete [] pNetCommand;
	}
#endif

}

void KNpc::OnPlayerTalk()
{

}

void KNpc::OnWalk()
{
#ifdef _SERVER
	if (m_CurrentAdditionalAttrib[288] > 0 && !m_CurrentAdditionalAttrib[317])
	{
		DoStand();
		m_ProcessAI = 1;
		return;
	}
#endif
#ifndef	_SERVER
	// 处理客户端的动画换帧等……
#endif
	WaitForFrame();
	ServeMove(m_CurrentWalkSpeed);
}

int	KNpc::GetSkillLevel(int nSkillId)
{
	int nIndex = m_SkillList.FindSame(nSkillId);
	if (nIndex)
	{
		return m_SkillList.m_Skills[nIndex].SkillLevel;
	}
	else
	{
		return 0;
	}
}

void KNpc::ModifyAttrib(int nAttacker, void* pData)
{
	if (pData != NULL)
		g_NpcAttribModify.ModifyAttrib(this, pData);
}

#ifdef _SERVER
int KNpc::GetSyncLifeRatio() const
{
	if (m_CurrentLifeMax <= 0 || m_CurrentLife >= m_CurrentLifeMax)
		return 0;
	// 新版小同步中零表示满血，死亡前的零生命使用最小非零比例。
	if (m_CurrentLife <= 0)
		return 1;
	int nRatio = (int)((m_CurrentLife * 2048LL + m_CurrentLifeMax - 1) / m_CurrentLifeMax);
	if (nRatio > 2047)
		nRatio = 2047;
	return nRatio;
}

// 战斗文字只发送给对应攻守双方；周围玩家只接收场景生命同步。
static void SendCombatMessage(int nOwner, const void* pData, int nSize)
{
	if (!g_pServer || nOwner <= 0 || nOwner >= MAX_NPC)
		return;
	int nPlayer = Npc[nOwner].GetPlayerIdx();
	if (nPlayer <= 0 || nPlayer >= MAX_PLAYER || Player[nPlayer].m_nIndex != nOwner ||
		Player[nPlayer].m_nNetConnectIdx < 0)
		return;
	g_pServer->PackDataToClient(Player[nPlayer].m_nNetConnectIdx, pData, nSize);
}

void KNpc::SyncDamage(int nAttacker, int nDamage, BYTE bFlags)
{
	if (m_RegionIndex < 0 || m_SubWorldIndex < 0 || nAttacker <= 0 ||
		nAttacker >= MAX_NPC || !Npc[nAttacker].m_Index)
		return;
	KNpc& Attacker = Npc[nAttacker];
	GAME_DAMAGE_SYNC Sync = {};
	Sync.ProtocolType = 0xEA;
	Sync.DamageFlags = bFlags | (Attacker.m_Kind == kind_summon ? 0x20 : 0);
	Sync.Damage = nDamage;
	Sync.ID = m_dwID;
	Sync.LifeMax = m_CurrentLifeMax;
	int nRatio = GetSyncLifeRatio();
	Sync.PackedLife = (BYTE)(((nRatio >> 3) & 0xE0) | (m_CurrentCamp & 15));
	Sync.LifeRatio = (BYTE)nRatio;
	SendCombatMessage(Attacker.GetCombatOwner(), &Sync, sizeof(Sync));

	GAME_RECEIVE_DAMAGE_SYNC Receive = {};
	Receive.ProtocolType = 0xEB;
	Receive.DamageFlags = bFlags | (m_Kind == kind_summon ? 0x20 : 0);
	Receive.Damage = nDamage;
	Receive.AttackerID = Attacker.m_dwID;
	SendCombatMessage(GetCombatOwner(), &Receive, sizeof(Receive));

	GAME_NPC_NORMAL_SYNC Scene = {};
	Scene.ProtocolType = (BYTE)s2c_syncnpcmin;
	Scene.ID = m_dwID;
	Scene.LifeMax = m_CurrentLifeMax;
	Scene.LifePerCent = (BYTE)nRatio;
	Scene.Camp = Sync.PackedLife;
	Scene.Doing = (BYTE)m_Doing;
	int nMpsX, nMpsY;
	GetMpsPos(&nMpsX, &nMpsY);
	Scene.MapX = nMpsX;
	Scene.MapY = nMpsY;
	SendDataToNearRegion(&Scene, sizeof(Scene));
	if (m_Kind == kind_player)
		Player[m_nPlayerIdx].SendCurNormalSyncData();
}

void KNpc::SyncDodge(int nAttacker)
{
	if (nAttacker <= 0 || nAttacker >= MAX_NPC || !Npc[nAttacker].m_Index)
		return;
	KNpc& Attacker = Npc[nAttacker];
	GAME_DODGE_SYNC Sync = {};
	Sync.ProtocolType = 0xF8;
	Sync.Length = sizeof(Sync) - 1;
	Sync.Subtype = 0x51;
	Sync.Reason = 1;
	Sync.OtherID = m_dwID;
	Sync.Flags = Attacker.m_Kind == kind_summon ? 0x20 : 0;
	SendCombatMessage(Attacker.GetCombatOwner(), &Sync, sizeof(Sync));
	Sync.OtherID = Attacker.m_dwID;
	Sync.Flags = 0x10 | (m_Kind == kind_summon ? 0x20 : 0);
	SendCombatMessage(GetCombatOwner(), &Sync, sizeof(Sync));
}

int KNpc::CalcDamage(int nAttacker, int nMin, int nMax, DAMAGE_TYPE nType, BOOL bIsMelee, BOOL bDoHurt /* TRUE */, BOOL bReturn /* = FALSE */, BOOL bCritical /* = FALSE */)
{
	if (m_Doing == do_death || m_Doing == do_revive || m_RegionIndex < 0 ||
		nAttacker <= 0 || nAttacker >= MAX_NPC || !Npc[nAttacker].m_Index)
		return 0;

	if (nMin + nMax <= 0)
		return 0;

	int	nRes = 0;
	int nDamageRange = nMax - nMin;
	int nDamage = 0;
	if (nDamageRange < 0) 
	{
		nDamage = nMax + g_Random(-nDamageRange);
	}
	else
		nDamage = nMin + g_Random(nMax - nMin);
	KNpc& Attacker = Npc[nAttacker];
	BOOL bMonsterPhysical = Attacker.m_Kind == kind_normal && nType == damage_physics && !bReturn;
	int nSummonReduce = 0;
	if (bCritical)
	{
		int nEnhance = Attacker.m_CurrentAdditionalAttrib[nType == damage_physics ? 284 : 285];
		nSummonReduce = m_CurrentAdditionalAttrib[nType == damage_physics ? 314 : 315];
		nDamage = (int)((__int64)nDamage * max(100, 200 + nEnhance) / 100);
	}

	if (Attacker.m_Kind == kind_summon)
		nSummonReduce += m_CurrentAdditionalAttrib[327];
	if (m_Kind == kind_summon)
	{
		int nOwner = GetCombatOwner();
		if (nOwner)
			nSummonReduce += Npc[nOwner].m_CurrentAdditionalAttrib[341];
	}
	nDamage = (int)((__int64)nDamage * (100 - min(100, max(0, nSummonReduce))) / 100);
	int nFlatReduceId = 0;
	switch (nType)
	{
	case damage_physics: nFlatReduceId = 293; break;
	case damage_fire: nFlatReduceId = 294; break;
	case damage_light: nFlatReduceId = 295; break;
	case damage_cold: nFlatReduceId = 296; break;
	case damage_earth: nFlatReduceId = 297; break;
	}
	if (nFlatReduceId)
		nDamage = max(0, nDamage - max(0, m_CurrentAdditionalAttrib[nFlatReduceId]));
	// 第一步，统计抗性，并计算吸收伤害
	switch(nType)
	{
	case damage_physics:
		// 装备防御与敏捷闪避分开，原始资源规定两点防御抵消一点伤害。
		if (m_CurrentExDefend > 0)
		{
			// 正式服蓝怪样本保留1点物理伤害；只修正怪物攻击，不改变玩家伤害下限。
			int nBeforeDefense = nDamage;
			nDamage -= max(0, m_CurrentExDefend - max(0, Attacker.m_CurrentAdditionalAttrib[281])) / PlayerSet.m_cLevelAdd.GetHurtPerDefense();
			nDamage = max(bMonsterPhysical && nBeforeDefense > 0 ? 1 : 0, nDamage);
		}
		nRes = m_CurrentPhysicsResist;
		if (nRes > m_CurrentPhysicsResistMax)
		{
			nRes = m_CurrentPhysicsResistMax;
		}
		if (nRes > MAX_RESIST)
		{
			nRes = MAX_RESIST;
		}

		g_DebugLog("[数值]%s受到%d点原始物理伤害，物理抗性%d，物理盾%d", Name, nDamage, nRes, m_PhysicsArmor.nValue[0]);

		m_PhysicsArmor.nValue[0] -= nDamage;
		if (m_PhysicsArmor.nValue[0] < 0)
		{
			nDamage = -m_PhysicsArmor.nValue[0];
			m_PhysicsArmor.nValue[0] = 0;
			m_PhysicsArmor.nTime = 0;
		}
		else
		{
			nDamage = 0;
		}
		if (bIsMelee)
		{
			nMax = m_CurrentMeleeDmgRetPercent;
		}
		else
		{
			nMax = m_CurrentRangeDmgRetPercent;
		}
		break;
	case damage_cold:
		nRes = m_CurrentColdResist;
		if (nRes > m_CurrentColdResistMax)
		{
			nRes = m_CurrentColdResistMax;
		}
		if (nRes > MAX_RESIST)
		{
			nRes = MAX_RESIST;
		}

		g_DebugLog("[数值]%s受到%d点原始冰伤害，冰抗性%d，冰盾%d", Name, nDamage, nRes, m_ColdArmor.nValue[0]);

		m_ColdArmor.nValue[0] -= nDamage;

		if (m_ColdArmor.nValue[0] < 0)
		{
			nDamage = -m_ColdArmor.nValue[0];
			m_ColdArmor.nValue[0] = 0;
			m_ColdArmor.nTime = 0;
		}
		else
		{
			nDamage = 0;
		}
		nMax = m_CurrentRangeDmgRetPercent;
		break;
	case damage_fire:
		nRes = m_CurrentFireResist;
		if (nRes > m_CurrentFireResistMax)
		{
			nRes = m_CurrentFireResistMax;
		}
		if (nRes > MAX_RESIST)
		{
			nRes = MAX_RESIST;
		}

		g_DebugLog("[数值]%s受到%d点原始火伤害，火抗性%d，火盾%d", Name, nDamage, nRes, m_FireArmor.nValue[0]);

		m_FireArmor.nValue[0] -= nDamage;
		
		if (m_FireArmor.nValue[0] < 0)
		{
			nDamage = -m_FireArmor.nValue[0];
			m_FireArmor.nValue[0] = 0;
			m_FireArmor.nTime = 0;
		}
		else
		{
			nDamage = 0;
		}
		nMax = m_CurrentRangeDmgRetPercent;
		break;
	case damage_light:
		nRes = m_CurrentLightResist;
		if (nRes > m_CurrentLightResistMax)
		{
			nRes = m_CurrentLightResistMax;
		}
		if (nRes > MAX_RESIST)
		{
			nRes = MAX_RESIST;
		}
		g_DebugLog("[数值]%s受到%d点原始电伤害，电抗性%d，电盾%d", Name, nDamage, nRes, m_LightArmor.nValue[0]);

		m_LightArmor.nValue[0] -= nDamage;
		if (m_LightArmor.nValue[0] < 0)
		{
			nDamage = -m_LightArmor.nValue[0];
			m_LightArmor.nValue[0] = 0;
			m_LightArmor.nTime = 0;
		}
		else
		{
			nDamage = 0;
		}
		nMax = m_CurrentRangeDmgRetPercent;
		break;
	case damage_poison:
		g_DebugLog("[数值]%s受到%d点原始毒伤害", Name, nDamage);
		nRes = m_CurrentPoisonResist;
		if (nRes > m_CurrentPoisonResistMax)
		{
			nRes = m_CurrentPoisonResistMax;
		}
		if (nRes > MAX_RESIST)
		{
			nRes = MAX_RESIST;
		}
		
		g_DebugLog("[数值]%s受到%d点原始毒伤害，毒抗性%d，毒盾%d", Name, nDamage, nRes, m_PoisonArmor.nValue[0]);

		m_PoisonArmor.nValue[0] -= nDamage;
		if (m_PoisonArmor.nValue[0] < 0)
		{
			nDamage = -m_PoisonArmor.nValue[0];
			m_PoisonArmor.nValue[0] = 0;
			m_PoisonArmor.nTime = 0;
		}
		else
		{
			nDamage = 0;
		}
		nMax = m_CurrentRangeDmgRetPercent;
		m_nLastPoisonDamageIdx = nAttacker;
		break;
	case damage_earth:
		nRes = min(m_CurrentEarthResist, min(m_CurrentEarthResistMax, MAX_RESIST));
		nMax = m_CurrentRangeDmgRetPercent;
		break;
	case damage_magic:
		g_DebugLog("[数值]%s受到%d点原始魔法伤害", Name, nDamage);
		nRes = 0;
		break;
	default:
		nRes = 0;
		break;
	}
	int nIgnoreRes = 0;
	switch (nType)
	{
	case damage_physics: nIgnoreRes = Attacker.m_CurrentAdditionalAttrib[275]; break;
	case damage_fire: nIgnoreRes = Attacker.m_CurrentAdditionalAttrib[277] + Attacker.m_CurrentAdditionalAttrib[276]; break;
	case damage_light: nIgnoreRes = Attacker.m_CurrentAdditionalAttrib[278] + Attacker.m_CurrentAdditionalAttrib[276]; break;
	case damage_cold: nIgnoreRes = Attacker.m_CurrentAdditionalAttrib[279] + Attacker.m_CurrentAdditionalAttrib[276]; break;
	case damage_earth: nIgnoreRes = Attacker.m_CurrentAdditionalAttrib[280] + Attacker.m_CurrentAdditionalAttrib[276]; break;
	}
	nRes -= max(0, nIgnoreRes);
	if (nType == damage_poison)
		nDamage = (int)((__int64)nDamage * (100 - min(100, max(0, m_CurrentAdditionalAttrib[109]))) / 100);
	if (nDamage <= 0)
		return 0;
	// 第二步判断是否有魔法盾存在
	g_DebugLog("[数值]%s魔法盾吸收比例：%d", Name, m_ManaShield.nValue[0]);

	int nShieldPercent = min(100, max(0, m_ManaShield.nValue[0] + m_CurrentAdditionalAttrib[260]));
	if (nShieldPercent > 0)
	{
		int nWanted = (int)((__int64)nDamage * nShieldPercent / 100);
		int nAbsorb = min(max(0, m_CurrentMana), nWanted);
		m_CurrentMana -= nAbsorb;
		nDamage -= nAbsorb;
		if (nAbsorb < nWanted)
		{
			m_ManaShield.nValue[0] = 0;
			m_ManaShield.nTime = 0;
		}
	}
	int nBeforeResist = nDamage;
	nDamage = (int)((__int64)nDamage * (100 - min(100, nRes)) / 100);
	if (bMonsterPhysical && nBeforeResist > 0 && nRes < 100)
		nDamage = max(1, nDamage);
	int nReduce = m_CurrentAdditionalAttrib[nType == damage_physics ? 339 : 340];
	// 原属性modify_pkrate仅降低来自玩家的伤害，元素类别共用此扣血路径。
	if (Attacker.IsPlayer())
		nReduce += m_CurrentAdditionalAttrib[290];
	if (Attacker.IsPlayer() && IsPlayer())
	{
		nDamage = (int)((__int64)nDamage * (100 + max(0, Attacker.m_CurrentAdditionalAttrib[342])) / 100);
		nReduce += m_CurrentAdditionalAttrib[282];
	}
	int nBeforeReduce = nDamage;
	nDamage = (int)((__int64)nDamage * (100 - min(100, max(0, nReduce))) / 100);
	if (bMonsterPhysical && nBeforeReduce > 0 && nReduce < 100)
		nDamage = max(1, nDamage);
	if (nDamage <= 0)
		return 0;
	g_DebugLog("[数值]%s实际伤害：%d", Name, nDamage);

	// 反弹伤害
	if (nAttacker > 0 && bReturn == FALSE)
	{
		if (bIsMelee)
		{
			nMin = m_CurrentMeleeDmgRet;
			nMin += nDamage * m_CurrentMeleeDmgRetPercent / 100;
			nMin = nMin * (100 - min(100, max(0, Attacker.m_CurrentAdditionalAttrib[313]))) / 100;
			Npc[nAttacker].CalcDamage(m_Index, nMin, nMin, damage_magic, FALSE, FALSE, TRUE);
		}
		else
		{
			nMin = m_CurrentRangeDmgRet;
			nMin += nDamage * m_CurrentRangeDmgRetPercent / 100;
			nMin = nMin * (100 - min(100, max(0, Attacker.m_CurrentAdditionalAttrib[312]))) / 100;
			Npc[nAttacker].CalcDamage(m_Index, nMin, nMin, damage_magic, FALSE, FALSE, TRUE);
		}
		g_DebugLog("[数值]%s返回伤害%d", Name, nMin);
	}

	// PK处理，伤害乘一个系数
	if (this->m_Kind == kind_player && Npc[nAttacker].m_Kind == kind_player)
		nDamage = nDamage * NpcSet.m_nPKDamageRate / 100;

	int nCredit = Npc[nAttacker].GetCombatOwner();
	m_nLastDamageIdx = nCredit ? nCredit : nAttacker;
	if (m_Kind == kind_normal && nCredit && Npc[nCredit].m_nPlayerIdx > 0)
		m_cDeathCalcExp.AddDamage(Npc[nCredit].m_nPlayerIdx, min(max(0, m_CurrentLife), nDamage));
	int nActualDamage = min(max(0, m_CurrentLife), nDamage);
	m_CurrentLife -= nDamage;
	if (m_CurrentLife < 0)
		m_CurrentLife = 0;

	if (nDamage > 0)
	{
		m_CurrentMana += AdjustRecoveryAmount((int)((__int64)m_CurrentDamage2Mana * nActualDamage / 100), TRUE);
		if (m_CurrentMana > m_CurrentManaMax)
		{
			m_CurrentMana = m_CurrentManaMax;
		}
		if (nAttacker > 0 && nAttacker < MAX_NPC && !bReturn && Attacker.m_CurrentLife > 0 &&
			Attacker.m_Doing != do_death && Attacker.m_CurrentAdditionalAttrib[330] > 0)
		{
			int nDrainPct = min(100, Attacker.m_CurrentAdditionalAttrib[330]);
			Attacker.m_CurrentMana = min(Attacker.m_CurrentManaMax,
				Attacker.m_CurrentMana + Attacker.AdjustRecoveryAmount((int)((__int64)nActualDamage * nDrainPct / 100), TRUE));
		}
		if (bDoHurt)
			DoHurt();
	}
	// EA/EB低位：物理0、火1、冰2、雷3、毒4、反弹5、土6。
	BYTE bDamageFlags = bReturn ? 5 : (nType == damage_magic ? 0 : (BYTE)nType);
	if (bCritical)
		bDamageFlags |= 0x80;
	SyncDamage(nAttacker, nDamage, bDamageFlags);
	if (m_CurrentLife <= 0)
	{
		int nMode = DeathCalcPKValue(nAttacker);
		DoDeath(nMode);

		// if 死的是玩家，关闭他的仇杀和切磋状态
		if (m_Kind == kind_player)
			Player[m_nPlayerIdx].m_cPK.CloseAll();
	}
	return nActualDamage;
}
#endif

#ifdef _SERVER
BOOL KNpc::ReceiveDamage(int nLauncher, BOOL bIsMelee, void *pData, BOOL bUseAR, int nDoHurtPercent)
{
	if (m_Doing == do_death || m_Doing == do_revive)
		return FALSE;

	// 发技能的NPC不存在了，不用算了。
	if (nLauncher <= 0 || nLauncher >= MAX_NPC || !Npc[nLauncher].m_Index)
		return FALSE;

	if (!pData)
		return FALSE;

	// Actual player ground/AOE hits start assistance even when the target dodges.
	NpcSet.NotifySummonOwnerAttack(nLauncher, m_Index, FALSE);

	KMagicAttrib *pTemp = NULL;

	pTemp = (KMagicAttrib *)pData;

	int nAr = pTemp->nValue[0];
	pTemp++;
	int nIgnoreAr = pTemp->nValue[0];
	pTemp++;
	
	if (bUseAR)
	{
		if (!g_RandPercent(Npc[nLauncher].m_CurrentAdditionalAttrib[338]) &&
			!CheckHitTarget(nAr, m_CurrentDefend, nIgnoreAr))
		{
			SyncDodge(nLauncher);
			g_DebugLog("[数值]%s闪过攻击", Name);
			return FALSE;
		}
	}
/*
	if (m_Doing != do_death)
		DoHurt(m_HurtFrame);//Question ?*/
	int nLife = m_CurrentLife;
	KNpc& Launcher = Npc[nLauncher];
	KMagicAttrib* pDamage = (KMagicAttrib*)pData;
	BOOL bCritical = g_RandPercent(min(100, max(0, pDamage[DAMAGE_ATTRIB_CRITICAL].nValue[0] -
		m_CurrentAdditionalAttrib[191] - m_CurrentAdditionalAttrib[269])));
	int nPhysicalDamage = CalcDamage(nLauncher, pTemp->nValue[0], pTemp->nValue[2], damage_physics, bIsMelee, FALSE, FALSE, bCritical);
	if (nPhysicalDamage > 0 && Launcher.m_CurrentLife > 0 && Launcher.m_Doing != do_death)
	{
		int nLifeSteal = min(100, max(0, pDamage[DAMAGE_ATTRIB_STEAL_LIFE].nValue[0]));
		int nManaSteal = min(100, max(0, pDamage[DAMAGE_ATTRIB_STEAL_MANA].nValue[0]));
		int nStaminaSteal = min(100, max(0, pDamage[DAMAGE_ATTRIB_STEAL_STAMINA].nValue[0]));
		Launcher.m_CurrentLife = min(Launcher.m_CurrentLifeMax, Launcher.m_CurrentLife + Launcher.AdjustRecoveryAmount((int)((__int64)nPhysicalDamage * nLifeSteal / 100), FALSE));
		Launcher.m_CurrentMana = min(Launcher.m_CurrentManaMax, Launcher.m_CurrentMana + Launcher.AdjustRecoveryAmount((int)((__int64)nPhysicalDamage * nManaSteal / 100), TRUE));
		Launcher.m_CurrentStamina = min(Launcher.m_CurrentStaminaMax, Launcher.m_CurrentStamina + (int)((__int64)nPhysicalDamage * nStaminaSteal / 100));
	}
	pTemp++;
	int nColdDamage = CalcDamage(nLauncher, pTemp->nValue[0], pTemp->nValue[2], damage_cold, bIsMelee, FALSE, FALSE,
		g_RandPercent(min(100, max(0, Launcher.m_CurrentAdditionalAttrib[263] + Launcher.m_CurrentAdditionalAttrib[266] -
		m_CurrentAdditionalAttrib[270] - m_CurrentAdditionalAttrib[273]))));
	if (nColdDamage > 0 && m_CurrentLife > 0 && m_Doing != do_death && m_FreezeState.nTime <= 0 &&
		!m_CurrentAdditionalAttrib[317])
	{
		m_FreezeState.nTime = max(0, pTemp->nValue[1] * (100 - min(100, max(0, m_CurrentFreezeTimeReducePercent))) / 100 - max(0, m_CurrentAdditionalAttrib[148]) * 18);
		if (m_FreezeState.nTime > 0)
			SendFreezeStateSync();
	}
	pTemp++;
	CalcDamage(nLauncher, pTemp->nValue[0], pTemp->nValue[2], damage_fire, bIsMelee, FALSE, FALSE,
		g_RandPercent(min(100, max(0, Launcher.m_CurrentAdditionalAttrib[263] + Launcher.m_CurrentAdditionalAttrib[264] -
		m_CurrentAdditionalAttrib[270] - m_CurrentAdditionalAttrib[271]))));
	pTemp++;
	CalcDamage(nLauncher, pTemp->nValue[0], pTemp->nValue[2], damage_light, bIsMelee, FALSE, FALSE,
		g_RandPercent(min(100, max(0, Launcher.m_CurrentAdditionalAttrib[263] + Launcher.m_CurrentAdditionalAttrib[265] -
		m_CurrentAdditionalAttrib[270] - m_CurrentAdditionalAttrib[272]))));
	pTemp++;
	int nPoisonDamage = CalcDamage(nLauncher, pTemp->nValue[0], pTemp->nValue[0], damage_poison, bIsMelee, FALSE);
	if (nPoisonDamage > 0 && m_CurrentLife > 0 && m_Doing != do_death)
	{
		int nPoisonTime = max(0, pTemp->nValue[1] * (100 - min(100, max(0, m_CurrentPoisonTimeReducePercent))) / 100 - max(0, m_CurrentAdditionalAttrib[148]) * 18);
		if (m_PoisonState.nTime == 0)
		{
			m_PoisonState.nTime = nPoisonTime;
			m_PoisonState.nValue[0] = pTemp->nValue[0];
			m_PoisonState.nValue[1] = pTemp->nValue[2];
		}
		else
		{
			int d1, d2, t1, t2, c1, c2;
			d1 = m_PoisonState.nValue[0];
			d2 = pTemp->nValue[0];
			t1 = m_PoisonState.nTime;
			t2 = nPoisonTime;
			c1 = m_PoisonState.nValue[1];
			c2 = pTemp->nValue[2];
			if (c1 > 0 && c2 > 0 && d1 > 0 && d2 > 0)
			{
				m_PoisonState.nValue[0] = ((c1 + c2) * d1 / c1 + (c1 + c2) * d2 / c2) / 2;
				m_PoisonState.nTime = (t1 * d1 * c2 + t2 *d2 * c1) /(d1 * c2 + d2 * c1);
				m_PoisonState.nValue[1] = (c1 + c2) / 2;
			}
		}
	}
	pTemp++;
	CalcDamage(nLauncher, pTemp->nValue[0], pTemp->nValue[2], damage_magic, bIsMelee, FALSE, FALSE,
		g_RandPercent(min(100, max(0, Launcher.m_CurrentAdditionalAttrib[263] - m_CurrentAdditionalAttrib[270]))));
	pTemp++;
	CalcDamage(nLauncher, pTemp->nValue[0], pTemp->nValue[2], damage_earth, bIsMelee, FALSE, FALSE,
		g_RandPercent(min(100, max(0, Launcher.m_CurrentAdditionalAttrib[263] + Launcher.m_CurrentAdditionalAttrib[267] -
		m_CurrentAdditionalAttrib[270] - m_CurrentAdditionalAttrib[274]))));
	if (m_CurrentLife > 0 && m_Doing != do_death &&
		g_RandPercent(min(100, max(0, pDamage[DAMAGE_ATTRIB_FATAL].nValue[0] - m_CurrentAdditionalAttrib[192]))))
	{
		// 有效技能表“万骨全枯”明确为当前生命的四分之一。
		int nFatalDamage = m_CurrentLife / 4;
		CalcDamage(nLauncher, nFatalDamage, nFatalDamage, damage_magic, bIsMelee, FALSE);
	}
	if (m_CurrentLife > 0 && m_Doing != do_death && m_StunState.nTime <= 0 &&
		pDamage[DAMAGE_ATTRIB_STUN].nValue[1] > 0 && !m_CurrentAdditionalAttrib[316] &&
		!m_CurrentAdditionalAttrib[317] &&
		g_RandPercent(min(100, max(0, pDamage[DAMAGE_ATTRIB_STUN].nValue[0]))))
	{
		m_StunState.nTime = max(0, pDamage[DAMAGE_ATTRIB_STUN].nValue[1] *
			(100 - min(100, max(0, m_CurrentStunTimeReducePercent))) / 100 - max(0, m_CurrentAdditionalAttrib[148]) * 18);
	}
	// DoHurt是一次命中的百分比，不按物理、五行等伤害分量重复判定。
	if (m_CurrentLife < nLife && m_CurrentLife > 0 && m_Doing != do_death &&
		g_RandPercent(min(100, max(0, nDoHurtPercent))))
	{
		DoHurt();
	}
	m_nPeopleIdx = nLauncher;

	if (IsPlayer() && (m_CurrentLife - nLife < 0))
	{
		if (m_nPlayerIdx > 0)
		{
			Player[m_nPlayerIdx].m_ItemList.Abrade(enumAbradeDefend);
		}
	}

	int nActualLifeLoss = max(0, nLife - m_CurrentLife);
	if (nActualLifeLoss > 0)
	{
		int nAttackerPlayer = Launcher.IsPlayer() ? Launcher.GetPlayerIdx() : 0;
		if (nAttackerPlayer > 0 && nAttackerPlayer < MAX_PLAYER)
			Player[nAttackerPlayer].CallPetEvent("PetOnAttack", m_Index, nActualLifeLoss);
		if (IsPlayer() && m_nPlayerIdx > 0 && m_nPlayerIdx < MAX_PLAYER)
			Player[m_nPlayerIdx].CallPetEvent("PetOnDamage", nLauncher, nActualLifeLoss);
	}
	return TRUE;
}
#endif

void KNpc::SetImmediatelySkillEffect(int nLauncher, void *pData, int nDataNum)
{
	if (!pData || !nDataNum)
		return;

	KMagicAttrib*	pTemp = (KMagicAttrib *)pData;
	_ASSERT(nDataNum <= MAX_SKILL_STATE);
	for (int i = 0; i < nDataNum; i++)
	{
		ModifyAttrib(nLauncher, pTemp);
		pTemp++;
	}
}

void KNpc::AppendSkillEffect(BOOL bIsPhysical, BOOL bIsMelee, void *pSrcData, void *pDesData, BOOL bAddNpcElement)
{
	int nMinDamage = m_PhysicsDamage.nValue[0] + m_CurrentAddPhysicsDamage;
	int	nMaxDamage = m_PhysicsDamage.nValue[2] + m_CurrentAddPhysicsDamage;
	// 蓝怪的攻击法术保留原技能伤害，再叠加原表元素；玩家仍沿用物理技能附伤规则。
	BOOL bAppendElement = bIsPhysical;
#ifdef _SERVER
	if (bAddNpcElement && m_Kind == kind_normal && m_nHardNpcAttrib >= 0)
		bAppendElement = TRUE;
#endif

	KMagicAttrib* pTemp = (KMagicAttrib *)pSrcData;
	KMagicAttrib* pDes = (KMagicAttrib *)pDesData;
	// Get AR_p
	if (pTemp->nAttribType == magic_attackrating_p)
	{
		pDes->nAttribType = magic_attackrating_v;
		pDes->nValue[0] = m_CurrentAttackRating + m_AttackRating * pTemp->nValue[0] / 100;
	}
	else
	{
		pDes->nAttribType = magic_attackrating_v;
		pDes->nValue[0] = m_CurrentAttackRating;
		if (pTemp->nAttribType == magic_attackrating_v)
			pDes->nValue[0] += pTemp->nValue[0];
	}
	pTemp++;
	pDes++;
	if (pTemp->nAttribType == magic_ignoredefense_p)
	{
		pDes->nAttribType = magic_ignoredefense_p;
		pDes->nValue[0] = pTemp->nValue[0];
	}
	pDes->nValue[0] += m_CurrentAdditionalAttrib[58];
	pTemp++;
	pDes++;
	if (pTemp->nAttribType == magic_physicsenhance_p)
	{
		pDes->nAttribType = magic_physicsdamage_v;
		pDes->nValue[0] = nMinDamage * (100 + pTemp->nValue[0]) / 100;
		pDes->nValue[2] = nMaxDamage * (100 + pTemp->nValue[0]) / 100;
	}
	else if (pTemp->nAttribType == magic_physicsdamage_v)
	{
		pDes->nAttribType = magic_physicsdamage_v;
		pDes->nValue[0] = pTemp->nValue[0];
		pDes->nValue[2] = pTemp->nValue[2];
	}
	else if (bIsPhysical)
	{
		// 当前普通攻击没有 LvlSetting，仍使用角色与武器的基础伤害。
		pDes->nAttribType = magic_physicsdamage_v;
		pDes->nValue[0] = nMinDamage;
		pDes->nValue[2] = nMaxDamage;
	}
	if (bIsPhysical)
	{
		pDes->nValue[0] += nMinDamage * m_CurrentPhysicsEnhance / 100;
		pDes->nValue[2] += nMaxDamage * m_CurrentPhysicsEnhance / 100;
	}
	pTemp++;
	pDes++;
	if (pTemp->nAttribType == magic_colddamage_v)
	{
		pDes->nAttribType = magic_colddamage_v;
		pDes->nValue[0] = pTemp->nValue[0];
		pDes->nValue[1] = pTemp->nValue[1] * (100 + m_CurrentColdEnhance) / 100;
		pDes->nValue[2] = pTemp->nValue[2];
	}
	if (bAppendElement)
	{
		pDes->nValue[0] += m_CurrentColdDamage.nValue[0];
		pDes->nValue[1] = max(pDes->nValue[1], m_CurrentColdDamage.nValue[1] + m_CurrentColdEnhance);
		pDes->nValue[2] += m_CurrentColdDamage.nValue[2];
	}
	pTemp++;
	pDes++;
	if (pTemp->nAttribType == magic_firedamage_v)
	{
		// 原资源说明：精通火系增加火伤害上限。
		pDes->nAttribType = magic_firedamage_v;
		pDes->nValue[0] = pTemp->nValue[0];
		pDes->nValue[2] = pTemp->nValue[2] * (100 + m_CurrentFireEnhance) / 100;
	}
	if (bAppendElement)
	{
		pDes->nValue[0] += m_CurrentFireDamage.nValue[0];
		pDes->nValue[2] += m_CurrentFireDamage.nValue[2];
	}
	pTemp++;
	pDes++;
	if (pTemp->nAttribType == magic_lightingdamage_v)
	{
		pDes->nAttribType = magic_lightingdamage_v;
		pDes->nValue[0] = pTemp->nValue[0] + (pTemp->nValue[2] - pTemp->nValue[0]) * m_CurrentLightEnhance / 100;
		pDes->nValue[2] = pTemp->nValue[2];
	}
	if (bAppendElement)
	{
		pDes->nValue[0] += m_CurrentLightDamage.nValue[0];
		pDes->nValue[2] += m_CurrentLightDamage.nValue[2];
	}
	pTemp++;
	pDes++;
	if (pTemp->nAttribType == magic_poisondamage_v)
	{
		pDes->nAttribType = magic_poisondamage_v;
		pDes->nValue[0] = pTemp->nValue[0];
		pDes->nValue[1] = pTemp->nValue[1];
		pDes->nValue[2] = pTemp->nValue[2] * (100 - m_CurrentPoisonEnhance) / 100;
		if (pDes->nValue[2] <= 0)
			pDes->nValue[2] = 1;
	}
	if (bIsPhysical)
	{
		// 合成毒伤害
		g_NpcAttribModify.MixPoisonDamage(pDes, &m_CurrentPoisonDamage);
	}
	pTemp++;
	pDes++;
	if (pTemp->nAttribType == magic_magicdamage_v)
	{
		pDes->nAttribType = magic_magicdamage_v;
		pDes->nValue[0] = pTemp->nValue[0];
		pDes->nValue[2] = pTemp->nValue[2];
	}
	pTemp++;
	pDes++;
	if (pTemp->nAttribType == magic_earthdamage_v)
	{
		pDes->nAttribType = magic_earthdamage_v;
		pDes->nValue[0] = pTemp->nValue[0];
		pDes->nValue[2] = pTemp->nValue[2] * (100 + m_CurrentEarthEnhance) / 100;
	}
	// 固定伤害槽与装备附伤分别叠加；不把火系武器误判为火系技能。
	KMagicAttrib* pSource = (KMagicAttrib*)pSrcData;
	KMagicAttrib* pDamage = (KMagicAttrib*)pDesData;
	if (bAppendElement)
	{
		pDamage[8].nAttribType = magic_earthdamage_v;
		pDamage[8].nValue[0] += m_CurrentAdditionalAttrib[177];
		pDamage[8].nValue[2] += m_CurrentAdditionalAttrib[177];
	}
	const int nMagicSlots[] = {2, 3, 4, 5, 6, 8};
	const int nMagicIds[] = {168, 169, 170, 171, 172, 175};
	for (int i = 0; i < 6; i++)
	{
		int nSlot = nMagicSlots[i];
		if (!bIsPhysical && (pSource[nSlot].nValue[0] > 0 || pSource[nSlot].nValue[2] > 0))
		{
			pDamage[nSlot].nValue[0] += m_CurrentAdditionalAttrib[nMagicIds[i]];
			pDamage[nSlot].nValue[2] += m_CurrentAdditionalAttrib[nMagicIds[i]];
		}
	}
	if (pDamage[7].nValue[0] > 0 || pDamage[7].nValue[2] > 0)
	{
		pDamage[7].nValue[0] += pDamage[7].nValue[0] * m_CurrentAdditionalAttrib[165] / 100;
		pDamage[7].nValue[2] += pDamage[7].nValue[2] * m_CurrentAdditionalAttrib[165] / 100;
	}
	for (int i = DAMAGE_ATTRIB_STEAL_LIFE; i < MAX_MISSLE_DAMAGEATTRIB; i++)
		pDamage[i] = pSource[i];
	if (bIsPhysical)
	{
		pDamage[DAMAGE_ATTRIB_STEAL_LIFE].nValue[0] += m_CurrentLifeStolen;
		pDamage[DAMAGE_ATTRIB_STEAL_MANA].nValue[0] += m_CurrentManaStolen;
		pDamage[DAMAGE_ATTRIB_STEAL_STAMINA].nValue[0] += m_CurrentStaminaStolen;
		pDamage[DAMAGE_ATTRIB_CRITICAL].nValue[0] += m_CurrentDeadlyStrike;
		pDamage[DAMAGE_ATTRIB_STUN].nValue[0] += m_CurrentAdditionalAttrib[72] + m_CurrentAdditionalAttrib[147];
		pDamage[DAMAGE_ATTRIB_KNOCKBACK].nValue[0] += m_CurrentKnockBack;
	}
	pDamage[DAMAGE_ATTRIB_FATAL].nValue[0] += m_CurrentAdditionalAttrib[71] + m_CurrentAdditionalAttrib[152];
}


void KNpc::ServeMove(int MoveSpeed)
{
	if (m_Doing != do_walk && m_Doing != do_run && m_Doing != do_hurt && m_Doing != do_runattack)
		return;

	if (MoveSpeed <= 0)
		return;

	if (MoveSpeed >= SubWorld[m_SubWorldIndex].m_nCellWidth)
	{
		MoveSpeed = SubWorld[m_SubWorldIndex].m_nCellWidth - 1;
	}

#ifndef _SERVER
	if (m_RegionIndex < 0 || m_RegionIndex >= 9)
	{
		g_DebugLog("[zroc]Npc(%d)ServerMove RegionIdx = %d", m_Index, m_RegionIndex);
		_ASSERT(0);
		DoStand();
		return;
	}
#else
	_ASSERT(m_RegionIndex >= 0);
	if (m_RegionIndex < 0)
		return;
#endif
#ifdef _SERVER
	if (IsPlayer() && m_bPlayerMovementActive)
	{
		UpdatePlayerMovementBudget();
		// 冻结时一步需要两个逻辑帧额度；补步也共用此额度。
		if (m_nPlayerMovementBudget < (m_FreezeState.nTime > 0 ? 2 : 1))
			return;
	}
#endif
	int x, y;

	SubWorld[m_SubWorldIndex].Map2Mps(m_RegionIndex, m_MapX, m_MapY, 0, 0, &x, &y);
	x = (x << 10) + m_OffX;
	y = (y << 10) + m_OffY;

	int nRet = m_PathFinder.GetDir(x, y, m_Dir, m_DesX, m_DesY, MoveSpeed, &m_Dir);

#ifndef _SERVER
	if(nRet == 1)
	{
		x = g_DirCos(m_Dir, 64) * MoveSpeed;
		y = g_DirSin(m_Dir, 64) * MoveSpeed;
	}
	else if (nRet == 0)
	{
		DoStand();
		return;
	}
	else if (nRet == -1)
	{
		SubWorld[0].m_Region[m_RegionIndex].RemoveNpc(m_Index);
		SubWorld[0].m_Region[m_RegionIndex].DecRef(m_MapX, m_MapY, obj_npc);
		m_RegionIndex = -1;
		return;
	}
	else
	{
		return;
	}
#endif
#ifdef _SERVER
	if(nRet == 1)
	{
		x = g_DirCos(m_Dir, 64) * MoveSpeed;
		y = g_DirSin(m_Dir, 64) * MoveSpeed;
	}
	else
	{
		DoStand();
		return;
	}
#endif

	int nOldRegion = m_RegionIndex;
	int nOldMapX = m_MapX;
	int nOldMapY = m_MapY;
	int nOldOffX = m_OffX;
	int nOldOffY = m_OffY;

	m_OffX += x;
	m_OffY += y;
//	处理NPC的坐标变幻
//	CELLWIDTH、CELLHEIGHT、OffX、OffY均是放大了1024倍

	if (!m_bClientOnly)
		CURREGION.DecRef(m_MapX, m_MapY, obj_npc);
	
	if (m_OffX < 0)
	{
		m_MapX--;
		m_OffX += CELLWIDTH;
	}
	else if (m_OffX > CELLWIDTH)
	{
		m_MapX++;
		m_OffX -= CELLWIDTH;
	}

	if (m_OffY < 0)
	{
		m_MapY--;
		m_OffY += CELLHEIGHT;
	}
	else if (m_OffY > CELLHEIGHT)
	{
		m_MapY++;
		m_OffY -= CELLHEIGHT;
	}
	
	if (m_MapX < 0)
	{
		m_RegionIndex = LEFTREGIONIDX;
		m_MapX += REGIONWIDTH;
	}
	else if (m_MapX >= REGIONWIDTH)
	{
		m_RegionIndex = RIGHTREGIONIDX;
		m_MapX -= REGIONWIDTH;
	}

	if (m_RegionIndex >= 0)
	{
		if (m_MapY < 0)
		{
			m_RegionIndex = UPREGIONIDX;
			m_MapY += REGIONHEIGHT;
		}
		else if (m_MapY >= REGIONHEIGHT)
		{
			m_RegionIndex = DOWNREGIONIDX;
			m_MapY -= REGIONHEIGHT;
		}
		if (!m_bClientOnly && m_RegionIndex >= 0)
			CURREGION.AddRef(m_MapX, m_MapY, obj_npc);
	}

	if (m_RegionIndex == -1)	// 不可能移动到-1 Region，如果出现这种情况，恢复原坐标
	{
		m_RegionIndex = nOldRegion;
		m_MapX = nOldMapX;
		m_MapY = nOldMapY;
		m_OffX = nOldOffX;
		m_OffY = nOldOffY;
		CURREGION.AddRef(m_MapX, m_MapY, obj_npc);
		return;
	}

	if (nOldRegion != m_RegionIndex)
	{
#ifdef _SERVER
		SubWorld[m_SubWorldIndex].NpcChangeRegion(nOldRegion, m_RegionIndex, m_Index);
		if (IsPlayer())
		{
			SubWorld[m_SubWorldIndex].PlayerChangeRegion(nOldRegion, m_RegionIndex, m_nPlayerIdx);
			if (m_nPlayerIdx > 0)
			{
				Player[m_nPlayerIdx].m_ItemList.Abrade(enumAbradeMove);
			}
		}
#else
		SubWorld[0].NpcChangeRegion(SubWorld[0].m_Region[nOldRegion].m_RegionID, SubWorld[0].m_Region[m_RegionIndex].m_RegionID, m_Index);
		m_dwRegionID = SubWorld[0].m_Region[m_RegionIndex].m_RegionID;
#endif
	}
#ifdef _SERVER
	if (IsPlayer() && m_bPlayerMovementActive)
	{
		m_nPlayerMovementFrames++;
		m_nPlayerMovementBudget -= m_FreezeState.nTime > 0 ? 2 : 1;
		RecordPlayerMovementPoint();
	}
#endif

}

void KNpc::ServeJump(int nSpeed)
{
	_ASSERT(m_RegionIndex >= 0);
	if (m_RegionIndex < 0)
		return;

	if (!(m_Doing == do_jump || m_Doing == do_jumpattack))
		return;
	
	if (nSpeed <= 0)
		return;

	if (nSpeed >= SubWorld[m_SubWorldIndex].m_nCellWidth)
	{
		nSpeed = SubWorld[m_SubWorldIndex].m_nCellWidth - 1;
	}

	m_OffX += g_DirCos(m_JumpDir, 64) * nSpeed;
	m_OffY += g_DirSin(m_JumpDir, 64) * nSpeed;

	// s = vt - a * t * t / 2
	m_Height = (m_JumpFirstSpeed * m_Frames.nCurrentFrame - ACCELERATION_OF_GRAVITY * m_Frames.nCurrentFrame * m_Frames.nCurrentFrame / 2) / 8;
	if (m_Height < 0)
		m_Height = 0;

	int nOldRegion = m_RegionIndex;
	int nOldMapX = m_MapX;
	int nOldMapY = m_MapY;
	int nOldOffX = m_OffX;
	int nOldOffY = m_OffY;
	CURREGION.DecRef(m_MapX, m_MapY, obj_npc);
	
	if (m_OffX < 0)
	{
		m_MapX--;
		m_OffX += CELLWIDTH;
	}
	else if (m_OffX > CELLWIDTH)
	{
		m_MapX++;
		m_OffX -= CELLWIDTH;
	}
	
	if (m_OffY < 0)
	{
		m_MapY--;
		m_OffY += CELLHEIGHT;
	}
	else if (m_OffY > CELLHEIGHT)
	{
		m_MapY++;
		m_OffY -= CELLHEIGHT;
	}
	
	if (m_MapX < 0)
	{
		m_RegionIndex = LEFTREGIONIDX;
		m_MapX += REGIONWIDTH;
	}
	else if (m_MapX >= REGIONWIDTH)
	{
		m_RegionIndex = RIGHTREGIONIDX;
		m_MapX -= REGIONWIDTH;
	}
	
	if (m_RegionIndex >= 0)
	{
		if (m_MapY < 0)
		{
			m_RegionIndex = UPREGIONIDX;
			m_MapY += REGIONHEIGHT;
		}
		else if (m_MapY >= REGIONHEIGHT)
		{
			m_RegionIndex = DOWNREGIONIDX;
			m_MapY -= REGIONHEIGHT;
		}
		if (m_RegionIndex >= 0)
			CURREGION.AddRef(m_MapX, m_MapY, obj_npc);
	}

	if (m_RegionIndex == -1)	// 不可能移动到-1 Region，如果出现这种情况，恢复原坐标
	{
		m_RegionIndex = nOldRegion;
		m_MapX = nOldMapX;
		m_MapY = nOldMapY;
		m_OffX = nOldOffX;
		m_OffY = nOldOffY;
		CURREGION.AddRef(m_MapX, m_MapY, obj_npc);
		return;
	}

	if (nOldRegion != m_RegionIndex)
	{
#ifdef _SERVER
		SubWorld[m_SubWorldIndex].NpcChangeRegion(nOldRegion, m_RegionIndex, m_Index);
		if (IsPlayer())
		{
			SubWorld[m_SubWorldIndex].PlayerChangeRegion(nOldRegion, m_RegionIndex, m_nPlayerIdx);
			if (m_nPlayerIdx > 0)
			{
				Player[m_nPlayerIdx].m_ItemList.Abrade(enumAbradeMove);
			}
		}
#else
		if (m_RegionIndex >= 0)
		{
			SubWorld[0].NpcChangeRegion(SubWorld[0].m_Region[nOldRegion].m_RegionID, SubWorld[0].m_Region[m_RegionIndex].m_RegionID, m_Index);
			m_dwRegionID = SubWorld[0].m_Region[m_RegionIndex].m_RegionID;
		}
#endif
	}		
}

void KNpc::SendCommand(NPCCMD cmd,int x,int y, int z)
{
	m_Command.CmdKind = cmd;
	m_Command.Param_X = x;
	m_Command.Param_Y = y;
	m_Command.Param_Z = z;
}

#ifdef _SERVER
// 只补同步目标；攻击失败不能用 F3 清空主人移动预测并强制回拉。
void KNpc::SyncSkillRangeFailure(ISkill* pSkill, int nX, int nY)
{
	if (!pSkill || !g_pServer || !IsPlayer() || m_nPlayerIdx <= 0 || m_nPlayerIdx >= MAX_PLAYER ||
		m_SubWorldIndex < 0 || m_SubWorldIndex >= MAX_SUBWORLD || m_RegionIndex < 0 ||
		m_RegionIndex >= SubWorld[m_SubWorldIndex].m_nTotalRegion || m_bExchangeServer ||
		m_CurrentLife <= 0 || m_Doing == do_death || m_Doing == do_revive || nX != -1 ||
		nY <= 0 || nY >= MAX_NPC || !Npc[nY].m_Index || Npc[nY].m_RegionIndex < 0 ||
		Npc[nY].m_SubWorldIndex != m_SubWorldIndex || Npc[nY].m_CurrentLife <= 0 ||
		Npc[nY].m_bExchangeServer || NpcSet.GetDistance(m_Index, nY) <= pSkill->GetAttackRadius())
		return;
	KPlayer& Owner = Player[m_nPlayerIdx];
	if (Owner.m_nIndex != m_Index || !Owner.m_bFinishLoading || Owner.m_bExchangeServer ||
		Owner.m_nNetConnectIdx < 0)
		return;
	DWORD dwNow = GetTickCount();
	if (m_dwLastSkillTargetSync && dwNow - m_dwLastSkillTargetSync < 2000)
		return;
	m_dwLastSkillTargetSync = dwNow;
	Npc[nY].SendSyncData(Owner.m_nNetConnectIdx);
}

// 移动预测最多领先六个逻辑帧。补步与正常行走共用预算，不能每包重新获得额度。
static const int MAX_PLAYER_MOVEMENT_CATCHUP = 6;

void KNpc::ResetPlayerMovement()
{
	m_dwPlayerMovementFrame = 0;
	m_dwPlayerMovementBudgetFrame = 0;
	m_nPlayerMovementFrames = 0;
	m_nPlayerMovementBudget = MAX_PLAYER_MOVEMENT_CATCHUP;
	m_bPlayerMovementFrameValid = FALSE;
	m_bPlayerMovementActive = FALSE;
	for (int i = 0; i < 7; i++)
		m_PlayerMovementPoints[i].nFrames = -1;
}

void KNpc::UpdatePlayerMovementBudget()
{
	DWORD dwFrame = SubWorld[m_SubWorldIndex].m_dwCurrentTime;
	DWORD dwElapsed = dwFrame - m_dwPlayerMovementBudgetFrame;
	m_nPlayerMovementBudget = min(MAX_PLAYER_MOVEMENT_CATCHUP,
		m_nPlayerMovementBudget + (int)min(dwElapsed, (DWORD)MAX_PLAYER_MOVEMENT_CATCHUP));
	m_dwPlayerMovementBudgetFrame = dwFrame;
}

void KNpc::FlushPlayerMovement()
{
	// 同一轮网络接收中的移动不能在逻辑帧执行前被后续停止/施法覆盖。
	// 这里只接纳移动命令，不步进；冰冻隔帧时也须保存路径，避免被后续施法覆盖。
	// 动作锁定和眩晕仍由原动作流程处理。
	if (IsPlayer() && m_nPlayerIdx > 0 && m_nPlayerIdx < MAX_PLAYER &&
		Player[m_nPlayerIdx].m_bFinishLoading && !Player[m_nPlayerIdx].m_bExchangeServer &&
		!m_bExchangeServer && m_ProcessAI && m_CurrentLife > 0 &&
		!m_StunState.nTime &&
		(m_Command.CmdKind == do_run || m_Command.CmdKind == do_walk))
		ProcCommand(m_ProcessAI);
}

void KNpc::BeginPlayerMovement()
{
	m_nPlayerMovementFrames = 0;
	m_bPlayerMovementActive = TRUE;
	UpdatePlayerMovementBudget();
	for (int i = 0; i < 7; i++)
		m_PlayerMovementPoints[i].nFrames = -1;
	RecordPlayerMovementPoint();
	FlushPlayerMovement();
}

void KNpc::EndPlayerMovement()
{
	m_bPlayerMovementActive = FALSE;
	// 冷却或资源不足也应停止旧路径，但不打断已经执行中的技能/受击动作。
	if (m_ProcessAI && (m_Doing == do_run || m_Doing == do_walk))
		DoStand();
}

void KNpc::RecordPlayerMovementPoint()
{
	if (!IsPlayer() || !m_bPlayerMovementActive || m_RegionIndex < 0)
		return;
	if (m_nPlayerMovementFrames && m_Doing != do_run && m_Doing != do_walk)
	{
		// 受击位移不是本段跑动；后续请求不能拿跑动帧数撤销击退。
		for (int i = 0; i < 7; i++)
			m_PlayerMovementPoints[i].nFrames = -1;
		return;
	}
	int nX, nY;
	SubWorld[m_SubWorldIndex].Map2Mps(m_RegionIndex, m_MapX, m_MapY, 0, 0, &nX, &nY);
	PlayerMovementPoint& Point = m_PlayerMovementPoints[m_nPlayerMovementFrames % 7];
	Point.nFrames = m_nPlayerMovementFrames;
	Point.nFixedX = (nX << 10) + m_OffX;
	Point.nFixedY = (nY << 10) + m_OffY;
}

BOOL KNpc::RestorePlayerMovementPoint(int nFrames, int nX, int nY)
{
	if (!m_bPlayerMovementActive || nFrames < 0 || nFrames >= m_nPlayerMovementFrames ||
		m_nPlayerMovementFrames - nFrames > MAX_PLAYER_MOVEMENT_CATCHUP ||
		(m_Doing != do_run && m_Doing != do_walk && m_Doing != do_stand))
		return FALSE;
	const PlayerMovementPoint& Point = m_PlayerMovementPoints[nFrames % 7];
	const PlayerMovementPoint& Current = m_PlayerMovementPoints[m_nPlayerMovementFrames % 7];
	if (Point.nFrames != nFrames || Current.nFrames != m_nPlayerMovementFrames ||
		g_GetDistance(Point.nFixedX >> 10, Point.nFixedY >> 10, nX, nY) > 2)
		return FALSE;
	int nCellX, nCellY;
	SubWorld[m_SubWorldIndex].Map2Mps(m_RegionIndex, m_MapX, m_MapY, 0, 0, &nCellX, &nCellY);
	if ((nCellX << 10) + m_OffX != Current.nFixedX ||
		(nCellY << 10) + m_OffY != Current.nFixedY)
		return FALSE;
	int nRegion, nMapX, nMapY, nOffX, nOffY;
	SubWorld[m_SubWorldIndex].Mps2Map(Point.nFixedX >> 10, Point.nFixedY >> 10,
		&nRegion, &nMapX, &nMapY, &nOffX, &nOffY);
	if (nRegion < 0 || SubWorld[m_SubWorldIndex].GetTrap(nX, nY) ||
		SubWorld[m_SubWorldIndex].m_Region[m_RegionIndex].GetTrap(m_MapX, m_MapY))
		return FALSE;
	nOffX += Point.nFixedX & 1023;
	nOffY += Point.nFixedY & 1023;
	if (SubWorld[m_SubWorldIndex].TestBarrierMin(nRegion, nMapX, nMapY, nOffX, nOffY, 0, 0, FALSE))
		return FALSE;
	int nOldRegion = m_RegionIndex;
	CURREGION.DecRef(m_MapX, m_MapY, obj_npc);
	m_RegionIndex = nRegion;
	m_MapX = nMapX;
	m_MapY = nMapY;
	m_OffX = nOffX;
	m_OffY = nOffY;
	CURREGION.AddRef(m_MapX, m_MapY, obj_npc);
	if (nOldRegion != nRegion)
	{
		SubWorld[m_SubWorldIndex].NpcChangeRegion(nOldRegion, nRegion, m_Index);
		SubWorld[m_SubWorldIndex].PlayerChangeRegion(nOldRegion, nRegion, m_nPlayerIdx);
	}
	// 保留命令、动作与已消耗额度，不发主人F3；端点来自服务端历史而非任意上报坐标。
	g_DebugLog("[MoveReconcile] player=%d verified-end elapsed=%d applied=%d point=(%d,%d)",
		m_nPlayerIdx, nFrames, m_nPlayerMovementFrames, Point.nFixedX >> 10, Point.nFixedY >> 10);
	m_nPlayerMovementFrames = nFrames;
	return TRUE;
}

BOOL KNpc::ReconcilePlayerMovement(DWORD dwClientFrame, int nFrames, int nX, int nY)
{
	if (!IsPlayer() || m_nPlayerIdx <= 0 || m_nPlayerIdx >= MAX_PLAYER ||
		m_SubWorldIndex < 0 || m_SubWorldIndex >= MAX_SUBWORLD || m_RegionIndex < 0 ||
		m_bExchangeServer || Player[m_nPlayerIdx].m_bExchangeServer ||
		!Player[m_nPlayerIdx].m_bFinishLoading || m_CurrentLife <= 0 ||
		m_Doing == do_death || m_Doing == do_revive)
		return FALSE;
	if (m_bPlayerMovementFrameValid && (LONG)(dwClientFrame - m_dwPlayerMovementFrame) < 0)
		return FALSE;
	m_dwPlayerMovementFrame = dwClientFrame;
	m_bPlayerMovementFrameValid = TRUE;
	FlushPlayerMovement();
	UpdatePlayerMovementBudget();

	if (nFrames < 0 || nFrames > 180)
		return TRUE;
	if (RestorePlayerMovementPoint(nFrames, nX, nY))
		return TRUE;
	int nStepCost = m_FreezeState.nTime > 0 ? 2 : 1;
	int nMissing = min(MAX_PLAYER_MOVEMENT_CATCHUP, min(m_nPlayerMovementBudget / nStepCost,
		max(0, nFrames - m_nPlayerMovementFrames)));
	if (!m_bPlayerMovementActive || nFrames <= 0 || nFrames > 180 || !nMissing ||
		!m_ProcessAI || m_CurrentLife <= 0 || m_StunState.nTime ||
		(m_CurrentAdditionalAttrib[288] > 0 && !m_CurrentAdditionalAttrib[317]) ||
		(m_Doing != do_run && m_Doing != do_walk) || !Player[m_nPlayerIdx].m_bFinishLoading)
		return TRUE;

	int nSpeed = min(SubWorld[m_SubWorldIndex].m_nCellWidth - 1,
		m_Doing == do_run ? m_CurrentRunSpeed : m_CurrentWalkSpeed);
	int nPosX, nPosY;
	GetMpsPos(&nPosX, &nPosY);
	int nDistance = g_GetDistance(nPosX, nPosY, nX, nY);
	if (nSpeed <= 0 || nDistance <= 2 || nDistance > nSpeed * nMissing + 2)
		return TRUE;

	// 先用原目标、原速度和原碰撞表预演；客户端坐标只用于核对，不用来 SetPos。
	int nCellX, nCellY;
	SubWorld[m_SubWorldIndex].Map2Mps(m_RegionIndex, m_MapX, m_MapY, 0, 0, &nCellX, &nCellY);
	int nFixedX = (nCellX << 10) + m_OffX;
	int nFixedY = (nCellY << 10) + m_OffY;
	int nSteps = 0;
	int nBestDistance = nDistance;
	for (int i = 0; i < nMissing; i++)
	{
		// Match the native pathfinder: a step is allowed at distance >= speed.
		// Rounded integer distance would discard valid final steps near the boundary.
		LONGLONG nDeltaToX = (nFixedX >> 10) - m_DesX;
		LONGLONG nDeltaToY = (nFixedY >> 10) - m_DesY;
		if (nDeltaToX * nDeltaToX + nDeltaToY * nDeltaToY < (LONGLONG)nSpeed * nSpeed)
			break;
		int nDir = g_GetPlayerMoveDirIndex(nFixedX >> 10, nFixedY >> 10, m_DesX, m_DesY);
		int nDeltaX = g_DirCos(nDir, 64) * nSpeed;
		int nDeltaY = g_DirSin(nDir, 64) * nSpeed;
		int nRegion, nMapX, nMapY, nOffX, nOffY;
		SubWorld[m_SubWorldIndex].Mps2Map(nFixedX >> 10, nFixedY >> 10,
			&nRegion, &nMapX, &nMapY, &nOffX, &nOffY);
		if (nRegion < 0 || SubWorld[m_SubWorldIndex].TestBarrierMin(nRegion, nMapX, nMapY,
			nOffX + (nFixedX & 1023), nOffY + (nFixedY & 1023), nDeltaX, nDeltaY, FALSE))
			return TRUE;
		nFixedX += nDeltaX;
		nFixedY += nDeltaY;
		int nNextDistance = g_GetDistance(nFixedX >> 10, nFixedY >> 10, nX, nY);
		if (nNextDistance >= nBestDistance)
			break;
		nBestDistance = nNextDistance;
		nSteps = i + 1;
	}
	// 偏离原路径、伪造远坐标、隔墙位置均不补步，也不反向拉回角色。
	if (!nSteps || nBestDistance > max(2, nSpeed / 2))
		return TRUE;
	int nWorld = m_SubWorldIndex;
	g_DebugLog("[MoveReconcile] player=%d frame=%lu elapsed=%d applied=%d replay=%d old=(%d,%d) reported=(%d,%d)",
		m_nPlayerIdx, dwClientFrame, nFrames, m_nPlayerMovementFrames, nSteps, nPosX, nPosY, nX, nY);
	for (int i = 0; i < nSteps; i++)
	{
		ServeMove(nSpeed);
		CheckTrap();
		if (m_bExchangeServer || m_SubWorldIndex != nWorld || !m_bPlayerMovementActive)
			return FALSE;
		if (m_Doing != do_run && m_Doing != do_walk)
			break;
	}
	return TRUE;
}

BOOL KNpc::StopMovement()
{
	if (m_Command.CmdKind != do_none && m_Command.CmdKind != do_walk && m_Command.CmdKind != do_run)
		return FALSE;
	if (m_Doing != do_walk && m_Doing != do_run &&
		m_Command.CmdKind != do_walk && m_Command.CmdKind != do_run)
		return FALSE;

	SendCommand(do_stand);
	return TRUE;
}
#endif

BOOL KNpc::NewPath(int nMpsX, int nMpsY)
{
	m_DesX = nMpsX;
	m_DesY = nMpsY;
	return TRUE;
}

BOOL KNpc::NewJump(int nMpsX, int nMpsY)
{
	_ASSERT(m_CurrentJumpSpeed > 0);
	if (m_CurrentJumpSpeed <= 0)
		return FALSE;
	
	int nX, nY;
	GetMpsPos(&nX, &nY);

	if (nX == nMpsX && nY == nMpsY)
		return FALSE;

	int nDir = g_GetDirIndex(nX, nY, nMpsX, nMpsY);
	int	nMaxLength = m_CurrentJumpSpeed * m_CurrentJumpFrame;
	int	nWantLength = g_GetDistance(nX, nY, nMpsX, nMpsY);
	int	nSin = g_DirSin(nDir, 64);
	int	nCos = g_DirCos(nDir, 64);

	if (nWantLength > nMaxLength)
	{
		m_DesX = nX + ((nMaxLength * nCos) >> 10);
		m_DesY = nY + ((nMaxLength * nSin) >> 10);
		nWantLength = nMaxLength;
	}
	else if (nWantLength <= MIN_JUMP_RANGE)
	{
		m_DesX = nMpsX;
		m_DesY = nMpsY;
		return FALSE;
	}

	m_JumpStep = nWantLength / m_CurrentJumpSpeed;

	int nTestX = 0;
	int nTestY = 0;
	int nSuccessStep = 0;

	for (int i = 1; i < m_JumpStep + 1; i++)
	{
		nTestX = nX + ((m_CurrentJumpSpeed * nCos * i) >> 10);
		nTestY = nY + ((m_CurrentJumpSpeed * nSin * i) >> 10);
		int nBarrier = SubWorld[m_SubWorldIndex].GetBarrier(nTestX, nTestY);
		if (Obstacle_NULL == nBarrier)
		{
			nSuccessStep = i;
		}
		if (Obstacle_Normal == nBarrier || Obstacle_Fly == nBarrier)
		{
			if (nSuccessStep <= MIN_JUMP_RANGE / m_CurrentJumpSpeed)
			{
				return FALSE;
			}
			m_DesX = nX + ((m_CurrentJumpSpeed * nCos * nSuccessStep) >> 10);
			m_DesY = nY + ((m_CurrentJumpSpeed * nSin * nSuccessStep) >> 10);
			m_JumpStep = nSuccessStep;
			break;
		}
		int	nTrap = SubWorld[m_SubWorldIndex].GetTrap(nTestX, nTestY);
		if (nTrap)
		{
			if (i <= MIN_JUMP_RANGE / m_CurrentJumpSpeed)
			{
				return FALSE;
			}
			m_DesX = nX + ((m_CurrentJumpSpeed * nCos * i) >> 10);
			m_DesY = nY + ((m_CurrentJumpSpeed * nSin * i) >> 10);
			m_JumpStep = i;
			break;
		}
	}
	m_JumpDir = nDir;
	return TRUE;
}

void KNpc::SelfDamage(int nDamage)
{
	m_CurrentLife -= nDamage;
	if (m_CurrentLife <= 0)
	{
		m_CurrentLife = 1;
	}
}

BOOL KNpc::Cost(NPCATTRIB nType, int nCost, BOOL bOnlyCheckCanCast)
{
	if (!IsPlayer())
		return TRUE;

	int *pSource = NULL;

	switch(nType)
	{
	case attrib_mana:
		pSource = &m_CurrentMana;
		break;
	case attrib_life:
		pSource = &m_CurrentLife;
		break;
	case attrib_stamina:
		pSource = &m_CurrentStamina;
		break;
	default:
		break;
	}

	if (pSource)
	{
		if (*pSource < nCost)
		{
#ifndef _SERVER
			KSystemMessage Msg;

			Msg.byConfirmType = SMCT_NONE;
			Msg.byParamSize = 0;
			Msg.byPriority = 1;
			Msg.eType = SMT_NORMAL;
			switch(nType)
			{
			case attrib_mana:
				g_StrCpyLen(Msg.szMessage, MSG_NPC_NO_MANA, sizeof(Msg.szMessage));
				break;
			case attrib_life:
				g_StrCpyLen(Msg.szMessage, MSG_NPC_NO_LIFE, sizeof(Msg.szMessage));
				break;
			case attrib_stamina:
				g_StrCpyLen(Msg.szMessage, MSG_NPC_NO_STAMINA, sizeof(Msg.szMessage));
				break;
			default:
				break;
			}
			CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&Msg, NULL);
#endif
			return FALSE;
		}
		else
		{
			if (!bOnlyCheckCanCast)
				*pSource -= nCost;
			return TRUE;
		}
	}
	return FALSE;
}

void KNpc::DoJump()
{
#ifdef _SERVER
	if (m_CurrentAdditionalAttrib[288] > 0 && !m_CurrentAdditionalAttrib[317])
	{
		DoStand();
		m_ProcessAI = 1;
		return;
	}
#endif
	_ASSERT(m_RegionIndex >= 0);
	if (m_RegionIndex < 0)
		return;

	if (m_Doing == do_jump)
		return;
	
	m_Doing = do_jump;
	m_Dir = m_JumpDir;
	m_ProcessAI	= 0;
	m_JumpFirstSpeed = ACCELERATION_OF_GRAVITY * (m_JumpStep - 1) / 2 ;
#ifdef _SERVER	// 向周围9个Region广播发技能
	NPC_JUMP_SYNC	NetCommand;
	NetCommand.ProtocolType = (BYTE)s2c_npcjump;
	NetCommand.ID = m_dwID;
	NetCommand.nMpsX = m_DesX;
	NetCommand.nMpsY = m_DesY;
		
	POINT	POff[8] = 
	{
		{0, 32},
		{-16, 32},
		{-16, 0},
		{-16, -32},
		{0, -32},
		{16, -32},
		{16, 0},
		{16, 32},
	};
	int nMaxCount = MAX_BROADCAST_COUNT;
	CURREGION.BroadCast(&NetCommand, sizeof(NetCommand), nMaxCount, m_MapX, m_MapY);
	for (int i= 0; i < 8; i++)
	{
		if (CONREGIONIDX(i) == -1)
			continue;
		CONREGION(i).BroadCast(&NetCommand, sizeof(NetCommand), nMaxCount, m_MapX - POff[i].x, m_MapY - POff[i].y);
	}
#endif

#ifndef _SERVER
		m_ClientDoing = cdo_jump;
#endif

	m_Frames.nTotalFrame = m_JumpStep;
	m_Frames.nCurrentFrame = 0;	
}

BOOL KNpc::OnJump()
{
#ifdef _SERVER
	if (m_CurrentAdditionalAttrib[288] > 0 && !m_CurrentAdditionalAttrib[317])
	{
		DoStand();
		m_Height = 0;
		m_ProcessAI = 1;
		return FALSE;
	}
#endif
	ServeJump(m_CurrentJumpSpeed);
	if (WaitForFrame())
	{
		DoStand();
		m_ProcessAI	= 1;
		return FALSE;
	}
	return TRUE;
}

BOOL KNpc::WaitForFrame()
{
	m_Frames.nCurrentFrame++;
	if (m_Frames.nCurrentFrame < m_Frames.nTotalFrame)
	{
		return FALSE;
	}
	m_Frames.nCurrentFrame = 0;
	return TRUE;
}

BOOL KNpc::IsReachFrame(int nPercent)
{
	if (m_Frames.nCurrentFrame == m_Frames.nTotalFrame * nPercent / 100)
	{
		return TRUE;
	}
	return FALSE;
}

//客户端从网络得到的NpcSettingIdx是包含高16位Npc的模板号与低16位为等级
void KNpc::Load(int nNpcSettingIdx, int nLevel)
{
	m_PathFinder.Init(m_Index);
	if (nLevel <= 0) 
	{
		nLevel = 1;
	}

#ifndef _SERVER
	char	szNpcTypeName[32];
#endif
	if (nNpcSettingIdx <= -1 && nNpcSettingIdx >= -6)
	{
		m_NpcSettingIdx = nNpcSettingIdx;
		m_Level = nLevel;
#ifndef _SERVER
		if (nNpcSettingIdx == PLAYER_MALE_NPCTEMPLATEID)
		{
			strcpy(szNpcTypeName, "男主角");
			m_StandFrame = NpcSet.GetPlayerStandFrame(TRUE);
			m_WalkFrame = NpcSet.GetPlayerWalkFrame(TRUE);
			m_RunFrame = NpcSet.GetPlayerRunFrame(TRUE);
		}
		else
		{
			strcpy(szNpcTypeName, "女主角");
			m_StandFrame = NpcSet.GetPlayerStandFrame(FALSE);
			m_WalkFrame = NpcSet.GetPlayerWalkFrame(FALSE);
			m_RunFrame = NpcSet.GetPlayerRunFrame(FALSE);
		}
#endif
		//		TODO: Load Player Data;
		m_WalkSpeed = NpcSet.GetPlayerWalkSpeed();
		m_RunSpeed = NpcSet.GetPlayerRunSpeed();
		m_AttackFrame = NpcSet.GetPlayerAttackFrame();
		m_CastFrame = NpcSet.GetPlayerCastFrame();
		m_HurtFrame	= NpcSet.GetPlayerHurtFrame();
	}
	else
	{
		GetNpcCopyFromTemplate(nNpcSettingIdx, nLevel);

#ifndef _SERVER	
		g_NpcSetting.GetString(nNpcSettingIdx + 2, "NpcResType", "", szNpcTypeName, sizeof(szNpcTypeName));
		if (!szNpcTypeName[0])
		{
			g_NpcKindFile.GetString(2, "人物名称", "", szNpcTypeName, sizeof(szNpcTypeName));//如果没找到，用第一个npc代替
		}
		g_NpcSetting.GetInteger(nNpcSettingIdx + 2, "AIMode", 12, &m_AiMode);
		g_NpcSetting.GetInteger(nNpcSettingIdx + 2, "AIParam1", 12, &m_AiParam[0]);
		g_NpcSetting.GetInteger(nNpcSettingIdx + 2, "AIParam2", 12, &m_AiParam[1]);
		g_NpcSetting.GetInteger(nNpcSettingIdx + 2, "AIParam3", 12, &m_AiParam[2]);
		g_NpcSetting.GetInteger(nNpcSettingIdx + 2, "AIParam4", 12, &m_AiParam[3]);
		g_NpcSetting.GetInteger(nNpcSettingIdx + 2, "AIParam5", 12, &m_AiParam[4]);
		g_NpcSetting.GetInteger(nNpcSettingIdx + 2, "AIParam6", 12, &m_AiParam[5]);
		g_NpcSetting.GetInteger(nNpcSettingIdx + 2, "AIParam7", 12, &m_AiParam[6]);
		g_NpcSetting.GetInteger(nNpcSettingIdx + 2, "ActiveRadius", 12, &m_ActiveRadius);
		g_NpcSetting.GetInteger(nNpcSettingIdx + 2, "ClientOnly", 0, &m_bClientOnly);
		// 飞行类，11，12，17，用AiParam[6]保存策划设定高度
		// add by flying
		if (m_AiMode == 11 || m_AiMode == 12 || m_AiMode == 17)
			m_AiParam[6] = m_AiMode;
#endif
	}
#ifndef _SERVER
	m_DataRes.Init(szNpcTypeName, &g_NpcResList);
	m_DataRes.SetAction(m_ClientDoing);
	m_DataRes.SetRideHorse(m_bRideHorse);
	m_DataRes.SetArmor(m_ArmorType);
	m_DataRes.SetHelm(m_HelmType);
	m_DataRes.SetHorse(m_HorseType);
	m_DataRes.SetWeapon(m_WeaponType);
#endif
	m_CurrentCamp = m_Camp;
}

void KNpc::GetMpsPos(int *pPosX, int *pPosY)
{
#ifdef _SERVER
	SubWorld[m_SubWorldIndex].Map2Mps(m_RegionIndex, m_MapX, m_MapY, m_OffX, m_OffY, pPosX, pPosY);
#else
	SubWorld[m_SubWorldIndex].Map2Mps(m_RegionIndex, m_MapX, m_MapY, m_OffX, m_OffY, pPosX, pPosY);
//	KSubWorld::Map2Mps(C_REGION_X(m_RegionIndex), C_REGION_Y(m_RegionIndex), m_MapX, m_MapY, m_OffX, m_OffY, pPosX, pPosY);
#endif
}

BOOL	KNpc::SetActiveSkill(int nSkillIdx)
{
	if (nSkillIdx <= 0 || nSkillIdx >= MAX_NPCSKILL)
		return FALSE;

	if (!(m_SkillList.m_Skills[nSkillIdx].SkillId && m_SkillList.m_Skills[nSkillIdx].CurrentSkillLevel))
		return FALSE;

	m_ActiveSkillID = m_SkillList.m_Skills[nSkillIdx].SkillId;
	int nLevel = m_SkillList.m_Skills[nSkillIdx].SkillLevel;
	_ASSERT(m_ActiveSkillID < MAX_SKILL && nLevel < MAX_SKILLLEVEL && nLevel > 0);
	
	ISkill * pISkill =  g_SkillManager.GetSkill(m_ActiveSkillID, nLevel);
	if (pISkill)
    {
		m_CurrentAttackRadius = pISkill->GetAttackRadius();
    }
	return TRUE;
}

void KNpc::SetAuraSkill(int nSkillID)
{
	int nCurLevel = 0;
	if (nSkillID <= 0 || nSkillID >= MAX_SKILL) 
    {
        nSkillID = 0;
    }
	else
	{
		nCurLevel = m_SkillList.GetCurrentLevel(nSkillID);
		if (nCurLevel <= 0
#ifdef _SERVER
			|| (IsPlayer() && !m_SkillList.IsPlayerSkillLearned(nSkillID))
#endif
			)
        {
            nSkillID = 0;
        }
		else
		{
			_ASSERT(nSkillID < MAX_SKILL && nCurLevel < MAX_SKILLLEVEL);
			
			KSkill * pOrdinSkill = (KSkill *)g_SkillManager.GetSkill(nSkillID, nCurLevel);
            if (!pOrdinSkill || !pOrdinSkill->IsAura())
			{
				nSkillID  = 0;
			}
		}
	}
#ifdef _SERVER
	if (m_ActiveAuraID != nSkillID && !m_SkillList.m_bAutoAuraSkills)
		m_SkillList.ResetAuraSkillExp();
#endif
	m_ActiveAuraID = nSkillID;

#ifdef _SERVER
	if (m_ActiveAuraID)
	{
		int nStateSpecialId = 0;
		KSkill * pOrdinSkill = (KSkill *) g_SkillManager.GetSkill(nSkillID, nCurLevel);
		
		if (pOrdinSkill)
        {
			nStateSpecialId = pOrdinSkill->GetStateSpecailId();
        }
		
		if (nStateSpecialId) m_btStateInfo[m_nNextStatePos] = nStateSpecialId;
		if ((++m_nNextStatePos) >= MAX_NPC_RECORDER_STATE) m_nNextStatePos = 0;
		BroadCastState();
	}
	else
	{
		UpdateNpcStateInfo();
		BroadCastState();
	}
#endif

#ifndef _SERVER
	SKILL_CHANGEAURASKILL_COMMAND ChangeAuraMsg;
	ChangeAuraMsg.ProtocolType = c2s_changeauraskill;
	ChangeAuraMsg.m_nAuraSkill = m_ActiveAuraID;
	if (g_pClient)
		g_pClient->SendPackToServer(&ChangeAuraMsg, sizeof(SKILL_CHANGEAURASKILL_COMMAND));
#endif

}

BOOL KNpc::SetPlayerIdx(int nIdx)
{
	if (nIdx <= 0 || nIdx >= MAX_PLAYER)
		return FALSE;

	if (m_Kind != kind_player)
		return FALSE;

	m_nPlayerIdx = nIdx;
	return TRUE;
}

#ifdef _SERVER
// 只开放已实现的通用参数组合；护身和独立移速尚无可靠协议时明确拒绝。
BOOL KNpc::CanPolyMorph(int nType, BOOL bCanCast, int nSafeGuard, int nSpeed, int nSeconds, int nBuffTemplate)
{
	if (!IsPlayer() || nSafeGuard != 0 || nSpeed != -1 || (bCanCast != 0 && bCanCast != 1))
		return FALSE;
	if (nType == -1)
		return nSeconds == 0;
	int nMaxSeconds = 100 * 3600;
	if (nBuffTemplate)
	{
		const PLAYER_ITEM_BUFF_RULE* pRule = g_SkillManager.GetItemBuffRule(nBuffTemplate);
		if (!pRule || pRule->Permanent || pRule->StackTime || pRule->OfflineTime)
			return FALSE;
		nMaxSeconds = pRule->MaxDuration;
	}
	if (nType < 0 || nType >= 0x7FFF || nSeconds <= 0 || nSeconds > nMaxSeconds ||
		nType + 2 > g_NpcSetting.GetHeight())
		return FALSE;
	char szResource[128];
	g_NpcSetting.GetString(nType + 2, "NpcResType", "", szResource, sizeof(szResource));
	return szResource[0] != 0;
}

int KNpc::GetMorphType() const
{
	DWORD dwNow = (DWORD)time(NULL);
	if (m_nMorphType < 0 || m_dwMorphEndTime <= dwNow ||
		(m_dwMorphItemEndTime && m_dwMorphItemEndTime <= dwNow))
		return -1;
	if (m_nMorphBuffTemplate && !m_SkillList.GetPlayerSkillBuffTime(KSkillList::GetItemBuffStorageId(m_nMorphBuffTemplate)))
		return -1;
	return m_nMorphType;
}

BOOL KNpc::PolyMorph(int nType, BOOL bCanCast, int nSafeGuard, int nSpeed, int nSeconds, int nBuffTemplate, DWORD dwItemEndTime)
{
	if (!CanPolyMorph(nType, bCanCast, nSafeGuard, nSpeed, nSeconds, nBuffTemplate))
		return FALSE;
	if (nBuffTemplate && (nType < 0 ||
		!m_SkillList.GetPlayerSkillBuffTime(KSkillList::GetItemBuffStorageId(nBuffTemplate))))
		return FALSE;
	if (m_nMorphBuffTemplate && m_nMorphBuffTemplate != nBuffTemplate)
		m_SkillList.RemovePlayerSkillBuff(KSkillList::GetItemBuffStorageId(m_nMorphBuffTemplate));
	m_nMorphType = nType;
	m_bMorphCanCast = nType >= 0 ? bCanCast : TRUE;
	m_dwMorphEndTime = nType >= 0 ? (DWORD)time(NULL) + nSeconds : 0;
	m_nMorphBuffTemplate = nType >= 0 ? nBuffTemplate : 0;
	m_dwMorphItemEndTime = nType >= 0 ? dwItemEndTime : 0;
	// 当前客户端4B尾部flags=08、WORD=99由正式服太阳变身记录确认。
	if (m_RegionIndex >= 0 && m_SubWorldIndex >= 0)
	{
		NormalSync();
		if (m_nPlayerIdx > 0 && m_nPlayerIdx < MAX_PLAYER)
			SendMorphSync(Player[m_nPlayerIdx].m_nNetConnectIdx);
	}
	return TRUE;
}

BOOL KNpc::SendMorphSync(int nClient)
{
	if (!IsPlayer() || !g_pServer || nClient < 0)
		return FALSE;
	GAME_PLAYER_NORMAL_SYNC Sync;
	memset(&Sync, 0, sizeof(Sync));
	Sync.ProtocolType = s2c_syncplayermin;
	Sync.ID = m_dwID;
	Sync.RunSpeed = (BYTE)m_CurrentRunSpeed;
	Sync.AttackSpeed = (SHORT)m_CurrentAttackSpeed;
	Sync.CastSpeed = (SHORT)m_CurrentCastSpeed;
	Sync.HelmType = (BYTE)((m_HelmType & 31) << 3);
	Sync.ArmorType = (BYTE)((m_ArmorType & 31) << 3);
	Sync.WeaponType = (WORD)((m_WeaponType & 1023) << 6);
	Sync.HorseType = (BYTE)((m_HorseType & 31) << 3);
	Sync.ShoulderType = (BYTE)((m_ShoulderType & 31) << 3);
	Sync.RankID = (BYTE)m_btRankId;
	Sync.m_btSomeFlag = (BYTE)(Player[m_nPlayerIdx].m_cPK.GetNormalPKState() & 3);
	if (m_FightMode) Sync.m_btSomeFlag |= 0x04;
	if (Player[m_nPlayerIdx].m_bSleepMode) Sync.m_btSomeFlag |= 0x08;
	if (Player[m_nPlayerIdx].m_cTong.GetOpenFlag()) Sync.m_btSomeFlag |= 0x10;
	if (m_bRideHorse) Sync.m_btSomeFlag |= 0x20;
	// 4B +20 bit2 carries canCast; bit3 retains the movement override.
	Sync.AppearanceFlags = (BYTE)(0x08 | (m_bMorphCanCast ? 0x04 : 0));
	Sync.AppearanceType = (WORD)(GetMorphType() >= 0 ? GetMorphType() : 0x7FFF);
	return SUCCEEDED(g_pServer->PackDataToClient(nClient, &Sync, sizeof(Sync)));
}

BOOL KNpc::SendPositionSync(int nClient)
{
	if (m_SubWorldIndex < 0 || m_RegionIndex < 0)
		return FALSE;

	GAME_NPC_POSITION_SYNC Position;
	memset(&Position, 0, sizeof(Position));
	Position.ProtocolType = 0xF3;
	Position.ID = m_dwID;
	GetMpsPos((int*)&Position.MapX, (int*)&Position.MapY);
	Position.OffX = (WORD)m_OffX;
	Position.OffY = (WORD)m_OffY;
	// 正式服过图样本的三个保留字节；当前客户端不读取，不能推断用途。
	Position.unknown_1[0] = 1;
	Position.unknown_1[1] = 7;
	Position.unknown_1[2] = 0x80;
	Position.PositionSyncToken = SubWorld[m_SubWorldIndex].m_dwCurrentTime;
	return SUCCEEDED(g_pServer->PackDataToClient(nClient, (BYTE*)&Position, sizeof(Position)));
}

void KNpc::SendFreezeStateSync(int nClient)
{
	if (!g_pServer || !m_Index || !m_dwID || m_SubWorldIndex < 0 ||
		m_SubWorldIndex >= MAX_SUBWORLD || m_RegionIndex < 0)
		return;
	GAME_NPC_FREEZE_SYNC Sync = {};
	Sync.ProtocolType = 0xF8;
	Sync.Length = sizeof(Sync) - 1;
	Sync.SubType = 0x48;
	Sync.ID = m_dwID;
	Sync.State = m_FreezeState.nTime > 0 ? 1 : 0;
	if (nClient >= 0)
		g_pServer->PackDataToClient(nClient, &Sync, sizeof(Sync));
	else
	{
		const POINT Offsets[8] = {{0, 32}, {-16, 32}, {-16, 0}, {-16, -32},
			{0, -32}, {16, -32}, {16, 0}, {16, 32}};
		int nCount = MAX_PLAYER;
		CURREGION.BroadCast(&Sync, sizeof(Sync), nCount, m_MapX, m_MapY);
		for (int i = 0; i < 8; i++)
		{
			int nRegion = CURREGION.m_nConnectRegion[i];
			if (nRegion >= 0)
				SubWorld[m_SubWorldIndex].m_Region[nRegion].BroadCast(&Sync, sizeof(Sync),
					nCount, m_MapX - Offsets[i].x, m_MapY - Offsets[i].y);
		}
	}
}

void KNpc::SendItemBuffGraphics(int nClient)
{
	if (!IsPlayer() || !g_pServer || m_SubWorldIndex < 0 || m_RegionIndex < 0)
		return;
	DWORD Graphics[4];
	m_SkillList.GetItemBuffGraphics(Graphics);
	const POINT Offsets[8] = {{0, 32}, {-16, 32}, {-16, 0}, {-16, -32},
		{0, -32}, {16, -32}, {16, 0}, {16, 32}};
	for (int i = 0; i < 4; i++)
	{
		GAME_IB_STATE_GRAPHICS_SYNC Sync = {};
		Sync.ProtocolType = 0xF8;
		Sync.Length = sizeof(Sync) - 1;
		Sync.SubType = 4;
		Sync.Group = (BYTE)i;
		Sync.EntityId = m_dwID;
		Sync.Graphics = Graphics[i];
		if (nClient >= 0)
		{
			g_pServer->PackDataToClient(nClient, &Sync, sizeof(Sync));
			continue;
		}
		int nCount = MAX_PLAYER;
		CURREGION.BroadCast(&Sync, sizeof(Sync), nCount, m_MapX, m_MapY);
		for (int j = 0; j < 8; j++)
		{
			int nRegion = CURREGION.m_nConnectRegion[j];
			if (nRegion >= 0)
				SubWorld[m_SubWorldIndex].m_Region[nRegion].BroadCast(&Sync, sizeof(Sync),
					nCount, m_MapX - Offsets[j].x, m_MapY - Offsets[j].y);
		}
	}
}

BOOL KNpc::SendNpcColorSync(int nClient, BYTE Color)
{
	if (!g_pServer || nClient < 0 || !m_dwID)
		return FALSE;
	GAME_NPC_COLOR_SYNC Sync = {};
	Sync.ProtocolType = 0xDD;
	Sync.ID = m_dwID;
	Sync.Color = Color;
	return SUCCEEDED(g_pServer->PackDataToClient(nClient, &Sync, sizeof(Sync)));
}

BOOL KNpc::SendSyncData(int nClient)
{
	BOOL	bRet = FALSE;
	GAME_NPC_SYNC	NpcSync;
	memset(&NpcSync, 0, sizeof(NpcSync));

	NpcSync.ProtocolType		= (BYTE)s2c_syncnpc;
	NpcSync.m_btKind			= (BYTE)m_Kind;
	NpcSync.Camp				= (BYTE)m_Camp;
	NpcSync.CurrentCamp			= (BYTE)m_CurrentCamp;
	NpcSync.m_bySeries			= (BYTE)m_Series;
	NpcSync.OwnerId = m_dwSummonOwner;
	NpcSync.RebirthState = 128;
	if (IsPlayer() && m_nPlayerIdx > 0 && m_nPlayerIdx < MAX_PLAYER)
		NpcSync.RebirthState |= Player[m_nPlayerIdx].m_nRebirthCount;
	NpcSync.m_Doing				= (BYTE)m_Doing;
	if (m_CurrentLifeMax > 0)
		NpcSync.LifePerCent = (BYTE)((m_CurrentLife * 128LL + m_CurrentLifeMax - 1) / m_CurrentLifeMax);
	else
		NpcSync.LifePerCent		= 0;
	if (this->IsPlayer())
		NpcSync.m_btMenuState	= GetClientMenuState();
	else
		NpcSync.m_btMenuState	= 0;
	int nMpsX, nMpsY;
	GetMpsPos(&nMpsX, &nMpsY);
	NpcSync.MapX = (WORD)nMpsX;
	NpcSync.MapY = (WORD)nMpsY;
	NpcSync.MapHigh = (BYTE)(((nMpsX >> 16) & 15) | ((nMpsY >> 12) & 240));
	NpcSync.OffX = (WORD)m_OffX;
	NpcSync.OffY = (WORD)m_OffY;
	NpcSync.TargetX = NpcSync.SnapshotX = NpcSync.MapX;
	NpcSync.TargetY = NpcSync.SnapshotY = NpcSync.MapY;
	NpcSync.TargetHigh = NpcSync.SnapshotHigh = NpcSync.MapHigh;
	NpcSync.LifeMax = m_CurrentLifeMax;
	NpcSync.ID					= m_dwID;
	NpcSync.NpcSettingIdx		= MAKELONG(m_Level, m_NpcSettingIdx);

//	NpcSync.NpcEnchant			= (WORD)m_NpcEnchant;
	// 蓝怪类型使用独立D2，在创建4C成功后同步。

	strncpy(NpcSync.m_szName, Name, 31);
	NpcSync.m_wLength			= offsetof(GAME_NPC_SYNC, m_szName) - 1 + strlen(NpcSync.m_szName) + 3;

	if (SUCCEEDED(g_pServer->PackDataToClient(nClient, (BYTE*)&NpcSync, NpcSync.m_wLength + 1)))
	{
		//printf("Packing sync data ok...\n");
		bRet = TRUE;
	}
	else
	{
		printf("Packing sync data failed...\n");
		return FALSE;
	}
	g_DebugLog("[Sync]%d:%s<%d> request to %d. size:%d", SubWorld[m_SubWorldIndex].m_dwCurrentTime, Name, m_Kind, nClient, NpcSync.m_wLength + 1);
	if (m_Kind == kind_normal && m_nHardNpcAttrib >= 0 && !SendHardNpcSync(nClient))
		return FALSE;
	// 正式服NPC创建顺序为4C、可选D2、DD；DD=0覆盖偏色，保留蓝怪身份。
	if (!IsPlayer() && !SendNpcColorSync(nClient, 0))
		return FALSE;

	if (IsPlayer())
	{
		GAME_PLAYER_SYNC	PlayerSync;
		memset(&PlayerSync, 0, sizeof(PlayerSync));
		PlayerSync.m_wLength = sizeof(PlayerSync) - 1;

		PlayerSync.ProtocolType		= (BYTE)s2c_syncplayer;
		PlayerSync.ID				= m_dwID;
		PlayerSync.Portrait			= Player[m_nPlayerIdx].m_btPortrait;
		PlayerSync.ArmorType		= (BYTE)((m_ArmorType & 31) << 3);
		PlayerSync.AttackSpeed		= (SHORT)m_CurrentAttackSpeed;
		PlayerSync.CastSpeed		= (SHORT)m_CurrentCastSpeed;
		PlayerSync.HelmType			= (BYTE)((m_HelmType & 31) << 3);
		PlayerSync.HorseType		= (BYTE)((m_HorseType & 31) << 3);
		PlayerSync.ShoulderType = (BYTE)((m_ShoulderType & 31) << 3);
		PlayerSync.RunSpeed			= (BYTE)m_CurrentRunSpeed;
		PlayerSync.WalkSpeed		= (BYTE)m_CurrentWalkSpeed;
		PlayerSync.WeaponType		= (WORD)((m_WeaponType & 1023) << 6);
		PlayerSync.RankID			= (BYTE)m_btRankId;
		PlayerSync.m_btSomeFlag = (BYTE)(Player[m_nPlayerIdx].m_cPK.GetNormalPKState() & 3);
		if (m_FightMode)
			PlayerSync.m_btSomeFlag |= 0x04;
		if (Player[m_nPlayerIdx].m_bSleepMode)
			PlayerSync.m_btSomeFlag |= 0x08;
		if (Player[m_nPlayerIdx].m_cTong.GetOpenFlag())
			PlayerSync.m_btSomeFlag |= 0x10;
		if (m_bRideHorse)
			PlayerSync.m_btSomeFlag |= 0x20;

		if (SUCCEEDED(g_pServer->PackDataToClient(nClient, (BYTE*)&PlayerSync, sizeof(GAME_PLAYER_SYNC))))
		{
			//printf("Packing player sync data ok...\n");
			bRet = TRUE;
		}
		else
		{
			printf("Packing player sync data failed...\n");
			return FALSE;
		}
		if (GetMorphType() >= 0)
			SendMorphSync(nClient);
		// Entity creation must precede effects, including nearby entrants and map changes.
		SendItemBuffGraphics(nClient);
		// 人物外观初始化会重置附属状态，宠物必须排在4C、4A之后。
		// 初次登录等44和装备等初始化完成，在STEP_SYNC_END统一创建。
		if (nClient != Player[m_nPlayerIdx].m_nNetConnectIdx || Player[m_nPlayerIdx].m_bFinishLoading)
			Player[m_nPlayerIdx].SendPetSyncData(nClient, TRUE);
	}
	if (bRet)
		SendFreezeStateSync(nClient);
	return bRet;
}

// 平时数据的同步
void KNpc::NormalSync()
{
	if (m_Doing == do_revive || m_Doing == do_death || !m_Index || m_RegionIndex < 0)
		return;

	GAME_NPC_NORMAL_SYNC NpcSync;
	memset(&NpcSync, 0, sizeof(NpcSync));
	// 当前客户端 0x4D 的 +1 为国战状态，普通场景保持关闭。
	NpcSync.WarState = 0;
	NpcSync.LifeMax = m_CurrentLifeMax;
	int	nMpsX, nMpsY;

	GetMpsPos(&nMpsX, &nMpsY);

	NpcSync.ProtocolType = (BYTE)s2c_syncnpcmin;
	NpcSync.ID = m_dwID;
	// 当前客户端的增量生命比例以2048为分母，11位全零表示满血。
	int nLifePerCent = GetSyncLifeRatio();
	NpcSync.LifePerCent = (BYTE)nLifePerCent;
	NpcSync.Camp = (BYTE)((nLifePerCent >> 3) & 0xE0);

	NpcSync.MapX = nMpsX;
	NpcSync.MapY = nMpsY;

	NpcSync.Camp |= (BYTE)(m_CurrentCamp & 15);
	NpcSync.Doing = (BYTE)m_Doing;

	// 由于同步数据每次同步的很少，所以上限就是MAX_PLAYER
	POINT	POff[8] = 
	{
		{0, 32},
		{-16, 32},
		{-16, 0},
		{-16, -32},
		{0, -32},
		{16, -32},
		{16, 0},
		{16, 32},
	};
	int nMaxCount = MAX_PLAYER;//MAX_BROADCAST_COUNT;
	CURREGION.BroadCast(&NpcSync, sizeof(GAME_NPC_NORMAL_SYNC), nMaxCount, m_MapX, m_MapY);
	int j;
	for (j = 0; j < 8; j++)
	{
		int nConRegion = CURREGION.m_nConnectRegion[j];
		if (nConRegion == -1)
			continue;
		_ASSERT(m_SubWorldIndex >= 0 && nConRegion >= 0);
		SubWorld[m_SubWorldIndex].m_Region[nConRegion].BroadCast((BYTE*)&NpcSync, sizeof(GAME_NPC_NORMAL_SYNC), nMaxCount, m_MapX - POff[j].x, m_MapY - POff[j].y);
	}

	if (IsPlayer())
	{
		Player[m_nPlayerIdx].SendPetSyncData(Player[m_nPlayerIdx].m_nNetConnectIdx, FALSE);
		GAME_PLAYER_NORMAL_SYNC PlayerSync;
		memset(&PlayerSync, 0, sizeof(PlayerSync));

		PlayerSync.ProtocolType	= (BYTE)s2c_syncplayermin;
		PlayerSync.ID			= m_dwID;
		PlayerSync.AttackSpeed	= (SHORT)m_CurrentAttackSpeed;
		PlayerSync.CastSpeed	= (SHORT)m_CurrentCastSpeed;
		PlayerSync.RunSpeed		= (BYTE)m_CurrentRunSpeed;
		PlayerSync.HelmType		= (BYTE)((m_HelmType & 31) << 3);
		PlayerSync.ArmorType	= (BYTE)((m_ArmorType & 31) << 3);
		PlayerSync.WeaponType	= (WORD)((m_WeaponType & 1023) << 6);
		PlayerSync.HorseType	= (BYTE)((m_HorseType & 31) << 3);
		PlayerSync.ShoulderType = (BYTE)((m_ShoulderType & 31) << 3);
		PlayerSync.RankID		= (BYTE)m_btRankId;

		// Current client 0x4B: two PK bits, then fight, sleep, guild and ride flags.
		PlayerSync.m_btSomeFlag = (BYTE)(Player[m_nPlayerIdx].m_cPK.GetNormalPKState() & 3);
		if (m_FightMode)
			PlayerSync.m_btSomeFlag |= 0x04;
		if (Player[m_nPlayerIdx].m_bSleepMode)
			PlayerSync.m_btSomeFlag |= 0x08;
		if (Player[m_nPlayerIdx].m_cTong.GetOpenFlag())
			PlayerSync.m_btSomeFlag |= 0x10;
		if (m_bRideHorse)
			PlayerSync.m_btSomeFlag |= 0x20;

		// 当前客户端将 0x7FFF 解释为 -1，恢复角色本身形象。
		// 不能使用零值占位，否则会选中 NPC 资源的第 0 号形象。
		// 4B +20 bit2 carries canCast; bit3 retains the movement override.
		PlayerSync.AppearanceFlags = (BYTE)(0x08 | (m_bMorphCanCast ? 0x04 : 0));
		PlayerSync.AppearanceType = (WORD)(GetMorphType() >= 0 ? GetMorphType() : 0x7FFF);

		int nMaxCount = MAX_PLAYER;//MAX_BROADCAST_COUNT;
		CURREGION.BroadCast(&PlayerSync, sizeof(GAME_PLAYER_NORMAL_SYNC), nMaxCount, m_MapX, m_MapY);
		for (j = 0; j < 8; j++)
		{
			int nConRegion = CURREGION.m_nConnectRegion[j];
			if (nConRegion == -1)
				continue;
			SubWorld[m_SubWorldIndex].m_Region[nConRegion].BroadCast((BYTE*)&PlayerSync, sizeof(GAME_PLAYER_NORMAL_SYNC), nMaxCount, m_MapX - POff[j].x, m_MapY - POff[j].y);
		}

		GAME_NPC_PLAYER_NORMAL_SYNC	sSync;
		memset(&sSync, 0, sizeof(sSync));
		sSync.ProtocolType = s2c_syncnpcminplayer;
		sSync.m_dwNpcID = m_dwID;
		sSync.m_dwMapX = nMpsX;
		sSync.m_dwMapY = nMpsY;
		sSync.m_wOffX = m_OffX;
		sSync.m_wOffY = m_OffY;
		g_pServer->PackDataToClient(Player[m_nPlayerIdx].m_nNetConnectIdx, (BYTE*)&sSync, sizeof(sSync));
	}
	SendFreezeStateSync();
}

void KNpc::BroadCastRevive(int nType)
{
	if (!IsPlayer())
		return;

	if (m_RegionIndex < 0)
		return;

	GAME_NPC_REVIVE_SYNC	NpcReviveSync;
	memset(&NpcReviveSync, 0, sizeof(NpcReviveSync));
	NpcReviveSync.ProtocolType = s2c_playerrevive;
	NpcReviveSync.ID = m_dwID;
	NpcReviveSync.Type = (BYTE)nType;

	POINT	POff[8] = 
	{
		{0, 32},
		{-16, 32},
		{-16, 0},
		{-16, -32},
		{0, -32},
		{16, -32},
		{16, 0},
		{16, 32},
	};
	int nMaxCount = MAX_BROADCAST_COUNT;
	CURREGION.BroadCast((BYTE*)&NpcReviveSync, sizeof(NpcReviveSync), nMaxCount, m_MapX, m_MapY);
	int j;
	for (j = 0; j < 8; j++)
	{
		int nConRegion = CURREGION.m_nConnectRegion[j];
		if (nConRegion == -1)
			continue;
		SubWorld[m_SubWorldIndex].m_Region[nConRegion].BroadCast((BYTE*)&NpcReviveSync, sizeof(NpcReviveSync), nMaxCount, m_MapX - POff[j].x, m_MapY - POff[j].y);
	}
}

int	KNpc::GetPlayerIdx()
{
	if (m_Kind != kind_player)
		return 0;
	return m_nPlayerIdx;
}

#endif

#ifndef _SERVER
#include "scene/KScenePlaceC.h"

int KNpc::PaintInfo(int nHeightOffset, bool bSelect, int nFontSize, DWORD dwBorderColor)
{
	int nMpsX, nMpsY;
	GetMpsPos(&nMpsX, &nMpsY);
	DWORD	dwColor;
	int nHeightOff = nHeightOffset + nFontSize + 1;
	
	if (m_Kind == kind_player)
	{
		switch(m_CurrentCamp)
		{
		case camp_begin:
			dwColor = 0xffffffff;
			break;
		case camp_justice:
			dwColor = 0xff000000 | (255 << 16) | (168 << 8) | 94;
			break;
		case camp_evil:
			dwColor = 0xff000000 | (255 << 16) | (146 << 8) | 255;
			break;
		case camp_balance:
			dwColor = 0xff000000 | (85 << 16) | (255 << 8) | 145;
			break;
		case camp_free:
			dwColor = 0xff000000 | (255 << 16);
			break;
		default:
			dwColor = 0xffff00ff;
			break;
/*		case camp_animal:
			dwColor = 
			break;
		case camp_event:
			break;*/
		}
		
		char	szString[128];
		strcpy(szString, Name);
		if (m_FreezeState.nTime || m_PoisonState.nTime || m_ConfuseState.nTime || m_StunState.nTime)
		{
			strcat(szString, "(");
			if (m_FreezeState.nTime)
				strcat(szString, "冰");
			if (m_PoisonState.nTime)
				strcat(szString, "毒");
			if (m_ConfuseState.nTime)
				strcat(szString, "乱");
			if (m_StunState.nTime)
				strcat(szString, "晕");
			strcat(szString, ")");
		}
		g_pRepresent->OutputText(nFontSize, szString, KRF_ZERO_END, nMpsX - nFontSize * g_StrLen(Name) / 4, nMpsY, dwColor, 0, nHeightOff, dwBorderColor);
		nHeightOffset += nFontSize + 1;
	}
	else if (m_Kind == kind_dialoger)
	{
		dwColor = 0xffffffff;
		g_pRepresent->OutputText(nFontSize, Name, KRF_ZERO_END, nMpsX - nFontSize * g_StrLen(Name) / 4, nMpsY, dwColor, 0, nHeightOff, dwBorderColor);
		nHeightOffset += nFontSize + 1;
	}
	else if (bSelect)
	{
		if (this->m_cGold.GetGoldType() == 0)
			dwColor = 0xffffffff;
		else
			dwColor = 0xffebb200;	// 金色
		g_pRepresent->OutputText(nFontSize, Name, KRF_ZERO_END, nMpsX - nFontSize * g_StrLen(Name) / 4, nMpsY, dwColor, 0, nHeightOff, dwBorderColor);
		nHeightOffset += nFontSize + 1;
	}
	
#ifdef SWORDONLINE_SHOW_DBUG_INFO
	if (Player[CLIENT_PLAYER_INDEX].m_DebugMode)
	{
		char szNameID[50];
		sprintf(szNameID,"[%d]", m_dwID);
		g_pRepresent->OutputText(12, szNameID, KRF_ZERO_END, nMpsX, nMpsY + 20, 0xfff0fff0, 0, m_Height);
	}
	
	if (Player[CLIENT_PLAYER_INDEX].m_nIndex == m_Index && Player[CLIENT_PLAYER_INDEX].m_DebugMode)
	{
		char	szMsg[256];
		int nCount[9];
		for (int i = 0; i < 9; i++)
			nCount[i] = 0;
		if (LEFTUPREGIONIDX >= 0)
			nCount[0] = LEFTUPREGION.m_NpcList.GetNodeCount();
		if (UPREGIONIDX >= 0)
			nCount[1] = UPREGION.m_NpcList.GetNodeCount();
		if (RIGHTUPREGIONIDX >= 0)
			nCount[2] = RIGHTUPREGION.m_NpcList.GetNodeCount();
		if (LEFTREGIONIDX >= 0)
			nCount[3] = LEFTREGION.m_NpcList.GetNodeCount();
		if (m_RegionIndex >= 0)
			nCount[4] = CURREGION.m_NpcList.GetNodeCount();
		if (RIGHTREGIONIDX >= 0)
			nCount[5] = RIGHTREGION.m_NpcList.GetNodeCount();
		if (LEFTDOWNREGIONIDX >= 0)
			nCount[6] = LEFTDOWNREGION.m_NpcList.GetNodeCount();
		if (DOWNREGIONIDX >= 0)
			nCount[7] = DOWNREGION.m_NpcList.GetNodeCount();
		if (RIGHTDOWNREGIONIDX >= 0)
			nCount[8] = RIGHTDOWNREGION.m_NpcList.GetNodeCount();
		
		int nPosX, nPosY;
		GetMpsPos(&nPosX, &nPosY);
		sprintf(szMsg,
			"NpcID:%d  Life:%d\nRegionIndex:%d Pos:%d,%d\nPlayerNumber:%d\n"
			"NpcNumber:\n%02d,%02d,%02d\n%02d,%02d,%02d\n%02d,%02d,%02d",
			m_dwID,
			m_CurrentLife,			
			m_RegionIndex,
			m_MapX,
			m_MapY,
			CURREGION.m_PlayerList.GetNodeCount(),
			nCount[0], nCount[1], nCount[2],
			nCount[3], nCount[4], nCount[5],
			nCount[6], nCount[7], nCount[8]			
			);
		
		g_pRepresent->OutputText(12, szMsg, -1, 320, 40, 0xffffffff);

	}
#endif

	return nHeightOffset;
}

int	KNpc::PaintChat(int nHeightOffset)
{
	if (m_Kind != kind_player)
		return nHeightOffset;
	if (m_nChatContentLen <= 0)
		return nHeightOffset;
	if (m_nChatNumLine <= 0)
		return nHeightOffset;

	int nFontSize = 12;
	int					nWidth, nHeight;
	int					nMpsX, nMpsY;
	KRUShadow			sShadow;
	KOutputTextParam	sParam;
	sParam.BorderColor = 0;

	sParam.nNumLine = m_nChatNumLine;

	nWidth = m_nChatFontWidth * nFontSize / 2;
	nHeight = sParam.nNumLine * (nFontSize + 1);

	nWidth += 6;	//为了好看
	nHeight += 5;	//为了好看


	GetMpsPos(&nMpsX, &nMpsY);
	sParam.nX = nMpsX - nWidth / 2;
	sParam.nY = nMpsY;
	sParam.nZ = nHeightOffset + nHeight;
	sParam.Color = SHOW_CHAT_COLOR;
	sParam.nSkipLine = 0;
	sParam.nVertAlign = 0;

	sShadow.oPosition.nX = sParam.nX;
	sShadow.oPosition.nX -= 3;	//为了好看
	sShadow.oPosition.nY = sParam.nY;
	sShadow.oPosition.nZ = sParam.nZ;
	sShadow.oEndPos.nX = sParam.nX + nWidth;
	sShadow.oEndPos.nX += 2;	//为了好看
	sShadow.oEndPos.nY = sParam.nY;
	sShadow.oEndPos.nZ = sParam.nZ - nHeight;
	//sShadow.Color.Color_dw = 0x00FFFF00;
	//g_pRepresent->DrawPrimitives(1, &sShadow, RU_T_RECT, false);

	sShadow.Color.Color_dw = 0x14000000;
	//g_pRepresent->DrawPrimitives(1, &sShadow, RU_T_SHADOW, false);
	
	sParam.bPicPackInSingleLine = true;
	g_pRepresent->OutputRichText(nFontSize, &sParam, m_szChatBuffer, m_nChatContentLen, nWidth);

	return sParam.nZ;
}

#include "../../Engine/Src/Text.h"
int	KNpc::SetChatInfo(const char* Name, const char* pMsgBuff, unsigned short nMsgLength)
{
	int nFontSize = 12;

	char szChatBuffer[MAX_SENTENCE_LENGTH];

	memset(szChatBuffer, 0, sizeof(szChatBuffer));

	if (nMsgLength)
	{
		int nOffset = 0;
		if (pMsgBuff[0] != KTC_TAB)
		{
			szChatBuffer[nOffset] = (char)KTC_COLOR;
			nOffset++;
			szChatBuffer[nOffset] = (char)0xFF;
			nOffset++;
			szChatBuffer[nOffset] = (char)0xFF;
			nOffset++;
			szChatBuffer[nOffset] = (char)0x00;
			nOffset++;
			strncpy(szChatBuffer + nOffset, Name, 32);
			nOffset += strlen(Name);
			szChatBuffer[nOffset] = ':';
			nOffset++;
			szChatBuffer[nOffset] = (char)KTC_COLOR_RESTORE;
			nOffset++;
		}
		else
		{
			pMsgBuff ++;
			nMsgLength --;
		}

		if (nMsgLength)
		{
			memcpy(szChatBuffer + nOffset, pMsgBuff, nMsgLength);
			nOffset += nMsgLength;

			memset(m_szChatBuffer, 0, sizeof(m_szChatBuffer));
			m_nChatContentLen = MAX_SENTENCE_LENGTH;
			TGetLimitLenEncodedString(szChatBuffer, nOffset, nFontSize, SHOW_CHAT_WIDTH,
				m_szChatBuffer, m_nChatContentLen, 2, true);

			m_nChatNumLine = TGetEncodedTextLineCount(m_szChatBuffer, m_nChatContentLen, SHOW_CHAT_WIDTH, m_nChatFontWidth, nFontSize, 0, 0, true);
			if (m_nChatNumLine >= 2)
				m_nChatNumLine = 2;
			m_nCurChatTime = IR_GetCurrentTime();
			return true;
		}
	}
	return false;
}

int	KNpc::PaintLife(int nHeightOffset, bool bSelect)
{
	if (!bSelect &&
		(m_Kind != kind_player &&
		m_Kind != kind_partner)
		)
		return nHeightOffset;

	if (m_CurrentLifeMax <= 0)
		return nHeightOffset;

	if (relation_enemy == NpcSet.GetRelation(m_Index, Player[CLIENT_PLAYER_INDEX].m_nIndex) &&
		(m_Kind == kind_player ||
		 m_Kind == kind_partner)
		)
		return nHeightOffset;		//有敌对关系的玩家不显示生命

	int	nMpsX, nMpsY;
	GetMpsPos(&nMpsX, &nMpsY);
	int nWid = SHOW_LIFE_WIDTH;
	int nHei = SHOW_LIFE_HEIGHT;
	KRUShadow	Blood;
	int nX = m_CurrentLife * 100 / m_CurrentLifeMax;
	if (nX >= 50)
	{
		Blood.Color.Color_b.r = 0;
		Blood.Color.Color_b.g = 255;
		Blood.Color.Color_b.b = 0;
	}
	else if (nX >= 25)
	{
		Blood.Color.Color_b.r = 255;
		Blood.Color.Color_b.g = 255;
		Blood.Color.Color_b.b = 0;
	}
	else
	{
		Blood.Color.Color_b.r = 255;
		Blood.Color.Color_b.g = 0;
		Blood.Color.Color_b.b = 0;
	}
	Blood.Color.Color_b.a = 0;
	Blood.oPosition.nX = nMpsX - nWid / 2;
	Blood.oPosition.nY = nMpsY;
	Blood.oPosition.nZ = nHeightOffset + nHei;
	Blood.oEndPos.nX = Blood.oPosition.nX + nWid * nX / 100;
	Blood.oEndPos.nY = nMpsY;
	Blood.oEndPos.nZ = nHeightOffset;
	g_pRepresent->DrawPrimitives(1, &Blood, RU_T_SHADOW, FALSE);

	Blood.Color.Color_b.r = 128;
	Blood.Color.Color_b.g = 128;
	Blood.Color.Color_b.b = 128;
	Blood.oPosition.nX = Blood.oEndPos.nX;
	Blood.oEndPos.nX = nMpsX + nWid / 2;
	g_pRepresent->DrawPrimitives(1, &Blood, RU_T_SHADOW, FALSE);
	
	return nHeightOffset + nHei;
}

int	KNpc::PaintMana(int nHeightOffset)
{
	if (m_Kind != kind_player &&
		m_Kind != kind_partner)
		return nHeightOffset;

	if (m_CurrentManaMax <= 0)
		return nHeightOffset;

	return nHeightOffset;

	int	nMpsX, nMpsY;
	GetMpsPos(&nMpsX, &nMpsY);
	int nWid = 38;
	int nHei = 5;
	KRUShadow	Blood;
	int nX = m_CurrentMana * 100 / m_CurrentManaMax;
	if (nX >= 50)
	{
		Blood.Color.Color_b.r = 0;
		Blood.Color.Color_b.g = 0;
		Blood.Color.Color_b.b = 255;
	}
	else if (nX >= 25)
	{
		Blood.Color.Color_b.r = 255;
		Blood.Color.Color_b.g = 255;
		Blood.Color.Color_b.b = 0;
	}
	else
	{
		Blood.Color.Color_b.r = 255;
		Blood.Color.Color_b.g = 0;
		Blood.Color.Color_b.b = 0;
	}
	Blood.Color.Color_b.a = 0;
	Blood.oPosition.nX = nMpsX - nWid / 2;
	Blood.oPosition.nY = nMpsY;
	Blood.oPosition.nZ = nHeightOffset + nHei;
	Blood.oEndPos.nX = Blood.oPosition.nX + nWid * nX / 100;
	Blood.oEndPos.nY = nMpsY;
	Blood.oEndPos.nZ = nHeightOffset;
	g_pRepresent->DrawPrimitives(1, &Blood, RU_T_SHADOW, FALSE);

	Blood.Color.Color_b.r = 255;
	Blood.Color.Color_b.g = 255;
	Blood.Color.Color_b.b = 255;
	Blood.oPosition.nX = Blood.oEndPos.nX;
	Blood.oEndPos.nX = nMpsX + nWid / 2;
	g_pRepresent->DrawPrimitives(1, &Blood, RU_T_SHADOW, FALSE);
	
	return nHeightOffset + nHei;
}

void KNpc::Paint()
{
	if (m_ResDir != m_Dir)
	{
		int nDirOff = m_Dir - m_ResDir;
		if (nDirOff > 32)
			nDirOff -= 64;
		else if (nDirOff < - 32)
			nDirOff += 64;
		m_ResDir += nDirOff / 2;
		if (m_ResDir >= 64)
			m_ResDir -= 64;
		if (m_ResDir < 0)
			m_ResDir += 64;
	}
	m_DataRes.Draw(m_Index, m_ResDir, m_Frames.nTotalFrame, m_Frames.nCurrentFrame);

	int nHeight = GetNpcPate() + GetNpcPatePeopleInfo();
	DrawMenuState(nHeight);
}
#endif

//--------------------------------------------------------------------------
//	功能：增加基本最大生命点
//--------------------------------------------------------------------------
void	KNpc::AddBaseLifeMax(int nLife)
{
	m_LifeMax += nLife;
	m_CurrentLifeMax = m_LifeMax;
}

//--------------------------------------------------------------------------
//	功能：增加当前最大生命点
//--------------------------------------------------------------------------
void	KNpc::AddCurLifeMax(int nLife)
{
	m_CurrentLifeMax += nLife;
}


//--------------------------------------------------------------------------
//	功能：增加基本最大体力点
//--------------------------------------------------------------------------
void	KNpc::AddBaseStaminaMax(int nStamina)
{
	m_StaminaMax += nStamina;
	m_CurrentStaminaMax = m_StaminaMax;
}

//--------------------------------------------------------------------------
//	功能：增加当前最大体力点
//--------------------------------------------------------------------------
void	KNpc::AddCurStaminaMax(int nStamina)
{
	m_CurrentStaminaMax += nStamina;
}

//--------------------------------------------------------------------------
//	功能：增加基本最大内力点
//--------------------------------------------------------------------------
void	KNpc::AddBaseManaMax(int nMana)
{
	m_ManaMax += nMana;
	m_CurrentManaMax = m_ManaMax;
}

//--------------------------------------------------------------------------
//	功能：增加当前最大内力点
//--------------------------------------------------------------------------
void	KNpc::AddCurManaMax(int nMana)
{
	m_CurrentManaMax += nMana;
}

/*
//--------------------------------------------------------------------------
//	功能：重新计算生命回复速度
//--------------------------------------------------------------------------
void	KNpc::ResetLifeReplenish()
{
	m_LifeReplenish = (m_Level + 5) / 6;
	m_CurrentLifeReplenish = m_LifeReplenish;
}
*/

/*
//--------------------------------------------------------------------------
//	功能：计算当前最大生命点
//--------------------------------------------------------------------------
void	KNpc::CalcCurLifeMax()
{
}
*/

/*
//--------------------------------------------------------------------------
//	功能：计算当前最大体力点
//--------------------------------------------------------------------------
void	KNpc::CalcCurStaminaMax()
{
	m_CurrentStaminaMax = m_StaminaMax;		// 还需要加上 装备、技能、药物（临时）等的影响
}
*/

/*
//--------------------------------------------------------------------------
//	功能：计算当前最大内力点
//--------------------------------------------------------------------------
void	KNpc::CalcCurManaMax()
{
	m_CurrentManaMax = m_ManaMax;			// 还需要加上 装备、技能、药物（临时）等的影响
}
*/

//--------------------------------------------------------------------------
//	功能：计算当前生命回复速度
//--------------------------------------------------------------------------
void	KNpc::CalcCurLifeReplenish()
{
	m_CurrentLifeReplenish = m_LifeReplenish;	// 与角色系别、角色等级和是否使用药剂、技能和魔法装备有关
}

void	KNpc::Remove()
{
/*	m_LoopFrames = 0;
	m_Index = 0;
	m_PlayerIdx = -1;
	m_Kind = 0;
	m_dwID = 0;
	Name[0] = 0;*/
	Init();
#ifndef _SERVER
	m_DataRes.Remove(m_Index);
#endif
}

#ifndef _SERVER
void	KNpc::RemoveRes()
{
	m_DataRes.Remove(m_Index);
}
#endif
//--------------------------------------------------------------------------
//	功能：设定此 npc 的五行属性（内容还没完成）not end
//--------------------------------------------------------------------------
void	KNpc::SetSeries(int nSeries)
{
	if (nSeries >= series_metal && nSeries < series_num)
		m_Series = nSeries;
	else
		m_Series = series_metal;
}

#ifdef _SERVER
// Replay active states needed by the client after it acknowledges login initialization.
// Stored state attributes are inverse values for removal; sending must not reapply them.
void KNpc::SyncStateSkillEffects()
{
	if (!g_pServer || !IsPlayer() || m_nPlayerIdx <= 0 || m_nPlayerIdx >= MAX_PLAYER ||
		Player[m_nPlayerIdx].m_nIndex != m_Index || !Player[m_nPlayerIdx].m_bFinishLoading ||
		!Player[m_nPlayerIdx].m_bClientSyncReady ||
		Player[m_nPlayerIdx].m_nNetConnectIdx < 0)
		return;

	for (KStateNode* pNode = (KStateNode*)m_StateSkillList.GetHead(); pNode;
		pNode = (KStateNode*)pNode->GetNext())
	{
		if (pNode->m_SkillID <= 0 || pNode->m_SkillID >= MAX_SKILL ||
			pNode->m_Level <= 0 || pNode->m_Level >= MAX_SKILLLEVEL)
			continue;
		// The client does not reconstruct permanent passives from the learned-skill list.
		// Replay their inverse removal values just like timed states, without recasting.
		if (pNode->m_LeftTime != -1 && pNode->m_LeftTime <= 0)
			continue;
		GAME_STATE_EFFECT_SYNC Sync;
		memset(&Sync, 0, sizeof(Sync));
		Sync.ProtocolType = s2c_syncstateeffect;
		Sync.SkillId = pNode->m_SkillID;
		Sync.Level = pNode->m_Level;
		Sync.Time = pNode->m_LeftTime;
		int nCount = 0;
		for (int i = 0; i < MAX_SKILL_STATE; i++)
		{
			const KMagicAttrib& Attrib = pNode->m_State[i];
			if (!Attrib.nAttribType)
				continue;
			int nType = GetCurrentMagicAttribId(Attrib.nAttribType);
			if (nType < 0)
				continue;
			Sync.Attributes[nCount].Type = nType;
			for (int j = 0; j < 3; j++)
				Sync.Attributes[nCount].Value[j] = -Attrib.nValue[j];
			nCount++;
		}
		Sync.Length = 14 + nCount * sizeof(GAME_STATE_ATTRIBUTE);
		g_pServer->PackDataToClient(Player[m_nPlayerIdx].m_nNetConnectIdx, &Sync, Sync.Length + 1);
	}
}
#endif

/*!*****************************************************************************
// Function		: KNpc::SetStateSkill
// Purpose		: 
// Return		: void 
// Argumant		: int nSkillID
// Argumant		: int nLevel
// Argumant		: void *pData
// Argumant		: int nDataNum
// Argumant		: int nTime -1表示被动技能，时间无限
// Comments		:
// Author		: Spe
*****************************************************************************/
void KNpc::SetStateSkillEffect(int nLauncher, int nSkillID, int nLevel, void *pData, int nDataNum, int nTime/* = -1*/)
{
	if (nLevel <= 0 || nSkillID <= 0 || !pData || nDataNum <= 0)
		return;
	BOOL bItemState = FALSE;
#ifdef _SERVER
	bItemState = !IsPlayer() && (nSkillID & 0xffff0000) == 0x10000 && nTime > 0 &&
		g_SkillManager.GetItemBuffRule(nSkillID & 0xffff) != NULL;
#endif
	if (!bItemState && (nSkillID >= MAX_SKILL || nLevel >= MAX_SKILLLEVEL))
		return;
#ifdef _SERVER
	KSkill* pStateSkill = bItemState ? NULL : (KSkill*)g_SkillManager.GetSkill(nSkillID, nLevel);
	BOOL bAura = pStateSkill && pStateSkill->IsActiveAuraSource(nLauncher);
	KMagicAttrib RecoveryAttribs[MAX_SKILL_STATE];
	if (pStateSkill && pStateSkill->IsFriendlyAreaSkill() && nDataNum <= MAX_SKILL_STATE)
	{
		memcpy(RecoveryAttribs, pData, nDataNum * sizeof(KMagicAttrib));
		for (int i = 0; i < nDataNum; i++)
			if (RecoveryAttribs[i].nAttribType == magic_lifepotion_v ||
				RecoveryAttribs[i].nAttribType == magic_manapotion_v)
				RecoveryAttribs[i].nValue[2] = 1;
		pData = RecoveryAttribs;
	}
	if (bAura)
	{
		for (KStateNode* pExisting = (KStateNode*)m_StateSkillList.GetHead(); pExisting;
			pExisting = (KStateNode*)pExisting->GetNext())
		{
			if (pExisting->m_SkillID != nSkillID || !pExisting->m_bAura || pExisting->m_Level <= nLevel ||
				pExisting->m_LeftTime <= 0)
				continue;
			int nSource = pExisting->m_nLauncher;
			KSkill* pHigher = (KSkill*)g_SkillManager.GetSkill(nSkillID, pExisting->m_Level);
			if (nSource > 0 && nSource < MAX_NPC && Npc[nSource].m_dwID == pExisting->m_dwLauncher &&
				pHigher && pHigher->IsActiveAuraSource(nSource) &&
				Npc[nSource].m_SubWorldIndex == m_SubWorldIndex &&
				(NpcSet.GetSupportRelation(nSource, m_Index) & (relation_self | relation_ally)))
			{
				int nDistance = NpcSet.GetDistanceSquare(nSource, m_Index);
				int nRadius = pHigher->GetAttackRadius();
				if (nDistance >= 0 && (LONGLONG)nDistance <= (LONGLONG)nRadius * nRadius)
					return;
			}
		}
	}
#endif
	_ASSERT(nDataNum < MAX_SKILL_STATE);
	if (nDataNum >= MAX_SKILL_STATE)
		nDataNum = MAX_SKILL_STATE;
	
#ifdef _SERVER
	if (g_pServer && IsPlayer() && pData && nDataNum >= 0 &&
		Player[m_nPlayerIdx].m_bClientSyncReady)
	{
		GAME_STATE_EFFECT_SYNC	Sync;
		memset(&Sync, 0, sizeof(Sync));
		Sync.ProtocolType = s2c_syncstateeffect;
		Sync.SkillId = nSkillID;
		Sync.Level = nLevel;
		Sync.Time = nTime;
		const KMagicAttrib* pAttrib = (const KMagicAttrib*)pData;
		int nCount = 0;
		for (int i = 0; i < nDataNum && i < MAX_SKILL_STATE; i++)
		{
			int nType = GetCurrentMagicAttribId(pAttrib[i].nAttribType);
			if (nType < 0)
				continue;
			Sync.Attributes[nCount].Type = nType;
			memcpy(Sync.Attributes[nCount].Value, pAttrib[i].nValue, sizeof(pAttrib[i].nValue));
			nCount++;
		}
		Sync.Length = 14 + nCount * sizeof(GAME_STATE_ATTRIBUTE);
		g_pServer->PackDataToClient(Player[m_nPlayerIdx].m_nNetConnectIdx, &Sync, Sync.Length + 1);
	}
#endif
	KStateNode* pNode;
	KMagicAttrib* pTemp = NULL;

	pNode = (KStateNode *)m_StateSkillList.GetHead();
	while(pNode)
	{
		if (pNode->m_SkillID == nSkillID)
		{
#ifdef _SERVER
			pNode->m_nLauncher = nLauncher;
			pNode->m_dwLauncher = nLauncher > 0 && nLauncher < MAX_NPC ? Npc[nLauncher].m_dwID : 0;
			pNode->m_bAura = bAura;
			pNode->m_dwTargetSyncRevision = ++m_dwStateSkillRevision;
#endif
			if (pNode->m_Level == nLevel)
			{
				pNode->m_LeftTime = nTime;
				// 护盾另有实际伤害计时器，重施时须与状态持续时间一起刷新。
				// 累加型属性保持不变，避免光环周期刷新时重复叠加。
				pTemp = (KMagicAttrib*)pData;
				for (int i = 0; i < nDataNum; i++)
				{
					switch (pTemp[i].nAttribType)
					{
					case magic_lifepotion_v:
					case magic_manapotion_v:
#ifdef _SERVER
						if (pStateSkill && pStateSkill->IsFriendlyAreaSkill())
							ModifyAttrib(nLauncher, &pTemp[i]);
#endif
						break;
					case magic_manashield_p:
					case magic_physicsarmor_v:
					case magic_coldarmor_v:
					case magic_firearmor_v:
					case magic_lightingarmor_v:
					case magic_poisonarmor_v:
						ModifyAttrib(nLauncher, &pTemp[i]);
						break;
					}
				}
			}
			else
			{
				// 先撤销完整旧状态，再替换等级、持续时间及属性。
				for (int i = 0; i < MAX_SKILL_STATE; i++)
					ModifyAttrib(nLauncher, &pNode->m_State[i]);
				memset(pNode->m_State, 0, sizeof(pNode->m_State));
				pTemp = (KMagicAttrib*)pData;
				for (int i = 0; i < nDataNum; i++)
				{
					ModifyAttrib(nLauncher, &pTemp[i]);
					pNode->m_State[i].nAttribType = pTemp[i].nAttribType;
					for (int j = 0; j < 3; j++)
						pNode->m_State[i].nValue[j] = -pTemp[i].nValue[j];
				}
				pNode->m_Level = nLevel;
				pNode->m_LeftTime = nTime;
			}
			return;
		}
		pNode = (KStateNode *)pNode->GetNext();
	}
	// 没有在循环中返回，说明是新技能
	pNode = new KStateNode;
#ifdef _SERVER
	pNode->m_nLauncher = nLauncher;
	pNode->m_dwLauncher = nLauncher > 0 && nLauncher < MAX_NPC ? Npc[nLauncher].m_dwID : 0;
	pNode->m_bAura = bAura;
	pNode->m_dwTargetSyncRevision = ++m_dwStateSkillRevision;
#endif
	memset(pNode->m_State, 0, sizeof(pNode->m_State));
	pNode->m_SkillID = nSkillID;
	pNode->m_Level = nLevel;
	pNode->m_LeftTime = nTime;
	_ASSERT(bItemState || (nSkillID < MAX_SKILL && nLevel < MAX_SKILLLEVEL));
	
	KSkill * pOrdinSkill = bItemState ? NULL : (KSkill *)g_SkillManager.GetSkill(nSkillID, nLevel);
	if (pOrdinSkill)
        pNode->m_StateGraphics = pOrdinSkill->GetStateSpecailId();
	else
		pNode->m_StateGraphics = 0;

#ifdef _SERVER	
	//如果为新的状态则需要更新角色的状态信息，并且广播给各个玩家
	if (pNode->m_StateGraphics) 
	{
		m_btStateInfo[m_nNextStatePos] = pNode->m_StateGraphics;
		if ((++m_nNextStatePos) >= MAX_NPC_RECORDER_STATE) m_nNextStatePos = 0;
		BroadCastState();	
	}
#else
	if (IsPlayer() && pNode->m_StateGraphics) 
	{
		m_btStateInfo[m_nNextStatePos] = pNode->m_StateGraphics;
		if ((++m_nNextStatePos) >= MAX_NPC_RECORDER_STATE)
			m_nNextStatePos = 0;
	}
#endif
	pTemp = (KMagicAttrib *)pData;
	for (int i = 0; i < nDataNum; i++)
	{
		// 调整NPC属性
		ModifyAttrib(nLauncher, pTemp);
		// 把相反值加入链表中以供移除时使用
		pNode->m_State[i].nAttribType = pTemp->nAttribType;
		pNode->m_State[i].nValue[0] = -pTemp->nValue[0];
		pNode->m_State[i].nValue[1] = -pTemp->nValue[1];
		pNode->m_State[i].nValue[2] = -pTemp->nValue[2];
		pTemp++;
	}
	m_StateSkillList.AddTail(pNode);
#ifdef _SERVER
	if (m_CurrentAdditionalAttrib[288] > 0 && !m_CurrentAdditionalAttrib[317] &&
		(m_Doing == do_run || m_Doing == do_walk || m_Doing == do_jump ||
		 m_Doing == do_runattack || m_Doing == do_jumpattack))
	{
		DoStand();
		m_Height = 0;
		m_ProcessAI = 1;
	}
#endif
}

/*!*****************************************************************************
// Function		: KNpc::ModifyMissleCollsion
// Purpose		: 
// Return		: BOOL 
// Argumant		: BOOL bCollsion
// Comments		:
// Author		: Spe
*****************************************************************************/
BOOL KNpc::ModifyMissleCollsion(BOOL bCollsion)
{
	if (bCollsion)
		return TRUE;

	if (g_RandPercent(m_CurrentPiercePercent))
		return TRUE;
	else
		return FALSE;
}

int KNpc::ModifyMissleLifeTime(int nLifeTime)
{
	if (IsPlayer())
	{
		//return Player[m_PlayerIdx].GetWeapon().GetRange();
		return nLifeTime;
	}
	else
	{
		return nLifeTime;
	}
}

int	KNpc::ModifyMissleSpeed(int nSpeed)
{
	if (m_CurrentSlowMissle)
	{
		return nSpeed / 2;
	}
	return nSpeed;
}

BOOL KNpc::DoManyAttack()
{
	m_ProcessAI = 0;
	
	KSkill * pSkill =(KSkill*) GetActiveSkill();
	if (!pSkill) 
        return FALSE;
	
	if (pSkill->GetChildSkillNum() <= m_SpecialSkillStep) 		
        goto ExitManyAttack;
#ifndef _SERVER
        m_DataRes.SetBlur(TRUE);
#endif
	
	m_Frames.nTotalFrame = pSkill->GetMissleGenerateTime(m_SpecialSkillStep);
	
	int x, y;
	SubWorld[m_SubWorldIndex].Map2Mps(m_RegionIndex, m_MapX, m_MapY, m_OffX, m_OffY, &x, &y);
//	m_DesX = x;
//	m_DesY = y;

	
#ifndef _SERVER
	if (m_nPlayerIdx > 0)
		pSkill->PlayPreCastSound(m_nSex, x ,y);
	if (g_Random(2))
		m_ClientDoing = cdo_attack;
	else 
		m_ClientDoing = cdo_attack1;
#endif

	
	m_Doing = do_manyattack;
	
	m_Frames.nCurrentFrame = 0;

	return TRUE;

ExitManyAttack:

#ifndef _SERVER
		m_DataRes.SetBlur(FALSE);
#endif
	DoStand();
	m_ProcessAI = 1;
	m_SpecialSkillStep = 0;

	return TRUE;
}

void KNpc::OnManyAttack()
{
	if (WaitForFrame())
	{
#ifndef _SERVER
		m_DataRes.SetBlur(FALSE);
#endif
		KSkill * pSkill = (KSkill*)GetActiveSkill();
		if (!pSkill) 
            return ;

		int nPhySkillId =  pSkill->GetChildSkillId();//GetCurActiveWeaponSkill(); Changed 

		if (nPhySkillId > 0)
		{
			KSkill * pOrdinSkill = (KSkill *) g_SkillManager.GetSkill(nPhySkillId, pSkill->m_ulLevel, SKILL_SS_Missles);
			if (pOrdinSkill)
            {
				pOrdinSkill->Cast(m_Index, m_SkillParam1, m_SkillParam2);
            }
		}
		m_SpecialSkillStep ++;
		DoManyAttack();

	}	
}

BOOL	KNpc::DoRunAttack()
{
	m_ProcessAI = 0;

	switch(m_SpecialSkillStep)
	{
	case 0:
		m_Frames.nTotalFrame = m_RunSpeed;
		m_ProcessAI = 0;
		
#ifndef _SERVER
		m_DataRes.SetBlur(TRUE);

		if (m_FightMode)
		{
			m_ClientDoing = cdo_fightrun;
		}
		else
		{
			m_ClientDoing = cdo_run;
		}
#endif
		
		if (m_DesX < 0 && m_DesY > 0) 
		{
			int x, y;
			SubWorld[m_SubWorldIndex].Map2Mps
				(
				Npc[m_DesY].m_RegionIndex,
				Npc[m_DesY].m_MapX, 
				Npc[m_DesY].m_MapY, 
				Npc[m_DesY].m_OffX, 
				Npc[m_DesY].m_OffY, 
				&x,
				&y
				);

		m_DesX = x;
		m_DesY = y;
		}

		m_Frames.nCurrentFrame = 0;
		m_Doing = do_runattack;
		break;

	case 1:
#ifndef _SERVER
		if (g_Random(2))	
			m_ClientDoing = cdo_attack;
		else
			m_ClientDoing = cdo_attack1;

		int x, y, tx, ty;
		SubWorld[m_SubWorldIndex].Map2Mps(m_RegionIndex, m_MapX, m_MapY, m_OffX, m_OffY, &x, &y);
		if (m_SkillParam1 == -1)
		{
			Npc[m_SkillParam2].GetMpsPos(&tx, &ty);
		}
		else
		{
			tx = m_SkillParam1;
			ty = m_SkillParam2;
		}
		m_Dir = g_GetDirIndex(x, y, tx, ty);
#endif
		m_Frames.nTotalFrame = max(1, m_AttackFrame * 100 / max(10, 100 + m_CurrentAttackSpeed));
		m_Frames.nCurrentFrame = 0;
		m_Doing = do_runattack;
		break;

	case 2:
	case 3:
#ifndef _SERVER
		m_DataRes.SetBlur(FALSE);
#endif
		DoStand();
		m_ProcessAI = 1;
		m_SpecialSkillStep = 0;
		return FALSE;
		break;
	}

	m_Frames.nCurrentFrame = 0;
		
	return TRUE;

}

void	KNpc::OnRunAttack()
{
				
	if (m_SpecialSkillStep == 0)
	{
		OnRun();
		KSkill * pSkill = (KSkill*)GetActiveSkill();
		if (!pSkill) 
            return ;
		
        if (m_Doing == do_stand || (DWORD)m_nCurrentMeleeTime > pSkill->GetMissleGenerateTime(0)) 
		{
			m_SpecialSkillStep ++;
			m_nCurrentMeleeTime = 0;

			DoRunAttack();
		
		}
		else
			m_nCurrentMeleeTime ++;

		m_ProcessAI = 0;
	}
	else if (m_SpecialSkillStep == 1)
	{
		if (WaitForFrame() &&m_Frames.nTotalFrame != 0)
		{
			DoStand();
			m_ProcessAI = 1;	
		}
		else if (IsReachFrame(ATTACKACTION_EFFECT_PERCENT))
		{
			KSkill * pSkill = (KSkill*)GetActiveSkill();
			if (!pSkill) 
                return ;
			
            int nCurPhySkillId = pSkill->GetChildSkillId();//GetCurActiveWeaponSkill();
			if (nCurPhySkillId > 0)
			{
				KSkill * pOrdinSkill = (KSkill *) g_SkillManager.GetSkill(nCurPhySkillId, pSkill->m_ulLevel, SKILL_SS_Missles);
				if (pOrdinSkill)
                {
				    pOrdinSkill->Cast(m_Index, m_SkillParam1, m_SkillParam2);
                }
			}
			DoStand();
			m_ProcessAI = 1;
			m_SpecialSkillStep = 0;
		}
#ifndef _SERVER
		m_DataRes.SetBlur(FALSE);
#endif
	}
	else
	{
#ifndef _SERVER
		m_DataRes.SetBlur(FALSE);
#endif
		DoStand();
		m_ProcessAI = 1;
		m_SpecialSkillStep = 0;
	}
}

BOOL KNpc::DoJumpAttack()
{
	m_ProcessAI = 0;
	
	switch(m_SpecialSkillStep)
	{
	case 0:
		DoJump();

#ifndef _SERVER
		m_DataRes.SetBlur(TRUE);
		m_ClientDoing = cdo_jump;
#endif
		m_Doing = do_jumpattack;
		break;
		
	case 1:
#ifndef _SERVER
		if (g_Random(2))	
			m_ClientDoing = cdo_attack;
		else
			m_ClientDoing = cdo_attack1;
		int x, y, tx, ty;
		SubWorld[m_SubWorldIndex].Map2Mps(m_RegionIndex, m_MapX, m_MapY, m_OffX, m_OffY, &x, &y);
		if (m_SkillParam1 == -1)
		{
			Npc[m_SkillParam2].GetMpsPos(&tx, &ty);
		}
		else
		{
			tx = m_SkillParam1;
			ty = m_SkillParam2;
		}
		m_Dir = g_GetDirIndex(x, y, tx, ty);
#endif
		m_Frames.nTotalFrame = max(1, m_AttackFrame * 100 / max(10, 100 + m_CurrentAttackSpeed));
		m_Frames.nCurrentFrame = 0;
		m_Doing = do_jumpattack;
		break;
		
	case 2:
	case 3:
#ifndef _SERVER
		m_DataRes.SetBlur(FALSE);
#endif
		DoStand();
		m_ProcessAI = 1;
		m_SpecialSkillStep = 0;
		return FALSE;
		break;
	}
	
	m_Frames.nCurrentFrame = 0;
	
	return TRUE;
	
}

BOOL KNpc::OnJumpAttack()
{
	if (m_SpecialSkillStep == 0)
	{
		if (!OnJump())
		{
			m_SpecialSkillStep ++;
			m_nCurrentMeleeTime = 0;
			DoJumpAttack();
		}
		m_ProcessAI = 0;
	}
	else if (m_SpecialSkillStep == 1)
	{
#ifndef _SERVER
		m_DataRes.SetBlur(FALSE);
#endif
		if (WaitForFrame() &&m_Frames.nTotalFrame != 0)
		{
			DoStand();
			m_ProcessAI = 1;	
		}
		else if (IsReachFrame(ATTACKACTION_EFFECT_PERCENT))
		{
			KSkill * pSkill =(KSkill*) GetActiveSkill();
			if (!pSkill) 
                return FALSE;
			
            int nCurPhySkillId = pSkill->GetChildSkillId();//GetCurActiveWeaponSkill();
			if (nCurPhySkillId > 0)
			{
				KSkill * pOrdinSkill = (KSkill *) g_SkillManager.GetSkill(nCurPhySkillId, pSkill->m_ulLevel, SKILL_SS_Missles);
				if (pOrdinSkill)
                {
					pOrdinSkill->Cast(m_Index, m_SkillParam1, m_SkillParam2);
                }
			}
			DoStand();
			m_ProcessAI = 1;
			m_SpecialSkillStep = 0;
		}
	}
	else
	{
#ifndef _SERVER
		m_DataRes.SetBlur(FALSE);
#endif
		DoStand();
		m_ProcessAI = 1;
		m_SpecialSkillStep = 0;
		return FALSE;
	}
	return TRUE;
}

BOOL KNpc::CheckHitTarget(int nAR, int nDf, int nIngore/* = 0*/)
{
	int nDefense = nDf * (100 - nIngore) / 100;
	int nPercent = 0;
	//Question nAr+ nDefense  == 0 ,error!so.....,must modify
	if ((nAR + nDefense) == 0) 
		nPercent = 50;
	else
		nPercent = nAR * 100 / (nAR + nDefense);

	if (nPercent > MAX_HIT_PERCENT)
		nPercent = MAX_HIT_PERCENT;

	if (nPercent < MIN_HIT_PERCENT)
		nPercent = MIN_HIT_PERCENT;

	BOOL bRet = g_RandPercent(nPercent);
	g_DebugLog("[数值]AttackRating %d : Defense %d: RandomPercent (%d, %d)", nAR, nDf, nPercent, bRet);
	return bRet;
}

void KNpc::GetNpcCopyFromTemplate(int nNpcTemplateId, int nLevel)
{
	if (nNpcTemplateId < 0 || nNpcTemplateId >= MAX_NPCSTYLE ||
		nLevel < 1 || nLevel >= MAX_NPC_LEVEL)
		return ;
	
	if (g_pNpcTemplate[nNpcTemplateId][nLevel]) //数据有效则拷贝，否则重新生成
		LoadDataFromTemplate(nNpcTemplateId, nLevel);
	else
	{
		if (!g_pNpcTemplate[nNpcTemplateId][0])
		{
			g_pNpcTemplate[nNpcTemplateId][0] = new KNpcTemplate;
			g_pNpcTemplate[nNpcTemplateId][0]->InitNpcBaseData(nNpcTemplateId);
			g_pNpcTemplate[nNpcTemplateId][0]->m_NpcSettingIdx = nNpcTemplateId;
			g_pNpcTemplate[nNpcTemplateId][0]->m_bHaveLoadedFromTemplate = TRUE;
		}
		KLuaScript * pLevelScript = NULL;		

#ifdef _SERVER
		pLevelScript = (KLuaScript*)g_GetScript(
			g_pNpcTemplate[nNpcTemplateId][0]->m_dwLevelSettingScript);
		if (!pLevelScript && g_pNpcTemplate[nNpcTemplateId][0]->m_dwLevelSettingScript)
		{
			// Resources中的原模板脚本按需加载，与技能和NPC对话脚本使用同一缓存。
			char szLevelScript[MAX_PATH];
			g_NpcSetting.GetString(nNpcTemplateId + 2, "LevelScript", "",
				szLevelScript, sizeof(szLevelScript));
			if (szLevelScript[0] && ReLoadScript(szLevelScript))
				pLevelScript = (KLuaScript*)g_GetScript(szLevelScript);
		}

		if (pLevelScript == NULL)
			pLevelScript = g_pNpcLevelScript;
#else
		KLuaScript LevelScript;
		if (!g_pNpcTemplate[nNpcTemplateId][0]->m_szLevelSettingScript[0])
			pLevelScript = g_pNpcLevelScript;
		else
		{
			LevelScript.Init();
			if (!LevelScript.Load(g_pNpcTemplate[nNpcTemplateId][0]->m_szLevelSettingScript))
			{
				g_DebugLog ("[error]致命错误,无法正确读取%s", g_pNpcTemplate[nNpcTemplateId][0]->m_szLevelSettingScript);
				_ASSERT(0);
				pLevelScript = g_pNpcLevelScript;
			}
			else
				pLevelScript = &LevelScript;
		}

#endif
		g_pNpcTemplate[nNpcTemplateId][nLevel] = new KNpcTemplate;
		*g_pNpcTemplate[nNpcTemplateId][nLevel] = *g_pNpcTemplate[nNpcTemplateId][0];
		g_pNpcTemplate[nNpcTemplateId][nLevel]->m_nLevel = nLevel;
		g_pNpcTemplate[nNpcTemplateId][nLevel]->InitNpcLevelData(&g_NpcKindFile, nNpcTemplateId, pLevelScript, nLevel);
		g_pNpcTemplate[nNpcTemplateId][nLevel]->m_bHaveLoadedFromTemplate = TRUE;
		LoadDataFromTemplate(nNpcTemplateId,nLevel);
	}
}

void	KNpc::LoadDataFromTemplate(int nNpcTemplateId, int nLevel)
{
	if (nNpcTemplateId < 0 || nNpcTemplateId >= MAX_NPCSTYLE ||
		nLevel < 1 || nLevel >= MAX_NPC_LEVEL)
	{
		g_DebugLog("载入Npc%d模板请求非法！", nNpcTemplateId);
		return ;
	}
	
	KNpcTemplate * pNpcTemp = g_pNpcTemplate[nNpcTemplateId][nLevel];

	strcpy(Name,pNpcTemp->Name);
	m_Kind = pNpcTemp->m_Kind;
	m_Camp = pNpcTemp->m_Camp;
	m_Series = pNpcTemp->m_Series;
	m_HeadImage =	pNpcTemp->m_HeadImage;
	m_bClientOnly = pNpcTemp->m_bClientOnly;
	m_CorpseSettingIdx =	pNpcTemp->m_CorpseSettingIdx;
	m_DeathFrame =	pNpcTemp->m_DeathFrame;
	m_WalkFrame =	pNpcTemp->m_WalkFrame;
	m_RunFrame =	pNpcTemp->m_RunFrame;
	m_HurtFrame =	pNpcTemp->m_HurtFrame;
	m_WalkSpeed =	pNpcTemp->m_WalkSpeed;
	m_AttackFrame =	pNpcTemp->m_AttackFrame;
	m_CastFrame =	pNpcTemp->m_CastFrame;
	m_RunSpeed =	pNpcTemp->m_RunSpeed;
	m_StandFrame =  pNpcTemp->m_StandFrame;
	m_StandFrame1 = pNpcTemp->m_StandFrame1;
	m_NpcSettingIdx = pNpcTemp->m_NpcSettingIdx;
	m_nStature		= pNpcTemp->m_nStature;
	m_nBarrierWidth	= pNpcTemp->m_nBarrierWidth;
	m_nBarrierHeight	= pNpcTemp->m_nBarrierHeight;

#ifdef _SERVER	
	m_Treasure		= pNpcTemp->m_Treasure;
	m_SkillList		= pNpcTemp->m_SkillList;
	m_SkillList.m_nNpcIndex = m_Index;
	m_AiMode		= pNpcTemp->m_AiMode;
	m_AiAddLifeTime	= 0;
	m_pDropRate		= pNpcTemp->m_pItemDropRate;
	m_pDropRate1		= pNpcTemp->m_pItemDropRate1;
	m_nHardNpcAttrib = -1;
	m_bHardNpcSpawn = FALSE;
	m_pHardDropRate[0] = pNpcTemp->m_pHardDropRate[0];
	m_pHardDropRate[1] = pNpcTemp->m_pHardDropRate[1];
	m_Treasure1 = pNpcTemp->m_Treasure1;
	g_StrCpyLen(m_szDeathScript, pNpcTemp->m_szDeathScript, sizeof(m_szDeathScript));

	if (!m_AiSkillRadiusLoadFlag)
	{
		m_AiSkillRadiusLoadFlag = 1;
		int i;
		for (i = 0; i < MAX_AI_PARAM - 1; i ++)
			m_AiParam[i] =	pNpcTemp->m_AiParam[i];

		int		nMaxRadius = 0, nTempRadius;
		KSkill	*pSkill;
		for (i = 1; i < MAX_NPC_USE_SKILL + 1; i++)
		{
			pSkill = (KSkill*)g_SkillManager.GetSkill(m_SkillList.m_Skills[i].SkillId, m_SkillList.m_Skills[i].SkillLevel);
			if (!pSkill)
				continue;
			nTempRadius = pSkill->GetAttackRadius();
			if (nTempRadius > nMaxRadius)
				nMaxRadius = nTempRadius;
		}
		m_AiParam[MAX_AI_PARAM - 1] = nMaxRadius * nMaxRadius;
	}

	m_EarthResistMax = pNpcTemp->m_EarthResistMax;
	m_FireResistMax			= pNpcTemp->m_FireResistMax;
	m_ColdResistMax			= pNpcTemp->m_ColdResistMax;
	m_LightResistMax		= pNpcTemp->m_LightResistMax;
	m_PoisonResistMax		= pNpcTemp->m_PoisonResistMax;
	m_PhysicsResistMax		= pNpcTemp->m_PhysicsResistMax;
	m_ActiveRadius			= pNpcTemp->m_ActiveRadius;
	m_VisionRadius			= pNpcTemp->m_VisionRadius;
	m_AIMAXTime				= pNpcTemp->m_AIMAXTime;
	m_HitRecover			= pNpcTemp->m_HitRecover;
	m_ReviveFrame			= pNpcTemp->m_ReviveFrame;
	m_Experience			= pNpcTemp->m_Experience;
	m_CurrentExperience		= m_Experience;
	m_LifeMax				= pNpcTemp->m_LifeMax;
	m_LifeReplenish			= pNpcTemp->m_LifeReplenish;
	m_AttackRating			= pNpcTemp->m_AttackRating;
	m_Defend				= pNpcTemp->m_Defend;
	m_ExDefend = pNpcTemp->m_ExDefend;
	m_PhysicsDamage			= pNpcTemp->m_PhysicsDamage;
	m_RedLum				= pNpcTemp->m_RedLum;
	m_GreenLum				= pNpcTemp->m_GreenLum;
	m_BlueLum				= pNpcTemp->m_BlueLum;
	m_EarthResist = pNpcTemp->m_EarthResist;
	m_FireResist			= pNpcTemp->m_FireResist;
	m_ColdResist			= pNpcTemp->m_ColdResist;
	m_LightResist			= pNpcTemp->m_LightResist;
	m_PoisonResist			= pNpcTemp->m_PoisonResist;
	m_PhysicsResist			= pNpcTemp->m_PhysicsResist;
#else
	m_LifeMax				= pNpcTemp->m_LifeMax;
	m_ArmorType				= pNpcTemp->m_ArmorType;
	m_HelmType				= pNpcTemp->m_HelmType;
	m_WeaponType			= pNpcTemp->m_WeaponType;
	m_HorseType				= pNpcTemp->m_HorseType;
	m_bRideHorse			= pNpcTemp->m_bRideHorse;
	strcpy(ActionScript, pNpcTemp->ActionScript);
#endif
	
	/*for (int j  = 0; j < 4; j ++)
		m_SkillList.Add()
	int		m_nSkillID[4];
	int		m_nSkillLevel[4];*/

	//BOOL	m_bHaveLoadedFromTemplate;
	//int		m_nNpcTemplateId;
	m_Level = pNpcTemp->m_nLevel;
	RestoreNpcBaseInfo();
	
}

//-----------------------------------------------------------------------
//	功能：设定物理攻击的最大最小值 not end 需要考虑调用的地方
//-----------------------------------------------------------------------
void	KNpc::SetPhysicsDamage(int nMinDamage, int nMaxDamage)
{
	m_PhysicsDamage.nValue[0] = nMinDamage;
	m_PhysicsDamage.nValue[2] = nMaxDamage;
}

//-----------------------------------------------------------------------
//	功能：设定攻击命中率
//-----------------------------------------------------------------------
void	KNpc::SetBaseAttackRating(int nAttackRating)
{
	m_AttackRating = nAttackRating;
	// 此处还需要加上装备、技能的影响，计算出当前值
	m_CurrentAttackRating = m_AttackRating;
}

//-----------------------------------------------------------------------
//	功能：设定防御力
//-----------------------------------------------------------------------
void	KNpc::SetBaseDefence(int nDefence)
{
	m_Defend = nDefence;
	// 此处还需要加上装备、技能的影响，计算出当前值
	m_CurrentDefend = m_Defend;
}

/*
//-----------------------------------------------------------------------
//	功能：设定行走速度
//-----------------------------------------------------------------------
void	KNpc::SetBaseWalkSpeed(int nSpeed)
{
	m_WalkSpeed = nSpeed;
	// 此处还需要加上装备、技能的影响，计算出当前值 (not end)
	m_CurrentWalkSpeed = m_WalkSpeed;
}
*/

/*
//-----------------------------------------------------------------------
//	功能：设定跑步速度
//-----------------------------------------------------------------------
void	KNpc::SetBaseRunSpeed(int nSpeed)
{
	m_RunSpeed = nSpeed;
	// 此处还需要加上装备、技能的影响，计算出当前值 (not end)
	m_CurrentRunSpeed = m_RunSpeed;
}
*/

#ifdef _SERVER
void KNpc::DeathPunish(int nMode, int nBelongPlayer)
{
#define	LOSE_EXP_SCALE		10

	if (IsPlayer())
	{
		// 被npc kill
		if (nMode == enumDEATH_MODE_NPC_KILL)
		{
			// 经验减少
			if (Player[m_nPlayerIdx].m_nExp > 0)
			{
				int nSubExp;
				if (m_Level <= 10)
					nSubExp = (PlayerSet.m_cLevelAdd.GetLevelExp(m_Level, m_Series, Player[m_nPlayerIdx].m_nRebirthCount > 0) * 2) / 100;
				else
					nSubExp = (PlayerSet.m_cLevelAdd.GetLevelExp(m_Level, m_Series, Player[m_nPlayerIdx].m_nRebirthCount > 0) * 4) / 100;

				if (Player[m_nPlayerIdx].m_nExp >= nSubExp)
					Player[m_nPlayerIdx].DirectAddExp( -nSubExp );
				else
					Player[m_nPlayerIdx].DirectAddExp( -Player[m_nPlayerIdx].m_nExp );
			}
			// 普通怪物击杀不扣随身银两，也不生成死亡掉钱对象。
		}
		// 切磋，没有惩罚
		else if (nMode == enumDEATH_MODE_PLAYER_NO_PUNISH)
		{
			return;
		}
		else if (nMode == enumDEATH_MODE_PKBATTLE_PUNISH)
		{
			return;
		}
		// PK致死，按PK值计算惩罚
		else //if (nMode == enumDEATH_MODE_PLAYER_PUNISH)
		{
			int		nPKValue;
			nPKValue = Player[this->m_nPlayerIdx].m_cPK.GetPKValue();
			if (nPKValue < 0)
				nPKValue = 0;
			if (nPKValue > MAX_DEATH_PUNISH_PK_VALUE)
				nPKValue = MAX_DEATH_PUNISH_PK_VALUE;

			// 经验减少
			int		nLevelExp = PlayerSet.m_cLevelAdd.GetLevelExp(m_Level, m_Series, Player[m_nPlayerIdx].m_nRebirthCount > 0);
			Player[m_nPlayerIdx].DirectAddExp( -(nLevelExp * PlayerSet.m_sPKPunishParam[nPKValue].m_nExp / 100) );

			// 钱减少
			int nMoney = Player[m_nPlayerIdx].m_ItemList.GetEquipmentMoney() * PlayerSet.m_sPKPunishParam[nPKValue].m_nMoney / 100;
			if (nMoney > 0)
			{
				Player[m_nPlayerIdx].m_ItemList.CostMoney(nMoney);
				// 损失金钱消息
				SHOW_MSG_SYNC	sMsg;
				sMsg.ProtocolType = s2c_msgshow;
				sMsg.m_wMsgID = enumMSG_ID_DEC_MONEY;
				sMsg.m_lpBuf = (void *)(nMoney);
				sMsg.m_wLength = sizeof(SHOW_MSG_SYNC) - 1;
				g_pServer->PackDataToClient(Player[m_nPlayerIdx].m_nNetConnectIdx, &sMsg, sMsg.m_wLength + 1);
				sMsg.m_lpBuf = 0;
				
				if (nMoney / 2 > 0)
					PlayerDeadCreateMoneyObj(nMoney / 2);
			}

			// 丢失物品
			Player[m_nPlayerIdx].m_ItemList.AutoLoseItemFromEquipmentRoom(PlayerSet.m_sPKPunishParam[nPKValue].m_nItem);

			// 丢失穿在身上的装备
			if (g_Random(100) < PlayerSet.m_sPKPunishParam[nPKValue].m_nEquip)
			{
				Player[m_nPlayerIdx].m_ItemList.AutoLoseEquip();
			}

			Player[m_nPlayerIdx].m_cPK.AddPKValue(NpcSet.m_nBeKilledAddPKValue);
			if (m_nLastDamageIdx)
			{
				if (Npc[m_nLastDamageIdx].IsPlayer())
				{
					KPlayerChat::MakeEnemy(Name, Npc[m_nLastDamageIdx].Name);
				}
			}
		}
	}
//	else if (m_nLastDamageIdx && Npc[m_nLastDamageIdx].IsPlayer())
	else if (nBelongPlayer > 0)
	{
		KItemDropRate* pGeneral = m_nHardNpcAttrib >= 0 ? m_pHardDropRate[0] : m_pDropRate;
		if (pGeneral)
		{
			for (int i = 0; i < m_CurrentTreasure; i++)
			{
				if (g_RandPercent(pGeneral->nMoneyRate))
				{
					LoseMoney(nBelongPlayer);
				}
				else
				{
					LoseSingleItem(pGeneral, nBelongPlayer);
				}
			}
		}

		// 两组轮询分别使用普通/蓝怪表，不额外重复掉落普通表。
		KItemDropRate* pExclusive = m_nHardNpcAttrib >= 0 ? m_pHardDropRate[1] : m_pDropRate1;
		int nCount = m_Treasure1;
		if (m_nHardNpcAttrib >= 0)
			nCount = g_pNpcTemplate[m_NpcSettingIdx][m_Level]->m_HardNpc.Treasure[1];
		for (int i = 0; pExclusive && i < nCount; i++)
			LoseSingleItem(pExclusive, nBelongPlayer);
	}
}

// 玩家死的时候掉出来的钱生成一个object
void	KNpc::PlayerDeadCreateMoneyObj(int nMoneyNum)
{
	int		nX, nY;
	POINT	ptLocal;
	KMapPos	Pos;

	GetMpsPos(&nX, &nY);
	ptLocal.x = nX;
	ptLocal.y = nY;
	SubWorld[m_SubWorldIndex].GetFreeObjPos(ptLocal);

	Pos.nSubWorld = m_SubWorldIndex;
	SubWorld[m_SubWorldIndex].Mps2Map(ptLocal.x, ptLocal.y, 
		&Pos.nRegion, &Pos.nMapX, &Pos.nMapY, 
		&Pos.nOffX, &Pos.nOffY);
	
	int nObjIdx = ObjSet.AddMoneyObj(Pos, nMoneyNum);
	if (nObjIdx > 0 && nObjIdx < MAX_OBJECT)
	{
		Object[nObjIdx].SetItemBelong(-1);
	}
}

void KNpc::LoseMoney(int nBelongPlayer)
{
	int nX, nY;
	POINT	ptLocal;
	KMapPos	Pos;

	KItemDropRate* pRate = m_nHardNpcAttrib >= 0 ? m_pHardDropRate[0] : m_pDropRate;
	if (!pRate)
		return;
	int nMoney = (int)min((__int64)2147483647, (__int64)m_CurrentExperience * pRate->nMoneyScale / 100);
	if (nMoney <= 0)
		return;

	GetMpsPos(&nX, &nY);
	ptLocal.x = nX;
	ptLocal.y = nY;
	SubWorld[m_SubWorldIndex].GetFreeObjPos(ptLocal);
	
	Pos.nSubWorld = m_SubWorldIndex;
	SubWorld[m_SubWorldIndex].Mps2Map(ptLocal.x, ptLocal.y, 
		&Pos.nRegion, &Pos.nMapX, &Pos.nMapY, 
		&Pos.nOffX, &Pos.nOffY);
	
	int nObjIdx = ObjSet.AddMoneyObj(Pos, nMoney);
	if (nObjIdx > 0 && nObjIdx < MAX_OBJECT)
	{
		if (nBelongPlayer > 0)
			Object[nObjIdx].SetItemBelong(nBelongPlayer);
		else
			Object[nObjIdx].SetItemBelong(-1);
	}

}

// Increase the chance of obtaining an item while retaining the original conditional weights.
// With no bonus, retain the original one-roll path and interval order.
int KItemDropRate::GetDropIndex(int nPercent) const
{
	if (!pItemParam || nCount <= 0 || nMaxRandRate <= 0)
		return -1;
	int nRoll = g_Random(nMaxRandRate);
	int nTotal = 0;
	if (nPercent > 100)
	{
		for (int i = 0; i < nCount && nTotal < nMaxRandRate; i++)
			nTotal += min(max(0, pItemParam[i].nRate), nMaxRandRate - nTotal);
		int nChance = (int)min((__int64)nMaxRandRate, (__int64)nTotal * min(nPercent, 1100) / 100);
		if (!nTotal || nRoll >= nChance)
			return -1;
		nRoll = g_Random(nTotal);
	}
	nTotal = 0;
	for (int i = 0; i < nCount; i++)
	{
		int nWeight = min(max(0, pItemParam[i].nRate), nMaxRandRate - nTotal);
		if (nRoll >= nTotal && nRoll < nTotal + nWeight)
			return i;
		nTotal += nWeight;
	}
	return -1;
}

void KNpc::LoseSingleItem(KItemDropRate *pDropRate, int nBelongPlayer)
{
	if (!pDropRate || pDropRate->nMaxRandRate <= 0)
		return;

	if (pDropRate->nMaxItemLevelScale <= 0 || pDropRate->nMinItemLevelScale <= 0)
		return;

	int nPercent = 100;
	if (nBelongPlayer > 0 && nBelongPlayer < MAX_PLAYER && Player[nBelongPlayer].m_nIndex > 0)
		nPercent += Npc[Player[nBelongPlayer].m_nIndex].m_SkillList.GetPlayerBuffValue(15);
	int i = pDropRate->GetDropIndex(nPercent);
	if (i < 0)
		return;

	int nGenre, nSeries, nLuck, nDetail, nParticular, nLevel, pnMagicLevel[6];
	nGenre = pDropRate->pItemParam[i].nGenre;
	nDetail = pDropRate->pItemParam[i].nDetailType;
	nParticular = pDropRate->pItemParam[i].nParticulType;
	nSeries = m_Series;
	nLuck = Player[nBelongPlayer].m_nCurLucky;

	int nMaxLevel = m_Level / pDropRate->nMaxItemLevelScale;
	int nMinLevel = m_Level / pDropRate->nMinItemLevelScale;

	if (nMaxLevel > pDropRate->nMaxItemLevel)
		nMaxLevel = pDropRate->nMaxItemLevel;

	if (nMaxLevel < pDropRate->nMinItemLevel)
		nMaxLevel = pDropRate->nMinItemLevel;
	if (nMinLevel > pDropRate->nMaxItemLevel)
		nMinLevel = pDropRate->nMaxItemLevel;
	if (nMinLevel < pDropRate->nMinItemLevel)
		nMinLevel = pDropRate->nMinItemLevel;

	if (nMaxLevel < nMinLevel)
	{
		int nTemp = nMinLevel;
		nMinLevel = nMaxLevel;
		nMaxLevel = nTemp;
	}
	
	nLevel = g_Random(nMaxLevel - nMinLevel + 1) + nMinLevel;

	if (ItemGen.UsesClassMagicWeights(g_SubWorldSet.GetGameVersion()))
	{
		// 当前词条数量和逐条出现概率由原magiccount/概率表及职业权重决定。
		// MagicRate=1表示启用词条，不能交给旧版g_Random(1)而恒定生成白装。
		for (int j = 0; j < 6; j++)
			pnMagicLevel[j] = pDropRate->nMagicRate > 0 ? nLevel : 0;
	}
	else
	{
		BOOL	bSkip = FALSE;
		for (int j = 0; j < 6; j++)
		{
			if (!bSkip)
			{
				 if (g_Random(pDropRate->nMagicRate))
				 {
					 pnMagicLevel[j] = nLevel;
				 }
				 else
				 {
					 pnMagicLevel[j] = 0;
					 bSkip = TRUE;
				 }
			}
			else
			{
				pnMagicLevel[j] = 0;
			}
		}
	}

	// 当前材料表没有等级列，材料等级由原资源加载为0，不套用装备等级比例。
	if (nGenre == item_materials)
		nLevel = 0;
	else if (nGenre == item_medicine || nGenre == item_skillbook)
	{
		int nTemplateLevel = ItemGen.ResolveDropItemLevel(nGenre, nDetail, nParticular,
			nLevel, g_SubWorldSet.GetGameVersion());
		if (nTemplateLevel < 0)
		{
			g_DebugLog("[Drop] Missing or ambiguous template: npc=%s, level=%d, entry=%d, genre=%d, detail=%d, particular=%d, itemLevel=%d",
				Name, m_Level, i + 1, nGenre, nDetail, nParticular, nLevel);
			return;
		}
		nLevel = nTemplateLevel;
	}

	int nIdx = ItemSet.Add(nGenre, nSeries, nLevel, nLuck, nDetail, nParticular, pnMagicLevel, g_SubWorldSet.GetGameVersion());

	if (nIdx <= 0)
		return;

	int		nX, nY;
	POINT	ptLocal;
	KMapPos	Pos;

	GetMpsPos(&nX, &nY);
	ptLocal.x = nX;
	ptLocal.y = nY;
	SubWorld[m_SubWorldIndex].GetFreeObjPos(ptLocal);
	
	Pos.nSubWorld = m_SubWorldIndex;
	SubWorld[m_SubWorldIndex].Mps2Map(ptLocal.x, ptLocal.y, 
		&Pos.nRegion, &Pos.nMapX, &Pos.nMapY, 
		&Pos.nOffX, &Pos.nOffY);

	int nObj;
	KObjItemInfo sInfo;
	sInfo.m_nItemID = nIdx;
	sInfo.m_nItemWidth = Item[nIdx].GetWidth();
	sInfo.m_nItemHeight = Item[nIdx].GetHeight();
	sInfo.m_nMoneyNum = 0;
	strcpy(sInfo.m_szName, Item[nIdx].GetName());
	sInfo.m_nColorID = 0;
	sInfo.m_nMovieFlag = 1;
	sInfo.m_nSoundFlag = 1;
	nObj = ObjSet.Add(Item[nIdx].GetObjIdx(), Pos, sInfo);
	if (nObj == -1)
	{
		ItemSet.Remove(nIdx);
	}
	else
	{
		if (nBelongPlayer > 0)
			Object[nObj].SetItemBelong(nBelongPlayer);
		else
			Object[nObj].SetItemBelong(-1);
	}
}


// 返回真实地面对象索引，失败不消耗传入物品，供死亡Lua原子提交使用。
int KNpc::DropScriptItem(int nItem, int nPlayer)
{
	if (nItem <= 0 || nItem >= MAX_ITEM || !Item[nItem].GetID() || m_RegionIndex < 0)
		return 0;
	POINT Point;
	int nX = 0, nY = 0;
	GetMpsPos(&nX, &nY);
	Point.x = nX;
	Point.y = nY;
	SubWorld[m_SubWorldIndex].GetFreeObjPos(Point);
	KMapPos Pos;
	Pos.nSubWorld = m_SubWorldIndex;
	SubWorld[m_SubWorldIndex].Mps2Map(Point.x, Point.y, &Pos.nRegion,
		&Pos.nMapX, &Pos.nMapY, &Pos.nOffX, &Pos.nOffY);
	if (Pos.nRegion < 0)
		return 0;
	KObjItemInfo Info = {};
	Info.m_nItemID = nItem;
	Info.m_nItemWidth = Item[nItem].GetWidth();
	Info.m_nItemHeight = Item[nItem].GetHeight();
	Info.m_nMovieFlag = Info.m_nSoundFlag = 1;
	g_StrCpyLen(Info.m_szName, Item[nItem].GetName(), sizeof(Info.m_szName));
	int nObject = ObjSet.Add(Item[nItem].GetObjIdx(), Pos, Info);
	if (nObject <= 0)
		return 0;
	Object[nObject].SetItemBelong(nPlayer);
	return nObject;
}

void KNpc::Revive()
{	
	//RestoreLiveData();
	RestoreNpcBaseInfo();
	int nRegion, nMapX, nMapY, nOffX, nOffY;
	SubWorld[m_SubWorldIndex].Mps2Map(m_OriginX, m_OriginY, &nRegion, &nMapX, &nMapY, &nOffX, &nOffY);
	m_RegionIndex = nRegion;
	m_MapX = nMapX;
	m_MapY = nMapY;
	m_MapZ = 0;
	m_OffX = nOffX;
	m_OffY = nOffY;
	if (m_RegionIndex < 0)
		return;
	SubWorld[m_SubWorldIndex].m_Region[m_RegionIndex].AddRef(m_MapX, m_MapY, obj_npc);
#ifdef _SERVER
	//SubWorld[m_SubWorldIndex].m_WorldMessage.Send(GWM_NPC_CHANGE_REGION, VOID_REGION, nRegion, m_Index);
	SubWorld[m_SubWorldIndex].NpcChangeRegion(VOID_REGION, nRegion, m_Index);	// spe 03/06/28
#else
	SubWorld[0].NpcChangeRegion(VOID_REGION, SubWorld[0].m_Region[nRegion].m_RegionID, m_Index);
#endif
	DoStand();
	m_ProcessAI = 1;
	m_ProcessState = 1;
	m_AiAddLifeTime = 0;
#ifdef _SERVER
	RefreshHardNpc();
#endif
}

void KNpc::RestoreLiveData()
{

}
#endif

#ifdef	_SERVER
// 向周围九屏广播
void	KNpc::SendDataToNearRegion(void* pBuffer, DWORD dwSize)
{
	_ASSERT(m_RegionIndex >= 0);
	if (m_RegionIndex < 0)
		return;

	POINT	POff[8] = 
	{
		{0, 32},
		{-16, 32},
		{-16, 0},
		{-16, -32},
		{0, -32},
		{16, -32},
		{16, 0},
		{16, 32},
	};
	int nMaxCount = MAX_BROADCAST_COUNT;
	SubWorld[m_SubWorldIndex].m_Region[m_RegionIndex].BroadCast(pBuffer, dwSize, nMaxCount, m_MapX, m_MapY);
	for (int i= 0; i < 8; i++)
	{
		if (SubWorld[m_SubWorldIndex].m_Region[m_RegionIndex].m_nConnectRegion[i] < 0)
			continue;
		SubWorld[m_SubWorldIndex].m_Region[SubWorld[m_SubWorldIndex].m_Region[m_RegionIndex].m_nConnectRegion[i]].BroadCast(pBuffer, dwSize, nMaxCount, m_MapX - POff[i].x, m_MapY - POff[i].y);
	}
}
#endif

#ifdef	_SERVER
//-----------------------------------------------------------------------------
//	功能：死亡时候计算PK值
//-----------------------------------------------------------------------------
int		KNpc::DeathCalcPKValue(int nKiller)
{
	// 出错
	if (nKiller <= 0 || nKiller >= MAX_NPC)
		return enumDEATH_MODE_NPC_KILL;
	
	if (m_nCurPKPunishState == enumDEATH_MODE_PKBATTLE_PUNISH)
		return enumDEATH_MODE_PKBATTLE_PUNISH;

	// 玩家之间，城镇内
	if (this->m_Kind != kind_player || Npc[nKiller].m_Kind != kind_player || !m_FightMode)
		return enumDEATH_MODE_NPC_KILL;
	// 如果是切磋，不计算
	if (Player[m_nPlayerIdx].m_cPK.GetExercisePKAim() == Npc[nKiller].m_nPlayerIdx)
		return enumDEATH_MODE_PLAYER_NO_PUNISH;
	// 如果是仇杀
	if (Player[m_nPlayerIdx].m_cPK.GetEnmityPKState() == enumPK_ENMITY_STATE_PKING &&
		Player[m_nPlayerIdx].m_cPK.GetEnmityPKAim() == Npc[nKiller].m_nPlayerIdx)
	{
		if (Player[Npc[nKiller].m_nPlayerIdx].m_cPK.IsEnmityPKLauncher())
			Player[Npc[nKiller].m_nPlayerIdx].m_cPK.AddPKValue(NpcSet.m_nEnmityAddPKValue);
		return enumDEATH_MODE_PLAYER_PUNISH;
	}
	// 如果等级差过大，算PK新手(HLv:LLv >= 3:2)
	if (m_Level <= 50 && Npc[nKiller].m_Level * 2 >= m_Level * 3)
	{
		if (!Player[m_nPlayerIdx].m_cPK.GetNormalPKState())
		{
			if (Npc[nKiller].m_CurrentCamp == camp_free)
				Player[Npc[nKiller].m_nPlayerIdx].m_cPK.AddPKValue(NpcSet.m_nKillerPKFactionAddPKValue);
			else
				Player[Npc[nKiller].m_nPlayerIdx].m_cPK.AddPKValue(NpcSet.m_nFactionPKFactionAddPKValue);
		}
		return enumDEATH_MODE_PLAYER_PUNISH;
	}

	return enumDEATH_MODE_PLAYER_PUNISH;
}
#endif

#ifdef	_SERVER
//-----------------------------------------------------------------------------
//	功能：查找周围9个Region中是否有指定的 player
//-----------------------------------------------------------------------------
BOOL	KNpc::CheckPlayerAround(int nPlayerIdx)
{
	if (nPlayerIdx <= 0 || m_RegionIndex < 0)
		return FALSE;
	if (SubWorld[m_SubWorldIndex].m_Region[m_RegionIndex].CheckPlayerIn(nPlayerIdx))
		return TRUE;
	int		nRegionNo;
	for (int i = 0; i < 8; i++)
	{
		nRegionNo = SubWorld[m_SubWorldIndex].m_Region[m_RegionIndex].m_nConnectRegion[i];
		if ( nRegionNo < 0)
			continue;
		if (SubWorld[m_SubWorldIndex].m_Region[nRegionNo].CheckPlayerIn(nPlayerIdx))
			return TRUE;
	}
	return FALSE;
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：设定头顶状态
//-------------------------------------------------------------------------
void	KNpc::SetMenuState(int nState, char *lpszSentence, int nLength)
{
	this->m_DataRes.SetMenuState(nState, lpszSentence, nLength);
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：获得头顶状态
//-------------------------------------------------------------------------
int		KNpc::GetMenuState()
{
	return this->m_DataRes.GetMenuState();
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：查找周围9个Region中是否有指定 ID 的 npc
//-------------------------------------------------------------------------
DWORD	KNpc::SearchAroundID(DWORD dwID)
{
	int		nIdx, nRegionNo;
	nIdx = SubWorld[0].m_Region[m_RegionIndex].SearchNpc(dwID);
	if (nIdx)
		return nIdx;
	for (int i = 0; i < 8; i++)
	{
		nRegionNo = SubWorld[0].m_Region[m_RegionIndex].m_nConnectRegion[i];
		if ( nRegionNo < 0)
			continue;
		nIdx = SubWorld[0].m_Region[nRegionNo].SearchNpc(dwID);
		if (nIdx)
			return nIdx;
	}
	return 0;
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：设定特殊的只播放一遍的随身spr文件
//-------------------------------------------------------------------------
void	KNpc::SetSpecialSpr(char *lpszSprName)
{
	m_DataRes.SetSpecialSpr(lpszSprName);
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：设定瞬间特效
//-------------------------------------------------------------------------
void	KNpc::SetInstantSpr(int nNo)
{
	char	szName[FILE_NAME_LENGTH];
	szName[0] = 0;
	NpcSet.m_cInstantSpecial.GetSprName(nNo, szName, sizeof(szName));
	if (szName[0])
		this->SetSpecialSpr(szName);
}
#endif

#ifndef _SERVER
int		KNpc::GetNormalNpcStandDir(int nFrame)
{
	return m_DataRes.GetNormalNpcStandDir(nFrame);
}
#endif

#ifdef _SERVER
//重新更新角色状态信息数据
void	KNpc::UpdateNpcStateInfo()
{
	int i = 0;
	memset(m_btStateInfo, 0 ,sizeof(BYTE) * MAX_NPC_RECORDER_STATE);
	KStateNode *pNode = (KStateNode*)m_StateSkillList.GetTail();

	if (m_ActiveAuraID)
	{
		int nLevel = m_SkillList.GetCurrentLevel(m_ActiveAuraID);
		if (nLevel > 0)
		{
			int nSpecialID = 0;
			KSkill * pOrdinSkill = (KSkill *) g_SkillManager.GetSkill(m_ActiveAuraID, nLevel);
			if (pOrdinSkill)
            {
				if (nSpecialID = pOrdinSkill->GetStateSpecailId())
					m_btStateInfo[i++] = nSpecialID;
            }
		}
	}

	while ( pNode && i < MAX_NPC_RECORDER_STATE)
	{
		if (pNode->m_StateGraphics > 0)
			m_btStateInfo[i++] = pNode->m_StateGraphics;
		pNode = (KStateNode*)pNode->GetPrev();
	}

}

//广播状态数据
void	KNpc::BroadCastState()
{
	if (m_RegionIndex < 0)
		return;

	GAME_NPC_STATE_SYNC StateInfo;
	memset(&StateInfo, 0, sizeof(StateInfo));
	StateInfo.ProtocolType	= 0x8A;
	StateInfo.ID				= m_dwID;
	int i;
	for (i = 0; i < 8 && i < MAX_NPC_RECORDER_STATE; i++)
		StateInfo.StateGraphics[i] = m_btStateInfo[i];

	POINT	POff[8] = 
	{
		{0, 32},
		{-16, 32},
		{-16, 0},
		{-16, -32},
		{0, -32},
		{16, -32},
		{16, 0},
		{16, 32},
	};
	int nMaxCount = MAX_BROADCAST_COUNT;
	CURREGION.BroadCast(&StateInfo, sizeof(StateInfo), nMaxCount, m_MapX, m_MapY);
	for (i= 0; i < 8; i++)
	{
		if (CONREGIONIDX(i) == -1)
			continue;
		CONREGION(i).BroadCast(&StateInfo, sizeof(StateInfo), nMaxCount, m_MapX - POff[i].x, m_MapY - POff[i].y);
	}
}
#endif

#ifndef _SERVER
void	KNpc::SetNpcState(BYTE* pNpcState)
{
	ClearNpcState();
	if (!pNpcState)
		return ;
	for (int i = 0; i < MAX_NPC_RECORDER_STATE; i++)
	{
		if (*(pNpcState + i) != 0)
		{
			KStateNode * pNewNode = new KStateNode;
			pNewNode->m_StateGraphics = *(pNpcState + i);
			m_StateSkillList.AddTail(pNewNode);
		}
	}
}
#endif
void	KNpc::ClearNpcState()
{
	KStateNode * pNode = (KStateNode*)m_StateSkillList.GetHead();
	KStateNode * pTempNode = NULL;
	
	while(pNode)
	{
		pTempNode = pNode;
		pNode = (KStateNode*) pNode->GetNext();
		pTempNode->Remove();
		delete pTempNode;
	}
	return;
}


void	KNpc::RestoreNpcBaseInfo()
{

	m_CurrentCamp = m_Camp;
	m_ActiveSkillID = 0;
	m_ActiveAuraID = 0;

	m_nPeopleIdx = 0;
	m_nLastDamageIdx = 0;
	m_nLastPoisonDamageIdx = 0;
	m_nObjectIdx = 0;

	m_CurrentLife			= m_LifeMax;
	m_CurrentLifeMax		= m_LifeMax;
	m_CurrentLifeReplenish	= m_LifeReplenish;
	m_CurrentMana			= m_ManaMax;
	m_CurrentManaMax		= m_ManaMax;
	m_CurrentManaReplenish	= m_ManaReplenish;
	m_CurrentStamina		= m_StaminaMax;
	m_CurrentStaminaMax		= m_StaminaMax;
	m_CurrentStaminaGain	= m_StaminaGain;
	m_CurrentStaminaLoss	= m_StaminaLoss;

	memset(&m_CurrentFireDamage, 0, sizeof(m_CurrentFireDamage));
	memset(&m_CurrentColdDamage, 0, sizeof(m_CurrentColdDamage));
	memset(&m_CurrentLightDamage, 0, sizeof(m_CurrentLightDamage));
	memset(&m_CurrentPoisonDamage, 0, sizeof(m_CurrentPoisonDamage));

	m_CurrentAttackRating	= m_AttackRating;
	m_CurrentExDefend = m_ExDefend;
	m_CurrentDefend			= m_Defend;

	m_CurrentEarthResist = m_EarthResist;
	m_CurrentEarthResistMax = m_EarthResistMax;
	m_CurrentEarthEnhance = 0;
	m_CurrentFireResist		= m_FireResist;
	m_CurrentColdResist		= m_ColdResist;
	m_CurrentPoisonResist	= m_PoisonResist;
	m_CurrentLightResist	= m_LightResist;
	m_CurrentPhysicsResist	= m_PhysicsResist;
	m_CurrentFireResistMax	= m_FireResistMax;
	m_CurrentColdResistMax	= m_ColdResistMax;
	m_CurrentPoisonResistMax = m_PoisonResistMax;
	m_CurrentLightResistMax	= m_LightResistMax;
	m_CurrentPhysicsResistMax  = m_PhysicsResistMax;

	m_CurrentWalkSpeed		= m_WalkSpeed;
	m_CurrentRunSpeed		= m_RunSpeed;
	m_CurrentAttackSpeed	= m_AttackSpeed;
	m_CurrentCastSpeed		= m_CastSpeed;
	m_CurrentVisionRadius	= m_VisionRadius;
	m_CurrentActiveRadius	= m_ActiveRadius;
	m_CurrentHitRecover		= m_HitRecover;
	m_CurrentTreasure		= m_Treasure;

	m_CurrentDamage2Mana	= 0;
	m_CurrentManaPerEnemy	= 0;
	m_CurrentLifeStolen		= 0;
	m_CurrentManaStolen		= 0;
	m_CurrentStaminaStolen	= 0;
	m_CurrentKnockBack		= 0;	
	m_CurrentDeadlyStrike	= 0;
	m_CurrentBlindEnemy		= 0;
	m_CurrentPiercePercent	= 0;
	m_CurrentFreezeTimeReducePercent	= 0;
	m_CurrentPoisonTimeReducePercent	= 0;
	m_CurrentStunTimeReducePercent		= 0;
	m_CurrentFireEnhance	= 0;
	m_CurrentColdEnhance	= 0;
	m_CurrentPoisonEnhance	= 0;
	m_CurrentLightEnhance	= 0;
	m_CurrentPhysicsEnhance = 0;
	m_CurrentRangeEnhance	= 0;
	m_CurrentHandEnhance	= 0;
	ZeroMemory(m_CurrentMeleeEnhance, sizeof(m_CurrentMeleeEnhance));
	ClearStateSkillEffect();
	ClearNormalState();
	ZeroMemory(m_CurrentAdditionalAttrib, sizeof(m_CurrentAdditionalAttrib));

}

#ifndef _SERVER
void KNpc::DrawBorder()
{
	if (m_Index <= 0)
		return;

	m_DataRes.DrawBorder();
}

int KNpc::DrawMenuState(int n)
{
	if (m_Index <= 0)
		return n;

	return m_DataRes.DrawMenuState(n);
}

void KNpc::DrawBlood()
{
	if (m_Kind != kind_normal)
		return;

	int nFontSize = 12;
//	KRUShadow	Blood;
//
//	char	szString[128];
//	strcpy(szString, Name);
//	if (m_FreezeState.nTime || m_PoisonState.nTime || m_ConfuseState.nTime || m_StunState.nTime)
//	{
//		strcat(szString, "(");
//		if (m_FreezeState.nTime)
//			strcat(szString, "冰");
//		if (m_PoisonState.nTime)
//			strcat(szString, "毒");
//		if (m_ConfuseState.nTime)
//			strcat(szString, "乱");
//		if (m_StunState.nTime)
//			strcat(szString, "晕");
//		strcat(szString, ")");
//	}
//
//	int nLength = g_StrLen(szString) * nFontSize / 2;
//	int nX = 400 - nLength / 2;
//	int nY = 28;
//	nLength += 40;
//
//	Blood.Color.Color_b.r = 130;
//	Blood.Color.Color_b.g = 30;
//	Blood.Color.Color_b.b = 30;
//	Blood.Color.Color_b.a = 10;
//	Blood.oPosition.nX = nX - 20;
//	Blood.oPosition.nY = nY;
//	Blood.oPosition.nZ = 0;
//	Blood.oEndPos.nX = Blood.oPosition.nX + nLength * m_CurrentLife / m_CurrentLifeMax;
//	Blood.oEndPos.nY = nY + 16;
//
//	g_pRepresent->DrawPrimitives(1, &Blood, RU_T_SHADOW, TRUE);
//
//	Blood.Color.Color_b.r = 30;
//	Blood.oPosition.nX = Blood.oEndPos.nX;
//	Blood.oEndPos.nX = nX - 20 + nLength;
//
//	g_pRepresent->DrawPrimitives(1, &Blood, RU_T_SHADOW, TRUE);
//
//	g_pRepresent->OutputText(nFontSize, szString, KRF_ZERO_END, nX, nY + 2, 0xffffffff);

	
	int nHeightOff = GetNpcPate();
	//if (NpcSet.CheckShowLife())
	{
		nHeightOff = PaintLife(nHeightOff, true);
		nHeightOff += SHOW_SPACE_HEIGHT;
	}
	//if (NpcSet.CheckShowName())
	{
		nHeightOff = PaintInfo(nHeightOff, true);
	}
}
#endif

#ifdef _SERVER
int KNpc::SetPos(int nX, int nY)
{
	if (m_SubWorldIndex < 0)
	{
		_ASSERT(0);
		return 0;
	}
	int nRegion, nMapX, nMapY, nOffX, nOffY;
	SubWorld[m_SubWorldIndex].Mps2Map(nX, nY, &nRegion, &nMapX, &nMapY, &nOffX, &nOffY);

	if (nRegion < 0)
	{
		g_DebugLog("[Script]SetPos error:SubWorld:%d, Pos(%d, %d)", SubWorld[m_SubWorldIndex].m_SubWorldID, nX, nY);
		return 0;
	}

#ifdef _SERVER
	ResetPlayerMovement();
#endif
	int nOldRegion = m_RegionIndex;
	if (m_RegionIndex >= 0)
	{
		SubWorld[m_SubWorldIndex].m_Region[m_RegionIndex].DecRef(m_MapX, m_MapY, obj_npc);
	}
	m_RegionIndex = nRegion;
	m_MapX = nMapX;
	m_MapY = nMapY;
	m_MapZ = 0;
	m_OffX = nOffX;
	m_OffY = nOffY;

	if (nOldRegion != nRegion)
	{
		SubWorld[m_SubWorldIndex].NpcChangeRegion(nOldRegion, nRegion, m_Index);
		if (IsPlayer())
			SubWorld[m_SubWorldIndex].PlayerChangeRegion(nOldRegion, nRegion, m_nPlayerIdx);
	}
	SubWorld[m_SubWorldIndex].m_Region[nRegion].AddRef(m_MapX, m_MapY, obj_npc);

	SendCommand(do_none);
	m_DesX = nX;
	m_DesY = nY;
	DoStand();
	m_ProcessAI = 1;
	m_ProcessState = 1;
	m_TrapScriptID = SubWorld[m_SubWorldIndex].m_Region[m_RegionIndex].GetTrap(m_MapX, m_MapY);
	if (IsPlayer())
		SendPositionSync(Player[m_nPlayerIdx].m_nNetConnectIdx);
	return 1;
}
#endif

#ifdef _SERVER
int KNpc::ChangeWorld(DWORD dwSubWorldID, int nX, int nY)
{
	int nTargetSubWorld = g_SubWorldSet.SearchWorld(dwSubWorldID);

	if (!IsPlayer())
		return 0;
	
	
	// 不在这台服务器上
	if (-1 == nTargetSubWorld)
	{
		if (m_SubWorldIndex >= 0)
		SubWorld[m_SubWorldIndex].m_MissionArray.RemovePlayer(m_nPlayerIdx);
		TobeExchangeServer(dwSubWorldID, nX, nY);
		g_DebugLog("[Map]World%d haven't been loaded!", dwSubWorldID);

		return 2;	// 需要加切换服务器的处理 -- spe
	}

#ifdef _SERVER
	ResetPlayerMovement();
#endif
	Player[m_nPlayerIdx].CloseStoreBox();
	Player[m_nPlayerIdx].m_nPrePayMoney = 0;// 不是跨服务器，不用还钱
	// 切换的世界就是本身
	if (nTargetSubWorld == m_SubWorldIndex)
	{
		// 只需切换座标
		int nResult = SetPos(nX, nY);
		if (nResult)
		{
			int nFightState = SubWorld[nTargetSubWorld].ResolveFightState(m_FightMode);
			if (nFightState != m_FightMode)
			{
				SetFightMode(nFightState);
				SendSyncData(Player[m_nPlayerIdx].m_nNetConnectIdx);
			}
			NpcSet.MoveOwnedSummon(m_Index);
		}
		return nResult;
	}
	
	int nRegion, nMapX, nMapY, nOffX, nOffY;
	SubWorld[nTargetSubWorld].Mps2Map(nX, nY, &nRegion, &nMapX, &nMapY, &nOffX, &nOffY);
	// 切换到的坐标非法
	if (nRegion < 0)
	{
		g_DebugLog("[Map]Change Pos(%d,%d) Invalid!", nX, nY);
		return 0;
	}
	
	if (m_SubWorldIndex >= 0)
	SubWorld[m_SubWorldIndex].m_MissionArray.RemovePlayer(m_nPlayerIdx);
	
	// 客户端DB/0仅在主人没有附属宠物时创建；先释放旧地图的附属对象。
	// 这里只清理客户端显示，不能修改存档中的召出状态。
	if (Player[m_nPlayerIdx].m_Pet.Type)
		Player[m_nPlayerIdx].SendPetRemoveData(Player[m_nPlayerIdx].m_nNetConnectIdx);

	// 在旧地图坐标及区域仍有效时通知观察者，不能只删除服务端链表。
	NpcSet.BroadcastRemove(m_Index, Player[m_nPlayerIdx].m_nNetConnectIdx);

	// 真正开始切换工作
	if (m_SubWorldIndex >= 0 && m_RegionIndex >= 0)
	{
		SubWorld[m_SubWorldIndex].m_Region[m_RegionIndex].RemoveNpc(m_Index);// m_WorldMessage.Send(GWM_NPC_REMOVE, m_RegionIndex, m_Index);
		SubWorld[m_SubWorldIndex].m_Region[m_RegionIndex].DecRef(m_MapX, m_MapY, obj_npc);
	}

	int nSourceSubWorld = m_SubWorldIndex;
	int nSourceRegion = m_RegionIndex;

	m_SubWorldIndex = nTargetSubWorld;
	m_FightMode = SubWorld[nTargetSubWorld].ResolveFightState(m_FightMode);
	m_RegionIndex = nRegion;
	m_MapX = nMapX;
	m_MapY = nMapY;
	m_MapZ = 0;
	m_OffX = nOffX;
	m_OffY = nOffY;
	SubWorld[nTargetSubWorld].m_Region[nRegion].AddNpc(m_Index);// m_WorldMessage.Send(GWM_NPC_ADD, nRegion, m_Index);	
	SubWorld[nTargetSubWorld].m_Region[nRegion].AddRef(m_MapX, m_MapY, obj_npc);
	SendCommand(do_none);
	m_DesX = nX;
	m_DesY = nY;
	DoStand();
	m_ProcessAI = 1;
	m_TrapScriptID = SubWorld[nTargetSubWorld].m_Region[nRegion].GetTrap(m_MapX, m_MapY);

	g_DebugLog("[Portal] player=%d map=%lu position=(%d,%d)", m_nPlayerIdx, dwSubWorldID, nX, nY);
	if (IsPlayer())
	{
		SubWorld[nTargetSubWorld].SendSyncData(m_Index, Player[m_nPlayerIdx].m_nNetConnectIdx);
		SubWorld[nSourceSubWorld].RemovePlayer(nSourceRegion, m_nPlayerIdx);
		SubWorld[nTargetSubWorld].AddPlayer(nRegion, m_nPlayerIdx);
		SendSyncData(Player[m_nPlayerIdx].m_nNetConnectIdx);
		// 49加载地图、4C建立主人后，F3重建区域位置和移动快照，清除旧图预测。
		SendPositionSync(Player[m_nPlayerIdx].m_nNetConnectIdx);
	}
	NpcSet.MoveOwnedSummon(m_Index);
	return 1;
}
#endif

#ifdef _SERVER
void KNpc::TobeExchangeServer(DWORD dwMapID, int nX, int nY)
{
	if (!IsPlayer())
	{
		return;
	}

	m_OldFightMode = m_FightMode;
	m_bExchangeServer = TRUE;
	if (m_nPlayerIdx > 0 && m_nPlayerIdx <= MAX_PLAYER)
	{
		Player[m_nPlayerIdx].TobeExchangeServer(dwMapID, nX, nY);
	}
}
#endif

BOOL KNpc::IsPlayer()
{
#ifdef _SERVER
	return m_Kind == kind_player;
#else
	return m_Index == Player[CLIENT_PLAYER_INDEX].m_nIndex;
#endif
}

// 撤销单项状态，供装备限制变化等通用场景使用。
void KNpc::RemoveStateSkillEffect(int nSkillID)
{
	KStateNode* pNode = (KStateNode*)m_StateSkillList.GetHead();
	while (pNode)
	{
		if (pNode->m_SkillID != nSkillID)
		{
			pNode = (KStateNode*)pNode->GetNext();
			continue;
		}
#ifdef _SERVER
		if (IsPlayer() && g_pServer && Player[m_nPlayerIdx].m_bClientSyncReady)
		{
			GAME_STATE_EFFECT_SYNC Sync;
			memset(&Sync, 0, sizeof(Sync));
			Sync.ProtocolType = s2c_syncstateeffect;
			Sync.Length = 14;
			Sync.SkillId = nSkillID;
			Sync.Level = pNode->m_Level;
			Sync.Time = 0;
			g_pServer->PackDataToClient(Player[m_nPlayerIdx].m_nNetConnectIdx, &Sync, Sync.Length + 1);
		}
#endif
		for (int i = 0; i < MAX_SKILL_STATE; i++)
		{
			if (pNode->m_State[i].nAttribType)
				ModifyAttrib(m_Index, &pNode->m_State[i]);
		}
		pNode->Remove();
		delete pNode;
#ifdef _SERVER
		UpdateNpcStateInfo();
		BroadCastState();
#endif
		return;
	}
}

// 清除NPC身上的非被动类的技能状态
void KNpc::ClearStateSkillEffect()
{
	KStateNode* pNode;
	pNode = (KStateNode *)m_StateSkillList.GetHead();
	while(pNode)
	{
		KStateNode* pTempNode = pNode;
		pNode = (KStateNode *)pNode->GetNext();

		if (pTempNode->m_LeftTime == -1)	// 被动技能
			continue;

		if (pTempNode->m_LeftTime >= 0)
		{
			for (int i = 0; i < MAX_SKILL_STATE; i++)
			{
				if (pTempNode->m_State[i].nAttribType)
					ModifyAttrib(m_Index, &pTempNode->m_State[i]);
			}
			_ASSERT(pTempNode != NULL);
			pTempNode->Remove();
			delete pTempNode;
#ifdef _SERVER
			UpdateNpcStateInfo();
			BroadCastState();
#endif
			pTempNode = NULL;
			continue;
		}
	}
}

void KNpc::ClearNormalState()
{
#ifdef _SERVER
	BOOL bFrozen = m_FreezeState.nTime > 0;
#endif
	ZeroMemory(&m_PhysicsArmor, sizeof(m_PhysicsArmor));
	ZeroMemory(&m_ColdArmor, sizeof(m_ColdArmor));
	ZeroMemory(&m_FireArmor, sizeof(m_FireArmor));
	ZeroMemory(&m_PoisonArmor, sizeof(m_PoisonArmor));
	ZeroMemory(&m_LightArmor, sizeof(m_LightArmor));
	ZeroMemory(&m_ManaShield, sizeof(m_ManaShield));
	ZeroMemory(&m_PoisonState, sizeof(m_PoisonState));
	ZeroMemory(&m_FreezeState, sizeof(m_FreezeState));
	ZeroMemory(&m_BurnState, sizeof(m_BurnState));
	ZeroMemory(&m_ConfuseState, sizeof(m_ConfuseState));
	ZeroMemory(&m_StunState, sizeof(m_StunState));
	ZeroMemory(&m_LifeState, sizeof(m_LifeState));
	ZeroMemory(&m_ManaState, sizeof(m_ManaState));
	ZeroMemory(&m_DrunkState, sizeof(m_DrunkState));
#ifdef _SERVER
	if (bFrozen)
		SendFreezeStateSync();
#endif
}

void KNpc::CheckTrap()
{
	if (m_Kind != kind_player)
		return;
	
	if (m_Index <= 0)
		return;

	if (m_SubWorldIndex < 0 || m_RegionIndex < 0)
		return;

	DWORD	dwTrap = SubWorld[m_SubWorldIndex].m_Region[m_RegionIndex].GetTrap(m_MapX, m_MapY);
	if (m_TrapScriptID == dwTrap)
	{
		return;
	}
	else
	{
		m_TrapScriptID = dwTrap;
	}

	if (!m_TrapScriptID)
	{
		return;
	}

	if (m_nPlayerIdx <= 0 || m_nPlayerIdx >= MAX_PLAYER)
		return;
	g_DebugLog("[Trap] player=%d map=%d region=%d cell=(%d,%d) script=%lu",
		m_nPlayerIdx, SubWorld[m_SubWorldIndex].m_SubWorldID, m_RegionIndex, m_MapX, m_MapY, m_TrapScriptID);
	if (!Player[m_nPlayerIdx].ExecuteScript(m_TrapScriptID, "main", 0))
		g_DebugLog("[Trap] Script failed: player=%d script=%lu", m_nPlayerIdx, dwTrap);
}

#ifdef _SERVER
BOOL KNpc::CanSwitchRideHorse()
{
	if (!IsPlayer() || m_nPlayerIdx <= 0 || m_nPlayerIdx >= MAX_PLAYER ||
		Player[m_nPlayerIdx].m_nIndex != m_Index || Player[m_nPlayerIdx].CheckTrading() ||
		m_RegionIndex < 0 || m_SubWorldIndex < 0 || m_bExchangeServer ||
		Player[m_nPlayerIdx].m_bExchangeServer || m_CurrentLife <= 0 ||
		m_Doing == do_sit || m_Doing == do_death || m_Doing == do_revive)
		return FALSE;
	int nItem = Player[m_nPlayerIdx].m_ItemList.GetEquipment(itempart_horse);
	return nItem > 0 && nItem < MAX_ITEM && Item[nItem].GetGenre() == item_equip &&
		Item[nItem].GetDetailType() == equip_horse && m_HorseType >= 0;
}

BOOL KNpc::SwitchRideHorse(BOOL bRideHorse)
{
	bRideHorse = bRideHorse != FALSE;
	if (m_bRideHorse == bRideHorse || !CanSwitchRideHorse())
		return FALSE;
	m_bRideHorse = bRideHorse;
	// 坐骑仍在装备栏。按现有装备、被动技能和状态重算，避免多次上下马累加属性。
	Player[m_nPlayerIdx].UpdataCurData();
	Player[m_nPlayerIdx].SetNpcDamageAttrib();
	m_CurrentLife = min(m_CurrentLife, m_CurrentLifeMax);
	m_CurrentMana = min(m_CurrentMana, m_CurrentManaMax);
	m_CurrentStamina = min(m_CurrentStamina, m_CurrentStaminaMax);
	return TRUE;
}
#endif

void KNpc::SetFightMode(BOOL bFightMode)
{
	//g_DebugLog("[DEATH]SetMode:%d", bFightMode);
	m_FightMode = bFightMode;

#ifdef _SERVER
	if (this->m_Kind == kind_player)
		Player[this->m_nPlayerIdx].m_cPK.CloseAll();
#endif
}

void KNpc::TurnTo(int nIdx)
{
	if (!Npc[nIdx].m_Index || !m_Index)
		return;

	int nX1, nY1, nX2, nY2;

	GetMpsPos(&nX1, &nY1);
	Npc[nIdx].GetMpsPos(&nX2, &nY2);

	m_Dir = g_GetDirIndex(nX1, nY1, nX2, nY2);
}

void KNpc::ReCalcStateEffect()
{
	KStateNode* pNode;
	pNode = (KStateNode *)m_StateSkillList.GetHead();
	while(pNode)
	{
		// Zero-frame nodes still own their applied attributes until removal.
		// Reapply them after ResetCurrentAttributes so removal subtracts exactly once.
		if (pNode->m_LeftTime >= -1)	// 包括被动(-1)和主动(>0)
		{
			int i;
			for (i = 0; i < MAX_SKILL_STATE; i++)
			{
				if (pNode->m_State[i].nAttribType)
				{
					KMagicAttrib	MagicAttrib;
					MagicAttrib.nAttribType = pNode->m_State[i].nAttribType;
					MagicAttrib.nValue[0] = -pNode->m_State[i].nValue[0];
					MagicAttrib.nValue[1] = -pNode->m_State[i].nValue[1];
					MagicAttrib.nValue[2] = -pNode->m_State[i].nValue[2];
					ModifyAttrib(m_Index, &MagicAttrib);
				}
			}
		}
		pNode = (KStateNode *)pNode->GetNext();
	}
}

#ifndef _SERVER
extern KTabFile g_ClientWeaponSkillTabFile;
#endif

int		KNpc::GetCurActiveWeaponSkill()
{
	int nSkillId = 0;
	if (IsPlayer())
	{
		
		int nDetailType = Player[m_nPlayerIdx].m_ItemList.GetWeaponType();
		int nParticularType = Player[m_nPlayerIdx].m_ItemList.GetWeaponParticular();
		
		//近身武器
		if (nDetailType == 0)
		{
			nSkillId = g_nMeleeWeaponSkill[nParticularType];
		}//远程武器
		else if (nDetailType == 1)
		{
			nSkillId = g_nRangeWeaponSkill[nParticularType];
		}//空手
		else if (nDetailType == -1)
		{
			nSkillId = g_nHandSkill;
		}
	}
	else
	{
#ifdef _SERVER
		//Real Npc
		return 0;
#else
		if (m_Kind == kind_player) // No Local Player
		{
			g_ClientWeaponSkillTabFile.GetInteger(m_WeaponType + 1, "SkillId", 0, &nSkillId);
		}
		else						//Real Npc
		{
			return 0;//
		}
#endif
	}
	return nSkillId;
}

#ifndef _SERVER
void	KNpc::HurtAutoMove()
{
	if (this->m_Index != Player[CLIENT_PLAYER_INDEX].m_nIndex)
		return;
	if (this->m_Doing != do_hurt)
		return;
	if (m_sSyncPos.m_nDoing != do_hurt && m_sSyncPos.m_nDoing != do_stand)
		return;

	int	nFrames, nRegionIdx;

	nFrames = m_Frames.nTotalFrame - m_Frames.nCurrentFrame;
	if (nFrames <= 1)
	{
		if ((DWORD)SubWorld[0].m_Region[m_RegionIndex].m_RegionID == m_sSyncPos.m_dwRegionID)
		{
			SubWorld[0].m_Region[m_RegionIndex].DecRef(m_MapX, m_MapY, obj_npc);
			m_MapX = m_sSyncPos.m_nMapX;
			m_MapY = m_sSyncPos.m_nMapY;
			m_OffX = m_sSyncPos.m_nOffX;
			m_OffY = m_sSyncPos.m_nOffY;
			memset(&m_sSyncPos, 0, sizeof(m_sSyncPos));
			SubWorld[0].m_Region[m_RegionIndex].AddRef(m_MapX, m_MapY, obj_npc);
		}
		else
		{
			nRegionIdx = SubWorld[0].FindRegion(m_sSyncPos.m_dwRegionID);
			if (nRegionIdx < 0)
				return;
			SubWorld[0].m_Region[m_RegionIndex].DecRef(m_MapX, m_MapY, obj_npc);
			SubWorld[0].NpcChangeRegion(SubWorld[0].m_Region[m_RegionIndex].m_RegionID, SubWorld[0].m_Region[nRegionIdx].m_RegionID, m_Index);
			m_RegionIndex = nRegionIdx;
			m_dwRegionID = m_sSyncPos.m_dwRegionID;
			m_MapX = m_sSyncPos.m_nMapX;
			m_MapY = m_sSyncPos.m_nMapY;
			m_OffX = m_sSyncPos.m_nOffX;
			m_OffY = m_sSyncPos.m_nOffY;
			memset(&m_sSyncPos, 0, sizeof(m_sSyncPos));
		}
	}
	else
	{
		nRegionIdx = SubWorld[0].FindRegion(m_sSyncPos.m_dwRegionID);
		if (nRegionIdx < 0)
			return;
		int		nNpcX, nNpcY, nSyncX, nSyncY;
		int		nNewX, nNewY, nMapX, nMapY, nOffX, nOffY;
		SubWorld[0].Map2Mps(m_RegionIndex, 
			m_MapX, m_MapY,
			m_OffX, m_OffY,
			&nNpcX, &nNpcY);
		SubWorld[0].Map2Mps(nRegionIdx, 
			m_sSyncPos.m_nMapX, m_sSyncPos.m_nMapY,
			m_sSyncPos.m_nOffX, m_sSyncPos.m_nOffY,
			&nSyncX, &nSyncY);
		nNewX = nNpcX + (nSyncX - nNpcX) / nFrames;
		nNewY = nNpcY + (nSyncY - nNpcY) / nFrames;
		SubWorld[0].Mps2Map(nNewX, nNewY, &nRegionIdx, &nMapX, &nMapY, &nOffX, &nOffY);
		_ASSERT(nRegionIdx >= 0);
		if (nRegionIdx < 0)
			return;
		if (nRegionIdx != m_RegionIndex)
		{
			SubWorld[0].m_Region[m_RegionIndex].DecRef(m_MapX, m_MapY, obj_npc);
			SubWorld[0].NpcChangeRegion(SubWorld[0].m_Region[m_RegionIndex].m_RegionID, SubWorld[0].m_Region[nRegionIdx].m_RegionID, m_Index);
			m_RegionIndex = nRegionIdx;
			m_dwRegionID = m_sSyncPos.m_dwRegionID;
			m_MapX = nMapX;
			m_MapY = nMapY;
			m_OffX = nOffX;
			m_OffY = nOffY;
		}
		else
		{
			SubWorld[0].m_Region[m_RegionIndex].DecRef(m_MapX, m_MapY, obj_npc);
			m_MapX = nMapX;
			m_MapY = nMapY;
			m_OffX = nOffX;
			m_OffY = nOffY;
			SubWorld[0].m_Region[m_RegionIndex].AddRef(m_MapX, m_MapY, obj_npc);
		}
	}
}

#endif

#ifndef _SERVER
void KNpc::ProcNetCommand(NPCCMD cmd, int x /* = 0 */, int y /* = 0 */, int z /* = 0 */)
{
	switch (cmd)
	{
	case do_death:
		DoDeath();
		break;
	case do_hurt:
		DoHurt(x, y, z);
		break;
	case do_revive:
		DoStand();
		m_ProcessAI = 1;
		m_ProcessState = 1;
		SetInstantSpr(enumINSTANT_STATE_REVIVE);
		break;
	case do_stand:
		DoStand();
		m_ProcessAI = 1;
		m_ProcessState = 1;
	default:
		break;
	}
}
#endif

#ifndef _SERVER
void	KNpc::ClearBlood()
{
	m_nBloodNo		= 0;
	m_nBloodAlpha	= 0;
	m_nBloodTime	= 0;
	m_szBloodNo[0]	= 0;
}
#endif

#ifndef _SERVER
void	KNpc::SetBlood(int nNo)
{
	if (nNo <= 0)
		return;
	m_nBloodNo		= nNo;
	m_nBloodAlpha	= 0;
	m_nBloodTime	= defMAX_SHOW_BLOOD_TIME;
	sprintf(m_szBloodNo, "%d", nNo);
}
#endif

#ifndef _SERVER
int	KNpc::PaintBlood(int nHeightOffset)
{
	if (!m_szBloodNo[0])
		return nHeightOffset;

	int	nHeightOff = nHeightOffset + (defMAX_SHOW_BLOOD_TIME - m_nBloodTime) * defSHOW_BLOOD_MOVE_SPEED;
	int nFontSize = 16;
	DWORD	dwColor = SHOW_BLOOD_COLOR | (m_nBloodAlpha << 24);
	int		nMpsX, nMpsY;
	GetMpsPos(&nMpsX, &nMpsY);
	g_pRepresent->OutputText(nFontSize, m_szBloodNo, KRF_ZERO_END, nMpsX - nFontSize * g_StrLen(m_szBloodNo) / 4, nMpsY, dwColor, 0, nHeightOff);

	m_nBloodTime--;
	if (m_nBloodTime <= 0)
	{
		ClearBlood();
		return nHeightOff;
	}
	m_nBloodAlpha++;
	if (m_nBloodAlpha > 31)
		m_nBloodAlpha = 31;

	return nHeightOff;
}
#endif

#ifndef _SERVER
int	KNpc::GetNpcPate()
{
	int nHeight = m_Height + m_nStature;
	if (m_Kind == kind_player)
	{
		if (m_nSex)
			nHeight += 84;	//女
		else
			nHeight += 84;	//男

		if (m_Doing == do_sit && MulDiv(10, m_Frames.nCurrentFrame, m_Frames.nTotalFrame) >= 8)
			nHeight -= MulDiv(30, m_Frames.nCurrentFrame, m_Frames.nTotalFrame);
		
		if (m_bRideHorse)
			nHeight += 38;	//骑马
	}

	return nHeight;
}
#endif

#ifndef _SERVER
int	KNpc::GetNpcPatePeopleInfo()
{
	int nFontSize = 12;
	if (m_nChatContentLen > 0 && m_nChatNumLine > 0)
		return m_nChatNumLine * (nFontSize + 1);

	int nHeight = 0;
	if (NpcSet.CheckShowLife())
	{
		if (m_Kind == kind_player ||
			m_Kind == kind_partner)
		{
			if (m_CurrentLifeMax > 0 &&
				(relation_enemy == NpcSet.GetRelation(m_Index, Player[CLIENT_PLAYER_INDEX].m_nIndex))
				)
				nHeight += SHOW_LIFE_HEIGHT;
		}
	}
	if (NpcSet.CheckShowName())
	{
		if (nHeight != 0)
			nHeight += SHOW_SPACE_HEIGHT;//好看

		if (m_Kind == kind_player || m_Kind == kind_dialoger)
			nHeight += nFontSize + 1;
	}
	return nHeight;
}
#endif

#ifdef _SERVER
BYTE KNpc::GetClientMenuState()
{
	if (!IsPlayer() || m_nPlayerIdx <= 0 || m_nPlayerIdx >= MAX_PLAYER)
		return 0;
	KPlayer& Owner = Player[m_nPlayerIdx];
	int nState = Owner.m_cMenuState.m_nState;
	// Keep non-team menu states (trade, idle) under their existing owner.
	if (nState != PLAYER_MENU_STATE_NORMAL && nState != PLAYER_MENU_STATE_TEAMOPEN)
		return (BYTE)nState;
	if (!Owner.m_cTeam.m_nFlag || Owner.m_cTeam.m_nFigure != TEAM_CAPTAIN ||
		Owner.m_cTeam.m_nID < 0 || Owner.m_cTeam.m_nID >= MAX_TEAM)
		return 0;
	KTeam& Team = g_Team[Owner.m_cTeam.m_nID];
	if (Team.m_nCaptain != m_nPlayerIdx || !Team.IsOpen())
		return 0;
	// Native menu-state resources: 1 classic recruiting, 8 average recruiting.
	return Team.m_nAllocationMode == 0x20 ? 8 : 1;
}

void KNpc::SendMenuStateSync()
{
	if (!g_pServer || !IsPlayer() || m_nPlayerIdx <= 0 || m_nPlayerIdx >= MAX_PLAYER ||
		m_SubWorldIndex < 0 || m_RegionIndex < 0)
		return;
	BYTE Buffer[sizeof(GAME_NPC_MENU_STATE_SYNC) + MAX_SENTENCE_LENGTH];
	memset(Buffer, 0, sizeof(Buffer));
	GAME_NPC_MENU_STATE_SYNC* pSync = (GAME_NPC_MENU_STATE_SYNC*)Buffer;
	pSync->ProtocolType = 0x86;
	pSync->NpcID = m_dwID;
	pSync->State = GetClientMenuState();
	int nSentence = 0;
	if (pSync->State != 0 && pSync->State != 1 && pSync->State != 8)
	{
		const char* pText = Player[m_nPlayerIdx].m_cMenuState.m_szSentence;
		while (nSentence < MAX_SENTENCE_LENGTH && pText[nSentence])
			nSentence++;
		memcpy(Buffer + sizeof(*pSync), pText, nSentence);
	}
	pSync->Length = (WORD)(sizeof(*pSync) - 1 + nSentence);
	SendDataToNearRegion(Buffer, pSync->Length + 1);
}
#endif


#ifdef _SERVER
int KNpc::GetCombatOwner() const
{
	if (m_Kind == kind_player)
		return m_Index;
	if (m_Kind != kind_summon || m_nSummonOwner <= 0 || m_nSummonOwner >= MAX_NPC)
		return 0;
	const KNpc& Owner = Npc[m_nSummonOwner];
	return Owner.m_dwID == m_dwSummonOwner && Owner.m_Kind == kind_player &&
		Owner.m_nPlayerIdx > 0 && Owner.m_nPlayerIdx < MAX_PLAYER &&
		Player[Owner.m_nPlayerIdx].m_nIndex == m_nSummonOwner ? m_nSummonOwner : 0;
}

int KNpc::GetSummon() const
{
	if (m_nSummonIndex <= 0 || m_nSummonIndex >= MAX_NPC)
		return 0;
	const KNpc& Summon = Npc[m_nSummonIndex];
	return Summon.m_Kind == kind_summon && Summon.m_dwID == m_dwSummonId &&
		Summon.m_nSummonOwner == m_Index && Summon.m_dwSummonOwner == m_dwID ? m_nSummonIndex : 0;
}

void KNpc::RefreshSummonAttributes(BOOL bCreated)
{
	int nOwner = GetCombatOwner();
	if (!nOwner || m_Kind != kind_summon || m_NpcSettingIdx < 0 ||
		m_NpcSettingIdx >= MAX_NPCSTYLE || m_Level < 1 || m_Level >= MAX_NPC_LEVEL ||
		!g_pNpcTemplate[m_NpcSettingIdx][m_Level])
		return;
	int nLife = m_CurrentLife;
	int nOldMax = m_CurrentLifeMax;
	ResetCurrentAttributes();
	KPlayer& Owner = Player[Npc[nOwner].m_nPlayerIdx];
	m_PhysicsDamage = g_pNpcTemplate[m_NpcSettingIdx][m_Level]->m_PhysicsDamage;
	int nWeapon = Owner.m_ItemList.GetEquipment(itempart_weapon);
	if (nWeapon > 0 && Item[nWeapon].GetDurability() != 0)
	{
		int nMin, nMax;
		Owner.m_ItemList.GetWeaponDamage(&nMin, &nMax);
		m_PhysicsDamage.nValue[0] += nMin;
		m_PhysicsDamage.nValue[2] += nMax;
	}
	Owner.ReCalcEquip(m_Index);
	// Temporary states remain independent from inherited equipment bonuses.
	for (KStateNode* pNode = (KStateNode*)m_StateSkillList.GetHead(); pNode;
		pNode = (KStateNode*)pNode->GetNext())
	{
		for (int i = 0; i < MAX_SKILL_STATE; i++)
		{
			KMagicAttrib Attrib = pNode->m_State[i];
			if (Attrib.nAttribType == magic_lifepotion_v || Attrib.nAttribType == magic_manapotion_v)
				continue;
			for (int value = 0; value < 3; value++)
				Attrib.nValue[value] = -Attrib.nValue[value];
			g_NpcAttribModify.ModifyAttrib(this, &Attrib);
		}
	}
	m_CurrentLifeMax = max(1, m_CurrentLifeMax);
	m_CurrentLife = bCreated ? m_CurrentLifeMax : min(nLife, m_CurrentLifeMax);
	if (nOldMax != m_CurrentLifeMax)
	{
		BYTE Packet[] = { 0xF8, 11, 0, 0x21, 0, 0, 0, 0, 0, 0, 0, 0 };
		memcpy(Packet + 4, &m_dwID, 4);
		memcpy(Packet + 8, &m_CurrentLifeMax, 4);
		SendDataToNearRegion(Packet, sizeof(Packet));
	}
	SyncSummon();
}

static WORD SummonWord(int nValue)
{
	return (WORD)min(65535, max(0, nValue));
}

void KNpc::SyncSummon(BOOL bRemoved)
{
	int nOwner = GetCombatOwner();
	if (!nOwner || !g_pServer || m_Kind != kind_summon)
		return;
	GAME_SUMMON_SYNC Sync = {};
	Sync.ProtocolType = 0xC4;
	Sync.SkillId = bRemoved ? 0 : (WORD)m_nSummonSkill;
	Sync.LifeMax = SummonWord(m_CurrentLifeMax);
	Sync.Life = SummonWord(m_CurrentLife);
	Sync.AttackRating = SummonWord(m_CurrentAttackRating);
	Sync.Dodge = SummonWord(m_CurrentDefend);
	Sync.Defense = SummonWord(m_CurrentExDefend);
	int nMin = 0, nMax = 0;
	KSkill* pAttack = (KSkill*)g_SkillManager.GetSkill(m_SkillList.GetSkillId(1),
		m_SkillList.GetCurrentLevel(m_SkillList.GetSkillId(1)));
	if (pAttack)
	{
		KMissleMagicAttribsData* pDamage = pAttack->CreateMissleMagicAttribsData(m_Index);
		if (pDamage)
		{
			for (int i = 2; i <= 8; i++)
			{
				nMin += pDamage->m_pDamageMagicAttribs[i].nValue[0];
				nMax += pDamage->m_pDamageMagicAttribs[i].nValue[2];
			}
			delete pDamage;
		}
	}
	Sync.DamageMin = SummonWord(nMin);
	Sync.DamageMax = SummonWord(nMax);
	// Receiver 0x7BBE50 and actions 0x77F7A0: +18/+20 are signed action speeds.
	// Client 0x7BC140 copies +17 to the creature mode byte (+46).
	Sync.AttackMode = Npc[nOwner].m_bSummonActiveAttack ? 1 : 0;
	Sync.AttackSpeed = (short)min(32767, max(-32768, m_CurrentAttackSpeed));
	Sync.CastSpeed = (short)min(32767, max(-32768, m_CurrentCastSpeed));
	g_pServer->PackDataToClient(Player[Npc[nOwner].m_nPlayerIdx].m_nNetConnectIdx, &Sync, sizeof(Sync));
}
#endif

void KNpc::ResetCurrentAttributes()
{
	m_CurrentLifeMax		= m_LifeMax;
	m_CurrentManaMax		= m_ManaMax;
	m_CurrentStaminaMax	= m_StaminaMax;
	m_CurrentAttackRating	= m_AttackRating;
	m_CurrentAttackSpeed	= m_AttackSpeed;
//	m_CurrentCamp			= m_Camp;
	m_CurrentCastSpeed	= m_CastSpeed;
	ZeroMemory(&m_CurrentColdDamage, sizeof(KMagicAttrib));
	m_CurrentColdEnhance	= 0;
	m_CurrentColdResist	= m_ColdResist;
	m_CurrentColdResistMax	= m_ColdResistMax;
	m_CurrentDamage2Mana	= 0;
	m_CurrentDamageReduce	= 0;
	m_CurrentDeadlyStrike	= 0;
	m_CurrentExDefend = m_ExDefend;
	m_CurrentDefend		= m_Defend;
	m_CurrentElementDamageReduce = 0;
	ZeroMemory(&m_CurrentFireDamage, sizeof(KMagicAttrib));
	m_CurrentEarthEnhance = 0;
	m_CurrentEarthResist = m_EarthResist;
	m_CurrentEarthResistMax = m_EarthResistMax;
	m_CurrentFireEnhance	= 0;
	m_CurrentFireResist	= m_FireResist;
	m_CurrentFireResistMax	= m_FireResistMax;
	m_CurrentPhysicsEnhance = 0;
	m_CurrentHandEnhance	= 0;
	m_CurrentHitRecover	= m_HitRecover;
	m_CurrentJumpSpeed	= m_JumpSpeed;
	m_CurrentKnockBack	= 0;
	m_CurrentLifeReplenish	= m_LifeReplenish;
	m_CurrentLifeStolen	= 0;
	ZeroMemory(&m_CurrentLightDamage, sizeof(KMagicAttrib));
	m_CurrentLightEnhance	= 0;
	m_CurrentLightResist	= m_LightResist;
	m_CurrentLightResistMax = m_LightResistMax;
	m_CurrentManaPerEnemy	= 0;
	m_CurrentManaReplenish	= m_ManaReplenish;
	m_CurrentManaStolen	= 0;
	m_CurrentMeleeDmgRet	= 0;
	m_CurrentMeleeDmgRetPercent = 0;
	ZeroMemory(&m_CurrentMeleeEnhance, sizeof(m_CurrentMeleeEnhance));
	m_CurrentPhysicsResist	= m_PhysicsResist;
	m_CurrentPhysicsResistMax	= m_PhysicsResistMax;
	m_CurrentPiercePercent	= 0;
	ZeroMemory(&m_CurrentPoisonDamage, sizeof(KMagicAttrib));
	m_CurrentPoisonEnhance	= 0;
	m_CurrentPoisonResist	= m_PoisonResist;
	m_CurrentPoisonResistMax	= m_PoisonResistMax;
	m_CurrentRangeDmgRet	= 0;
	m_CurrentRangeDmgRetPercent	= 0;
	m_CurrentRangeEnhance	= 0;
	m_CurrentRunSpeed	= m_RunSpeed;
	m_CurrentSlowMissle	= 0;
	m_CurrentStaminaGain	= m_StaminaGain;
	m_CurrentStaminaLoss	= m_StaminaLoss;
	m_CurrentStaminaStolen	= 0;
	m_CurrentVisionRadius	= m_VisionRadius;
	m_CurrentWalkSpeed	= m_WalkSpeed;
	m_CurrentAddPhysicsDamage = 0;
	ZeroMemory(m_CurrentAdditionalAttrib, sizeof(m_CurrentAdditionalAttrib));
	m_CurrentFreezeTimeReducePercent = 0;
	m_CurrentPoisonTimeReducePercent = 0;
	m_CurrentStunTimeReducePercent = 0;
}
