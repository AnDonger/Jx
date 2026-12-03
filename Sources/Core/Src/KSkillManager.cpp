 
#include "KCore.h"
#include "KSkillManager.h"
#include "KMagicAttrib.h"
#include "MyAssert.H"
#include "KThiefSkill.h"

unsigned long g_ulSkillCount = 0;
KSkillManager g_SkillManager;

KSkillManager::KSkillManager()
{
	memset(m_SkillInfo, 0, sizeof(m_SkillInfo));
	memset(m_pOrdinSkill, 0, sizeof(m_pOrdinSkill));
	memset(m_PlayerRules, 0, sizeof(m_PlayerRules));
	memset(m_PlayerBuffRules, 0, sizeof(m_PlayerBuffRules));
	memset(m_ItemBuffRules, 0, sizeof(m_ItemBuffRules));
	memset(m_ItemStateSkills, 0, sizeof(m_ItemStateSkills));
	m_nHitSkillExpRate = 1;
	m_nSupportSkillExpRate = 1;
}

// Add By Freeway Chen in 2003.6.6
KSkillManager::~KSkillManager()
{
    unsigned long i = 0;
    unsigned long j = 0;
    
    for (i = 0; i < MAX_SKILL; i++)
    {
        for (j = 0; j < MAX_SKILLLEVEL; j++)
        {
            if (m_pOrdinSkill[i][j])
            {
                delete m_pOrdinSkill[i][j];
                m_pOrdinSkill[i][j] = NULL;
            }
        }
    }
}

BOOL KSkillManager::Init()
{
	ZeroMemory(m_EquipmentSkillSeries, sizeof(m_EquipmentSkillSeries));
	KTabFile SeriesTable;
	if (SeriesTable.Load("\\settings\\npc\\player\\skillseries.txt"))
	{
		for (int nRow = 2; nRow <= SeriesTable.GetHeight(); nRow++)
		{
			int nSeries = -1;
			char szSkills[2048] = {};
			SeriesTable.GetInteger(nRow, 1, -1, &nSeries);
			SeriesTable.GetString(nRow, 3, "", szSkills, sizeof(szSkills));
			if (nSeries < 0 || nSeries >= 8)
				continue;
			char* pSkill = szSkills;
			while (pSkill && *pSkill)
			{
				int nSkill = atoi(pSkill);
				if (nSkill > 0 && nSkill < MAX_SKILL)
					m_EquipmentSkillSeries[nSeries][nSkill] = TRUE;
				pSkill = strchr(pSkill, '|');
				if (pSkill)
					pSkill++;
			}
		}
	}

    int i = 0;
    int j = 0;
    for (i = 0; i < MAX_SKILL; i++)
    {
        for (j = 0; j < MAX_SKILLLEVEL; j++)
        {
            m_pOrdinSkill[i][j] = NULL;
        }
    }

	memset(m_SkillInfo, 0,  sizeof(m_SkillInfo));

	if (!LoadPlayerRules() || !LoadPlayerBuffRules() || !LoadItemBuffRules())
		return FALSE;

	//	Load OrdinSkill Info 
	int nSkillNum = g_OrdinSkillsSetting.GetHeight() - 1;
	if (nSkillNum <= 0 ) return FALSE;
	
	for (i = 0; i < nSkillNum; i ++)
	{
		int nSkillId = -1;
		int nSkillStyle = -1;
		int nSkillMaxLevel = 0;
		g_OrdinSkillsSetting.GetInteger(i + 2, "SkillId", -1, &nSkillId);
		g_OrdinSkillsSetting.GetInteger(i + 2, "SkillStyle", -1, &nSkillStyle);
		g_OrdinSkillsSetting.GetInteger(i + 2, "MaxLevel", 20, &nSkillMaxLevel);
		if (nSkillId <= 0 || nSkillId > MAX_SKILL || nSkillMaxLevel < 0)
		{
			printf("[Skills] Invalid skill ID %d at row %d (limit %d).\n", nSkillId, i + 2, MAX_SKILL);
			continue;
		}
		
		if (nSkillId > 0 && nSkillStyle >= 0)
		{
			m_SkillInfo[nSkillId - 1].m_nSkillStyle = nSkillStyle;
			m_SkillInfo[nSkillId - 1].m_nTabFileRowId = i + 2;
			m_SkillInfo[nSkillId - 1].m_ulMaxSkillLevel = nSkillMaxLevel;
		}
		else
		{
			m_SkillInfo[nSkillId - 1].m_nSkillStyle = -1;
			m_SkillInfo[nSkillId - 1].m_nTabFileRowId = 0;
			m_SkillInfo[nSkillId - 1].m_ulMaxSkillLevel = 0;
		}
	}

	// Summon skills use their native table, independently of skills.txt.
	if (!m_SummonSkills.Load("\\settings\\summonskill.txt"))
		return FALSE;
	for (int nRow = 2; nRow <= m_SummonSkills.GetHeight(); nRow++)
	{
		int nId = 0, nTemplate = -1;
		m_SummonSkills.GetInteger(nRow, "id", 0, &nId);
		m_SummonSkills.GetInteger(nRow, "summonnpcid", -1, &nTemplate);
		if (nId <= 0 || nId > MAX_SKILL || nTemplate < 0 ||
			!GetPlayerRule(nId) || m_SkillInfo[nId - 1].m_nTabFileRowId)
			return FALSE;
		m_SkillInfo[nId - 1].m_nSkillStyle = SKILL_SS_Summon;
		m_SkillInfo[nId - 1].m_nTabFileRowId = nRow;
		m_SkillInfo[nId - 1].m_ulMaxSkillLevel = MAX_SKILLLEVEL;
	}
	KTabFile ThiefSkillTab;
	if (ThiefSkillTab.Load(THIEFSKILL_SETTINGFILE))
	{
		int nSkillId = 0;
		ThiefSkillTab.GetInteger(2, "SkillId", 400, &nSkillId);
		if (nSkillId <= 0 || nSkillId > MAX_SKILL)
			return FALSE;
		m_SkillInfo[nSkillId - 1].m_nSkillStyle = SKILL_SS_Thief;
		m_SkillInfo[nSkillId - 1].m_nTabFileRowId = 2;
		m_SkillInfo[nSkillId - 1].m_ulMaxSkillLevel = 1;
	}
	return TRUE;
}

