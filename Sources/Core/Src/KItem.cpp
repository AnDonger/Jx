#include "KCore.h"
#include "MyAssert.H"
#include "KTabFile.h"
#include "KNpc.h"
#include "KNpcAttribModify.h"
#include "KItem.h"
#include <time.h>
#include "KItemSet.h"
#include "KItemGenerator.h"
#include "KMagicDesc.h"
#include <float.h>
#include <limits.h>
#ifndef _STANDALONE
#include "../../../lib/S3DBInterface.h"
#else
#include "S3DBInterface.h"
#endif

#ifndef _SERVER
#include "ImgRef.h"
#include "KPlayer.h"
#include "../../Represent/iRepresent/iRepresentshell.h"
#endif

KItem	Item[MAX_ITEM];
int GetRandomNumber(int nMin, int nMax);

KItem::KItem()
{
	::memset(&m_CommonAttrib,    0, sizeof(m_CommonAttrib));
	::memset(m_aryBaseAttrib,    0, sizeof(m_aryBaseAttrib));
	::memset(m_aryRequireAttrib, 0, sizeof(m_aryRequireAttrib));
	::memset(m_aryMagicAttrib,   0, sizeof(m_aryMagicAttrib));
	::memset(m_aryHiddenAttrib,  0, sizeof(m_aryHiddenAttrib));
	::memset(&m_GeneratorParam,	 0, sizeof(m_GeneratorParam));
	m_nCurrentDur = -1;
	m_nStackCount = 1;
	m_dwUpgradeData = 0;
	m_dwGrowthSpiritData = 0;
	m_nActiveSkillID = 0;
	ClearSockets();
	m_btGenerationFlags = 0;
	m_btStateFlags = 0;
	m_btBindingMode = 0;
	m_btReforgeLuck = 0;
	m_dwValidityStartTime = 0;
	m_nExistDays = 0;
#ifndef _SERVER
	::memset(&m_Image,   0, sizeof(KRUImage));
#endif
	m_nIndex = 0;
}

KItem::~KItem()
{
}

BOOL KItem::CanTrade() const
{
	return !IsBound() && !IsExpired() && ItemGen.IsTradeAllowed(*this);
}

void* KItem::GetRequirement(IN int nReq)
{
	int i = sizeof(m_aryRequireAttrib)/sizeof(m_aryRequireAttrib[0]);
	if (nReq >= i)
		return NULL;

	return &m_aryRequireAttrib[nReq];
}
/******************************************************************************
功能:	将item上的魔法应用到NPC身上
入口：	pNPC: 指向NPC的指针，nMagicAcive：打开的隐藏属性数目
出口:	魔法被应用。
		具体工作由KNpc的成员函数完成。
		KItem 对象本身没有成员变量被修改
******************************************************************************/
BOOL KItem::SimulateInstrumentSpiritGain(int nVersion, int nCurGrowth, int nCurSpirit, int nDeltaSpirit, int* pnNewGrowth, int* pnNewSpirit, int* pnAppliedDelta)
{
	if (nDeltaSpirit <= 0 || nCurGrowth < 0 || nCurSpirit < 0)
		return FALSE;
	int nMaxGrowth = ItemGen.GetInstrumentGrowthMax(nVersion);
	if (nMaxGrowth <= 0 || nCurGrowth >= nMaxGrowth)
		return FALSE;
	int nGrowth = nCurGrowth;
	int nSpirit = nCurSpirit;
	int nRemain = nDeltaSpirit;
	while (nGrowth < nMaxGrowth && nRemain > 0)
	{
		const KInstrumentGrowthRule* pRule = ItemGen.GetInstrumentGrowthRule(nVersion, nGrowth);
		if (!pRule || pRule->nNeedSpirit <= 0)
			return FALSE;
		if (nSpirit + nRemain >= pRule->nNeedSpirit)
		{
			nRemain -= (pRule->nNeedSpirit - nSpirit);
			nGrowth++;
			nSpirit = 0;
		}
		else
		{
			nSpirit += nRemain;
			nRemain = 0;
		}
	}
	if (nGrowth >= nMaxGrowth)
	{
		nGrowth = nMaxGrowth;
		nSpirit = 0;
	}
	if (pnNewGrowth)
		*pnNewGrowth = nGrowth;
	if (pnNewSpirit)
		*pnNewSpirit = nSpirit;
	if (pnAppliedDelta)
		*pnAppliedDelta = nDeltaSpirit - nRemain;
	return TRUE;
}

KItemNormalAttrib KItem::GetAppliedAttrib(const KItemNormalAttrib& Attrib, BOOL bMagic) const
{
	KItemNormalAttrib Result = Attrib;
	if (Result.nAttribType > 0 && GetGenre() == item_equip && GetDetailType() == equip_instrument &&
		Result.nAttribType >= 27 && Result.nAttribType <= 343)
	{
		const KInstrumentGrowthRule* pRule =
			ItemGen.GetInstrumentGrowthRule(m_GeneratorParam.nVersion, GetInstrumentGrowth());
		if (pRule)
			Result.nValue[0] = (Result.nValue[0] * pRule->nMagicPercent) / 100;
	}
	if (Result.nAttribType > 0 && GetGenre() == item_equip &&
		ItemGen.UsesClassMagicWeights(m_GeneratorParam.nVersion))
	{
		Result.nValue[0] += ItemGen.GetUpgradeAttribValue(*this, Result.nAttribType);
		if (bMagic && (Result.nAttribType == 36 || Result.nAttribType == 305))
			Result.nValue[0] = min(200, Result.nValue[0]);
	}
	return Result;
}

