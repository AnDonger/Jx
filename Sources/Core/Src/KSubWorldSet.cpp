#include "KCore.h"
#include <errno.h>
#include "KObjSet.h"
#include "KNpcSet.h"
#include "KSubWorld.h"
#include "KNpc.h"
#include "KIniFile.h"
#include "KSubWorldSet.h"
#include "KMissleSet.h"
#include "LuaFuns.h"
#include "KNpcTemplate.h"
#include "KPlayerSet.h"
#include "KPlayer.h"
extern KNpcTemplate	* g_pNpcTemplate[MAX_NPCSTYLE][MAX_NPC_LEVEL]; //0,0为起点
#include "KIniFile.h"
#include "KTabFile.h"
#include "KSortScript.h"
#include <time.h>

extern int g_nScriptGlobalValues[2048];
KSubWorldSet g_SubWorldSet;

KSubWorldSet::KSubWorldSet()
{
	m_nLoopRate = 0;
	m_nGameVersion = ITEM_VERSION;
#ifndef _SERVER
	m_dwPing = 0;
#endif
#ifdef _SERVER
	memset(m_WanXianSlots, 0, sizeof(m_WanXianSlots));
	m_nWanXianSlotCount = 0;
	m_bWanXianEnabled = FALSE;
	m_nWanXianLeadMinutes = 2;
	m_nWanXianPrepMinutes = 5;
	m_nWanXianFightMinutes = 30;
	m_nWanXianHuanStartIndex = 0;
	m_dwLastWanXianCheckTick = 0;
	m_nLastWanXianMinuteKey = -1;
#endif
}

int KSubWorldSet::SearchWorld(DWORD dwID)
{
	for (int i = 0; i < MAX_SUBWORLD; i++)
	{
		if ((DWORD)SubWorld[i].m_SubWorldID == dwID)
			return i;
	}
	return -1;
}

BOOL KSubWorldSet::Load(LPSTR szFileName)
{
	if (SubWorld[0].m_SubWorldID != -1)
		return FALSE;
	KIniFile IniFile;
	char szKeyName[256];
	int nWorldID[MAX_SUBWORLD];
	int nWorldCount = 0;
	int nLoadedCount = 0;
	BOOL bMapList = TRUE;

	if (!IniFile.Load(szFileName))
	{
		// 新地图清单不存在时，才兼容旧版部署清单。
		if (!IniFile.Load("\\maps\\WorldSet.ini"))
		{
			printf("[MapList] Cannot open %s or legacy WorldSet.ini.\n", szFileName);
			return FALSE;
		}
		bMapList = FALSE;
		printf("[MapList] Using legacy WorldSet.ini.\n");
	}

	int nLegacyCount = 0;
	if (IniFile.GetInteger("Init", "Count", 0, &nLegacyCount))
		bMapList = FALSE;

	if (bMapList)
	{
		szKeyName[0] = 0;
		while (IniFile.GetNextKey("List", szKeyName, szKeyName))
		{
			char* pEnd;
			errno = 0;
			long nId = strtol(szKeyName, &pEnd, 10);
			if (errno == ERANGE)
				return FALSE;
			if (szKeyName[0] < '0' || szKeyName[0] > '9' || *pEnd || nId <= 0)
				continue;
			if (nWorldCount >= MAX_SUBWORLD)
			{
				printf("[MapList] Too many maps in %s (limit %d).\n", szFileName, MAX_SUBWORLD);
				return FALSE;
			}
			nWorldID[nWorldCount++] = nId;
		}
	}
	else
	{
		if (!IniFile.GetInteger("Init", "Count", 0, &nWorldCount) ||
			nWorldCount <= 0 || nWorldCount > MAX_SUBWORLD)
			return FALSE;
		for (int i = 0; i < nWorldCount; i++)
		{
			sprintf(szKeyName, "World%02d", i);
			if (!IniFile.GetInteger("World", szKeyName, 0, &nWorldID[i]) || nWorldID[i] <= 0)
				return FALSE;
		}
	}

#ifdef _SERVER
	for (int i = 0; i < nWorldCount; i++)
	{
		if (SearchWorld(nWorldID[i]) >= 0)
			continue;
		SubWorld[nLoadedCount].m_nIndex = nLoadedCount;
		if (SubWorld[nLoadedCount].LoadMap(nWorldID[i]))
			nLoadedCount++;
		else
			printf("[MapList] Map %d was not loaded.\n", nWorldID[i]);
	}
	printf("[MapList] Loaded %d of %d maps from %s.\n", nLoadedCount, nWorldCount,
		bMapList ? szFileName : "\\maps\\WorldSet.ini");
	fflush(stdout);
	return nLoadedCount > 0;
#else
	return nWorldCount > 0;
#endif
}