ISkill*	KSkillManager::InstanceSkill( unsigned long ulSkillID, unsigned long ulSkillLevel)
{
	ISkill *pRetSkill = NULL;

    int nStyle = GetSkillStyle(ulSkillID);
	
	switch (nStyle) // eSkillStyle
	{
	case SKILL_SS_Attack:
	case SKILL_SS_Missles:			        //	子弹类		本技能用于发送子弹类
	case SKILL_SS_Melee:
	case SKILL_SS_InitiativeNpcState:	    //	主动类		本技能用于改变当前Npc的主动状态
	case SKILL_SS_PassivityNpcState:		//	被动类		本技能用于改变Npc的被动状态
		{
            KSkill * pNewOrdinSkill = NULL;
			unsigned long ulFirstLoadLevel = 0;

            if (m_pOrdinSkill[ulSkillID - 1][ulSkillLevel - 1])
            { 
                pRetSkill = m_pOrdinSkill[ulSkillID - 1][ulSkillLevel - 1];
                goto Exit1;
            }

			pNewOrdinSkill = new KSkill;
			ulFirstLoadLevel = m_SkillInfo[ulSkillID - 1].m_ulFirstLoadLevel;

			if (!ulFirstLoadLevel)
			{
				pNewOrdinSkill->GetInfoFromTabFile(m_SkillInfo[ulSkillID - 1].m_nTabFileRowId);
				pNewOrdinSkill->LoadSkillLevelData(ulSkillLevel, m_SkillInfo[ulSkillID - 1].m_nTabFileRowId);
				m_SkillInfo[ulSkillID - 1].m_ulFirstLoadLevel = ulSkillLevel;
			}
			else
			{
				_ASSERT(m_pOrdinSkill[ulSkillID - 1][ulFirstLoadLevel - 1]);
				*pNewOrdinSkill = *(KSkill*)m_pOrdinSkill[ulSkillID - 1][ulFirstLoadLevel - 1];
				pNewOrdinSkill->LoadSkillLevelData(ulSkillLevel, m_SkillInfo[ulSkillID - 1].m_nTabFileRowId);
			}
			
			pNewOrdinSkill->SetSkillId(ulSkillID);
			pNewOrdinSkill->SetSkillLevel(ulSkillLevel);

			m_pOrdinSkill[ulSkillID - 1][ulSkillLevel - 1] = pNewOrdinSkill;
			pRetSkill = pNewOrdinSkill;
            pNewOrdinSkill = NULL;

		
        }    break;
	

	case SKILL_SS_Summon:
		{
			KSkill* pSkill = new KSkill;
			if (!pSkill->LoadSummonSkill(&m_SummonSkills,
				m_SkillInfo[ulSkillID - 1].m_nTabFileRowId, ulSkillLevel))
			{
				delete pSkill;
				break;
			}
			m_pOrdinSkill[ulSkillID - 1][ulSkillLevel - 1] = pSkill;
			pRetSkill = pSkill;
		}
		break;
	case SKILL_SS_Thief:
		{
			if (!m_pOrdinSkill[ulSkillID - 1][0])
			{
				m_pOrdinSkill[ulSkillID - 1][0] = (ISkill*)new KThiefSkill;
			}

			pRetSkill = m_pOrdinSkill[ulSkillID - 1][0];
			
			((KThiefSkill*)pRetSkill)->LoadSetting(THIEFSKILL_SETTINGFILE);

		}break;
		
	default:
		goto Exit0;
	}
    	
Exit1:
Exit0:	
	return pRetSkill;
}




