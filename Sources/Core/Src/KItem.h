//---------------------------------------------------------------------------
// Sword3 Core (c) 2002 by Kingsoft
//
// File:	KItem.h
// Date:	2002.08
// Code:	LiXueWu, DongBo
// Desc:	Header File
//---------------------------------------------------------------------------

#ifndef	KItemH
#define	KItemH

#include	"KBasPropTbl.h"
#include	"KMagicAttrib.h"
#include	"GameDataDef.h"
#ifndef _SERVER
#include	 "../../Represent/iRepresent/KRepresentUnit.h"
#endif
#include	"KTabFile.h"
//#include	"KPlayer.h"
class KPlayer;
class KIniFile;

#define		IN
#define		OUT

#ifdef _SERVER
#define		MAX_ITEM	160000
#else
#define		MAX_ITEM	512
#endif
#define		KItemNormalAttrib KMagicAttrib
/*
//装备属性作用于Player的何种属性
#define	ID_LIFE		0
#define	ID_MAXLIFE	1
#define	ID_LIEFREPLENISH		2

#define	ID_MANA		3
#define	ID_MAXMANA	4
#define	ID_MANAREPLENISH		5
*/

enum ITEMGENRE
{
	item_equip = 0,			// 装备
	item_medicine,			// 药品
	item_mine,				// 矿石
	item_materials,			// 药材
	item_task,				// 任务
	item_townportal,		// 传送门
	item_magicorscript,	// 技能或脚本道具
	item_skillbook,		// 技能书
	item_number,			// 类型数目
};

enum EQUIPLEVEL
{
	equip_normal = 0,		// 普通装备
	equip_magic,			// 魔法装备（1 ~ 2个魔法前后缀）
	equip_rare,				// 稀有装备（3 ~ 6个魔法前后缀）
	equip_unique,			// 唯一装备
	equip_set,				// 套装
	equip_number,			// 装备等级数目
	// flying add this item
	equip_gold,				//黄金装备
};

enum EQUIPDETAILTYPE
{
	equip_meleeweapon = 0,
	equip_rangeweapon,
	equip_armor,
	equip_ring,
	equip_amulet,
	equip_boots,
	equip_belt,
	equip_helm,
	equip_cuff,
	equip_pendant,
	equip_horse,
	equip_jadependant = 11,
	// 当前资源的12类尚未确认，不映射到任何装备栏。
	equip_signet = 13,
	equip_instrument = 14,
	equip_detailnum,
};

enum MEDICINEDETAILTYPE
{
	medicine_blood = 0,
	medicine_mana,
	medicine_both,
	medicine_stamina,
	medicine_antipoison,
	medicine_detailnum,
};

typedef struct
{
	int		nItemGenre;				// 道具种类 (武器? 药品? 矿石?)
	int		nDetailType;			// 在该种类中的具体类别
	int		nParticularType;		// 详细类别
	int		nObjIdx;				// 地图上摆放时对应的物件数据编号
	BOOL	bStack;					// 是否可叠放
	int		nWidth;					// 道具栏中所占宽度
	int		nHeight;				// 道具栏中所占高度
	int		nPrice;					// 价格
	int		nLevel;					// 等级
	int		nSeries;				// 五行属性
	char	szItemName[80];			// 名称
#ifndef _SERVER
	char	szImageName[80];		// 界面中的动画文件名
	char	szIntro[256];			// 说明文字
#endif
	int		nNpcImage;				// NPC图象影响
} KItemCommonAttrib;

typedef struct
{
	UINT	uRandomSeed;
	int		nGeneratorLevel[6];
	int		nVersion;
	int		nLuck;
} KItemGeneratorParam;

// 孔位与玉石各自保留原资源编号及独立随机种子；四槽顺序对应客户端物品数据。
struct KItemSocket
{
	WORD GemID;
	WORD TypeID;
	DWORD Seed;
};
static_assert(sizeof(KItemSocket) == 8, "item socket state size");

class KNpc;