int nActiveRegionCount;

void KSubWorldSet::MainLoop()
{
	m_nLoopRate++;

#ifndef _SERVER
//	if (!(m_nLoopRate % 20))
//		SendClientCmdPing();
	// 游戏音乐的处理
	this->m_cMusic.Play(SubWorld[0].m_SubWorldID, SubWorld[0].m_dwCurrentTime, Npc[Player[CLIENT_PLAYER_INDEX].m_nIndex].m_FightMode);

#endif
#ifdef _SERVER
//		g_GlobalMissionArray.Activate();
#endif
	nActiveRegionCount = 0;
	for (int i = 0; i < MAX_SUBWORLD; i++)
	{
		SubWorld[i].Activate();
#ifndef _SERVER
		NpcSet.CheckBalance();
#endif
	}

//	if ((m_nLoopRate % 100) == 0)
//		printf("Region:%d:%d\n", m_nLoopRate, nActiveRegionCount);
#ifdef _SERVER
	PlayerSet.AutoSave();
#endif
}

void KSubWorldSet::MessageLoop()
{
	
	for (int i = 0; i < MAX_SUBWORLD; i++)
	{
		SubWorld[i].MessageLoop();
	}
#ifdef _SERVER
	ActivateWanXianSchedule();
#endif
}

BOOL KSubWorldSet::SendMessage(int nSubWorldID, DWORD dwMsgType, int nParam1, int nParam2, int nParam3)
{
	KWorldMsgNode *pNode = NULL;
	
	pNode = new KWorldMsgNode;
	if (!pNode)
		return FALSE;
	
	pNode->m_dwMsgType	= dwMsgType;
	pNode->m_nParam[0]	= nParam1;
	pNode->m_nParam[1]	= nParam2;
	pNode->m_nParam[2]	= nParam3;
	if (pNode->m_dwMsgType == 4001) g_DebugLog("Send !!!!");
	return SubWorld[nSubWorldID].m_WorldMessage.Send(pNode);
}

void KSubWorldSet::Close()
{
	for (int i = 0; i < MAX_SUBWORLD; i++)
	{
		SubWorld[i].Close();
	}
	NpcSet.RemoveAll();
#ifndef _SERVER
	Player[CLIENT_PLAYER_INDEX].m_ItemList.RemoveAll();
	Player[CLIENT_PLAYER_INDEX].m_cTeam.Release();
	g_Team[0].Release();
	m_cMusic.Stop();
#endif
}
#ifndef _SERVER
void KSubWorldSet::Paint()
{
	SubWorld[0].Paint();
}
#endif

#ifdef _SERVER
void KSubWorldSet::GetRevivalPosFromId(DWORD dwSubWorldId, int nRevivalId, POINT* pPos)
{
	if (!pPos)
		return;

//	int nIdx = SearchWorld(dwSubWorldId);
//	if (nIdx >= 0)
//	{
	KIniFile IniFile;
	char	szKeyName[32];
	char	szSection[32];
	
	g_SetFilePath("\\settings");
	IniFile.Load("RevivePos.ini");
	sprintf(szSection, "%d", dwSubWorldId);
	sprintf(szKeyName, "%d", nRevivalId);
	
	int nX = 51200;
	int nY = 102400;
	IniFile.GetInteger2(szSection, szKeyName, &nX, &nY);
	
	pPos->x = nX;
	pPos->y = nY;
//	}
}

