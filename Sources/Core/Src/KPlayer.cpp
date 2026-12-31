#include "KCore.h"
#include <time.h>
#ifndef WM_MOUSEHOVER
#define WM_MOUSEHOVER 0x02A1
#endif
#include "KEngine.h"
#ifdef _SERVER
//#include "KNetServer.h"
//#include "../MultiServer/Heaven/Interface/iServer.h"
#else
//#include "KNetClient.h"
#include "../../Headers/IClient.h"
#include "Scene/KScenePlaceC.h"
#include "KIme.h"
#endif
#include "KNpc.h"
#include "KObj.h"
#include "KNpcSet.h"
#include "KSubWorld.h"
#include "KPlayer.h"

#include "LuaFuns.h"
#include "KSortScript.h"
#include "KScriptValueSet.h"
#include "KObjSet.h"
#include "KSkills.h"
#include "KPlayerSet.h"
#include "KSubWorldSet.h"
#include "KFile.h"
#include "GameDataDef.h"
#include "KBuySell.h"
//#include "MyAssert.h"
#include "MsgGenreDef.h"
#include "KItemSet.h"
#include "KItemGenerator.h"
#include "KNpcAttribModify.h"
#include "KTaskFuns.h"
#include "Text.h"
#include <time.h>

#ifdef _SERVER
#ifndef _STANDALONE
#include "../../../lib/S3DBInterface.h"
#else
#include "S3DBInterface.h"
#endif
#else
#include "CoreShell.h"
#endif

extern int LuaGetNpcTalk(Lua_State *L);

#define		defPLAYER_LOGIN_TIMEOUT			10 * 20// 10 sec
#define		defPLAYER_SAVE_TIMEOUT			30 * 20

#define		PLAYER_LEVEL_1_EXP				48
#define		PLAYER_LEVEL_ADD_ATTRIBUTE		5
#define		PLAYER_LEVEL_ADD_SKILL			3
#define		PLAYER_SHARE_EXP_DISTANCE		768
#define		PLAYER_TEAM_EXP_ADD				50

#define		MAX_APPLY_TEAM_TIME				500

#define		BASE_WALK_SPEED					5
#define		BASE_RUN_SPEED					10

#define		BASE_FIRE_RESIST_MAX			75
#define		BASE_COLD_RESIST_MAX			75
#define		BASE_POISON_RESIST_MAX			75
#define		BASE_LIGHT_RESIST_MAX			75
#define		BASE_PHYSICS_RESIST_MAX			75

#define		BASE_ATTACK_SPEED				20
#define		BASE_CAST_SPEED					20
#define		BASE_VISION_RADIUS				120
#define		BASE_HIT_RECOVER				6

#define		TOWN_PORTAL_TIME				1800


KPlayer	Player[MAX_PLAYER];
int		g_nLastNetMsgLoop;

//-------------------------------------------------------------------------
//	功能：构造函数
//-------------------------------------------------------------------------
KPlayer::KPlayer()
{
	Release();
}

//-------------------------------------------------------------------------
//	功能：析构函数
//-------------------------------------------------------------------------
KPlayer::~KPlayer()
{
	Release();
}

//-------------------------------------------------------------------------
//	功能：清空
//-------------------------------------------------------------------------
void	KPlayer::Release()
{
#ifdef _SERVER
	m_dwSelectedTargetId = 0;
	m_nSelectedTargetIndex = 0;
	m_nSelectedTargetWorld = -1;
	m_SelectedTargetStates.clear();
	m_dwLastCampChangeTime = 0;
	m_nSyncedAttackSpeed = m_nSyncedCastSpeed = -32768;
	m_wProfileLeftSkill = 1;
	m_wProfileRightSkill = 0;
	m_nSyncedLifeMax = m_nSyncedManaMax = -1;
	ZeroMemory(&m_Pet, sizeof(m_Pet));
	ZeroMemory(&m_InventoryExpansion, sizeof(m_InventoryExpansion));
	m_nInventoryPurchaseKind = 0;
	m_nInventoryPurchaseIndex = 0;
	m_nInventoryPurchaseWorld = -1;
	m_dwPetPickupTime = 0;
	m_dwPetEventTime = 0;
	m_bPetStateDirty = TRUE;
	m_bImmortalPetInitialized = FALSE;
	m_bImmortalPetWasEnabled = FALSE;
	m_bImmortalPetRefreshRequired = TRUE;
	ZeroMemory(&m_LastImmortalPetSync, sizeof(m_LastImmortalPetSync));
	m_dwUseItemScriptID = 0;
	m_dwUseItemID = 0;
	m_nUseItemWorld = -1;
	m_dwCompoundNpcID = 0;
	m_dwCompoundScriptID = 0;
	m_nCompoundWorld = -1;
	m_nCompoundMode = 0;
	m_szCompoundFunction[0] = 0;
#endif
#ifndef _SERVER
	m_RunStatus = 0;
	m_dwNextLevelLeadExp = 0;
	m_nLeftSkillID = 0;
	m_nLeftSkillLevel = 0;
	m_nRightSkillID = 0;
	m_nRightSkillLevel = 0;
	m_nSendMoveFrames = defMAX_PLAYER_SEND_MOVE_FRAME;
	m_MouseDown[0] = FALSE;
	m_MouseDown[1] = FALSE;
#endif
	m_dwID = 0;
	m_nIndex = 0;
	m_nNetConnectIdx = -1;
	m_cMenuState.Release();
	m_cTrade.Release();
	m_nAttributePoint = 0;
	m_nSkillPoint = 0;
	
	m_nStrength = 0;
	m_nDexterity = 0;
	m_nVitality = 0;
	m_nEngergy = 0;
	m_nLucky = 0;
	m_nCurStrength = 0;
	m_nCurDexterity = 0;
	m_nCurVitality = 0;
	m_nCurEngergy = 0;
	m_nCurLucky = 0;
	m_btChatSpecialChannel = 0;
	
	m_nExp = 0;
	m_nNextLevelExp = PLAYER_LEVEL_1_EXP;
	m_bExchangeServer = FALSE;
	
	m_dwLeadExp = 0;
	m_dwLeadLevel = 1;
	
	m_nPeapleIdx = 0;
	m_nObjectIdx = 0;
	m_bWaitingPlayerFeedBack = false;
	m_dwScriptDialogItemID = 0;
	m_dwScriptDialogToken = 0;
	m_bScriptNumberInput = FALSE;
	m_nScriptNumberMaximum = 0;
	m_dwRouletteToken = 0;
	m_dwRouletteScriptID = 0;
	m_nRouletteWorld = -1;
	m_dwScriptDialogScriptID = 0;
	m_nScriptDialogWorld = -1;
	m_dwScriptDialogNpcID = 0;
	m_dwCompoundNpcID = 0;
	m_dwCompoundScriptID = 0;
	m_nCompoundWorld = -1;
	m_szCompoundFunction[0] = 0;
	m_nAvailableAnswerNum = 0;
	m_btTryExecuteScriptTimes = 0;	//
	
	
#ifdef _SERVER
	m_nStoreBoxObjectID = 0;
	m_dwStoreBoxNpcID = 0;
	m_dwStoreBoxScriptID = 0;
	m_bUseReviveIdWhenLogin = 0;
	m_bCampLocked = FALSE;
	m_nWeightMax = 0;
	m_nRebirthCount = 0;
	m_btPortrait = 0;
	m_dwDeathScriptId = 0;
	
	m_sLoginRevivalPos.m_nSubWorldID = 0;
	m_sLoginRevivalPos.m_nMpsX = 0;
	m_sLoginRevivalPos.m_nMpsY = 0;
	
	m_sDeathRevivalPos.m_nSubWorldID = 0;
	m_sDeathRevivalPos.m_nMpsX = 0;
	m_sDeathRevivalPos.m_nMpsY = 0;
	
	m_sPortalPos.m_nSubWorldId = 0;
	m_sPortalPos.m_nTime = 0;
	m_sPortalPos.m_nMpsX = 0;
	m_sPortalPos.m_nMpsY = 0;
	
	m_pLastScriptCacheNode = NULL;
	m_dwLoginTime			= -1;
	//	m_uLastPingTime			= -1;
	m_bMallOpen = FALSE;
	m_bFinishLoading = FALSE;
	m_bClientSyncReady = FALSE;
	m_uMustSave = SAVE_IDLE;
	m_bIsQuiting = FALSE;
	m_TimerTask.SetOwner(this);
	m_bSleepMode = FALSE;
	m_nLastNetOperationTime = 0;
	m_nPrePayMoney = 0;
	m_nForbiddenFlag = 0;
	m_nExtPoint = 0;
	m_nChangeExtPoint = 0;
	//	ZeroMemory(m_SaveBuffer, sizeof(m_SaveBuffer));
#endif
}

//-------------------------------------------------------------------------
//	功能：设定 m_nPlayerIndex (本函数只允许在PlayerSet的Init中调用)
//-------------------------------------------------------------------------
void	KPlayer::SetPlayerIndex(int nNo)
{
	if (nNo < 0)
		m_nPlayerIndex = 0;
	else
		m_nPlayerIndex = nNo;
}

//-------------------------------------------------------------------------
//	功能：获得本实例在 Player 数组中的位置
//-------------------------------------------------------------------------
int		KPlayer::GetPlayerIndex()
{
	return m_nPlayerIndex;
}

//-------------------------------------------------------------------------
//	功能：玩家每次游戏循环都需要处理的东西
//-------------------------------------------------------------------------
void	KPlayer::Active()
{
#ifdef _SERVER
	if (m_nNetConnectIdx == -1 || m_bExchangeServer)
		return;
	
	//时间任务的处理
	if (CheckTrading() && !CanTradeWith(m_cTrade.m_nTradeDest))
	{
		TRADE_DECISION_COMMAND Cancel = {c2s_tradedecision, 0};
		TradeDecision((BYTE*)&Cancel);
	}
	if (!CheckTrading()) m_TimerTask.Activate(g_PlayerTimerCallBackFun);
	this->SendCurNormalSyncData();
	SyncSelectedTargetStates();
	// Team blood bars need B8 life data even outside the local visible region.
	// Six simulation frames match the captured periodic update cadence.
	if (m_bFinishLoading && m_cTeam.m_nFlag && m_cTeam.m_nID >= 0 && m_cTeam.m_nID < MAX_TEAM &&
		(g_SubWorldSet.GetGameTime() % 6) == 0)
	{
		g_Team[m_cTeam.m_nID].SendHealthInfo(m_nPlayerIndex);
		g_Team[m_cTeam.m_nID].SendPositionInfo(m_nPlayerIndex);
	}
	if (m_bFinishLoading && m_nIndex > 0)
	{
		Npc[m_nIndex].m_SkillList.ExpirePlayerSkillBuffs();
		NpcSet.CheckSummonDistance(m_nIndex);
	}
	
	ActivePetPickup();
	ActivePetRepair();
	DWORD dwPetTime = g_SubWorldSet.GetGameTime();
	if (m_bFinishLoading && dwPetTime - m_dwPetEventTime >= 20)
	{
		m_dwPetEventTime = dwPetTime;
		if (m_bPetStateDirty)
		{
			// 回调提交可能再次改变宠物，先清标记以保留该次变更。
			m_bPetStateDirty = FALSE;
			if (!CallPetEvent("PetOnChanged"))
				m_bPetStateDirty = TRUE;
		}
		CallPetEvent("PetOnTick");
	}
	this->m_cChat.TimerAdd();
	
	// 仇杀倒计时
	this->m_cPK.Active();
#define	defMAX_SLEEP_TIME	3600
	if (Npc[m_nIndex].m_FightMode == 0 && m_bSleepMode == FALSE && g_SubWorldSet.GetGameTime() - m_nLastNetOperationTime > defMAX_SLEEP_TIME)
	{
		NPC_SLEEP_SYNC	SleepSync;
		SleepSync.ProtocolType = s2c_npcsleepmode;
		SleepSync.bSleep = 1;
		SleepSync.NpcID = Npc[m_nIndex].m_dwID;
		Npc[m_nIndex].SendDataToNearRegion(&SleepSync, sizeof(NPC_SLEEP_SYNC));
		m_bSleepMode = TRUE;
	}
#else
	// 队伍申请人的处理
	if ( !m_cTeam.m_nFlag )
	{
		if (m_cTeam.m_nApplyCaptainID > 0)
		{
			if ( m_cTeam.m_dwApplyTimer == 0 )
			{
				m_cTeam.m_nApplyCaptainID = 0;
				
			}
			else
			{
				m_cTeam.m_dwApplyTimer--;
				if ( !NpcSet.SearchID(m_cTeam.m_nApplyCaptainID) )
				{
					m_cTeam.m_nApplyCaptainID = 0;
					m_cTeam.m_dwApplyTimer = 0;
				}
			}
		}
	}
	// 队长的处理
	else if (m_cTeam.m_nFigure == TEAM_CAPTAIN)
	{
		for (int i = 0; i < MAX_TEAM_APPLY_LIST; i++)
		{
			if (m_cTeam.m_sApplyList[i].m_dwNpcID > 0)
			{
				if (m_cTeam.m_sApplyList[i].m_dwTimer == 0)
				{
					m_cTeam.m_sApplyList[i].m_dwNpcID = 0;
					m_cTeam.UpdateInterface();
				}
				else
				{
					m_cTeam.m_sApplyList[i].m_dwTimer--;
					if ( !Npc[this->m_nIndex].SearchAroundID(m_cTeam.m_sApplyList[i].m_dwNpcID) )
					{
						m_cTeam.m_sApplyList[i].m_dwNpcID = 0;
						m_cTeam.m_sApplyList[i].m_dwTimer = 0;
						m_cTeam.UpdateInterface();
					}
				}
			}
		}
	}
	
	m_nSendMoveFrames++;
	
	// 仇杀倒计时
	this->m_cPK.Active();
	
#endif
}


void	KPlayer::ProcessMsg(KWorldMsgNode *lpMsg)
{
	switch (lpMsg->m_dwMsgType)
	{
	case GWM_PLAYER_SKILL:
		break;
	case GWM_PLAYER_RUNTO:
		break;
	case GWM_PLAYER_WALKTO:
		break;
	case GWM_PLAYER_JUMPTO:
		break;
	default:
		break;
	}	
}

#ifndef _SERVER
void KPlayer::ProcessInputMsg(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	switch(uMsg)
	{
	case WM_MOUSEMOVE:
	case WM_MOUSEHOVER:
		if (wParam & MK_LBUTTON)
			OnButtonMove(LOWORD(lParam), HIWORD(lParam),
			(wParam & ~(MK_LBUTTON | MK_MBUTTON | MK_RBUTTON)), button_left);
		else if (wParam & MK_RBUTTON)
			OnButtonMove(LOWORD(lParam), HIWORD(lParam),
			(wParam & ~(MK_LBUTTON | MK_MBUTTON | MK_RBUTTON)), button_right);
		else
			OnMouseMove(LOWORD(lParam), HIWORD(lParam));
		break;
		
	case WM_LBUTTONUP:
		OnButtonUp(LOWORD(lParam), HIWORD(lParam), button_left);
		break;
		
	case WM_LBUTTONDOWN:
		OnButtonDown(LOWORD(lParam), HIWORD(lParam), 
			(wParam & ~(MK_LBUTTON | MK_MBUTTON | MK_RBUTTON)), button_left);
		break;
		
	case WM_RBUTTONUP:
		OnButtonUp(LOWORD(lParam), HIWORD(lParam), button_right);
		break;	
		
	case WM_RBUTTONDOWN:
		OnButtonDown(LOWORD(lParam), HIWORD(lParam),
			(wParam & ~(MK_LBUTTON | MK_MBUTTON | MK_RBUTTON)), button_right);
		break;
	}
}

void KPlayer::OnButtonDown(int x,int y, int Key, MOUSE_BUTTON nButton)
{
	m_MouseDown[(int)nButton] = TRUE;
	
	FindSelectNpc(x, y, relation_all);
	FindSelectObject(x, y);
	//	Npc[m_nIndex].m_nPeopleIdx = m_nPeapleIdx;
	ProcessMouse(x, y, Key, nButton);
}

void KPlayer::OnButtonMove(int x,int y,int Key, MOUSE_BUTTON nButton)
{
	if (m_MouseDown[(int)nButton])
	{
		ProcessMouse(x, y, Key, nButton);
	}
}

void KPlayer::OnButtonUp(int x,int y,MOUSE_BUTTON nButton)
{
	m_MouseDown[(int)nButton] = 0;
}

void KPlayer::OnMouseMove(int x,int y)
{
	m_nPeapleIdx = 0;
	m_nObjectIdx = 0;
	FindSelectNpc(x, y, relation_all);
	FindSelectObject(x, y);
	if (m_nPeapleIdx)
	{
		if (Npc[m_nPeapleIdx].m_Kind == kind_dialoger)
			CoreDataChanged(GDCNI_SWITCH_CURSOR, NULL, MOUSE_CURSOR_DIALOG);
		else if (NpcSet.GetRelation(m_nIndex, m_nPeapleIdx) == relation_enemy)
			CoreDataChanged(GDCNI_SWITCH_CURSOR, NULL, MOUSE_CURSOR_FIGHT);
		else
			CoreDataChanged(GDCNI_SWITCH_CURSOR, NULL, MOUSE_CURSOR_NORMAL);
	}
	else if (m_nObjectIdx)
	{
		if (Object[m_nObjectIdx].m_nKind == Obj_Kind_MapObj)
			CoreDataChanged(GDCNI_SWITCH_CURSOR, NULL, MOUSE_CURSOR_DIALOG);
		else if (Object[m_nObjectIdx].m_nKind == Obj_Kind_Item || Object[m_nObjectIdx].m_nKind == Obj_Kind_Money)
			CoreDataChanged(GDCNI_SWITCH_CURSOR, NULL, MOUSE_CURSOR_PICK);
		else if (Object[m_nObjectIdx].m_nKind == Obj_Kind_Prop)
			CoreDataChanged(GDCNI_SWITCH_CURSOR, NULL, MOUSE_CURSOR_USE);
	}
	else
		CoreDataChanged(GDCNI_SWITCH_CURSOR, NULL, MOUSE_CURSOR_NORMAL);
}

void KPlayer::ProcessMouse(int x, int y, int Key, MOUSE_BUTTON nButton)
{
	if (CheckTrading())
		return;
	
	if (m_ItemList.m_Hand > 0)
	{
		if (nButton == button_left)
		{
			ThrowAwayItem();
			return;
		}
	}
	
	int nX = x;
	int nY = y;
	int nZ = 0;
	g_ScenePlace.ViewPortCoordToSpaceCoord(nX, nY, nZ);
	
	/*	if (Key & MK_SHIFT)
	{
	Npc[m_nIndex].SendCommand(do_jump, nX, nY);
	SendClientCmdJump(nX, nY);
	return;
}*/
	
	if (Npc[m_nIndex].IsCanInput())
	{
		int nIdx = 0;
		
		if (nButton == button_right)
		{
			nIdx = Npc[m_nIndex].m_SkillList.FindSame(m_nRightSkillID);
			g_DebugLog("[skill]right");
		}
		else
		{
			nIdx = Npc[m_nIndex].m_SkillList.FindSame(m_nLeftSkillID);
			g_DebugLog("[skill]left");
		}
		Npc[m_nIndex].SetActiveSkill(nIdx);
	}
	else
	{
		g_DebugLog("[skill]return");
		Npc[m_nIndex].m_nPeopleIdx = 0;
		return;
	}
	
	if ((Key & MK_SHIFT) || (nButton == button_right))
	{
		if (Npc[m_nIndex].m_ActiveSkillID > 0)
		{
			ISkill * pISkill = (KSkill *) g_SkillManager.GetSkill(Npc[m_nIndex].m_ActiveSkillID, 1);
			if (!pISkill) 
                return;
			
			if (pISkill->IsAura())
				return;
			int nAttackRange = pISkill->GetAttackRadius();
			
			int nTargetIdx = 0;
			//			m_nPeapleIdx = 0;
			//按照Object / Enemy / Ally 的优先级找到需要打的对象id
			
			
			if (pISkill->IsTargetAlly())
			{
				FindSelectNpc(x, y, relation_ally);
				if (m_nPeapleIdx)
				{
					nTargetIdx = m_nPeapleIdx;
				}
			}
			
			if (pISkill->IsTargetEnemy())
			{
				FindSelectNpc(x, y, relation_enemy);
				if (m_nPeapleIdx)
				{
					nTargetIdx = m_nPeapleIdx;
				}
			}
			
			if (pISkill->IsTargetObj())
			{
				FindSelectObject(x, y);
				if (m_nObjectIdx)
				{
					nTargetIdx = m_nObjectIdx;
				}
			}
			//如果技能必须指定对象，而当前位置无对象的话，直接退出
			if (pISkill->IsTargetOnly() && !nTargetIdx)
            {
				Npc[m_nIndex].m_nPeopleIdx = 0;
				m_nPeapleIdx = 0;
				return;
			}
			
			if (m_nIndex == nTargetIdx)
			{
				Npc[m_nIndex].m_nPeopleIdx = 0;
				m_nPeapleIdx = 0;
				return;
			}
			
			if ((!Npc[m_nIndex].m_SkillList.CanCast(Npc[m_nIndex].m_ActiveSkillID, SubWorld[Npc[m_nIndex].m_SubWorldIndex].m_dwCurrentTime))
				||
				(!Npc[m_nIndex].Cost(pISkill->GetSkillCostType() , pISkill->GetSkillCost(&Npc[m_nIndex]), TRUE))
				)
			{
				Npc[m_nIndex].m_nPeopleIdx = 0;
				m_nPeapleIdx = 0;
				return ;
			}
			
			//无对象，直接发坐标
			if (!nTargetIdx)
			{
				Npc[m_nIndex].SendCommand(do_skill, Npc[m_nIndex].m_ActiveSkillID, nX, nY);
				// Send to Server		
				SendClientCmdSkill(Npc[m_nIndex].m_ActiveSkillID, nX, nY);
			}
			else
			{
				if (pISkill->IsTargetOnly())
				{
					int distance = NpcSet.GetDistance(m_nIndex , nTargetIdx);
					if (distance > pISkill->GetAttackRadius())
					{
						m_nPeapleIdx = nTargetIdx;
						return ;
					}
				}
				// 
				if (m_nIndex == nTargetIdx && pISkill->GetSkillStyle() == SKILL_SS_Missles) 
					return ;
				Npc[m_nIndex].SendCommand(do_skill, Npc[m_nIndex].m_ActiveSkillID, -1, nTargetIdx);
				// Send to Server		
				SendClientCmdSkill(Npc[m_nIndex].m_ActiveSkillID, -1, Npc[nTargetIdx].m_dwID);
			}
		}
		Npc[m_nIndex].m_nPeopleIdx = 0;
		return;
	}
	
	
	if (Key == 0 )
	{
		int nRelation = NpcSet.GetRelation(m_nIndex, m_nPeapleIdx);
		if(nRelation == relation_enemy || nRelation == relation_dialog)
		{
			Npc[m_nIndex].m_nPeopleIdx = m_nPeapleIdx;
		}
		
		if (m_nSendMoveFrames >= defMAX_PLAYER_SEND_MOVE_FRAME)
		{
			m_nPickObjectIdx = m_nObjectIdx;
			Npc[m_nIndex].m_nObjectIdx = m_nPickObjectIdx;
			if (!m_RunStatus)
			{
				Npc[m_nIndex].SendCommand(do_walk, nX, nY);
				// Send to Server
				SendClientCmdWalk(nX, nY);
			}
			else
			{
				Npc[m_nIndex].SendCommand(do_run, nX, nY);
				// Send to Server
				SendClientCmdRun(nX, nY);
			}
			m_nSendMoveFrames = 0;
		}
		return;
	}
	
	/*	if (Key & MK_ALT)
	{
	Npc[m_nIndex].SendCommand(do_jump, nX, nY);
	SendClientCmdJump(nX, nY);
	}*/
}

void KPlayer::Walk(int nDir, int nSpeed)
{
	int	nMapX = Npc[m_nIndex].m_MapX;
	int nMapY = Npc[m_nIndex].m_MapY;
	int	nOffX = Npc[m_nIndex].m_OffX;
	int	nOffY = Npc[m_nIndex].m_OffY;
	int	nSubWorld = Npc[m_nIndex].m_SubWorldIndex;
	int	nRegion = Npc[m_nIndex].m_RegionIndex;
	int	nX, nY;
	
	SubWorld[nSubWorld].Map2Mps(nRegion, nMapX, nMapY, nOffX, nOffY, &nX, &nY);
	SubWorld[nSubWorld].GetMps(&nX, &nY, nSpeed * 2, nDir);
	
	if (m_RunStatus)
	{
		Npc[m_nIndex].SendCommand(do_run, nX, nY);
		// Send to Server
		if ( !CheckTrading() )
			SendClientCmdRun(nX, nY);
	}
	else
	{
		Npc[m_nIndex].SendCommand(do_walk, nX, nY);
		// Send to Server
		if (!CheckTrading())
			SendClientCmdWalk(nX, nY);
	}
}


void KPlayer::TurnLeft()
{
	if (Npc[m_nIndex].m_Doing != do_stand &&
		Npc[m_nIndex].m_Doing != do_sit)
		return;
	
	if (Npc[m_nIndex].m_Dir > 8)
		Npc[m_nIndex].m_Dir -= 8;
	else
		Npc[m_nIndex].m_Dir = MAX_NPC_DIR - 1;
}

void KPlayer::TurnRight()
{
	if (Npc[m_nIndex].m_Doing != do_stand &&
		Npc[m_nIndex].m_Doing != do_sit)
		return;
	
	if (Npc[m_nIndex].m_Dir < MAX_NPC_DIR - 9)
		Npc[m_nIndex].m_Dir += 8;
	else
		Npc[m_nIndex].m_Dir = 0;
}

void KPlayer::TurnBack()
{
	if (Npc[m_nIndex].m_Doing != do_stand &&
		Npc[m_nIndex].m_Doing != do_sit)
		return;
	
	if (Npc[m_nIndex].m_Dir < MAX_NPC_DIR / 2)
		Npc[m_nIndex].m_Dir += MAX_NPC_DIR / 2;
	else
		Npc[m_nIndex].m_Dir -= MAX_NPC_DIR / 2;
}

void KPlayer::FindSelectNpc(int x, int y, int nRelation)
{
	int	nNpcIdx = 0;
	
	nNpcIdx = NpcSet.SearchNpcAt(x, y, nRelation, 40);
	
	if (nNpcIdx)
		m_nPeapleIdx = nNpcIdx;
	else
		m_nPeapleIdx = 0;
}

void KPlayer::FindSelectObject(int x, int y)
{
	int	nObjIdx = 0;
	
	nObjIdx = ObjSet.SearchObjAt(x, y, 40);
	if (nObjIdx)
		m_nObjectIdx = nObjIdx;
	else
		m_nObjectIdx = 0;
}
// need change
int	KPlayer::NetCommandPlayerTalk(BYTE * pProtocol)
{
/*	DWORD	dwNpcID;
int		nSize;
dwNpcID = *(DWORD *) &pProtocol[1];
nSize = pProtocol[5];
int nIdx = NpcSet.SearchID(dwNpcID);

  if (ConformIdx(nIdx))
  {
		strcpy(Npc[nIdx].m_szChatBuffer, (char *)(pProtocol+6));
		Npc[nIdx].m_nCurChatTime = NPC_SHOW_CHAT_TIME_LENGTH;
		}
		
		  return (7 + nSize);	// need test
	*/
	return 0;
}


BOOL KPlayer::ConformIdx(int nIdx)
{
	if (nIdx == m_nIndex || nIdx == 0)
		return FALSE;
	return TRUE;
}
#endif

#ifdef _SERVER
BOOL KPlayer::IsWaitingRemove()
{
	if (!m_dwID)
		return FALSE;
	return m_bIsQuiting;
}

void KPlayer::WaitForRemove()
{
	m_bIsQuiting = TRUE;
}

BOOL KPlayer::IsLoginTimeOut()
{
	if (m_nNetConnectIdx != -1)
		return FALSE;
	
	if (!m_dwID)
		return FALSE;
	
	if (-1 != m_dwLoginTime &&
		g_SubWorldSet.GetGameTime() - m_dwLoginTime > defPLAYER_LOGIN_TIMEOUT)
	{
		//		m_dwLoginTime = -1;
		return TRUE;
	}
	
	return FALSE;
}


void KPlayer::LoginTimeOut()
{
	// 通知聊天好友自己下线了
	m_cChat.OffLine(m_dwID);
	
	m_pStatusLoadPlayerInfo = NULL;
	
	Release();
}

BOOL KPlayer::Save()
{
	if (m_nIndex <= 0 && m_dwID == 0)
		return FALSE;
	
		/*	if (m_uMustSave != SAVE_IDLE)
		return FALSE;
	*/
	TRoleData* pData = (TRoleData *)m_SaveBuffer;
	
	if (UpdateDBPlayerInfo((BYTE *)pData) == -1)
		return FALSE;
		/*
		#ifdef _DEBUG
		KFile File;
		char szFileName[32];
		sprintf(szFileName, "d:\\%sSave.Buf", m_PlayerName);
		File.Create(szFileName);
		File.Write(pData, pData->dwDataLen);
		File.Close();
		#endif
	*/
	_ASSERT(pData->dwDataLen < sizeof(m_SaveBuffer));
	if (pData->dwDataLen <= 0)
		return FALSE;
	
	//	m_uMustSave = SAVE_REQUEST;
	m_ulLastSaveTime = g_SubWorldSet.GetGameTime();
	return TRUE;
}

BOOL KPlayer::CanSave()
{
	if (m_nNetConnectIdx == -1)
		return FALSE;
	
	if (m_nIndex <= 0)
		return FALSE;
	
	if (m_bExchangeServer)
		return FALSE;
	
	if (m_bIsQuiting)
		return FALSE;
	
	if (CheckTrading())
	{
		return FALSE;
	}
	
	if (m_uMustSave == SAVE_DOING && g_SubWorldSet.GetGameTime() - m_ulLastSaveTime > defPLAYER_SAVE_TIMEOUT)
		return TRUE;
	
	if (m_uMustSave != SAVE_IDLE)
		return FALSE;
	
	return TRUE;
}

BOOL KPlayer::SyncReputation()
{
	if (m_nIndex <= 0 || m_nIndex >= MAX_NPC || !g_pServer)
		return FALSE;
	GAME_REPUTATION_SYNC Sync;
	Sync.ProtocolType = 0xBA;
	Sync.Reputation = m_cTask.GetSaveVal(TASKVALUE_REPUTE);
	return SUCCEEDED(g_pServer->PackDataToClient(m_nNetConnectIdx, (BYTE*)&Sync, sizeof(Sync)));
}

BOOL KPlayer::SyncMaximumWeight()
{
	if (m_nIndex <= 0 || m_nIndex >= MAX_NPC || !g_pServer)
		return FALSE;
	GAME_MAXIMUM_WEIGHT_SYNC Sync;
	Sync.ProtocolType = 0xBB;
	Sync.MaximumWeight = (DWORD)max((__int64)0, min((__int64)0x7fffffff,
		(__int64)m_nWeightMax + Npc[m_nIndex].m_CurrentAdditionalAttrib[186]));
	return SUCCEEDED(g_pServer->PackDataToClient(m_nNetConnectIdx, (BYTE*)&Sync, sizeof(Sync)));
}

int KPlayer::GetEquippedItemCount() const
{
	int nCount = 0;
	for (int i = 0; i < itempart_num; i++)
		if (m_ItemList.m_EquipItem[i])
			nCount++;
	return nCount;
}

void KPlayer::SyncRebirthAttributes(int nOldLifeMax, int nOldManaMax)
{
	if (!g_pServer || m_nNetConnectIdx < 0)
		return;
	KNpc& Role = Npc[m_nIndex];
	GAME_PLAYER_LEVEL_UP_SYNC Level = {};
	Level.ProtocolType = 0x71;
	Level.Level = (BYTE)Role.m_Level;
	Level.LifeAdd = Role.m_LifeMax - nOldLifeMax;
	Level.ManaAdd = Role.m_ManaMax - nOldManaMax;
	Level.LifeMax = Role.m_LifeMax;
	Level.ManaMax = Role.m_ManaMax;
	Level.RebirthState = 128 | m_nRebirthCount;
	g_pServer->PackDataToClient(m_nNetConnectIdx, &Level, sizeof(Level));
	SendImmortalPetData(m_nNetConnectIdx, TRUE);
	// 71 and pet deltas precede final absolute 73 values.
	int Base[4] = {m_nStrength, m_nDexterity, m_nVitality, m_nEngergy};
	int Current[4] = {m_nCurStrength, m_nCurDexterity, m_nCurVitality, m_nCurEngergy};
	for (int i = 0; i < 4; i++)
	{
		PLAYER_ATTRIBUTE_SYNC Attribute = {};
		Attribute.ProtocolType = 0x73;
		Attribute.m_btAttribute = (BYTE)i;
		Attribute.m_nBasePoint = Base[i];
		Attribute.m_nCurPoint = Current[i];
		Attribute.m_nLeavePoint = m_nAttributePoint;
		g_pServer->PackDataToClient(m_nNetConnectIdx, &Attribute, sizeof(Attribute));
	}
	SendSyncData_Skill();
	SyncMaximumWeight();
	SendCurNormalSyncData();
}

void KPlayer::ApplyRebirth(int nRetainPercent, int nInnateSkill)
{
	KNpc& Role = Npc[m_nIndex];
	int nOldLifeMax = Role.m_LifeMax;
	int nOldManaMax = Role.m_ManaMax;
	int nOldVitality = m_nVitality;
	int nOldEnergy = m_nEngergy;
	NpcSet.RemoveSummon(Role.GetSummon());
	Role.SetAuraSkill(0);
	Role.m_SkillList.ResetAuraSkillExp();
	Role.ClearStateSkillEffect();
	Role.ClearNormalState();
	m_nStrength = (int)(((__int64)m_nStrength * nRetainPercent + 99) / 100);
	m_nDexterity = (int)(((__int64)m_nDexterity * nRetainPercent + 99) / 100);
	m_nVitality = (int)(((__int64)m_nVitality * nRetainPercent + 99) / 100);
	m_nEngergy = (int)(((__int64)m_nEngergy * nRetainPercent + 99) / 100);
	Role.m_LifeMax = max(1, Role.m_LifeMax - (nOldVitality - m_nVitality) *
		PlayerSet.m_cLevelAdd.GetLifePerVitality(Role.m_Series));
	Role.m_StaminaMax = max(1, Role.m_StaminaMax - (nOldVitality - m_nVitality) *
		PlayerSet.m_cLevelAdd.GetStaminaPerVitality(Role.m_Series));
	Role.m_ManaMax = max(1, Role.m_ManaMax - (nOldEnergy - m_nEngergy) *
		PlayerSet.m_cLevelAdd.GetManaPerEnergy(Role.m_Series));
	Role.m_Level = 1;
	m_nExp = m_nAttributePoint = m_nSkillPoint = 0;
	m_nRebirthCount++;
	m_nNextLevelExp = PlayerSet.m_cLevelAdd.GetLevelExp(1, Role.m_Series, TRUE);
	KSkillList& Skills = Role.m_SkillList;
	for (int i = 1; i < MAX_NPCSKILL; i++)
	{
		NPCSKILL& Skill = Skills.m_Skills[i];
		const PLAYER_SKILL_RULE* Rule = g_SkillManager.GetPlayerRule(Skill.SkillId);
		if (Rule && !Rule->BaseSkill && Skill.SkillCategory == 0 && Skill.SkillStatus == 3)
			Skill.SkillStatus = 4;
	}
	NPCSKILL& Innate = Skills.m_Skills[Skills.FindSame(nInnateSkill)];
	Innate.SkillStatus = 3;
	Innate.SkillLevel = Innate.CurrentSkillLevel = 1;
	Innate.TotalExp = 0;
	SetBaseAttackRating();
	SetBaseDefence();
	SetBaseResistData();
	Skills.RefreshPlayerSkillLevels();
	SetNpcPhysicsDamage();
	Role.m_CurrentLife = Role.m_CurrentLifeMax;
	Role.m_CurrentMana = Role.m_CurrentManaMax;
	Role.m_CurrentStamina = Role.m_CurrentStaminaMax;
	UpdatePKCampForLevel(TRUE);
	m_ulLastSaveTime = 0;
	SyncRebirthAttributes(nOldLifeMax, nOldManaMax);
	g_DebugLog("[Rebirth] role=%s count=%d base=(%d,%d,%d,%d)",
		m_PlayerName, m_nRebirthCount, m_nStrength, m_nDexterity, m_nVitality, m_nEngergy);
}

BOOL KPlayer::SendCurPlayerSyncData()
{
	if (m_nIndex <= 0 || m_nIndex >= MAX_NPC || !g_pServer)
		return FALSE;
	GAME_CURPLAYER_SYNC sSync;
	memset(&sSync, 0, sizeof(sSync));
	sSync.ProtocolType = s2c_synccurplayer;
	sSync.ID = Npc[m_nIndex].m_dwID;
	sSync.Level = (BYTE)Npc[m_nIndex].m_Level;
	sSync.Sex = (BYTE)Npc[m_nIndex].m_nSex;
	sSync.Series = (BYTE)Npc[m_nIndex].m_Series;
	sSync.Portrait = m_btPortrait;
	sSync.LifeMax = (WORD)Npc[m_nIndex].m_LifeMax;
	sSync.StaminaMax = (WORD)Npc[m_nIndex].m_StaminaMax;
	sSync.ManaMax = (WORD)Npc[m_nIndex].m_ManaMax;
	sSync.Strength = (WORD)m_nStrength;
	sSync.Dexterity = (WORD)m_nDexterity;
	sSync.Vitality = (WORD)m_nVitality;
	sSync.Energy = (WORD)m_nEngergy;
	sSync.Defense = (WORD)Npc[m_nIndex].m_ExDefend;
	sSync.Exp = m_nExp;
	sSync.WorldRank = (WORD)m_nWorldStat;
	sSync.Money = m_ItemList.GetMoney(room_equipment);
	sSync.Reputation = m_cTask.GetSaveVal(TASKVALUE_REPUTE);
	sSync.WeightMax = (DWORD)max((__int64)0, min((__int64)0x7fffffff,
		(__int64)m_nWeightMax + Npc[m_nIndex].m_CurrentAdditionalAttrib[186]));
	sSync.ServerTime = (DWORD)time(NULL);
	return SUCCEEDED(g_pServer->PackDataToClient(m_nNetConnectIdx, (BYTE*)&sSync, sizeof(sSync)));
}

BOOL KPlayer::SendSyncData(int &nStep, unsigned int &nParam)
{	
	BOOL bRet = FALSE;
	switch(nStep)
	{
	case STEP_BASE_INFO:
		{
			bRet = SubWorld[Npc[m_nIndex].m_SubWorldIndex].SendSyncData(m_nIndex, m_nNetConnectIdx);
			if (!bRet)
			{
				printf("SubWorld Fail.\n");
				break;
			}
			bRet = Npc[m_nIndex].SendSyncData(m_nNetConnectIdx);
			if (!bRet)
			{
				printf("NPC Fail.\n");
				break;
			}
			// 这个消息必须在同步世界NPC数据后做，使客户端能找到当前玩家在客户端的Npc索引
			bRet = SendCurPlayerSyncData();
			if (!bRet)
				break;
		}
		break;
	case STEP_FIGHT_SKILL_LIST:	
		{
			// SPG1权限在战斗技能扩展加载完成后可用，必须先于物品入包同步。
			SyncInventoryExpansion();
			bRet = SendSyncData_Skill();
		}
		break;
	case STEP_LIFE_SKILL_LIST:
		bRet = TRUE;
		break;
	case STEP_ITEM_LIST:
		bRet = TRUE;
		break;
	case STEP_TASK_LIST:
		// 基础人物包先于任务存档加载，完整任务载入后单独同步声望。
		bRet = SyncReputation() && m_cTask.SyncNotes(m_nPlayerIndex);
		break;
	case STEP_SYNC_END:
		// Pet initialization follows the client-ready acknowledgement and passive states.
		bRet = TRUE;
		break;
	}
	if (!bRet)
	{
		printf("Load PlayerInfo Step %d Failed...\n", nStep);
	}
	return bRet;
}

BOOL KPlayer::SendSyncData_Skill()
{
	GAME_SKILL_SYNC sSkill;
	memset(&sSkill, 0, sizeof(sSkill));
	sSkill.ProtocolType = s2c_synccurplayerskill;

	int nCount = 0;
	for (int i = 1; i < MAX_NPCSKILL && nCount < MAX_NPCSKILL; i++)
	{
		const NPCSKILL &Skill = Npc[m_nIndex].m_SkillList.m_Skills[i];
		if (Skill.SkillId <= 0 || Skill.SkillCategory != 0)
			continue;

		sSkill.m_sAllSkill[nCount].SkillId = Skill.SkillId;
		sSkill.m_sAllSkill[nCount].SkillLevel = Skill.SkillLevel;
		sSkill.m_sAllSkill[nCount].unknown_1 = 0;
		sSkill.m_sAllSkill[nCount].SkillStatus = Skill.SkillStatus ? Skill.SkillStatus : 1;
		sSkill.m_sAllSkill[nCount].TotalExp = Skill.TotalExp;
		nCount++;
	}
	sSkill.m_wProtocolLong = 2 + sizeof(GAME_SKILL_SYNC_DATA) * nCount;

	if (SUCCEEDED(g_pServer->PackDataToClient(m_nNetConnectIdx, (BYTE*)&sSkill, sSkill.m_wProtocolLong + 1)))
	{
		Npc[m_nIndex].m_SkillList.RecordSyncedInstrumentSkill(0, 0);
		if (m_bClientSyncReady)
			Npc[m_nIndex].m_SkillList.RefreshInstrumentActiveSkill(TRUE, TRUE);
		Npc[m_nIndex].m_SkillList.SyncPlayerSkillBuffs(TRUE);
		return Npc[m_nIndex].m_SkillList.SyncPlayerSkillCooldowns();
	}

	printf("player Packing skill sync data failed...\n");
	return FALSE;
}

void KPlayer::SyncEquipmentAttributes()
{
	if (!g_pServer || !m_bFinishLoading || m_nNetConnectIdx < 0 ||
		m_nIndex <= 0 || m_nIndex >= MAX_NPC)
		return;
	KNpc& Hero = Npc[m_nIndex];
	int Values[] = { Hero.m_CurrentAttackSpeed, Hero.m_CurrentCastSpeed, Hero.m_CurrentManaMax };
	int* Previous[] = { &m_nSyncedAttackSpeed, &m_nSyncedCastSpeed, &m_nSyncedManaMax };
	const BYTE Subtypes[] = { 0x4F, 0x50, 0x4E };
	for (int i = 0; i < 3; i++)
	{
		int Value = i < 2 ? max(-32768, min(32767, Values[i])) : max(0, min(65535, Values[i]));
		if (*Previous[i] == Value)
			continue;
		BYTE Packet[] = { 0xF8, 5, 0, Subtypes[i], 0, 0 };
		WORD Encoded = (WORD)Value;
		memcpy(Packet + 4, &Encoded, sizeof(Encoded));
		if (SUCCEEDED(g_pServer->PackDataToClient(m_nNetConnectIdx, Packet, sizeof(Packet))))
			*Previous[i] = Value;
	}
	if (m_nSyncedLifeMax != Hero.m_CurrentLifeMax)
	{
		BYTE Packet[] = { 0xF8, 11, 0, 0x21, 0, 0, 0, 0, 0, 0, 0, 0 };
		memcpy(Packet + 4, &Hero.m_dwID, 4);
		memcpy(Packet + 8, &Hero.m_CurrentLifeMax, 4);
		if (SUCCEEDED(g_pServer->PackDataToClient(m_nNetConnectIdx, Packet, sizeof(Packet))))
			m_nSyncedLifeMax = Hero.m_CurrentLifeMax;
	}
}

void	KPlayer::SendCurNormalSyncData()
{
	SyncEquipmentAttributes();
	GAME_CURPLAYER_NORMAL_SYNC	sSync;
	memset(&sSync, 0, sizeof(sSync));
	
	sSync.ProtocolType = s2c_synccurplayernormal;
	sSync.m_shLife = Npc[m_nIndex].m_CurrentLife;
	sSync.m_shStamina = Npc[m_nIndex].m_CurrentStamina;
	sSync.m_shMana = Npc[m_nIndex].m_CurrentMana;
	sSync.unknown_1 = 0;
	if ( !m_cTeam.m_nFlag )
		sSync.m_btTeamData = 0;
	else
	{
		if (m_cTeam.m_nFigure == TEAM_CAPTAIN)
			sSync.m_btTeamData = 0x03;
		else
			sSync.m_btTeamData = 0x01;
	}
	
	g_pServer->PackDataToClient(m_nNetConnectIdx, (BYTE*)&sSync, sizeof(GAME_CURPLAYER_NORMAL_SYNC));
}

void KPlayer::QuitGame(int nType)
{
	Save();
}

void KPlayer::BuyItem(BYTE* pProtocol)
{
	PLAYER_BUY_ITEM_COMMAND* pCommand = (PLAYER_BUY_ITEM_COMMAND *)pProtocol;
	BuySell.Buy(m_nPlayerIndex, m_BuyInfo.m_nBuyIdx, pCommand->m_BuyIdx, pCommand->m_Place, pCommand->m_X, pCommand->m_Y);
}

void KPlayer::SellItem(BYTE* pProtocol)
{
	PLAYER_SELL_ITEM_COMMAND* pCommand = (PLAYER_SELL_ITEM_COMMAND *)pProtocol;
	BuySell.Sell(m_nPlayerIndex, m_BuyInfo.m_nBuyIdx, m_ItemList.SearchID(pCommand->m_ID));
}

#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：获取玩家重生点位置
//-------------------------------------------------------------------------
void KPlayer::GetLoginRevivalPos(int *lpnSubWorld, int *lpnMpsX, int *lpnMpsY)
{
	*lpnSubWorld = m_sLoginRevivalPos.m_nSubWorldID;
	*lpnMpsX = m_sLoginRevivalPos.m_nMpsX;
	*lpnMpsY = m_sLoginRevivalPos.m_nMpsY;
}


void KPlayer::GetDeathRevivalPos(int *lpnSubWorld, int *lpnMpsX, int *lpnMpsY)
{
	*lpnSubWorld = m_sDeathRevivalPos.m_nSubWorldID;
	*lpnMpsX = m_sDeathRevivalPos.m_nMpsX;
	*lpnMpsY = m_sDeathRevivalPos.m_nMpsY;
}
#endif
#ifdef _SERVER
void	KPlayer::SetTimer(DWORD nTime, int nTimerTaskId)					//时间任务脚本，开启计时器
{
	if (!nTime || !nTimerTaskId) return ;
	m_TimerTask.SetTimer(nTime, nTimerTaskId);
}

void	KPlayer::CloseTimer()							//关闭时间计时器
{
	m_TimerTask.CloseTimer();
}
#endif


#ifdef _SERVER
//------------------------------------------------------------------------------
//	功能：设定玩家重生点位置
//------------------------------------------------------------------------------
void	KPlayer::SetRevivalPos(int nSubWorld, int nReviveId)
{
	if (nSubWorld >= 0)  //如果小于0，表示沿用当前的
	{
		m_sLoginRevivalPos.m_nSubWorldID = nSubWorld;
	}
	else
	{
		m_sLoginRevivalPos.m_nSubWorldID = SubWorld[Npc[m_nIndex].m_SubWorldIndex].m_SubWorldID;
	}
	
	POINT Pos;
	
	g_SubWorldSet.GetRevivalPosFromId(m_sLoginRevivalPos.m_nSubWorldID, nReviveId, &Pos);
	m_sLoginRevivalPos.m_ReviveID = nReviveId;
	m_sLoginRevivalPos.m_nMpsX = Pos.x;
	m_sLoginRevivalPos.m_nMpsY = Pos.y;
	
	m_sDeathRevivalPos = m_sLoginRevivalPos;
}
#endif

#ifdef _SERVER
//------------------------------------------------------------------------------
//	功能：收到客户端查询某个npc组队信息的申请后，向这个客户端发送队伍信息
//------------------------------------------------------------------------------
void	KPlayer::S2CSendTeamInfo(BYTE* pProtocol)
{
	if (!pProtocol || m_nIndex <= 0 || m_nIndex >= MAX_NPC || !m_bFinishLoading)
		return;
	PLAYER_APPLY_TEAM_INFO *pApplyTeamInfo = (PLAYER_APPLY_TEAM_INFO*)pProtocol;
	if (pApplyTeamInfo->m_dwTarNpcID == Npc[m_nIndex].m_dwID)
		SendSelfTeamInfo();
	// Current 62/64 client handlers are empty. Do not send legacy team layouts.
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：服务器向客户端发送队伍信息
//-------------------------------------------------------------------------
void	KPlayer::SendSelfTeamInfo()
{
	if (m_cTeam.m_nFlag && m_cTeam.m_nID >= 0 && m_cTeam.m_nID < MAX_TEAM)
		g_Team[m_cTeam.m_nID].SendSelfInfo(m_nPlayerIndex);
	else
	{
		GAME_TEAM_LEAVE_SYNC Leave;
		Leave.ProtocolType = 0x6A;
		Leave.m_dwNpcID = Npc[m_nIndex].m_dwID;
		g_pServer->PackDataToClient(m_nNetConnectIdx, &Leave, sizeof(Leave));
	}
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端请求创建一支队伍
//-------------------------------------------------------------------------
BOOL	KPlayer::CreateTeam(BYTE* pProtocol)
{
	return m_cTeam.CreateTeam(this->m_nPlayerIndex, (PLAYER_APPLY_CREATE_TEAM*)pProtocol);
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端请求开放、关闭本player队伍是否允许队员加入状态
//-------------------------------------------------------------------------
BOOL	KPlayer::SetTeamState(BYTE* pProtocol)
{
	if (this->CheckTrading())
		return FALSE;
	if ( !m_cTeam.m_nFlag || m_cTeam.m_nFigure != TEAM_CAPTAIN || m_cTeam.m_nID < 0)
	{
		SendSelfTeamInfo();
		return FALSE;
	}
	
	PLAYER_TEAM_OPEN_CLOSE	*pTeamState = (PLAYER_TEAM_OPEN_CLOSE*)pProtocol;
	if (pTeamState->m_btOpenClose == 0)
	{
		g_Team[m_cTeam.m_nID].SetTeamClose();
	}
	else
	{
		if (m_cMenuState.m_nState == PLAYER_MENU_STATE_TRADEOPEN)
			m_cMenuState.SetState(m_nPlayerIndex, PLAYER_MENU_STATE_NORMAL);
		g_Team[m_cTeam.m_nID].SetTeamOpen();
	}
	
	return TRUE;
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端请求加入一支队伍
//-------------------------------------------------------------------------
BOOL	KPlayer::S2CSendAddTeamInfo(BYTE* pProtocol)
{
	if (!pProtocol || m_nIndex <= 0 || m_nIndex >= MAX_NPC ||
		!m_bFinishLoading || m_bExchangeServer || CheckTrading() ||
		!m_cTeam.GetCanTeamFlag() || m_cTeam.m_nFlag ||
		Npc[m_nIndex].m_SubWorldIndex < 0 || Npc[m_nIndex].m_RegionIndex < 0 ||
		Npc[m_nIndex].m_bExchangeServer)
		return FALSE;
	PLAYER_APPLY_ADD_TEAM *pApply = (PLAYER_APPLY_ADD_TEAM*)pProtocol;
	int nCaptain = FindAroundPlayer(pApply->m_dwTarNpcID);
	if (nCaptain <= 0 || nCaptain >= MAX_PLAYER || nCaptain == m_nPlayerIndex ||
		!Player[nCaptain].m_bFinishLoading || Player[nCaptain].m_bExchangeServer ||
		Player[nCaptain].CheckTrading() || Player[nCaptain].m_nIndex <= 0 ||
		Player[nCaptain].m_nIndex >= MAX_NPC)
		return FALSE;
	KPlayerTeam &Captain = Player[nCaptain].m_cTeam;
	if (!Captain.m_nFlag || Captain.m_nFigure != TEAM_CAPTAIN ||
		Captain.m_nID < 0 || Captain.m_nID >= MAX_TEAM ||
		g_Team[Captain.m_nID].m_nCaptain != nCaptain ||
		!g_Team[Captain.m_nID].IsOpen() || g_Team[Captain.m_nID].CheckFull())
		return FALSE;
	if (Npc[Player[nCaptain].m_nIndex].m_Camp == camp_begin && Npc[m_nIndex].m_Camp != camp_begin)
		return FALSE;

	// The captain's response must match this applicant, NPC generation and timeout.
	m_cTeam.m_nApplyCaptainID = pApply->m_dwTarNpcID;
	int nSlot = Captain.m_nListPos;
	for (int i = 0; i < MAX_TEAM_MEMBER; i++)
	{
		if (Captain.m_nInviteList[i] == m_nPlayerIndex && Captain.m_nInviteKind[i] == 2)
		{
			nSlot = i;
			break;
		}
	}
	Captain.m_nInviteList[nSlot] = m_nPlayerIndex;
	Captain.m_nInviteKind[nSlot] = 2;
	Captain.m_dwInviteNpcID[nSlot] = Npc[m_nIndex].m_dwID;
	Captain.m_dwInviteTime[nSlot] = g_SubWorldSet.GetGameTime();
	Captain.m_nListPos = (nSlot + 1) % MAX_TEAM_MEMBER;
	if (g_Team[Captain.m_nID].m_nState == 2)
	{
		Captain.GetInviteReply(nCaptain, m_nPlayerIndex, 1, TRUE);
		return m_cTeam.m_nFlag && m_cTeam.m_nID == Captain.m_nID;
	}

	// Current 68 is fixed at 37 bytes: NPC DWORD, then NUL-terminated name[32].
	BYTE Notice[37];
	memset(Notice, 0, sizeof(Notice));
	Notice[0] = 0x68;
	memcpy(Notice + 1, &Npc[m_nIndex].m_dwID, sizeof(DWORD));
	g_StrCpyLen((char*)Notice + 5, Npc[m_nIndex].Name, 32);
	g_pServer->PackDataToClient(Player[nCaptain].m_nNetConnectIdx, Notice, sizeof(Notice));
	return TRUE;
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：队长通知服务器接受某个npc为队伍成员
//-------------------------------------------------------------------------
BOOL	KPlayer::AddTeamMember(BYTE* pProtocol)
{
	if (!pProtocol || m_nIndex <= 0 || m_nIndex >= MAX_NPC ||
		!m_bFinishLoading || m_bExchangeServer || CheckTrading() ||
		!m_cTeam.m_nFlag || m_cTeam.m_nFigure != TEAM_CAPTAIN ||
		m_cTeam.m_nID < 0 || m_cTeam.m_nID >= MAX_TEAM ||
		g_Team[m_cTeam.m_nID].m_nCaptain != m_nPlayerIndex ||
		!g_Team[m_cTeam.m_nID].IsOpen() || g_Team[m_cTeam.m_nID].CheckFull() ||
		Npc[m_nIndex].m_SubWorldIndex < 0 || Npc[m_nIndex].m_RegionIndex < 0)
		return FALSE;
	PLAYER_ACCEPT_TEAM_MEMBER *pAccept = (PLAYER_ACCEPT_TEAM_MEMBER*)pProtocol;
	int nPlayer = FindAroundPlayer(pAccept->m_dwNpcID);
	if (nPlayer <= 0 || nPlayer >= MAX_PLAYER || nPlayer == m_nPlayerIndex ||
		Player[nPlayer].m_nIndex <= 0 || Player[nPlayer].m_nIndex >= MAX_NPC ||
		Player[nPlayer].m_cTeam.m_nFlag ||
		(DWORD)Player[nPlayer].m_cTeam.m_nApplyCaptainID != Npc[m_nIndex].m_dwID)
		return FALSE;
	// Consume the same bound invitation and perform one shared current 69/63 join.
	m_cTeam.GetInviteReply(m_nPlayerIndex, nPlayer, 1, TRUE);
	return Player[nPlayer].m_cTeam.m_nFlag && Player[nPlayer].m_cTeam.m_nID == m_cTeam.m_nID;
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端队员通知离开队伍
//-------------------------------------------------------------------------
void	KPlayer::LeaveTeam(BYTE* pProtocol)
{
	if (!m_cTeam.m_nFlag || m_cTeam.m_nID < 0 || m_cTeam.m_nID >= MAX_TEAM ||
		m_nIndex <= 0 || m_nIndex >= MAX_NPC ||
		!g_Team[m_cTeam.m_nID].CheckIn(m_nPlayerIndex))
		return;
	g_Team[m_cTeam.m_nID].DeleteMember(GetPlayerIndex());
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端队长通知踢出某个队员
//-------------------------------------------------------------------------
void	KPlayer::TeamKickOne(BYTE* pProtocol)
{
	if (!pProtocol || !m_cTeam.m_nFlag || m_cTeam.m_nID < 0 || m_cTeam.m_nID >= MAX_TEAM ||
		m_cTeam.m_nFigure != TEAM_CAPTAIN ||
		g_Team[m_cTeam.m_nID].m_nCaptain != m_nPlayerIndex ||
		m_nIndex <= 0 || m_nIndex >= MAX_NPC)
		return;

	PLAYER_TEAM_KICK_MEMBER *pKickOne = (PLAYER_TEAM_KICK_MEMBER*)pProtocol;
	KTeam &Team = g_Team[m_cTeam.m_nID];
	int nMember = Team.FindMemberID(pKickOne->m_dwNpcID);
	if (nMember < 0)
		return;
	Team.DeleteMember(Team.m_nMember[nMember]);
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端队长通知把队长身份交给某个队员
//-------------------------------------------------------------------------
void	KPlayer::TeamChangeCaptain(BYTE* pProtocol)
{
	if (!pProtocol || !m_cTeam.m_nFlag || m_cTeam.m_nID < 0 || m_cTeam.m_nID >= MAX_TEAM ||
		m_cTeam.m_nFigure != TEAM_CAPTAIN ||
		g_Team[m_cTeam.m_nID].m_nCaptain != m_nPlayerIndex ||
		m_nIndex <= 0 || m_nIndex >= MAX_NPC)
		return;

	PLAYER_APPLY_TEAM_CHANGE_CAPTAIN *pChange = (PLAYER_APPLY_TEAM_CHANGE_CAPTAIN*)pProtocol;
	KTeam &Team = g_Team[m_cTeam.m_nID];
	int nMember = Team.FindMemberID(pChange->m_dwNpcID);
	if (nMember < 0)
		return;
	int nNewCaptain = Team.m_nMember[nMember];
	if (nNewCaptain <= 0 || nNewCaptain >= MAX_PLAYER ||
		!Player[nNewCaptain].m_cTeam.m_nFlag || Player[nNewCaptain].m_cTeam.m_nID != m_cTeam.m_nID ||
		Player[nNewCaptain].m_nIndex <= 0 || Player[nNewCaptain].m_nIndex >= MAX_NPC)
		return;
	if (Npc[Player[nNewCaptain].m_nIndex].m_Camp == camp_begin && Npc[m_nIndex].m_Camp != camp_begin)
		return;
	if (Team.m_nMemNum > MAX_TEAM_MEMBER)
		return;

	Team.m_nCaptain = nNewCaptain;
	Team.m_nMember[nMember] = m_nPlayerIndex;
	m_cTeam.m_nFigure = TEAM_MEMBER;
	Player[nNewCaptain].m_cTeam.m_nFigure = TEAM_CAPTAIN;
	// Invitations belong to the captain who issued them, not a recycled player slot.
	memset(m_cTeam.m_nInviteList, 0, sizeof(m_cTeam.m_nInviteList));
	memset(Player[nNewCaptain].m_cTeam.m_nInviteList, 0, sizeof(Player[nNewCaptain].m_cTeam.m_nInviteList));
	Npc[Player[nNewCaptain].m_nIndex].RestoreCurrentCamp();
	for (int i = 0; i < MAX_TEAM_MEMBER; i++)
	{
		int nPlayer = Team.m_nMember[i];
		if (nPlayer > 0 && nPlayer < MAX_PLAYER)
		{
			memset(Player[nPlayer].m_cTeam.m_nInviteList, 0, sizeof(Player[nPlayer].m_cTeam.m_nInviteList));
			Npc[Player[nPlayer].m_nIndex].SetCurrentCamp(Npc[Player[nNewCaptain].m_nIndex].m_Camp);
		}
	}

	GAME_TEAM_CHANGE_CAPTAIN_SYNC Change;
	Change.ProtocolType = 0x6B;
	Change.m_dwCaptainID = pChange->m_dwNpcID;
	Change.m_dwMemberID = Npc[m_nIndex].m_dwID;
	Change.State = (BYTE)Team.m_nState;
	g_pServer->PackDataToClient(Player[nNewCaptain].m_nNetConnectIdx, &Change, sizeof(Change));
	for (int i = 0; i < MAX_TEAM_MEMBER; i++)
	{
		int nPlayer = Team.m_nMember[i];
		if (nPlayer > 0 && nPlayer < MAX_PLAYER)
		{
			g_pServer->PackDataToClient(Player[nPlayer].m_nNetConnectIdx, &Change, sizeof(Change));
			Player[nPlayer].SendCurNormalSyncData();
		}
	}
	Player[nNewCaptain].SendCurNormalSyncData();
	Npc[m_nIndex].NormalSync();
	Npc[m_nIndex].SendMenuStateSync();
	Npc[Player[nNewCaptain].m_nIndex].NormalSync();
	Npc[Player[nNewCaptain].m_nIndex].SendMenuStateSync();
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端队长请求解散队伍
//-------------------------------------------------------------------------
void	KPlayer::TeamDismiss(BYTE* pProtocol)
{
	if (!pProtocol || !m_cTeam.m_nFlag || m_cTeam.m_nID < 0 || m_cTeam.m_nID >= MAX_TEAM ||
		m_cTeam.m_nFigure != TEAM_CAPTAIN ||
		g_Team[m_cTeam.m_nID].m_nCaptain != m_nPlayerIndex ||
		m_nIndex <= 0 || m_nIndex >= MAX_NPC)
		return;

	KTeam &Team = g_Team[m_cTeam.m_nID];
	// Remove members first, so explicit dismissal never promotes a successor.
	for (int i = 0; i < MAX_TEAM_MEMBER; i++)
	{
		int nMember = Team.m_nMember[i];
		if (nMember > 0 && nMember < MAX_PLAYER)
			Team.DeleteMember(nMember);
	}
	Team.DeleteMember(m_nPlayerIndex);
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端请求设定PK状态
//-------------------------------------------------------------------------
// Normalize legacy beginner saves and the level-30 transition without charging cooldown.
void KPlayer::UpdatePKCampForLevel(BOOL bSync)
{
	if (m_nIndex <= 0 || m_nIndex >= MAX_NPC)
		return;
	KNpc& Hero = Npc[m_nIndex];
	int nOldCamp = Hero.m_Camp;
	int nCamp = nOldCamp;
	if (Hero.m_Level < PK_CAMP_MIN_LEVEL)
		nCamp = camp_begin;
	else if (nCamp == camp_begin)
		nCamp = camp_pk_closed;
	if (!bSync)
	{
		// Load before RestoreNpcBaseInfo and the first world snapshot, without broadcasts.
		Hero.m_Camp = nCamp;
		Hero.m_CurrentCamp = nCamp;
		return;
	}
	if (nCamp == nOldCamp)
		return;
	m_cPK.SetNormalPKState(Hero.m_Level >= PK_CAMP_MIN_LEVEL);
	Hero.SetCamp(nCamp);
	// Keep a temporary team camp until the existing team restore path applies.
	if (Hero.m_CurrentCamp == nOldCamp)
		Hero.SetCurrentCamp(nCamp);
	g_DebugLog("[Camp] player=%d level=%d normalized=%d->%d", m_nPlayerIndex,
		Hero.m_Level, nOldCamp, nCamp);
}

// Seven current-client camps; legacy BOOL PK requests retain their own entry.
void KPlayer::ChangePKCamp(BYTE Camp)
{
	if (m_bCampLocked)
	{
		if (m_nNetConnectIdx >= 0)
			KPlayerChat::SendSystemInfo(1, m_nPlayerIndex, MESSAGE_SYSTEM_ANNOUCE_HEAD, "当前活动已锁定阵营，无法切换。", strlen("当前活动已锁定阵营，无法切换。"));
		return;
	}
	if (m_nIndex <= 0 || m_nIndex >= MAX_NPC || !m_bFinishLoading || m_bExchangeServer ||
		!((Camp >= 1 && Camp <= 4) || (Camp >= camp_pk_closed && Camp <= camp_war)))
		return;
	KNpc& Hero = Npc[m_nIndex];
	if (Hero.m_Level < PK_CAMP_MIN_LEVEL || Hero.m_RegionIndex < 0 || Hero.m_SubWorldIndex < 0 || Hero.m_bExchangeServer ||
		Hero.m_Doing == do_death || Hero.m_CurrentLife <= 0)
		return;
	DWORD Now = (DWORD)time(NULL);
	if (m_dwLastCampChangeTime && (Now < m_dwLastCampChangeTime || Now - m_dwLastCampChangeTime < 180))
	{
		// Official 91 message 31: switching is restricted for three minutes.
		BYTE Message[] = {0x91, 4, 0, 31, 0};
		g_pServer->PackDataToClient(m_nNetConnectIdx, Message, sizeof(Message));
		return;
	}
	if (Hero.m_Camp == Camp && Hero.m_CurrentCamp == Camp)
		return;
	m_dwLastCampChangeTime = Now;
	// 9B/01 is sent for PK-off too. Camp 7 supplies the actual PK-off state.
	m_cPK.SetNormalPKState(TRUE);
	Hero.SetCamp(Camp);
	Hero.SetCurrentCamp(Camp);
	g_DebugLog("[Camp] player=%d camp=%u changedAt=%lu", m_nPlayerIndex, Camp, Now);
}

static WORD CharacterDetailValue(int Value)
{
	return (WORD)(Value < 0 ? 0 : (Value > 65535 ? 65535 : Value));
}

void KPlayer::SetPublicProfileSkills(WORD wLeftSkill, WORD wRightSkill)
{
	if (m_nIndex <= 0 || m_nIndex >= MAX_NPC)
		return;

	KSkillList& Skills = Npc[m_nIndex].m_SkillList;
	if (wLeftSkill <= 1 || (Skills.IsPlayerSkillLearned(wLeftSkill) &&
		g_SkillManager.GetSkill(wLeftSkill, Skills.GetCurrentLevel(wLeftSkill))))
		m_wProfileLeftSkill = wLeftSkill;
	if (wRightSkill <= 1 || (Skills.IsPlayerSkillLearned(wRightSkill) &&
		g_SkillManager.GetSkill(wRightSkill, Skills.GetCurrentLevel(wRightSkill))))
		m_wProfileRightSkill = wRightSkill;
}

static void FillPublicProfileCombat(KNpc& Hero, WORD wSkillId, GAME_PUBLIC_PROFILE_COMBAT& Combat)
{
	Combat.Accuracy = 0xffff;
	if (!wSkillId || (wSkillId != 1 && !Hero.m_SkillList.IsPlayerSkillLearned(wSkillId)))
		return;

	int nLevel = wSkillId == 1 ? 1 : Hero.m_SkillList.GetCurrentLevel(wSkillId);
	if (nLevel <= 0)
		return;

	ISkill* pSkill = g_SkillManager.GetSkill(wSkillId, nLevel);
	if (!pSkill)
		return;
	const int nStyle = pSkill->GetSkillStyle();
	if (nStyle != SKILL_SS_Attack && nStyle != SKILL_SS_Missles &&
		nStyle != SKILL_SS_Melee && nStyle != SKILL_SS_InitiativeNpcState)
		return;
	const KSkill* pAttack = static_cast<const KSkill*>(pSkill);
	if (pAttack->IsAura() || !pAttack->IsTargetEnemy())
		return;

	KMagicAttrib Damage[MAX_MISSLE_DAMAGEATTRIB] = {};
	pAttack->BuildDamageAttribs(Hero.m_Index, Damage, TRUE);
	int nDamageMin = 0;
	int nDamageMax = 0;
	for (int i = 2; i <= 8; ++i)
	{
		if (i == 6) // Poison uses damage and interval rather than a min/max pair.
			continue;
		nDamageMin += Damage[i].nValue[0];
		nDamageMax += Damage[i].nValue[2];
	}
	if (nDamageMin <= 0 && nDamageMax <= 0)
		return;

	Combat.Accuracy = (WORD)min(65534, max(0, Damage[0].nValue[0]));
	Combat.DamageMin = CharacterDetailValue(nDamageMin);
	Combat.DamageMax = CharacterDetailValue(nDamageMax);
	Combat.ColdMin = CharacterDetailValue(Damage[3].nValue[0]);
	Combat.ColdMax = CharacterDetailValue(Damage[3].nValue[2]);
	Combat.FireMin = CharacterDetailValue(Damage[4].nValue[0]);
	Combat.FireMax = CharacterDetailValue(Damage[4].nValue[2]);
	Combat.LightningMin = CharacterDetailValue(Damage[5].nValue[0]);
	Combat.LightningMax = CharacterDetailValue(Damage[5].nValue[2]);
	Combat.EarthMin = CharacterDetailValue(Damage[8].nValue[0]);
	Combat.EarthMax = CharacterDetailValue(Damage[8].nValue[2]);
}

void KPlayer::SendPublicProfile(const char* pszName)
{
	if (!g_pServer || m_nNetConnectIdx < 0 || !m_bFinishLoading || m_bExchangeServer ||
		m_nIndex <= 0 || m_nIndex >= MAX_NPC ||
		!pszName || !pszName[0] || !memchr(pszName, 0, 32))
		return;

	const KNpc& Viewer = Npc[m_nIndex];
	if (Viewer.m_SubWorldIndex < 0 || Viewer.m_SubWorldIndex >= MAX_SUBWORLD)
		return;
	const KSubWorld& World = SubWorld[Viewer.m_SubWorldIndex];
	if (!World.m_Region || Viewer.m_RegionIndex < 0 || Viewer.m_RegionIndex >= World.m_nTotalRegion)
		return;

	int nTarget = PlayerSet.FindOnlinePlayerByName(pszName);
	if (nTarget <= 0 || nTarget >= MAX_PLAYER || nTarget == m_nPlayerIndex)
		return;
	KPlayer& Target = Player[nTarget];
	if (!Target.m_bFinishLoading || Target.m_bExchangeServer || Target.m_nNetConnectIdx < 0 ||
		Target.m_nIndex <= 0 || Target.m_nIndex >= MAX_NPC)
		return;
	KNpc& Hero = Npc[Target.m_nIndex];
	if (Hero.m_SubWorldIndex != Viewer.m_SubWorldIndex || !CheckPlayerAround(nTarget))
		return;

	GAME_PUBLIC_PROFILE_SYNC Packet = {};
	Packet.ProtocolType = 0xF8;
	Packet.Length = sizeof(Packet) - 1;
	Packet.SubType = 0x41;
	g_StrCpyLen(Packet.Name, Target.m_PlayerName, sizeof(Packet.Name));
	Target.m_cTong.GetTongName(Packet.Guild);
	Packet.Sex = (BYTE)Hero.m_nSex;
	Packet.Rebirth = Target.m_nRebirthCount > 0;
	Packet.Profession = (BYTE)Hero.m_Series;
	Packet.Level = CharacterDetailValue(Hero.m_Level);
	Packet.Portrait = Target.m_btPortrait;
	Packet.Strength = Target.m_nCurStrength;
	Packet.Dexterity = Target.m_nCurDexterity;
	Packet.Constitution = Target.m_nCurVitality;
	Packet.Intelligence = Target.m_nCurEngergy;
	Packet.MoveSpeedPercent = Hero.m_CurrentAdditionalAttrib[GetCurrentMagicAttribId(magic_fastwalkrun_p)];
	Packet.WeaponSpeedPercent = Hero.m_CurrentAttackSpeed;
	Packet.CastSpeedPercent = Hero.m_CurrentCastSpeed;
	Packet.Defense = Hero.m_CurrentExDefend;
	Packet.Dodge = Hero.m_CurrentDefend;
	Packet.CriticalPercent = Hero.m_CurrentDeadlyStrike;
	Packet.ColdResist = min(Hero.m_CurrentColdResist, Hero.m_CurrentColdResistMax);
	Packet.LightningResist = min(Hero.m_CurrentLightResist, Hero.m_CurrentLightResistMax);
	Packet.EarthResist = min(Hero.m_CurrentEarthResist, Hero.m_CurrentEarthResistMax);
	Packet.FireResist = min(Hero.m_CurrentFireResist, Hero.m_CurrentFireResistMax);

	FillPublicProfileCombat(Hero, Target.m_wProfileLeftSkill, Packet.Left);
	FillPublicProfileCombat(Hero, Target.m_wProfileRightSkill, Packet.Right);

	g_pServer->PackDataToClient(m_nNetConnectIdx, &Packet, sizeof(Packet));
}

void KPlayer::SendCharacterDetails(const char* pszName)
{
	if (!pszName || m_nIndex <= 0 || m_nIndex >= MAX_NPC || !m_bFinishLoading || m_bExchangeServer ||
		!memchr(pszName, 0, 32) || strcmp(pszName, Npc[m_nIndex].Name))
		return;
	const KNpc& Hero = Npc[m_nIndex];
	GAME_CHARACTER_DETAILS_SYNC Packet = {};
	Packet.ProtocolType = 0xF8;
	Packet.Length = sizeof(Packet) - 1;
	Packet.SubType = 0x4A;
	memcpy(Packet.Name, Hero.Name, sizeof(Packet.Name));
	// Slot order verified in current client 6FC8D0; labels come from attribs_ui_group.txt.
	// -1 slots are not consumed by the current client and remain zero (unknown_1..2).
	static const int AttackIds[23] = {126,311,161,281,275,276,277,278,279,280,-1,146,284,263,285,
		298,299,300,301,302,303,338,342};
	static const int DefenseIds[20] = {113,106,104,293,294,295,296,297,149,191,-1,269,314,270,315,
		339,340,341,327,290};
	static const int OtherIds[9] = {88,92,118,117,120,119,312,313,110};
	for (int Group = 0; Group < 3; Group++)
	{
		const int* Ids = Group == 0 ? AttackIds : (Group == 1 ? DefenseIds : OtherIds);
		WORD* Values = Group == 0 ? Packet.Attack : (Group == 1 ? Packet.Defense : Packet.Other);
		int Count = Group == 0 ? 23 : (Group == 1 ? 20 : 9);
		for (int i = 0; i < Count; i++)
		{
			int Id = Ids[i];
			if (Id < 0)
				continue;
			int Value = Hero.m_CurrentAdditionalAttrib[Id];
			switch (Id)
			{
			case 126: Value = Hero.m_CurrentPhysicsEnhance; break;
			case 161: Value = Hero.m_CurrentColdEnhance; break;
			case 146: Value = Hero.m_CurrentDeadlyStrike; break;
			case 113: Value = Hero.m_CurrentHitRecover; break;
			case 106: Value = Hero.m_CurrentFreezeTimeReducePercent; break;
			case 104: Value = Hero.m_CurrentPhysicsResist; break;
			case 149: Value = Hero.m_ManaShield.nValue[0]; break;
			case 88: Value = Hero.m_CurrentLifeReplenish + Npc[m_nIndex].m_SkillList.GetPlayerBuffValue(14) + Npc[m_nIndex].m_SkillList.GetItemBuffAttribute(88); break;
			case 92: Value = Hero.m_CurrentManaReplenish + Npc[m_nIndex].m_SkillList.GetPlayerBuffValue(13) + Npc[m_nIndex].m_SkillList.GetItemBuffAttribute(92); break;
			case 118: Value = Hero.m_CurrentMeleeDmgRetPercent; break;
			case 117: Value = Hero.m_CurrentMeleeDmgRet; break;
			case 120: Value = Hero.m_CurrentRangeDmgRetPercent; break;
			case 119: Value = Hero.m_CurrentRangeDmgRet; break;
			case 110: Value = Hero.m_CurrentStunTimeReducePercent; break;
			}
			Values[i] = CharacterDetailValue(Value);
		}
	}
	g_pServer->PackDataToClient(m_nNetConnectIdx, &Packet, sizeof(Packet));
}

void	KPlayer::SetPK(BYTE* pProtocol)
{
	if (m_bCampLocked)
		return;
	if (m_nIndex <= 0 || m_nIndex >= MAX_NPC || Npc[m_nIndex].m_Level < PK_CAMP_MIN_LEVEL)
		return;
	PLAYER_SET_PK	*pPK = (PLAYER_SET_PK*)pProtocol;
	
	if (pPK->m_btPKFlag)
		Npc[m_nIndex].SetCurrentCamp(camp_free);
	else
		Npc[m_nIndex].RestoreCurrentCamp();
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端请求获得门派数据
//-------------------------------------------------------------------------
void	KPlayer::SendFactionData(BYTE* pProtocol)
{
	SendFactionData();
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：向客户端发送门派数据
//-------------------------------------------------------------------------
void	KPlayer::SendFactionData()
{
	// 给客户端发消息
	PLAYER_FACTION_DATA	sData;
	sData.ProtocolType = s2c_playerfactiondata;
	sData.m_btCamp = Npc[m_nIndex].m_Camp;
	sData.m_btCurFaction = m_cFaction.m_nCurFaction;
	sData.m_btFirstFaction = m_cFaction.m_nFirstAddFaction;
	sData.m_nAddTimes = m_cFaction.m_nAddTimes;
	
	g_pServer->PackDataToClient(m_nNetConnectIdx, (BYTE*)&sData, sizeof(PLAYER_FACTION_DATA));
}
#endif

#ifdef _SERVER
// not end
void KPlayer::GetAboutPos(KMapPos *pMapPos)
{
	if (m_nIndex <= 0)
		return;
	
	if (Npc[m_nIndex].m_SubWorldIndex < 0)
		return;
	
	POINT Pos;
	int nX, nY;
	Npc[m_nIndex].GetMpsPos(&nX, &nY);
	Pos.x = nX;
	Pos.y = nY;
	
	SubWorld[Npc[m_nIndex].m_SubWorldIndex].GetFreeObjPos(Pos);
	
	pMapPos->nSubWorld = Npc[m_nIndex].m_SubWorldIndex;
	SubWorld[Npc[m_nIndex].m_SubWorldIndex].Mps2Map(
		Pos.x, 
		Pos.y, 
		&pMapPos->nRegion, 
		&pMapPos->nMapX, 
		&pMapPos->nMapY, 
		&pMapPos->nOffX, 
		&pMapPos->nOffY);
}

/*
void	KPlayer::GetAboutPos(KMapPos *pMapPos)
{
POINT	Pos[8] = 
{
{0, 32}, {-32, 32}, {-32, 0}, {-32, -32},
{0, -32}, {32, -32}, {32, 0}, {32, 32},
};

  int nMpsX, nMpsY, nTmpX, nTmpY;
  int nR, nMapX, nMapY, nOffX, nOffY;
  Npc[m_nIndex].GetMpsPos(&nMpsX, &nMpsY);
  
	for (int i = 0; i < 8; i++)
	{
	nTmpX = nMpsX + Pos[i].x;
	nTmpY = nMpsY + Pos[i].y;
	if (SubWorld[Npc[m_nIndex].m_SubWorldIndex].GetBarrier(nTmpX, nTmpY))
	continue;
	SubWorld[Npc[m_nIndex].m_SubWorldIndex].Mps2Map(nTmpX, nTmpY, &nR, &nMapX, &nMapY, &nOffX, &nOffY);
	if (nR == -1)
	continue;
	if (SubWorld[Npc[m_nIndex].m_SubWorldIndex].m_Region[nR].GetRef(nMapX, nMapY, obj_object))
	continue;
	else
	break;
	}
	
	  if (i == 8)
	  {
	  pMapPos->nSubWorld = Npc[m_nIndex].m_SubWorldIndex;
	  pMapPos->nRegion = Npc[m_nIndex].m_RegionIndex;
	  pMapPos->nMapX = Npc[m_nIndex].m_MapX;
	  pMapPos->nMapY = Npc[m_nIndex].m_MapY;
	  pMapPos->nOffX = Npc[m_nIndex].m_OffX;
	  pMapPos->nOffY = Npc[m_nIndex].m_OffY;
	  }
	  else
	  {
	  pMapPos->nSubWorld = Npc[m_nIndex].m_SubWorldIndex;
	  pMapPos->nRegion = nR;
	  pMapPos->nMapX = nMapX;
	  pMapPos->nMapY = nMapY;
	  pMapPos->nOffX = nOffX;
	  pMapPos->nOffY = nOffY;
	  }
}*/
#endif


#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：寻找玩家周围的某个指定npc id的player index
//-------------------------------------------------------------------------
int		KPlayer::FindAroundPlayer(DWORD dwNpcID)
{
	if (dwNpcID == 0)
		return -1;
	
	int		nPlayer, nRegionNo, i;
	nPlayer = SubWorld[Npc[m_nIndex].m_SubWorldIndex].m_Region[Npc[m_nIndex].m_RegionIndex].FindPlayer(dwNpcID);
	if ( nPlayer >= 0)
		return nPlayer;
	for (i = 0; i < 8; i++)
	{
		nRegionNo = SubWorld[Npc[m_nIndex].m_SubWorldIndex].m_Region[Npc[m_nIndex].m_RegionIndex].m_nConnectRegion[i];
		if ( nRegionNo < 0)
			continue;
		nPlayer = SubWorld[Npc[m_nIndex].m_SubWorldIndex].m_Region[nRegionNo].FindPlayer(dwNpcID);
		if (nPlayer >= 0)
			return nPlayer;
	}
	
	return -1;
}

//-------------------------------------------------------------------------
//	功能：判断某玩家是否在周围
//-------------------------------------------------------------------------
BOOL	KPlayer::CheckPlayerAround(int nPlayerIdx)
{
	if (nPlayerIdx <= 0)
		return FALSE;
	if (SubWorld[Npc[m_nIndex].m_SubWorldIndex].m_Region[Npc[m_nIndex].m_RegionIndex].CheckPlayerIn(nPlayerIdx))
		return TRUE;
	int		nRegionNo;
	for (int i = 0; i < 8; i++)
	{
		nRegionNo = SubWorld[Npc[m_nIndex].m_SubWorldIndex].m_Region[Npc[m_nIndex].m_RegionIndex].m_nConnectRegion[i];
		if ( nRegionNo < 0)
			continue;
		if (SubWorld[Npc[m_nIndex].m_SubWorldIndex].m_Region[nRegionNo].CheckPlayerIn(nPlayerIdx))
			return TRUE;
	}
	
	return FALSE;
}

//-------------------------------------------------------------------------
//	功能：寻找玩家周围的某个指定npc id的npc index
//-------------------------------------------------------------------------
int		KPlayer::FindAroundNpc(DWORD dwNpcID)
{
	if (dwNpcID == 0)
		return 0;
	
	int		nNpc, nRegionNo, i;
	nNpc = SubWorld[Npc[m_nIndex].m_SubWorldIndex].m_Region[Npc[m_nIndex].m_RegionIndex].SearchNpc(dwNpcID);
	if ( nNpc > 0)
		return nNpc;
	for (i = 0; i < 8; i++)
	{
		nRegionNo = SubWorld[Npc[m_nIndex].m_SubWorldIndex].m_Region[Npc[m_nIndex].m_RegionIndex].m_nConnectRegion[i];
		if ( nRegionNo < 0)
			continue;
		nNpc = SubWorld[Npc[m_nIndex].m_SubWorldIndex].m_Region[nRegionNo].SearchNpc(dwNpcID);
		if (nNpc > 0)
			return nNpc;
	}
	
	return 0;
}
#endif

//-------------------------------------------------------------------------
//	功能：新玩家登陆时根据五行属性产生 力量 敏捷 活力 精力 四项数值
//-------------------------------------------------------------------------
BOOL	KPlayer::NewPlayerGetBaseAttribute(int Series)
{
	if (Series < series_metal || Series > series_earth)
		return FALSE;
	
	Npc[m_nIndex].SetSeries(Series);
	
	m_nStrength = PlayerSet.m_cNewPlayerAttribute.m_nStrength[Series];
	m_nDexterity = PlayerSet.m_cNewPlayerAttribute.m_nDexterity[Series];
	m_nVitality = PlayerSet.m_cNewPlayerAttribute.m_nVitality[Series];
	m_nEngergy = PlayerSet.m_cNewPlayerAttribute.m_nEngergy[Series];
	m_nLucky = PlayerSet.m_cNewPlayerAttribute.m_nLucky[Series];
	
	m_nCurStrength = m_nStrength;
	m_nCurDexterity = m_nDexterity;
	m_nCurVitality = m_nVitality;
	m_nCurEngergy = m_nEngergy;
	CalcCurLucky();
	
	m_cFaction.SetSeries(Series);
	
	return TRUE;
}

//-------------------------------------------------------------------------
//	功能：计算当前力量
//-------------------------------------------------------------------------
//void	KPlayer::CalcCurStrength()
//{	// 还需要考虑 装备、技能、状态 的影响
//	m_nCurStrength = m_nStrength;
//}

//-------------------------------------------------------------------------
//	功能：计算当前敏捷
//-------------------------------------------------------------------------
//void	KPlayer::CalcCurDexterity()
//{	// 还需要考虑 装备、技能、状态 的影响
//	m_nCurDexterity = m_nDexterity;
//}

//-------------------------------------------------------------------------
//	功能：计算当前活力
//-------------------------------------------------------------------------
//void	KPlayer::CalcCurVitality()
//{	// 还需要考虑 装备、技能、状态 的影响
//	m_nCurVitality = m_nVitality;
//}

//-------------------------------------------------------------------------
//	功能：计算当前精力
//-------------------------------------------------------------------------
//void	KPlayer::CalcCurEngergy()
//{	// 还需要考虑 装备、技能、状态 的影响
//	m_nCurEngergy = m_nEngergy;
//}

//-------------------------------------------------------------------------
//	功能：计算当前运气
//-------------------------------------------------------------------------
void	KPlayer::CalcCurLucky()
{	// 还需要考虑 装备、技能、状态 的影响
	m_nCurLucky = m_nLucky;
}

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：增加基本力量
//-------------------------------------------------------------------------
void	KPlayer::AddBaseStrength(int nData)
{
	if (nData > 0 && nData <= m_nAttributePoint)
	{
		m_nStrength += nData;
		m_nAttributePoint -= nData;
		m_nCurStrength += nData;
		
		UpdataCurData();
		SetNpcPhysicsDamage();
		// 把当前力量传给客户端
		PLAYER_ATTRIBUTE_SYNC	sSync;
		sSync.ProtocolType = 0x73;
		sSync.m_btAttribute = 0;
		sSync.m_nBasePoint = m_nStrength;
		sSync.m_nCurPoint = m_nCurStrength;
		sSync.m_nLeavePoint = m_nAttributePoint;
		g_pServer->PackDataToClient(m_nNetConnectIdx, (BYTE*)&sSync, sizeof(PLAYER_ATTRIBUTE_SYNC));
	}
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：增加基本敏捷
//-------------------------------------------------------------------------
void	KPlayer::AddBaseDexterity(int nData)
{
	if (nData > 0 && nData <= m_nAttributePoint)
	{
		m_nDexterity += nData;
		m_nAttributePoint -= nData;
		m_nCurDexterity += nData;
		
		SetNpcAttackRating();
		SetNpcDefence();
		UpdataCurData();
		SetNpcPhysicsDamage();
		
		// 把当前力量传给客户端
		PLAYER_ATTRIBUTE_SYNC	sSync;
		sSync.ProtocolType = 0x73;
		sSync.m_btAttribute = 1;
		sSync.m_nBasePoint = m_nDexterity;
		sSync.m_nCurPoint = m_nCurDexterity;
		sSync.m_nLeavePoint = m_nAttributePoint;
		g_pServer->PackDataToClient(m_nNetConnectIdx, (BYTE*)&sSync, sizeof(PLAYER_ATTRIBUTE_SYNC));
	}
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：增加基本活力
//-------------------------------------------------------------------------
void	KPlayer::AddBaseVitality(int nData)
{
	if (nData > 0 && nData <= m_nAttributePoint)
	{
		m_nVitality += nData;
		m_nAttributePoint -= nData;
		m_nCurVitality += nData;
		
		Npc[m_nIndex].AddBaseLifeMax(PlayerSet.m_cLevelAdd.GetLifePerVitality(Npc[m_nIndex].m_Series) * nData);
		Npc[m_nIndex].AddBaseStaminaMax(PlayerSet.m_cLevelAdd.GetStaminaPerVitality(Npc[m_nIndex].m_Series) * nData);
		UpdataCurData();
		
		// 把当前力量传给客户端
		PLAYER_ATTRIBUTE_SYNC	sSync;
		sSync.ProtocolType = 0x73;
		sSync.m_btAttribute = 2;
		sSync.m_nBasePoint = m_nVitality;
		sSync.m_nCurPoint = m_nCurVitality;
		sSync.m_nLeavePoint = m_nAttributePoint;
		g_pServer->PackDataToClient(m_nNetConnectIdx, (BYTE*)&sSync, sizeof(PLAYER_ATTRIBUTE_SYNC));
	}
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：增加基本精力
//-------------------------------------------------------------------------
void	KPlayer::AddBaseEngergy(int nData)
{
	if (nData > 0 && nData <= m_nAttributePoint)
	{
		m_nEngergy += nData;
		m_nAttributePoint -= nData;
		m_nCurEngergy += nData;
		
		Npc[m_nIndex].AddBaseManaMax(PlayerSet.m_cLevelAdd.GetManaPerEnergy(Npc[m_nIndex].m_Series) * nData);
		UpdataCurData();
		
		// 把当前力量传给客户端
		PLAYER_ATTRIBUTE_SYNC	sSync;
		sSync.ProtocolType = 0x73;
		sSync.m_btAttribute = 3;
		sSync.m_nBasePoint = m_nEngergy;
		sSync.m_nCurPoint = m_nCurEngergy;
		sSync.m_nLeavePoint = m_nAttributePoint;
		g_pServer->PackDataToClient(m_nNetConnectIdx, (BYTE*)&sSync, sizeof(PLAYER_ATTRIBUTE_SYNC));
	}
}
#endif

//-------------------------------------------------------------------------
//	功能：改变当前力量(当 nData 小于 0 时，减少)
//-------------------------------------------------------------------------
void	KPlayer::ChangeCurStrength(int nData)
{
/*	if (m_nCurStrength + nData < m_nStrength)
return;
	*/
	m_nCurStrength += nData;
	SetNpcPhysicsDamage();
	// 把当前力量传给客户端
}

//-------------------------------------------------------------------------
//	功能：改变当前敏捷(当 nData 小于 0 时，减少)
//-------------------------------------------------------------------------
void	KPlayer::ChangeCurDexterity(int nData)
{
/*	if (m_nCurDexterity + nData < 0)
return;
	*/
	m_nCurDexterity += nData;
	
	int nClass = Npc[m_nIndex].m_Series;
	int nRating = PlayerSet.m_cLevelAdd.HasBaseNumerical() ?
		PlayerSet.m_cLevelAdd.GetAttributeValue(KLevelAdd::AttackRating, nClass, m_nCurDexterity) -
		PlayerSet.m_cLevelAdd.GetAttributeValue(KLevelAdd::AttackRating, nClass, m_nCurDexterity - nData) : nData * 4;
	Npc[m_nIndex].m_CurrentAttackRating += nRating;
	
	int nDefence = PlayerSet.m_cLevelAdd.HasBaseNumerical() ?
		PlayerSet.m_cLevelAdd.GetAttributeValue(KLevelAdd::DefenceRating, nClass, m_nCurDexterity) -
		PlayerSet.m_cLevelAdd.GetAttributeValue(KLevelAdd::DefenceRating, nClass, m_nCurDexterity - nData) : nData / 4;
	Npc[m_nIndex].m_CurrentDefend += nDefence;
	
	SetNpcPhysicsDamage();
	
}


//-------------------------------------------------------------------------
//	功能：改变当前活力(当 nData 小于 0 时，减少)
//-------------------------------------------------------------------------
void	KPlayer::ChangeCurVitality(int nData)
{
/*	if (nData + m_nAttributePoint < 0)
return;
	*/
	m_nCurVitality += nData;
	
	Npc[m_nIndex].AddCurLifeMax(PlayerSet.m_cLevelAdd.GetLifePerVitality(Npc[m_nIndex].m_Series) * nData);
	Npc[m_nIndex].AddCurStaminaMax(PlayerSet.m_cLevelAdd.GetStaminaPerVitality(Npc[m_nIndex].m_Series) * nData);
	
}

//-------------------------------------------------------------------------
//	功能：改变当前精力(当 nData 小于 0 时，减少)
//-------------------------------------------------------------------------
void	KPlayer::ChangeCurEngergy(int nData)
{
/*	if (m_nAttributePoint + nData < 0)
return;
	*/
	m_nCurEngergy += nData;
	
	Npc[m_nIndex].AddCurManaMax(PlayerSet.m_cLevelAdd.GetManaPerEnergy(Npc[m_nIndex].m_Series) * nData);
	
}

//-------------------------------------------------------------------------
//	功能：增加基本运气
//-------------------------------------------------------------------------
void	KPlayer::AddBaseLucky(int nData)
{
	m_nLucky += nData;
	CalcCurLucky();
}

//-------------------------------------------------------------------------
//	功能：由当前力量计算对应npc的物理伤害(PhysicsDamage)
//-------------------------------------------------------------------------
void KPlayer::SetNpcPhysicsDamage()
{
	int nMinDamage, nMaxDamage;
	m_ItemList.GetWeaponDamage(&nMinDamage, &nMaxDamage);
	if (PlayerSet.m_cLevelAdd.HasBaseNumerical())
	{
		int nClass = Npc[m_nIndex].m_Series;
		int nMinType = nClass == 0 ? KLevelAdd::PhysicsDamageMin : KLevelAdd::MagicDamageMin;
		int nMaxType = nClass == 0 ? KLevelAdd::PhysicsDamageMax : KLevelAdd::MagicDamageMax;
		nMinDamage += PlayerSet.m_cLevelAdd.GetAttributeValue(nMinType, nClass, m_nCurStrength);
		nMaxDamage += PlayerSet.m_cLevelAdd.GetAttributeValue(nMaxType, nClass, m_nCurStrength);
	}
	else if (m_ItemList.GetWeaponType() == equip_meleeweapon)
	{
		nMinDamage += m_nCurStrength / STRENGTH_SET_DAMAGE_VALUE;
		nMaxDamage += m_nCurStrength / STRENGTH_SET_DAMAGE_VALUE;
	}
	else if (m_ItemList.GetWeaponType() == equip_rangeweapon)
	{
		nMinDamage += m_nCurDexterity / DEXTERITY_SET_DAMAGE_VALUE;
		nMaxDamage += m_nCurDexterity / DEXTERITY_SET_DAMAGE_VALUE;
	}
	Npc[m_nIndex].SetPhysicsDamage(nMinDamage, nMaxDamage);
}

//-------------------------------------------------------------------------
//	功能：由当前敏捷计算对应npc的攻击命中率(AttackRating)
//-------------------------------------------------------------------------
void	KPlayer::SetNpcAttackRating()
{
	int		nRating;
	
	nRating = PlayerSet.m_cLevelAdd.HasBaseNumerical() ?
		PlayerSet.m_cLevelAdd.GetAttributeValue(KLevelAdd::AttackRating,
			Npc[m_nIndex].m_Series, m_nDexterity) : m_nDexterity * 4 - 28;
	Npc[m_nIndex].SetBaseAttackRating(nRating);
}

//-------------------------------------------------------------------------
//	功能：由当前敏捷计算对应npc的防御力
//-------------------------------------------------------------------------
void	KPlayer::SetNpcDefence()
{
	int		nDefence;
	
	nDefence = PlayerSet.m_cLevelAdd.HasBaseNumerical() ?
		PlayerSet.m_cLevelAdd.GetAttributeValue(KLevelAdd::DefenceRating,
			Npc[m_nIndex].m_Series, m_nDexterity) : m_nDexterity / 4;
	Npc[m_nIndex].SetBaseDefence(nDefence);
}

/*
#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：由当前敏捷计算对应npc的行走速度
//-------------------------------------------------------------------------
void	KPlayer::SetNpcWalkSpeed()
{
int		nSpeed;
nSpeed = BASE_WALK_SPEED * (m_nCurDexterity + 320) / 320;
Npc[m_nIndex].SetBaseWalkSpeed(nSpeed);
}
#endif
*/

/*
#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：由当前敏捷计算对应npc的跑步速度
//-------------------------------------------------------------------------
void	KPlayer::SetNpcRunSpeed()
{
int		nSpeed;
nSpeed = BASE_RUN_SPEED * (m_nCurDexterity + 320) / 320;
Npc[m_nIndex].SetBaseRunSpeed(nSpeed);
}
#endif
*/

//-------------------------------------------------------------------------
//	功能：增加经验(原始数据，还未经过处理，需要处理组队的影响)
//-------------------------------------------------------------------------
void	KPlayer::AddExp(int nExp, int nTarLevel)
{
#ifndef _SERVER
	AddSelfExp(nExp, nTarLevel);
#endif
	
#ifdef _SERVER
	// 没有组队
	if ( !m_cTeam.m_nFlag )
	{
		AddSelfExp(nExp, nTarLevel);
		return;
	}
	
	if (m_cTeam.m_nID < 0 || m_cTeam.m_nID >= MAX_TEAM ||
		!g_Team[m_cTeam.m_nID].CheckIn(m_nPlayerIndex))
		return;
	// Average mode shares the existing team reward equally by eligible headcount.
	// Classic mode retains the original level-weighted calculation.
	// 已经组队
	int		i, j, nShareFlag[MAX_TEAM_MEMBER + 1], nRegion, nTotalLevel = 0, nTotalPlayer = 0;
	memset(nShareFlag, 0, sizeof(nShareFlag));
	
	int		nMpsX, nMpsY, nNpcIdx, nSelfSubIdx, nSelfMpsX, nSelfMpsY;
	
	nSelfSubIdx = Npc[m_nIndex].m_SubWorldIndex;
	SubWorld[nSelfSubIdx].Map2Mps(
		Npc[m_nIndex].m_RegionIndex,
		Npc[m_nIndex].m_MapX,
		Npc[m_nIndex].m_MapY,
		Npc[m_nIndex].m_OffX,
		Npc[m_nIndex].m_OffY,
		&nSelfMpsX,
		&nSelfMpsY);
	
	// 队长
	nNpcIdx = Player[g_Team[m_cTeam.m_nID].m_nCaptain].m_nIndex;
	if (nSelfSubIdx == Npc[nNpcIdx].m_SubWorldIndex)
	{
		SubWorld[Npc[nNpcIdx].m_SubWorldIndex].Map2Mps(
			Npc[nNpcIdx].m_RegionIndex,
			Npc[nNpcIdx].m_MapX,
			Npc[nNpcIdx].m_MapY,
			Npc[nNpcIdx].m_OffX,
			Npc[nNpcIdx].m_OffY,
			&nMpsX,
			&nMpsY);
		if ( (nMpsX - nSelfMpsX) * (nMpsX - nSelfMpsX) + 
			(nMpsY - nSelfMpsY) * (nMpsY - nSelfMpsY) <= 
			PLAYER_SHARE_EXP_DISTANCE * PLAYER_SHARE_EXP_DISTANCE)
		{
			nTotalLevel += Npc[nNpcIdx].m_Level;
			nShareFlag[0] = 1;
			nTotalPlayer++;
			if (nTotalPlayer >= g_Team[m_cTeam.m_nID].m_nMemNum + 1)
				goto SharePlace;
		}
	}
	// 队员
	for (i = 0; i < MAX_TEAM_MEMBER; i++)
	{
		if (g_Team[m_cTeam.m_nID].m_nMember[i] < 0)
			continue;
		nNpcIdx = Player[g_Team[m_cTeam.m_nID].m_nMember[i]].m_nIndex;
		if (nSelfSubIdx != Npc[nNpcIdx].m_SubWorldIndex)
			continue;
		SubWorld[Npc[nNpcIdx].m_SubWorldIndex].Map2Mps(
			Npc[nNpcIdx].m_RegionIndex,
			Npc[nNpcIdx].m_MapX,
			Npc[nNpcIdx].m_MapY,
			Npc[nNpcIdx].m_OffX,
			Npc[nNpcIdx].m_OffY,
			&nMpsX,
			&nMpsY);
		if ( (nMpsX - nSelfMpsX) * (nMpsX - nSelfMpsX) + 
			(nMpsY - nSelfMpsY) * (nMpsY - nSelfMpsY) > 
			PLAYER_SHARE_EXP_DISTANCE * PLAYER_SHARE_EXP_DISTANCE)
			continue;
		nTotalLevel += Npc[nNpcIdx].m_Level;
		nShareFlag[i + 1] = 1;
		nTotalPlayer++;
		if (nTotalPlayer >= g_Team[m_cTeam.m_nID].m_nMemNum + 1)
			goto SharePlace;
	}
	
SharePlace:
	_ASSERT(nTotalPlayer >= 1);
	_ASSERT(nTotalLevel >= 1);
	if (nTotalPlayer < 1 || nTotalLevel < 1)
		return;
	if (nTotalPlayer == 1)
	{
		AddSelfExp(nExp, nTarLevel);
		return;
	}
	int		k, nGetExp;
	k = 100 + nTotalPlayer * 15;
	BOOL bAverage = g_Team[m_cTeam.m_nID].m_nAllocationMode == 0x20;
	int nAverageExp = 0;
	if (bAverage)
		nAverageExp = (int)((__int64)nExp * k / (100 * nTotalPlayer));
	
	
	// 给队长分配经验
	if (nShareFlag[0])
	{
		nGetExp = k * Npc[Player[g_Team[m_cTeam.m_nID].m_nCaptain].m_nIndex].m_Level / nTotalLevel;
		if (nGetExp < 5)
			nGetExp = 5;
		if (bAverage)
			Player[g_Team[m_cTeam.m_nID].m_nCaptain].AddSelfExp(nAverageExp, nTarLevel);
		else
			Player[g_Team[m_cTeam.m_nID].m_nCaptain].AddSelfExp(nExp * nGetExp / 100, nTarLevel);

		// LeadExp = 怪物提供的经验值 * β * 分享者等级 / 分享者等级和；
		int		nLeadExp = nExp * k * PlayerSet.m_cLevelAdd.GetLeadExpShare(Npc[m_nIndex].m_Series) * (nTotalLevel - Npc[m_nIndex].m_Level) / (nTotalLevel * 10000);
		Player[g_Team[m_cTeam.m_nID].m_nCaptain].AddLeadExp(nLeadExp);

		//		if (g_Team[m_cTeam.m_nID].m_nCaptain == m_nPlayerIndex)
		//		{
		//			if (nGetExp < 50)
		//				nGetExp = 50;
		//			Player[g_Team[m_cTeam.m_nID].m_nCaptain].AddSelfExp(nExp * nGetExp / 100, nTarLevel);
		//		}
		//		else
		//		{
		//			if (nGetExp < 5)
		//				nGetExp = 5;
		//			Player[g_Team[m_cTeam.m_nID].m_nCaptain].AddSelfExp(nExp * nGetExp / 100, nTarLevel);
		//		}
	}
	// 给队员分配经验
	for (i = 0; i < MAX_TEAM_MEMBER; i++)
	{
		if ( !nShareFlag[i + 1] )
			continue;
		nGetExp = k * Npc[Player[g_Team[m_cTeam.m_nID].m_nMember[i]].m_nIndex].m_Level / nTotalLevel;
		if (nGetExp < 5)
			nGetExp = 5;
		if (bAverage)
			Player[g_Team[m_cTeam.m_nID].m_nMember[i]].AddSelfExp(nAverageExp, nTarLevel);
		else
			Player[g_Team[m_cTeam.m_nID].m_nMember[i]].AddSelfExp(nExp * nGetExp / 100, nTarLevel);
		//		if (g_Team[m_cTeam.m_nID].m_nMember[i] == m_nPlayerIndex)
		//		{
		//			if (nGetExp < 50)
		//				nGetExp = 50;
		//			Player[g_Team[m_cTeam.m_nID].m_nMember[i]].AddSelfExp(nExp * nGetExp / 100, nTarLevel);
		//		}
		//		else
		//		{
		//			if (nGetExp < 5)
		//				nGetExp = 5;
		//			Player[g_Team[m_cTeam.m_nID].m_nMember[i]].AddSelfExp(nExp * nGetExp / 100, nTarLevel);
		//		}
	}
	
#endif
}

//-------------------------------------------------------------------------
//	功能：增加经验(不需要再经过队伍分配的处理)
//  nExp 增加的经验  nTarLevel 被打死的npc的等级
//	详情参阅 sourcesafe策划库\document\System\战斗经验设定.doc
//-------------------------------------------------------------------------
void	KPlayer::AddSelfExp(int nExp, int nTarLevel)
{
	if (nExp <= 0)
		return;
	if (Npc[m_nIndex].m_Level >= MAX_LEVEL)
		return;
	if (Npc[m_nIndex].m_Doing == do_death || Npc[m_nIndex].m_Doing == do_revive)
		return;

	int		nSubLevel, nGetExp;
	//	int		nAbsLevel;

	nSubLevel = Npc[m_nIndex].m_Level - nTarLevel;
	if (nSubLevel <= 5)
	{
		nGetExp = nExp;
	}
	else if (nSubLevel <= 15)
	{
		//		nGetExp = nExp * (100 - (95 / 10) * (nSubLevel - 5)) / 100;
		nGetExp = nExp * (295 - 19 * nSubLevel) / 200;
	}
	else
	{
		nGetExp = nExp / 20;
	}
	
	/*
	nAbsLevel = abs(nTarLevel - Npc[m_nIndex].m_Level);
	
	  if (nAbsLevel <= 10)
	  {
	  nGetExp = nExp;
	  }
	  else if (nAbsLevel <= 20)
	  {
	  nGetExp = nExp * (30 - nAbsLevel) / 20;	// EXP=X*(150-|LM-LP|*5)/100
	  }
	  else
	  {
	  nGetExp = nExp / 2;
	  }
	*/
	if (nGetExp <= 0)
		nGetExp = 1;
	
	int nExperiencePercent = Npc[m_nIndex].m_SkillList.GetPlayerExperiencePercent();
	__int64 nAward = (__int64)nGetExp * nExperiencePercent / 100;
	if (nAward > (__int64)0x7fffffff - m_nExp)
		nAward = (__int64)0x7fffffff - m_nExp;
	nGetExp = (int)nAward;
	Npc[m_nIndex].m_SkillList.AddMonsterSkillExp(nGetExp);
	m_nExp += nGetExp;
	g_DebugLog("[数值]%s实际增加经验%d点", Npc[m_nIndex].Name, nGetExp);
#ifdef _SERVER
	while (m_nNextLevelExp > 0 && m_nExp >= m_nNextLevelExp &&
		Npc[m_nIndex].m_Level < MAX_LEVEL)	// 升级
	{
		LevelUp();
	}
	{
		PLAYER_EXP_SYNC	sSyncExp;
		sSyncExp.ProtocolType = 0x61;
		sSyncExp.m_nExp = m_nExp;
		g_pServer->PackDataToClient(m_nNetConnectIdx, (BYTE*)&sSyncExp, sizeof(PLAYER_EXP_SYNC));
	}
#endif
}

//-------------------------------------------------------------------------
//	功能：直接增加经验值，不考虑其他因素
//-------------------------------------------------------------------------
void	KPlayer::DirectAddExp(int nExp)
{
	if (nExp > 0 && Npc[m_nIndex].m_Level >= MAX_LEVEL)
		return;
	
	m_nExp += nExp;
	if (m_nExp < 0)
	{
		if (-m_nExp > m_nNextLevelExp)
			m_nExp = -m_nNextLevelExp;
	}
#ifdef _SERVER
	while (m_nNextLevelExp > 0 && m_nExp >= m_nNextLevelExp &&
		Npc[m_nIndex].m_Level < MAX_LEVEL)	// 升级
	{
		LevelUp();
	}
	{
		PLAYER_EXP_SYNC	sSyncExp;
		sSyncExp.ProtocolType = 0x61;
		sSyncExp.m_nExp = m_nExp;
		g_pServer->PackDataToClient(m_nNetConnectIdx, (BYTE*)&sSyncExp, sizeof(PLAYER_EXP_SYNC));
	}
#endif
}

//-------------------------------------------------------------------------
//	功能：玩家升一级
//-------------------------------------------------------------------------
void	KPlayer::LevelUp()
{
	if (Npc[m_nIndex].m_Level >= MAX_LEVEL)
		return;
	if (m_nNextLevelExp > 0 && m_nExp >= m_nNextLevelExp)
		m_nExp -= m_nNextLevelExp;
	int nOldLifeMax = Npc[m_nIndex].m_LifeMax;
	int nOldManaMax = Npc[m_nIndex].m_ManaMax;
	Npc[m_nIndex].m_Level++;
	int nAttributeAdd[4] = {0, 0, 0, 0};
	BOOL bCurrentLevelData = PlayerSet.m_cLevelAdd.GetLevelAttribute(
		Npc[m_nIndex].m_Series, Npc[m_nIndex].m_Level, nAttributeAdd);
	m_nNextLevelExp = PlayerSet.m_cLevelAdd.GetLevelExp(Npc[m_nIndex].m_Level, Npc[m_nIndex].m_Series, m_nRebirthCount > 0);
	
	// -------------------------- 等级增加时各项属性增加 ----------------------
	// 增加未分配属性点
	m_nAttributePoint += PLAYER_LEVEL_ADD_ATTRIBUTE;
	// 增加未分配技能点
	m_nSkillPoint += PLAYER_LEVEL_ADD_SKILL;
	
	// 处理生命、体力、内力值（影响基本生命、体力、内力最大值的因素：等级、属性点，影响当前生命最大值的因素：装备、技能、药物（临时））
	if (bCurrentLevelData)
	{
		m_nStrength += nAttributeAdd[0];
		m_nDexterity += nAttributeAdd[1];
		m_nVitality += nAttributeAdd[2];
		m_nEngergy += nAttributeAdd[3];
		Npc[m_nIndex].AddBaseLifeMax(PlayerSet.m_cLevelAdd.GetLifePerVitality(Npc[m_nIndex].m_Series) * nAttributeAdd[2]);
		Npc[m_nIndex].AddBaseManaMax(PlayerSet.m_cLevelAdd.GetManaPerEnergy(Npc[m_nIndex].m_Series) * nAttributeAdd[3]);
		SetBaseAttackRating();
		SetBaseDefence();
	}
	else
	{
		LevelAddBaseLifeMax();
		LevelAddBaseStaminaMax();
		LevelAddBaseManaMax();
	}
	//	Npc[m_nIndex].ResetLifeReplenish();
	
	SetBaseResistData();

	int nOldCurCamp = Npc[m_nIndex].m_CurrentCamp;
	// 根据装备、技能信息更新当前数据
	this->UpdataCurData();
	SetNpcPhysicsDamage();
	Npc[m_nIndex].m_CurrentCamp = nOldCurCamp;
	
	// 生命、体力、内力值加满
	Npc[m_nIndex].m_CurrentLife = Npc[m_nIndex].m_CurrentLifeMax;
	Npc[m_nIndex].m_CurrentStamina = Npc[m_nIndex].m_CurrentStaminaMax;
	Npc[m_nIndex].m_CurrentMana = Npc[m_nIndex].m_CurrentManaMax;
	
#ifdef _SERVER
	// 给客户端发送数据
	// 自己的数据
	UpdatePKCampForLevel(TRUE);
	PLAYER_ATTRIBUTE_SYNC Attribute;
	memset(&Attribute, 0, sizeof(Attribute));
	Attribute.ProtocolType = 0x73;
	int nBase[4] = {m_nStrength, m_nDexterity, m_nVitality, m_nEngergy};
	int nCurrent[4] = {m_nCurStrength, m_nCurDexterity, m_nCurVitality, m_nCurEngergy};
	for (int i = 0; i < 4; i++)
	{
		Attribute.m_btAttribute = (BYTE)i;
		Attribute.m_nBasePoint = nBase[i];
		Attribute.m_nCurPoint = nCurrent[i];
		Attribute.m_nLeavePoint = m_nAttributePoint - PLAYER_LEVEL_ADD_ATTRIBUTE;
		g_pServer->PackDataToClient(m_nNetConnectIdx, &Attribute, sizeof(Attribute));
	}
	GAME_PLAYER_LEVEL_UP_SYNC Level;
	memset(&Level, 0, sizeof(Level));
	Level.ProtocolType = 0x71;
	Level.Level = (BYTE)Npc[m_nIndex].m_Level;
	// 71的这两项为血蓝成长值，客户端用于还原升级前的上限。
	Level.LifeAdd = Npc[m_nIndex].m_LifeMax - nOldLifeMax;
	Level.ManaAdd = Npc[m_nIndex].m_ManaMax - nOldManaMax;
	Level.LifeMax = Npc[m_nIndex].m_LifeMax;
	Level.ManaMax = Npc[m_nIndex].m_ManaMax;
	memcpy(Level.AttributeAdd, nAttributeAdd, sizeof(nAttributeAdd));
	Level.RebirthState = 128 | m_nRebirthCount;
	g_pServer->PackDataToClient(m_nNetConnectIdx, &Level, sizeof(Level));

	if (m_cTeam.m_nFlag && m_cTeam.m_nID >= 0 && m_cTeam.m_nID < MAX_TEAM)
	{
		// Legacy 73 teammate-level packets collide with current attribute sync.
		KTeam& Team = g_Team[m_cTeam.m_nID];
		Team.SendSelfInfo(Team.m_nCaptain);
		for (int i = 0; i < MAX_TEAM_MEMBER; i++)
		{
			if (Team.m_nMember[i] > 0)
				Team.SendSelfInfo(Team.m_nMember[i]);
		}
	}
#endif
}

// need spe edit not end
void	KPlayer::UpdataCurData()
{
	if (m_nIndex <= 0 || m_nIndex >= MAX_NPC)
		return;
	
	Npc[m_nIndex].ResetCurrentAttributes();
	m_nCurStrength						= m_nStrength;
	m_nCurDexterity						= m_nDexterity;
	m_nCurVitality						= m_nVitality;
	m_nCurEngergy						= m_nEngergy;
	m_nCurLucky							= m_nLucky;
	
	ReCalcEquip();
#ifdef _SERVER
	ApplyImmortalPetAttributes();
	Npc[m_nIndex].m_SkillList.ApplyItemBuffAttributes();
#endif
	ReCalcState();
#ifdef _SERVER
	// 装备变更也会改变被动技能有效等级，替换旧状态时先撤销其完整数值。
	Npc[m_nIndex].m_SkillList.ApplyPlayerPassiveSkills();
	int nSummon = Npc[m_nIndex].GetSummon();
	if (nSummon)
		Npc[nSummon].RefreshSummonAttributes();
#endif
}

void KPlayer::ReCalcEquip(int nTarget)
{
	if (nTarget == 0)
		nTarget = m_nIndex;
	if (nTarget <= 0 || nTarget >= MAX_NPC)
		return;
	
	for (int i = 0; i < itempart_num; i++)
	{
		int nIdx = m_ItemList.m_EquipItem[i];
		if (!nIdx || Item[nIdx].GetDurability() == 0)
			continue;
		if (i == itempart_horse && !Npc[m_nIndex].m_bRideHorse)
			continue;
		int nActive = m_ItemList.GetEquipEnhance(i);
		Item[nIdx].ApplyMagicAttribToNPC(&Npc[nTarget], nActive);
	}
	ReCalcEquipmentSet(nTarget);
}

void KPlayer::ReCalcEquipmentSet(int nTarget)
{
	if (nTarget == 0)
		nTarget = m_nIndex;
	if (nTarget <= 0 || nTarget >= MAX_NPC)
		return;
	int SetIds[itempart_num] = {};
	int Versions[itempart_num] = {};
	for (int i = 0; i < itempart_num; i++)
	{
		int nItem = m_ItemList.m_EquipItem[i];
		if (nItem <= 0 || nItem >= MAX_ITEM || Item[nItem].GetDurability() == 0 ||
			(i == itempart_horse && !Npc[m_nIndex].m_bRideHorse))
			continue;
		Versions[i] = Item[nItem].m_GeneratorParam.nVersion;
		const KBASICPROP_EQUIPMENT* pTemplate = ItemGen.GetEquipmentTemplate(
			Item[nItem].GetDetailType(), Item[nItem].GetParticular(), Item[nItem].GetLevel(), Versions[i]);
		if (pTemplate && ItemGen.GetGreenAddon(pTemplate->m_nSeries, Versions[i]))
			SetIds[i] = pTemplate->m_nSeries;
	}

	// 当前客户端74CCF0/74AAD0：同套或同附加ID合并计数，三件和五件两档。
	// 同组旧套至少三件时使用旧套属性，否则沿用先找到的套装表。
	for (int i = 0; i < itempart_num; i++)
	{
		const KGREEN_ADDON* pAddon = ItemGen.GetGreenAddon(SetIds[i], Versions[i]);
		if (!pAddon)
			continue;
		int nCount = 0;
		int nOriginalCount = 0;
		const KGREEN_ADDON* pOriginal = NULL;
		for (int j = i; j < itempart_num; j++)
		{
			const KGREEN_ADDON* pOther = ItemGen.GetGreenAddon(SetIds[j], Versions[i]);
			if (!pOther || (SetIds[j] != SetIds[i] &&
				(pAddon->nGroup == -1 || pOther->nGroup != pAddon->nGroup)))
				continue;
			nCount++;
			if (pAddon->nGroup != -1 && pOther->nRelatedSet == -1)
			{
				nOriginalCount++;
				pOriginal = pOther;
			}
		}
		if (nCount < 3)
			continue;
		if (nOriginalCount >= 3)
			pAddon = pOriginal;
		int nAttribCount = nCount >= 5 ? 10 : 5;
		for (int n = 0; n < nAttribCount; n++)
			g_NpcAttribModify.ModifyEquipmentAttrib(&Npc[nTarget], &pAddon->Attrib[n]);
		break;
	}
}

void KPlayer::ReCalcState()
{
	_ASSERT(m_nIndex > 0 && m_nIndex < MAX_NPC);
	
	Npc[m_nIndex].ReCalcStateEffect();
}

//-------------------------------------------------------------------------
//	功能：增加统率力经验
//-------------------------------------------------------------------------
void	KPlayer::AddLeadExp(int nExp)
{
	if (m_dwLeadLevel >= MAX_LEAD_LEVEL)
		return;
	if (Npc[m_nIndex].m_Doing == do_death || Npc[m_nIndex].m_Doing == do_revive)
		return;
	m_dwLeadExp += nExp;
	if (m_dwLeadExp >= (DWORD)PlayerSet.m_cLeadExp.GetLevelExp(m_dwLeadLevel))
	{
		// 升级
		m_dwLeadLevel = PlayerSet.m_cLeadExp.GetLevel(m_dwLeadExp, m_dwLeadLevel);
#ifndef _SERVER
		m_dwNextLevelLeadExp = PlayerSet.m_cLeadExp.GetLevelExp(m_dwLeadLevel);
#endif
	}
	
// Keep the legacy saved leadership value internally. Its old 71 packet
	// collides with the current level-up protocol and must never be emitted.
	
}

//-------------------------------------------------------------------------
//	功能：玩家升一级加生命
//-------------------------------------------------------------------------
void KPlayer::LevelAddBaseLifeMax()
{
	Npc[m_nIndex].m_LifeMax += PlayerSet.m_cLevelAdd.GetLifePerLevel(Npc[m_nIndex].m_Series);
	Npc[m_nIndex].m_CurrentLifeMax = Npc[m_nIndex].m_LifeMax;
}

//-------------------------------------------------------------------------
//	功能：玩家升一级加体力
//-------------------------------------------------------------------------
void KPlayer::LevelAddBaseStaminaMax()
{
	Npc[m_nIndex].m_StaminaMax += PlayerSet.m_cLevelAdd.GetStaminaPerLevel(Npc[m_nIndex].m_Series);
	Npc[m_nIndex].m_CurrentStaminaMax = Npc[m_nIndex].m_StaminaMax;
}

//-------------------------------------------------------------------------
//	功能：玩家升一级加内力
//-------------------------------------------------------------------------
void KPlayer::LevelAddBaseManaMax()
{
	Npc[m_nIndex].m_ManaMax += PlayerSet.m_cLevelAdd.GetManaPerLevel(Npc[m_nIndex].m_Series);
	Npc[m_nIndex].m_CurrentManaMax = Npc[m_nIndex].m_ManaMax;
}

//-------------------------------------------------------------------------
//	功能：改变玩家阵营
//-------------------------------------------------------------------------
void	KPlayer::ChangePlayerCamp(int nCamp)
{
	if (nCamp < camp_begin || nCamp >= camp_num)
		return;
	Npc[m_nIndex].m_Camp = (NPCCAMP)nCamp;
}

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：向服务器申请查询某个npc所在队伍的信息
//-------------------------------------------------------------------------
void	KPlayer::ApplyTeamInfo(DWORD dwNpcID)
{
	if (dwNpcID <= 0)
		return;
	PLAYER_APPLY_TEAM_INFO	sApplyInfo;
	sApplyInfo.ProtocolType = (BYTE)c2s_teamapplyinfo;
	sApplyInfo.m_dwTarNpcID = dwNpcID;
	if (g_pClient)
		g_pClient->SendPackToServer(&sApplyInfo, sizeof(PLAYER_APPLY_TEAM_INFO));
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：向服务器申请查询玩家自身的队伍情况
//-------------------------------------------------------------------------
void	KPlayer::ApplySelfTeamInfo()
{
	ApplyTeamInfo(Npc[m_nIndex].m_dwID);
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：玩家向服务器申请创建队伍
//-------------------------------------------------------------------------
BOOL	KPlayer::ApplyCreateTeam()//char *lpszTeamName)
{
	return m_cTeam.ApplyCreate();//lpszTeamName);
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：队长向服务器申请开放、关闭队伍是否允许加入成员状态
//-------------------------------------------------------------------------
BOOL	KPlayer::ApplyTeamOpenClose(BOOL bFlag)
{
	if ( !m_cTeam.m_nFlag )					// 未组队
		return FALSE;
	if (m_cTeam.m_nFigure != TEAM_CAPTAIN)	// 不是队长
		return FALSE;
	if (this->CheckTrading())	// 处在交易状态
		return FALSE;
	
	if (bFlag)
	{
		if (PlayerSet.m_cLeadExp.GetMemNumFromLevel(m_dwLeadLevel) <= g_Team[0].m_nMemNum)	// 统帅力不够
			return FALSE;
	}
	
	PLAYER_TEAM_OPEN_CLOSE	sTeamState;
	sTeamState.ProtocolType = c2s_teamapplyopenclose;
	sTeamState.m_btOpenClose = bFlag;
	if (g_pClient)
		g_pClient->SendPackToServer(&sTeamState, sizeof(PLAYER_TEAM_OPEN_CLOSE));
	return TRUE;
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：玩家向服务器申请加入某个队伍
//	参数：int nNpcIndex 目标队伍队长在客户端Npc数组中的位置
//-------------------------------------------------------------------------
void	KPlayer::ApplyAddTeam(int nNpcIndex)
{
	if (this->CheckTrading())
		return;
	if (m_cTeam.m_nFlag)					// 已经组队，不能申请加入别的队伍
		return;
	
	// 不同阵营现在可以组队，老手不能加入新人队伍，新人可以加入老手队伍
	if (Npc[nNpcIndex].m_Camp == camp_begin && Npc[m_nIndex].m_Camp != camp_begin)
		return;
	//	if (Npc[nNpcIndex].m_Camp != Npc[m_nIndex].m_Camp)	// 阵营不同
	//		return;
	
	// 判断目标队伍队长是不是处在队伍开放状态
	if (Npc[nNpcIndex].GetMenuState() != PLAYER_MENU_STATE_TEAMOPEN)
		return;
	
	m_cTeam.m_nApplyCaptainID = Npc[nNpcIndex].m_dwID;
	m_cTeam.m_dwApplyTimer = MAX_APPLY_TEAM_TIME;
	PLAYER_APPLY_ADD_TEAM	sAddTeam;
	sAddTeam.ProtocolType = c2s_teamapplyadd;
	sAddTeam.m_dwTarNpcID = Npc[nNpcIndex].m_dwID;
	if (g_pClient)
		g_pClient->SendPackToServer(&sAddTeam, sizeof(PLAYER_APPLY_ADD_TEAM));
	
	KSystemMessage	sMsg;
	sprintf(sMsg.szMessage, MSG_TEAM_APPLY_ADD_SELF_MSG, Npc[nNpcIndex].Name);
	sMsg.eType = SMT_NORMAL;
	sMsg.byConfirmType = SMCT_NONE;
	sMsg.byPriority = 0;
	sMsg.byParamSize = 0;
	CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&sMsg, 0);
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：玩家通知服务器接受某个npc为队伍成员
//-------------------------------------------------------------------------
void	KPlayer::AcceptTeamMember(DWORD dwNpcID)
{
	// 判断状态 （缺少对npc队伍开放状态的检测 not end）
	if ( !m_cTeam.m_nFlag || m_cTeam.m_nFigure != TEAM_CAPTAIN)
	{
		ApplySelfTeamInfo();
		return;
	}
	if (dwNpcID == 0)
		return;
	
	// 查找申请列表
	int		i;
	for (i = 0; i < MAX_TEAM_APPLY_LIST; i++)
	{
		if (m_cTeam.m_sApplyList[i].m_dwNpcID == dwNpcID)
		{
			m_cTeam.m_sApplyList[i].m_dwNpcID = 0;
			m_cTeam.UpdateInterface();
			break;
		}
	}
	// 如果没找到
//	if (i >= MAX_TEAM_APPLY_LIST)
//		return;
	
	// 向服务器发申请
	PLAYER_ACCEPT_TEAM_MEMBER	sAcceptTeam;
	sAcceptTeam.ProtocolType = c2s_teamacceptmember;
	sAcceptTeam.m_dwNpcID = dwNpcID;
	if (g_pClient)
		g_pClient->SendPackToServer(&sAcceptTeam, sizeof(PLAYER_ACCEPT_TEAM_MEMBER));
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：队长删除加入队伍申请列表中的某个npc
//-------------------------------------------------------------------------
void	KPlayer::TeamDropApplyOne(DWORD dwNpcID)
{
	if (dwNpcID == 0)
		return;
	// 查找申请列表
	int		i;
	for (i = 0; i < MAX_TEAM_APPLY_LIST; i++)
	{
		if (m_cTeam.m_sApplyList[i].m_dwNpcID == dwNpcID)
		{
			m_cTeam.m_sApplyList[i].m_dwNpcID = 0;
			m_cTeam.m_sApplyList[i].m_dwTimer = 0;
			m_cTeam.m_sApplyList[i].m_nLevel = 0;
			m_cTeam.m_sApplyList[i].m_szName[0] = 0;
			break;
		}
	}
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：通知服务器本玩家离开队伍
//-------------------------------------------------------------------------
void	KPlayer::LeaveTeam()
{
	PLAYER_APPLY_LEAVE_TEAM	sLeaveTeam;
	sLeaveTeam.ProtocolType = c2s_teamapplyleave;
	if (g_pClient)
		g_pClient->SendPackToServer(&sLeaveTeam, sizeof(PLAYER_APPLY_LEAVE_TEAM));
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：队长通知服务器踢除某个队员
//-------------------------------------------------------------------------
void	KPlayer::TeamKickMember(DWORD dwNpcID)
{
	if ( !m_cTeam.m_nFlag || m_cTeam.m_nFigure != TEAM_CAPTAIN)
		return;
	
	PLAYER_TEAM_KICK_MEMBER	sKickOne;
	sKickOne.ProtocolType = c2s_teamapplykickmember;
	sKickOne.m_dwNpcID = dwNpcID;
	if (g_pClient)
		g_pClient->SendPackToServer(&sKickOne, sizeof(PLAYER_TEAM_KICK_MEMBER));
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：队长向服务器申请把自己的队长身份交给别的队员
//-------------------------------------------------------------------------
void	KPlayer::ApplyTeamChangeCaptain(DWORD dwNpcID)
{
	if ( !m_cTeam.m_nFlag || m_cTeam.m_nFigure != TEAM_CAPTAIN)
		return;
	
	PLAYER_APPLY_TEAM_CHANGE_CAPTAIN	sTeamChange;
	sTeamChange.ProtocolType = c2s_teamapplychangecaptain;
	sTeamChange.m_dwNpcID = dwNpcID;
	if (g_pClient)
		g_pClient->SendPackToServer(&sTeamChange, sizeof(PLAYER_APPLY_TEAM_CHANGE_CAPTAIN));
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：队长向服务器申请解散队伍
//-------------------------------------------------------------------------
void	KPlayer::ApplyTeamDismiss()
{
	if ( !m_cTeam.m_nFlag || m_cTeam.m_nFigure != TEAM_CAPTAIN)
		return;
	
	PLAYER_APPLY_TEAM_DISMISS	sTeamDismiss;
	sTeamDismiss.ProtocolType = c2s_teamapplydismiss;
	if (g_pClient)
		g_pClient->SendPackToServer(&sTeamDismiss, sizeof(PLAYER_APPLY_TEAM_DISMISS));
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：玩家向服务器申请打开、关闭pk开关
//-------------------------------------------------------------------------
void	KPlayer::ApplySetPK(BOOL bPK)
{
	PLAYER_SET_PK	sPK;
	sPK.ProtocolType = c2s_playerapplysetpk;
	sPK.m_btPKFlag = bPK;
	if (g_pClient)
		g_pClient->SendPackToServer(&sPK, sizeof(PLAYER_SET_PK));
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：玩家向服务器申请门派数据
//-------------------------------------------------------------------------
void	KPlayer::ApplyFactionData()
{
	PLAYER_APPLY_FACTION_DATA	sFaction;
	sFaction.ProtocolType = c2s_playerapplyfactiondata;
	if (g_pClient)
		g_pClient->SendPackToServer(&sFaction, sizeof(PLAYER_APPLY_FACTION_DATA));
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：客户端发送聊天语句给服务器
//-------------------------------------------------------------------------
void	KPlayer::SendChat(KUiMsgParam *pMsg, char *lpszSentence)
{
	if (!lpszSentence || !pMsg || pMsg->nMsgLength <= 0)
		return;
	int nLength = pMsg->nMsgLength;
	if (nLength >= MAX_SENTENCE_LENGTH)
		nLength = MAX_SENTENCE_LENGTH - 1;
	
	if (pMsg->eGenre == MSG_G_CHAT)
	{
		Npc[m_nIndex].SetChatInfo(pMsg->szName, lpszSentence, nLength);
		
		m_cChat.SendSentence(pMsg, Npc[m_nIndex].m_szChatBuffer);
	}
	else if (pMsg->eGenre == MSG_G_CMD)	// not end
	{
	}
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：队长向服务器申请增加四项属性中某一项的点数(0=Strength 1=Dexterity 2=Vitality 3=Engergy)
//-------------------------------------------------------------------------
void	KPlayer::ApplyAddBaseAttribute(int nAttribute, int nNo)
{
	if (nAttribute < 0 || nAttribute > 3)
		return;
	if (nNo <= 0 || nNo >= 255)
		return;
	PLAYER_ADD_BASE_ATTRIBUTE_COMMAND	sAdd;
	sAdd.ProtocolType = c2s_playeraddbaseattribute;
	sAdd.m_btAttribute = nAttribute;
	sAdd.m_nAddNo = nNo;
	if (g_pClient)
		g_pClient->SendPackToServer(&sAdd, sizeof(PLAYER_ADD_BASE_ATTRIBUTE_COMMAND));
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：向服务器申请某个技能升级
//-------------------------------------------------------------------------
BOOL	KPlayer::ApplyAddSkillLevel(int nSkillID, int nAddPoint)
{
	if ( !Npc[m_nIndex].m_SkillList.FindSame(nSkillID) )
		return FALSE;
	if (m_nSkillPoint < nAddPoint || nAddPoint + Npc[m_nIndex].m_SkillList.GetLevel(nSkillID) > MAX_SKILLLEVEL)
		return FALSE;
	
	PLAYER_ADD_SKILL_POINT_COMMAND	sSkill;
	sSkill.ProtocolType = c2s_playerapplyaddskillpoint;
	sSkill.m_nSkillID = nSkillID;
	sSkill.m_nAddPoint = nAddPoint;
	
	if (g_pClient)
		g_pClient->SendPackToServer(&sSkill, sizeof(PLAYER_ADD_SKILL_POINT_COMMAND));
	
	return TRUE;
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：向服务器申请使用某个物品（鼠标右键点击该物品，只能用于吃药）
//-------------------------------------------------------------------------
BOOL	KPlayer::ApplyUseItem(int nItemID, ItemPos SrcPos)
{
	if (this->CheckTrading())
		return FALSE;
	int nRet = m_ItemList.UseItem(nItemID);
	if (nRet == 0)
		return FALSE;
	
	if (nRet == REQUEST_EQUIP_ITEM)
	{
	}
	else if (nRet == REQUEST_EAT_MEDICINE)
	{
		PLAYER_EAT_ITEM_COMMAND	sEat;
		sEat.ProtocolType = c2s_playereatitem;
		sEat.m_nItemID = nItemID;
		sEat.m_btPlace = SrcPos.nPlace;
		sEat.m_btX = SrcPos.nX;
		sEat.m_btY = SrcPos.nY;
		if (g_pClient)
			g_pClient->SendPackToServer(&sEat, sizeof(PLAYER_EAT_ITEM_COMMAND));
	}
	
	return TRUE;
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：客户端鼠标点击obj检起某个物品，向服务器发消息
//-------------------------------------------------------------------------
void	KPlayer::PickUpObj(int nObjIndex)
{
	if (this->CheckTrading())
		return;
	if (nObjIndex <= 0)
		return;
	if (Object[nObjIndex].m_nKind != Obj_Kind_Item && Object[nObjIndex].m_nKind != Obj_Kind_Money)
		return;
	
	PLAYER_PICKUP_ITEM_COMMAND	sPickUp;
	if (Object[nObjIndex].m_nKind == Obj_Kind_Money)
	{
		sPickUp.ProtocolType = c2s_playerpickupitem;
		sPickUp.m_nObjID = Object[nObjIndex].m_nID;
		sPickUp.m_btPosType = 0;
		sPickUp.m_btPosX = 0;
		sPickUp.m_btPosY = 0;
	}
	else
	{
		ItemPos	sItemPos;
		if ( FALSE == m_ItemList.SearchPosition(Object[nObjIndex].m_nItemWidth, Object[nObjIndex].m_nItemHeight, &sItemPos) )
		{
			KSystemMessage	sMsg;
			
			sMsg.byConfirmType = SMCT_NONE;
			sMsg.eType = SMT_NORMAL;
			sMsg.byParamSize = 0;
			sMsg.byPriority = 0;
			
			strcpy(sMsg.szMessage, MSG_SHOP_NO_ROOM);
			CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&sMsg, 0);
			return;
		}
		sPickUp.ProtocolType = c2s_playerpickupitem;
		sPickUp.m_nObjID = Object[nObjIndex].m_nID;
		sPickUp.m_btPosType = sItemPos.nPlace;
		sPickUp.m_btPosX = sItemPos.nX;
		sPickUp.m_btPosY = sItemPos.nY;
	}
	
	if (g_pClient)
		g_pClient->SendPackToServer(&sPickUp, sizeof(PLAYER_PICKUP_ITEM_COMMAND));
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：客户端鼠标点击obj，向服务器发消息
//-------------------------------------------------------------------------
void	KPlayer::ObjMouseClick(int nObjIndex)
{
	if (this->CheckTrading())
		return;
	if (nObjIndex <= 0)
		return;
	if (Object[nObjIndex].m_nKind != Obj_Kind_Box && Object[nObjIndex].m_nKind != Obj_Kind_Prop)
		return;
	SendObjMouseClick(Object[nObjIndex].m_nID, SubWorld[0].m_Region[Object[nObjIndex].m_nRegionIdx].m_RegionID);
}
#endif

#ifndef _SERVER
// DownPos 是面板上的物品的当前坐标，UpPos 必须是手上物品放到面板上的坐标
void	KPlayer::MoveItem(ItemPos DownPos, ItemPos UpPos)
{
	if (this->CheckTrading() && DownPos.nPlace == pos_traderoom)
	{
		if (this->m_cTrade.m_nTradeLock)
			return;
		
		// 任务物品的限制
		int	nHandIdx = m_ItemList.Hand();
		if (nHandIdx && Item[nHandIdx].GetGenre() == item_task)
		{
			KSystemMessage	sMsg;
			sprintf(sMsg.szMessage, MSG_TRADE_TASK_ITEM);
			sMsg.eType = SMT_NORMAL;
			sMsg.byConfirmType = SMCT_NONE;
			sMsg.byPriority = 0;
			sMsg.byParamSize = 0;
			CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&sMsg, 0);
			return;
		}
	}
	
	if (!CheckTrading() && DownPos.nPlace == pos_immediacy)
	{
		int nHandIdx = m_ItemList.Hand();
		if (nHandIdx)
		{
			if (m_ItemList.m_Room[room_immediacy].CheckSameDetailType(Item[nHandIdx].GetGenre(), Item[nHandIdx].GetDetailType()))
			{
				KSystemMessage	sMsg;
				sMsg.eType = SMT_NORMAL;
				sMsg.byConfirmType = SMCT_NONE;
				sMsg.byPriority = 0;
				sMsg.byParamSize = 0;
				sprintf(sMsg.szMessage, MSG_ITEM_SAME_DETAIL_IN_IMMEDIATE);
				CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&sMsg, 0);
				return;
			}
		}
	}
	
	SendClientCmdMoveItem(&DownPos, &UpPos);
}
#endif

#ifndef _SERVER
int	KPlayer::ThrowAwayItem()
{
	if (this->CheckTrading())
		return 0;
	if ( !m_ItemList.Hand() )
		return 0;
	
	PLAYER_THROW_AWAY_ITEM_COMMAND	sThrow;
	
	sThrow.ProtocolType = c2s_playerthrowawayitem;
	
	if (g_pClient)
		g_pClient->SendPackToServer(&sThrow, sizeof(PLAYER_THROW_AWAY_ITEM_COMMAND));
	
	return 1;
}
#endif

#ifndef _SERVER
void	KPlayer::ChatAddFriend(int nPlayerIdx)
{
	CHAT_ADD_FRIEND_COMMAND	sAdd;
	sAdd.ProtocolType = c2s_chataddfriend;
	sAdd.m_nTargetPlayerIdx = nPlayerIdx;
	if (g_pClient)
		g_pClient->SendPackToServer(&sAdd, sizeof(CHAT_ADD_FRIEND_COMMAND));
}
#endif

#ifndef _SERVER
void	KPlayer::ChatRefuseFriend(int nPlayerIdx)
{
	CHAT_REFUSE_FRIEND_COMMAND	sRefuse;
	sRefuse.ProtocolType = c2s_chatrefusefriend;
	sRefuse.m_nTargetPlayerIdx = nPlayerIdx;
	if (g_pClient)
		g_pClient->SendPackToServer(&sRefuse, sizeof(CHAT_REFUSE_FRIEND_COMMAND));
}
#endif

#ifndef _SERVER
void	KPlayer::TradeApplyOpen(char *lpszSentence, int nLength)
{
	if (this->CheckTrading())
		return;
	if (!lpszSentence)
		nLength = 0;
	TRADE_APPLY_OPEN_COMMAND	sOpen;
	sOpen.ProtocolType = c2s_tradeapplystateopen;
	if (nLength >= MAX_SENTENCE_LENGTH)
		nLength = MAX_SENTENCE_LENGTH - 1;
	sOpen.m_wLength = sizeof(TRADE_APPLY_OPEN_COMMAND) - 1 - sizeof(sOpen.m_szSentence) + nLength;
	memset(m_cMenuState.m_szSentence, 0, sizeof(m_cMenuState.m_szSentence));
	if (lpszSentence)
		memcpy(m_cMenuState.m_szSentence, lpszSentence, nLength);
	memset(sOpen.m_szSentence, 0, sizeof(sOpen.m_szSentence));
	memcpy(sOpen.m_szSentence, m_cMenuState.m_szSentence, nLength);
	if (g_pClient)
		g_pClient->SendPackToServer(&sOpen, sOpen.m_wLength + 1);
}
#endif

#ifndef _SERVER
void	KPlayer::TradeApplyClose()
{
	TRADE_APPLY_CLOSE_COMMAND	sApply;
	sApply.ProtocolType = c2s_tradeapplystateclose;
	if (g_pClient)
		g_pClient->SendPackToServer(&sApply, sizeof(TRADE_APPLY_CLOSE_COMMAND));
}
#endif

#ifndef _SERVER
void	KPlayer::TradeApplyStart(int nNpcIdx)
{
	if (nNpcIdx < 0 || nNpcIdx >= MAX_NPC)
		return;
	TRADE_APPLY_START_COMMAND	sStart;
	sStart.ProtocolType = c2s_tradeapplystart;
	sStart.m_dwID = Npc[nNpcIdx].m_dwID;
	if (g_pClient)
		g_pClient->SendPackToServer(&sStart, sizeof(TRADE_APPLY_START_COMMAND));
	
	KSystemMessage	sMsg;
	sprintf(sMsg.szMessage, MSG_TRADE_SEND_APPLY, Npc[nNpcIdx].Name);
	sMsg.eType = SMT_NORMAL;
	sMsg.byConfirmType = SMCT_NONE;
	sMsg.byPriority = 0;
	sMsg.byParamSize = 0;
	CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&sMsg, 0);
}
#endif

#ifndef _SERVER
BOOL	KPlayer::TradeMoveMoney(int nMoney)
{
	if (!CheckTrading())
		return FALSE;
	if (this->m_cTrade.m_nTradeLock)
		return FALSE;
	// 钱数量错误
	if (nMoney < 0 || nMoney > m_ItemList.GetEquipmentMoney())
		return FALSE;
	
	TRADE_MOVE_MONEY_COMMAND	sMoney;
	
	sMoney.ProtocolType = c2s_trademovemoney;
	sMoney.m_nMoney = nMoney;
	if (g_pClient)
		g_pClient->SendPackToServer(&sMoney, sizeof(TRADE_MOVE_MONEY_COMMAND));
	
	return TRUE;
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：交易确定或取消
//	if nDecision == 0 推出交易  if nDecision == 1 确定交易  if nDecision == 2 取消交易确定
//-------------------------------------------------------------------------
void	KPlayer::TradeDecision(int nDecision)
{
	if ( !CheckTrading() )
		return;
	TRADE_DECISION_COMMAND	sDecision;
	sDecision.ProtocolType = c2s_tradedecision;
	if (nDecision == 1)
	{
		sDecision.m_btDecision = 1;
	}
	else if (nDecision == 0)
	{
		sDecision.m_btDecision = 0;
	}
	else if (nDecision == 2)
	{
		sDecision.m_btDecision = 4;
	}
	if (g_pClient)
		g_pClient->SendPackToServer(&sDecision, sizeof(TRADE_DECISION_COMMAND));
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：交易锁定或取消锁定
//-------------------------------------------------------------------------
void	KPlayer::TradeApplyLock(int nLockOrNot)
{
	if ( !CheckTrading() )
		return;
	TRADE_DECISION_COMMAND	sDecision;
	sDecision.ProtocolType = c2s_tradedecision;
	if (nLockOrNot)
	{
		sDecision.m_btDecision = 2;
	}
	else
	{
		sDecision.m_btDecision = 3;
	}
	if (g_pClient)
		g_pClient->SendPackToServer(&sDecision, sizeof(TRADE_DECISION_COMMAND));
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：收到服务器通知有人申请加入队伍
//-------------------------------------------------------------------------
void	KPlayer::s2cApplyAddTeam(BYTE* pProtocol)
{
	// 状态检查 (还需要检查 npc 的队伍开放状态 not end)
	if ( !m_cTeam.m_nFlag || m_cTeam.m_nFigure != TEAM_CAPTAIN)
	{
		ApplySelfTeamInfo();
		return;
	}
	
	// 寻找 npc
	PLAYER_APPLY_ADD_TEAM	*pAddTeam = (PLAYER_APPLY_ADD_TEAM*)pProtocol;
	int nNpcNo = NpcSet.SearchID(pAddTeam->m_dwTarNpcID);
	if (nNpcNo == 0)
		return;
	
	int i, nFreeListNo;
	// 如果已经存在，更新
	for (i = 0; i < MAX_TEAM_APPLY_LIST; i++)
	{
		if (m_cTeam.m_sApplyList[i].m_dwNpcID == pAddTeam->m_dwTarNpcID)
		{
			m_cTeam.m_sApplyList[i].m_nLevel = Npc[nNpcNo].m_Level;
			m_cTeam.m_sApplyList[i].m_dwTimer = MAX_APPLY_TEAM_TIME;
			strcpy(m_cTeam.m_sApplyList[i].m_szName, Npc[nNpcNo].Name);
			m_cTeam.UpdateInterface();
			return;
		}
	}
	// 寻找申请人list空位
	for (i = 0; i < MAX_TEAM_APPLY_LIST; i++)
	{
		if (m_cTeam.m_sApplyList[i].m_dwNpcID == 0)
		{
			nFreeListNo = i;
			break;
		}
	}
	if (i >= MAX_TEAM_APPLY_LIST)	// 没找到申请人空位
		return;
	
	m_cTeam.m_sApplyList[nFreeListNo].m_dwNpcID = pAddTeam->m_dwTarNpcID;
	m_cTeam.m_sApplyList[nFreeListNo].m_nLevel = Npc[nNpcNo].m_Level;
	m_cTeam.m_sApplyList[nFreeListNo].m_dwTimer = MAX_APPLY_TEAM_TIME;
	strcpy(m_cTeam.m_sApplyList[nFreeListNo].m_szName, Npc[nNpcNo].Name);
	
	m_cTeam.UpdateInterface();
	
	KSystemMessage	sMsg;
	sprintf(sMsg.szMessage, MSG_TEAM_APPLY_ADD, Npc[nNpcNo].Name);
	sMsg.eType = SMT_TEAM;
	sMsg.byConfirmType = SMCT_UI_TEAM_APPLY;
	sMsg.byPriority = 3;
	sMsg.byParamSize = sizeof(KUiPlayerItem);

	KUiPlayerItem	player;
	strcpy(player.Name, Npc[nNpcNo].Name);
	player.nIndex = 0;
	player.uId = pAddTeam->m_dwTarNpcID;
	CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&sMsg, (int)&player);
	
	return;
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：加入门派
//-------------------------------------------------------------------------
BOOL	KPlayer::AddFaction(char *lpszFactionName)
{
	if ( !m_cFaction.AddFaction(Npc[m_nIndex].m_Series, lpszFactionName) )
		return FALSE;
	
	// 改变阵营
	Npc[m_nIndex].SetCamp(m_cFaction.GetGurFactionCamp());
	
	// 给客户端发消息
	SendFactionData();
	
	return TRUE;
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：加入门派
//-------------------------------------------------------------------------
BOOL	KPlayer::AddFaction(int nFactionID)
{
	if ( !m_cFaction.AddFaction(Npc[m_nIndex].m_Series, nFactionID) )
		return FALSE;
	
	// 改变阵营
	Npc[m_nIndex].SetCamp(m_cFaction.GetGurFactionCamp());
	
	// 给客户端发消息
	SendFactionData();
	
	return TRUE;
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：离开门派
//-------------------------------------------------------------------------
BOOL	KPlayer::LeaveCurFaction()
{
	m_cFaction.LeaveFaction();
	
	// 改变阵营
	Npc[m_nIndex].SetCamp(camp_free);
	
	// 给客户端发消息
	PLAYER_LEAVE_FACTION	sLeave;
	sLeave.ProtocolType = s2c_playerleavefaction;
	g_pServer->PackDataToClient(m_nNetConnectIdx, (BYTE*)&sLeave, sizeof(PLAYER_LEAVE_FACTION));
	
	return TRUE;
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：开放当前门派某个等级的技能
//-------------------------------------------------------------------------
BOOL	KPlayer::CurFactionOpenSkill(int nLevel)
{
	if ( !m_cFaction.OpenCurSkillLevel(nLevel, &Npc[m_nIndex].m_SkillList) )
		return FALSE;
	
	PLAYER_FACTION_SKILL_LEVEL	sLevel;
	sLevel.ProtocolType = s2c_playerfactionskilllevel;
	sLevel.m_btCurFactionID = m_cFaction.m_nCurFaction;
	sLevel.m_btLevel = nLevel;
	g_pServer->PackDataToClient(m_nNetConnectIdx, (BYTE*)&sLevel, sizeof(PLAYER_FACTION_SKILL_LEVEL));
	
	return TRUE;
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：清空任务临时变量
//-------------------------------------------------------------------------
void	KPlayer::TaskClearTempVal()
{
	this->m_cTask.ClearTempVar();
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：得到任务完成情况
//-------------------------------------------------------------------------
int		KPlayer::TaskGetSaveVal(int nNo)
{
	return this->m_cTask.GetSaveVal(nNo);
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：设定任务完成情况
//-------------------------------------------------------------------------
void	KPlayer::TaskSetSaveVal(int nNo, BOOL bFlag)
{
	this->m_cTask.SetSaveVal(nNo, bFlag);
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：得到任务临时过程控制变量值
//-------------------------------------------------------------------------
int		KPlayer::TaskGetClearVal(int nNo)
{
	return this->m_cTask.GetClearVal(nNo);
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：设定任务临时过程控制变量值
//-------------------------------------------------------------------------
void	KPlayer::TaskSetClearVal(int nNo, int nVal)
{
	this->m_cTask.SetClearVal(nNo, nVal);
}
#endif


#ifndef _SERVER
void	KPlayer::SetDefaultImmedSkill()
{
	//获取玩家左右键技能为默认物理技能
	int nDetailType = Player[CLIENT_PLAYER_INDEX].m_ItemList.GetWeaponType();
	int nParticularType = Player[CLIENT_PLAYER_INDEX].m_ItemList.GetWeaponParticular();
		
	//近身武器
	if (nDetailType == 0)
	{
		Player[CLIENT_PLAYER_INDEX].SetLeftSkill(g_nMeleeWeaponSkill[nParticularType]);
		Player[CLIENT_PLAYER_INDEX].SetRightSkill(g_nMeleeWeaponSkill[nParticularType]);
	}//远程武器
	else if (nDetailType == 1)
	{
		Player[CLIENT_PLAYER_INDEX].SetLeftSkill(g_nRangeWeaponSkill[nParticularType]);
		Player[CLIENT_PLAYER_INDEX].SetRightSkill(g_nRangeWeaponSkill[nParticularType]);
	}//空手
	else if (nDetailType == -1)
	{
		Player[CLIENT_PLAYER_INDEX].SetLeftSkill(g_nHandSkill);
		Player[CLIENT_PLAYER_INDEX].SetRightSkill(g_nHandSkill);
	}
}

void	KPlayer::SetLeftSkill(int nSkillID)
{
	if (Npc[Player[CLIENT_PLAYER_INDEX].m_nIndex].m_SkillList.GetCurrentLevel(nSkillID) <= 0) return;
	m_nLeftSkillID = nSkillID;
	
	KUiGameObject Info;
	Info.uGenre = CGOG_SKILL_SHORTCUT;
	Info.uId = m_nLeftSkillID;
	CoreDataChanged(GDCNI_PLAYER_IMMED_ITEMSKILL, (unsigned int)&Info, -1);
}

void	KPlayer::SetRightSkill(int nSkillID)
{
	if (Npc[Player[CLIENT_PLAYER_INDEX].m_nIndex].m_SkillList.GetCurrentLevel(nSkillID) <= 0) return;
	m_nRightSkillID = nSkillID;
	// 检查是否是光环技能
	ISkill * pOrdinSkill = g_SkillManager.GetSkill(nSkillID, 1);
	if (!pOrdinSkill) 
        return;
	
	if (pOrdinSkill->IsAura())
	{
		Npc[m_nIndex].SetAuraSkill(nSkillID);
	}
	else
	{
		Npc[m_nIndex].SetAuraSkill(0);
	}
	
	KUiGameObject Info;
	Info.uGenre = CGOG_SKILL_SHORTCUT;
	Info.uId = m_nRightSkillID;
	CoreDataChanged(GDCNI_PLAYER_IMMED_ITEMSKILL, (unsigned int)&Info, -2);
}

void KPlayer::UpdateWeaponSkill()
{
	if (m_nLeftSkillID > 0)
	{
		ISkill * pISkill = g_SkillManager.GetSkill(m_nLeftSkillID, 1);
		if (!pISkill) 
            return;
		
		if (pISkill->IsPhysical())
		{
			SetLeftSkill(Npc[m_nIndex].GetCurActiveWeaponSkill());
		}
		
	}
	if (m_nRightSkillID > 0)
	{
		ISkill * pISkill = (KSkill *) g_SkillManager.GetSkill(m_nRightSkillID, 1);
		if (!pISkill) 
            return;
		
		if (pISkill->IsPhysical())
		{
			SetRightSkill(Npc[m_nIndex].GetCurActiveWeaponSkill());
		}
	}
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：设定当前聊天频道
//-------------------------------------------------------------------------
void	KPlayer::SetChatCurChannel(int nChannelNo)
{
	m_cChat.SetCurChannel(nChannelNo);
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------
//	功能：邀请加入队伍
//-------------------------------------------------------------------------
void	KPlayer::TeamInviteAdd(DWORD dwNpcID)
{
	m_cTeam.InviteAdd(dwNpcID);
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端发来的聊天语句
//-------------------------------------------------------------------------
void	KPlayer::ServerSendChat(BYTE* pProtocol)
{
	m_cChat.ServerSendChat(m_nPlayerIndex, pProtocol);
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端要求增加基本属性点(0=Strength 1=Dexterity 2=Vitality 3=Engergy)
//-------------------------------------------------------------------------
void	KPlayer::AddBaseAttribute(BYTE* pProtocol)
{
	PLAYER_ADD_BASE_ATTRIBUTE_COMMAND	*pAdd = (PLAYER_ADD_BASE_ATTRIBUTE_COMMAND*)pProtocol;
	switch (pAdd->m_btAttribute)
	{
	case ATTRIBUTE_STRENGTH:
		AddBaseStrength(pAdd->m_nAddNo);
		break;
	case ATTRIBUTE_DEXTERITY:
		AddBaseDexterity(pAdd->m_nAddNo);
		break;
	case ATTRIBUTE_VITALITY:
		AddBaseVitality(pAdd->m_nAddNo);
		break;
	case ATTRIBUTE_ENGERGY:
		AddBaseEngergy(pAdd->m_nAddNo);
		break;
	}
}
#endif

#define MAX_ORDINSKILL_LEVEL_ALWAYS  20//不包括其它情况对技能等级的变动之外的，一般最大技能等级
#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端要求增加某个技能的点数
//-------------------------------------------------------------------------
void KPlayer::AddSkillPoint(BYTE* pProtocol)
{
	// 当前客户端技能依靠技能书和熟练度升级，不能使用旧版加点协议绕过条件。
	char szMessage[] = "请使用对应技能书学习技能，通过打怪提高熟练度。";
	KPlayerChat::SendSystemInfo(1, m_nPlayerIndex, "技能", szMessage, strlen(szMessage));
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：服务器端拣物品
//-------------------------------------------------------------------------
BOOL	KPlayer::ServerPickUpItem(BYTE* pProtocol, BOOL bPet)
{
	const GAME_PICKUP_COMMAND *pPickUp = (const GAME_PICKUP_COMMAND*)pProtocol;
	if (m_nIndex <= 0 || m_nIndex >= MAX_NPC ||
		Npc[m_nIndex].m_RegionIndex < 0 || Npc[m_nIndex].m_bExchangeServer ||
		Npc[m_nIndex].m_Doing == do_death || Npc[m_nIndex].m_Doing == do_revive ||
		CheckTrading() || !m_bFinishLoading || m_bExchangeServer ||
		(bPet && !IsPetFunctionActive(0)) || !IsBagItemPlace(pPickUp->Place))
		return FALSE;
	
	int		nObjIndex, nNpcX, nNpcY, nObjX, nObjY;
	nObjIndex = ObjSet.FindID(pPickUp->ObjectId);
	if (nObjIndex == 0)
		return FALSE;
	
	if (Object[nObjIndex].m_nBelong != -1)
	{
		BOOL bTask = FALSE;
		if (Object[nObjIndex].m_nKind == Obj_Kind_Item)
		{
			int nItem = Object[nObjIndex].m_nItemDataID;
			if (nItem <= 0 || nItem >= MAX_ITEM)
				return FALSE;
			bTask = Item[nItem].GetGenre() == item_task;
		}
		if (!m_cTeam.m_nFlag)
		{
			if (Object[nObjIndex].m_nBelong != m_nPlayerIndex)
				return FALSE;
		}
		else if (m_cTeam.m_nID < 0 || m_cTeam.m_nID >= MAX_TEAM ||
			!g_Team[m_cTeam.m_nID].CanPickUp(m_nPlayerIndex, Object[nObjIndex].m_nBelong, bTask))
			return FALSE;
	}
	// 判断距离
	if (Object[nObjIndex].m_nSubWorldID != Npc[m_nIndex].m_SubWorldIndex)
		return FALSE;
	SubWorld[Object[nObjIndex].m_nSubWorldID].Map2Mps(
		Object[nObjIndex].m_nRegionIdx,
		Object[nObjIndex].m_nMapX,
		Object[nObjIndex].m_nMapY,
		Object[nObjIndex].m_nOffX,
		Object[nObjIndex].m_nOffY,
		&nObjX,
		&nObjY);
	SubWorld[Npc[m_nIndex].m_SubWorldIndex].Map2Mps(
		Npc[m_nIndex].m_RegionIndex,
		Npc[m_nIndex].m_MapX,
		Npc[m_nIndex].m_MapY,
		Npc[m_nIndex].m_OffX,
		Npc[m_nIndex].m_OffY,
		&nNpcX,
		&nNpcY);
	if ((__int64)(nNpcX - nObjX) * (nNpcX - nObjX) +
		(__int64)(nNpcY - nObjY) * (nNpcY - nObjY) > PLAYER_PICKUP_SERVER_DISTANCE)
	{
		return FALSE;
	}
	
	switch (Object[nObjIndex].m_nKind)
	{
	case Obj_Kind_Item:				// 掉在地上的装备
		{
			if (Object[nObjIndex].m_nItemDataID <= 0 || Object[nObjIndex].m_nItemDataID >= MAX_ITEM)
				return FALSE;
			int nItem = Object[nObjIndex].m_nItemDataID;
			if (bPet && !CanPetPickItem(nItem))
				return FALSE;
			DWORD dwItem = Item[nItem].GetID();
			char szName[80];
			g_StrCpyLen(szName, Item[nItem].GetName(), sizeof(szName));
			const char* pszColor = "";
			if (Item[nItem].GetGenre() == item_equip)
			{
				pszColor = "<c=wh>";
				for (int i = 0; i < 6; i++)
				{
					if (Item[nItem].m_aryMagicAttrib[i].nAttribType > 0)
						pszColor = "<c=bl>";
				}
			}
			BOOL bSold = CanPetSellItem(nItem);
			if (bSold)
			{
				// 清理只处理本次拾取的白、蓝装备；原装备进入现有商店回购栏。
				__int64 nPrice = max(1, Item[nItem].GetPrice() / BUY_SELL_SCALE);
				nPrice *= Item[nItem].GetStackCount();
				if (nPrice > 0x7FFFFFFF || !m_ItemList.SellPickupItem(nItem, (int)nPrice))
					return FALSE;
				g_DebugLog("[Pet] sale: player=%d item=%lu money=%d name=%s",
					m_nPlayerIndex, dwItem, (int)nPrice, szName);
			}
			else if (!m_ItemList.AddPickupItem(nItem, pPickUp->X, pPickUp->Y, pPickUp->Place))
				return FALSE;
			if (bPet || bSold)
				SendPetItemNotice(szName, pszColor, FALSE);
			if (bSold)
			{
				SendPetItemNotice(szName, pszColor, TRUE);
				m_ItemList.SendMoneySync();
			}
			if (bPet && CallPetFunction("PetPickupLogging") == 1)
				g_DebugLog("[Pet] pickup: player=%d item=%lu sold=%d name=%s",
					m_nPlayerIndex, dwItem, bSold, szName);
			m_ulLastSaveTime = 0;
			// 去掉Object[nObjIndex]与道具的关联。避免ItemSet的Remove被Object的Remove调用
			Object[nObjIndex].m_nItemDataID = 0;
			Object[nObjIndex].m_nItemWidth = 0;
			Object[nObjIndex].m_nItemHeight = 0;
			Object[nObjIndex].Remove(FALSE);
			
		}
		break;
	case Obj_Kind_Money:			// 掉在地上的钱
		if (Object[nObjIndex].m_nMoneyNum <= 0 ||
			(__int64)m_ItemList.GetEquipmentMoney() + Object[nObjIndex].m_nMoneyNum > 0x7FFFFFFF ||
			!Earn(Object[nObjIndex].m_nMoneyNum))
			return FALSE;
		Object[nObjIndex].SyncRemove(TRUE);
		if (Object[nObjIndex].m_nRegionIdx >= 0)
			SubWorld[Object[nObjIndex].m_nSubWorldID].m_Region[Object[nObjIndex].m_nRegionIdx].RemoveObj(nObjIndex);
		ObjSet.Remove(nObjIndex);
		break;
	default:
		return FALSE;
	}
	
	return TRUE;
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端要求使用某个物品(鼠标右键点击)
//-------------------------------------------------------------------------
static void TraceItemUse(KPlayer& Role, const char* pszStage, int nItem,
	const GAME_USE_ITEM_COMMAND* pCommand = NULL)
{
	KNpc* pOwner = Role.m_nIndex > 0 && Role.m_nIndex < MAX_NPC ? &Npc[Role.m_nIndex] : NULL;
	KItem* pItem = nItem > 0 && nItem < MAX_ITEM ? &Item[nItem] : NULL;
	printf("[ItemUse] role=%s player=%d stage=%s request=%d,%d,%d,%lu,%d item=%d,%lu,%d,%d,%d,%d loaded=%d exchange=%d doing=%d life=%d world=%d region=%d trade=%d\n",
		Role.m_PlayerName, Role.GetPlayerIndex(), pszStage,
		pCommand ? pCommand->Place : -1, pCommand ? pCommand->X : -1,
		pCommand ? pCommand->Y : -1, pCommand ? pCommand->ItemId : 0,
		pCommand ? pCommand->UseMode : -1, nItem, pItem ? pItem->GetID() : 0,
		pItem ? pItem->GetGenre() : -1, pItem ? pItem->GetDetailType() : -1,
		pItem ? pItem->GetParticular() : -1, pItem ? pItem->GetLevel() : -1,
		Role.m_bFinishLoading, Role.m_bExchangeServer, pOwner ? pOwner->m_Doing : -1,
		pOwner ? pOwner->m_CurrentLife : -1, pOwner ? pOwner->m_SubWorldIndex : -1,
		pOwner ? pOwner->m_RegionIndex : -1, Role.CheckTrading());
	fflush(stdout);
}

void	KPlayer::EatItem(BYTE* pProtocol)
{
	const GAME_USE_ITEM_COMMAND *pEat = (const GAME_USE_ITEM_COMMAND*)pProtocol;
	TraceItemUse(*this, "request", 0, pEat);
	
	if ((pEat->UseMode != 1 && pEat->UseMode != 2) ||
		(!IsBagItemPlace(pEat->Place) && pEat->Place != pos_immediacy) ||
		Npc[m_nIndex].m_Doing == do_death || Npc[m_nIndex].m_Doing == do_revive || CheckTrading())
		return;
	int nRoom = IsBagItemPlace(pEat->Place) ? KItemList::InventoryRoomFromPlace(pEat->Place) : room_immediacy;
	if (IsBagItemPlace(pEat->Place) && !IsInventoryPosition(pEat->Place, pEat->X, pEat->Y, 1, 1)) return;
	int nItem = m_ItemList.m_Room[nRoom].FindItem(pEat->X, pEat->Y);
	if (nItem <= 0 || nItem >= MAX_ITEM)
		return;
	// Manual and automatic use share scripts; automatic script items require original shortcut permission.
	TraceItemUse(*this, "resolved", nItem, pEat);
	if (Item[nItem].IsExpired())
	{
		TraceItemUse(*this, "expired", nItem, pEat);
		PLAYER_SCRIPTACTION_SYNC Info = {};
		Info.m_bUIId = UI_MSGINFO;
		Info.m_bParam2 = 1;
		Info.m_nOperateType = SCRIPTACTION_UISHOW;
		g_StrCpyLen(Info.m_pContent, "该道具已过期，无法使用。", sizeof(Info.m_pContent));
		Info.m_nBufferLen = strlen(Info.m_pContent);
		DoScriptAction(&Info);
		return;
	}
	if (pEat->UseMode == 2 && Item[nItem].GetGenre() != item_medicine)
	{
		const KBASICPROP_NORMALITEM* pTemplate = ItemGen.GetNormalItemTemplate(Item[nItem].GetGenre(),
			Item[nItem].GetDetailType(), Item[nItem].GetParticular(),
			Item[nItem].GetLevel(), Item[nItem].GetItemParam()->nVersion);
		if (Item[nItem].GetGenre() != item_magicorscript || !pTemplate || !pTemplate->m_bCanPlaceInImmediacy)
		{
			TraceItemUse(*this, "automatic_use_not_allowed", nItem, pEat);
			return;
		}
	}
	if (Item[nItem].GetGenre() == item_skillbook)
	{
		UseSkillBook(nItem);
		return;
	}
	if (Item[nItem].GetGenre() == item_townportal)
	{
		UseScriptItem(nItem);
		return;
	}
	if (Item[nItem].GetGenre() == item_magicorscript)
	{
		UseScriptItem(nItem);
		return;
	}
	if (Item[nItem].GetGenre() != item_medicine)
		return;
	// item_id是客户端使用函数的原始标识，不作为服务器数组下标。
	if (m_ItemList.EatMecidine(pEat->Place, pEat->X, pEat->Y))
		SendCurNormalSyncData();
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端要求使用某个物品(鼠标右键点击)
//-------------------------------------------------------------------------
//void	KPlayer::UseItem(BYTE* pProtocol)
//{
//	PLAYER_USE_ITEM_COMMAND	*pItem = (PLAYER_USE_ITEM_COMMAND*)pProtocol;
//}
#endif

#ifdef _SERVER
void	KPlayer::ServerMoveItem(BYTE* pProtocol)
{
	PLAYER_MOVE_ITEM_COMMAND	*pMove = (PLAYER_MOVE_ITEM_COMMAND*)pProtocol;
	ItemPos		DownPos, UpPos;
	
	DownPos.nPlace = pMove->m_btDownPos;
	DownPos.nX = pMove->m_btDownX;
	DownPos.nY = pMove->m_btDownY;
	UpPos.nPlace = pMove->m_btUpPos;
	UpPos.nX = pMove->m_btUpX;
	UpPos.nY = pMove->m_btUpY;
	
	//EXCHANGE_ITEM_RESPONE	eir;
	//eir.ProtocolType = s2c_exchangerespone;
	
	if (this->CheckTrading() && DownPos.nPlace == pos_traderoom)
	{
		if (this->m_cTrade.m_nTradeLock)
			return;
	}
	
	m_ItemList.ExchangeItem(&DownPos, &UpPos);
	
	BYTE	byFinished = s2c_itemexchangefinish;
	if (g_pServer)
		g_pServer->PackDataToClient(m_nNetConnectIdx, &byFinished, sizeof(BYTE));
}
#endif

#ifdef _SERVER
void	KPlayer::ServerThrowAwayItem(BYTE* pProtocol)
{
	if (CheckTrading()) return;
	PLAYER_THROW_AWAY_ITEM_COMMAND	*pThrow = (PLAYER_THROW_AWAY_ITEM_COMMAND*)pProtocol;
	KMapPos		sMapPos;
	
	if ( !this->m_ItemList.Hand() )
		return;
	
	int nItemIdx = m_ItemList.m_Hand;
	if (Item[nItemIdx].IsBound())
		return;
	GetAboutPos(&sMapPos);
	if (m_ItemList.Remove(nItemIdx))
	{
		int		nObj;
		KObjItemInfo	sInfo;
		sInfo.m_nItemID = nItemIdx;
		sInfo.m_nItemWidth = Item[nItemIdx].GetWidth();
		sInfo.m_nItemHeight = Item[nItemIdx].GetHeight();
		sInfo.m_nMoneyNum = 0;
		strcpy(sInfo.m_szName, Item[nItemIdx].m_CommonAttrib.szItemName);
		sInfo.m_nColorID = 0;
		sInfo.m_nMovieFlag = 1;
		sInfo.m_nSoundFlag = 1;
		
		nObj = ObjSet.Add(Item[nItemIdx].GetObjIdx(), sMapPos, sInfo);
		if (nObj >= 0)
		{
			if (Item[nItemIdx].GetGenre() == item_task)
			{
				Object[nObj].SetEntireBelong(this->m_nPlayerIndex);
			}
			else
			{
				Object[nObj].SetItemBelong(-1);
			}
		}
	}
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端消息设定聊天订阅频道
//-------------------------------------------------------------------------
void	KPlayer::ChatSetTakeChannel(BYTE* pProtocol)
{
	CHAT_SET_CHANNEL_COMMAND	*pChannel = (CHAT_SET_CHANNEL_COMMAND*)pProtocol;
	this->m_cChat.SetTakeChannel(pChannel->m_dwTakeChannel);
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端请求转发聊天添加好友信息
//-------------------------------------------------------------------------
void	KPlayer::ChatTransmitApplyAddFriend(BYTE* pProtocol)
{
	CHAT_APPLY_ADD_FRIEND_COMMAND	*pAdd = (CHAT_APPLY_ADD_FRIEND_COMMAND*)pProtocol;
	int	nPlayerIdx = FindAroundPlayer(pAdd->m_dwTargetNpcID);
	if (nPlayerIdx < 0)
		return;
	
	m_cChat.m_nAddFriendList[m_cChat.m_nListPos++] = nPlayerIdx;
	m_cChat.m_nListPos %= CHAT_APPLY_ADD_FRIEND_LIST;
	
	CHAT_APPLY_ADD_FRIEND_SYNC	sAdd;
	sAdd.ProtocolType = s2c_chatapplyaddfriend;
	sAdd.m_nSrcPlayerIdx = m_nPlayerIndex;
	strcpy(sAdd.m_szSourceName, Npc[m_nIndex].Name);
	memset(sAdd.m_szInfo, 0, sizeof(sAdd.m_szInfo));
	memcpy(sAdd.m_szInfo, pAdd->m_szInfo, pAdd->m_wLength + 1 + sizeof(pAdd->m_szInfo) - sizeof(CHAT_APPLY_ADD_FRIEND_COMMAND));
	g_pServer->PackDataToClient(Player[nPlayerIdx].m_nNetConnectIdx, (BYTE*)&sAdd, sizeof(CHAT_APPLY_ADD_FRIEND_SYNC));
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端消息添加聊天好友
//-------------------------------------------------------------------------
BOOL	KPlayer::ChatAddFriend(BYTE* pProtocol)
{
	CHAT_ADD_FRIEND_COMMAND	*pAdd = (CHAT_ADD_FRIEND_COMMAND*)pProtocol;
	
	if (pAdd->m_nTargetPlayerIdx < 0 || pAdd->m_nTargetPlayerIdx >= MAX_PLAYER)
		goto AddFalse;
	if ( !Player[pAdd->m_nTargetPlayerIdx].m_nIndex )
		goto AddFalse;
	int		i;
	for (i = 0; i < CHAT_APPLY_ADD_FRIEND_LIST; i++)
	{
		if (m_nPlayerIndex == Player[pAdd->m_nTargetPlayerIdx].m_cChat.m_nAddFriendList[i])
			break;
	}
	if (i >= CHAT_APPLY_ADD_FRIEND_LIST)
		goto AddFalse;
	
	m_cChat.AddFriendData(m_nPlayerIndex, pAdd->m_nTargetPlayerIdx);
	Player[pAdd->m_nTargetPlayerIdx].m_cChat.AddFriendData(pAdd->m_nTargetPlayerIdx, m_nPlayerIndex);
	
	return TRUE;
	
AddFalse:
	CHAT_ADD_FRIEND_FAIL_SYNC	sFail;
	sFail.ProtocolType = s2c_chataddfriendfail;
	sFail.m_nTargetPlayerIdx = pAdd->m_nTargetPlayerIdx;
	g_pServer->PackDataToClient(m_nNetConnectIdx, (BYTE*)&sFail, sizeof(CHAT_ADD_FRIEND_FAIL_SYNC));
	
	return FALSE;
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端消息拒绝添加聊天好友
//-------------------------------------------------------------------------
void	KPlayer::ChatRefuseFriend(BYTE* pProtocol)
{
	CHAT_REFUSE_FRIEND_COMMAND	*pRefuse = (CHAT_REFUSE_FRIEND_COMMAND*)pProtocol;
	
	if (pRefuse->m_nTargetPlayerIdx < 0 || pRefuse->m_nTargetPlayerIdx >= MAX_PLAYER)
		return;
	if (Player[pRefuse->m_nTargetPlayerIdx].m_nIndex == 0)
		return;
	for (int i = 0; i < CHAT_APPLY_ADD_FRIEND_LIST; i++)
	{
		if (m_nPlayerIndex == Player[pRefuse->m_nTargetPlayerIdx].m_cChat.m_nAddFriendList[i])
		{
			CHAT_REFUSE_FRIEND_SYNC	sRefuse;
			sRefuse.ProtocolType = s2c_chatrefusefriend;
			g_StrCpy(sRefuse.m_szName, Npc[m_nIndex].Name);
			sRefuse.m_wLength = sizeof(CHAT_REFUSE_FRIEND_SYNC) - 1 - sizeof(sRefuse.m_szName) + strlen(sRefuse.m_szName);
			
			g_pServer->PackDataToClient(Player[pRefuse->m_nTargetPlayerIdx].m_nNetConnectIdx, (BYTE*)&sRefuse, sRefuse.m_wLength + 1);
			return;
		}
	}
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：玩家登录时收到客户端请求重新发送所有聊天好友数据（带名字）
//-------------------------------------------------------------------------
void	KPlayer::ChatResendAllFriend(BYTE* pProtocol)
{
	if ( m_cChat.m_nSyncState != 1)
		return;
	m_cChat.m_nSyncState = 2;
	m_cChat.m_pStateSendPos = (CChatFriend*)m_cChat.m_cFriendTeam[0].m_cEveryOne.GetHead();
	if ( !m_cChat.m_pStateSendPos )
		m_cChat.m_nSyncState = 0;
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：玩家登录时收到客户端请求发送某个聊天好友数据（带名字）
//-------------------------------------------------------------------------
void	KPlayer::ChatSendOneFriendData(BYTE* pProtocol)
{
	CHAT_APPLY_SEND_ONE_FRIEND_NAME_COMMAND	*pApply = (CHAT_APPLY_SEND_ONE_FRIEND_NAME_COMMAND*)pProtocol;
	
	m_cChat.ResendOneFriendData(pApply->m_dwID, m_nPlayerIndex);
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端申请删除某个聊天好友
//-------------------------------------------------------------------------
void	KPlayer::ChatDeleteFriend(BYTE* pProtocol)
{
	CHAT_DELETE_FRIEND_COMMAND	*pDelete = (CHAT_DELETE_FRIEND_COMMAND*)pProtocol;
	
	m_cChat.DeleteFriend(pDelete->m_dwID, m_dwID);
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端申请再次删除某个聊天好友
//-------------------------------------------------------------------------
void	KPlayer::ChatRedeleteFriend(BYTE* pProtocol)
{
	CHAT_REDELETE_FRIEND_COMMAND	*pDelete = (CHAT_REDELETE_FRIEND_COMMAND*)pProtocol;
	
	this->m_cChat.RedeleteFriend(pDelete->m_dwID, m_nPlayerIndex);
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端申请进入待交易状态
//-------------------------------------------------------------------------
void	KPlayer::TradeApplyOpen(BYTE* pProtocol)
{
	if ( CheckTrading() )
		return;
	TRADE_APPLY_OPEN_COMMAND	*pApply = (TRADE_APPLY_OPEN_COMMAND*)pProtocol;
	char	szSentence[MAX_SENTENCE_LENGTH];
	int		nLength = pApply->m_wLength - (sizeof(TRADE_APPLY_OPEN_COMMAND) - 1 - sizeof(pApply->m_szSentence));
	if (nLength < 0) return;
	if (nLength >= MAX_SENTENCE_LENGTH)
		nLength = MAX_SENTENCE_LENGTH - 1;
	memset(szSentence, 0, sizeof(szSentence));
	memcpy(szSentence, pApply->m_szSentence, nLength);
	
	switch (m_cMenuState.m_nState)
	{
	case PLAYER_MENU_STATE_NORMAL:
	case PLAYER_MENU_STATE_TRADEOPEN:
		m_cMenuState.SetState(m_nPlayerIndex, PLAYER_MENU_STATE_TRADEOPEN, szSentence, nLength);
		break;
	case PLAYER_MENU_STATE_TEAMOPEN:
		if (m_cTeam.m_nFlag && m_cTeam.m_nID >= 0)
			g_Team[m_cTeam.m_nID].SetTeamClose();
		m_cMenuState.SetState(m_nPlayerIndex, PLAYER_MENU_STATE_TRADEOPEN, szSentence, nLength);
		break;
	}
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端申请取消待交易状态
//-------------------------------------------------------------------------
void	KPlayer::TradeApplyClose(BYTE* pProtocol)
{
	if (CheckTrading()) { TRADE_DECISION_COMMAND Cancel = {c2s_tradedecision, 0}; TradeDecision((BYTE*)&Cancel); return; }
	m_cTrade.Release();
	m_cMenuState.SetState(m_nPlayerIndex, PLAYER_MENU_STATE_NORMAL);
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：收到客户端申请开始交易
//-------------------------------------------------------------------------
void KPlayer::SendTradeNotice(const char* text)
{
	PLAYER_SCRIPTACTION_SYNC Info = {};
	Info.m_bUIId = UI_MSGINFO; Info.m_bParam2 = 1;
	g_StrCpyLen(Info.m_pContent, text, sizeof(Info.m_pContent));
	Info.m_nBufferLen = strlen(Info.m_pContent);
	DoScriptAction(&Info);
}

BOOL KPlayer::CanTradeWith(int target)
{
	if (target <= 0 || target >= MAX_PLAYER || target == m_nPlayerIndex) return FALSE;
	if (CheckTrading() && (m_cTrade.m_nTradeDest != target || !Player[target].CheckTrading() ||
		Player[target].m_cTrade.m_nTradeDest != m_nPlayerIndex)) return FALSE;
	KPlayer* Roles[2] = {this, &Player[target]};
	for (int i = 0; i < 2; i++)
	{
		KPlayer& Role = *Roles[i];
		if (!Role.m_dwID || !Role.m_bFinishLoading || Role.m_nNetConnectIdx < 0 ||
			Role.m_bIsQuiting || Role.m_bExchangeServer || Role.m_nIndex <= 0 || Role.m_nIndex >= MAX_NPC)
			return FALSE;
		KNpc& N = Npc[Role.m_nIndex];
		if (N.m_CurrentLife <= 0 || N.m_Doing == do_death || N.m_Doing == do_revive ||
			N.m_bExchangeServer || N.m_SubWorldIndex < 0 || N.m_SubWorldIndex >= MAX_SUBWORLD ||
			N.m_RegionIndex < 0 || N.m_RegionIndex >= SubWorld[N.m_SubWorldIndex].m_nTotalRegion)
			return FALSE;
	}
	return Npc[m_nIndex].m_SubWorldIndex == Npc[Player[target].m_nIndex].m_SubWorldIndex &&
		FindAroundPlayer(Npc[Player[target].m_nIndex].m_dwID) == target;
}

void KPlayer::TradeApplyStart(BYTE* pProtocol)
{
	if (!pProtocol || CheckTrading() || !CanChangeInventory() || m_uMustSave != SAVE_IDLE) return;
	TRADE_APPLY_START_COMMAND* pStart = (TRADE_APPLY_START_COMMAND*)pProtocol;
	int target = FindAroundPlayer(pStart->m_dwID);
	if (!CanTradeWith(target) || Player[target].CheckTrading() || Player[target].m_uMustSave != SAVE_IDLE || m_ItemList.Hand() ||
		Player[target].m_ItemList.Hand())
	{
		SendTradeNotice("对方暂时无法交易，请收好鼠标上的物品后重试。");
		return;
	}
	m_cTrade.m_nApplyIdx = target;
	m_cTrade.m_dwApplyID = pStart->m_dwID;
	m_cTrade.m_dwApplyTime = GetTickCount();
	TRADE_APPLY_START_SYNC Invite = {};
	Invite.ProtocolType = s2c_tradeapplystart;
	Invite.m_nDestIdx = m_nPlayerIndex;
	Invite.m_dwNpcId = Npc[m_nIndex].m_dwID;
	g_pServer->PackDataToClient(Player[target].m_nNetConnectIdx, &Invite, sizeof(Invite));
	g_DebugLog("[Trade] Invite player=%d target=%d", m_nPlayerIndex, target);
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：
//-------------------------------------------------------------------------
void	KPlayer::TradeMoveMoney(BYTE* pProtocol)
{
	if (!pProtocol || !CanTradeWith(m_cTrade.m_nTradeDest) ||
		!Player[m_cTrade.m_nTradeDest].CheckTrading() ||
		Player[m_cTrade.m_nTradeDest].m_cTrade.m_nTradeDest != m_nPlayerIndex) return;
	if ( !CheckTrading() )
		return;
	if (this->m_cTrade.m_nTradeLock)
		return;
	
	int		nMoney;
	TRADE_MOVE_MONEY_COMMAND	*pMoney = (TRADE_MOVE_MONEY_COMMAND*)pProtocol;
	if (pMoney->m_nMoney < 0 || pMoney->m_nMoney > m_ItemList.GetEquipmentMoney())
		nMoney = 0;
	else
		nMoney = pMoney->m_nMoney;
	m_cTrade.m_nTradeState = 0;
	Player[m_cTrade.m_nTradeDest].m_cTrade.m_nTradeState = 0;
	m_ItemList.TradeMoveMoney(nMoney);
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：执行或取消交易
//-------------------------------------------------------------------------
void KPlayer::TradeDecision(BYTE* pProtocol)
{
	if (!pProtocol || !CheckTrading()) return;
	BYTE decision = ((TRADE_DECISION_COMMAND*)pProtocol)->m_btDecision;
	int target = m_cTrade.m_nTradeDest;
	BOOL peer = target > 0 && target < MAX_PLAYER && target != m_nPlayerIndex &&
		Player[target].CheckTrading() && Player[target].m_cTrade.m_nTradeDest == m_nPlayerIndex;
	if (!peer || !CanTradeWith(target)) decision = 0;
	if (decision == 0)
	{
		int roles[2] = {m_nPlayerIndex, peer ? target : 0};
		for (int n = 0; n < 2; n++)
		{
			if (!roles[n]) continue;
			KPlayer& Role = Player[roles[n]];
			Role.m_ItemList.RecoverTrade();
			Role.m_ItemList.ClearRoom(room_trade);
			Role.m_ItemList.ClearRoom(room_trade1);
			Role.m_cTrade.Release();
			TRADE_DECISION_SYNC Done = {s2c_tradedecision, 0};
			g_pServer->PackDataToClient(Role.m_nNetConnectIdx, &Done, sizeof(Done));
			Role.m_cMenuState.RestoreBackupState(roles[n]);
			Role.m_ItemList.SyncTradeInventory();
		}
		g_DebugLog("[Trade] Cancel player=%d target=%d peer=%d", m_nPlayerIndex, target, peer);
		return;
	}
	KPlayer& Other = Player[target];
	if (decision == 2)
	{
		if (m_ItemList.Hand())
		{
			SendTradeNotice("请先将鼠标上的物品放回背包，再锁定交易。");
			SyncTradeState(); return;
		}
		if (!m_cTrade.m_nTradeLock)
		{
			m_cTrade.m_nTradeLock = 1;
			m_cTrade.m_nTradeState = Other.m_cTrade.m_nTradeState = 0;
		}
	}
	else if (decision == 3)
	{
		m_cTrade.m_nTradeLock = Other.m_cTrade.m_nTradeLock = 0;
		m_cTrade.m_nTradeState = Other.m_cTrade.m_nTradeState = 0;
	}
	else if (decision == 4)
		m_cTrade.m_nTradeState = 0;
	else if (decision == 1)
	{
		if (!m_cTrade.m_nTradeLock || !Other.m_cTrade.m_nTradeLock)
		{
			SyncTradeState(); return;
		}
		m_cTrade.m_nTradeState = 1;
		if (Other.m_cTrade.m_nTradeState)
		{
			// Keep identifiers for removal after 88 closes the client's trade UI.
			std::vector<int> Offered[2];
			KPlayer* Roles[2] = {this, &Other};
			for (int side = 0; side < 2; side++)
				for (PlayerItem* Entry = Roles[side]->m_ItemList.GetFirstItem(); Entry;
					Entry = Roles[side]->m_ItemList.GetNextItem())
					if (Entry->nIdx > 0 && Entry->nPlace == pos_traderoom) Offered[side].push_back(Entry->nIdx);
			int money[2] = {m_ItemList.GetMoney(room_trade), Other.m_ItemList.GetMoney(room_trade)};
			if (!m_ItemList.CommitTrade(Other.m_ItemList))
			{
				m_cTrade.m_nTradeState = Other.m_cTrade.m_nTradeState = 0;
				m_cTrade.m_nTradeLock = Other.m_cTrade.m_nTradeLock = 0;
				SendTradeNotice("交易未完成，请检查双方背包空间、物品及随身银两。");
				Other.SendTradeNotice("交易未完成，请检查双方背包空间、物品及随身银两。");
				SyncTradeState(); return;
			}
			for (int side = 0; side < 2; side++)
			{
				KPlayer& Role = *Roles[side];
				TRADE_DECISION_SYNC Done = {s2c_tradedecision, 1};
				g_pServer->PackDataToClient(Role.m_nNetConnectIdx, &Done, sizeof(Done));
				Role.m_cTrade.Release();
				Role.m_cMenuState.SetState(Role.m_nPlayerIndex, PLAYER_MENU_STATE_NORMAL);
				for (size_t n = 0; n < Offered[side].size(); n++)
				{
					ITEM_REMOVE_SYNC Remove = {s2c_removeitem, Item[Offered[side][n]].GetID()};
					g_pServer->PackDataToClient(Role.m_nNetConnectIdx, &Remove, sizeof(Remove));
				}
				Role.m_ItemList.SyncTradeInventory();
				Role.m_ulLastSaveTime = g_SubWorldSet.GetGameTime();
				Role.m_uMustSave = SAVE_REQUEST;
			}
			g_DebugLog("[Trade] Complete player=%d target=%d items=%d,%d money=%d,%d", m_nPlayerIndex,
				target, (int)Offered[0].size(), (int)Offered[1].size(), money[0], money[1]);
			return;
		}
	}
	SyncTradeState();
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：执行或取消交易
//-------------------------------------------------------------------------
void	KPlayer::c2sTradeReplyStart(BYTE* pProtocol)
{
	if (this->CheckTrading())
		return;
	if (!pProtocol)
		return;
	TRADE_REPLY_START_COMMAND *pReply = (TRADE_REPLY_START_COMMAND*)pProtocol;
	
	int		nPlayerIdx = pReply->m_nDestIdx;
	if (nPlayerIdx <= 0 || nPlayerIdx >= MAX_PLAYER)
		return;
	if (Player[nPlayerIdx].m_nIndex <= 0)
		return;
	if (Player[nPlayerIdx].m_cTrade.m_nApplyIdx != m_nPlayerIndex ||
		Player[nPlayerIdx].m_cTrade.m_dwApplyID != Npc[m_nIndex].m_dwID ||
		GetTickCount() - Player[nPlayerIdx].m_cTrade.m_dwApplyTime > 30000 ||
		!CanTradeWith(nPlayerIdx) || Player[nPlayerIdx].CheckTrading() ||
		m_uMustSave != SAVE_IDLE || Player[nPlayerIdx].m_uMustSave != SAVE_IDLE)
		return;
	Player[nPlayerIdx].m_cTrade.m_nApplyIdx = -1;
	
	// 拒绝
	if (pReply->m_bDecision == 0)
	{
		SHOW_MSG_SYNC	sMsg;
		sMsg.ProtocolType = s2c_msgshow;
		sMsg.m_wMsgID = enumMSG_ID_TRADE_REFUSE_APPLY;
		sMsg.m_wLength = sizeof(SHOW_MSG_SYNC) - 1;
		sMsg.m_lpBuf = (LPVOID)Npc[m_nIndex].m_dwID;
		g_pServer->PackDataToClient(Player[nPlayerIdx].m_nNetConnectIdx, &sMsg, sMsg.m_wLength + 1);
		sMsg.m_lpBuf = 0;
		return;
	}
	
	if (m_ItemList.Hand() || Player[nPlayerIdx].m_ItemList.Hand())
		return;
	
	// 如果处于队伍开放状态，关闭之
	if (Player[nPlayerIdx].m_cMenuState.m_nState == PLAYER_MENU_STATE_TEAMOPEN)
	{
		PLAYER_TEAM_OPEN_CLOSE	sClose;
		sClose.m_btOpenClose = 0;
		Player[nPlayerIdx].SetTeamState((BYTE*)&sClose);
	}
	// 打坐的话，要站起来
	if (Npc[m_nIndex].m_Doing == do_sit)
	{
		Npc[m_nIndex].SendCommand(do_stand);
	}
	if (Npc[Player[nPlayerIdx].m_nIndex].m_Doing == do_sit)
	{
		Npc[Player[nPlayerIdx].m_nIndex].SendCommand(do_stand);
	}
	
	CloseStoreBox(); Player[nPlayerIdx].CloseStoreBox();
	m_BuyInfo.Clear(); Player[nPlayerIdx].m_BuyInfo.Clear();
	m_bWaitingPlayerFeedBack = Player[nPlayerIdx].m_bWaitingPlayerFeedBack = false;
	ClearUseItemContext(); Player[nPlayerIdx].ClearUseItemContext();
	// 服务器的处理：改变状态，备份数据
	this->m_ItemList.StartTrade();
	this->m_cTrade.Release();
	this->m_cTrade.StartTrade(nPlayerIdx);
	this->m_cMenuState.SetState(m_nPlayerIndex, PLAYER_MENU_STATE_TRADING, NULL, 0, Npc[Player[nPlayerIdx].m_nIndex].m_dwID);
	
	Player[nPlayerIdx].m_ItemList.StartTrade();
	Player[nPlayerIdx].m_cTrade.Release();
	Player[nPlayerIdx].m_cTrade.StartTrade(m_nPlayerIndex);
	Player[nPlayerIdx].m_cMenuState.SetState(nPlayerIdx, PLAYER_MENU_STATE_TRADING, NULL, 0, Npc[m_nIndex].m_dwID);
}
#endif

//-------------------------------------------------------------------------
//	功能：给交易双方的客户端发送交易状态信息
//-------------------------------------------------------------------------
#ifdef _SERVER
void	KPlayer::SyncTradeState()
{
	if ( !CheckTrading() )
		return;
	
	int target = m_cTrade.m_nTradeDest;
	if (target <= 0 || target >= MAX_PLAYER || !Player[target].CheckTrading() ||
		Player[target].m_cTrade.m_nTradeDest != m_nPlayerIndex) return;
	TRADE_MONEY_SYNC Money = {s2c_trademoneysync, Player[target].m_ItemList.GetMoney(room_trade)};
	g_pServer->PackDataToClient(m_nNetConnectIdx, &Money, sizeof(Money));
	Money.m_nMoney = m_ItemList.GetMoney(room_trade);
	g_pServer->PackDataToClient(Player[target].m_nNetConnectIdx, &Money, sizeof(Money));
	TRADE_STATE_SYNC	sSync = {};
	sSync.ProtocolType = s2c_tradepressoksync;
	sSync.m_btSelfLock = this->m_cTrade.m_nTradeLock;
	sSync.m_btDestLock = Player[m_cTrade.m_nTradeDest].m_cTrade.m_nTradeLock;
	sSync.m_btSelfOk = m_cTrade.m_nTradeState;
	sSync.m_btDestOk = Player[m_cTrade.m_nTradeDest].m_cTrade.m_nTradeState;
	g_pServer->PackDataToClient(m_nNetConnectIdx, (BYTE*)&sSync, sizeof(TRADE_STATE_SYNC));
	
	sSync.m_btSelfLock = Player[m_cTrade.m_nTradeDest].m_cTrade.m_nTradeLock;
	sSync.m_btDestLock = m_cTrade.m_nTradeLock;
	sSync.m_btSelfOk = Player[m_cTrade.m_nTradeDest].m_cTrade.m_nTradeState;
	sSync.m_btDestOk = m_cTrade.m_nTradeState;
	g_pServer->PackDataToClient(Player[m_cTrade.m_nTradeDest].m_nNetConnectIdx, (BYTE*)&sSync, sizeof(TRADE_STATE_SYNC));
}
#endif

//-------------------------------------------------------------------------
//	功能：发送自己装备在身上的装备信息给别人看
//-------------------------------------------------------------------------
#ifdef _SERVER
void KPlayer::SendEquipItemInfo(int nTargetPlayer)
{
	if (!g_pServer || m_nIndex <= 0 || m_nIndex >= MAX_NPC ||
		nTargetPlayer <= 0 || nTargetPlayer >= MAX_PLAYER || Player[nTargetPlayer].m_nIndex <= 0 ||
		Player[nTargetPlayer].m_nNetConnectIdx < 0)
		return;

	GAME_VIEW_EQUIP_SYNC Sync = {};
	Sync.ProtocolType = s2c_viewequip;
	Sync.NpcID = Npc[m_nIndex].m_dwID;
	Sync.Portrait = m_btPortrait;
	Sync.PlayerSeries = (BYTE)Npc[m_nIndex].m_Series;
	Sync.Sex = (BYTE)Npc[m_nIndex].m_nSex;
	g_StrCpyLen(Sync.PlayerName, m_PlayerName, sizeof(Sync.PlayerName));
	for (int nPart = 0; nPart < itempart_num; nPart++)
	{
		int nSlot = KItemList::EquipmentPartToClientSlot(nPart);
		int nItem = m_ItemList.m_EquipItem[nPart];
		if (nSlot < 0 || nSlot >= 13 || nItem <= 0 || nItem >= MAX_ITEM || !Item[nItem].GetID())
			continue;
		KItem& Source = Item[nItem];
		GAME_VIEW_EQUIP_RECORD& Target = Sync.Equipment[nSlot];
		Target.ID = Source.GetID();
		Target.Genre = (BYTE)Source.GetGenre();
		Target.Detail = (WORD)Source.GetDetailType();
		Target.Particular = (WORD)Source.GetParticular();
		// A0 uses the template classification to choose fixed versus random attributes.
		// The owning client's newer item generator reads this value from the template.
		const KBASICPROP_EQUIPMENT* pTemplate = Source.GetGenre() == item_equip ?
			ItemGen.GetEquipmentTemplate(Source.GetDetailType(), Source.GetParticular(),
				Source.GetLevel(), Source.m_GeneratorParam.nVersion) : NULL;
		Target.Series = (BYTE)(pTemplate ? pTemplate->m_nSeries : Source.GetSeries());
		Target.Level = (BYTE)Source.GetLevel();
		// Bit 0 selects random basic ranges in the A0 client generator.
		Target.GenerationFlags = (BYTE)((Source.m_btGenerationFlags & ~1) |
			(Source.m_GeneratorParam.nLuck ? 1 : 0));
		Target.Version = Source.m_GeneratorParam.nVersion;
		Target.RandomSeed = Source.m_GeneratorParam.uRandomSeed;
		Target.UpgradeData = Source.m_dwUpgradeData;
		Target.GrowthSpiritData = Source.GetGrowthSpiritData();
		Target.StateFlags = Source.m_btStateFlags;
		Target.ValidityStartTime = Source.GetValidityStartTime();
		Target.BindingMode = Source.m_btBindingMode;
		for (int i = 0; i < 6; i++)
			Target.MagicLevels[i] = (BYTE)Source.m_GeneratorParam.nGeneratorLevel[i];
		for (int i = 0; i < 4; i++)
		{
			const KItemSocket* pSocket = Source.GetSocket(i);
			Target.Sockets[i].GemID = pSocket->GemID;
			Target.Sockets[i].TypeID = pSocket->TypeID;
			Target.GemSeeds[i] = pSocket->Seed;
		}
	}
	Sync.Pet.PetType = m_Pet.Type;
	if (IsPetPromote())
	{
		const PLAYER_IMMORTAL_PET_DATA& State = m_Pet.Immortal;
		Sync.Pet.Enabled = 1;
		Sync.Pet.Talent = State.Talent;
		Sync.Pet.Rebirth = (BYTE)State.Rebirth;
		Sync.Pet.Strength = (WORD)State.Strength;
		Sync.Pet.Dexterity = (WORD)State.Dexterity;
		Sync.Pet.Constitution = (WORD)State.Constitution;
		Sync.Pet.Intellect = (WORD)State.Intellect;
	}
	g_pServer->PackDataToClient(Player[nTargetPlayer].m_nNetConnectIdx, &Sync, sizeof(Sync));
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：主角与传送门的相关的函数
//-------------------------------------------------------------------------
void KPlayer::UseTownPortal()
{
	if (m_nPlayerIndex <= 0)
		return;
	if (m_nIndex <= 0)
		return;
	if (Npc[m_nIndex].m_SubWorldIndex < 0)
		return;
	
	if (!Npc[m_nIndex].m_FightMode)
	{
		return;
	}
	
	m_sPortalPos.m_nSubWorldId = SubWorld[Npc[m_nIndex].m_SubWorldIndex].m_SubWorldID;
	Npc[m_nIndex].GetMpsPos(&m_sPortalPos.m_nMpsX, &m_sPortalPos.m_nMpsY);
	m_sPortalPos.m_nTime = TOWN_PORTAL_TIME;
	
	Npc[m_nIndex].ChangeWorld(m_sDeathRevivalPos.m_nSubWorldID, m_sDeathRevivalPos.m_nMpsX, m_sDeathRevivalPos.m_nMpsY);
	Npc[m_nIndex].SetFightMode(0);
}

void KPlayer::BackToTownPortal()
{
	if (m_nPlayerIndex <= 0)
		return;
	if (m_nIndex <= 0)
		return;
	if (m_sPortalPos.m_nTime <= 0)
		return;
	
	Npc[m_nIndex].ChangeWorld(m_sPortalPos.m_nSubWorldId, m_sPortalPos.m_nMpsX, m_sPortalPos.m_nMpsY);
	m_sPortalPos.m_nSubWorldId = 0;
	m_sPortalPos.m_nTime = 0;
	m_sPortalPos.m_nMpsX = 0;
	m_sPortalPos.m_nMpsY = 0;
	Npc[m_nIndex].SetFightMode(TRUE);
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------
//	功能：主角死后重生
//-------------------------------------------------------------------------
void KPlayer::SendReviveDialog()
{
	if (!g_pServer || m_nIndex <= 0 || m_nIndex >= MAX_NPC || m_nNetConnectIdx < 0)
		return;
	KNpc& Owner = ::Npc[m_nIndex];
	if (!Owner.IsPlayer() || Owner.GetPlayerIdx() != m_nPlayerIndex || Owner.m_CurrentLife > 0 ||
		(Owner.m_Doing != do_death && Owner.m_Doing != do_revive))
		return;
	GAME_NPC_DEATH_DIALOG_SYNC Sync;
	memset(&Sync, 0, sizeof(Sync));
	Sync.ProtocolType = 0xF0;
	Sync.Length = sizeof(Sync) - 1;
	Sync.SubType = 0x0A;
	Sync.ID = Owner.m_dwID;
	g_pServer->PackDataToClient(m_nNetConnectIdx, &Sync, sizeof(Sync));
}

void KPlayer::Revive(int nType)
{
	if (m_nIndex <= 0 || m_nIndex >= MAX_NPC || m_bExchangeServer)
		return;
	KNpc& Npc = ::Npc[m_nIndex];
	if (!Npc.IsPlayer() || Npc.GetPlayerIdx() != m_nPlayerIndex || Npc.m_bExchangeServer ||
		Npc.m_SubWorldIndex < 0 || Npc.m_RegionIndex < 0 || Npc.m_CurrentLife > 0 ||
		(Npc.m_Doing != do_death && Npc.m_Doing != do_revive))
		return;
	if (nType != REMOTE_REVIVE_TYPE && nType != LOCAL_REVIVE_TYPE)
		return;
	if (!m_bFinishLoading)
	{
		printf("[Revive] Rejected unsafe state role=%s player=%d loaded=0 type=%d\n",
			m_PlayerName, m_nPlayerIndex, nType);
		SendReviveDialog();
		return;
	}

	int nSubWorldID = 0;
	int nMpsX = 0, nMpsY = 0;
	if (nType == REMOTE_REVIVE_TYPE)
	{
		GetDeathRevivalPos(&nSubWorldID, &nMpsX, &nMpsY);
		int nCurMapId = (Npc.m_SubWorldIndex >= 0 && Npc.m_SubWorldIndex < MAX_SUBWORLD) ?
			SubWorld[Npc.m_SubWorldIndex].m_SubWorldID : 0;
		int nActivityCity = 0;
		int nFallbackX = 0, nFallbackY = 0;
		switch (nCurMapId)
		{
		case 67: nActivityCity = 2; nFallbackX = 1650 * 32; nFallbackY = 3159 * 32; break;
		case 68: nActivityCity = 4; nFallbackX = 1548 * 32; nFallbackY = 3232 * 32; break;
		case 69: nActivityCity = 3; nFallbackX = 1709 * 32; nFallbackY = 3105 * 32; break;
		case 70: nActivityCity = 1; nFallbackX = 1510 * 32; nFallbackY = 3290 * 32; break;
		case 80:
		case 81:
		case 82:
		case 83: nActivityCity = 20; nFallbackX = 1448 * 32; nFallbackY = 3086 * 32; break;
		default: break;
		}
		if (nActivityCity > 0)
		{
			nSubWorldID = nActivityCity;
			POINT Pos = { nFallbackX, nFallbackY };
			g_SubWorldSet.GetRevivalPosFromId(nActivityCity, 1, &Pos);
			nMpsX = Pos.x;
			nMpsY = Pos.y;
		}
		int nWorld = g_SubWorldSet.SearchWorld(nSubWorldID);
		int nRegion = -1, nMapX, nMapY, nOffX, nOffY;
		if (nWorld >= 0 && nMpsX > 0 && nMpsY > 0)
			SubWorld[nWorld].Mps2Map(nMpsX, nMpsY, &nRegion, &nMapX, &nMapY, &nOffX, &nOffY);
		if (nRegion < 0)
		{
			g_DebugLog("[Revive] Invalid revival point: player=%d map=%d position=(%d,%d)",
				m_nPlayerIndex, nSubWorldID, nMpsX, nMpsY);
			SendReviveDialog();
			return;
		}
	}


	if (nType == LOCAL_REVIVE_TYPE)
	{
		if (CheckTrading())
		{
			SendReviveDialog();
			return;
		}
		// 优先背包，背包没有时再从本人仓库各页扣除一枚铜钱。
		int nCopper = 0;
		BOOL bStorage = FALSE;
		for (int nPass = 0; nPass < 2 && !nCopper; nPass++)
		{
			for (PlayerItem* pItem = m_ItemList.GetFirstItem(); pItem; pItem = m_ItemList.GetNextItem())
			{
				BOOL bPlace = nPass == 0 ? IsBagItemPlace(pItem->nPlace) :
					StoreBoxPageFromPlace(pItem->nPlace) >= 0;
				if (bPlace && Item[pItem->nIdx].GetGenre() == item_task &&
					Item[pItem->nIdx].GetDetailType() == 47 && Item[pItem->nIdx].GetStackCount() > 0)
				{
					nCopper = pItem->nIdx;
					bStorage = nPass != 0;
					break;
				}
			}
		}
		if (!nCopper || !m_ItemList.ConsumeItem(nCopper, 1, bStorage))
		{
			PLAYER_SCRIPTACTION_SYNC Info;
			memset(&Info, 0, sizeof(Info));
			Info.m_bUIId = UI_MSGINFO;
			Info.m_bParam2 = 1;
			g_StrCpyLen(Info.m_pContent, "铜钱不足，原地复活需要1个铜钱。", sizeof(Info.m_pContent));
			Info.m_nBufferLen = strlen(Info.m_pContent);
			DoScriptAction(&Info);
			g_DebugLog("[Revive] Insufficient copper: player=%d", m_nPlayerIndex);
			SendReviveDialog();
			return;
		}
		GAME_CURRENCY_NOTICE_SYNC Notice;
		memset(&Notice, 0, sizeof(Notice));
		Notice.ProtocolType = 0xCC;
		Notice.ChangeType = 0;
		Notice.Currency = 1;
		Notice.Amount = 1;
		g_pServer->PackDataToClient(m_nNetConnectIdx, &Notice, sizeof(Notice));
		printf("[Revive] Copper consumed role=%s player=%d storage=%d count=1\n",
			m_PlayerName, m_nPlayerIndex, bStorage);
	}

	static DWORD dwNextReviveToken = 0;
	GAME_NPC_REVIVE_SYNC Sync;
	memset(&Sync, 0, sizeof(Sync));
	Sync.ProtocolType = s2c_playerrevive;
	Sync.ID = Npc.m_dwID;
	Sync.Type = (BYTE)nType;
	if (++dwNextReviveToken == 0)
		++dwNextReviveToken;
	Sync.SyncToken = dwNextReviveToken;
	g_pServer->PackDataToClient(m_nNetConnectIdx, &Sync, sizeof(Sync));
	Npc.BroadCastRevive(nType);

	// The death animation may still be playing when the player confirms revival.
	// Clear death states before restoring maxima and before the destination snapshot.
	Npc.ExecuteRevive();
	Npc.m_SkillList.RefreshPlayerSkillLevels();
	Npc.m_CurrentLife = Npc.m_CurrentLifeMax;
	Npc.m_CurrentMana = Npc.m_CurrentManaMax;
	Npc.m_CurrentStamina = Npc.m_CurrentStaminaMax;
	int nFightWorld = nType == REMOTE_REVIVE_TYPE ?
		g_SubWorldSet.SearchWorld(nSubWorldID) : Npc.m_SubWorldIndex;
	Npc.SetFightMode(SubWorld[nFightWorld].ResolveFightState(nType == LOCAL_REVIVE_TYPE));
	m_nPeapleIdx = 0;
	m_nObjectIdx = 0;
	Npc.m_nPeopleIdx = 0;
	Npc.m_nObjectIdx = 0;
	int nSourceWorld = Npc.m_SubWorldIndex;
	if (nType == REMOTE_REVIVE_TYPE)
		Npc.ChangeWorld(nSubWorldID, nMpsX, nMpsY);
	if (Npc.m_SubWorldIndex == nSourceWorld)
		Npc.SendSyncData(m_nNetConnectIdx);
	Npc.SendCommand(do_revive);
	Npc.ProcCommand(0);
	Npc.GetMpsPos(&Npc.m_DesX, &Npc.m_DesY);
	SendCurNormalSyncData();
	g_DebugLog("[Revive] Restored player=%d type=%d map=%d position=(%d,%d) life=%d mana=%d",
		m_nPlayerIndex, nType, SubWorld[Npc.m_SubWorldIndex].m_SubWorldID,
		Npc.m_DesX, Npc.m_DesY, Npc.m_CurrentLife, Npc.m_CurrentMana);
}

void KPlayer::RestoreLiveData()
{
	Npc[m_nIndex].RestoreNpcBaseInfo();
}

BOOL KPlayer::Pay(int nMoney)
{
	if (nMoney < 0)
		return FALSE;
	
	return m_ItemList.CostMoney(nMoney);
}

BOOL KPlayer::PrePay(int nMoney)
{
	if (nMoney < 0)
		return FALSE;

	if (Pay(nMoney))
	{
		m_nPrePayMoney = nMoney;
		return TRUE;
	}
	else
	{
		return FALSE;
	}
}

BOOL KPlayer::Earn(int nMoney)
{
	if (nMoney < 0)
		return FALSE;
	return m_ItemList.AddMoney(room_equipment, nMoney);
}

//当服务器从数据库中获得玩家全部数据，并加载之后，使该玩家有效
void	KPlayer::LaunchPlayer()
{
	int nSubWorld = Npc[m_nIndex].m_SubWorldIndex;
	int nRegion = Npc[m_nIndex].m_RegionIndex;
	int nX = Npc[m_nIndex].m_MapX;
	int nY = Npc[m_nIndex].m_MapY;
	int nOffX = Npc[m_nIndex].m_OffX;
	int nOffY = Npc[m_nIndex].m_OffY;
	SubWorld[nSubWorld].AddPlayer(nRegion, m_nPlayerIndex);
	m_ulLastSaveTime = g_SubWorldSet.GetGameTime();
	if (SubWorld[nSubWorld].m_Region[nRegion].GetBarrierMin(nX, nY, nOffX, nOffY, FALSE) != Obstacle_NULL)
	{
		Npc[m_nIndex].ChangeWorld(m_sLoginRevivalPos.m_nSubWorldID, m_sLoginRevivalPos.m_nMpsX, m_sLoginRevivalPos.m_nMpsY);
	}
	this->ExecuteScript("\\script\\gmscript.lua","main");
	// Send the first UI state snapshot only after c2s_syncend.
	m_bClientSyncReady = TRUE;
	Npc[m_nIndex].m_SkillList.RefreshInstrumentActiveSkill(TRUE, TRUE);
	Npc[m_nIndex].SyncStateSkillEffects();
	SendPetSyncData(m_nNetConnectIdx, TRUE);
}
#endif


BOOL	KPlayer::ExecuteScript(char * ScriptFileName, char * szFunName, int nParam)
{
	if (!ScriptFileName || !ScriptFileName[0] || !szFunName  || !szFunName[0]) return FALSE;
	char szLower[MAX_PATH];
	g_StrCpyLen(szLower, ScriptFileName, sizeof(szLower));
	g_StrLower(szLower);
	DWORD dwScriptId = g_FileName2Id(szLower);
	if (!g_GetScript(dwScriptId))
		ReLoadScript(szLower);
	return ExecuteScript(dwScriptId, szFunName, nParam);	
}
#define MAX_TRYEXECUTESCRIPT_COUNT 5
// 在执行完整回调之前检查它引用的接口，避免先扣材料、随后才因缺失接口中断。
BOOL KPlayer::CheckNpcScriptFunction(DWORD dwScriptId, const char *pszFunction, BOOL bItemTransaction)
{
	char szMissing[128];
	if (g_CheckNpcScriptFunction(dwScriptId, pszFunction, szMissing, sizeof(szMissing), bItemTransaction))
		return TRUE;
	g_DebugLog("[NpcScript] Unsupported callback: player=%d script=%lu function=%s missing=%s",
		m_nPlayerIndex, dwScriptId, pszFunction, szMissing);
	m_bWaitingPlayerFeedBack = false;
	m_nAvailableAnswerNum = 0;
	Npc[m_nIndex].m_ActionScriptID = 0;
	PLAYER_SCRIPTACTION_SYNC Info;
	ZeroMemory(&Info, sizeof(Info));
	Info.m_bUIId = UI_MSGINFO;
	Info.m_bParam2 = 1;
	Info.m_nOperateType = SCRIPTACTION_UISHOW;
	g_StrCpyLen(Info.m_pContent, "该项功能尚未适配，请先体验其他对话。", sizeof(Info.m_pContent));
	Info.m_nBufferLen = strlen(Info.m_pContent);
	DoScriptAction(&Info);
	return FALSE;
}

BOOL	KPlayer::ExecuteScript(DWORD dwScriptId,  char * szFunName, int nParam)
{
	BOOL bInventoryScript = dwScriptId == g_FileName2Id("\\script\\背包仓库扩展.lua");
	if (bInventoryScript && !IsInventoryPurchaseContext())
		return FALSE;
	if ((bInventoryScript || m_dwUseItemScriptID == dwScriptId ||
		(m_nPeapleIdx > 0 && m_nPeapleIdx < MAX_NPC &&
		Npc[m_nPeapleIdx].m_SubWorldIndex >= 0 &&
		Npc[m_nPeapleIdx].m_Kind == kind_dialoger &&
		Npc[m_nPeapleIdx].m_ActionScriptID == dwScriptId)) &&
		!CheckNpcScriptFunction(dwScriptId, szFunName, m_dwUseItemScriptID == dwScriptId))
		return FALSE;
	// 所有NPC物品、现金与任务交换使用同一事务，异常时恢复本次变更。
	KNpcScriptTransaction Exchange((bInventoryScript || m_dwUseItemScriptID == dwScriptId ||
		(m_nPeapleIdx > 0 && m_nPeapleIdx < MAX_NPC &&
		Npc[m_nPeapleIdx].m_ActionScriptID == dwScriptId &&
		Npc[m_nPeapleIdx].m_SubWorldIndex >= 0 &&
		Npc[m_nPeapleIdx].m_Kind == kind_dialoger)) ? m_nPlayerIndex : 0);
/*	bool	bCanExecuteScript = true;

  //当前脚本未置空
  if (m_bWaitingPlayerFeedBack)
  {
		if (Npc[m_nIndex].m_ActionScriptID && (dwScriptId != Npc[m_nIndex].m_ActionScriptID))
		{
		m_btTryExecuteScriptTimes ++;
		if (m_btTryExecuteScriptTimes <= MAX_TRYEXECUTESCRIPT_COUNT)//最大尝试执行脚本的次数。如果超过后，就执行当前脚本，并放弃原来的脚本。
		{
		bCanExecuteScript = false;
		}
		else
		{
		m_btTryExecuteScriptTimes = 0;
		m_bWaitingPlayerFeedBack = false;
		Npc[m_nIndex].m_ActionScriptID = 0;
		}
		}
		}
		
		  if (!bCanExecuteScript) return FALSE;
	*/
	try
	{
		m_btTryExecuteScriptTimes = 0;
		bool bExecuteScriptMistake = true;
		KLuaScript * pScript = (KLuaScript* )g_GetScript(dwScriptId);
		if (pScript)
		{
			Npc[m_nIndex].m_ActionScriptID = dwScriptId;
			Lua_PushNumber(pScript->m_LuaState, m_nPlayerIndex);
			pScript->SetGlobalName(SCRIPT_PLAYERINDEX);
			
			Lua_PushNumber(pScript->m_LuaState, m_dwID);
			pScript->SetGlobalName(SCRIPT_PLAYERID);
			
			Lua_PushNumber(pScript->m_LuaState, Npc[m_nIndex].m_SubWorldIndex);
			pScript->SetGlobalName(SCRIPT_SUBWORLDINDEX);
			int nTopIndex = 0;
			
			pScript->SafeCallBegin(&nTopIndex);
			if (pScript->CallFunction(szFunName,0, "d", nParam)) 
			{
				bExecuteScriptMistake = false;
			}
			pScript->SafeCallEnd(nTopIndex);
		}
		
		if (bExecuteScriptMistake || (Exchange.IsActive() && Exchange.HasFailed()))
		{
			m_bWaitingPlayerFeedBack = false;
			m_btTryExecuteScriptTimes = 0;
			Npc[m_nIndex].m_ActionScriptID = 0;
			return FALSE;
		}
		
		Exchange.Commit();
		return TRUE;
	}
	catch(...)
	{
		printf("Exception Have Caught When Execute Script[%d]!!!!!", dwScriptId);
		m_bWaitingPlayerFeedBack = false;
		m_btTryExecuteScriptTimes = 0;
		Npc[m_nIndex].m_ActionScriptID = 0;
		return FALSE;
	}
	return TRUE;
}

BOOL	KPlayer::ExecuteScript(DWORD dwScriptId, char * szFunName, char *  szParams)
{
	BOOL bInventoryScript = dwScriptId == g_FileName2Id("\\script\\背包仓库扩展.lua");
	if (bInventoryScript && !IsInventoryPurchaseContext())
		return FALSE;
	if ((bInventoryScript || m_dwUseItemScriptID == dwScriptId ||
		(m_nPeapleIdx > 0 && m_nPeapleIdx < MAX_NPC &&
		Npc[m_nPeapleIdx].m_SubWorldIndex >= 0 &&
		Npc[m_nPeapleIdx].m_Kind == kind_dialoger &&
		Npc[m_nPeapleIdx].m_ActionScriptID == dwScriptId)) &&
		!CheckNpcScriptFunction(dwScriptId, szFunName, m_dwUseItemScriptID == dwScriptId))
		return FALSE;
	// 所有NPC物品、现金与任务交换使用同一事务，异常时恢复本次变更。
	KNpcScriptTransaction Exchange((bInventoryScript || m_dwUseItemScriptID == dwScriptId ||
		(m_nPeapleIdx > 0 && m_nPeapleIdx < MAX_NPC &&
		Npc[m_nPeapleIdx].m_ActionScriptID == dwScriptId &&
		Npc[m_nPeapleIdx].m_SubWorldIndex >= 0 &&
		Npc[m_nPeapleIdx].m_Kind == kind_dialoger)) ? m_nPlayerIndex : 0);
/*bool	bCanExecuteScript = true;

  //当前脚本未置空
  if (m_bWaitingPlayerFeedBack)
  {
		if (Npc[m_nIndex].m_ActionScriptID && (dwScriptId != Npc[m_nIndex].m_ActionScriptID))
		{
		m_btTryExecuteScriptTimes ++;
		if (m_btTryExecuteScriptTimes <= MAX_TRYEXECUTESCRIPT_COUNT)//最大尝试执行脚本的次数。如果超过后，就执行当前脚本，并放弃原来的脚本。
		{
		bCanExecuteScript = false;
		}
		else
		{
		m_btTryExecuteScriptTimes = 0;
		m_bWaitingPlayerFeedBack = false;
		Npc[m_nIndex].m_ActionScriptID = 0;
		}
		}
		}
		
		  bCanExecuteScript = true;//test
		  
			if (!bCanExecuteScript) return FALSE;
	*/
	
	try
	{
		m_btTryExecuteScriptTimes = 0;
		bool bExecuteScriptMistake = true;
		KLuaScript * pScript = (KLuaScript* )g_GetScript(dwScriptId);
		int nTopIndex = 0;
		
		if (pScript)
		{
			Npc[m_nIndex].m_ActionScriptID = dwScriptId;
			Lua_PushNumber(pScript->m_LuaState, m_nPlayerIndex);
			pScript->SetGlobalName(SCRIPT_PLAYERINDEX);
			
			Lua_PushNumber(pScript->m_LuaState, m_dwID);
			pScript->SetGlobalName(SCRIPT_PLAYERID);
			
			Lua_PushNumber(pScript->m_LuaState, Npc[m_nIndex].m_SubWorldIndex);
			pScript->SetGlobalName(SCRIPT_SUBWORLDINDEX);
			
			pScript->SafeCallBegin(&nTopIndex);
			
			if ( (!szParams) || !szParams[0]) 
			{
				if (pScript->CallFunction(szFunName, 0,""))
				{
					bExecuteScriptMistake = false;
				}
			}
			else
			{
				if (pScript->CallFunction(szFunName,0, "sd", szParams,0)) 
				{
					bExecuteScriptMistake = false;
				}
			}
			pScript->SafeCallEnd(nTopIndex);
		}
		
		if (bExecuteScriptMistake || (Exchange.IsActive() && Exchange.HasFailed()))
		{
			m_bWaitingPlayerFeedBack = false;
			m_btTryExecuteScriptTimes = 0;
			Npc[m_nIndex].m_ActionScriptID = 0;
			return FALSE;
		}
		Exchange.Commit();
		return TRUE;
	}
	catch(...)
	{
		printf("Exception Have Caught When Execute Script[%d]!!!!!", dwScriptId);
		m_bWaitingPlayerFeedBack = false;
		m_btTryExecuteScriptTimes = 0;
		Npc[m_nIndex].m_ActionScriptID = 0;
		return FALSE;
	}
	return TRUE;
}


BOOL	KPlayer::ExecuteScript(char * ScriptFileName, char * szFunName, char *  szParams)
{
	if (!ScriptFileName || !ScriptFileName[0] || !szFunName  || !szFunName[0]) return FALSE;
	char szLower[MAX_PATH];
	g_StrCpyLen(szLower, ScriptFileName, sizeof(szLower));
	g_StrLower(szLower);
	DWORD dwScriptId = g_FileName2Id(szLower);
	if (!g_GetScript(dwScriptId))
		ReLoadScript(szLower);
	return ExecuteScript(dwScriptId, szFunName, szParams);
}

BOOL	KPlayer::DoScript(char * ScriptCommand)
{
	if (NULL == ScriptCommand) return FALSE;
	KLuaScript *Script = new KLuaScript;
	Script->Init();
	Script->RegisterFunctions(GameScriptFuns, g_GetGameScriptFunNum());
	
	//GM Standand Script Functions 
	Script->Load("\\script\\gmscript.lua");
	
	
	Lua_PushNumber(Script->m_LuaState, m_nPlayerIndex);
	Script->SetGlobalName(SCRIPT_PLAYERINDEX);
	Lua_PushNumber(Script->m_LuaState, m_dwID);
	Script->SetGlobalName(SCRIPT_PLAYERID);
	
	Lua_PushNumber(Script->m_LuaState, Npc[m_nIndex].m_SubWorldIndex);
	Script->SetGlobalName(SCRIPT_SUBWORLDINDEX);
	
	if (Script->LoadBuffer((PBYTE)ScriptCommand, strlen(ScriptCommand))) 
	{
		BOOL bResult = Script->ExecuteCode();	
		delete Script; //Question!
		return bResult;
	}
	delete Script; //Question!
	return FALSE;
}


void	KPlayer::DoScriptAction(PLAYER_SCRIPTACTION_SYNC * pUIInfo) //要求显示某个UI界面
{
	if (!pUIInfo) return;
#ifdef _SERVER
	if (g_QueueNpcScriptAction(m_nPlayerIndex, *pUIInfo))
		return;
#endif
	
	//服务器端脚本时
	if (pUIInfo->m_bParam2 == 1)
	{
#ifdef _SERVER
		if (pUIInfo->m_nBufferLen < 0 || pUIInfo->m_nBufferLen > MAX_SCIRPTACTION_BUFFERNUM ||
			m_nIndex <= 0 || m_nIndex >= MAX_NPC)
			return;

		GAME_SCRIPT_ACTION_SYNC Info;
		ZeroMemory(&Info, sizeof(Info));
		Info.ProtocolType = s2c_scriptaction;
		Info.Length = sizeof(Info) - sizeof(Info.Content) + pUIInfo->m_nBufferLen - 1;
		Info.Operation = pUIInfo->m_nOperateType;
		Info.OptionNum = pUIInfo->m_bOptionNum;
		Info.Selector = pUIInfo->m_bParam1;
		Info.Feedback = pUIInfo->m_bParam2;
		Info.Value = pUIInfo->m_nParam;
		Info.DataLength = pUIInfo->m_nBufferLen;
		memcpy(Info.Content, pUIInfo->m_pContent, Info.DataLength);
		switch (pUIInfo->m_bUIId)
		{
		case UI_SELECTDIALOG: Info.UIAction = 0; break;
		case UI_TALKDIALOG: Info.UIAction = 2; break;
		case UI_NOTEINFO: Info.UIAction = 3; break;
		case UI_MSGINFO: Info.UIAction = 4; break;
		case UI_NEWSINFO: Info.UIAction = 5; break;
		case UI_PLAYMUSIC: Info.UIAction = 6; break;
		case UI_OPENTONGUI: Info.UIAction = 7; break;
		case UI_CLOSEDIALOG: Info.UIAction = 15; break;
		case UI_COMPOUND: Info.UIAction = 8; break;
		case UI_ROULETTE: Info.UIAction = 13; break;
		case UI_NUMBERINPUT: Info.UIAction = 11; break;
		default:
			g_DebugLog("[ScriptUI] Unsupported UI %u for player=%d", pUIInfo->m_bUIId, m_nPlayerIndex);
			return;
		}
		if (pUIInfo->m_bUIId == UI_SELECTDIALOG || pUIInfo->m_bUIId == UI_TALKDIALOG ||
			pUIInfo->m_bUIId == UI_ROULETTE || pUIInfo->m_bUIId == UI_NUMBERINPUT)
		{
			// 客户端原样回传 token，用于匹配当前菜单，拒绝旧菜单的重复反馈。
			static DWORD dwNextDialogToken = 0;
			if (++dwNextDialogToken == 0)
				++dwNextDialogToken;
			m_dwScriptDialogToken = dwNextDialogToken;
			m_bScriptNumberInput = pUIInfo->m_bUIId == UI_NUMBERINPUT;
			if (!m_bScriptNumberInput)
				m_nScriptNumberMaximum = 0;
			m_dwScriptDialogScriptID = Npc[m_nIndex].m_ActionScriptID;
			m_dwScriptDialogItemID = m_dwScriptDialogScriptID == m_dwUseItemScriptID ? m_dwUseItemID : 0;
			m_nScriptDialogWorld = Npc[m_nIndex].m_SubWorldIndex;
			m_dwScriptDialogNpcID = !m_dwScriptDialogItemID && m_nPeapleIdx > 0 && m_nPeapleIdx < MAX_NPC ?
				Npc[m_nPeapleIdx].m_dwID : 0;
			Info.SourceToken = m_dwScriptDialogToken;
			if (pUIInfo->m_bUIId == UI_ROULETTE)
			{
				m_dwRouletteToken = Info.SourceToken;
				m_dwRouletteScriptID = Npc[m_nIndex].m_ActionScriptID;
				m_nRouletteWorld = Npc[m_nIndex].m_SubWorldIndex;
			}

		}
		g_pServer->PackDataToClient(m_nNetConnectIdx, (BYTE*)&Info, Info.Length + 1);
#else
	}
	else //客户端脚本要求显示脚本 直接运行
	{
		OnScriptAction((PLAYER_SCRIPTACTION_SYNC *)pUIInfo);
#endif
	}
	
}

// 完成包只承认当前服务端生成的转盘会话，中奖结果始终由Lua保存的任务决定。
void KPlayer::ProcessScriptUICompletion(const GAME_SCRIPT_UI_COMMAND* pCommand)
{
	if (!pCommand || pCommand->Length != sizeof(*pCommand) - 1 ||
		pCommand->Action != 4 || !m_dwRouletteToken ||
		pCommand->SourceToken != m_dwRouletteToken || !m_dwRouletteScriptID ||
		m_nIndex <= 0 || m_nIndex >= MAX_NPC || !m_bFinishLoading ||
		m_bExchangeServer || Npc[m_nIndex].m_bExchangeServer ||
		Npc[m_nIndex].m_SubWorldIndex != m_nRouletteWorld ||
		Npc[m_nIndex].m_CurrentLife <= 0 || Npc[m_nIndex].m_Doing == do_death)
		return;
	DWORD dwScript = m_dwRouletteScriptID;
	m_dwRouletteToken = 0;
	m_dwRouletteScriptID = 0;
	m_bWaitingPlayerFeedBack = false;
	m_nAvailableAnswerNum = 0;
	m_dwScriptDialogScriptID = 0;
	// 会话保留脚本身份；不接收客户端函数名或中奖值。
	KNpcScriptTransaction Exchange(m_nPlayerIndex);
	if (ExecuteScript(dwScript, "Finished", 0))
		Exchange.Commit();
}

//服务器端获知玩家选择了某项后，处理~~
void	KPlayer::ProcessPlayerSelectFromUI(BYTE* pProtocol, int nInputKind, int nInputValue)			// 处理当玩家从选择菜单选择某项时的操作	
{
	if (!pProtocol || !m_bWaitingPlayerFeedBack)
		return;
	PLAYER_SELECTUI_COMMAND *pSelUI = (PLAYER_SELECTUI_COMMAND*)pProtocol;
	int nSelectIndex = pSelUI->nSelectIndex;
	BOOL bNumberInput = m_bScriptNumberInput;
	if (bNumberInput)
	{
		if (m_nIndex <= 0 || m_nIndex >= MAX_NPC || !m_bFinishLoading ||
			m_bExchangeServer || m_bIsQuiting || Npc[m_nIndex].m_bExchangeServer ||
			Npc[m_nIndex].m_CurrentLife <= 0 || Npc[m_nIndex].m_Doing == do_death)
			return;
		// 数字来自当前输入窗；普通菜单和旧式反馈不能伪造数量。
		if ((nSelectIndex != 0 && nSelectIndex != 1) ||
			(nSelectIndex == 0 && (nInputKind != 2 || nInputValue < 1 || nInputValue > m_nScriptNumberMaximum)) ||
			(nSelectIndex == 1 && nInputKind != 0 && nInputKind != 2))
			return;
	}
	else if (nInputKind != 0 || nInputValue != 0)
		return;
	m_bScriptNumberInput = FALSE;
	m_nScriptNumberMaximum = 0;
	int nAnswerNum = m_nAvailableAnswerNum;
	DWORD dwDialogItemID = m_dwScriptDialogItemID;
	DWORD dwScriptID = m_dwScriptDialogScriptID;
	int nDialogWorld = m_nScriptDialogWorld;
	DWORD dwDialogNpcID = m_dwScriptDialogNpcID;
	m_bWaitingPlayerFeedBack = false;
	m_nAvailableAnswerNum = 0;
	m_dwScriptDialogScriptID = 0;
	if (nSelectIndex < 0 || nSelectIndex >= nAnswerNum || nSelectIndex >= MAX_ANSWERNUM ||
		m_nIndex <= 0 || m_nIndex >= MAX_NPC ||
		Npc[m_nIndex].m_SubWorldIndex != nDialogWorld || !dwScriptID)
		return;

	int nDialogNpc = 0;
	if (dwDialogNpcID)
	{
		nDialogNpc = FindAroundNpc(dwDialogNpcID);
		if (nDialogNpc <= 0 || nDialogNpc >= MAX_NPC ||
			Npc[nDialogNpc].m_SubWorldIndex != nDialogWorld ||
			Npc[nDialogNpc].m_ActionScriptID != dwScriptID ||
			NpcSet.GetDistance(nDialogNpc, m_nIndex) > Npc[nDialogNpc].m_DialogRadius * 2)
			return;
	}
	if (dwDialogItemID && (dwScriptID != m_dwUseItemScriptID ||
		dwDialogItemID != m_dwUseItemID || !FindUseScriptItem()))
	{
		ClearUseItemContext();
		return;
	}
	char szFunction[sizeof(m_szTaskAnswerFun[0])];
	g_StrCpyLen(szFunction, m_szTaskAnswerFun[nSelectIndex], sizeof(szFunction));
	if (szFunction[0])
	{
		g_DebugLog("[ScriptUI] player=%d token=%lu select=%d script=%lu function=%s",
			m_nPlayerIndex, m_dwScriptDialogToken, nSelectIndex, dwScriptID, szFunction);
		int nPreviousNpc = m_nPeapleIdx;
		m_nPeapleIdx = nDialogNpc;
		ExecuteScript(dwScriptID, szFunction, bNumberInput && nSelectIndex == 0 ? nInputValue : nSelectIndex);
		m_nPeapleIdx = nPreviousNpc;
		if (!dwDialogNpcID && !m_bWaitingPlayerFeedBack)
			ClearUseItemContext();
	}
}

#ifndef _SERVER
//玩家在界面交互后，选择了某项后，向服务器端发送
void	KPlayer::OnSelectFromUI(PLAYER_SELECTUI_COMMAND * pSelectUI, UIInfo eUIInfo)	//当玩家从选择框中选择某项后，将向服务器发送			
{
	if (!pSelectUI) return;
	
	switch(eUIInfo)
	{
	case UI_SELECTDIALOG:
		{
			if (g_bUISelIntelActiveWithServer)
			{
				pSelectUI->ProtocolType = (BYTE)c2s_playerselui;
				if (g_pClient)
					g_pClient->SendPackToServer((BYTE*)pSelectUI, sizeof(PLAYER_SELECTUI_COMMAND));
			}
			else
			{
				ProcessPlayerSelectFromUI((BYTE *)pSelectUI);			// 处理当玩家从选择菜单选择某项时的操作	
			}
		}
		break;
	case UI_TALKDIALOG:
		{
			if (g_bUISpeakActiveWithServer)
			{
				pSelectUI->ProtocolType = (BYTE)c2s_playerselui;
				if (g_pClient)
					g_pClient->SendPackToServer((BYTE*)pSelectUI, sizeof(PLAYER_SELECTUI_COMMAND));
			}
			else
			{
				ProcessPlayerSelectFromUI((BYTE *)pSelectUI);			// 处理当玩家从选择菜单选择某项时的操作	
			}
			
		}break;
	}
}
#endif

//-------------------------------------------------------------------------
//	功能：获得通知某好友上线了
//-------------------------------------------------------------------------
void	KPlayer::ChatFriendOnLine(DWORD dwID, int nFriendIdx)
{
	if (nFriendIdx <= 0)
		return;
	for (int i = 0; i < MAX_FRIEND_TEAM; i++)
	{
		if (m_cChat.m_cFriendTeam[i].m_nFriendNo == 0)
			continue;
		CChatFriend	*pFriend;
		pFriend = (CChatFriend*)m_cChat.m_cFriendTeam[i].m_cEveryOne.GetHead();
		while (pFriend)
		{
			if (pFriend->m_dwID == dwID)
			{
				pFriend->m_nPlayerIdx = nFriendIdx;
#ifdef _SERVER
				CHAT_FRIEND_ONLINE_SYNC	sFriend;
				sFriend.ProtocolType = s2c_chatfriendonline;
				sFriend.m_dwID = dwID;
				sFriend.m_nPlayerIdx = nFriendIdx;
				g_pServer->PackDataToClient(m_nNetConnectIdx, (BYTE*)&sFriend, sizeof(CHAT_FRIEND_ONLINE_SYNC));
#else
				// 通知界面有好友上线
				KUiPlayerItem	sPlayer;
				strcpy(sPlayer.Name, pFriend->m_szName);
				sPlayer.uId = dwID;
				sPlayer.nIndex = nFriendIdx;
				sPlayer.nData = CHAT_S_ONLINE;
				CoreDataChanged(GDCNI_CHAT_FRIEND_STATUS, (unsigned int)&sPlayer, i);
				
				KSystemMessage	sMsg;
				sprintf(sMsg.szMessage, MSG_CHAT_FRIEND_ONLINE, pFriend->m_szName);
				sMsg.eType = SMT_NORMAL;
				sMsg.byConfirmType = SMCT_NONE;
				sMsg.byPriority = 0;
				sMsg.byParamSize = 0;
				CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&sMsg, 0);
#endif
				return;
			}
			pFriend = (CChatFriend*)pFriend->GetNext();
		}
	}
#ifdef _SERVER
	// 如果没找到，说明本方已经删除了对方，必须通知对方删除
	Player[nFriendIdx].m_cChat.DeleteFriendData(m_dwID, nFriendIdx);
#endif
}

// 获得当前门派名称
void	KPlayer::GetFactionName(char *lpszName, int nSize)
{
	this->m_cFaction.GetCurFactionName(lpszName);
	return;
}
#ifdef _SERVER
void	KPlayer::S2CExecuteScript(char * ScriptName, char * szParam = NULL)
{
	if (!ScriptName || (!ScriptName[0])) return; 
	
	PLAYER_SCRIPTACTION_SYNC  ScriptAction;
	ScriptAction.m_nOperateType = SCRIPTACTION_EXESCRIPT;
	ScriptAction.ProtocolType = s2c_scriptaction;
	char * script = NULL;
	if (szParam == NULL || szParam[0] == 0) 
	{
		ScriptAction.m_nBufferLen = strlen(ScriptName) + 1 ;
		strcpy(ScriptAction.m_pContent, ScriptName);
	}
	else
	{
		ScriptAction.m_nBufferLen = strlen(ScriptName) + 2 + strlen(szParam);
		sprintf(ScriptAction.m_pContent, "%s|%s", ScriptName, szParam);
	}
	ScriptAction.m_wProtocolLong = sizeof(PLAYER_SCRIPTACTION_SYNC) - MAX_SCIRPTACTION_BUFFERNUM + ScriptAction.m_nBufferLen - 1;
	g_pServer->PackDataToClient(m_nNetConnectIdx, (BYTE*)&ScriptAction, sizeof(PLAYER_SCRIPTACTION_SYNC) - MAX_SCIRPTACTION_BUFFERNUM + ScriptAction.m_nBufferLen);
	
}
#endif

#ifndef _SERVER
void	KPlayer::OnScriptAction(PLAYER_SCRIPTACTION_SYNC * pMsg)
{
	PLAYER_SCRIPTACTION_SYNC * pScriptAction = (PLAYER_SCRIPTACTION_SYNC *)pMsg;
	char szString[1000];
	
	switch(pScriptAction->m_nOperateType)
	{
	case SCRIPTACTION_UISHOW:
		{
			switch(pScriptAction->m_bUIId)
			{
			case UI_SELECTDIALOG://通知客户端显示选择窗口
				{
					KUiQuestionAndAnswer	*pQuest = NULL;
					if (pScriptAction->m_nBufferLen <= 0) break;
					
					if (pScriptAction->m_bOptionNum <= 0)
						pQuest = (KUiQuestionAndAnswer *)malloc(sizeof(KUiQuestionAndAnswer));
					else
						pQuest = (KUiQuestionAndAnswer *)malloc(sizeof(KUiQuestionAndAnswer) + sizeof(KUiAnswer) * (pScriptAction->m_bOptionNum - 1));
					
					char strContent[1024];
					char * pAnswer = NULL;
					pQuest->AnswerCount = 0;
					//主信息为字符串
					if (pScriptAction->m_bParam1 == 0)
					{
						g_StrCpyLen(strContent, pScriptAction->m_pContent,  pScriptAction->m_nBufferLen + 1);
						pAnswer = strstr(strContent, "|");
						if (!pAnswer)
						{
							pScriptAction->m_bOptionNum = 0;
							pQuest->AnswerCount = 0;
						}
						else
							*pAnswer++ = 0;
						
						g_StrCpyLen(pQuest->Question, strContent, sizeof(pQuest->Question));
						pQuest->QuestionLen = TEncodeText(pQuest->Question, strlen(pQuest->Question));
					}
					//主信息为数字标识
					else 
					{
						g_StrCpyLen(pQuest->Question, g_GetStringRes(*(int *)pScriptAction->m_pContent, szString, 1000), sizeof(pQuest->Question));
						pQuest->QuestionLen = TEncodeText(pQuest->Question, strlen(pQuest->Question));
						
						g_StrCpyLen(strContent, pScriptAction->m_pContent + sizeof(int), pScriptAction->m_nBufferLen - sizeof(int) + 1);
						pAnswer = strContent + 1;
					}
					
					for (int i = 0; i < pScriptAction->m_bOptionNum; i ++)
					{
						char * pNewAnswer = strstr(pAnswer, "|");
						
						if (pNewAnswer)
						{
							*pNewAnswer = 0;
							strcpy(pQuest->Answer[i].AnswerText, pAnswer);
							pQuest->Answer[i].AnswerLen = -1;
							pAnswer = pNewAnswer + 1;
						}
						else
						{
							strcpy(pQuest->Answer[i].AnswerText, pAnswer);
							pQuest->Answer[i].AnswerLen = -1;
							pQuest->AnswerCount = i + 1;
							break;
						}
					}
					
					g_bUISelIntelActiveWithServer = pScriptAction->m_bParam2;
					g_bUISelLastSelCount = pQuest->AnswerCount;
					CoreDataChanged(GDCNI_QUESTION_CHOOSE,(unsigned int) pQuest, 0);
					free(pQuest);
					pQuest = NULL;
				}
				break;
				
			case UI_TALKDIALOG: 
				{
					BOOL bUsingSpeakId = pScriptAction->m_bParam1;
					int	 nSentenceCount = pScriptAction->m_bOptionNum;
					if (nSentenceCount <= 0) return ;
					KUiInformationParam *pSpeakList  = new KUiInformationParam[nSentenceCount];
					memset(pSpeakList, 0, sizeof(KUiInformationParam) * nSentenceCount);
					
					char * pAnswer = new char [pScriptAction->m_nBufferLen + 1];
					char * pBackupAnswer = pAnswer;
					g_StrCpyLen(pAnswer, pScriptAction->m_pContent, pScriptAction->m_nBufferLen + 1);
					
					int nCount = 0;
					for (int i = 0; i < pScriptAction->m_bOptionNum; i ++)
					{
						char * pNewAnswer = strstr(pAnswer, "|");
						
						if (pNewAnswer)
						{
							*pNewAnswer = 0;
							if (!bUsingSpeakId)
							{
								strcpy(pSpeakList[i].sInformation, pAnswer);
								
							}
							else
							{
								strcpy(pSpeakList[i].sInformation, g_GetStringRes(atoi(pAnswer), szString, sizeof(szString)));
							}
							
							
							if (i < pScriptAction->m_bOptionNum - 1)
								strcpy(pSpeakList[i].sConfirmText, "继续");
							else 
							{
								strcpy(pSpeakList[i].sConfirmText, "完成");
								if (pScriptAction->m_nParam == 1)						
									pSpeakList[i].bNeedConfirmNotify = TRUE;
								
							}
							pSpeakList[i].nInforLen = TEncodeText(pSpeakList[i].sInformation, strlen(pSpeakList[i].sInformation));
							pAnswer = pNewAnswer + 1;
						}
						else
						{
							if (!bUsingSpeakId)
							{
								strcpy(pSpeakList[i].sInformation, pAnswer);
							}
							else
							{
								strcpy(pSpeakList[i].sInformation, g_GetStringRes(atoi(pAnswer), szString ,sizeof(szString)));
							}
							
							strcpy(pSpeakList[i].sConfirmText, "完成");
							
							if (pScriptAction->m_nParam == 1)						
								pSpeakList[i].bNeedConfirmNotify = TRUE;
							
							pSpeakList[i].nInforLen = TEncodeText(pSpeakList[i].sInformation, strlen(pSpeakList[i].sInformation));
							nCount++;
							break;
						}
						nCount ++;
					}
					if (pBackupAnswer)
					{
						delete []pBackupAnswer;
						pBackupAnswer = NULL;
					}
					g_bUISpeakActiveWithServer = pScriptAction->m_bParam2;
					CoreDataChanged(GDCNI_SPEAK_WORDS,(unsigned int)pSpeakList, nCount);
					if (pSpeakList)
					{
						delete pSpeakList;	
						pSpeakList = NULL;
					}
				}
				break;
			case UI_NOTEINFO:
				{
					if (pScriptAction->m_nBufferLen <= 0) 
						break;
					KMissionRecord Record;
					//主信息为字符串
					if (pScriptAction->m_bParam1 == 0)
					{
						g_StrCpyLen(Record.sContent, pScriptAction->m_pContent,  pScriptAction->m_nBufferLen - sizeof(int) - 1);
						Record.uValue = *(unsigned int*) (pScriptAction->m_pContent + pScriptAction->m_nBufferLen - sizeof(int));
					}
					else
					{
						g_GetStringRes(*(int *)pScriptAction->m_pContent, Record.sContent ,sizeof(Record.sContent));
						Record.uValue = *(unsigned int* ) (Record.sContent + sizeof(int));
					}
					
					
					Record.nContentLen = TEncodeText(Record.sContent, strlen(Record.sContent));
					
					CoreDataChanged(GDCNI_MISSION_RECORD, (unsigned long)&Record, 0);
					
				}
				break;
			case UI_MSGINFO:
				{
					if (pScriptAction->m_nBufferLen <= 0) 
						break;
					
					char strContent[1024];
					//主信息为字符串
					if (pScriptAction->m_bParam1 == 0)
					{
						g_StrCpyLen(strContent, pScriptAction->m_pContent,  pScriptAction->m_nBufferLen + 1);
					}
					else
					{
						g_GetStringRes(*(int *)pScriptAction->m_pContent, strContent ,sizeof(strContent));
					}
					
					KSystemMessage	sMsg;
					sMsg.eType = SMT_PLAYER;
					sMsg.byConfirmType = SMCT_MSG_BOX;
					sMsg.byPriority = 0;
					sMsg.byParamSize = 0;
					g_StrCpyLen(sMsg.szMessage, strContent, sizeof(sMsg.szMessage));
					
					CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&sMsg, 0);
					//CoreDataChanged(GDCNI_MISSION_RECORD, (unsigned int)strContent, strlen(strContent));
					
				}break;
				
			case UI_NEWSINFO:
				{
					if (pScriptAction->m_nBufferLen <= 0) 
						break;
					switch(pScriptAction->m_bOptionNum) //OPtionNum代表是哪一种News类型
					{
					case NEWSMESSAGE_NORMAL:
						{
							
							KNewsMessage News;
							News.nType = NEWSMESSAGE_NORMAL;
							
							char strContent[1024];
							//主信息为字符串
							if (pScriptAction->m_bParam1 == 0)
							{
								g_StrCpyLen(strContent, pScriptAction->m_pContent,  pScriptAction->m_nBufferLen + 1);
							}
							else
							{
								g_GetStringRes(*(int *)pScriptAction->m_pContent, strContent ,sizeof(strContent));
							}
							
							g_StrCpyLen(News.sMsg,  strContent, sizeof(News.sMsg));

							News.nMsgLen = TEncodeText(News.sMsg, strlen(News.sMsg));
							CoreDataChanged(GDCNI_NEWS_MESSAGE, (unsigned int)&News, 0);
						}
						break;
						//STRING|STRINGID + TIME(INT)
					case NEWSMESSAGE_COUNTING:
						{
							KNewsMessage News;
							News.nType = pScriptAction->m_bOptionNum;
							
							char strContent[1024];
							int nTime = 0;
							//主信息为字符串
							if (pScriptAction->m_bParam1 == 0)
							{
								g_StrCpyLen(strContent, pScriptAction->m_pContent,  pScriptAction->m_nBufferLen - sizeof(int) + 1);
							}
							else
							{
								g_GetStringRes(*(int *)pScriptAction->m_pContent, strContent ,sizeof(strContent));
							}
							
							g_StrCpyLen(News.sMsg,  strContent, sizeof(News.sMsg));
							News.nMsgLen = TEncodeText(News.sMsg, strlen(News.sMsg));
							SYSTEMTIME systime;
							
							memset(&systime, 0, sizeof(SYSTEMTIME));
							systime.wSecond = *(int *)((pScriptAction->m_pContent + pScriptAction->m_nBufferLen - sizeof(int)));
							
							CoreDataChanged(GDCNI_NEWS_MESSAGE, (unsigned int)&News, (unsigned int)&systime);
							
						}break;

					case NEWSMESSAGE_TIMEEND:
						{
							KNewsMessage News;
							News.nType = pScriptAction->m_bOptionNum;
							
							char strContent[1024];
							int nTime = 0;
							//主信息为字符串
							if (pScriptAction->m_bParam1 == 0)
							{
								g_StrCpyLen(strContent, pScriptAction->m_pContent,  pScriptAction->m_nBufferLen - sizeof(SYSTEMTIME) + 1);
							}
							else
							{
								g_GetStringRes(*(int *)pScriptAction->m_pContent, strContent ,sizeof(strContent));
							}
							
							g_StrCpyLen(News.sMsg,  strContent, sizeof(News.sMsg));
							News.nMsgLen = TEncodeText(News.sMsg, strlen(News.sMsg));
							SYSTEMTIME systime;
							systime = *(SYSTEMTIME*)((pScriptAction->m_pContent + pScriptAction->m_nBufferLen - sizeof(SYSTEMTIME)));
							CoreDataChanged(GDCNI_NEWS_MESSAGE, (unsigned int)&News, (unsigned int)&systime);
							
						}break;
					
					}
					
				}break;
			case UI_PLAYMUSIC:
				{
					char szMusicFile[MAX_PATH];
					memcpy(szMusicFile, pScriptAction->m_pContent, pScriptAction->m_nBufferLen);
					szMusicFile[pScriptAction->m_nBufferLen] = 0;
					g_SubWorldSet.m_cMusic.ScriptPlay(szMusicFile);
				}break;
			
			case UI_OPENTONGUI:				
				{
					Player[CLIENT_PLAYER_INDEX].m_cTong.OpenCreateInterface();
					break;
				}
			}
	} break;
	case SCRIPTACTION_EXESCRIPT://要求客户端调用某个脚本
		{
			if (pScriptAction->m_nBufferLen <= 0 ) break;
			char szScriptInfo[1000];
			g_StrCpyLen(szScriptInfo, pScriptAction->m_pContent,pScriptAction->m_nBufferLen + 1);
			char * pDivPos = strstr(szScriptInfo, "/");
			if (pDivPos)	*pDivPos++ = 0; 
			if (pDivPos)
				ExecuteScript(szScriptInfo, "OnCall", pDivPos);
			else
				ExecuteScript(szScriptInfo, "OnCall", "");
		}
		break;
	}
	
	
}
#endif

#ifdef _SERVER
int KPlayer::AddTempTaskValue(void* pData)
{
	memcpy(m_cTask.nClear, pData, sizeof(int) * MAX_TEMP_TASK);
	return 1;
}

//客户端请求与某个Npc对话
//服务器版本
void	KPlayer::DialogNpc(BYTE * pProtocol)
{
	//if (m_nAvailableAnswerNum > 0) return ;
	PLAYER_DIALOG_NPC_COMMAND * pDialogNpc = (PLAYER_DIALOG_NPC_COMMAND*) pProtocol;
	int nIdx = 0;
	if (pDialogNpc->nNpcId < 0) return;
	nIdx = FindAroundNpc(pDialogNpc->nNpcId);//NpcSet.SearchID(pDialogNpc->nNpcId);
	if (nIdx > 0) 
	{
		int distance = NpcSet.GetDistance(nIdx, m_nIndex);
		// 小于对话半径就开始对话
		if ((Npc[nIdx].m_Kind == kind_dialoger) ||
			(NpcSet.GetRelation(m_nIndex, nIdx) == relation_none))
		{
			if (distance <= Npc[nIdx].m_DialogRadius * 2)	// 放大server对话半径
			{
				if (Npc[nIdx].ActionScript[0])
				{
					m_dwCompoundNpcID = 0;
					int nPreviousNpc = m_nPeapleIdx;
					m_nPeapleIdx = nIdx;
					ExecuteScript(Npc[nIdx].m_ActionScriptID, "main", "");
					m_nPeapleIdx = nPreviousNpc;
				}
			}
		}
	}
}
#endif

#ifndef _SERVER
void	KPlayer::s2cTradeChangeState(BYTE* pMsg)
{
	TRADE_CHANGE_STATE_SYNC	*pTrade = (TRADE_CHANGE_STATE_SYNC*)pMsg;
	
	
	switch (m_cMenuState.m_nState)
	{
	case PLAYER_MENU_STATE_NORMAL:		// 当前客户端 NORMAL
	case PLAYER_MENU_STATE_TRADEOPEN:	// 当前客户端 TRADEOPEN
		if (pTrade->m_btState == 0)
		{
			m_cMenuState.SetState(PLAYER_MENU_STATE_NORMAL);
			CoreDataChanged(GDCNI_TRADE_OPER_DATA, 0, 0);
		}
		else if (pTrade->m_btState == 1)
		{
			m_cMenuState.SetState(PLAYER_MENU_STATE_TRADEOPEN);
			CoreDataChanged(GDCNI_TRADE_OPER_DATA, 0, 0);
		}
		else if (pTrade->m_btState == 2)
		{
			m_cMenuState.SetState(PLAYER_MENU_STATE_TRADING);
			m_cTrade.StartTrade(pTrade->m_dwNpcID);
			m_ItemList.StartTrade();
			
			// 通知界面进入交易界面
			KUiPlayerItem	sTradePlayer;
			int	nIdx;
			
			nIdx = NpcSet.SearchID(pTrade->m_dwNpcID);
			if (nIdx > 0)
				strcpy(sTradePlayer.Name, Npc[nIdx].Name);
			else
				sTradePlayer.Name[0] = 0;
			sTradePlayer.nIndex = 0;
			sTradePlayer.uId = 0;
			sTradePlayer.nData = 0;
			CoreDataChanged(GDCNI_TRADE_START, (unsigned int)(&sTradePlayer), 0);
			
			if (Npc[m_nIndex].m_Doing == do_sit)
			{
				Npc[m_nIndex].SendCommand(do_stand);
			}
		}
		break;
	case PLAYER_MENU_STATE_TEAMOPEN:	// 当前客户端 TEAMOPEN
		g_Team[0].SetTeamClose();
		if (pTrade->m_btState == 0)
		{
			m_cMenuState.SetState(PLAYER_MENU_STATE_NORMAL);
			CoreDataChanged(GDCNI_TRADE_OPER_DATA, 0, 0);
		}
		else if (pTrade->m_btState == 1)
		{
			m_cMenuState.SetState(PLAYER_MENU_STATE_TRADEOPEN);
			CoreDataChanged(GDCNI_TRADE_OPER_DATA, 0, 0);
		}
		else if (pTrade->m_btState == 2)
		{
			m_cMenuState.SetState(PLAYER_MENU_STATE_TRADING);
			m_cTrade.StartTrade(pTrade->m_dwNpcID);
			m_ItemList.StartTrade();
			
			// 通知界面进入交易界面
			KUiPlayerItem	sTradePlayer;
			int	nIdx;
			
			nIdx = NpcSet.SearchID(pTrade->m_dwNpcID);
			if (nIdx > 0)
				strcpy(sTradePlayer.Name, Npc[nIdx].Name);
			else
				sTradePlayer.Name[0] = 0;
			sTradePlayer.Name[0] = 0;
			sTradePlayer.nIndex = 0;
			sTradePlayer.uId = 0;
			sTradePlayer.nData = 0;
			CoreDataChanged(GDCNI_TRADE_START, (unsigned int)(&sTradePlayer), 0);
			
			if (Npc[m_nIndex].m_Doing == do_sit)
			{
				Npc[m_nIndex].SendCommand(do_stand);
			}
		}
		break;
	case PLAYER_MENU_STATE_TRADING:		// 当前客户端 TRADING
		// 当客户端处于 TRADING 时，不应该收到此协议
		if (pTrade->m_btState == 0)
		{
			m_cMenuState.SetState(PLAYER_MENU_STATE_NORMAL);
			CoreDataChanged(GDCNI_TRADE_OPER_DATA, 0, 0);
		}
		else if (pTrade->m_btState == 1)
		{
			m_cMenuState.SetState(PLAYER_MENU_STATE_TRADEOPEN);
			CoreDataChanged(GDCNI_TRADE_OPER_DATA, 0, 0);
		}
		else if (pTrade->m_btState == 2)	// 客户端此时不应该在这个状态，客户端已出错
		{
			m_cMenuState.m_nState = PLAYER_MENU_STATE_TRADING;
			m_cMenuState.m_nTradeDest = pTrade->m_dwNpcID;
			m_cMenuState.m_nTradeState = 0;
			m_cMenuState.m_nTradeDestState = 0;
			this->m_ItemList.RecoverTrade();
			this->m_ItemList.BackupTrade();
			this->m_ItemList.ClearRoom(room_trade);
			this->m_ItemList.ClearRoom(room_trade1);
			
			// 通知界面进入交易界面
			KUiPlayerItem	sTradePlayer;
			int	nIdx;
			
			nIdx = NpcSet.SearchID(pTrade->m_dwNpcID);
			if (nIdx > 0)
				strcpy(sTradePlayer.Name, Npc[nIdx].Name);
			else
				sTradePlayer.Name[0] = 0;
			sTradePlayer.Name[0] = 0;
			sTradePlayer.nIndex = 0;
			sTradePlayer.uId = 0;
			sTradePlayer.nData = 0;
			CoreDataChanged(GDCNI_TRADE_START, (unsigned int)(&sTradePlayer), 0);
			
			if (Npc[m_nIndex].m_Doing == do_sit)
			{
				Npc[m_nIndex].SendCommand(do_stand);
			}
		}
		break;
	}
}
#endif

#ifndef _SERVER
void	KPlayer::s2cLevelUp(BYTE* pMsg)
{
	PLAYER_LEVEL_UP_SYNC	*pLevel = (PLAYER_LEVEL_UP_SYNC*)pMsg;

	if ((DWORD)Npc[m_nIndex].m_Level < (DWORD)pLevel->m_btLevel && m_nExp < PlayerSet.m_cLevelAdd.GetLevelExp(Npc[m_nIndex].m_Level, Npc[m_nIndex].m_Series, m_nRebirthCount > 0))
	{
		KSystemMessage	sMsg;
		sprintf(sMsg.szMessage, MSG_GET_EXP, PlayerSet.m_cLevelAdd.GetLevelExp(Npc[m_nIndex].m_Level, Npc[m_nIndex].m_Series, m_nRebirthCount > 0) - m_nExp);
		sMsg.eType = SMT_NORMAL;
		sMsg.byConfirmType = SMCT_NONE;
		sMsg.byPriority = 0;
		sMsg.byParamSize = 0;
		CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&sMsg, 0);
	}
	
	m_nExp = 0;
	Npc[m_nIndex].m_Level = (DWORD)pLevel->m_btLevel;
	m_nNextLevelExp = PlayerSet.m_cLevelAdd.GetLevelExp(Npc[m_nIndex].m_Level, Npc[m_nIndex].m_Series, m_nRebirthCount > 0);
	
	// -------------------------- 等级增加时各项属性同步 ----------------------
	// 同步未分配属性点
	if (pLevel->m_nAttributePoint > m_nAttributePoint)
	{
		KSystemMessage Msg;
		sprintf(Msg.szMessage, MSG_GET_ATTRIBUTE_POINT, pLevel->m_nAttributePoint - m_nAttributePoint);
		Msg.eType = SMT_PLAYER;
		Msg.byConfirmType = SMCT_UI_ATTRIBUTE;
		Msg.byPriority = 3;
		Msg.byParamSize = 0;
		CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&Msg, NULL);
	}
	m_nAttributePoint = pLevel->m_nAttributePoint;
	
	// 同步未分配技能点
	if (m_nSkillPoint < pLevel->m_nSkillPoint)
	{
		KSystemMessage Msg;
		sprintf(Msg.szMessage, MSG_GET_SKILL_POINT, pLevel->m_nSkillPoint - m_nSkillPoint);
		Msg.eType = SMT_PLAYER;
		Msg.byConfirmType = SMCT_UI_SKILLS;
		Msg.byPriority = 3;
		Msg.byParamSize = 0;
		CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&Msg, NULL);
	}
	m_nSkillPoint = pLevel->m_nSkillPoint;
	
	// 处理生命、体力、内力值（影响基本生命、体力、内力最大值的因素：等级、属性点，影响当前生命最大值的因素：装备、技能、药物（临时））
	Npc[m_nIndex].m_LifeMax = pLevel->m_nBaseLifeMax;
	Npc[m_nIndex].m_StaminaMax = pLevel->m_nBaseStaminaMax;
	Npc[m_nIndex].m_ManaMax = pLevel->m_nBaseManaMax;
	//	Npc[m_nIndex].ResetLifeReplenish();
	Npc[m_nIndex].m_CurrentLifeMax = Npc[m_nIndex].m_LifeMax;
	Npc[m_nIndex].m_CurrentStaminaMax = Npc[m_nIndex].m_StaminaMax;
	Npc[m_nIndex].m_CurrentManaMax = Npc[m_nIndex].m_ManaMax;
	
	SetBaseResistData();
	
	int nOldCurCamp = Npc[m_nIndex].m_CurrentCamp;
	// 根据装备、技能信息更新当前数据
	this->UpdataCurData();
	SetNpcPhysicsDamage();
	Npc[m_nIndex].m_CurrentCamp = nOldCurCamp;
	
	// 生命、体力、内力值加满
	Npc[m_nIndex].m_CurrentLife = Npc[m_nIndex].m_CurrentLifeMax;
	Npc[m_nIndex].m_CurrentStamina = Npc[m_nIndex].m_CurrentStaminaMax;
	Npc[m_nIndex].m_CurrentMana = Npc[m_nIndex].m_CurrentManaMax;
	
	// 客户端队伍中自己的等级加一
	if (this->m_cTeam.m_nFlag)
	{
		if (m_cTeam.m_nFigure == TEAM_CAPTAIN)
		{
			g_Team[0].m_nMemLevel[0] = Npc[m_nIndex].m_Level;
		}
		else
		{
			for (int i = 0; i < MAX_TEAM_MEMBER; i++)
			{
				if ((DWORD)g_Team[0].m_nMember[i] == Npc[m_nIndex].m_dwID)
				{
					g_Team[0].m_nMemLevel[i] = Npc[m_nIndex].m_Level;
					break;
				}
			}
		}
	}
	
	KSystemMessage Msg;
				
	Msg.byConfirmType = SMCT_CLICK;
	Msg.byParamSize = 0;
	Msg.byPriority = 1;
	Msg.eType = SMT_PLAYER;
	sprintf(Msg.szMessage, MSG_LEVEL_UP, Npc[m_nIndex].m_Level);
	CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&Msg, NULL);
	
	Npc[this->m_nIndex].SetInstantSpr(enumINSTANT_STATE_LEVELUP);
}
#endif

#ifndef _SERVER
void	KPlayer::s2cGetCurAttribute(BYTE* pMsg)
{
	PLAYER_ATTRIBUTE_SYNC	*pAttribute = (PLAYER_ATTRIBUTE_SYNC*)pMsg;
	m_nAttributePoint = pAttribute->m_nLeavePoint;
	int nData;
	switch (pAttribute->m_btAttribute)
	{
	case ATTRIBUTE_STRENGTH:
		nData = pAttribute->m_nBasePoint - m_nStrength;
		m_nStrength = pAttribute->m_nBasePoint;
		m_nCurStrength = pAttribute->m_nCurPoint;
		UpdataCurData();
		SetNpcPhysicsDamage();
		break;
	case ATTRIBUTE_DEXTERITY:
		nData = pAttribute->m_nBasePoint - m_nDexterity;
		m_nDexterity = pAttribute->m_nBasePoint;
		SetNpcAttackRating();
		SetNpcDefence();
		UpdataCurData();
		SetNpcPhysicsDamage();
		break;
	case ATTRIBUTE_VITALITY:
		nData = pAttribute->m_nBasePoint - m_nVitality;
		m_nVitality = pAttribute->m_nBasePoint;
		Npc[m_nIndex].AddBaseLifeMax(PlayerSet.m_cLevelAdd.GetLifePerVitality(Npc[m_nIndex].m_Series) * nData);
		Npc[m_nIndex].AddBaseStaminaMax(PlayerSet.m_cLevelAdd.GetStaminaPerVitality(Npc[m_nIndex].m_Series) * nData);
		UpdataCurData();
		break;
	case ATTRIBUTE_ENGERGY:
		nData = pAttribute->m_nBasePoint - m_nEngergy;
		m_nEngergy = pAttribute->m_nBasePoint;
		Npc[m_nIndex].AddBaseManaMax(PlayerSet.m_cLevelAdd.GetManaPerEnergy(Npc[m_nIndex].m_Series) * nData);
		UpdataCurData();
		break;
	}
	CoreDataChanged(GDCNI_PLAYER_RT_ATTRIBUTE, 0, 0);
}
#endif

#ifndef _SERVER
void	KPlayer::s2cSetExp(int nExp)
{
	if (nExp > m_nExp)
	{
		KSystemMessage	sMsg;
		sprintf(sMsg.szMessage, MSG_GET_EXP, nExp - m_nExp);
		sMsg.eType = SMT_NORMAL;
		sMsg.byConfirmType = SMCT_NONE;
		sMsg.byPriority = 0;
		sMsg.byParamSize = 0;
		CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&sMsg, 0);
	}
	else if (nExp < m_nExp)
	{
		KSystemMessage	sMsg;
		sprintf(sMsg.szMessage, MSG_DEC_EXP, m_nExp - nExp);
		sMsg.eType = SMT_NORMAL;
		sMsg.byConfirmType = SMCT_NONE;
		sMsg.byPriority = 0;
		sMsg.byParamSize = 0;
		CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&sMsg, 0);
	}
	
	this->m_nExp = nExp;
}
#endif

#ifndef _SERVER
void	KPlayer::s2cSyncMoney(BYTE* pMsg)
{
	PLAYER_MONEY_SYNC	*pMoney = (PLAYER_MONEY_SYNC*)pMsg;
	
	if ( CheckTrading() )
	{
		if (pMoney->m_nMoney1 >= pMoney->m_nMoney3)
		{
			m_ItemList.SetMoney(pMoney->m_nMoney1 - pMoney->m_nMoney3, pMoney->m_nMoney2, pMoney->m_nMoney3);
		}
		else
		{
			m_ItemList.SetMoney(0, pMoney->m_nMoney2 + pMoney->m_nMoney1 - pMoney->m_nMoney3, pMoney->m_nMoney3);
		}
		m_cTrade.m_nTradeState = 0;
		m_cTrade.m_nTradeDestState = 0;
		m_cTrade.m_nBackEquipMoney = pMoney->m_nMoney1;
		m_cTrade.m_nBackRepositoryMoney = pMoney->m_nMoney2;
	}
	else
	{
		// 捡钱一定是到room_equipment
		int nMoney1 = m_ItemList.GetMoney(room_equipment);
		if (pMoney->m_nMoney1 - nMoney1 > 0)
		{
			KSystemMessage	sMsg;
			sMsg.eType = SMT_NORMAL;
			sMsg.byConfirmType = SMCT_NONE;
			sMsg.byPriority = 0;
			sMsg.byParamSize = 0;
			sprintf(sMsg.szMessage, MSG_EARN_MONEY, pMoney->m_nMoney1 - nMoney1);
			CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&sMsg, 0);
		}
		m_ItemList.SetMoney(pMoney->m_nMoney1, pMoney->m_nMoney2, pMoney->m_nMoney3);
	}
}
#endif

#ifndef _SERVER
//---------------------------------------------------------------------
//	功能：收到服务器通知有人申请交易
//---------------------------------------------------------------------
void	KPlayer::s2cTradeApplyStart(BYTE* pMsg)
{
	if (!pMsg)
		return;
	TRADE_APPLY_START_SYNC	*pApply = (TRADE_APPLY_START_SYNC*)pMsg;
	int		nNpcIdx;
	nNpcIdx = NpcSet.SearchID(pApply->m_dwNpcId);
	if (nNpcIdx == 0)
		return;
	
	KSystemMessage	sMsg;
	KUiPlayerItem	sPlayer;
	
	strcpy(sPlayer.Name, Npc[nNpcIdx].Name);
	sPlayer.nIndex = pApply->m_nDestIdx;
	sPlayer.uId = pApply->m_dwNpcId;
	sPlayer.nData = 0;
	
	sprintf(sMsg.szMessage, MSG_TRADE_GET_APPLY, Npc[nNpcIdx].Name);
	sMsg.eType = SMT_SYSTEM;
	sMsg.byConfirmType = SMCT_UI_TRADE;
	sMsg.byPriority = 3;
	sMsg.byParamSize = sizeof(KUiPlayerItem);
	CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&sMsg, (int)&sPlayer);
}
#endif

#ifndef _SERVER
void	KPlayer::s2cTradeMoneySync(BYTE* pMsg)
{
	TRADE_MONEY_SYNC	*pMoney = (TRADE_MONEY_SYNC*)pMsg;
	
	m_ItemList.SetRoomMoney(room_trade1, pMoney->m_nMoney);
	
	// 通知界面
	KUiObjAtRegion	sMoney;
	sMoney.Obj.uGenre = CGOG_MONEY;
	sMoney.Obj.uId = pMoney->m_nMoney;
	CoreDataChanged(GDCNI_TRADE_DESIRE_ITEM, (unsigned int)&sMoney, 0);
}
#endif

#ifndef _SERVER
//---------------------------------------------------------------------
//	功能：收到服务器通知交易完成或取消
//---------------------------------------------------------------------
void	KPlayer::s2cTradeDecision(BYTE* pMsg)
{
	TRADE_DECISION_SYNC	*pSync = (TRADE_DECISION_SYNC*)pMsg;
	if (pSync->m_btDecision == 1)	// 完成交易
	{
		KSystemMessage	sMsg;
		sprintf(sMsg.szMessage, MSG_TRADE_SUCCESS, m_cTrade.m_szDestName);
		sMsg.eType = SMT_NORMAL;
		sMsg.byConfirmType = SMCT_NONE;
		sMsg.byPriority = 0;
		sMsg.byParamSize = 0;
		CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&sMsg, 0);
		
		// 交给ItemList.Remove来清除 modify by spe 03/06/14
		//m_ItemList.ClearRoom(room_trade);
		m_ItemList.RemoveAllInOneRoom(room_trade1);
		//m_ItemList.ClearRoom(room_trade1);
		m_ItemList.ClearRoom(room_tradeback);
		this->m_cTrade.Release();
		m_cMenuState.SetState(PLAYER_MENU_STATE_NORMAL);
		
		// 通知界面交易结束
		CoreDataChanged(GDCNI_TRADE_END, 0, 0);
		
		m_ItemList.MenuSetMouseItem();
	}
	else if (pSync->m_btDecision == 0)	// 取消交易
	{
		if ( !CheckTrading() )
			return;
		
		KSystemMessage	sMsg;
		sprintf(sMsg.szMessage, MSG_TRADE_FAIL, m_cTrade.m_szDestName);
		sMsg.eType = SMT_NORMAL;
		sMsg.byConfirmType = SMCT_NONE;
		sMsg.byPriority = 0;
		sMsg.byParamSize = 0;
		CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&sMsg, 0);
		
		// 取消交易的数据恢复
		m_ItemList.RecoverTrade();
		m_ItemList.SetMoney(m_cTrade.m_nBackEquipMoney, m_cTrade.m_nBackRepositoryMoney, 0);
		m_ItemList.ClearRoom(room_trade);
		m_ItemList.RemoveAllInOneRoom(room_trade1);
		//		m_ItemList.ClearRoom(room_trade1);
		m_ItemList.ClearRoom(room_tradeback);
		m_cTrade.Release();
		m_cMenuState.SetState(PLAYER_MENU_STATE_NORMAL);
		
		// 通知界面交易结束
		CoreDataChanged(GDCNI_TRADE_END, 0, 0);
		// 更新物品面版
		CoreDataChanged(GDCNI_CONTAINER_OBJECT_CHANGED, UOC_ITEM_TAKE_WITH, 0);
		
		m_ItemList.MenuSetMouseItem();
	}
}
#endif

#ifndef _SERVER
void	KPlayer::SyncCurPlayer(BYTE* pMsg)
{
	m_ItemList.RemoveAll();
	
	CURPLAYER_SYNC* PlaySync = (CURPLAYER_SYNC *)pMsg;
	this->m_nIndex = NpcSet.SearchID(PlaySync->m_dwID);
	this->m_dwID = g_FileName2Id(Npc[m_nIndex].Name); 
	
	Npc[m_nIndex].m_Kind = kind_player;
	Npc[m_nIndex].m_Level = (DWORD)PlaySync->m_btLevel;
	Npc[m_nIndex].m_nSex = PlaySync->m_btSex;
	Npc[m_nIndex].m_Series  = PlaySync->m_btSeries;
	Npc[m_nIndex].SetPlayerIdx(CLIENT_PLAYER_INDEX);
	
	m_nAttributePoint = PlaySync->m_wAttributePoint;
	m_nSkillPoint = PlaySync->m_wSkillPoint;
	m_nStrength = PlaySync->m_wStrength;
	m_nDexterity = PlaySync->m_wDexterity;
	m_nVitality = PlaySync->m_wVitality;
	m_nEngergy = PlaySync->m_wEngergy;
	m_nLucky = PlaySync->m_wLucky;
	
	m_nCurStrength = m_nStrength;
	m_nCurDexterity = m_nDexterity;
	m_nCurVitality = m_nVitality;
	m_nCurEngergy = m_nEngergy;
	m_nCurLucky = m_nLucky;
	SetFirstDamage();
	SetBaseAttackRating();
	SetBaseDefence();
	Npc[m_nIndex].m_ActionScriptID = 0;
	Npc[m_nIndex].m_TrapScriptID = 0;
	m_nExp = PlaySync->m_nExp;
	m_nNextLevelExp = PlayerSet.m_cLevelAdd.GetLevelExp(PlaySync->m_btLevel, Npc[m_nIndex].m_Series);
	m_dwLeadExp = PlaySync->m_dwLeadExp;
	m_dwLeadLevel = PlayerSet.m_cLeadExp.GetLevel(m_dwLeadExp);
	m_dwNextLevelLeadExp = PlayerSet.m_cLeadExp.GetLevelExp(m_dwLeadLevel);
	
	m_cFaction.m_nCurFaction = (char)PlaySync->m_btCurFaction;
	m_cFaction.m_nFirstAddFaction = (char)PlaySync->m_btFirstFaction;
	m_cFaction.m_nAddTimes = PlaySync->m_nFactionAddTimes;
	
	m_nWorldStat = (int)PlaySync->m_wWorldStat;
	m_nSectStat = (int)PlaySync->m_wSectStat;

	m_ItemList.Init(CLIENT_PLAYER_INDEX);
	m_ItemList.SetMoney(PlaySync->m_nMoney1, PlaySync->m_nMoney2, 0);
	
	Npc[m_nIndex].m_LifeMax = PlaySync->m_wLifeMax;
	Npc[m_nIndex].m_ManaMax = PlaySync->m_wManaMax;
	Npc[m_nIndex].m_StaminaMax = PlaySync->m_wStaminaMax;
	Npc[m_nIndex].m_LifeReplenish = PLAYER_LIFE_REPLENISH;
	Npc[m_nIndex].m_ManaReplenish = PLAYER_MANA_REPLENISH;
	Npc[m_nIndex].m_StaminaGain = PLAYER_STAMINA_GAIN;
	Npc[m_nIndex].m_StaminaLoss = PLAYER_STAMINA_LOSS;
	
	SetBaseResistData();
	SetBaseSpeedAndRadius();
	
	Npc[m_nIndex].RestoreNpcBaseInfo();
	
	m_BuyInfo.Clear();
	m_cMenuState.Release();
	m_cChat.Release();
	memset(m_szTaskAnswerFun, 0, sizeof(m_szTaskAnswerFun));
	m_nAvailableAnswerNum = 0;
	
	Npc[m_nIndex].m_Experience = 0;
	memset(Npc[m_nIndex].m_szChatBuffer, 0, sizeof(Npc[m_nIndex].m_szChatBuffer));
	Npc[m_nIndex].m_nCurChatTime = 0;
	
	m_RunStatus = 1;
	m_nLeftSkillID = 0;
	m_nLeftSkillLevel = 0;
	m_nRightSkillID = 0;
	m_nRightSkillLevel = 0;
	m_nPeapleIdx = 0;
	m_nObjectIdx = 0;
	m_MouseDown[0] = 0;
	m_MouseDown[1] = 0;
	
	Npc[m_nIndex].m_SyncSignal = 0;
	//Npc[m_nIndex].RestoreLiveData();
	//	SubWorld[0].AddPlayer(Npc[m_nIndex].m_RegionIndex, 0);//m_Region[Npc[m_nIndex].m_RegionIndex].AddPlayer(0);// m_WorldMessage.Send(GWM_PLAYER_ADD, Npc[m_nIndex].m_RegionIndex, 0);
}
#endif


#ifdef _SERVER
void KPlayer::ExecuteObjectScript(int nObjIndex)
{
	if (nObjIndex <= 0 || nObjIndex >= MAX_OBJECT)
		return;
	int nPreviousObject = m_nObjectIdx;
	m_nObjectIdx = nObjIndex;
	Object[nObjIndex].ExecScript(m_nPlayerIndex);
	m_nObjectIdx = nPreviousObject;
}

BOOL KPlayer::CanUseStoreBox()
{
	if (m_nIndex <= 0 || m_nIndex >= MAX_NPC || m_nNetConnectIdx < 0 ||
		m_bExchangeServer || m_bIsQuiting || CheckTrading() ||
		Npc[m_nIndex].m_CurrentLife <= 0 || Npc[m_nIndex].m_Doing == do_death)
		return FALSE;
	if (m_cTask.GetSaveVal(13) != 2 && m_cTask.GetSaveVal(23) != 2 && m_cTask.GetSaveVal(33) != 2)
		return FALSE;
	KNpc& Hero = Npc[m_nIndex];
	if (Hero.m_bExchangeServer || Hero.m_Doing == do_revive ||
		Hero.m_SubWorldIndex < 0 || Hero.m_SubWorldIndex >= MAX_SUBWORLD ||
		!SubWorld[Hero.m_SubWorldIndex].m_Region || Hero.m_RegionIndex < 0 ||
		Hero.m_RegionIndex >= SubWorld[Hero.m_SubWorldIndex].m_nTotalRegion)
		return FALSE;
	if (m_dwStoreBoxNpcID)
	{
		int nNpc = FindAroundNpc(m_dwStoreBoxNpcID);
		if (m_nStoreBoxObjectID || nNpc <= 0 || nNpc >= MAX_NPC ||
			Npc[nNpc].m_Kind != kind_dialoger || Npc[nNpc].m_CurrentLife <= 0 ||
			Npc[nNpc].m_SubWorldIndex != Hero.m_SubWorldIndex ||
			!m_dwStoreBoxScriptID || Npc[nNpc].m_ActionScriptID != m_dwStoreBoxScriptID ||
			Npc[nNpc].m_RegionIndex < 0 || Npc[nNpc].m_RegionIndex >= SubWorld[Hero.m_SubWorldIndex].m_nTotalRegion ||
			NpcSet.GetDistance(nNpc, m_nIndex) > Npc[nNpc].m_DialogRadius * 2)
			return FALSE;
		return TRUE;
	}
	int nObject = ObjSet.FindID(m_nStoreBoxObjectID);
	if (m_nStoreBoxObjectID <= 0 || nObject <= 0 || nObject >= MAX_OBJECT ||
		Object[nObject].m_nKind != Obj_Kind_Box ||
		Object[nObject].m_nSubWorldID != Npc[m_nIndex].m_SubWorldIndex)
		return FALSE;
	int nPlayerX, nPlayerY, nObjectX, nObjectY;
	Npc[m_nIndex].GetMpsPos(&nPlayerX, &nPlayerY);
	Object[nObject].GetMpsPos(&nObjectX, &nObjectY);
	__int64 nDeltaX = (__int64)nPlayerX - nObjectX;
	__int64 nDeltaY = (__int64)nPlayerY - nObjectY;
	return nDeltaX * nDeltaX + nDeltaY * nDeltaY <=
		(__int64)defMAX_EXEC_OBJ_SCRIPT_DISTANCE * defMAX_EXEC_OBJ_SCRIPT_DISTANCE;
}

void KPlayer::CloseStoreBox()
{
	m_nStoreBoxObjectID = 0;
	m_dwStoreBoxNpcID = 0;
	m_dwStoreBoxScriptID = 0;
}

BOOL KPlayer::CanChangeInventory()
{
	return m_bFinishLoading && !m_bExchangeServer && m_nIndex > 0 && m_nIndex < MAX_NPC &&
		!Npc[m_nIndex].m_bExchangeServer && Npc[m_nIndex].m_CurrentLife > 0 &&
		Npc[m_nIndex].m_Doing != do_death && Npc[m_nIndex].m_Doing != do_revive &&
		!m_bIsQuiting && !CheckTrading();
}

BOOL KPlayer::IsInventoryPosition(int nPlace, int nX, int nY, int nWidth, int nHeight) const
{
	if (nX < 0 || nY < 0 || nWidth <= 0 || nHeight <= 0)
		return FALSE;
	if (IsBagItemPlace(nPlace))
	{
		if (nWidth > 5 || nHeight > 7 || nX > 5 - nWidth || nY > 7 - nHeight)
			return FALSE;
		if (nPlace == pos_equipment2)
		{
			for (int nRow = nY; nRow < nY + nHeight; nRow++)
				if (!(m_InventoryExpansion.BagRows & (1UL << nRow)))
					return FALSE;
		}
		return TRUE;
	}
	int nPage = StoreBoxPageFromPlace(nPlace);
	return nPage >= 0 && nWidth <= 6 && nHeight <= 8 && nX <= 6 - nWidth && nY <= 8 - nHeight &&
		(nPage == 0 || m_InventoryExpansion.StoreTime[nPage - 1] >= 31536000);
}

void KPlayer::SyncInventoryExpansion()
{
	BYTE Info[] = {0xF8, 5, 0, 0x18, 1, (BYTE)m_InventoryExpansion.BagRows};
	g_pServer->PackDataToClient(m_nNetConnectIdx, Info, sizeof(Info));
}

void KPlayer::SyncStoreBoxPage(int nIndex)
{
	if (nIndex < 0 || nIndex >= 6)
		return;
	BYTE Info[] = {0x93, 8, 0, 1, (BYTE)nIndex, 0, 0, 0, 0};
	memcpy(Info + 5, &m_InventoryExpansion.StoreTime[nIndex], sizeof(DWORD));
	g_pServer->PackDataToClient(m_nNetConnectIdx, Info, sizeof(Info));
}

BOOL KPlayer::IsInventoryPurchaseContext()
{
	return CanChangeInventory() && Npc[m_nIndex].m_SubWorldIndex == m_nInventoryPurchaseWorld &&
		(m_nInventoryPurchaseKind == 1 || (m_nInventoryPurchaseKind == 2 && CanUseStoreBox()));
}

void KPlayer::RequestInventoryPurchase(int nKind, int nIndex)
{
	if (!CanChangeInventory() || (nKind != 1 && nKind != 2) ||
		nIndex < 0 || nIndex >= (nKind == 1 ? 7 : 6) || (nKind == 2 && !CanUseStoreBox()))
		return;
	m_nPeapleIdx = 0;
	ClearUseItemContext();
	m_nInventoryPurchaseKind = nKind;
	m_nInventoryPurchaseIndex = nIndex;
	m_nInventoryPurchaseWorld = Npc[m_nIndex].m_SubWorldIndex;
	const char* pszScript = "\\script\\背包仓库扩展.lua";
	if (!g_GetScript(pszScript) && !ReLoadScript(pszScript))
		return;
	ExecuteScript((char*)pszScript, "main", nKind);
}

BOOL KPlayer::OpenStoreBox(int nBox)
{
	CloseStoreBox();
	if (nBox != 4 || m_nIndex <= 0 || m_nIndex >= MAX_NPC)
		return FALSE;
	if (m_nObjectIdx > 0 && m_nObjectIdx < MAX_OBJECT)
		m_nStoreBoxObjectID = Object[m_nObjectIdx].m_nID;
	else if (m_nPeapleIdx > 0 && m_nPeapleIdx < MAX_NPC &&
		Npc[m_nPeapleIdx].m_Kind == kind_dialoger &&
		Npc[m_nPeapleIdx].m_ActionScriptID &&
		Npc[m_nPeapleIdx].m_ActionScriptID == Npc[m_nIndex].m_ActionScriptID)
	{
		m_dwStoreBoxNpcID = Npc[m_nPeapleIdx].m_dwID;
		m_dwStoreBoxScriptID = Npc[m_nPeapleIdx].m_ActionScriptID;
	}
	else
		return FALSE;
	if (!CanUseStoreBox())
	{
		CloseStoreBox();
		return FALSE;
	}
	GAME_OPEN_STOREBOX_SYNC Info;
	ZeroMemory(&Info, sizeof(Info));
	Info.ProtocolType = s2c_openstorebox;
	Info.Length = sizeof(Info) - 1;
	// 7 和两个尾部 DWORD 均取自本批正式服记录；细分含义尚未确认。
	memcpy(Info.unknown_4, m_InventoryExpansion.StoreTime, sizeof(m_InventoryExpansion.StoreTime));
	Info.unknown_3 = 7;
	Info.unknown_5 = 1;
	Info.unknown_6 = 1;
	if (FAILED(g_pServer->PackDataToClient(m_nNetConnectIdx, &Info, sizeof(Info))))
	{
		CloseStoreBox();
		return FALSE;
	}
	return TRUE;
}
#endif

BOOL	KPlayer::CheckTrading()
{
	return (m_cMenuState.m_nState == PLAYER_MENU_STATE_TRADING);
}

void	KPlayer::SetFirstDamage()
{
	int nDamageBase;
	
	
	nDamageBase = m_nCurStrength / STRENGTH_SET_DAMAGE_VALUE + 1;
	
	Npc[m_nIndex].m_PhysicsDamage.nValue[0] = nDamageBase;
	Npc[m_nIndex].m_PhysicsDamage.nValue[2] = nDamageBase;
	Npc[m_nIndex].m_PhysicsDamage.nValue[1] = 0;
	
	Npc[m_nIndex].m_CurrentFireDamage.nValue[0] = 0;
	Npc[m_nIndex].m_CurrentFireDamage.nValue[1] = 0;
	Npc[m_nIndex].m_CurrentFireDamage.nValue[2] = 0;
	
	Npc[m_nIndex].m_CurrentColdDamage.nValue[0] = 0;
	Npc[m_nIndex].m_CurrentColdDamage.nValue[1] = 0;
	Npc[m_nIndex].m_CurrentColdDamage.nValue[2] = 0;
	
	Npc[m_nIndex].m_CurrentLightDamage.nValue[0] = 0;
	Npc[m_nIndex].m_CurrentLightDamage.nValue[1] = 0;
	Npc[m_nIndex].m_CurrentLightDamage.nValue[2] = 0;
	
	Npc[m_nIndex].m_CurrentPoisonDamage.nValue[0] = 0;
	Npc[m_nIndex].m_CurrentPoisonDamage.nValue[1] = 0;
	Npc[m_nIndex].m_CurrentPoisonDamage.nValue[2] = 0;
	
}

void	KPlayer::SetBaseAttackRating()
{
	Npc[m_nIndex].m_AttackRating = PlayerSet.m_cLevelAdd.HasBaseNumerical() ?
		PlayerSet.m_cLevelAdd.GetAttributeValue(KLevelAdd::AttackRating,
			Npc[m_nIndex].m_Series, m_nDexterity) : m_nDexterity * 4 - 28;
}

void	KPlayer::SetBaseDefence()
{
	Npc[m_nIndex].m_Defend = PlayerSet.m_cLevelAdd.HasBaseNumerical() ?
		PlayerSet.m_cLevelAdd.GetAttributeValue(KLevelAdd::DefenceRating,
			Npc[m_nIndex].m_Series, m_nDexterity) : m_nDexterity >> 2;
}

void	KPlayer::SetBaseResistData()
{
	// 当前客户端702140将角色基础抗性全部设为0，等级不再附加旧五行抗性。
	Npc[m_nIndex].m_FireResist = 0;
	Npc[m_nIndex].m_EarthResist = 0;
	Npc[m_nIndex].m_CurrentEarthResist = 0;
	Npc[m_nIndex].m_ColdResist = 0;
	Npc[m_nIndex].m_PoisonResist = 0;
	Npc[m_nIndex].m_LightResist = 0;
	Npc[m_nIndex].m_PhysicsResist = 0;
	Npc[m_nIndex].m_FireResistMax		= BASE_FIRE_RESIST_MAX;
	Npc[m_nIndex].m_EarthResistMax = BASE_FIRE_RESIST_MAX;
	Npc[m_nIndex].m_CurrentEarthResistMax = Npc[m_nIndex].m_EarthResistMax;
	Npc[m_nIndex].m_ColdResistMax		= BASE_COLD_RESIST_MAX;
	Npc[m_nIndex].m_PoisonResistMax		= BASE_POISON_RESIST_MAX;
	Npc[m_nIndex].m_LightResistMax		= BASE_LIGHT_RESIST_MAX;
	Npc[m_nIndex].m_PhysicsResistMax	= BASE_PHYSICS_RESIST_MAX;
}

void	KPlayer::SetBaseSpeedAndRadius()
{
	Npc[m_nIndex].m_WalkSpeed = BASE_WALK_SPEED;
	Npc[m_nIndex].m_RunSpeed = BASE_RUN_SPEED;
	// 当前客户端782030/77F7A0：出招速度是加成百分比，基础为0。
	Npc[m_nIndex].m_AttackSpeed = 0;
	Npc[m_nIndex].m_CastSpeed = 0;
	Npc[m_nIndex].m_VisionRadius = BASE_VISION_RADIUS;
	Npc[m_nIndex].m_HitRecover = BASE_HIT_RECOVER;
}

#ifndef _SERVER
//客户端版本
void KPlayer::DialogNpc(int nIndex)
{
	if (nIndex > 0 && Npc[nIndex].m_Index > 0)
	{
		if (Npc[nIndex].ActionScript[0])
		{
			ExecuteScript(Npc[nIndex].m_ActionScriptID,"main","");
		}
		else
		{
			PLAYER_DIALOG_NPC_COMMAND DialogNpcCmd;
			DialogNpcCmd.nNpcId = Npc[nIndex].m_dwID;
			DialogNpcCmd.ProtocolType = c2s_dialognpc;		
			if (g_pClient)
				g_pClient->SendPackToServer(&DialogNpcCmd, sizeof(PLAYER_DIALOG_NPC_COMMAND));
			
		}
	}
}
#endif

#ifndef _SERVER
void KPlayer::CheckObject(int nIdx)
{
/*	enum	// 物件类型
{
Obj_Kind_MapObj = 0,		// 地图物件，主要用于地图动画
Obj_Kind_Body,				// npc 的尸体
Obj_Kind_Box,				// 宝箱
Obj_Kind_Item,				// 掉在地上的装备
Obj_Kind_Money,				// 掉在地上的钱
Obj_Kind_LoopSound,			// 循环音效
Obj_Kind_RandSound,			// 随机音效
Obj_Kind_Light,				// 光源（3D模式中发光的东西）
Obj_Kind_Door,				// 门类
Obj_Kind_Trap,				// 陷阱
Obj_Kind_Prop,				// 小道具，可重生
Obj_Kind_Num,				// 物件的种类数
};*/
	
	switch(Object[nIdx].m_nKind)
	{
	case Obj_Kind_Item:
	case Obj_Kind_Money:
		PickUpObj(nIdx);
		Npc[m_nIndex].m_nObjectIdx = 0;
		break;
	case Obj_Kind_Box:
	case Obj_Kind_Door:
	case Obj_Kind_Trap:
	case Obj_Kind_Prop:
		this->ObjMouseClick(nIdx);
		Npc[m_nIndex].m_nObjectIdx = 0;
		break;
	default:
		break;
	}
	m_nObjectIdx = 0;
	m_nPickObjectIdx = 0;
}
#endif

#ifndef _SERVER
void KPlayer::DrawSelectInfo()
{
	if (m_nIndex <= 0)
		return;
	
	if (m_nPeapleIdx)
	{
		//		Npc[m_nPeapleIdx].DrawBorder();
		if (Npc[m_nPeapleIdx].m_Kind == kind_player)
		{
			if (!NpcSet.CheckShowName())
			{
				Npc[m_nPeapleIdx].PaintInfo(Npc[m_nPeapleIdx].GetNpcPate(), true);
			}
		}
		else if (Npc[m_nPeapleIdx].m_Kind == kind_dialoger)
		{
			if (!NpcSet.CheckShowName())
			{
				Npc[m_nPeapleIdx].PaintInfo(Npc[m_nPeapleIdx].GetNpcPate(), true);
			}
		}
		else
		{
			Npc[m_nPeapleIdx].DrawBlood();
		}
		
		return;
	}
	if (m_nObjectIdx)
	{
		if (!ObjSet.CheckShowName())
			Object[m_nObjectIdx].DrawInfo();
		//		Object[m_nObjectIdx].DrawBorder();
		return;
	}
}
#endif

#ifndef _SERVER
void KPlayer::GetEchoDamage(int* nMin, int* nMax, int nType)
{
	int nSkillId;
	*nMin = 0;
	*nMax = 0;
	
	if (m_nIndex <= 0 || m_nIndex >= MAX_NPC 
		|| nType < 0 || nType > 1 
		|| NULL == nMin || NULL == nMax)
		return;
	
	nSkillId = (0 == nType)?m_nLeftSkillID:m_nRightSkillID;
	int nLevel = Npc[m_nIndex].m_SkillList.GetCurrentLevel(nSkillId);
	
	if (nSkillId <= 0 ||nLevel <= 0 || nLevel >= MAX_SKILLLEVEL)
		return;
	
	KMagicAttrib*	pMagicData = NULL;
	
	KSkill * pOrdinSkill = (KSkill *) g_SkillManager.GetSkill(nSkillId, nLevel);
	if (!pOrdinSkill) 
        return ;

	switch(pOrdinSkill->GetSkillStyle())
	{
	case SKILL_SS_Missles:			//	子弹类		本技能用于发送子弹类
	case SKILL_SS_Melee:
	case SKILL_SS_InitiativeNpcState:	//	主动类		本技能用于改变当前Npc的主动状态
	case SKILL_SS_PassivityNpcState:		//	被动类		本技能用于改变Npc的被动状态
		{
		}
		break;
	default:
		return;
	}
	
	BOOL	bIsPhysical = pOrdinSkill->IsPhysical();

	
	pMagicData = pOrdinSkill->GetDamageAttribs();
	
	if (!pMagicData)
		return;
	
	
	
	int nMinNpcDamage = Npc[m_nIndex].m_PhysicsDamage.nValue[0] + Npc[m_nIndex].m_CurrentAddPhysicsDamage;
	int nMaxNpcDamage = Npc[m_nIndex].m_PhysicsDamage.nValue[2] + Npc[m_nIndex].m_CurrentAddPhysicsDamage;
	// Skip attackrating
	pMagicData++;
	// Skip ignoredefense
	pMagicData++;
	// Calc physics damage
	if (magic_physicsenhance_p == pMagicData->nAttribType)
	{
		*nMin += nMinNpcDamage * (100 + pMagicData->nValue[0]) / 100;
		*nMax += nMaxNpcDamage * (100 + pMagicData->nValue[0]) / 100;
		
	}
	else if (magic_physicsdamage_v == pMagicData->nAttribType)
	{
		*nMin += pMagicData->nValue[0];
		*nMax += pMagicData->nValue[2];
	}
	else if (bIsPhysical)
	{
		*nMin += nMinNpcDamage;
		*nMax += nMaxNpcDamage;
	}
	if (bIsPhysical)
	{
		*nMin += nMinNpcDamage * Npc[m_nIndex].m_CurrentPhysicsEnhance / 100;
		*nMax += nMaxNpcDamage * Npc[m_nIndex].m_CurrentPhysicsEnhance / 100;
	}
	pMagicData++;
	// Calc cold damage
	if (magic_colddamage_v == pMagicData->nAttribType)
	{
		*nMin += pMagicData->nValue[0];
		*nMax += pMagicData->nValue[2];
	}
	if (bIsPhysical)
	{
		*nMin += Npc[m_nIndex].m_CurrentColdDamage.nValue[0];
		*nMax += Npc[m_nIndex].m_CurrentColdDamage.nValue[2];
	}
	pMagicData++;
	// Calc fire damage
	if (magic_firedamage_v == pMagicData->nAttribType)
	{
		*nMin += pMagicData->nValue[0];
		*nMax += pMagicData->nValue[2];
	}
	if (bIsPhysical)
	{
		*nMin += Npc[m_nIndex].m_CurrentFireDamage.nValue[0];
		*nMax += Npc[m_nIndex].m_CurrentFireDamage.nValue[2];
	}
	pMagicData++;
	// Calc lighting damage
	if (magic_lightingdamage_v == pMagicData->nAttribType)
	{
		*nMin += pMagicData->nValue[0];
		*nMax += pMagicData->nValue[2];
	}
	if (bIsPhysical)
	{
		*nMin += Npc[m_nIndex].m_CurrentLightDamage.nValue[0];
		*nMax += Npc[m_nIndex].m_CurrentLightDamage.nValue[2];
	}
	pMagicData++;
	// Calc poison damage
	if (magic_poisondamage_v == pMagicData->nAttribType)
	{
		if (pMagicData->nValue[2] > 0)
		{
			int nPoisonDamage = (pMagicData->nValue[0] * pMagicData->nValue[1] / pMagicData->nValue[2]);
			*nMin += nPoisonDamage;
			*nMax += nPoisonDamage;
		}
	}
	if (bIsPhysical)
	{
		if (Npc[m_nIndex].m_CurrentPoisonDamage.nValue[2] > 0)
		{
			int nPoisonDamage = (Npc[m_nIndex].m_CurrentPoisonDamage.nValue[0]
				* Npc[m_nIndex].m_CurrentPoisonDamage.nValue[1] 
				/ Npc[m_nIndex].m_CurrentPoisonDamage.nValue[2]);
			*nMin += nPoisonDamage;
			*nMax += nPoisonDamage;
		}
	}
	pMagicData++;
	// Calc magic damage
	if (magic_magicdamage_v == pMagicData->nAttribType)
	{
		*nMin += pMagicData->nValue[0];
		*nMax += pMagicData->nValue[2];
	}
}
#endif
void KPlayer::SetNpcDamageAttrib()
{
	SetNpcPhysicsDamage();
}

#ifdef _SERVER
void KPlayer::TobeExchangeServer(DWORD dwMapID, int nX, int nY)
{
	if (!m_dwID || m_nNetConnectIdx == -1)
		return;
	
	m_sExchangePos.m_dwMapID = dwMapID;
	m_sExchangePos.m_nX = nX;
	m_sExchangePos.m_nY = nY;
	m_bExchangeServer = TRUE;
}
#endif

/*
#ifdef _SERVER
void KPlayer::UpdateEnterGamePos(DWORD dwSubWorldID, int nX, int nY, int nFightMode)
{
	TRoleData* pData = (TRoleData *)&m_SaveBuffer;
	pData->BaseInfo.cFightMode = nFightMode;
	pData->BaseInfo.cUseRevive = 0;
	pData->BaseInfo.ientergameid = dwSubWorldID;
	pData->BaseInfo.ientergamex = nX;
	pData->BaseInfo.ientergamey = nY;
}
#endif
*/

#ifdef _SERVER
BOOL KPlayer::IsExchangingServer()
{
	return m_bExchangeServer;
}
#endif

#ifdef _SERVER
void KPlayer::SetLastNetOperationTime(int nTime)
{
	if (m_nNetConnectIdx == -1 || m_dwID == 0 || m_nIndex <= 0)
		return;
	
	m_nLastNetOperationTime = nTime;
	if (m_bSleepMode)
	{
		m_bSleepMode = FALSE;
		NPC_SLEEP_SYNC	SleepSync;
		SleepSync.ProtocolType = s2c_npcsleepmode;
		SleepSync.bSleep = m_bSleepMode;
		SleepSync.NpcID = Npc[m_nIndex].m_dwID;
		Npc[m_nIndex].SendDataToNearRegion(&SleepSync, sizeof(NPC_SLEEP_SYNC));
	}
}
#endif

#ifdef _SERVER
BOOL	KPlayer::CreateTong(int nCamp, char *lpszTongName)
{
	return this->m_cTong.Create(nCamp, lpszTongName);
}
#endif

#ifdef _SERVER
int KPlayer::CheckRepairItem(DWORD dwItemID, int* pnCost)
{
	if (!pnCost || !g_pServer || m_nNetConnectIdx < 0 || m_nIndex <= 0 || m_nIndex >= MAX_NPC ||
		!m_bFinishLoading || m_bExchangeServer || CheckTrading() ||
		Npc[m_nIndex].m_CurrentLife <= 0 || Npc[m_nIndex].m_Doing == do_death ||
		Npc[m_nIndex].m_Doing == do_revive)
		return 0;
	int nIdx = m_ItemList.SearchID(dwItemID);
	if (nIdx <= 0 || nIdx >= MAX_ITEM)
		return 0;
	int nList = m_ItemList.FindSame(nIdx);
	if (!nList || m_ItemList.m_Items[nList].nPlace == pos_buyback)
		return 0;
	int nMaxDur = Item[nIdx].GetMaxDurability();
	int nDur = Item[nIdx].GetDurability();
	if (nDur < 0 || nMaxDur <= 0 || nDur >= nMaxDur)
		return 0;
	*pnCost = Item[nIdx].GetRepairPrice();
	if (*pnCost <= 0 || m_ItemList.GetEquipmentMoney() < *pnCost)
		return 0;
	return nIdx;
}

BOOL KPlayer::RepairItem(DWORD dwItemID)
{
	int nCost = 0;
	int nIdx = CheckRepairItem(dwItemID, &nCost);
	if (!nIdx || !Pay(nCost))
		return FALSE;
	int nList = m_ItemList.FindSame(nIdx);
	int nMaxDur = Item[nIdx].GetMaxDurability();
	int nDur = Item[nIdx].GetDurability();

	// 费用与物品归属均已确认，后面只恢复原物品耐久，不重新生成装备。
	Item[nIdx].SetDurability(nMaxDur);
	if (nDur == 0 && m_ItemList.m_Items[nList].nPlace == pos_equip)
	{
		UpdataCurData();
		SetNpcDamageAttrib();
	}
	ITEM_DURABILITY_CHANGE IDC;
	IDC.ProtocolType = s2c_itemdurabilitychange;
	IDC.dwItemID = dwItemID;
	IDC.nChange = nMaxDur - nDur;
	g_pServer->PackDataToClient(m_nNetConnectIdx, &IDC, sizeof(IDC));
	m_ulLastSaveTime = 0;
	return TRUE;
}
#endif

#ifdef _SERVER
void KPlayer::SetExtPoint(int nPoint, int nChangePoint)
{
	m_nExtPoint = nPoint;
	m_nChangeExtPoint = nChangePoint;
}

int KPlayer::GetExtPoint()
{
	return m_nExtPoint;
}

BOOL KPlayer::PayExtPoint(int nPoint)
{
	if (m_nExtPoint < nPoint)
		return FALSE;

	m_nExtPoint -= nPoint;
	m_nChangeExtPoint += nPoint;
	return TRUE;
}

int KPlayer::GetExtPointChanged()
{
	return m_nChangeExtPoint;
}
#endif
// 物品相应的操作：
//     获得物品：1、从地上拣物品 2、脚本控制直接给 3、交易 4、player 之间赠
//               送(通过交易实现)
//         客户端鼠标点在物件上，然后客户端通过物件得出物品id、应该出现在装备栏或者
//         物品栏的位置或者跟随鼠标的计算，把计算结果发给服务器；服务器收到后首先判
//         断玩家与物品的位置关系，然后检查客户端的计算结果是否正确，然后进行相应的
//         处理，把处理结果发给客户端
//     物品的位置调整：客户端处理好物品来源位置、鼠标上物品目的位置，然后发给服务器，
//     服务器确认后通知客户端最终确定的操作（如果成功，把协议原样发回去）；如果有数
//     值等其他变化，另外通知客户端；
//     使用物品：1、吃药 2、装备（鼠标右键点击）
//         客户端向服务器端申请吃什么位置的药，同时客户端的相应数值先作相应变化，服
//         务器收到客户端申请后，处理完相应数据，通过player同步的方式通知客户端数据
//         的变化；
//         装备：鼠标右键点在一个装备上，自动处理装备上、卸下的位置信息，发给服务器，
//         服务器处理完后原样发回来；

// 交易的处理还没有

#ifdef _SERVER
BOOL KPlayer::UseSkillBook(int nItem)
{
	if (nItem <= 0 || nItem >= MAX_ITEM || Item[nItem].GetGenre() != item_skillbook)
		return FALSE;
	KItem& Book = Item[nItem];
	int nSkill = Book.GetParticular();
	KSkillList& List = Npc[m_nIndex].m_SkillList;
	int nIndex = List.FindSame(nSkill);
	const PLAYER_SKILL_RULE* pRule = g_SkillManager.GetPlayerRule(nSkill);
	char szMessage[256];
	if (!nIndex || !pRule || !List.CanLearnPlayerSkill(nSkill))
	{
		sprintf(szMessage, "当前职业、人物等级或前置技能不满足学习条件。");
		KPlayerChat::SendSystemInfo(1, m_nPlayerIndex, "技能", szMessage, strlen(szMessage));
		return FALSE;
	}
	int nBooks = 1;
	BOOL bAdvanced = List.IsPlayerSkillLearned(nSkill);
	if (bAdvanced)
	{
		int nLevel = List.GetLevel(nSkill);
		if (nLevel < 10 || nLevel >= 13 || nLevel >= pRule->MaxLevel)
		{
			sprintf(szMessage, "该技能已学会；1至10级通过打怪修炼，13级后通过装备或限时道具提升。");
			KPlayerChat::SendSystemInfo(1, m_nPlayerIndex, "技能", szMessage, strlen(szMessage));
			return FALSE;
		}
		nBooks = nLevel - 9;
		if (m_ItemList.CountNormalItem(item_materials, 290, 0, 0) < 1)
		{
			sprintf(szMessage, "提升10级以后的技能需要神兽之羽和对应技能书。");
			KPlayerChat::SendSystemInfo(1, m_nPlayerIndex, "技能", szMessage, strlen(szMessage));
			return FALSE;
		}
	}
	int nDetail = Book.GetDetailType();
	int nItemLevel = Book.GetLevel();
	if (m_ItemList.CountNormalItem(item_skillbook, nDetail, nSkill, nItemLevel, TRUE) < nBooks)
	{
		sprintf(szMessage, "本次升级需要%d本对应技能书。", nBooks);
		KPlayerChat::SendSystemInfo(1, m_nPlayerIndex, "技能", szMessage, strlen(szMessage));
		return FALSE;
	}
	// 主线程内先完整校验所有材料，再扣除并更新技能，不把消耗留到客户端确认。
	if (!m_ItemList.ConsumeNormalItem(item_skillbook, nDetail, nSkill, nItemLevel, nBooks, TRUE))
		return FALSE;
	if (bAdvanced && !m_ItemList.ConsumeNormalItem(item_materials, 290, 0, 0, 1))
		return FALSE;
	if (!List.LearnPlayerSkill(nSkill))
		return FALSE;
	KSkill* pSkill = (KSkill*)g_SkillManager.GetSkill(nSkill, List.GetCurrentLevel(nSkill));
	sprintf(szMessage, "%s已提升至%d级。", pSkill ? pSkill->GetSkillName() : "技能", List.GetLevel(nSkill));
	KPlayerChat::SendSystemInfo(1, m_nPlayerIndex, "技能", szMessage, strlen(szMessage));
	SendCurNormalSyncData();
	return TRUE;
}


#endif

#ifdef _SERVER
void KPlayer::CompoundMessage(const char* pszMessage)
{
	PLAYER_SCRIPTACTION_SYNC Info;
	ZeroMemory(&Info, sizeof(Info));
	Info.m_bUIId = UI_MSGINFO;
	Info.m_bParam2 = 1;
	g_StrCpyLen(Info.m_pContent, pszMessage, sizeof(Info.m_pContent));
	Info.m_nBufferLen = strlen(Info.m_pContent);
	DoScriptAction(&Info);
}

BOOL KPlayer::CanCompoundItems()
{
	if (!m_bFinishLoading || m_nIndex <= 0 || m_nIndex >= MAX_NPC ||
		CheckTrading() || m_bExchangeServer || m_ItemList.Hand() ||
		Npc[m_nIndex].m_Doing == do_death || Npc[m_nIndex].m_CurrentLife <= 0 ||
		!m_dwCompoundNpcID || Npc[m_nIndex].m_SubWorldIndex != m_nCompoundWorld)
		return FALSE;
	int nNpc = FindAroundNpc(m_dwCompoundNpcID);
	if (nNpc <= 0 || nNpc >= MAX_NPC || Npc[nNpc].m_Kind != kind_dialoger ||
		Npc[nNpc].m_SubWorldIndex != m_nCompoundWorld ||
		Npc[nNpc].m_ActionScriptID != m_dwCompoundScriptID ||
		NpcSet.GetDistance(nNpc, m_nIndex) > Npc[nNpc].m_DialogRadius * 2)
		return FALSE;
	return TRUE;
}

BOOL KPlayer::OpenItemCompound(BOOL bNewWindow, const char* pszFunction, int nMode, int nDisplayRate)
{
	if (nMode < 0 || nMode > 2 || nDisplayRate < 0 || nDisplayRate > 100 || bNewWindow && nMode != 0)
		return FALSE;
	m_nCompoundMode = nMode;
	m_dwCompoundNpcID = 0;
	m_szCompoundFunction[0] = 0;
	if (m_nPeapleIdx <= 0 || m_nPeapleIdx >= MAX_NPC ||
		m_nIndex <= 0 || m_nIndex >= MAX_NPC)
		return FALSE;
	if (!pszFunction || !pszFunction[0] || strlen(pszFunction) >= sizeof(m_szCompoundFunction))
		return FALSE;
	for (const char* p = pszFunction; *p; p++)
	{
		if (!(*p >= 'a' && *p <= 'z') && !(*p >= 'A' && *p <= 'Z') &&
			!(*p >= '0' && *p <= '9') && *p != '_')
			return FALSE;
	}
	strcpy(m_szCompoundFunction, pszFunction);
	m_dwCompoundNpcID = Npc[m_nPeapleIdx].m_dwID;
	m_dwCompoundScriptID = Npc[m_nPeapleIdx].m_ActionScriptID;
	m_nCompoundWorld = Npc[m_nIndex].m_SubWorldIndex;
	if (!CanCompoundItems())
	{
		m_dwCompoundNpcID = 0;
		CompoundMessage("当前无法打开操作窗口，请放下鼠标物品并检查角色状态。");
		return FALSE;
	}
	if (bNewWindow)
	{
		// 20261106实录，赤松子“合成物品(新)”打开合成强化窗口。
		BYTE byOpen[] = {0xF8, 4, 0, 0x73, 0x90};
		g_pServer->PackDataToClient(m_nNetConnectIdx, byOpen, sizeof(byOpen));
	}
	else
	{
		PLAYER_SCRIPTACTION_SYNC Info;
		ZeroMemory(&Info, sizeof(Info));
		Info.m_bUIId = UI_COMPOUND;
		// UIAction 8读取packet+9窗口模式，通用结构对应OptionNum。
		Info.m_bOptionNum = (BYTE)nMode;
		Info.m_bParam1 = (BYTE)nDisplayRate;
		Info.m_bParam2 = 1;
		DoScriptAction(&Info);
	}
	return TRUE;
}

#endif

#ifdef _SERVER
static DWORD GetPetFunctionScript()
{
	// 挂接配置指定的独立宠物技能脚本；资源缺失或Lua失败时不回退到硬编码规则。
	static DWORD dwScript = 0;
	static BOOL bLoaded = FALSE;
	if (!bLoaded)
	{
		bLoaded = TRUE;
		KIniFile Settings;
		char szScript[MAX_PATH] = {0};
		if (Settings.Load("\\settings\\pet.ini"))
			Settings.GetString("Normal", "FunctionScript", "", szScript, sizeof(szScript));
		if (szScript[0] == '\\' && !strstr(szScript, "..") && !strchr(szScript, ':'))
		{
			if (g_GetScript(szScript) || ReLoadScript(szScript))
				dwScript = g_FileName2Id(szScript);
			else
				g_DebugLog("[PetScript] Unable to load FunctionScript %s", szScript);
		}
		else
			g_DebugLog("[PetScript] Missing or invalid FunctionScript in settings/pet.ini");
	}
	return dwScript;
}

int KPlayer::CallPetFunction(const char* pszFunction, DWORD dwParameter, BOOL bItemAction) const
{
	DWORD dwScript = GetPetFunctionScript();
	int nResult = 0;
	if (!dwScript || !g_CallPlayerScript(m_nPlayerIndex, dwScript, pszFunction,
		dwParameter, &nResult, bItemAction))
		return 0;
	return nResult;
}

BOOL KPlayer::CallPetEvent(const char* pszFunction, int nTargetNpc, int nDamage)
{
	if (!pszFunction || !m_bFinishLoading || m_nNetConnectIdx < 0 || m_bExchangeServer ||
		m_nPlayerIndex <= 0 || m_nPlayerIndex >= MAX_PLAYER || m_nIndex <= 0 ||
		m_nIndex >= MAX_NPC || CheckTrading())
		return FALSE;
	KNpc& Owner = Npc[m_nIndex];
	if (!Owner.IsPlayer() || Owner.GetPlayerIdx() != m_nPlayerIndex ||
		Owner.m_SubWorldIndex < 0 || Owner.m_RegionIndex < 0 || Owner.m_bExchangeServer ||
		nTargetNpc < 0 || nTargetNpc >= MAX_NPC || nDamage < 0)
		return FALSE;
	if (nTargetNpc && (Npc[nTargetNpc].m_RegionIndex < 0 ||
		Npc[nTargetNpc].m_SubWorldIndex != Owner.m_SubWorldIndex))
		return FALSE;
	DWORD dwScript = GetPetFunctionScript();
	return dwScript && g_CallPetEventScript(m_nPlayerIndex, dwScript, pszFunction, nTargetNpc, nDamage);
}

BOOL KPlayer::IsPetFunctionActive(int nFunction) const
{
	return nFunction >= 0 && nFunction < 5 &&
		CallPetFunction("PetFunctionEnabled", nFunction) == 1;
}

void KPlayer::SendPetItemNotice(const char* pszName, const char* pszColor, BOOL bSold)
{
	if (!g_pServer || m_nNetConnectIdx < 0 || !pszName || !pszColor)
		return;
	int nName = (int)strlen(pszName);
	int nColor = (int)strlen(pszColor);
	GAME_PET_ITEM_NOTICE_SYNC Notice;
	if (nName + nColor + 2 > sizeof(Notice.Content))
		return;
	ZeroMemory(&Notice, sizeof(Notice));
	Notice.ProtocolType = 0x91;
	Notice.MessageID = bSold ? 0x46 : 0x45;
	memcpy(Notice.Content, pszName, nName);
	memcpy(Notice.Content + nName + 1, pszColor, nColor);
	Notice.Length = (WORD)(offsetof(GAME_PET_ITEM_NOTICE_SYNC, Content) + nName + nColor + 1);
	g_pServer->PackDataToClient(m_nNetConnectIdx, &Notice, Notice.Length + 1);
}

BOOL KPlayer::CanPetPickItem(int nItem) const
{
	return nItem > 0 && nItem < MAX_ITEM && Item[nItem].GetID() &&
		CallPetFunction("PetCanPickItem", Item[nItem].GetID()) == 1;
}

BOOL KPlayer::CanPetSellItem(int nItem) const
{
	return nItem > 0 && nItem < MAX_ITEM && Item[nItem].GetID() &&
		CallPetFunction("PetCanSellItem", Item[nItem].GetID()) == 1;
}

void KPlayer::ActivePetPickup()
{
	if (!m_bFinishLoading || m_bExchangeServer || !IsPetFunctionActive(0) ||
		m_nIndex <= 0 || m_nIndex >= MAX_NPC || CheckTrading())
		return;
	KNpc& Owner = Npc[m_nIndex];
	if (Owner.m_SubWorldIndex < 0 || Owner.m_SubWorldIndex >= MAX_SUBWORLD ||
		Owner.m_RegionIndex < 0 || Owner.m_bExchangeServer ||
		Owner.m_Doing == do_death || Owner.m_Doing == do_revive)
		return;
	DWORD dwNow = g_SubWorldSet.GetGameTime();
	int nInterval = CallPetFunction("PetPickupInterval");
	if (nInterval <= 0 || dwNow - m_dwPetPickupTime < (DWORD)nInterval)
		return;
	m_dwPetPickupTime = dwNow;
	KRegion& Region = SubWorld[Owner.m_SubWorldIndex].m_Region[Owner.m_RegionIndex];
	int Regions[9];
	Regions[0] = Owner.m_RegionIndex;
	for (int i = 0; i < 8; i++)
		Regions[i + 1] = Region.m_nConnectRegion[i];
	for (int i = 0; i < 9; i++)
	{
		if (Regions[i] < 0)
			continue;
		KRegion& Nearby = SubWorld[Owner.m_SubWorldIndex].m_Region[Regions[i]];
		KIndexNode* pNode = (KIndexNode*)Nearby.m_ObjList.GetHead();
		while (pNode)
		{
			int nObject = pNode->m_nIndex;
			pNode = (KIndexNode*)pNode->GetNext();
			if (nObject <= 0 || nObject >= MAX_OBJECT ||
				(Object[nObject].m_nKind != Obj_Kind_Item && Object[nObject].m_nKind != Obj_Kind_Money))
				continue;
			GAME_PICKUP_COMMAND Command;
			ZeroMemory(&Command, sizeof(Command));
			Command.ObjectId = Object[nObject].m_nID;
			Command.Place = pos_equiproom;
			// 使用原拾取范围、归属和完整入包检查；满包但能叠入已有物品时仍可拾取。
			if (ServerPickUpItem((BYTE*)&Command, TRUE))
				return;
		}
	}
}

void KPlayer::ActivePetRepair()
{
	// C++只枚举真实穿戴物品并派发事件；触发阈值、费用检查和提示由Lua决定。
	if (!m_bFinishLoading || m_bExchangeServer || !g_pServer || m_nNetConnectIdx < 0 ||
		!m_Pet.Type || m_nIndex <= 0 || m_nIndex >= MAX_NPC || CheckTrading())
		return;
	KNpc& Owner = Npc[m_nIndex];
	if (Owner.m_SubWorldIndex < 0 || Owner.m_SubWorldIndex >= MAX_SUBWORLD ||
		Owner.m_RegionIndex < 0 || Owner.m_bExchangeServer || Owner.m_CurrentLife <= 0 ||
		Owner.m_Doing == do_death || Owner.m_Doing == do_revive)
		return;
	for (int i = 0; i < itempart_num; i++)
	{
		int nItem = m_ItemList.m_EquipItem[i];
		if (nItem <= 0 || nItem >= MAX_ITEM || !Item[nItem].GetID())
			continue;
		int nList = m_ItemList.FindSame(nItem);
		if (!nList || m_ItemList.m_Items[nList].nPlace != pos_equip ||
			m_ItemList.m_Items[nList].nX != i)
			continue;
		CallPetFunction("PetRepairItem", Item[nItem].GetID(), TRUE);
	}
}

BOOL KPlayer::IsValidPetType(int nType) const
{
	if (nType <= 0 || nType > 127)
		return FALSE;
	KTabFile Pets;
	if (!Pets.Load("\\settings\\pets.txt") || nType + 1 > Pets.GetHeight())
		return FALSE;
	int nTemplate = 0;
	Pets.GetInteger(nType + 1, "index", 0, &nTemplate);
	char szType[64];
	Pets.GetString(nType + 1, "Type", "", szType, sizeof(szType));
	return nTemplate > 0 && szType[0] && strcmp(szType, "废") != 0;
}

BOOL KPlayer::CreatePet(const char* pszName, int nType, int nHonor, int nColor)
{
	if (m_Pet.Type || !pszName || !pszName[0] || strlen(pszName) >= sizeof(m_Pet.Name) ||
		!IsValidPetType(nType) || nHonor < 1 || nHonor > 100 || nColor < 0 || nColor > 255)
		return FALSE;
	BYTE OwnedTypes[sizeof(m_Pet.OwnedTypes)];
	memcpy(OwnedTypes, m_Pet.OwnedTypes, sizeof(OwnedTypes));
	ZeroMemory(&m_Pet, sizeof(m_Pet));
	memcpy(m_Pet.OwnedTypes, OwnedTypes, sizeof(OwnedTypes));
	m_Pet.OwnedTypes[nType / 8] |= (BYTE)(1 << (nType % 8));
	m_Pet.AttributeSources[0] = (BYTE)nType;
	m_Pet.Type = (BYTE)nType;
	m_Pet.Honor = (BYTE)nHonor;
	m_Pet.Color = (BYTE)nColor;
	m_Pet.Released = 1;
	strcpy(m_Pet.Name, pszName);
	KIniFile Defaults;
	if (Defaults.Load("\\settings\\pet.ini"))
	{
		const char* PickKeys[] = {"NewPetAutoPickNotWriteEquip", "NewPetAutoPickNotBlueEquip",
			"NewPetAutoPickNotAddMagicEquip", "NewPetAutoPickNotMatEquip",
			"NewPetAutoPickNotMedicineEquip", "NewPetAutoPickNotSkillBook"};
		for (int i = 0; i < sizeof(PickKeys) / sizeof(PickKeys[0]); i++)
		{
			int nValue = 0;
			Defaults.GetInteger("Normal", (char*)PickKeys[i], 0, &nValue);
			if (nValue)
				m_Pet.PickMask |= 1 << i;
		}
		int nWhite, nBlue, nLevel, nMagicCount;
		Defaults.GetInteger("Normal", "NewPetAutoSoldNotWhiteEquip", 0, &nWhite);
		Defaults.GetInteger("Normal", "NewPetAutoSoldNotBlueEquip", 0, &nBlue);
		Defaults.GetInteger("Normal", "NewPetAutoSoldNotEquipLevel", 0, &nLevel);
		Defaults.GetInteger("Normal", "NewPetAutoSoldNotEquipMagicNum", 0, &nMagicCount);
		m_Pet.SellMask = (nWhite ? 1 : 0) | (nBlue ? 2 : 0) |
			((max(0, min(nLevel, 255))) << 8) | ((max(0, min(nMagicCount, 255))) << 16);
	}
	return TRUE;
}

BOOL KPlayer::SetPetType(int nType)
{
	if (!m_Pet.Type || !IsValidPetType(nType))
		return FALSE;
	m_Pet.Type = (BYTE)nType;
	m_Pet.OwnedTypes[nType / 8] |= (BYTE)(1 << (nType % 8));
	m_Pet.AttributeSources[0] = (BYTE)nType;
	m_Pet.AttributeSources[1] = 0;
	return TRUE;
}

BOOL KPlayer::HasPetAppearance(int nType) const
{
	return nType > 0 && nType <= 127 &&
		(m_Pet.OwnedTypes[nType / 8] & (1 << (nType % 8))) != 0;
}

BOOL KPlayer::AddPetAppearance(int nType)
{
	if (!IsValidPetType(nType))
		return FALSE;
	m_Pet.OwnedTypes[nType / 8] |= (BYTE)(1 << (nType % 8));
	return TRUE;
}

BOOL KPlayer::SetPetName(const char* pszName)
{
	if (!m_Pet.Type || !pszName || !pszName[0] || strlen(pszName) >= sizeof(m_Pet.Name))
		return FALSE;
	char szName[sizeof(m_Pet.Name)] = {};
	strcpy(szName, pszName);
	memcpy(m_Pet.Name, szName, sizeof(m_Pet.Name));
	return TRUE;
}

BOOL KPlayer::SelectPetAppearance(int nType, const char* pszName)
{
	if (!m_Pet.Type || !HasPetAppearance(nType) || !IsValidPetType(nType) ||
		(pszName && (!pszName[0] || strlen(pszName) >= sizeof(m_Pet.Name))))
		return FALSE;
	SetPetType(nType);
	if (pszName)
		SetPetName(pszName);
	return TRUE;
}

BOOL KPlayer::SetPetAttributeSources(int nFirstType, int nSecondType)
{
	if (!m_Pet.Type || nFirstType <= 0 || !HasPetAppearance(nFirstType) ||
		!IsValidPetType(nFirstType) || nSecondType < 0 ||
		(nSecondType && (nSecondType == nFirstType || !HasPetAppearance(nSecondType) ||
			!IsValidPetType(nSecondType))))
		return FALSE;
	m_Pet.AttributeSources[0] = (BYTE)nFirstType;
	m_Pet.AttributeSources[1] = (BYTE)nSecondType;
	return TRUE;
}

BOOL KPlayer::IsPetPromote() const
{
	return m_Pet.Type && m_Pet.Immortal.Enabled;
}

int KPlayer::GetPetTalent() const
{
	return IsPetPromote() ? m_Pet.Immortal.Talent : 0;
}

int KPlayer::GetPetLevel() const
{
	return IsPetPromote() ? (int)m_Pet.Immortal.Level : 0;
}

BOOL KPlayer::IsPetAttrFull() const
{
	if (!IsPetPromote())
		return FALSE;
	static const DWORD Caps[3] = {330, 660, 1000};
	const PLAYER_IMMORTAL_PET_DATA& State = m_Pet.Immortal;
	return State.Talent < 3 && State.Strength + State.Dexterity + State.Constitution + State.Intellect >= Caps[State.Talent];
}

BOOL KPlayer::IsValidImmortalPetState(const PLAYER_IMMORTAL_PET_DATA& State) const
{
	if (!State.Enabled)
	{
		PLAYER_IMMORTAL_PET_DATA Empty = {};
		return memcmp(&State, &Empty, sizeof(State)) == 0;
	}
	if (State.Enabled != TRUE || State.Talent > 2 || State.Reserved[0] || State.Reserved[1] ||
		State.Reserved[2] || !State.Level || State.Level > 0x7fffffff || State.Rebirth > 255 ||
		State.Exp > 0x7fffffff || State.NextExp > 0x7fffffff || (State.Exp && State.Exp > State.NextExp))
		return FALSE;
	static const DWORD Caps[3] = {330, 660, 1000};
	ULONGLONG ullTotal = (ULONGLONG)State.Strength + State.Dexterity + State.Constitution + State.Intellect;
	return ullTotal <= Caps[State.Talent];
}

BOOL KPlayer::IsValidImmortalPetGrowth(const PLAYER_IMMORTAL_PET_DATA& State, const PLAYER_IMMORTAL_GROWTH_DATA& Growth) const
{
	if (!Growth.Version)
	{
		PLAYER_IMMORTAL_GROWTH_DATA Empty = {};
		return memcmp(&Growth, &Empty, sizeof(Empty)) == 0;
	}
	return State.Enabled && State.Level <= 35 && Growth.Version == 1 && !Growth.Reserved &&
		Growth.Seed > 0 && Growth.Seed < 2147483647 && Growth.OwnerClass <= 2 &&
		Growth.FinishLevel >= 5 && Growth.FinishLevel <= 35;
}

BOOL KPlayer::SetImmortalPetState(const PLAYER_IMMORTAL_PET_DATA& State)
{
	if (!m_Pet.Type || !IsValidImmortalPetState(State))
		return FALSE;
	m_Pet.Immortal = State;
	return TRUE;
}

int KPlayer::GetPetAttributePercent()
{
	if (!m_nRebirthCount)
		return 100;
	return max(0, min(100, Npc[m_nIndex].m_SkillList.GetPassiveAttributeValue(306)));
}

void KPlayer::ApplyImmortalPetAttributes()
{
	if (!IsPetPromote() || !m_Pet.Released || !m_Pet.Honor)
		return;
	// 与装备的四项基础属性走同一套派生数值重算，不重复增加状态。
	const PLAYER_IMMORTAL_PET_DATA& State = m_Pet.Immortal;
	int nPercent = GetPetAttributePercent();
	ChangeCurStrength((int)(State.Strength * nPercent / 100));
	ChangeCurDexterity((int)(State.Dexterity * nPercent / 100));
	ChangeCurVitality((int)(State.Constitution * nPercent / 100));
	ChangeCurEngergy((int)(State.Intellect * nPercent / 100));
}

void KPlayer::SendImmortalPetData(int nClient, BOOL bFull)
{
	if (!g_pServer || nClient < 0 || nClient != m_nNetConnectIdx || !m_bFinishLoading)
		return;
	PLAYER_IMMORTAL_PET_DATA Current = {};
	if (IsPetPromote())
	{
		Current = m_Pet.Immortal;
		// The client applies mastery (306) to these raw pet attributes itself.
		// Sending already scaled values would apply the percentage twice.
		if (!m_Pet.Released || !m_Pet.Honor)
			Current.Strength = Current.Dexterity = Current.Constitution = Current.Intellect = 0;
	}
	if (m_bImmortalPetInitialized && !m_bImmortalPetRefreshRequired)
	{
		if (memcmp(&Current, &m_LastImmortalPetSync, sizeof(Current)) == 0)
			return;
		PLAYER_IMMORTAL_PET_DATA Previous = m_LastImmortalPetSync;
		Previous.Exp = Current.Exp;
		if (Current.Enabled && memcmp(&Current, &Previous, sizeof(Current)) == 0)
		{
			// DB/6只更新绝对经验；DB/8会触发仙兽界面重新显示。
			BYTE Experience[] = {0xDB, 7, 0, 6, 0, 0, 0, 0};
			memcpy(Experience + 4, &Current.Exp, sizeof(Current.Exp));
			if (SUCCEEDED(g_pServer->PackDataToClient(nClient, Experience, sizeof(Experience))))
				m_LastImmortalPetSync = Current;
			return;
		}
	}
	if (!Current.Enabled && m_bImmortalPetWasEnabled)
	{
		// DB/8 disabled分支不移除旧值，删除时先用确证的DB/12清缓存。
		BYTE Clear[] = {0xDB, 3, 0, 12};
		if (FAILED(g_pServer->PackDataToClient(nClient, Clear, sizeof(Clear))))
			return;
	}
	GAME_IMMORTAL_PET_SYNC Sync = {};
	Sync.ProtocolType = 0xDB;
	Sync.Length = sizeof(Sync) - 1;
	// DB/14首次直接应用；此后必须使用DB/8按旧值扣除、新值增加。
	Sync.Subtype = m_bImmortalPetInitialized ? 8 : 14;
	Sync.Enabled = Current.Enabled ? 1 : 0;
	if (Sync.Enabled)
	{
		Sync.Rebirth = Current.Rebirth;
		Sync.Level = Current.Level;
		Sync.Exp = Current.Exp;
		Sync.NextExp = Current.NextExp;
		Sync.Talent = Current.Talent;
		Sync.Strength = Current.Strength;
		Sync.Dexterity = Current.Dexterity;
		Sync.Constitution = Current.Constitution;
		Sync.Intellect = Current.Intellect;
	}
	if (FAILED(g_pServer->PackDataToClient(nClient, &Sync, sizeof(Sync))))
		return;
	m_LastImmortalPetSync = Current;
	m_bImmortalPetRefreshRequired = FALSE;
	m_bImmortalPetInitialized = TRUE;
	m_bImmortalPetWasEnabled = Sync.Enabled != 0;
}

BOOL KPlayer::SetPetReleased(int nReleased)
{
	if (!m_Pet.Type || (nReleased != 0 && nReleased != 1) || (nReleased && !m_Pet.Honor))
		return FALSE;
	m_Pet.Released = (BYTE)nReleased;
	return TRUE;
}

BOOL KPlayer::SetPetHonor(int nHonor)
{
	if (!m_Pet.Type || nHonor < 0 || nHonor > 100)
		return FALSE;
	m_Pet.Honor = (BYTE)nHonor;
	if (!nHonor)
		m_Pet.Released = 0;
	return TRUE;
}

BOOL KPlayer::SetPetAuthority(int nFunction, int nEnabled)
{
	if (!m_Pet.Type || nFunction < 0 || nFunction >= 5 || (nEnabled != 0 && nEnabled != 1))
		return FALSE;
	WORD wMask = (WORD)(1 << nFunction);
	if (nEnabled)
		m_Pet.Authority |= wMask;
	else
	{
		m_Pet.Authority &= ~wMask;
		m_Pet.Active &= ~wMask;
	}
	return TRUE;
}

void KPlayer::DeletePet()
{
	BYTE OwnedTypes[sizeof(m_Pet.OwnedTypes)];
	memcpy(OwnedTypes, m_Pet.OwnedTypes, sizeof(OwnedTypes));
	if (m_Pet.Type)
		OwnedTypes[m_Pet.Type / 8] &= (BYTE)~(1 << (m_Pet.Type % 8));
	ZeroMemory(&m_Pet, sizeof(m_Pet));
	memcpy(m_Pet.OwnedTypes, OwnedTypes, sizeof(OwnedTypes));
}

void KPlayer::SendPetFunctionData()
{
	if (!g_pServer || m_nNetConnectIdx < 0 || m_nIndex <= 0 || m_nIndex >= MAX_NPC)
		return;
	GAME_PET_FUNCTION_SYNC Sync;
	ZeroMemory(&Sync, sizeof(Sync));
	Sync.ProtocolType = 0xDB;
	Sync.Length = sizeof(Sync) - 1;
	Sync.Subtype = 13;
	Sync.OwnerID = Npc[m_nIndex].m_dwID;
	Sync.Kind = 4;
	Sync.Authority = m_Pet.Authority;
	Sync.Active = m_Pet.Active;
	g_pServer->PackDataToClient(m_nNetConnectIdx, &Sync, sizeof(Sync));
}

BOOL KPlayer::SetPetFunctionActive(int nFunction, int nEnabled)
{
	if (!m_Pet.Type || nFunction < 0 || nFunction >= 5 || (nEnabled != 0 && nEnabled != 1))
		return FALSE;
	WORD wMask = (WORD)(1 << nFunction);
	if (nEnabled && CallPetFunction("PetCanEnableFunction", nFunction) != 1)
		return FALSE;
	if (nEnabled)
		m_Pet.Active |= wMask;
	else
		m_Pet.Active &= ~wMask;
	m_ulLastSaveTime = 0;
	return TRUE;
}

BOOL KPlayer::SetPetFilter(int nSubtype, DWORD dwMask)
{
	if (!m_Pet.Type)
		return FALSE;
	if (nSubtype == 4)
	{
		// 低两位是不卖白装/蓝装，随后两个字节是等级和蓝色属性条数。
		if (dwMask & ~0x00FFFF03UL)
			return FALSE;
		m_Pet.SellMask = dwMask;
	}
	else if (nSubtype == 5)
	{
		// 按当前客户端的十位配置保存，包含拾取分类和记录开关。
		if (dwMask & ~0x000003FFUL)
			return FALSE;
		m_Pet.PickMask = dwMask;
	}
	else
		return FALSE;
	m_ulLastSaveTime = 0;
	return TRUE;
}

void KPlayer::SendPetRemoveData(int nClient)
{
	if (!g_pServer || nClient < 0 || m_nIndex <= 0 || m_nIndex >= MAX_NPC)
		return;
	GAME_PET_SYNC Sync;
	BYTE Buffer[sizeof(Sync) + 1];
	ZeroMemory(Buffer, sizeof(Buffer));
	GAME_PET_SYNC* pSync = (GAME_PET_SYNC*)Buffer;
	pSync->ProtocolType = 0xDB;
	pSync->Length = sizeof(Sync);
	pSync->Subtype = 1;
	pSync->OwnerID = Npc[m_nIndex].m_dwID;
	pSync->TypeAndReleased = (BYTE)(m_Pet.Type << 1);
	pSync->Honor = m_Pet.Honor;
	pSync->Color = m_Pet.Color;
	pSync->PickMask = m_Pet.PickMask;
	pSync->SellMask = m_Pet.SellMask;
	if (SUCCEEDED(g_pServer->PackDataToClient(nClient, Buffer, sizeof(Buffer))) && nClient == m_nNetConnectIdx)
		m_bImmortalPetRefreshRequired = TRUE;
}

void KPlayer::SendPetSyncData(int nClient, BOOL bFull)
{
	if ((!m_Pet.Type && !bFull) || !g_pServer || nClient < 0 || m_nIndex <= 0 || m_nIndex >= MAX_NPC)
		return;
	BYTE Buffer[sizeof(GAME_PET_SYNC) + sizeof(m_Pet.Name)];
	ZeroMemory(Buffer, sizeof(Buffer));
	GAME_PET_SYNC* pSync = (GAME_PET_SYNC*)Buffer;
	pSync->ProtocolType = 0xDB;
	pSync->OwnerID = Npc[m_nIndex].m_dwID;
	pSync->TypeAndReleased = (BYTE)((m_Pet.Type << 1) | m_Pet.Released);
	pSync->Honor = m_Pet.Honor;
	pSync->Color = m_Pet.Color;
	pSync->PickMask = m_Pet.PickMask;
	pSync->SellMask = m_Pet.SellMask;
	if (bFull && m_Pet.Type)
	{
		pSync->Subtype = 0;
		pSync->FunctionAuthority = m_Pet.Authority;
		pSync->FunctionActive = m_Pet.Active;
		int nNameLength = (int)strlen(m_Pet.Name);
		memcpy(Buffer + sizeof(*pSync), m_Pet.Name, nNameLength);
		pSync->Length = (WORD)(sizeof(*pSync) + nNameLength - 1);
		g_pServer->PackDataToClient(nClient, Buffer, pSync->Length + 1);
	}
	// 周期包的两个WORD按正式服保持0；技能按钮由DB/13独立同步。
	// 召出初始化后不再立即追加周期包，避免覆盖初始化阶段的状态。
	if (!bFull || !m_Pet.Type || !m_Pet.Released)
	{
		pSync->Subtype = 1;
		pSync->FunctionAuthority = 0;
		pSync->FunctionActive = 0;
		pSync->Length = sizeof(*pSync);
		Buffer[sizeof(*pSync)] = 0;
		g_pServer->PackDataToClient(nClient, Buffer, pSync->Length + 1);
	}
	if (nClient == m_nNetConnectIdx)
	{
		if (bFull)
			SendPetFunctionData();
		SendImmortalPetData(nClient, bFull);
	}
}

void KPlayer::SyncPetState()
{
	// 仅排队；事务析构同步期间不能重入Lua。
	m_bPetStateDirty = TRUE;
	if (!g_pServer || m_nIndex <= 0 || m_nIndex >= MAX_NPC)
		return;
	// 宠物事务提交后即重算仙兽四属性与派生数值，不能只更新客户端显示。
	UpdataCurData();
	SetNpcPhysicsDamage();
	for (int i = 1; i < MAX_PLAYER; i++)
	{
		if (Player[i].m_nNetConnectIdx < 0 || !Player[i].m_bFinishLoading ||
			Player[i].m_nIndex <= 0 || Player[i].m_nIndex >= MAX_NPC)
			continue;
		KNpc& Observer = Npc[Player[i].m_nIndex];
		KNpc& Owner = Npc[m_nIndex];
		if (Observer.m_SubWorldIndex != Owner.m_SubWorldIndex ||
			(i != m_nPlayerIndex && NpcSet.GetDistance(Player[i].m_nIndex, m_nIndex) > 1200))
			continue;
		SendPetSyncData(Player[i].m_nNetConnectIdx, TRUE);
	}
	// 先由DB/8替换仙兽属性，再同步权威血蓝上限，避免客户端派生值二次累加。
	SendCurNormalSyncData();
	m_ulLastSaveTime = 0;
}

void KPlayer::ClearUseItemContext()
{
	m_dwUseItemScriptID = 0;
	m_dwUseItemID = 0;
	m_nUseItemWorld = -1;
}

int KPlayer::FindUseScriptItem()
{
	if (!m_dwUseItemID || !m_dwUseItemScriptID || !m_bFinishLoading || m_bExchangeServer ||
		m_nIndex <= 0 || m_nIndex >= MAX_NPC || CheckTrading())
		return 0;
	KNpc& Owner = Npc[m_nIndex];
	if (Owner.m_SubWorldIndex != m_nUseItemWorld || Owner.m_SubWorldIndex < 0 ||
		Owner.m_RegionIndex < 0 || Owner.m_bExchangeServer || Owner.m_CurrentLife <= 0 ||
		Owner.m_Doing == do_death || Owner.m_Doing == do_revive)
		return 0;
	for (PlayerItem* pItem = m_ItemList.GetFirstItem(); pItem; pItem = m_ItemList.GetNextItem())
	{
		if (pItem->nIdx <= 0 || pItem->nIdx >= MAX_ITEM ||
			(!IsBagItemPlace(pItem->nPlace) && pItem->nPlace != pos_immediacy))
			continue;
		KItem& Data = Item[pItem->nIdx];
		if (Data.GetID() != m_dwUseItemID || Data.GetStackCount() <= 0 || Data.IsExpired())
			continue;
		BOOL bConsume = FALSE;
		const char* pszScript = ItemGen.GetUseItemScript(Data, &bConsume);
		if (pszScript && g_FileName2Id((char*)pszScript) == m_dwUseItemScriptID)
			return pItem->nIdx;
	}
	return 0;
}

BOOL KPlayer::UseScriptItem(int nItem)
{
	if (nItem <= 0 || nItem >= MAX_ITEM ||
		(Item[nItem].GetGenre() != item_magicorscript && Item[nItem].GetGenre() != item_townportal))
		return FALSE;
	BOOL bConsumeOnUse = FALSE;
	const char* pszScript = ItemGen.GetUseItemScript(Item[nItem], &bConsumeOnUse);
	if (!pszScript || !pszScript[0])
	{
		TraceItemUse(*this, "missing_script_reference", nItem);
		return FALSE;
	}
	if (!g_GetScript(pszScript))
		ReLoadScript(pszScript);
	DWORD dwScript = g_FileName2Id((char*)pszScript);
	if (!g_GetScript(dwScript))
	{
		TraceItemUse(*this, "script_load_failed", nItem);
		return FALSE;
	}
	if (!CheckNpcScriptFunction(dwScript, "main", TRUE))
	{
		TraceItemUse(*this, "unsupported_main", nItem);
		return FALSE;
	}
	// 新使用替换旧道具菜单上下文；回调不得根据模板另找一张同名符扣除。
	ClearUseItemContext();
	m_bWaitingPlayerFeedBack = false;
	m_nAvailableAnswerNum = 0;
	m_dwScriptDialogScriptID = 0;
	m_dwScriptDialogItemID = 0;
	m_dwUseItemScriptID = dwScript;
	m_dwUseItemID = Item[nItem].GetID();
	m_nUseItemWorld = Npc[m_nIndex].m_SubWorldIndex;
	if (FindUseScriptItem() != nItem)
	{
		TraceItemUse(*this, "context_rejected", nItem);
		ClearUseItemContext();
		return FALSE;
	}
	BOOL bResult = FALSE;
	{
		KNpcScriptTransaction Exchange(m_nPlayerIndex);
		if (!bConsumeOnUse || m_ItemList.ConsumeItem(nItem, 1))
		{
			int nPreviousNpc = m_nPeapleIdx;
			m_nPeapleIdx = 0;
			BOOL bExecuted = ExecuteScript(dwScript, "main", 0);
			m_nPeapleIdx = nPreviousNpc;
			if (bExecuted && !Exchange.HasFailed())
			{
				Exchange.Commit();
				bResult = TRUE;
			}
		}
	}
	if (!bResult || !m_bWaitingPlayerFeedBack)
		ClearUseItemContext();
	TraceItemUse(*this, bResult ? "script_completed" : "script_failed", 0);
	return bResult;
}
#endif

#ifdef _SERVER
BOOL KPlayer::IsSelectedTargetVisible() const
{
	if (!m_bFinishLoading || m_nIndex <= 0 || m_nIndex >= MAX_NPC ||
		m_nSelectedTargetIndex <= 0 || m_nSelectedTargetIndex >= MAX_NPC)
		return FALSE;
	const KNpc& Owner = Npc[m_nIndex];
	const KNpc& Target = Npc[m_nSelectedTargetIndex];
	if (!m_dwSelectedTargetId || Target.m_dwID != m_dwSelectedTargetId ||
		Owner.m_SubWorldIndex < 0 || Owner.m_SubWorldIndex >= MAX_SUBWORLD ||
		Owner.m_SubWorldIndex != m_nSelectedTargetWorld ||
		Target.m_SubWorldIndex != Owner.m_SubWorldIndex ||
		Owner.m_RegionIndex < 0 || Target.m_RegionIndex < 0)
		return FALSE;
	if (Owner.m_RegionIndex == Target.m_RegionIndex)
		return TRUE;
	for (int i = 0; i < 8; i++)
		if (SubWorld[Owner.m_SubWorldIndex].m_Region[Owner.m_RegionIndex].m_nConnectRegion[i] == Target.m_RegionIndex)
			return TRUE;
	return FALSE;
}

void KPlayer::SendTargetState(BYTE nSubType, const TargetStateSnapshot& State)
{
	GAME_TARGET_STATE_SYNC Sync;
	Sync.ProtocolType = 0xF8;
	Sync.Length = sizeof(Sync) - 1;
	Sync.SubType = nSubType;
	Sync.SkillId = State.SkillId;
	Sync.Level = State.Level;
	Sync.Time = State.Time;
	g_pServer->PackDataToClient(m_nNetConnectIdx, &Sync, sizeof(Sync));
}

void KPlayer::ClearSelectedTarget()
{
	// F8/47 clears the core list; F8/46 also removes any still-visible UI icon.
	if (g_pServer && m_nNetConnectIdx >= 0)
	{
		for (size_t i = 0; i < m_SelectedTargetStates.size(); i++)
			SendTargetState(0x46, m_SelectedTargetStates[i]);
		BYTE Clear[] = {0xF8, 3, 0, 0x47};
		g_pServer->PackDataToClient(m_nNetConnectIdx, Clear, sizeof(Clear));
	}
	m_SelectedTargetStates.clear();
	m_dwSelectedTargetId = 0;
	m_nSelectedTargetIndex = 0;
	m_nSelectedTargetWorld = -1;
}

void KPlayer::SelectTarget(DWORD dwTargetId)
{
	ClearSelectedTarget();
	if (!dwTargetId || !m_bFinishLoading || m_nIndex <= 0 || m_nIndex >= MAX_NPC)
		return;
	m_dwSelectedTargetId = dwTargetId;
	m_nSelectedTargetIndex = NpcSet.SearchID(dwTargetId);
	m_nSelectedTargetWorld = Npc[m_nIndex].m_SubWorldIndex;
	if (!IsSelectedTargetVisible())
	{
		m_dwSelectedTargetId = 0;
		m_nSelectedTargetIndex = 0;
		m_nSelectedTargetWorld = -1;
		return;
	}
	SyncSelectedTargetStates();
}

void KPlayer::SyncSelectedTargetStates()
{
	if (!m_dwSelectedTargetId || !g_pServer || m_nNetConnectIdx < 0)
		return;
	if (!IsSelectedTargetVisible())
	{
		ClearSelectedTarget();
		return;
	}
	std::vector<TargetStateSnapshot> Current;
	KNpc& Target = Npc[m_nSelectedTargetIndex];
	if (Target.m_Doing != do_death && Target.m_Doing != do_revive)
	{
		for (KStateNode* pNode = (KStateNode*)Target.m_StateSkillList.GetHead(); pNode;
			pNode = (KStateNode*)pNode->GetNext())
		{
			// Passive equipment modifiers and item-buff IDs use other protocols.
			// The client applies its existing skill_buff_mark.ini display rules.
			if (pNode->m_LeftTime <= 0 || pNode->m_SkillID <= 0 || pNode->m_SkillID >= MAX_SKILL ||
				pNode->m_Level <= 0 || pNode->m_Level >= MAX_SKILLLEVEL)
				continue;
			TargetStateSnapshot State;
			State.SkillId = pNode->m_SkillID;
			State.Level = pNode->m_Level;
			State.Time = pNode->m_LeftTime;
			State.Revision = pNode->m_dwTargetSyncRevision;
			Current.push_back(State);
		}
	}
	for (size_t i = 0; i < m_SelectedTargetStates.size(); i++)
	{
		const TargetStateSnapshot& Old = m_SelectedTargetStates[i];
		size_t j = 0;
		for (; j < Current.size(); j++)
			if (Current[j].SkillId == Old.SkillId && Current[j].Level == Old.Level && Current[j].Revision == Old.Revision)
				break;
		if (j == Current.size())
			SendTargetState(0x46, Old);
	}
	for (size_t i = 0; i < Current.size(); i++)
	{
		size_t j = 0;
		for (; j < m_SelectedTargetStates.size(); j++)
			if (m_SelectedTargetStates[j].SkillId == Current[i].SkillId &&
				m_SelectedTargetStates[j].Level == Current[i].Level &&
				m_SelectedTargetStates[j].Revision == Current[i].Revision)
				break;
		if (j == m_SelectedTargetStates.size())
			SendTargetState(0x45, Current[i]);
		else
			Current[i].Time = m_SelectedTargetStates[j].Time;
	}
	m_SelectedTargetStates.swap(Current);
}
#endif