class KItem
{
public:
	KItem();
	DWORD GetValidityStartTime() const { return m_dwValidityStartTime; }
	__int64 GetValidityEndTime() const;
	BOOL IsExpired(DWORD dwNow = 0) const;
	BOOL CanTrade() const;
	~KItem();

// 以下是核心成员变量
private:
	KItemCommonAttrib	m_CommonAttrib;			// 各种道具的共同属性
	KItemNormalAttrib	m_aryBaseAttrib[10];		// 道具的基础属性
	KItemNormalAttrib	m_aryRequireAttrib[6];	// 道具的需求属性
	KItemNormalAttrib	m_aryMagicAttrib[6];	// 道具的魔法属性
	KItemNormalAttrib	m_aryHiddenAttrib[3];	// 法器隐藏属性1~3

// 以下是辅助性的成员变量
public:
	KItemGeneratorParam	m_GeneratorParam;		// 道具的生成参数
private:
	int		m_nIndex;							// 自身在道具数组中的索引
	DWORD	m_dwID;								// 独立的ID，用于客户端与服务器端的交流
	DWORD	m_dwUpgradeData;
	DWORD	m_dwGrowthSpiritData;			// detail14法器低16位聚灵值、bits16..23成长度
	int		m_nActiveSkillID;				// 法器可激活技能ID
	DWORD	m_dwValidityStartTime;			// 获得时的Unix秒；重登及拆分保留。
	int		m_nExistDays;
	BYTE	m_btGenerationFlags;
	BYTE	m_btStateFlags;
	BYTE	m_btBindingMode;
	BYTE	m_btReforgeLuck;
	KItemSocket m_Sockets[4];
	int		m_nStackCount;						// 堆叠数量，旧存档默认一件。
	int		m_nCurrentDur;						// 当前耐久度
#ifndef _SERVER
	KRUImage	m_Image;
#endif
// 以下是对外接口
public:
	void	ApplyMagicAttribToNPC(IN KNpc*, IN int = 0) const;
	void	RemoveMagicAttribFromNPC(IN KNpc*, IN int = 0) const;
	void	ApplyHiddenMagicAttribToNPC(IN KNpc*, IN int) const;
	void	RemoveHiddenMagicAttribFromNPC(IN KNpc*, IN int) const;
	KItemGeneratorParam * GetItemParam(){return &m_GeneratorParam;};
	void	SetID(DWORD dwID) { m_dwID = dwID; };
	DWORD	GetID() const { return m_dwID; };
	int		GetDetailType() const { return m_CommonAttrib.nDetailType; };
	int		GetGenre() const { return m_CommonAttrib.nItemGenre; };
	int		GetSeries() const { return m_CommonAttrib.nSeries; };
	int		GetParticular() const { return m_CommonAttrib.nParticularType; };
	int		GetLevel() const { return m_CommonAttrib.nLevel; };
	void	SetSeries(int nSeries) { m_CommonAttrib.nSeries = nSeries; };
	int		GetWidth() const { return m_CommonAttrib.nWidth; };
	int		GetHeight() const { return m_CommonAttrib.nHeight; };
	int		GetPrice() const { return m_CommonAttrib.nPrice; };
	char*	GetName() const { return (char *)m_CommonAttrib.szItemName; };
	int		GetObjIdx() { return m_CommonAttrib.nObjIdx;};
	void*	GetRequirement(IN int);
	BOOL	IsBound() const { return (m_btStateFlags & 1) != 0; };
	BYTE	GetBindingMode() const { return m_btBindingMode; };
	void	SetBinding(BOOL bBound, BYTE btMode)
	{
		m_btStateFlags = (m_btStateFlags & ~1) | (bBound ? 1 : 0);
		m_btBindingMode = bBound ? btMode : 0;
	};
	int		GetStackCount() const { return m_nStackCount > 0 ? m_nStackCount : 1; };
	int		GetMaxStackCount() const;
	BOOL	CanStackWith(const KItem& Other) const;
	BOOL	SetStackCount(int nCount);
	BOOL	GetMagicDescription(char* pszText, int nSize) const;
	int		GetMaxDurability();
	int		GetTotalMagicLevel();
	int		GetMagicAttribCount() const;
	int		GetQualityLabel() const; // 地面名称颜色：白0、蓝1、绿2、黄3、紫4。
	int		GetRequireLevel() const;
	BYTE	GetGenerationFlags() const { return m_btGenerationFlags; };
	KItemNormalAttrib GetAppliedAttrib(const KItemNormalAttrib& Attrib, BOOL bMagic = FALSE) const;
	DWORD	GetUpgradeData() const { return m_dwUpgradeData; };
	DWORD	GetGrowthSpiritData() const { return m_dwGrowthSpiritData; };
	int		GetInstrumentGrowth() const { return (int)((m_dwGrowthSpiritData >> 16) & 0xFF); };
	int		GetInstrumentSpirit() const { return (int)(m_dwGrowthSpiritData & 0xFFFF); };
	int		GetActiveSkillID() const { return m_nActiveSkillID; };
	void	SetGrowthSpiritData(DWORD dwData)
	{
		if (GetGenre() != item_equip || GetDetailType() != equip_instrument)
		{
			m_dwGrowthSpiritData = 0;
			return;
		}
		m_dwGrowthSpiritData = dwData & 0x00FFFFFFu;
	}
	void	SetInstrumentGrowthSpirit(int nGrowth, int nSpirit)
	{
		if (GetGenre() != item_equip || GetDetailType() != equip_instrument)
		{
			m_dwGrowthSpiritData = 0;
			return;
		}
		if (nGrowth < 0) nGrowth = 0;
		if (nGrowth > 100) nGrowth = 100;
		if (nSpirit < 0) nSpirit = 0;
		if (nSpirit > 65535) nSpirit = 65535;
		m_dwGrowthSpiritData = (((DWORD)nGrowth & 0xFFu) << 16) | ((DWORD)nSpirit & 0xFFFFu);
	}
	static BOOL SimulateInstrumentSpiritGain(int nVersion, int nCurGrowth, int nCurSpirit, int nDeltaSpirit, int* pnNewGrowth, int* pnNewSpirit, int* pnAppliedDelta = NULL);
	const KItemSocket* GetSocket(int nSlot) const
	{
		return nSlot >= 0 && nSlot < 4 ? &m_Sockets[nSlot] : NULL;
	}
	BOOL SetSocket(int nSlot, const KItemSocket& Socket)
	{
		if (nSlot < 0 || nSlot >= 4 || GetGenre() != item_equip)
			return FALSE;
		m_Sockets[nSlot] = Socket;
		return TRUE;
	}
	void ClearSockets()
	{
		memset(m_Sockets, 0, sizeof(m_Sockets));
	}
	int		GetRepairPrice();
	int		GetRepairMagicAttribCount() const;
	void	Remove();
	BOOL	SetBaseAttrib(IN const KItemNormalAttrib*);
	BOOL	SetRequireAttrib(IN const KItemNormalAttrib*);
	BOOL	SetMagicAttrib(IN const KItemNormalAttrib*);
	void	SetDurability(IN const int nDur) { m_nCurrentDur = nDur; };
	int		GetDurability() { return m_nCurrentDur; };
	KItemGeneratorParam*	GetGeneratorParam() { return &m_GeneratorParam; }
	int		Abrade(IN const int nRange);
	BOOL	CanBeRepaired();
#ifndef _SERVER
	void	Paint(int nX, int nY);
	void	GetDesc(char* pszMsg, bool bShowPrice = false, int nPriceScale = 1, int nActiveAttrib = 0);
#endif

// 以下是辅助接口
friend class	KItemGenerator;
friend class	KPlayer;
friend class	KItemList;
private:
	BOOL SetAttrib_CBR(IN const KBASICPROP_EQUIPMENT*);
	BOOL SetAttrib_MA(IN const KItemNormalAttrib*);
	BOOL SetAttrib_MA(IN const KMACP*);
	void operator = (const KBASICPROP_EQUIPMENT&);
	void operator = (const KBASICPROP_MEDMATERIAL&);
	void operator = (const KBASICPROP_MINE&);
	void operator = (const KBASICPROP_MEDICINE&);
	void operator = (const KBASICPROP_NORMALITEM&);
	void operator = (const KBASICPROP_QUEST&);
	void operator = (const KBASICPROP_TOWNPORTAL&);
	void operator = (const KBASICPROP_EQUIPMENT_UNIQUE&);
	// flying add this overload operator.
	void operator = (const KBASICPROP_EQUIPMENT_GOLD&);
	BOOL Gen_Equipment_Unique(const KBASICPROP_EQUIPMENT*, const KBASICPROP_EQUIPMENT_UNIQUE*);

// 以下是辅助函数
private:
	BOOL SetAttrib_Base(const KEQCP_BASIC*);
	BOOL SetAttrib_Req(const KEQCP_REQ*);
};

extern KItem Item[MAX_ITEM];

#endif