static void ExecuteGlobalActivityScript(const char* pszScriptPath)
{
	if (!pszScriptPath || !pszScriptPath[0])
		return;
	char szLower[MAX_PATH];
	g_StrCpyLen(szLower, pszScriptPath, sizeof(szLower));
	g_StrLower(szLower);
	KLuaScript* pScript = (KLuaScript*)g_GetScript(g_FileName2Id(szLower));
	if (!pScript && ReLoadScript(szLower))
		pScript = (KLuaScript*)g_GetScript(g_FileName2Id(szLower));
	if (!pScript)
	{
		g_DebugLog("[WanXianZhen] Missing activity script: %s", pszScriptPath);
		return;
	}
	int nTopIndex = 0;
	Lua_PushNumber(pScript->m_LuaState, 0);
	pScript->SetGlobalName(SCRIPT_PLAYERINDEX);
	Lua_PushNumber(pScript->m_LuaState, -1);
	pScript->SetGlobalName(SCRIPT_SUBWORLDINDEX);
	pScript->SafeCallBegin(&nTopIndex);
	pScript->CallFunction("main", 0, "");
	pScript->SafeCallEnd(nTopIndex);
}

static int ParseWeekdayMask(const char* pszDays)
{
	if (!pszDays || !pszDays[0])
		return 0xFE;
	int nMask = 0;
	const char* p = pszDays;
	while (*p)
	{
		while (*p && (*p < '0' || *p > '9'))
			p++;
		if (!*p)
			break;
		int nDay = 0;
		while (*p >= '0' && *p <= '9')
		{
			nDay = nDay * 10 + (*p - '0');
			p++;
		}
		if (nDay >= 1 && nDay <= 7)
			nMask |= (1 << nDay);
	}
	return nMask ? nMask : 0xFE;
}

static void AddWanXianTimeList(KSubWorldSet::WANXIAN_SCHEDULE_SLOT* pSlots, int& nCount, int nMaxCount, int nElement, int nWeekdayMask, const char* pszTimes)
{
	if (!pszTimes || !pszTimes[0])
		return;
	const char* p = pszTimes;
	while (*p && nCount < nMaxCount)
	{
		while (*p == ' ' || *p == '\t' || *p == ',' || *p == ';')
			p++;
		if (!*p)
			break;
		int nHour = -1, nMin = -1;
		if (sscanf(p, "%d:%d", &nHour, &nMin) == 2 && nHour >= 0 && nHour < 24 && nMin >= 0 && nMin < 60)
		{
			pSlots[nCount].nElement = nElement;
			pSlots[nCount].nWeekdayMask = nWeekdayMask;
			pSlots[nCount].nStartMinute = nHour * 60 + nMin;
			pSlots[nCount].nLastReviewStamp = 0;
			pSlots[nCount].nLastOpenStamp = 0;
			nCount++;
		}
		while (*p && *p != ',' && *p != ';')
			p++;
	}
}