void KItem::ApplyMagicAttribToNPC(IN KNpc* pNPC, IN int nMagicActive /* = 0 */) const
{
	_ASSERT(this != NULL);
	_ASSERT(nMagicActive >= 0);

	// 新版职业权重魔法表六项均按原顺序应用，不沿用旧五行隐藏后缀。
	BOOL bModern = GetGenre() == item_equip && ItemGen.UsesClassMagicWeights(m_GeneratorParam.nVersion);
	int nCount = bModern ? 3 : nMagicActive;
	int i;

	// 基础属性调整NPC
	for (i = 0; i < sizeof(m_aryBaseAttrib)/sizeof(m_aryBaseAttrib[0]); i++)
	{
		const KItemNormalAttrib* pAttrib;
		KItemNormalAttrib AppliedAttrib = GetAppliedAttrib(m_aryBaseAttrib[i]);
		pAttrib = &AppliedAttrib;
		if (INVALID_ATTRIB != pAttrib->nAttribType)
		{
			g_NpcAttribModify.ModifyEquipmentAttrib(pNPC, pAttrib);
		}
	}
	// 客户端73E9E0：指定高阶套装的第五条须改造至9次才生效。
	int nDetail = GetDetailType();
	int nParticular = m_CommonAttrib.nParticularType;
	BOOL bUpgradeGate = bModern &&
		(((nDetail == 2 || nDetail == 9) && nParticular >= 62 && nParticular <= 73) ||
		 ((nDetail == 5 || nDetail == 6 || nDetail == 7) && nParticular >= 38 && nParticular <= 49));
	// 魔法属性调整NPC
	for (i = 0; i < sizeof(m_aryMagicAttrib)/sizeof(m_aryMagicAttrib[0]); i++)
	{
		if (i == 4 && bUpgradeGate && (m_dwUpgradeData & 0xff) < 9)
			continue;
		const KItemNormalAttrib* pAttrib;
		KItemNormalAttrib AppliedAttrib = GetAppliedAttrib(m_aryMagicAttrib[i], TRUE);
		pAttrib = &AppliedAttrib;

		if (INVALID_ATTRIB != pAttrib->nAttribType)
		{
			if (i & 1)						// 为奇数，是后缀（i从零开始）
			{
				if (nCount > 0)
				{
					g_NpcAttribModify.ModifyEquipmentAttrib(pNPC, pAttrib);
					nCount--;
				}
			}
			else
			{
				g_NpcAttribModify.ModifyEquipmentAttrib(pNPC, pAttrib);
			}
		}
	}
	if (GetGenre() == item_equip && GetDetailType() == equip_instrument)
	{
		const KInstrumentGrowthRule* pRule =
			ItemGen.GetInstrumentGrowthRule(m_GeneratorParam.nVersion, GetInstrumentGrowth());
		if (pRule)
		{
			for (int h = 0; h < 3; h++)
			{
				if (m_aryHiddenAttrib[h].nAttribType >= 27 && m_aryHiddenAttrib[h].nAttribType <= 343 &&
					pRule->nHiddenPercent[h] > 0)
				{
					KItemNormalAttrib Hidden = m_aryHiddenAttrib[h];
					Hidden.nValue[0] = (Hidden.nValue[0] * pRule->nHiddenPercent[h]) / 100 +
						ItemGen.GetUpgradeAttribValue(*this, Hidden.nAttribType);
					g_NpcAttribModify.ModifyEquipmentAttrib(pNPC, &Hidden);
				}
			}
		}
	}
	if (GetGenre() == item_equip)
	{
		for (int nSlot = 0; nSlot < 4; nSlot++)
		{
			KItemNormalAttrib Attrib;
			if (ItemGen.GetSocketAttrib(m_Sockets[nSlot], &Attrib))
			{
				g_NpcAttribModify.ModifyEquipmentAttrib(pNPC, &Attrib);
			}
		}
	}
}

/******************************************************************************
功能:	将item上的魔法从NPC身上移除
入口：	pNPC: 指向NPC的指针，nMagicAcive：打开的隐藏属性数目
出口:	魔法被应用。
		具体工作由KNpc的成员函数完成。
		KItem 对象本身没有成员变量被修改
******************************************************************************/
void KItem::RemoveMagicAttribFromNPC(IN KNpc* pNPC, IN int nMagicActive /* = 0 */) const
{
	_ASSERT(this != NULL);
	_ASSERT(nMagicActive >= 0);

	// 新版职业权重魔法表六项均按原顺序应用，不沿用旧五行隐藏后缀。
	BOOL bModern = GetGenre() == item_equip && ItemGen.UsesClassMagicWeights(m_GeneratorParam.nVersion);
	int nCount = bModern ? 3 : nMagicActive;
	int	i;
	
	// 基础属性调整NPC
	for (i = 0; i < sizeof(m_aryBaseAttrib)/sizeof(m_aryBaseAttrib[0]); i++)
	{
		const KItemNormalAttrib* pAttrib;
		KItemNormalAttrib AppliedAttrib = GetAppliedAttrib(m_aryBaseAttrib[i]);
		pAttrib = &AppliedAttrib;
		if (INVALID_ATTRIB != pAttrib->nAttribType)
		{
			KItemNormalAttrib RemoveAttrib;
			RemoveAttrib.nAttribType = pAttrib->nAttribType;
			RemoveAttrib.nValue[0] = -pAttrib->nValue[0];
			RemoveAttrib.nValue[1] = -pAttrib->nValue[1];
			RemoveAttrib.nValue[2] = -pAttrib->nValue[2];
			g_NpcAttribModify.ModifyEquipmentAttrib(pNPC, &RemoveAttrib);
		}
	}

	int nDetail = GetDetailType();
	int nParticular = m_CommonAttrib.nParticularType;
	BOOL bUpgradeGate = bModern &&
		(((nDetail == 2 || nDetail == 9) && nParticular >= 62 && nParticular <= 73) ||
		 ((nDetail == 5 || nDetail == 6 || nDetail == 7) && nParticular >= 38 && nParticular <= 49));

	for (i = 0; i < sizeof(m_aryMagicAttrib)/sizeof(m_aryMagicAttrib[0]); i++)
	{
		if (i == 4 && bUpgradeGate && (m_dwUpgradeData & 0xff) < 9)
			continue;
		const KItemNormalAttrib* pAttrib;
		KItemNormalAttrib AppliedAttrib = GetAppliedAttrib(m_aryMagicAttrib[i], TRUE);
		pAttrib = &AppliedAttrib;

		if (INVALID_ATTRIB != pAttrib->nAttribType)		// TODO: 为 -1 定义一个常量?
		{
			KItemNormalAttrib RemoveAttrib;
			if (i & 1)						// 为奇数，是后缀（i从零开始）
			{
				if (nCount > 0)
				{
					RemoveAttrib.nAttribType = pAttrib->nAttribType;
					RemoveAttrib.nValue[0] = -pAttrib->nValue[0];
					RemoveAttrib.nValue[1] = -pAttrib->nValue[1];
					RemoveAttrib.nValue[2] = -pAttrib->nValue[2];
					g_NpcAttribModify.ModifyEquipmentAttrib(pNPC, &RemoveAttrib);
					nCount--;
				}
			}
			else
			{
				RemoveAttrib.nAttribType = pAttrib->nAttribType;
				RemoveAttrib.nValue[0] = -pAttrib->nValue[0];
				RemoveAttrib.nValue[1] = -pAttrib->nValue[1];
				RemoveAttrib.nValue[2] = -pAttrib->nValue[2];
				g_NpcAttribModify.ModifyEquipmentAttrib(pNPC, &RemoveAttrib);
			}
		}
	}
	if (GetGenre() == item_equip && GetDetailType() == equip_instrument)
	{
		const KInstrumentGrowthRule* pRule =
			ItemGen.GetInstrumentGrowthRule(m_GeneratorParam.nVersion, GetInstrumentGrowth());
		if (pRule)
		{
			for (int h = 0; h < 3; h++)
			{
				if (m_aryHiddenAttrib[h].nAttribType >= 27 && m_aryHiddenAttrib[h].nAttribType <= 343 &&
					pRule->nHiddenPercent[h] > 0)
				{
					KItemNormalAttrib Hidden = m_aryHiddenAttrib[h];
					Hidden.nValue[0] = -((Hidden.nValue[0] * pRule->nHiddenPercent[h]) / 100 +
						ItemGen.GetUpgradeAttribValue(*this, Hidden.nAttribType));
					g_NpcAttribModify.ModifyEquipmentAttrib(pNPC, &Hidden);
				}
			}
		}
	}
	if (GetGenre() == item_equip)
	{
		for (int nSlot = 0; nSlot < 4; nSlot++)
		{
			KItemNormalAttrib Attrib;
			if (ItemGen.GetSocketAttrib(m_Sockets[nSlot], &Attrib))
			{
				Attrib.nValue[0] = -Attrib.nValue[0];
				g_NpcAttribModify.ModifyEquipmentAttrib(pNPC, &Attrib);
			}
		}
	}
}