const PLAYER_SKILL_RULE* KSkillManager::GetPlayerRule(int nSkill) const
{
	if (nSkill <= 0 || nSkill > MAX_SKILL || !m_PlayerRules[nSkill - 1].Loaded)
		return NULL;
	return &m_PlayerRules[nSkill - 1];
}

static BOOL ReadSkillNumberList(KIniFile& File, const char* pszSection, const char* pszKey,
	int* pValues, int nCapacity, int& nCount)
{
	char szValue[2048];
	File.GetString(pszSection, pszKey, "0:", szValue, sizeof(szValue));
	char* pEnd = NULL;
	long nSize = strtol(szValue, &pEnd, 10);
	if (pEnd == szValue || *pEnd != ':' || nSize < 0 || nSize > nCapacity)
		return FALSE;
	nCount = nSize;
	char* pCurrent = pEnd + 1;
	for (int i = 0; i < nCount; i++)
	{
		long nValue = strtol(pCurrent, &pEnd, 10);
		if (pEnd == pCurrent || nValue < 0 ||
			(i + 1 < nCount ? *pEnd != ',' : *pEnd != 0))
			return FALSE;
		pValues[i] = nValue;
		pCurrent = pEnd + 1;
	}
	return !nCount ? *pCurrent == 0 : TRUE;
}