void KSubWorldSet::LoadWanXianSchedule()
{
	memset(m_WanXianSlots, 0, sizeof(m_WanXianSlots));
	m_nWanXianSlotCount = 0;
	m_bWanXianEnabled = TRUE;
	m_nWanXianLeadMinutes = 2;
	m_nWanXianPrepMinutes = 5;
	m_nWanXianFightMinutes = 30;
	m_nWanXianHuanStartIndex = 0;
	m_nLastWanXianMinuteKey = -1;

	KIniFile OverrideIni;
	BOOL bOverride = FALSE;
	if (OverrideIni.Load("\\ServerConfig\\WanXianZhen.ini"))
	{
		int nVal = 1;
		OverrideIni.GetInteger("General", "Enable", 1, &nVal);
		m_bWanXianEnabled = (nVal != 0);
		OverrideIni.GetInteger("General", "OverrideSchedule", 0, &nVal);
		bOverride = (nVal != 0);
		OverrideIni.GetInteger("General", "ReviewLeadMinutes", 2, &m_nWanXianLeadMinutes);
		OverrideIni.GetInteger("General", "PrepMinutes", 5, &m_nWanXianPrepMinutes);
		OverrideIni.GetInteger("General", "FightMinutes", 30, &m_nWanXianFightMinutes);
		OverrideIni.GetInteger("General", "HuanStartIndex", 0, &m_nWanXianHuanStartIndex);
		if (m_nWanXianLeadMinutes < 0) m_nWanXianLeadMinutes = 0;
		if (m_nWanXianLeadMinutes > 30) m_nWanXianLeadMinutes = 30;
		if (m_nWanXianPrepMinutes < 1) m_nWanXianPrepMinutes = 1;
		if (m_nWanXianFightMinutes < 1) m_nWanXianFightMinutes = 1;
		m_nWanXianHuanStartIndex = ((m_nWanXianHuanStartIndex % 4) + 4) % 4;
	}

	g_nScriptGlobalValues[440] = m_nWanXianPrepMinutes * 60;
	g_nScriptGlobalValues[441] = m_nWanXianFightMinutes * 60;
	g_nScriptGlobalValues[442] = m_nWanXianHuanStartIndex;

	if (!m_bWanXianEnabled)
	{
		g_DebugLog("[WanXianZhen] Scheduler disabled by \\ServerConfig\\WanXianZhen.ini");
		return;
	}

	if (bOverride)
	{
		const char* szKeys[5] = { "Tu", "Shui", "Huo", "Feng", "Huan" };
		char szWeekdays[64] = {};
		OverrideIni.GetString("Schedule", "Weekdays", "1 2 3 4 5 6 7", szWeekdays, sizeof(szWeekdays));
		int nMask = ParseWeekdayMask(szWeekdays);
		for (int i = 0; i < 5; i++)
		{
			char szTimes[512] = {};
			OverrideIni.GetString("Schedule", szKeys[i], "", szTimes, sizeof(szTimes));
			AddWanXianTimeList(m_WanXianSlots, m_nWanXianSlotCount, MAX_WANXIAN_SCHEDULE_SLOTS, i, nMask, szTimes);
		}
		g_DebugLog("[WanXianZhen] Loaded %d override slots from \\ServerConfig\\WanXianZhen.ini (prep=%dm fight=%dm rot=%d)",
			m_nWanXianSlotCount, m_nWanXianPrepMinutes, m_nWanXianFightMinutes, m_nWanXianHuanStartIndex);
		return;
	}

	KTabFile DailyTab;
	if (!DailyTab.Load("\\settings\\daily_activity\\daily_activity.txt"))
	{
		g_DebugLog("[WanXianZhen] Cannot load \\settings\\daily_activity\\daily_activity.txt");
		return;
	}
	const char* szActivityNames[5] = {
		"万仙阵-土阵", "万仙阵-水阵", "万仙阵-火阵", "万仙阵-风阵", "万仙阵-幻阵"
	};
	int nRows = DailyTab.GetHeight();
	for (int nRow = 2; nRow <= nRows && m_nWanXianSlotCount < MAX_WANXIAN_SCHEDULE_SLOTS; nRow++)
	{
		char szName[64] = {};
		DailyTab.GetString(nRow, 1, "", szName, sizeof(szName));
		int nElement = -1;
		for (int e = 0; e < 5; e++)
		{
			if (strcmp(szName, szActivityNames[e]) == 0)
			{
				nElement = e;
				break;
			}
		}
		if (nElement < 0)
			continue;
		char szWeekdays[64] = {};
		DailyTab.GetString(nRow, 2, "1 2 3 4 5 6 7", szWeekdays, sizeof(szWeekdays));
		int nHour = 0, nMin = 0;
		DailyTab.GetInteger(nRow, 4, -1, &nHour);
		DailyTab.GetInteger(nRow, 5, -1, &nMin);
		if (nHour < 0 || nHour >= 24 || nMin < 0 || nMin >= 60)
			continue;
		m_WanXianSlots[m_nWanXianSlotCount].nElement = nElement;
		m_WanXianSlots[m_nWanXianSlotCount].nWeekdayMask = ParseWeekdayMask(szWeekdays);
		m_WanXianSlots[m_nWanXianSlotCount].nStartMinute = nHour * 60 + nMin;
		m_WanXianSlots[m_nWanXianSlotCount].nLastReviewStamp = 0;
		m_WanXianSlots[m_nWanXianSlotCount].nLastOpenStamp = 0;
		m_nWanXianSlotCount++;
	}
	g_DebugLog("[WanXianZhen] Loaded %d slots from daily_activity.txt (prep=%dm fight=%dm rot=%d)",
		m_nWanXianSlotCount, m_nWanXianPrepMinutes, m_nWanXianFightMinutes, m_nWanXianHuanStartIndex);
}