/******************************************************************************
功能:	将item上的第N项隐藏魔法属性应用到NPC身上
入口：	pNPC: 指向NPC的指针
出口:	魔法被应用。
		具体工作由KNpc的成员函数完成。
		KItem 对象本身没有成员变量被修改
******************************************************************************/
void KItem::ApplyHiddenMagicAttribToNPC(IN KNpc* pNPC, IN int nMagicActive) const
{
	_ASSERT(this != NULL);
	if (nMagicActive <= 0)
		return;

	const KItemNormalAttrib* pAttrib;
	pAttrib = &(m_aryMagicAttrib[(nMagicActive << 1) - 1]);	// 后缀为隐藏属性所以乘2减一
	if (-1 != pAttrib->nAttribType)
	{
		g_NpcAttribModify.ModifyEquipmentAttrib(pNPC, pAttrib);
	}
}

/******************************************************************************
功能:	将item上的第N项隐藏魔法属性从NPC身上移除
入口：	pNPC: 指向NPC的指针，nMagicActive：第n项魔法属性
出口:	魔法被移除。
		具体工作由KNpc的成员函数完成。
		KItem 对象本身没有成员变量被修改
******************************************************************************/
void KItem::RemoveHiddenMagicAttribFromNPC(IN KNpc* pNPC, IN int nMagicActive) const
{
	_ASSERT(this != NULL);
	if (nMagicActive <= 0)
		return;

	const KItemNormalAttrib* pAttrib;
	pAttrib = &(m_aryMagicAttrib[(nMagicActive << 1) - 1]);	// 后缀为隐藏属性所以乘2减一
	if (-1 != pAttrib->nAttribType)
	{
		KItemNormalAttrib RemoveAttrib;
		RemoveAttrib.nAttribType = pAttrib->nAttribType;
		RemoveAttrib.nValue[0] = -pAttrib->nValue[0];
		RemoveAttrib.nValue[1] = -pAttrib->nValue[1];
		RemoveAttrib.nValue[2] = -pAttrib->nValue[2];
		g_NpcAttribModify.ModifyEquipmentAttrib(pNPC, &RemoveAttrib);
	}
}

/******************************************************************************
功能:	根据配置文件中的数据,为item的各项赋初值
入口：	pData: 给出来自配置文件的数据
出口:	成功时返回非零, 以下成员变量被值:
			m_CommonAttrib,m_aryBaseAttrib,m_aryRequireAttrib
		失败时返回零
说明:	CBR: Common,Base,Require
******************************************************************************/
BOOL KItem::SetAttrib_CBR(IN const KBASICPROP_EQUIPMENT* pData)
{
	_ASSERT(pData != NULL);
	
	BOOL bEC = FALSE;
	if (pData)
	{
		//SetAttrib_Common(pData);
		*this = *pData;		// 运算符重载
		SetAttrib_Base(pData->m_aryPropBasic);
		SetAttrib_Req(pData->m_aryPropReq);
		m_nActiveSkillID = pData->m_nActiveSkillID;
		ZeroMemory(m_aryHiddenAttrib, sizeof(m_aryHiddenAttrib));
		for (int h = 0; h < 3; h++)
		{
			const KEQCP_BASIC& Src = pData->m_aryPropHidden[h];
			if (Src.nType > 0)
			{
				m_aryHiddenAttrib[h].nAttribType = Src.nType;
				m_aryHiddenAttrib[h].nValue[0] = Src.sRange.nMin == Src.sRange.nMax ?
					Src.sRange.nMin : ItemGen.GetRandomNumber(Src.sRange.nMin, Src.sRange.nMax);
			}
		}
		if (pData->m_nItemGenre != item_equip || pData->m_nDetailType != equip_instrument)
			m_dwGrowthSpiritData = 0;
		bEC = TRUE;
	}
	return bEC;
}

BOOL KItem::SetAttrib_Base(const KEQCP_BASIC* pBasic)
{
	m_nCurrentDur = -1;
	for (int i = 0;
		 i < sizeof(m_aryBaseAttrib)/sizeof(m_aryBaseAttrib[0]); i++)
	{
		KItemNormalAttrib* pDst;
		const KEQCP_BASIC* pSrc;
		pDst = &(m_aryBaseAttrib[i]);
		pSrc = &(pBasic[i]);
		pDst->nAttribType = pSrc->nType;
		// 当前客户端前五项为基础属性，有颜色的装备再从模板生成五项固定附加属性。
		// 普通白装不消耗这五次随机数，保持后续随机魔法属性的序列。
		// Luck为0时基础属性取最小值；非0时按客户端种子生成。
		if (i >= 5 && m_CommonAttrib.nSeries == 0)
			pDst->nValue[0] = pSrc->sRange.nMax;
		else if (i < 5 && m_GeneratorParam.nLuck == 0)
			pDst->nValue[0] = pSrc->sRange.nMin;
		else
			pDst->nValue[0] = ItemGen.GetRandomNumber(pSrc->sRange.nMin, pSrc->sRange.nMax);
		pDst->nValue[1] = 0;	// RESERVED
		pDst->nValue[2] = 0;	// RESERVED
		if (pDst->nAttribType == magic_durability_v)
			SetDurability(pDst->nValue[0]);
	}
	if (m_nCurrentDur == 0)	// 说明没有耐久度属性
		m_nCurrentDur = -1;
	return TRUE;
}

BOOL KItem::SetAttrib_Req(const KEQCP_REQ* pReq)
{
	for (int i = 0;
		 i < sizeof(m_aryRequireAttrib)/sizeof(m_aryRequireAttrib[0]); i++)
	{
		KItemNormalAttrib* pDst;
		pDst = &(m_aryRequireAttrib[i]);
		pDst->nAttribType = pReq[i].nType;
		pDst->nValue[0] = pReq[i].nPara;
		pDst->nValue[1] = 0;	// RESERVED
		pDst->nValue[2] = 0;	// RESERVED
	}
	return TRUE;
}

/******************************************************************************
功能:	根据传入的数据, 为item的魔法属性赋初值
入口：	pMA: 给出数据
出口:	成功时返回非零, 以下成员变量被值:
			m_aryMagicAttrib
		失败时返回零
******************************************************************************/
BOOL KItem::SetAttrib_MA(IN const KItemNormalAttrib* pMA)
{
	if (NULL == pMA)
		{ _ASSERT(FALSE); return FALSE; }

	for (int i = 0; i < sizeof(m_aryMagicAttrib) / sizeof(m_aryMagicAttrib[0]); i++)
	{
		m_aryMagicAttrib[i] = pMA[i];
		// 永不磨损
		if (m_aryMagicAttrib[i].nAttribType == magic_indestructible_b)
		{
			SetDurability(-1);
		}
	}
	return TRUE;
}