BOOL KSkillManager::LoadPlayerRules()
{
	memset(m_PlayerRules, 0, sizeof(m_PlayerRules));
	// 沿用参考项目的原配置键；Skill120Rate为百分比，缺省1%。
	KIniFile Settings;
	Settings.Load("\\settings\\gamesetting.ini");
	Settings.GetInteger("ServerConfig", "SkillRate", 1, &m_nHitSkillExpRate);
	Settings.GetInteger("ServerConfig", "Skill120Rate", 1, &m_nSupportSkillExpRate);
	if (m_nHitSkillExpRate < 0 || m_nHitSkillExpRate > 10000 ||
		m_nSupportSkillExpRate < 0 || m_nSupportSkillExpRate > 10000)
		return FALSE;
	KIniFile File;
	if (!File.Load("\\settings\\skills.ini"))
		return FALSE;
	for (int i = 1; i <= MAX_SKILL; i++)
	{
		char szSection[16];
		sprintf(szSection, "%d", i);
		char szExp[2048];
		if (!File.GetString(szSection, "SkillLiveUpExp", "", szExp, sizeof(szExp)) || !szExp[0])
			continue;
		PLAYER_SKILL_RULE& Rule = m_PlayerRules[i - 1];
		int Values[MAX_SKILLLEVEL];
		if (!ReadSkillNumberList(File, szSection, "SkillLiveUpExp", Values, MAX_SKILLLEVEL, Rule.MaxLevel) ||
			!ReadSkillNumberList(File, szSection, "SkillActiveLevel", Rule.ActiveLevel, MAX_SKILLLEVEL, Rule.ActiveCount))
			return FALSE;
		for (int j = 0; j < Rule.MaxLevel; j++)
		{
			if (j && Values[j] < Values[j - 1])
				return FALSE;
			Rule.LevelExp[j] = Values[j];
		}
		File.GetInteger(szSection, "BaseSkill", 0, &Rule.BaseSkill);
		File.GetInteger(szSection, "NewBirthSkill", 0, &Rule.NewBirthSkill);
		File.GetInteger(szSection, "PlayerLevel", 0, &Rule.PlayerLevel);
		File.GetInteger(szSection, "UseSkillParent", 1, &Rule.UseSkillParent);
		char szParents[512];
		File.GetString(szSection, "SkillParent", "0:", szParents, sizeof(szParents));
		char* pEnd = NULL;
		Rule.ParentCount = strtol(szParents, &pEnd, 10);
		if (pEnd == szParents || *pEnd != ':' || Rule.ParentCount < 0 || Rule.ParentCount > 16)
			return FALSE;
		char* pCurrent = pEnd + 1;
		for (int j = 0; j < Rule.ParentCount; j++)
		{
			Rule.ParentId[j] = strtol(pCurrent, &pEnd, 10);
			if (pEnd == pCurrent || *pEnd != '&' || Rule.ParentId[j] <= 0 || Rule.ParentId[j] > MAX_SKILL)
				return FALSE;
			pCurrent = pEnd + 1;
			Rule.ParentLevel[j] = strtol(pCurrent, &pEnd, 10);
			if (pEnd == pCurrent || Rule.ParentLevel[j] <= 0 || Rule.ParentLevel[j] >= MAX_SKILLLEVEL ||
				(j + 1 < Rule.ParentCount ? *pEnd != ',' : *pEnd != 0))
				return FALSE;
			pCurrent = pEnd + 1;
		}
		Rule.Loaded = TRUE;
	}
	return TRUE;
}

BOOL KSkillManager::LoadPlayerBuffRules()
{
	KTabFile File;
	if (!File.Load("\\settings\\item\\001\\ibitem.txt"))
		return FALSE;
	int BuffIds[] = {107, 271, 272};
	for (int i = 0; i < 3; i++)
	{
		PLAYER_SKILL_BUFF_RULE& Rule = m_PlayerBuffRules[i];
		memset(&Rule, 0, sizeof(Rule));
		for (int nRow = 2; nRow <= File.GetHeight(); nRow++)
		{
			int nId = -1;
			File.GetInteger(nRow, "具体类别", -1, &nId);
			if (nId != BuffIds[i])
				continue;
			int nMaxCount = 0;
			int nAttribute = 0;
			int nBonus = 0;
			File.GetInteger(nRow, "属性时间(秒）", 0, &Rule.Duration);
			File.GetInteger(nRow, "自身额外叠加最大数量", 0, &nMaxCount);
			File.GetInteger(nRow, "基础属性1", 0, &nAttribute);
			File.GetInteger(nRow, "基础属性1数值", 0, &nBonus);
			// 原表第14列：0只计在线时间，1离线也计时；列标题包含原始引号。
			File.GetInteger(nRow, 14, 0, &Rule.OfflineTime);
			if (Rule.Duration <= 0 || nMaxCount <= 0 || nMaxCount > 100 ||
				Rule.Duration > 100 * 3600 / nMaxCount || nAttribute != 187 ||
				nBonus < 0 || nBonus > 400 || nBonus % 100)
				return FALSE;
			Rule.BuffId = nId;
			Rule.MaxDuration = Rule.Duration * nMaxCount;
			Rule.Multiplier = 1 + nBonus / 100;
			break;
		}
		if (!Rule.BuffId)
			return FALSE;
	}
	return TRUE;
}