int KSubWorldSet::TriggerWanXianScheduleAt(int nWeekDay1To7, int nHour, int nMinute, int nDateYmd)
{
	if (!m_bWanXianEnabled || nWeekDay1To7 < 1 || nWeekDay1To7 > 7 ||
		nHour < 0 || nHour >= 24 || nMinute < 0 || nMinute >= 60)
		return 0;

	static const char* s_ReviewScripts[5] = {
		"\\script\\万仙阵\\土review.lua",
		"\\script\\万仙阵\\水review.lua",
		"\\script\\万仙阵\\火review.lua",
		"\\script\\万仙阵\\风review.lua",
		"\\script\\万仙阵\\幻review.lua",
	};
	static const char* s_OpenScripts[5] = {
		"\\script\\万仙阵\\土on.lua",
		"\\script\\万仙阵\\水on.lua",
		"\\script\\万仙阵\\火on.lua",
		"\\script\\万仙阵\\风on.lua",
		"\\script\\万仙阵\\幻on.lua",
	};

	int nNowMinute = nHour * 60 + nMinute;
	int nStamp = nDateYmd * 1440 + nNowMinute;
	int nFired = 0;

	for (int i = 0; i < m_nWanXianSlotCount; i++)
	{
		WANXIAN_SCHEDULE_SLOT& Slot = m_WanXianSlots[i];
		if (Slot.nElement < 0 || Slot.nElement >= 5)
			continue;

		if (m_nWanXianLeadMinutes > 0)
		{
			int nReviewMinute = Slot.nStartMinute - m_nWanXianLeadMinutes;
			int nTargetStartDay = nWeekDay1To7;
			if (nReviewMinute < 0)
			{
				// 跨零点提前预告：今天23:xx对应明天(00:xx)的开放场次
				nReviewMinute += 1440;
				nTargetStartDay = (nWeekDay1To7 % 7) + 1;
			}
			if ((Slot.nWeekdayMask & (1 << nTargetStartDay)) && nNowMinute == nReviewMinute && Slot.nLastReviewStamp != nStamp)
			{
				Slot.nLastReviewStamp = nStamp;
				ExecuteGlobalActivityScript(s_ReviewScripts[Slot.nElement]);
				nFired++;
			}
		}

		if ((Slot.nWeekdayMask & (1 << nWeekDay1To7)) && nNowMinute == Slot.nStartMinute && Slot.nLastOpenStamp != nStamp)
		{
			Slot.nLastOpenStamp = nStamp;
			ExecuteGlobalActivityScript(s_OpenScripts[Slot.nElement]);
			nFired++;
		}
	}
	return nFired;
}

void KSubWorldSet::ActivateWanXianSchedule()
{
	if (!m_bWanXianEnabled || m_nWanXianSlotCount <= 0)
		return;
	DWORD dwTick = GetTickCount();
	if (m_dwLastWanXianCheckTick && dwTick - m_dwLastWanXianCheckTick < 1000)
		return;
	m_dwLastWanXianCheckTick = dwTick;

	time_t tNow = time(NULL);
	struct tm* pTm = localtime(&tNow);
	if (!pTm)
		return;
	int nYmd = (pTm->tm_year + 1900) * 10000 + (pTm->tm_mon + 1) * 100 + pTm->tm_mday;
	int nMinuteKey = nYmd * 1440 + pTm->tm_hour * 60 + pTm->tm_min;
	if (nMinuteKey == m_nLastWanXianMinuteKey)
		return;
	m_nLastWanXianMinuteKey = nMinuteKey;

	int nWeekDay = pTm->tm_wday == 0 ? 7 : pTm->tm_wday;
	TriggerWanXianScheduleAt(nWeekDay, pTm->tm_hour, pTm->tm_min, nYmd);
}
#endif