/******************************************************************************
功能:	根据传入的数据, 为item的魔法属性赋初值
入口：	pMA: 给出数据
出口:	成功时返回非零, 以下成员变量被值:
			m_aryMagicAttrib
		失败时返回零
******************************************************************************/
BOOL KItem::SetAttrib_MA(IN const KMACP* pMA)
{
	if (NULL == pMA)
		{ _ASSERT(FALSE); return FALSE; }

	for (int i = 0; i < sizeof(m_aryMagicAttrib) / sizeof(m_aryMagicAttrib[0]); i++)
	{
		const KMACP* pSrc;
		KItemNormalAttrib* pDst;
		pSrc = &(pMA[i]);
		pDst = &(m_aryMagicAttrib[i]);

		pDst->nAttribType = pSrc->nPropKind;
		pDst->nValue[0] =  ::GetRandomNumber(pSrc->aryRange[0].nMin, pSrc->aryRange[0].nMax);
		pDst->nValue[1] =  ::GetRandomNumber(pSrc->aryRange[1].nMin, pSrc->aryRange[1].nMax);
		pDst->nValue[2] =  ::GetRandomNumber(pSrc->aryRange[2].nMin, pSrc->aryRange[2].nMax);
	}
	return TRUE;
}

void KItem::operator = (const KBASICPROP_EQUIPMENT& sData)
{
	KItemCommonAttrib* pCA = &m_CommonAttrib;
	pCA->nItemGenre		 = sData.m_nItemGenre;
	pCA->nDetailType	 = sData.m_nDetailType;
	pCA->nParticularType = sData.m_nParticularType;
	pCA->nObjIdx		 = sData.m_nObjIdx;
	pCA->bStack			 = sData.m_bStack;
	pCA->nWidth			 = sData.m_nWidth;
	pCA->nHeight		 = sData.m_nHeight;
	pCA->nPrice			 = sData.m_nPrice;
	pCA->nLevel			 = sData.m_nLevel;
	pCA->nSeries		 = sData.m_nSeries;
	::strcpy(pCA->szItemName,  sData.m_szName);
#ifndef _SERVER
	::strcpy(pCA->szImageName, sData.m_szImageName);
	::strcpy(pCA->szIntro,	   sData.m_szIntro);

	m_Image.Color.Color_b.a = 255;
	m_Image.nFrame = 0;
	m_Image.nISPosition = IMAGE_IS_POSITION_INIT;
	m_Image.nType = ISI_T_SPR;
	::strcpy(m_Image.szImage, pCA->szImageName);
	m_Image.uImage = 0;
#endif
}

void KItem::operator = (const KBASICPROP_MEDMATERIAL& sData)
{
	// 赋值: 共同属性部分
	KItemCommonAttrib* pCA = &(m_CommonAttrib);
	pCA->nItemGenre		 = sData.m_nItemGenre;
	pCA->nDetailType	 = sData.m_nDetailType;
	pCA->nParticularType = sData.m_nParticularType;
	pCA->nObjIdx		 = sData.m_nObjIdx;
	pCA->bStack			 = sData.m_bStack;
	pCA->nWidth			 = sData.m_nWidth;
	pCA->nHeight		 = sData.m_nHeight;
	pCA->nPrice			 = sData.m_nPrice;
	pCA->nLevel			 = sData.m_nLevel;
	pCA->nSeries		 = sData.m_nSeries;
	::strcpy(pCA->szItemName,  sData.m_szName);
#ifndef _SERVER
	::strcpy(pCA->szImageName, sData.m_szImageName);
	::strcpy(pCA->szIntro,	   sData.m_szIntro);
#endif
	// 赋值: 基本属性部分
	ZeroMemory(m_aryBaseAttrib, sizeof(m_aryBaseAttrib));
	ZeroMemory(m_aryRequireAttrib, sizeof(m_aryRequireAttrib));
	ZeroMemory(m_aryMagicAttrib, sizeof(m_aryMagicAttrib));
	KItemNormalAttrib* pBA = m_aryBaseAttrib;
	pBA[0].nAttribType = sData.m_nAttrib1_Type;
	pBA[0].nValue[0]   = sData.m_nAttrib1_Para;
	pBA[1].nAttribType = sData.m_nAttrib2_Type;
	pBA[1].nValue[0]   = sData.m_nAttrib2_Para;
	pBA[2].nAttribType = sData.m_nAttrib3_Type;
	pBA[2].nValue[0]   = sData.m_nAttrib3_Para;
	
	// 赋值: 需求属性部分: 无
	// 赋值: 魔法属性部分: 无
#ifndef _SERVER
	m_Image.Color.Color_b.a = 255;
	m_Image.nFrame = 0;
	m_Image.nISPosition = IMAGE_IS_POSITION_INIT;
	m_Image.nType = ISI_T_SPR;
	::strcpy(m_Image.szImage, pCA->szImageName);
	m_Image.uImage = 0;
#endif
}

void KItem::operator = (const KBASICPROP_MINE& sData)
{
	// 赋值: 共同属性部分
	KItemCommonAttrib* pCA = &m_CommonAttrib;
	pCA->nItemGenre		 = sData.m_nItemGenre;
	pCA->nDetailType	 = sData.m_nDetailType;
	pCA->nParticularType = sData.m_nParticularType;
	pCA->nObjIdx		 = sData.m_nObjIdx;
	pCA->bStack			 = sData.m_bStack;
	pCA->nWidth			 = sData.m_nWidth;
	pCA->nHeight		 = sData.m_nHeight;
	pCA->nPrice			 = sData.m_nPrice;
	pCA->nLevel			 = sData.m_nLevel;
	::strcpy(pCA->szItemName,  sData.m_szName);
#ifndef _SERVER
	::strcpy(pCA->szImageName, sData.m_szImageName);
	::strcpy(pCA->szIntro,	   sData.m_szIntro);
#endif
	// 赋值: 需求属性部分: 无
	// 赋值: 魔法属性部分: 无
#ifndef _SERVER
	m_Image.Color.Color_b.a = 255;
	m_Image.nFrame = 0;
	m_Image.nISPosition = IMAGE_IS_POSITION_INIT;
	m_Image.nType = ISI_T_SPR;
	::strcpy(m_Image.szImage, pCA->szImageName);
	m_Image.uImage = 0;
#endif
}