const PLAYER_SKILL_BUFF_RULE* KSkillManager::GetPlayerBuffRule(int nBuffId) const
{
	for (int i = 0; i < 3; i++)
	{
		if (m_PlayerBuffRules[i].BuffId == nBuffId)
			return &m_PlayerBuffRules[i];
	}
	return NULL;
}

// Only accept fully understood native effects. Unsupported attributes never become cosmetic buffs.
BOOL KSkillManager::LoadItemBuffRules()
{
	memset(m_ItemBuffRules, 0, sizeof(m_ItemBuffRules));
	memset(m_ItemStateSkills, 0, sizeof(m_ItemStateSkills));
	KTabFile Items;
	if (!Items.Load("\\settings\\item\\001\\magicscript.txt"))
		return FALSE;
	for (int i = 2; i <= Items.GetHeight(); i++)
	{
		int nDetail = -1, nSkillId = 0;
		Items.GetInteger(i, "具体类别", -1, &nDetail);
		Items.GetInteger(i, "技能ID（参数1）", 0, &nSkillId);
		if (nDetail == 0 && nSkillId > 0 && nSkillId < MAX_SKILL)
			m_ItemStateSkills[nSkillId] = TRUE;
	}
	// Native attribute 289 refers to the buff-effect index, not a combat statistic.
	BOOL ValidGraphics[129] = {};
	KTabFile Graphics;
	if (Graphics.Load("\\settings\\npcres\\buff特效状态参照表.txt"))
	{
		for (int i = 2; i <= Graphics.GetHeight(); i++)
		{
			int nEffect = 0, nState = 0;
			Graphics.GetInteger(i, 1, 0, &nEffect);
			Graphics.GetInteger(i, 2, 0, &nState);
			if (nEffect > 0 && nEffect <= 128 && nState > 0)
				ValidGraphics[nEffect] = TRUE;
		}
	}
	KTabFile File;
	if (!File.Load("\\settings\\item\\001\\ibitem.txt"))
		return FALSE;
	for (int nRow = 2; nRow <= File.GetHeight(); nRow++)
	{
		int nId = -1, nMode = -1, nMaxCount = 0, nOffline = -1;
		File.GetInteger(nRow, "具体类别", -1, &nId);
		if (nId < 0 || nId >= MAX_PLAYER_ITEM_BUFF_TEMPLATE)
			continue;
		PLAYER_ITEM_BUFF_RULE Rule = {};
		File.GetInteger(nRow, "属性时间(秒）", 0, &Rule.Duration);
		File.GetInteger(nRow, "自身额外叠加最大数量", 0, &nMaxCount);
		File.GetInteger(nRow, 14, -1, &nOffline);
		File.GetInteger(nRow, 16, -1, &nMode);
		if (Rule.Duration <= 0 || nMaxCount < 0 || nMaxCount > 10000 || nMode != 0 ||
			(nOffline != 0 && nOffline != 1 && nOffline != 2 && nOffline != 3) || (__int64)Rule.Duration * max(1, nMaxCount) > 0x7fffffff)
			continue;
		BOOL bSupported = TRUE;
		for (int nColumn = 31; nColumn <= 66; nColumn += 2)
		{
			char szValue[128] = {};
			int nAttribute = 0;
			File.GetInteger(nRow, nColumn, 0, &nAttribute);
			File.GetString(nRow, nColumn + 1, "", szValue, sizeof(szValue));
			if (!nAttribute)
				continue;
			char* pEnd = NULL;
			long nValue = strtol(szValue, &pEnd, 10);
			if (nAttribute == 317 && !szValue[0])
			{
				nValue = 1;
				pEnd = szValue + 1;
			}
			if (pEnd == szValue || *pEnd || nValue < -32767 || nValue > 32767)
			{
				bSupported = FALSE;
				break;
			}
			switch (nAttribute)
			{
			case 88: Rule.LifeReplenish += nValue; break;
			case 92: Rule.ManaReplenish += nValue; break;
			case 181: Rule.ExperiencePercent += nValue; break;
			case 187: Rule.SkillExpPercent += nValue; break;
			case 289:
				if (nValue <= 0 || nValue > 128 || !ValidGraphics[nValue])
					bSupported = FALSE;
				else
					Rule.StateGraphics[(nValue - 1) / 32] |= 1UL << ((nValue - 1) % 32);
				break;
			default:
				// Recovery and experience above have dedicated consumers, not equipment mappings.
				if (GetInternalMagicAttribId(nAttribute) == INVALID_ATTRIB)
				{
					bSupported = FALSE;
					break;
				}
				Rule.Attributes[Rule.AttributeCount].nAttribType = nAttribute;
				Rule.Attributes[Rule.AttributeCount++].nValue[0] = nValue;
				break;
			}
		}
		// Type 3 support is limited to nonstacking task markers. Their lifetime is
		// supplied by trusted Lua and uses an absolute deadline, matching the
		// manifestation state. Other type 3 effects remain unsupported.
		if (nOffline == 3 && (nMaxCount || Rule.AttributeCount || Rule.LifeReplenish ||
			Rule.ManaReplenish || Rule.ExperiencePercent || Rule.SkillExpPercent ||
			Rule.StateGraphics[0] || Rule.StateGraphics[1] || Rule.StateGraphics[2] || Rule.StateGraphics[3]))
			bSupported = FALSE;
		if (!bSupported)
			continue;
		Rule.Permanent = nOffline == 2;
		Rule.StackTime = nMaxCount > 0;
		Rule.MaxDuration = Rule.Permanent ? 0x7fffffff : Rule.Duration * max(1, nMaxCount);
		// Nonstacking graphical states can have several item variants with explicit
		// script durations. Duration remains the table default; MaxDuration is only
		// the serialization/argument ceiling, never a grant or a stacking allowance.
		if (!Rule.StackTime && !Rule.Permanent &&
			(Rule.StateGraphics[0] || Rule.StateGraphics[1] || Rule.StateGraphics[2] || Rule.StateGraphics[3] ||
			!Rule.AttributeCount && !Rule.LifeReplenish && !Rule.ManaReplenish && !Rule.ExperiencePercent && !Rule.SkillExpPercent))
			Rule.MaxDuration = max(Rule.MaxDuration, 365 * 86400);
		Rule.OfflineTime = nOffline == 1 || nOffline == 3;
		Rule.Loaded = TRUE;
		if (m_ItemBuffRules[nId].Loaded)
			return FALSE;
		m_ItemBuffRules[nId] = Rule;
	}
	return TRUE;
}

const PLAYER_ITEM_BUFF_RULE* KSkillManager::GetItemBuffRule(int nBuffId) const
{
	return nBuffId >= 0 && nBuffId < MAX_PLAYER_ITEM_BUFF_TEMPLATE && m_ItemBuffRules[nBuffId].Loaded ?
		&m_ItemBuffRules[nBuffId] : NULL;
}

int KSkillManager::GetEquipmentSeriesBonus(int nSkillId, const int* pAttrib) const
{
	if (!pAttrib || nSkillId <= 0 || nSkillId >= MAX_SKILL)
		return 0;
	int nBonus = 0;
	for (int i = 0; i < 8; i++)
		if (m_EquipmentSkillSeries[i][nSkillId])
			nBonus += pAttrib[252 + i];
	return nBonus;
}
