#ifndef	KSkillListH
#define	KSkillListH
//#include "Windows.h"
#include "GameDataDef.h"

#define	MAX_NPCSKILL	80
#define	MAX_TRAPNUM		5
#define	MAX_SPECIAL_SKILL_COOLDOWN	8

typedef struct tagNpcSkill
{
	int		SkillId;
	int		SkillLevel;
	int		MaxTimes;
	int		RemainTimes;
	DWORD	NextCastTime;		//下次可发送时的最小时间
	int		CurrentSkillLevel;
	BYTE	SkillStatus;
	BYTE	SkillCategory;
	DWORD	TotalExp;
} NPCSKILL, *LPNPCSKILL;
// 技能增益使用独立到期时间，不改写永久等级。
struct PLAYER_SKILL_BUFF
{
	DWORD BuffId;
	DWORD EndTime;
	int SkillId;
	int Value;
};

struct SPECIAL_SKILL_COOLDOWN
{
	DWORD SkillId;
	ULONGLONG EndTimeMs;
};

struct TDBPlayerData;
#ifndef TOOLVERSION
class KSkillList
#else 
class CORE_API KSkillList
#endif
{
public:
	int			m_nTrapNpcID[5];
	NPCSKILL	m_Skills[MAX_NPCSKILL];//下标从1开始，0为无效index
	int			m_nNpcIndex;
	PLAYER_SKILL_BUFF m_SkillBuffs[16];
	int m_nExpAuraId;
	int m_nAuraExpFrames;
	BOOL m_bAutoAuraSkills;
	int m_nAutoAuraCursor;
	int m_nAuraSkillExpId[MAX_NPCSKILL];
	int m_nAuraSkillExpFrames[MAX_NPCSKILL];
	int m_nSyncedInstrumentSkillId;
	int m_nSyncedInstrumentSkillLevel;
	SPECIAL_SKILL_COOLDOWN m_SpecialCooldowns[MAX_SPECIAL_SKILL_COOLDOWN];
public:
	KSkillList();
	~KSkillList();
	int			Add(int nSkillID, int nLevel = 1, int nMaxTimes = 0, int RemainTimes = 0);
	void		Remove(int nSkillID)
	{
		if (nSkillID <= 0 || nSkillID >= MAX_SKILL) 
			return ;
		int i = FindSame(nSkillID);
		if (i)
		{
			m_Skills[i].CurrentSkillLevel = 0;
			m_Skills[i].SkillId = 0;
			m_Skills[i].SkillLevel = 0;
			m_Skills[i].SkillStatus = 0;
			m_Skills[i].SkillCategory = 0;
			m_Skills[i].TotalExp = 0;
		}

	};//Question :需要加！

	int			GetSkillId(unsigned long ulSkillIdx) const
	{
		if (ulSkillIdx >= MAX_NPCSKILL || ulSkillIdx == 0) 
			return 0;
		else 
			return m_Skills[ulSkillIdx].SkillId;
	};


	int	SetSkillLevelDirectlyUsingIndex(unsigned long ulSkillIdx, unsigned long ulLevel)/*请慎用该函数，因为目前未加任何被动技能降级对数值的影响*/
	{
		if (ulSkillIdx >= MAX_NPCSKILL ||  ulSkillIdx == 0 || ulLevel >= MAX_SKILLLEVEL)
			return 0;
		
		if (m_Skills[ulSkillIdx].SkillId)
		{
			m_Skills[ulSkillIdx].SkillLevel = ulLevel;
			m_Skills[ulSkillIdx].CurrentSkillLevel = ulLevel;
			return 1;
		}	
		return 0;
	}

	int	SetSkillLevelDirectlyUsingId(unsigned long ulSkillId, unsigned long ulLevel)/*请慎用该函数，因为目前未加任何被动技能降级对数值的影响*/
	{
		if (ulSkillId >= MAX_SKILL || ulSkillId == 0 ||  ulLevel >= MAX_SKILLLEVEL)
			return 0;
		unsigned long  ulSkillIdx = FindSame(ulSkillId);
		if (ulSkillIdx)
		{
			if (m_Skills[ulSkillIdx].SkillId)
			{
				m_Skills[ulSkillIdx].SkillLevel = ulLevel;
				m_Skills[ulSkillIdx].CurrentSkillLevel = ulLevel;
				return 1;
			}	
		}
		return 0;
	}

	void		Clear()
	{
		memset(m_Skills, 0, sizeof(m_Skills));
		memset(m_SkillBuffs, 0, sizeof(m_SkillBuffs));
		m_nExpAuraId = 0;
		m_nAuraExpFrames = 0;
		m_bAutoAuraSkills = FALSE;
		m_nAutoAuraCursor = 0;
		memset(m_nAuraSkillExpId, 0, sizeof(m_nAuraSkillExpId));
		memset(m_nAuraSkillExpFrames, 0, sizeof(m_nAuraSkillExpFrames));
		m_nSyncedInstrumentSkillId = 0;
		m_nSyncedInstrumentSkillLevel = 0;
		memset(m_SpecialCooldowns, 0, sizeof(m_SpecialCooldowns));
	};
#ifndef _SERVER
	void		SetSkillLevel(int nId, int nLevel);
	BOOL		SetLevel(int nIndex, int nLevel);		// 把某个编号技能设为某一级
	int			GetSkillSortList(KUiSkillData *);		// 获得角色当前所有技能排序列表
	int			GetSkillPosition(int nSkillId);
	int			GetLeftSkillSortList(KUiSkillData*);	// 获得角色当前左键技能排序列表
	int			GetRightSkillSortList(KUiSkillData*);	// 获得角色当前右键技能排序列表
#endif
	BOOL		IncreaseLevel(int nIdx, int nLvl);
	int			GetLevel(int nSkillID);
	int			GetSkillIdxLevel(int nIdx) 
	{
		if (nIdx <= 0) return 0;
		return m_Skills[nIdx].SkillLevel;
	};
	int			GetCurrentLevel(int nSkillID);
	int			GetCount();
	int			GetPersistentCount() const;
	int			FindSame(int nSkillID);
	int			FindFree();
	BOOL		CanCast(int nSkillID, DWORD dwTime);
	void		SetNextCastTime(int nSkillID, DWORD dwTime, BOOL bSync = TRUE);
	
	int			GetSkillId(int nListIndex)
	{
		if (nListIndex < MAX_NPCSKILL && nListIndex > 0)
			return m_Skills[nListIndex].SkillId;
		else 
			return -1;
	};
	
#ifdef _SERVER
	int		UpdateDBSkillList(BYTE *);
	int		LoadPlayerSkill(int nSkillID, int nLevel);
	BOOL	IsPlayerSkillLearned(int nSkillID);
	BOOL	CanLearnPlayerSkill(int nSkillID);
	BOOL	LearnPlayerSkill(int nSkillID);
	int		GetPassiveAttributeValue(int nCurrentAttrib);
	BOOL	IncreasePlayerSkillExp(int nSkillID, DWORD dwExp);
	void	AddMonsterSkillExp(int nExp);
	void	AddSummonKillSkillExp();
	void	AddHitSkillExp(int nSkillID);
	BOOL IsAuraSkillActive(int nSkillID);
	int GetActiveAuraSkills(int* pSkills, int nCapacity);
	void	UpdateAuraSkillExp();
	void	ResetAuraSkillExp();
	DWORD GetPlayerSkillCooldownFrames(int nSkillID);
	static ULONGLONG GetPlayerSkillCooldownClock();
	ULONGLONG GetPlayerSkillCooldownEndTime(int nSkillID);
	BOOL RestorePlayerSkillCooldown(int nSkillID, ULONGLONG ullEndTime);
	void RecordSpecialSkillCooldown(int nSkillID, ULONGLONG ullEndTimeMs);
	ULONGLONG GetSpecialSkillCooldownEndTime(int nSkillID) const;
	int ExportSpecialSkillCooldowns(SPECIAL_SKILL_COOLDOWN* pOut, int nCapacity);
	void ImportSpecialSkillCooldowns(const SPECIAL_SKILL_COOLDOWN* pIn, int nCount);
	void SyncPlayerSkillCooldown(int nSkillID);
	BOOL SyncPlayerSkillCooldowns(int nSkillID = 0);
	void	SyncPlayerSkill(int nIndex);
	void	RefreshPlayerSkillLevels();
	BOOL	SyncSpecialSkillAdd(int nSkillId, int nSkillLevel, BYTE btCategory, DWORD dwNextCastFrame);
	BOOL	SyncSpecialSkillRemove(int nSkillId, BYTE btCategory);
	BOOL	RefreshInstrumentActiveSkill(BOOL bSyncToClient = FALSE, BOOL bForceSync = FALSE);
	void	RecordSyncedInstrumentSkill(int nSkillId, int nSkillLevel)
	{
		m_nSyncedInstrumentSkillId = nSkillId;
		m_nSyncedInstrumentSkillLevel = nSkillLevel;
	}
	BOOL	AddItemStateBuff(int nSkillId, int nLevel, BOOL bSync = TRUE, BOOL bPeaceOnly = FALSE);
	BOOL	AddPlayerSkillBuff(DWORD dwBuffId, int nSeconds, int nSkillId, int nValue, BOOL bAddTime, BOOL bSync = TRUE);
	BOOL	RemovePlayerSkillBuff(DWORD dwBuffId, BOOL bSync = TRUE);
	int		GetPlayerSkillBuffTime(DWORD dwBuffId) const;
	void	ExpirePlayerSkillBuffs();
	void	SyncPlayerSkillBuffs(BOOL bInitial = FALSE);
	int		GetSkillExpMultiplier();
	int GetPlayerBuffValue(DWORD dwBuffId);
	int GetPlayerExperienceMultiplier();
	int GetPlayerExperiencePercent();
	int GetItemBuffAttribute(int nAttribute);
	void ApplyItemBuffAttributes();
	void GetItemBuffGraphics(DWORD* pGraphics) const;
	BOOL SetItemBuff(int nTemplate, int nSeconds = 0, BOOL bSync = TRUE);
	static DWORD GetItemBuffStorageId(int nTemplate);
	static int GetItemBuffTemplateId(DWORD dwStoredId);
	static int GetBuffMaxDuration(DWORD dwStoredId);
	BOOL CanAddItemBuff(int nTemplate, int nSeconds = 0);
	BOOL AddItemBuff(int nTemplate, int nSeconds = 0, BOOL bSync = TRUE);
	static BOOL IsValidPlayerSkillBuffData(DWORD dwBuffId, int nSkillId, int nValue);
	void			ApplyPlayerPassiveSkills();
	BOOL	LoadPlayerInitialSkills(int nSeries);
	void	SetNpcSkill(int nSkillNo, int nSkillId, int nSkillLevel);//sometime , npc's AI SkillList may have same skills.IT ONLY BE USED FOR NPC(NO PLAYER)
	void	RemoveNpcSkill(int nSkillNo);
	int		ClearSkillLevel(bool bClearPhysicalLevel);
#endif
};
#endif