void KItem::operator = (const KBASICPROP_QUEST& sData)
{
	// 赋值: 共同属性部分
	KItemCommonAttrib* pCA = &m_CommonAttrib;
	pCA->nItemGenre		 = sData.m_nItemGenre;
	pCA->nDetailType	 = sData.m_nDetailType;
	pCA->nParticularType = sData.m_nParticularType;
	pCA->nObjIdx		 = sData.m_nObjIdx;
	pCA->bStack			 = sData.m_bStack;
	pCA->nWidth			 = sData.m_nWidth;
	pCA->nHeight		 = sData.m_nHeight;
	pCA->nPrice			 = 0;
	pCA->nLevel			 = 1;
	pCA->nSeries		 = -1;
	::strcpy(pCA->szItemName,  sData.m_szName);
#ifndef _SERVER
	::strcpy(pCA->szImageName, sData.m_szImageName);
	::strcpy(pCA->szIntro,	   sData.m_szIntro);
#endif
	ZeroMemory(m_aryBaseAttrib, sizeof(m_aryBaseAttrib));
	// 赋值: 需求属性部分: 无
	ZeroMemory(m_aryRequireAttrib, sizeof(m_aryRequireAttrib));
	// 赋值: 魔法属性部分: 无
	ZeroMemory(m_aryMagicAttrib, sizeof(m_aryMagicAttrib));
#ifndef _SERVER
	m_Image.Color.Color_b.a = 255;
	m_Image.nFrame = 0;
	m_Image.nISPosition = IMAGE_IS_POSITION_INIT;
	m_Image.nType = ISI_T_SPR;
	::strcpy(m_Image.szImage, pCA->szImageName);
	m_Image.uImage = 0;
#endif
}

void KItem::operator = (const KBASICPROP_TOWNPORTAL& sData)
{
	// 赋值: 共同属性部分
	KItemCommonAttrib* pCA = &m_CommonAttrib;
	pCA->nItemGenre		 = sData.m_nItemGenre;
	pCA->nDetailType	 = 0;
	pCA->nParticularType = 0;
	pCA->nObjIdx		 = sData.m_nObjIdx;
	pCA->bStack			 = sData.m_bStack;
	pCA->nWidth			 = sData.m_nWidth;
	pCA->nHeight		 = sData.m_nHeight;
	pCA->nPrice			 = sData.m_nPrice;
	pCA->nLevel			 = 1;
	pCA->nSeries		 = -1;
	::strcpy(pCA->szItemName,  sData.m_szName);
#ifndef _SERVER
	::strcpy(pCA->szImageName, sData.m_szImageName);
	::strcpy(pCA->szIntro,	   sData.m_szIntro);
#endif
	ZeroMemory(m_aryBaseAttrib, sizeof(m_aryBaseAttrib));
	// 赋值: 需求属性部分: 无
	ZeroMemory(m_aryRequireAttrib, sizeof(m_aryRequireAttrib));
	// 赋值: 魔法属性部分: 无
	ZeroMemory(m_aryMagicAttrib, sizeof(m_aryMagicAttrib));
#ifndef _SERVER
	m_Image.Color.Color_b.a = 255;
	m_Image.nFrame = 0;
	m_Image.nISPosition = IMAGE_IS_POSITION_INIT;
	m_Image.nType = ISI_T_SPR;
	::strcpy(m_Image.szImage, pCA->szImageName);
	m_Image.uImage = 0;
#endif
}

void KItem::operator = (const KBASICPROP_NORMALITEM& sData)
{
	KItemCommonAttrib* pCA = &m_CommonAttrib;
	ZeroMemory(pCA, sizeof(*pCA));
	pCA->nItemGenre = sData.m_nItemGenre;
	pCA->nDetailType = sData.m_nDetailType;
	pCA->nParticularType = sData.m_nParticularType;
	pCA->nObjIdx = sData.m_nObjIdx;
	pCA->bStack = sData.m_bStack;
	pCA->nWidth = sData.m_nWidth;
	pCA->nHeight = sData.m_nHeight;
	pCA->nPrice = sData.m_nPrice;
	pCA->nLevel = sData.m_nLevel;
	pCA->nSeries = sData.m_nSeries;
	strcpy(pCA->szItemName, sData.m_szName);
	m_nExistDays = sData.m_nExistDays;
	if (m_nExistDays > 0 && !m_dwValidityStartTime)
		m_dwValidityStartTime = (DWORD)_time64(NULL);
	ZeroMemory(m_aryBaseAttrib, sizeof(m_aryBaseAttrib));
	ZeroMemory(m_aryRequireAttrib, sizeof(m_aryRequireAttrib));
	ZeroMemory(m_aryMagicAttrib, sizeof(m_aryMagicAttrib));
#ifndef _SERVER
	strcpy(pCA->szImageName, sData.m_szImageName);
	g_StrCpyLen(pCA->szIntro, sData.m_szIntro, sizeof(pCA->szIntro));
	m_Image.Color.Color_b.a = 255;
	m_Image.nFrame = 0;
	m_Image.nISPosition = IMAGE_IS_POSITION_INIT;
	m_Image.nType = ISI_T_SPR;
	strcpy(m_Image.szImage, pCA->szImageName);
	m_Image.uImage = 0;
#endif
}

void KItem::operator = (const KBASICPROP_MEDICINE& sData)
{
	// 赋值: 共同属性部分
	KItemCommonAttrib* pCA = &m_CommonAttrib;
	pCA->nItemGenre		 = sData.m_nItemGenre;
	pCA->nDetailType	 = sData.m_nDetailType;
	pCA->nParticularType = sData.m_nParticularType;
	pCA->nObjIdx		 = sData.m_nObjIdx;
	pCA->bStack			 = sData.m_bStack;
	pCA->nWidth			 = sData.m_nWidth;
	pCA->nHeight		 = sData.m_nHeight;
	pCA->nPrice			 = sData.m_nPrice;
	pCA->nLevel			 = sData.m_nLevel;
	pCA->nSeries		 = sData.m_nSeries;
	::strcpy(pCA->szItemName,  sData.m_szName);
#ifndef _SERVER
	::strcpy(pCA->szImageName, sData.m_szImageName);
	::strcpy(pCA->szIntro,	   sData.m_szIntro);
#endif
	// 赋值: 基本属性部分
	ZeroMemory(m_aryBaseAttrib, sizeof(m_aryBaseAttrib));
	KItemNormalAttrib* pBA = m_aryBaseAttrib;
	pBA[0].nAttribType = sData.m_aryAttrib[0].nAttrib;
	pBA[0].nValue[0]   = sData.m_aryAttrib[0].nValue;
	pBA[0].nValue[1]   = sData.m_aryAttrib[0].nTime;
	pBA[1].nAttribType = sData.m_aryAttrib[1].nAttrib;
	pBA[1].nValue[0]   = sData.m_aryAttrib[1].nValue;
	pBA[1].nValue[1]   = sData.m_aryAttrib[1].nTime;
	
	ZeroMemory(m_aryRequireAttrib, sizeof(m_aryRequireAttrib));
	ZeroMemory(m_aryMagicAttrib, sizeof(m_aryMagicAttrib));

#ifndef _SERVER
	m_Image.Color.Color_b.a = 255;
	m_Image.nFrame = 0;
	m_Image.nISPosition = IMAGE_IS_POSITION_INIT;
	m_Image.nType = ISI_T_SPR;
	::strcpy(m_Image.szImage, pCA->szImageName);
	m_Image.uImage = 0;
#endif

}

void KItem::operator = (const KBASICPROP_EQUIPMENT_UNIQUE& sData)
{
	// 赋值: 共同属性部分
	KItemCommonAttrib* pCA = &m_CommonAttrib;
	pCA->nItemGenre		 = sData.m_nItemGenre;
	pCA->nDetailType	 = sData.m_nDetailType;
	pCA->nParticularType = sData.m_nParticularType;
	pCA->nObjIdx		 = sData.m_nObjIdx;
	pCA->nPrice			 = sData.m_nPrice;
	pCA->nLevel			 = sData.m_nLevel;
	pCA->nSeries		 = sData.m_nSeries;
	::strcpy(pCA->szItemName,  sData.m_szName);
#ifndef _SERVER
	::strcpy(pCA->szImageName, sData.m_szImageName);
	::strcpy(pCA->szIntro,	   sData.m_szIntro);

	m_Image.Color.Color_b.a = 255;
	m_Image.nFrame = 0;
	m_Image.nISPosition = IMAGE_IS_POSITION_INIT;
	m_Image.nType = ISI_T_SPR;
	::strcpy(m_Image.szImage, pCA->szImageName);
	m_Image.uImage = 0;
#endif
}

//flying add this overloaded operator to generate a gold item.
void KItem::operator = (const KBASICPROP_EQUIPMENT_GOLD& sData)
{
	KItemCommonAttrib* pCA = &m_CommonAttrib;	
	pCA->nItemGenre		 = sData.m_nItemGenre;
	pCA->nDetailType	 = sData.m_nDetailType;
	pCA->nParticularType = sData.m_nParticularType;
	pCA->nObjIdx		 = sData.m_nObjIdx;
	pCA->nPrice			 = sData.m_nPrice;
	pCA->nLevel			 = sData.m_nLevel;
	pCA->nSeries		 = sData.m_nSeries;
	pCA->nWidth			 = sData.m_nWidth;
	pCA->nHeight		 = sData.m_nHeight;
	::strcpy(pCA->szItemName,  sData.m_szName);
#ifndef _SERVER
	::strcpy(pCA->szImageName, sData.m_szImageName);
	::strcpy(pCA->szIntro,	   sData.m_szIntro);
	m_Image.Color.Color_b.a = 255;
	m_Image.nFrame = 0;
	m_Image.nISPosition = IMAGE_IS_POSITION_INIT;
	m_Image.nType = ISI_T_SPR;
	::strcpy(m_Image.szImage, pCA->szImageName);
	m_Image.uImage = 0;
#endif
}

BOOL KItem::Gen_Equipment_Unique(const KBASICPROP_EQUIPMENT* pEqu,
								 const KBASICPROP_EQUIPMENT_UNIQUE* pUni)
{
	_ASSERT(this != NULL);
	_ASSERT(pEqu != NULL);
	_ASSERT(pUni != NULL);

	if (NULL == pEqu || NULL == pUni)
		{ _ASSERT(FALSE); return FALSE; }

	// 赋值: 共同属性部分
	*this = *pUni;		// 运算符重载
	KItemCommonAttrib* pCA = &m_CommonAttrib;
	pCA->bStack  = pEqu->m_bStack;
	pCA->nWidth  = pEqu->m_nWidth;
	pCA->nHeight = pEqu->m_nHeight;

	SetAttrib_Base(pEqu->m_aryPropBasic);		// 赋值: 基本属性部分
	SetAttrib_Req(pUni->m_aryPropReq);			// 赋值: 需求属性部分
	SetAttrib_MA(pUni->m_aryMagicAttribs);		// 赋值: 魔法属性部分

	return TRUE;
}

int KItem::GetMaxStackCount() const
{
	if (m_CommonAttrib.bStack <= 0)
		return 1;
	// 原物品表“是否叠加”可直接填写数量；旧表的1兼容布尔标记。
	if (m_CommonAttrib.bStack == 1 || m_CommonAttrib.bStack > 255)
		return 255;
	return m_CommonAttrib.bStack;
}

// 发奖脚本需要在入包合叠之前取得说明，避免继续访问已被合并的实例。
BOOL KItem::GetMagicDescription(char* pszText, int nSize) const
{
	if (!pszText || nSize <= 0)
		return FALSE;
	pszText[0] = 0;
	int nLength = 0;
	for (int i = 0; i < 6; i++)
	{
		if (!m_aryMagicAttrib[i].nAttribType)
			continue;
		const char* pszDesc = GetGenre() == item_materials ?
			g_MagicDesc.GetGemDesc(m_aryMagicAttrib[i]) :
			g_MagicDesc.GetDesc((void*)&m_aryMagicAttrib[i]);
		if (!pszDesc || !pszDesc[0])
			return FALSE;
		int nBytes = strlen(pszDesc);
		if (nLength + nBytes + (nLength ? 1 : 0) >= nSize)
			return FALSE;
		if (nLength)
			pszText[nLength++] = '\n';
		memcpy(pszText + nLength, pszDesc, nBytes);
		nLength += nBytes;
		pszText[nLength] = 0;
	}
	return TRUE;
}

BOOL KItem::CanStackWith(const KItem& Other) const
{
	if (this == &Other || GetMaxStackCount() <= 1 || Other.GetMaxStackCount() != GetMaxStackCount() ||
		GetGenre() == item_equip || GetGenre() != Other.GetGenre() ||
		GetDetailType() != Other.GetDetailType() || GetSeries() != Other.GetSeries() ||
		m_CommonAttrib.nParticularType != Other.m_CommonAttrib.nParticularType ||
		m_CommonAttrib.nLevel != Other.m_CommonAttrib.nLevel ||
		m_CommonAttrib.nWidth != Other.m_CommonAttrib.nWidth ||
		m_CommonAttrib.nHeight != Other.m_CommonAttrib.nHeight ||
		m_GeneratorParam.nVersion != Other.m_GeneratorParam.nVersion ||
		m_GeneratorParam.nLuck != Other.m_GeneratorParam.nLuck ||
		m_nCurrentDur != Other.m_nCurrentDur ||
		m_btStateFlags != Other.m_btStateFlags || m_btBindingMode != Other.m_btBindingMode ||
		GetValidityEndTime() != Other.GetValidityEndTime())
		return FALSE;
	// 相同表项仍须核对效果，避免把不同属性的消耗品合并。
	return memcmp(m_aryBaseAttrib, Other.m_aryBaseAttrib, sizeof(m_aryBaseAttrib)) == 0 &&
		memcmp(m_aryRequireAttrib, Other.m_aryRequireAttrib, sizeof(m_aryRequireAttrib)) == 0 &&
		memcmp(m_aryMagicAttrib, Other.m_aryMagicAttrib, sizeof(m_aryMagicAttrib)) == 0 &&
		memcmp(m_GeneratorParam.nGeneratorLevel, Other.m_GeneratorParam.nGeneratorLevel,
			sizeof(m_GeneratorParam.nGeneratorLevel)) == 0;
}

// 客户端73EA90按获得日的本地日界计算：第N天结束前仍可使用。
__int64 KItem::GetValidityEndTime() const
{
	if (m_nExistDays <= 0 || !m_dwValidityStartTime)
		return 0;
	__time64_t Start = m_dwValidityStartTime;
	tm Local = {};
	if (_localtime64_s(&Local, &Start) != 0)
		return 0;
	Local.tm_hour = Local.tm_min = Local.tm_sec = 0;
	Local.tm_mday += m_nExistDays;
	Local.tm_isdst = -1;
	__time64_t End = _mktime64(&Local);
	return End > 0 ? End - 1 : 0;
}

BOOL KItem::IsExpired(DWORD dwNow) const
{
	__int64 End = GetValidityEndTime();
	if (!End)
		return FALSE;
	return (__int64)(dwNow ? dwNow : (DWORD)_time64(NULL)) > End;
}

BOOL KItem::SetStackCount(int nCount)
{
	if (nCount < 1 || nCount > GetMaxStackCount())
		return FALSE;
	m_nStackCount = nCount;
	return TRUE;
}

void KItem::Remove()
{
	m_nIndex = 0;
	m_nStackCount = 1;
	m_dwUpgradeData = 0;
	m_dwGrowthSpiritData = 0;
	m_nActiveSkillID = 0;
	::memset(m_aryHiddenAttrib, 0, sizeof(m_aryHiddenAttrib));
	ClearSockets();
	m_btGenerationFlags = 0;
	m_btStateFlags = 0;
	m_btBindingMode = 0;
	m_btReforgeLuck = 0;
	m_dwValidityStartTime = 0;
	m_nExistDays = 0;
}

BOOL KItem::SetBaseAttrib(IN const KItemNormalAttrib* pAttrib)
{
	if (!pAttrib)
		return FALSE;

	for (int i = 0; i < sizeof(m_aryBaseAttrib) / sizeof(m_aryBaseAttrib[0]); i++)
	{
		m_aryBaseAttrib[i] = pAttrib[i];
	}
	return TRUE;
}

BOOL KItem::SetRequireAttrib(IN const KItemNormalAttrib* pAttrib)
{
	if (!pAttrib)
		return FALSE;

	for (int i = 0; i < sizeof(m_aryRequireAttrib) / sizeof(m_aryRequireAttrib[0]); i++)
	{
		m_aryRequireAttrib[i] = pAttrib[i];
	}
	return TRUE;
}

BOOL KItem::SetMagicAttrib(IN const KItemNormalAttrib* pAttrib)
{
	return SetAttrib_MA(pAttrib);
}

//------------------------------------------------------------------
//	磨损，返回值表示剩余耐久度
//------------------------------------------------------------------
int KItem::Abrade(IN const int nRandRange)
{
	if (m_nCurrentDur == -1 || nRandRange == 0)	// 永不磨损
		return -1;

	if (m_nCurrentDur <= 0)
		return 0;

	if (g_Random(nRandRange) == 0)	// nRandRange分之一的概率
	{
		m_nCurrentDur--;
		if (m_nCurrentDur == 0)
		{
			return 0;
		}
	}
	return m_nCurrentDur;
}

#ifndef _SERVER
void KItem::Paint(int nX, int nY)
{
	m_Image.oPosition.nX = nX;
	m_Image.oPosition.nY = nY;
	m_Image.bRenderStyle = IMAGE_RENDER_STYLE_ALPHA;
	g_pRepresent->DrawPrimitives(1, &m_Image, RU_T_IMAGE, TRUE);
}

void KItem::GetDesc(char* pszMsg, bool bShowPrice, int nPriceScale, int nActiveAttrib)
{
	char	szColor[item_number][32] = 
	{
		"",
		"<color=White>",
		"",
		"",
		"<color=Yellow>",
	};

	if (m_CommonAttrib.nItemGenre == item_equip)
	{
		if (m_CommonAttrib.nLevel > 10)	// 黄金装备
		{
			strcpy(szColor[item_equip], "<color=Yellow>");
		}
		else if (m_aryMagicAttrib[0].nAttribType)	// 魔法装备
		{
			strcpy(szColor[item_equip], "<color=Blue>");
		}
		else
		{
			strcpy(szColor[item_equip], "<color=White>");
		}
	}
	strcpy(pszMsg, szColor[m_CommonAttrib.nItemGenre]);
	strcat(pszMsg, m_CommonAttrib.szItemName);
	strcat(pszMsg, "\n");
	if (bShowPrice && nPriceScale > 0)
	{
		char szPrice[32];
		sprintf(szPrice, "价格：%d", m_CommonAttrib.nPrice / nPriceScale);
		strcat(pszMsg, szPrice);
		strcat(pszMsg, "\n");
	}
	if (m_CommonAttrib.nItemGenre == item_equip)
	{
		switch(m_CommonAttrib.nSeries)
		{
		case series_metal:
			strcat(pszMsg, "<color=White>五行属性：<color=Metal>金");
			break;
		case series_wood:
			strcat(pszMsg, "<color=White>五行属性：<color=Wood>木");
			break;
		case series_water:
			strcat(pszMsg, "<color=White>五行属性：<color=Water>水");
			break;
		case series_fire:
			strcat(pszMsg, "<color=White>五行属性：<color=Fire>火");
			break;
		case series_earth:
			strcat(pszMsg, "<color=White>五行属性：<color=Earth>土");
			break;
		}
	}
	strcat(pszMsg, "\n");
	strcat(pszMsg, "<color=White>");
	strcat(pszMsg, m_CommonAttrib.szIntro);
	strcat(pszMsg, "\n");
	int i;//tuannd
	for ( i = 0; i < sizeof(m_aryBaseAttrib) / sizeof(m_aryBaseAttrib[0]); i++)
	{
		if (!m_aryBaseAttrib[i].nAttribType)
		{
			continue;
		}
		if (m_aryBaseAttrib[i].nAttribType == magic_durability_v)
		{
			char	szDurInfo[32];
			if (m_nCurrentDur == -1)
				sprintf(szDurInfo, "<color=Yellow>永不磨损<color=White>");
			else
				sprintf(szDurInfo, "耐久度 %3d / %3d", GetDurability(), GetMaxDurability());
			strcat(pszMsg, szDurInfo);
		}
		else
		{
			char* pszInfo = (char *)g_MagicDesc.GetDesc(&m_aryBaseAttrib[i]);
			if (!pszInfo || !pszInfo[0])
				continue;
			strcat(pszMsg, pszInfo);
		}
		strcat(pszMsg, "\n");
	}
 
	for (i = 0; i < 6; i++)
	{
		if (!m_aryRequireAttrib[i].nAttribType)
		{
			continue;
		}
		char* pszInfo = (char *)g_MagicDesc.GetDesc(&m_aryRequireAttrib[i]);
		if (!pszInfo || !pszInfo[0])
			continue;
		if (Player[CLIENT_PLAYER_INDEX].m_ItemList.EnoughAttrib(&m_aryRequireAttrib[i]))
		{
			strcat(pszMsg, "<color=White>");
		}
		else
		{
			strcat(pszMsg, "<color=Red>");
		}
		strcat(pszMsg, pszInfo);
		strcat(pszMsg, "\n");
	}

	for (i = 0; i < 6; i++)
	{
		if (!m_aryMagicAttrib[i].nAttribType)
		{
			continue;
		}
		char* pszInfo = (char *)g_MagicDesc.GetDesc(&m_aryMagicAttrib[i]);
		if (!pszInfo || !pszInfo[0])
			continue;
		if ((i & 1) == 0)
		{
			strcat(pszMsg, "<color=HBlue>");
		}
		else
		{
			if ((i>>1) < nActiveAttrib)
			{
				strcat(pszMsg, "<color=HBlue>");
			}
			else
			{
				strcat(pszMsg, "<color=DBlue>");
			}
		}
		strcat(pszMsg, pszInfo);
		strcat(pszMsg, "\n");
	}
}
#endif

int KItem::GetMaxDurability()
{
	for (int i = 0; i < sizeof(m_aryBaseAttrib) / sizeof(m_aryBaseAttrib[0]); i++)
	{
		if (m_aryBaseAttrib[i].nAttribType == magic_durability_v)
		{
			return m_aryBaseAttrib[i].nValue[0];
		}
	}
	return -1;
}

int KItem::GetTotalMagicLevel()
{
	int nRet = 0;
	for (int i = 0; i < 6; i++)
	{
		nRet += m_GeneratorParam.nGeneratorLevel[i];
	}
	return nRet;
}

int KItem::GetMagicAttribCount() const
{
	int nCount = 0;
	for (int i = 0; i < 6; i++)
	{
		if (m_aryMagicAttrib[i].nAttribType > 0)
			nCount++;
	}
	return nCount;
}

// 当前客户端 0x738460：按原模板品质与实际随机属性判定，不能使用角色五行 GetSeries()。
int KItem::GetQualityLabel() const
{
	if (GetGenre() != item_equip)
		return 0;
	const KBASICPROP_EQUIPMENT* pTemplate = ItemGen.GetEquipmentTemplate(
		GetDetailType(), GetParticular(), GetLevel(), m_GeneratorParam.nVersion);
	if (!pTemplate)
		return 0;
	int nQuality = pTemplate->m_nSeries;
	// 客户端详细类别15使用独立品质编码；其余装备的1000代表黄金。
	if (GetDetailType() == 15)
	{
		switch (nQuality)
		{
		case 1000: return 1;
		case 2000: return 3;
		case 3000: return 4;
		default: return 0;
		}
	}
	if (nQuality == 0)
		return m_aryMagicAttrib[0].nAttribType != 0 ? 1 : 0;
	if (nQuality > 0 && nQuality < 1000)
		return 2;
	if (nQuality == 1000)
		return 3;
	return nQuality == 2000 ? 4 : 0;
}

int KItem::GetRequireLevel() const
{
	int nLevel = 0;
	for (int i = 0; i < 6; i++)
	{
		if (m_aryRequireAttrib[i].nAttribType == magic_requirelevel)
			nLevel = max(nLevel, m_aryRequireAttrib[i].nValue[0]);
	}
	return nLevel;
}

// 计费条数与普通清理筛选用 GetMagicAttribCount 分开，避免改变宠物清理规则。
int KItem::GetRepairMagicAttribCount() const
{
	int nCount = 0;
	for (int i = 0; i < 6; i++)
	{
		int nType = m_aryMagicAttrib[i].nAttribType;
		if (nType >= 28 && nType <= 342)
			nCount++;
	}
	const KBASICPROP_EQUIPMENT* pTemplate = ItemGen.GetEquipmentTemplate(
		GetDetailType(), m_CommonAttrib.nParticularType, m_CommonAttrib.nLevel, m_GeneratorParam.nVersion);
	if (pTemplate && pTemplate->m_nSeries != 0)
	{
		// 当前服务端把模板五条固定魔法属性保存在 Base[5..9]。
		for (int i = 5; i < 10; i++)
		{
			int nType = m_aryBaseAttrib[i].nAttribType;
			if (nType >= 28 && nType <= 342)
				nCount++;
		}
		nCount += ItemGen.GetGreenMagicAttribCount(pTemplate->m_nSeries, m_GeneratorParam.nVersion);
	}
	return nCount;
}

int KItem::GetRepairPrice()
{
	// 当前原表189为无法修复标记，数值为0也有效；NPC与宠物共用此校验。
	for (int i = 0; i < sizeof(m_aryBaseAttrib) / sizeof(m_aryBaseAttrib[0]); i++)
		if (m_aryBaseAttrib[i].nAttribType == 189)
			return 0;
	for (int i = 0; i < sizeof(m_aryMagicAttrib) / sizeof(m_aryMagicAttrib[0]); i++)
		if (m_aryMagicAttrib[i].nAttribType == 189)
			return 0;
	const REPAIR_ITEM_PARAM& Param = ItemSet.m_sRepairParam;
	if (GetGenre() != item_equip || m_nCurrentDur < 0 ||
		Param.nMagicScale <= 0 || Param.nPriceScale < 0 || m_CommonAttrib.nPrice < 0)
		return 0;

	int nMaxDur = GetMaxDurability();
	if (nMaxDur <= 0 || m_nCurrentDur >= nMaxDur)
		return 0;

	// 全程 double，最终一次截断；不能用旧代码的逐步整数除法或魔法等级之和。
	double fPrice = (double)m_CommonAttrib.nPrice * (double)Param.nPriceScale / 100.0
		* (double)(nMaxDur - m_nCurrentDur) / (double)nMaxDur
		* ((double)Param.nMagicScale + GetRepairMagicAttribCount()) / (double)Param.nMagicScale;
	if (m_nCurrentDur == 0)
	{
		if (!_finite(Param.fUpLevelBaseNum) || !_finite(Param.fRequireLevelDivisor) ||
			Param.fUpLevelBaseNum <= 0 || Param.fRequireLevelDivisor <= 0)
			return 0;
		float fScaledBase = Param.fUpLevelBaseNum * 10000.0f;
		if (!_finite(fScaledBase) || fScaledBase >= (double)INT_MAX)
			return 0;
		double fBase = (double)(int)fScaledBase / 10000.0;
		double fUpgradeScale = 1.0;
		int nUpgradeCount = m_dwUpgradeData & 0xff;
		for (int i = 0; i < nUpgradeCount; i++)
			fUpgradeScale *= fBase;

		// 原模板需求不包含改造增加量；避免把改造后的需求再次用于断损系数。
		int nRequireLevel = GetRequireLevel();
		const KBASICPROP_EQUIPMENT* pTemplate = ItemGen.GetEquipmentTemplate(
			GetDetailType(), m_CommonAttrib.nParticularType, m_CommonAttrib.nLevel, m_GeneratorParam.nVersion);
		if (pTemplate)
		{
			nRequireLevel = 0;
			for (int i = 0; i < 6; i++)
			{
				if (pTemplate->m_aryPropReq[i].nType == magic_requirelevel)
				{
					nRequireLevel = pTemplate->m_aryPropReq[i].nPara;
					break;
				}
			}
		}
		fPrice = fPrice * fUpgradeScale * (double)max(1, nRequireLevel) / Param.fRequireLevelDivisor;
	}
	if (!_finite(fPrice) || fPrice > INT_MAX)
		return 0;
	return max(1, (int)fPrice);
}

BOOL KItem::CanBeRepaired()
{
	if (GetGenre() != item_equip)
		return FALSE;

	if (m_nCurrentDur == -1)
		return FALSE;

	int nMaxDur = GetMaxDurability();
	if (m_nCurrentDur == nMaxDur)
		return FALSE;

	return TRUE;
}