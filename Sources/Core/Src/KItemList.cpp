#include	"KCore.h"
#include	"MyAssert.H"
#include	"KItem.h"
#include	"KItemSet.h"
#include	"KItemGenerator.h"
#include	"KNpc.h"
#include	"KMath.h"
#include	"KPlayer.h"
#include	"KItemList.h"
#include	"KItemChangeRes.h"
#include	"KIniFile.h"
#include <vector>
#ifdef _SERVER
//#include	"../../Headers/IServer.h"
#include	"KObjSet.h"
#endif
#ifndef _SERVER
#include	"CoreShell.h"
#include	"../../Headers/IClient.h"
#endif

#ifdef _SERVER
static int g_nEquipmentRoomWidth = 0;
static int g_nEquipmentRoomHeight = 0;

BOOL KItemList::InitEquipmentRoomLayout()
{
	KIniFile Layout;
	if (!Layout.Load("\\ui\\ui3\\随身物品.ini"))
	{
		g_DebugLog("[Inventory] Original equipment layout unavailable.");
		return FALSE;
	}
	int nWidth, nHeight;
	Layout.GetInteger("ItemBox", "HUnits", 0, &nWidth);
	Layout.GetInteger("ItemBox", "VUnits", 0, &nHeight);
	if (nWidth <= 0 || nWidth > EQUIPMENT_ROOM_WIDTH ||
		nHeight <= 0 || nHeight > EQUIPMENT_ROOM_HEIGHT)
	{
		g_DebugLog("[Inventory] Invalid original equipment layout: width=%d height=%d", nWidth, nHeight);
		return FALSE;
	}
	g_nEquipmentRoomWidth = nWidth;
	g_nEquipmentRoomHeight = nHeight;
	g_DebugLog("[Inventory] Loaded original equipment layout: width=%d height=%d", nWidth, nHeight);
	return TRUE;
}

static BOOL IsEquipmentPosition(int nX, int nY, int nWidth, int nHeight)
{
	return nWidth > 0 && nHeight > 0 && nX >= 0 && nY >= 0 &&
		nWidth <= g_nEquipmentRoomWidth && nHeight <= g_nEquipmentRoomHeight &&
		nX <= g_nEquipmentRoomWidth - nWidth && nY <= g_nEquipmentRoomHeight - nHeight;
}

static BOOL FindEquipmentRoom(KInventory& Room, int nWidth, int nHeight, POINT* pPos)
{
	if (!pPos || !IsEquipmentPosition(0, 0, nWidth, nHeight))
		return FALSE;
	for (int nY = 0; nY <= g_nEquipmentRoomHeight - nHeight; nY++)
	{
		for (int nX = 0; nX <= g_nEquipmentRoomWidth - nWidth; nX++)
		{
			if (Room.CheckRoom(nX, nY, nWidth, nHeight))
			{
				pPos->x = nX;
				pPos->y = nY;
				return TRUE;
			}
		}
	}
	return FALSE;
}
#endif

// PK死亡惩罚掉穿的装备，各装备掉落的权值
#define		defEQUIP_POWER
#ifdef defEQUIP_POWER
	int		g_nEquipPower[itempart_num] =
	{2, 4, 2, 4, 1, 1, 1, 1, 1, 1, 0};
#endif

int KItemList::ms_ActiveEquip[itempart_num][MAX_ITEM_ACTIVE] = 
{
	{ itempart_foot, itempart_ring1	},	//	itempart_head = 0,
	{ itempart_weapon, itempart_head },	//	itempart_body,
	{ itempart_body, itempart_amulet },	//	itempart_belt,
	{ itempart_ring1, itempart_foot },	//	itempart_weapon,
	{ itempart_cuff, itempart_pendant },//	itempart_foot,
	{ itempart_belt, itempart_ring2 },	//	itempart_cuff,
	{ itempart_head, itempart_weapon },	//	itempart_amulet,
	{ itempart_cuff, itempart_pendant },//	itempart_ring1,
	{ itempart_amulet, itempart_body },	//	itempart_ring2,
	{ itempart_belt, itempart_ring2 },	//	itempart_pendant,
	{ itempart_horse, itempart_horse },	//	itempart_horse,
	{ -1, -1 },	// itempart_amulet2
	{ -1, -1 },	// itempart_jadependant
	{ -1, -1 },	// itempart_signet
	{ -1, -1 },	// itempart_instrument
};

int KItemList::ms_ActivedEquip[itempart_num][MAX_ITEM_ACTIVE] =
{
	{ itempart_body, itempart_amulet },	//	itempart_head = 0,
	{ itempart_ring2, itempart_belt },	//	itempart_body,
	{ itempart_pendant, itempart_cuff },//	itempart_belt,
	{ itempart_amulet, itempart_body },	//	itempart_weapon,
	{ itempart_weapon, itempart_head },	//	itempart_foot,
	{ itempart_foot, itempart_ring1 },	//	itempart_cuff,
	{ itempart_belt, itempart_ring2 },	//	itempart_amulet,
	{ itempart_weapon, itempart_head },	//	itempart_ring1,
	{ itempart_cuff, itempart_pendant },//	itempart_ring2,
	{ itempart_foot, itempart_ring1 },	//	itempart_pendant,
	{ itempart_horse, itempart_horse },	//	itempart_horse,
	{ -1, -1 },	// itempart_amulet2
	{ -1, -1 },	// itempart_jadependant
	{ -1, -1 },	// itempart_signet
	{ -1, -1 },	// itempart_instrument
};

KItemList::KItemList()
{
	m_PlayerIdx = 0;
	m_nListCurIdx = 0;
}

KItemList::~KItemList()
{

}


/*!*****************************************************************************
// Function		: KItemList::GetWeaponType
// Purpose		: 取得玩家装备的武器类型
// Return		: int 
// Comments		:
// Author		: Spe
*****************************************************************************/
int KItemList::GetWeaponType()
{
	if (m_EquipItem[itempart_weapon])
		return Item[m_EquipItem[itempart_weapon]].GetDetailType();
	else
		return -1;
}

void KItemList::GetWeaponDamage(int* nMin, int* nMax)
{
	int nWeaponIdx = m_EquipItem[itempart_weapon];
	if (nWeaponIdx && Item[nWeaponIdx].GetDurability() != 0)
	{
		_ASSERT(Item[nWeaponIdx].m_CommonAttrib.nItemGenre == item_equip 
			&& (Item[nWeaponIdx].m_CommonAttrib.nDetailType == equip_meleeweapon
			|| Item[nWeaponIdx].m_CommonAttrib.nDetailType == equip_rangeweapon));
		int nMinDamage, nMaxDamage, nEnhance;
		int nDamageMinBase = Item[nWeaponIdx].GetAppliedAttrib(Item[nWeaponIdx].m_aryBaseAttrib[0]).nValue[0];
		int	nDamageMaxBase = Item[nWeaponIdx].GetAppliedAttrib(Item[nWeaponIdx].m_aryBaseAttrib[1]).nValue[0];
		nMinDamage = 0;
		nMaxDamage = 0;
		nEnhance = 0;
		for (int i = 0; i < 6; i++)
		{
			KItemNormalAttrib Attrib = Item[nWeaponIdx].GetAppliedAttrib(Item[nWeaponIdx].m_aryMagicAttrib[i], TRUE);
			int nType = ItemGen.UsesClassMagicWeights(Item[nWeaponIdx].m_GeneratorParam.nVersion) ?
				GetInternalMagicAttribId(Attrib.nAttribType) : Attrib.nAttribType;
			switch (nType)
			{
			case magic_weapondamagemin_v:
				nMinDamage += Attrib.nValue[0];
				break;
			case magic_weapondamagemax_v:
				nMaxDamage += Attrib.nValue[0];
				break;
			case magic_weapondamageenhance_p:
				nEnhance += Attrib.nValue[0];
				break;
			default:
				break;
			}
		}
		*nMin = (nDamageMinBase + nMinDamage) * (100 + nEnhance) / 100;
		*nMax = (nDamageMaxBase + nMaxDamage) * (100 + nEnhance) / 100;
	}
	else	// 空手
	{
		/*
		int nDamageBase = Player[m_PlayerIdx].m_nCurStrength * Player[m_PlayerIdx].m_nCurDexterity;
		*nMin = nDamageBase >> 9;
		*nMax = nDamageBase >> 8;
		*/
		// 数值计算方法修改（孙英要求） by Spe 03/06/11
		_ASSERT(STRENGTH_SET_DAMAGE_VALUE > 0);
		*nMin = Player[m_PlayerIdx].m_nCurStrength / STRENGTH_SET_DAMAGE_VALUE + 1;
		*nMax = Player[m_PlayerIdx].m_nCurStrength / STRENGTH_SET_DAMAGE_VALUE + 1;
	}
}
/*!*****************************************************************************
// Function		: KItemList::Add
// Purpose		: 玩家得到一个装备
// Return		: int 
// Argumant		: int nIdx		Item数组的idx
// Argumant		: int nPlace
// Argumant		: int nX
// Argumant		: int nY
// Comments		:
// Author		: Spe
*****************************************************************************/
int KItemList::ClientEquipmentSlotToPart(int nSlot)
{
	switch (nSlot)
	{
	case 0:
		return itempart_head;
	case 1:
		return itempart_body;
	case 2:
		return itempart_belt;
	case 3:
		return itempart_foot;
	case 4:
		return itempart_pendant;
	case 5:
		return itempart_weapon;
	case 6:
		return itempart_horse;
	case 7:
		return itempart_amulet;
	case 8:
		return itempart_amulet2;
	case 9:
		return itempart_jadependant;
	case 10:
		return itempart_signet;
	case 11:
		return itempart_instrument;
	default:
		return -1;
	}
}

int KItemList::EquipmentPartToClientSlot(int nPart)
{
	switch (nPart)
	{
	case itempart_head:
		return 0;
	case itempart_body:
		return 1;
	case itempart_belt:
		return 2;
	case itempart_foot:
		return 3;
	case itempart_pendant:
		return 4;
	case itempart_weapon:
		return 5;
	case itempart_horse:
		return 6;
	case itempart_amulet:
		return 7;
	case itempart_amulet2:
		return 8;
	case itempart_jadependant:
		return 9;
	case itempart_signet:
		return 10;
	case itempart_instrument:
		return 11;
	default:
		return -1;
	}
}

#ifdef _SERVER
void KItemList::SyncItem(int nIdx, BOOL bRefresh)
{
	int nList = FindSame(nIdx);
	if (!nList)
		return;
	if (bRefresh)
	{
		ITEM_REMOVE_SYNC Remove;
		Remove.ProtocolType = s2c_removeitem;
		Remove.m_ID = Item[nIdx].GetID();
		g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, &Remove, sizeof(Remove));
	}

	SyncItemData(nIdx, m_Items[nList].nPlace, m_Items[nList].nX, m_Items[nList].nY);
}

void KItemList::SyncItemData(int nIdx, int nPlace, int nX, int nY, int nClient)
{
	if (nClient < 0) nClient = Player[m_PlayerIdx].m_nNetConnectIdx;
	GAME_ITEM_SYNC	sItem;
	memset(&sItem, 0, sizeof(sItem));
	sItem.Count = (BYTE)Item[nIdx].GetStackCount();
	sItem.ProtocolType = 0x75;
	sItem.m_ID = Item[nIdx].GetID();
	sItem.m_Genre = Item[nIdx].GetGenre();
	sItem.m_Detail = Item[nIdx].GetDetailType();
	sItem.m_Particur = Item[nIdx].GetParticular();
	sItem.m_Series = Item[nIdx].GetSeries();
	sItem.m_Level = Item[nIdx].GetLevel();
	sItem.m_Luck = Item[nIdx].m_GeneratorParam.nLuck;
	sItem.m_btPlace = nPlace;
	sItem.m_btX = nPlace == pos_equip ? EquipmentPartToClientSlot(nX) : nX;
	sItem.m_btY = nY;
	for (int j = 0; j < 6; j++)
		sItem.m_MagicLevel[j] = (BYTE)Item[nIdx].m_GeneratorParam.nGeneratorLevel[j];
	sItem.m_RandomSeed = Item[nIdx].m_GeneratorParam.uRandomSeed;
	sItem.m_Version = Item[nIdx].m_GeneratorParam.nVersion;
	sItem.m_Durability = Item[nIdx].GetDurability();
	sItem.unknown_1 = Item[nIdx].m_dwUpgradeData;
	sItem.unknown_2 = Item[nIdx].m_btGenerationFlags;
	sItem.ValidityStartTime = Item[nIdx].GetValidityStartTime();
	sItem.StateFlags = Item[nIdx].m_btStateFlags;
	sItem.BindingMode = Item[nIdx].m_btBindingMode;
	g_pServer->PackDataToClient(nClient, (BYTE*)&sItem, sizeof(GAME_ITEM_SYNC) - sizeof(sItem.unknown_9));
	if (Item[nIdx].GetGenre() == item_equip)
	{
		BOOL bNeedExtSync = Item[nIdx].GetGrowthSpiritData() != 0;
		for (int i = 0; i < 4 && !bNeedExtSync; i++)
		{
			const KItemSocket* pSocket = Item[nIdx].GetSocket(i);
			if (pSocket->GemID || pSocket->TypeID || pSocket->Seed)
				bNeedExtSync = TRUE;
		}
		if (bNeedExtSync)
			SyncItemSockets(nIdx, nClient);
	}
}

void KItemList::SyncItemSockets(int nIdx, int nClient)
{
	if (nClient < 0) nClient = Player[m_PlayerIdx].m_nNetConnectIdx;
	if (nIdx <= 0 || nIdx >= MAX_ITEM || Item[nIdx].GetGenre() != item_equip ||
		!FindSame(nIdx) || m_PlayerIdx <= 0 || m_PlayerIdx >= MAX_PLAYER)
		return;
	GAME_ITEM_SOCKETS_SYNC Packet = {};
	Packet.ProtocolType = 0xF4;
	Packet.ID = Item[nIdx].GetID();
	Packet.GrowthSpiritData = Item[nIdx].GetGrowthSpiritData();
	for (int i = 0; i < 4; i++)
	{
		const KItemSocket* pSocket = Item[nIdx].GetSocket(i);
		Packet.Sockets[i].GemID = pSocket->GemID;
		Packet.Sockets[i].TypeID = pSocket->TypeID;
		Packet.GemSeeds[i] = pSocket->Seed;
	}
	// 75 creates these unsupported extension members as zero. Keep that state;
	// never copy client stack bytes or use socket seeds as growth/jade data.
	g_pServer->PackDataToClient(nClient, &Packet, sizeof(Packet));
}

void KItemList::SyncInstrumentSpiritDelta(int nIdx, int nDeltaSpirit, BOOL bByItemID)
{
	if (!g_pServer || m_PlayerIdx <= 0 || m_PlayerIdx >= MAX_PLAYER ||
		nIdx <= 0 || nIdx >= MAX_ITEM || nDeltaSpirit <= 0 ||
		Item[nIdx].GetGenre() != item_equip || Item[nIdx].GetDetailType() != equip_instrument ||
		!FindSame(nIdx) || Player[m_PlayerIdx].m_nNetConnectIdx < 0)
		return;
	GAME_INSTRUMENT_SPIRIT_SYNC Packet = {};
	Packet.ProtocolType = 0xF8;
	Packet.Length = sizeof(Packet) - 1;
	Packet.Subtype = 0x4D;
	Packet.ItemID = Item[nIdx].GetID();
	Packet.DeltaSpirit = (DWORD)nDeltaSpirit;
	Packet.ByItemID = bByItemID ? 1 : 0;
	g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, &Packet, sizeof(Packet));
}

BOOL KItemList::AddEquippedInstrumentSpirit(int nDeltaSpirit)
{
	if (m_PlayerIdx <= 0 || m_PlayerIdx >= MAX_PLAYER || nDeltaSpirit <= 0)
		return FALSE;
	int nIdx = m_EquipItem[itempart_instrument];
	if (nIdx <= 0 || nIdx >= MAX_ITEM ||
		Item[nIdx].GetGenre() != item_equip ||
		Item[nIdx].GetDetailType() != equip_instrument)
		return FALSE;
	int nOldGrowth = Item[nIdx].GetInstrumentGrowth();
	int nOldSpirit = Item[nIdx].GetInstrumentSpirit();
	int nNewGrowth = nOldGrowth;
	int nNewSpirit = nOldSpirit;
	if (!KItem::SimulateInstrumentSpiritGain(
		Item[nIdx].GetGeneratorParam()->nVersion,
		nOldGrowth, nOldSpirit, nDeltaSpirit, &nNewGrowth, &nNewSpirit))
		return FALSE;
	Item[nIdx].SetInstrumentGrowthSpirit(nNewGrowth, nNewSpirit);
	if (nNewGrowth != nOldGrowth)
	{
		Player[m_PlayerIdx].UpdataCurData();
		Player[m_PlayerIdx].SetNpcDamageAttrib();
		Player[m_PlayerIdx].SyncEquipmentAttributes();
	}
	SyncInstrumentSpiritDelta(nIdx, nDeltaSpirit, FALSE);
	if (nNewGrowth != nOldGrowth && Player[m_PlayerIdx].m_nIndex > 0)
		Npc[Player[m_PlayerIdx].m_nIndex].m_SkillList.RefreshInstrumentActiveSkill(TRUE);
	Player[m_PlayerIdx].m_ulLastSaveTime = 0;
	return TRUE;
}

// 回购栏使用独立的逻辑槽位；不占背包格子，但沿用原物品存档和退出清理。
int KItemList::GetBuyBackItems(int* pItems)
{
	int nCount = 0;
	for (int nSlot = 0; nSlot < MAX_SHOP_BUYBACK_ITEM; nSlot++)
	{
		for (int nList = m_UseIdx.GetNext(0); nList; nList = m_UseIdx.GetNext(nList))
		{
			if (m_Items[nList].nPlace == pos_buyback &&
				m_Items[nList].nX == nSlot % 2 && m_Items[nList].nY == nSlot / 2)
			{
				pItems[nCount++] = m_Items[nList].nIdx;
				break;
			}
		}
	}
	return nCount;
}

void KItemList::SyncItemPosition(int nIdx)
{
	int nList = FindSame(nIdx);
	if (!nList)
		return;
	GAME_ITEM_POSITION_SYNC Info;
	ZeroMemory(&Info, sizeof(Info));
	Info.ProtocolType = 0xEF;
	Info.ItemID = Item[nIdx].GetID();
	Info.Place = m_Items[nList].nPlace;
	Info.X = m_Items[nList].nX;
	Info.Y = m_Items[nList].nY;
	g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, &Info, sizeof(Info));
}

BOOL KItemList::MoveShopItem(int nIdx, int nPlace, int nX, int nY, BOOL bSync)
{
	int nList = FindSame(nIdx);
	if (!nList)
		return FALSE;
	PlayerItem& Entry = m_Items[nList];
	if (nPlace == pos_buyback)
	{
		if ((Entry.nPlace != pos_hand && !IsBagItemPlace(Entry.nPlace) && Entry.nPlace != pos_buyback) ||
			nX < 0 || nX >= 2 || nY < 0 || nY >= MAX_SHOP_BUYBACK_ITEM / 2)
			return FALSE;
		for (int nOther = m_UseIdx.GetNext(0); nOther; nOther = m_UseIdx.GetNext(nOther))
		{
			if (nOther != nList && m_Items[nOther].nPlace == pos_buyback &&
				m_Items[nOther].nX == nX && m_Items[nOther].nY == nY)
				return FALSE;
		}
		if (Entry.nPlace == pos_hand)
			m_Hand = 0;
		else if (IsBagItemPlace(Entry.nPlace))
		{
			m_Room[InventoryRoomFromPlace(Entry.nPlace)].PickUpItem(nIdx, Entry.nX, Entry.nY,
				Item[nIdx].GetWidth(), Item[nIdx].GetHeight());
		}
	}
	else if (IsBagItemPlace(nPlace) && Entry.nPlace == pos_buyback)
	{
		if (!Player[m_PlayerIdx].IsInventoryPosition(nPlace, nX, nY, Item[nIdx].GetWidth(), Item[nIdx].GetHeight()) ||
			!m_Room[InventoryRoomFromPlace(nPlace)].PlaceItem(nX, nY, nIdx, Item[nIdx].GetWidth(), Item[nIdx].GetHeight()))
			return FALSE;
	}
	else
		return FALSE;
	Entry.nPlace = nPlace;
	Entry.nX = nX;
	Entry.nY = nY;
	if (bSync)
		SyncItemPosition(nIdx);
	return TRUE;
}

void KItemList::SyncItemCount(int nIdx)
{
	GAME_ITEM_COUNT_SYNC Count;
	memset(&Count, 0, sizeof(Count));
	Count.ProtocolType = 0xAD;
	Count.ItemID = Item[nIdx].GetID();
	Count.Count = (BYTE)Item[nIdx].GetStackCount();
	g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, &Count, sizeof(Count));
}

BOOL KItemList::BuyWithItemCurrency(KItem* pTemplate, int nCount, int nGenre, int nDetail, int nCost)
{
	if (!pTemplate || nCount <= 0 || nCost <= 0 || Player[m_PlayerIdx].CheckTrading() ||
		pTemplate->GetWidth() <= 0 || pTemplate->GetHeight() <= 0 ||
		(pTemplate->GetGenre() == nGenre && pTemplate->GetDetailType() == nDetail))
		return FALSE;

	struct ItemChange
	{
		int nIdx;
		int nCount;
	};
	struct NewStack
	{
		int nIdx;
		int Place;
		POINT Pos;
	};
	ItemChange Currency[MAX_PLAYER_ITEM];
	ItemChange Targets[MAX_PLAYER_ITEM];
	NewStack NewItems[MAX_PLAYER_ITEM];
	int nCurrencyCount = 0;
	int nTargetCount = 0;
	int nNewCount = 0;
	int nFreeCount = 0;
	int nRemainingCost = nCost;
	int nRemainingItems = nCount;
	for (int nList = m_FreeIdx.GetNext(0); nList; nList = m_FreeIdx.GetNext(nList))
		nFreeCount++;

	// 先计算各叠铜钱的扣除结果；鼠标、仓库和交易栏中的铜钱不参加结算。
	for (int nList = m_UseIdx.GetNext(0); nList && nRemainingCost; nList = m_UseIdx.GetNext(nList))
	{
		int nIdx = m_Items[nList].nIdx;
		if (!IsBagItemPlace(m_Items[nList].nPlace) || Item[nIdx].GetGenre() != nGenre ||
			Item[nIdx].GetDetailType() != nDetail)
			continue;
		int nUsed = Item[nIdx].GetStackCount();
		if (nUsed > nRemainingCost)
			nUsed = nRemainingCost;
		Currency[nCurrencyCount].nIdx = nIdx;
		Currency[nCurrencyCount].nCount = Item[nIdx].GetStackCount() - nUsed;
		if (Currency[nCurrencyCount].nCount == 0)
			nFreeCount++;
		nCurrencyCount++;
		nRemainingCost -= nUsed;
	}
	if (nRemainingCost)
		return FALSE;

	KInventory PlannedRoom[2];
	if (!PlannedRoom[0].Init(EQUIPMENT_ROOM_WIDTH, EQUIPMENT_ROOM_HEIGHT) ||
		!PlannedRoom[1].Init(5, 7))
		return FALSE;
	for (int nList = m_UseIdx.GetNext(0); nList; nList = m_UseIdx.GetNext(nList))
	{
		if (!IsBagItemPlace(m_Items[nList].nPlace))
			continue;
		int nIdx = m_Items[nList].nIdx;
		BOOL bRemoved = FALSE;
		for (int i = 0; i < nCurrencyCount; i++)
		{
			if (Currency[i].nIdx == nIdx && Currency[i].nCount == 0)
				bRemoved = TRUE;
		}
		if (bRemoved)
			continue;
		if (!PlannedRoom[m_Items[nList].nPlace == pos_equipment2 ? 1 : 0].PlaceItem(m_Items[nList].nX, m_Items[nList].nY, nIdx,
			Item[nIdx].GetWidth(), Item[nIdx].GetHeight()))
			return FALSE;
		if (nRemainingItems > 0 &&
			Player[m_PlayerIdx].IsInventoryPosition(m_Items[nList].nPlace, m_Items[nList].nX, m_Items[nList].nY,
				Item[nIdx].GetWidth(), Item[nIdx].GetHeight()) &&
			Item[nIdx].CanStackWith(*pTemplate))
		{
			int nAdded = Item[nIdx].GetMaxStackCount() - Item[nIdx].GetStackCount();
			if (nAdded > nRemainingItems)
				nAdded = nRemainingItems;
			if (nAdded > 0)
			{
				Targets[nTargetCount].nIdx = nIdx;
				Targets[nTargetCount++].nCount = Item[nIdx].GetStackCount() + nAdded;
				nRemainingItems -= nAdded;
			}
		}
	}

	// 为全部新叠预留位置和全局物品实例，失败时不改变玩家的任何数据。
	while (nRemainingItems > 0)
	{
		POINT Pos;
		if (nNewCount >= nFreeCount || nNewCount >= MAX_PLAYER_ITEM)
			break;
		int nBag = 0;
		if (!FindEquipmentRoom(PlannedRoom[0], pTemplate->GetWidth(), pTemplate->GetHeight(), &Pos))
		{
			nBag = 1;
			BOOL bFound = FALSE;
			for (int y = 0; y < 7 && !bFound; y++)
				for (int x = 0; x < 5 && !bFound; x++)
					if (Player[m_PlayerIdx].IsInventoryPosition(pos_equipment2, x, y,
						pTemplate->GetWidth(), pTemplate->GetHeight()) &&
						PlannedRoom[1].CheckRoom(x, y, pTemplate->GetWidth(), pTemplate->GetHeight()))
					{
						Pos.x = x; Pos.y = y; bFound = TRUE;
					}
			if (!bFound) break;
		}
		int nIdx = ItemSet.Add(pTemplate);
		if (!nIdx)
			break;
		int nStack = pTemplate->GetMaxStackCount();
		if (nStack > nRemainingItems)
			nStack = nRemainingItems;
		Item[nIdx].SetStackCount(nStack);
		PlannedRoom[nBag].PlaceItem(Pos.x, Pos.y, nIdx, pTemplate->GetWidth(), pTemplate->GetHeight());
		NewItems[nNewCount].nIdx = nIdx;
		NewItems[nNewCount].Place = nBag ? pos_equipment2 : pos_equiproom;
		NewItems[nNewCount++].Pos = Pos;
		nRemainingItems -= nStack;
	}
	if (nRemainingItems)
	{
		for (int i = 0; i < nNewCount; i++)
			ItemSet.Remove(NewItems[i].nIdx);
		return FALSE;
	}

	// 核心线程在预留完成后一次提交，不再执行可能失败的寻位或分配操作。
	for (int i = 0; i < nCurrencyCount; i++)
	{
		int nIdx = Currency[i].nIdx;
		if (Currency[i].nCount)
		{
			Item[nIdx].SetStackCount(Currency[i].nCount);
			SyncItemCount(nIdx);
		}
		else
		{
			Remove(nIdx);
			ItemSet.Remove(nIdx);
		}
	}
	memcpy(m_Room[room_equipment].m_pArray, PlannedRoom[0].m_pArray,
		EQUIPMENT_ROOM_WIDTH * EQUIPMENT_ROOM_HEIGHT * sizeof(int));
	memcpy(m_Room[room_equipment2].m_pArray, PlannedRoom[1].m_pArray, 5 * 7 * sizeof(int));
	for (int i = 0; i < nTargetCount; i++)
	{
		Item[Targets[i].nIdx].SetStackCount(Targets[i].nCount);
		SyncItem(Targets[i].nIdx, TRUE);
	}
	for (int i = 0; i < nNewCount; i++)
	{
		int nList = m_FreeIdx.GetNext(0);
		_ASSERT(nList);
		m_Items[nList].nIdx = NewItems[i].nIdx;
		m_Items[nList].nPlace = NewItems[i].Place;
		m_Items[nList].nX = NewItems[i].Pos.x;
		m_Items[nList].nY = NewItems[i].Pos.y;
		m_FreeIdx.Remove(nList);
		m_UseIdx.Insert(nList);
		SyncItem(NewItems[i].nIdx);
	}
	return TRUE;
}

BOOL KItemList::SplitItem(ItemPos* pSource, DWORD dwCount)
{
	if (!pSource || m_Hand || !dwCount || Player[m_PlayerIdx].CheckTrading())
		return FALSE;
	int nRoom = InventoryRoomFromPlace(pSource->nPlace);
	if (nRoom < 0 || !Player[m_PlayerIdx].IsInventoryPosition(pSource->nPlace, pSource->nX, pSource->nY, 1, 1) ||
		(StoreBoxPageFromPlace(pSource->nPlace) >= 0 && !Player[m_PlayerIdx].CanUseStoreBox()))
		return FALSE;
	int nSource = m_Room[nRoom].FindItem(pSource->nX, pSource->nY);
	int nList = nSource > 0 ? FindSame(nSource) : 0;
	if (!nList || m_Items[nList].nPlace != pSource->nPlace ||
		m_Items[nList].nX != pSource->nX || m_Items[nList].nY != pSource->nY)
		return FALSE;
	int nCount = Item[nSource].GetStackCount();
	if (Item[nSource].GetMaxStackCount() <= 1 || dwCount > (DWORD)nCount)
		return FALSE;

	if (dwCount == (DWORD)nCount)
	{
		ExchangeItem(pSource, pSource);
		return m_Hand == nSource;
	}
	if (!FindFree())
		return FALSE;

	// Copy the instance, preserving its resource version and attributes; Add assigns a new ID.
	int nSplit = ItemSet.Add(&Item[nSource]);
	if (!nSplit)
		return FALSE;
	Item[nSplit].SetStackCount((int)dwCount);
	Item[nSource].SetStackCount(nCount - (int)dwCount);
	if (!Add(nSplit, pos_hand, 0, 0))
	{
		Item[nSource].SetStackCount(nCount);
		ItemSet.Remove(nSplit);
		return FALSE;
	}

	// 75 creates the separate mouse stack; AD refreshes the quantity remaining in the source cell.
	SyncItemCount(nSource);
	SyncItemCount(nSplit);
	return TRUE;
}

BOOL KItemList::SellPickupItem(int nIdx, int nMoney)
{
	if (nIdx <= 0 || nIdx >= MAX_ITEM || !Item[nIdx].GetID() ||
		FindSame(nIdx) || nMoney <= 0 ||
		(__int64)GetEquipmentMoney() + nMoney > 0x7FFFFFFF)
		return FALSE;
	int nFree = FindFree();
	if (!nFree)
		return FALSE;

	int BuyBackItems[MAX_SHOP_BUYBACK_ITEM];
	int nCount = GetBuyBackItems(BuyBackItems);
	int nStored = 0;
	for (int nList = m_UseIdx.GetNext(0); nList; nList = m_UseIdx.GetNext(nList))
	{
		if (m_Items[nList].nPlace == pos_buyback)
			nStored++;
	}
	if (nStored != nCount)
		return FALSE;
	for (int i = 0; i < nCount; i++)
	{
		int nList = FindSame(BuyBackItems[i]);
		if (!nList || !Item[BuyBackItems[i]].GetID() ||
			m_Items[nList].nX != i % 2 || m_Items[nList].nY != i / 2)
			return FALSE;
	}

	// 所有容量、位置和金额校验均在修改前完成。之后只移动已确认的回购格。
	if (!m_Room[room_equipment].AddMoney(nMoney))
		return FALSE;
	// 正式服先用位置19同步新拾取装备，再以EF转入回购栏；不占背包格。
	SyncItemData(nIdx, 19, 2, 0);
	if (nCount == MAX_SHOP_BUYBACK_ITEM)
	{
		int nOldest = BuyBackItems[0];
		Remove(nOldest);
		ItemSet.Remove(nOldest);
		for (int i = 1; i < nCount; i++)
		{
			int nList = FindSame(BuyBackItems[i]);
			m_Items[nList].nX = (i - 1) % 2;
			m_Items[nList].nY = (i - 1) / 2;
			SyncItemPosition(BuyBackItems[i]);
		}
		nCount--;
	}
	m_Items[nFree].nIdx = nIdx;
	m_Items[nFree].nPlace = pos_buyback;
	m_Items[nFree].nX = nCount % 2;
	m_Items[nFree].nY = nCount / 2;
	m_FreeIdx.Remove(nFree);
	m_UseIdx.Insert(nFree);
	SyncItemPosition(nIdx);
	return TRUE;
}

BOOL KItemList::AddPickupItem(int nIdx, int nX, int nY, int nPlace)
{
	if (!IsBagItemPlace(nPlace)) return FALSE;
	if (nIdx <= 0 || nIdx >= MAX_ITEM || !Item[nIdx].GetID() || FindSame(nIdx))
		return FALSE;

	int nCount = Item[nIdx].GetStackCount();
	int nRemaining = nCount;
	int nList = m_UseIdx.GetNext(0);
	while (nList && nRemaining > 0)
	{
		int nTarget = m_Items[nList].nIdx;
		if (IsBagItemPlace(m_Items[nList].nPlace) &&
			Player[m_PlayerIdx].IsInventoryPosition(m_Items[nList].nPlace, m_Items[nList].nX, m_Items[nList].nY,
				Item[nTarget].GetWidth(), Item[nTarget].GetHeight()) &&
			Item[nTarget].CanStackWith(Item[nIdx]))
		{
			int nFree = Item[nTarget].GetMaxStackCount() - Item[nTarget].GetStackCount();
			if (nFree > nRemaining)
				nFree = nRemaining;
			nRemaining -= nFree;
		}
		nList = m_UseIdx.GetNext(nList);
	}

	// 先确认余量能完整入包；失败时不改数量，地面物品保持原状。
	if (nRemaining > 0)
	{
		if (!FindFree())
			return FALSE;
		if (!Player[m_PlayerIdx].IsInventoryPosition(nPlace, nX, nY, Item[nIdx].GetWidth(), Item[nIdx].GetHeight()) ||
			!m_Room[InventoryRoomFromPlace(nPlace)].CheckRoom(nX, nY, Item[nIdx].GetWidth(), Item[nIdx].GetHeight()))
		{
			if (!CheckCanPlaceInEquipment(Item[nIdx].GetWidth(), Item[nIdx].GetHeight(), &nX, &nY, &nPlace))
				return FALSE;
		}
		Item[nIdx].SetStackCount(nRemaining);
		if (!Add(nIdx, nPlace, nX, nY))
		{
			Item[nIdx].SetStackCount(nCount);
			return FALSE;
		}
	}

	int nToStack = nCount - nRemaining;
	nList = m_UseIdx.GetNext(0);
	while (nList && nToStack > 0)
	{
		int nTarget = m_Items[nList].nIdx;
		if (nTarget != nIdx && IsBagItemPlace(m_Items[nList].nPlace) &&
			Player[m_PlayerIdx].IsInventoryPosition(m_Items[nList].nPlace, m_Items[nList].nX, m_Items[nList].nY,
				Item[nTarget].GetWidth(), Item[nTarget].GetHeight()) &&
			Item[nTarget].CanStackWith(Item[nIdx]))
		{
			int nFree = Item[nTarget].GetMaxStackCount() - Item[nTarget].GetStackCount();
			if (nFree > nToStack)
				nFree = nToStack;
			if (nFree > 0)
			{
				Item[nTarget].SetStackCount(Item[nTarget].GetStackCount() + nFree);
				// 与手动合并一致，完整刷新目标格，避免客户端仍绘制旧数量。
				SyncItem(nTarget, TRUE);
				nToStack -= nFree;
			}
		}
		nList = m_UseIdx.GetNext(nList);
	}
	if (!nRemaining)
		ItemSet.Remove(nIdx);
	return TRUE;
}
#endif

int KItemList::Add(int nIdx, int nPlace, int nX, int nY, BOOL bRestoreOriginal)
{
	if (nIdx <= 0)
		return 0;

	if (Item[nIdx].GetID() == 0)
		return 0;

	int i = FindFree();
	if (!i)
		return 0;

#ifdef _SERVER
	// 旧角色可能保存了原6x10房间的额外行。仅数据库读取和事务原样恢复可以
	// 保留这些坐标；普通请求、发奖和移动仍受当前5x7/6x8及购买权限校验。
	BOOL bLegacyRestore = bRestoreOriginal && (nPlace == pos_equiproom || nPlace == pos_repositoryroom);
	if (InventoryRoomFromPlace(nPlace) >= 0 && !bLegacyRestore &&
		!Player[m_PlayerIdx].IsInventoryPosition(nPlace, nX, nY, Item[nIdx].GetWidth(), Item[nIdx].GetHeight()))
		return 0;
	// 后续原房间PlaceItem仍检查6x10边界、尺寸和重叠，兼容不接受损坏坐标。
#endif
	switch(nPlace)
	{
	case pos_hand:
		if (m_Hand)
			return 0;
		m_Items[i].nPlace = pos_hand;
		m_Items[i].nX = 0;
		m_Items[i].nY = 0;
		m_Hand = nIdx;
		break;
	case pos_equip:
		if (nX < 0 || nX >= itempart_num)
			return 0;
#ifdef _SERVER
		if (EquipmentPartToClientSlot(nX) < 0 || !Fit(nIdx, nX))
			return 0;
#endif
		if (m_EquipItem[nX])
			return 0;
//	有可能是条件不够，被其他装备凑上的。是否能装备应该放到Equip时检查
//		if (!CanEquip(nIdx, nX))
//			return 0;
		m_Items[i].nPlace = pos_equip;
		m_Items[i].nX = nX;
		m_Items[i].nY = 0;
		break;
#ifdef _SERVER
	case pos_buyback:
		if (nX < 0 || nX >= 2 || nY < 0 || nY >= MAX_SHOP_BUYBACK_ITEM / 2)
			return 0;
		for (int nList = m_UseIdx.GetNext(0); nList; nList = m_UseIdx.GetNext(nList))
		{
			if (m_Items[nList].nPlace == pos_buyback &&
				m_Items[nList].nX == nX && m_Items[nList].nY == nY)
				return 0;
		}
		m_Items[i].nPlace = pos_buyback;
		m_Items[i].nX = nX;
		m_Items[i].nY = nY;
		break;
#endif
	case pos_equiproom:
		if (!m_Room[room_equipment].PlaceItem(nX, nY, nIdx, Item[nIdx].GetWidth(), Item[nIdx].GetHeight()))
			return 0;
		m_Items[i].nPlace = pos_equiproom;
		m_Items[i].nX = nX;
		m_Items[i].nY = nY;
		break;
#ifndef _SERVER
	case pos_trade1:
		if ( !Player[CLIENT_PLAYER_INDEX].CheckTrading() )
			return 0;
		if (!m_Room[room_trade1].PlaceItem(nX, nY, nIdx, Item[nIdx].GetWidth(), Item[nIdx].GetHeight()))
			return 0;
		m_Items[i].nPlace = pos_trade1;
		m_Items[i].nX = nX;
		m_Items[i].nY = nY;
		break;
#endif
	case pos_repositoryroom:
		if (!m_Room[room_repository].PlaceItem(nX, nY, nIdx, Item[nIdx].GetWidth(), Item[nIdx].GetHeight()))
			return 0;
		m_Items[i].nPlace = pos_repositoryroom;
		m_Items[i].nX = nX;
		m_Items[i].nY = nY;		
		break;
	case pos_immediacy:
		if (!m_Room[room_immediacy].PlaceItem(nX, nY, nIdx, Item[nIdx].GetWidth(), Item[nIdx].GetHeight()))
			return 0;
		m_Items[i].nPlace = pos_immediacy;
		m_Items[i].nX = nX;
		m_Items[i].nY = nY;		
		break;		
	default:
#ifdef _SERVER
		{
			int nRoom = InventoryRoomFromPlace(nPlace);
			if (nRoom < 0 || !m_Room[nRoom].PlaceItem(nX, nY, nIdx, Item[nIdx].GetWidth(), Item[nIdx].GetHeight()))
				return 0;
			m_Items[i].nPlace = nPlace;
			m_Items[i].nX = nX;
			m_Items[i].nY = nY;
			break;
		}
#else
		return 0;
#endif
	}

	m_Items[i].nIdx = nIdx;
	m_FreeIdx.Remove(i);
	m_UseIdx.Insert(i);

	if (m_Items[i].nPlace == pos_equip)
	{
		Equip(m_Items[i].nIdx, nX);
	}
#ifdef _SERVER
	SyncItem(nIdx);
	if (m_Items[i].nPlace == pos_equip && nX == itempart_instrument && Player[m_PlayerIdx].m_nIndex > 0)
		Npc[Player[m_PlayerIdx].m_nIndex].m_SkillList.RefreshInstrumentActiveSkill(TRUE);
#endif

#ifndef _SERVER
	KUiObjAtContRegion	pInfo;

	int PartConvert[itempart_num] = 
	{
		UIEP_HEAD,
		UIEP_BODY,
		UIEP_WAIST,
		UIEP_HAND,
		UIEP_FOOT,
		UIEP_FINESSE,
		UIEP_NECK,
		UIEP_FINGER1,
		UIEP_FINGER2,
		UIEP_WAIST_DECOR,
		UIEP_HORSE,
	};

	pInfo.Obj.uGenre = CGOG_ITEM;	//源装备
	pInfo.Obj.uId = nIdx;
	pInfo.Region.Width = Item[nIdx].GetWidth();
	pInfo.Region.Height = Item[nIdx].GetHeight();

	switch(nPlace)
	{
	case pos_immediacy:
		pInfo.Region.h = nX;
		pInfo.Region.v = nY;
		pInfo.eContainer = UOC_IMMEDIA_ITEM;
		break;
	case pos_hand:
		pInfo.eContainer = UOC_IN_HAND;
		break;
	case pos_equip:
		pInfo.Region.h = 0;
		pInfo.Region.v = PartConvert[nX];
		pInfo.eContainer = UOC_EQUIPTMENT;
		break;
	case pos_equiproom:
		pInfo.Region.h = nX;
		pInfo.Region.v = nY;
		pInfo.eContainer = UOC_ITEM_TAKE_WITH;
		break;
	case pos_repositoryroom:
		pInfo.Region.h = nX;
		pInfo.Region.v = nY;
		pInfo.eContainer = UOC_STORE_BOX;
		break;
	case pos_trade1:
		pInfo.Region.h = nX;
		pInfo.Region.v = nY;
		break;
	}
	if (nPlace != pos_trade1)
		CoreDataChanged(GDCNI_OBJECT_CHANGED, (DWORD)&pInfo, 1);
	else
	{
		CoreDataChanged(GDCNI_TRADE_DESIRE_ITEM, (DWORD)&pInfo, 1);
	}

#ifdef _DEBUG
	int nLoopIdx = 0;
	nLoopIdx = m_UseIdx.GetNext(nLoopIdx);
	g_DebugLog("[ITEM]Item Begin");
	while(nLoopIdx)
	{
		g_DebugLog("[ITEM]ItemListIdx:%d, Item:%d, ItemId:%d", nLoopIdx, m_Items[nLoopIdx].nIdx, Item[m_Items[nLoopIdx].nIdx].GetID());
		nLoopIdx = m_UseIdx.GetNext(nLoopIdx);
	}
#endif
#endif
	return i;
}

/*!*****************************************************************************
// Function		: KItemList::Remove
// Purpose		: 玩家失去一个装备
// Return		: int 
// Argumant		: int nGameIdx为游戏世界中道具数组的编号
// Comments		:
// Author		: Spe
*****************************************************************************/
BOOL KItemList::Remove(int nGameIdx)
{
	if (!nGameIdx)
		return FALSE;

	int nIdx = FindSame(nGameIdx);

	if (!nIdx)
		return FALSE;

#ifdef _SERVER
	ITEM_REMOVE_SYNC	sRemove;
	sRemove.ProtocolType = s2c_removeitem;
	sRemove.m_ID = Item[nGameIdx].m_dwID;
	BOOL bWasEquippedInstrument = (m_Items[nIdx].nPlace == pos_equip && m_Items[nIdx].nX == itempart_instrument);
#endif

	switch(m_Items[nIdx].nPlace)
	{
#ifdef _SERVER
	case pos_buyback:
		break;
#endif
	case pos_hand:
		m_Hand = 0;
		break;
	case pos_equip:
		UnEquip(m_Items[nIdx].nIdx);
		break;
	case pos_immediacy:
		m_Room[room_immediacy].PickUpItem(
			nGameIdx,
			m_Items[nIdx].nX,
			m_Items[nIdx].nY,
			Item[m_Items[nIdx].nIdx].GetWidth(),
			Item[m_Items[nIdx].nIdx].GetHeight());
		break;
	case pos_equiproom:
		m_Room[room_equipment].PickUpItem(
			nGameIdx,
			m_Items[nIdx].nX,
			m_Items[nIdx].nY,
			Item[m_Items[nIdx].nIdx].GetWidth(),
			Item[m_Items[nIdx].nIdx].GetHeight());
		break;
	case pos_repositoryroom:
		m_Room[room_repository].PickUpItem(
			nGameIdx,
			m_Items[nIdx].nX,
			m_Items[nIdx].nY,
			Item[m_Items[nIdx].nIdx].GetWidth(),
			Item[m_Items[nIdx].nIdx].GetHeight());
		break;
	case pos_traderoom:
		m_Room[room_trade].PickUpItem(
			nGameIdx,
			m_Items[nIdx].nX,
			m_Items[nIdx].nY,
			Item[m_Items[nIdx].nIdx].GetWidth(),
			Item[m_Items[nIdx].nIdx].GetHeight());
		break;
#ifndef _SERVER
	case pos_trade1:
		if ( !Player[CLIENT_PLAYER_INDEX].CheckTrading() )
		{
			_ASSERT(0);
		}
		m_Room[room_trade1].PickUpItem(
			nGameIdx,
			m_Items[nIdx].nX,
			m_Items[nIdx].nY,
			Item[m_Items[nIdx].nIdx].GetWidth(),
			Item[m_Items[nIdx].nIdx].GetHeight());
		break;
#endif
	default:
#ifdef _SERVER
		{
			int nRoom = InventoryRoomFromPlace(m_Items[nIdx].nPlace);
			if (nRoom < 0) return FALSE;
			m_Room[nRoom].PickUpItem(nGameIdx, m_Items[nIdx].nX, m_Items[nIdx].nY,
				Item[nGameIdx].GetWidth(), Item[nGameIdx].GetHeight());
			break;
		}
#else
		return FALSE;
#endif
	}
#ifndef _SERVER
	// 客户端从玩家身上去除装备就应该从装备表中去除掉。
	ItemSet.Remove(m_Items[nIdx].nIdx);

	// 界面处理
	KUiObjAtContRegion pInfo;

	int PartConvert[itempart_num] = 
	{
		UIEP_HEAD,
		UIEP_BODY,
		UIEP_WAIST,
		UIEP_HAND,
		UIEP_FOOT,
		UIEP_FINESSE,
		UIEP_NECK,
		UIEP_FINGER1,
		UIEP_FINGER2,
		UIEP_WAIST_DECOR,
		UIEP_HORSE,
	};

	pInfo.Obj.uGenre = CGOG_ITEM;
	pInfo.Obj.uId = m_Items[nIdx].nIdx;
	pInfo.Region.Width = Item[m_Items[nIdx].nIdx].GetWidth();
	pInfo.Region.Height = Item[m_Items[nIdx].nIdx].GetHeight();

	switch(m_Items[nIdx].nPlace)
	{
	case pos_hand:
		pInfo.Obj.uGenre = CGOG_NOTHING;
		pInfo.Region.h = 0;
		pInfo.Region.v = 0;
		pInfo.eContainer = UOC_IN_HAND;
		break;
	case pos_equiproom:
		pInfo.Region.h = m_Items[nIdx].nX;
		pInfo.Region.v = m_Items[nIdx].nY;
		pInfo.eContainer = UOC_ITEM_TAKE_WITH;
		break;
	case pos_repositoryroom:
		pInfo.Region.h = m_Items[nIdx].nX;
		pInfo.Region.v = m_Items[nIdx].nY;
		pInfo.eContainer = UOC_STORE_BOX;
		break;
	case pos_immediacy:
		pInfo.Region.h = m_Items[nIdx].nX;
		pInfo.Region.v = m_Items[nIdx].nY;
		pInfo.eContainer = UOC_IMMEDIA_ITEM;
		break;
	case pos_equip:
		pInfo.Region.h = 0;
		pInfo.Region.v = PartConvert[m_Items[nIdx].nX];
		pInfo.eContainer = UOC_EQUIPTMENT;
		break;
	case pos_trade1:
		pInfo.Region.h = m_Items[nIdx].nX;
		pInfo.Region.v = m_Items[nIdx].nY;
		break;
	}
	if (m_Items[nIdx].nPlace != pos_trade1)
	{
		CoreDataChanged(GDCNI_OBJECT_CHANGED, (DWORD)&pInfo, 0);
	}
	else
	{
		CoreDataChanged(GDCNI_TRADE_DESIRE_ITEM, (DWORD)&pInfo, 0);
	}
#endif
	m_Items[nIdx].nIdx = 0;
	m_Items[nIdx].nPlace = 0;
	m_Items[nIdx].nX = 0;
	m_Items[nIdx].nY = 0;
	m_FreeIdx.Insert(nIdx);
	m_UseIdx.Remove(nIdx);

#ifdef _SERVER
	g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, (BYTE*)&sRemove, sizeof(ITEM_REMOVE_SYNC));
	if (bWasEquippedInstrument && Player[m_PlayerIdx].m_nIndex > 0)
		Npc[Player[m_PlayerIdx].m_nIndex].m_SkillList.RefreshInstrumentActiveSkill(TRUE);
#endif
	return TRUE;
}

/*!*****************************************************************************
// Function		: KItemList::FindFree
// Purpose		: 查找可用空索引
// Return		: int 
// Comments		:
// Author		: Spe
*****************************************************************************/
int KItemList::FindFree()
{
	return m_FreeIdx.GetNext(0);
}

/*!*****************************************************************************
// Function		: KItemList::FindSame
// Purpose		: 
// Return		: int 
// Argumant		: int nGameIdx
// Comments		:
// Author		: Spe
*****************************************************************************/
int KItemList::FindSame(int nGameIdx)
{
	int nIdx = 0;
	while(1)
	{
		nIdx = m_UseIdx.GetNext(nIdx);
		if (!nIdx)
			break;

		if (m_Items[nIdx].nIdx == nGameIdx)
			return nIdx;
	}
	return 0;
}
/*!*****************************************************************************
// Function		: KItemList::Init
// Purpose		: 初始化玩家装备列表
// Return		: BOOL
// Comments		:
// Author		: Spe
*****************************************************************************/
BOOL KItemList::Init(int nPlayerIdx)
{
	m_PlayerIdx = nPlayerIdx;
	m_Hand = 0;
	m_nBackHand = 0;
	// TODO: Maybe we can read size from ini file.
//	int nWidth = 6;
//	int nHeight = 10;
//	m_Room[room_equipment].Init(nWidth, nHeight);
//	m_Room[room_repository].Init(nWidth, nHeight);
//	m_Room[room_trade].Init(nWidth, nHeight);
//	m_Room[room_tradeback].Init(nWidth, nHeight);
	m_Room[room_equipment].Init(EQUIPMENT_ROOM_WIDTH, EQUIPMENT_ROOM_HEIGHT);
	m_Room[room_repository].Init(REPOSITORY_ROOM_WIDTH, REPOSITORY_ROOM_HEIGHT);
	for (int nRoom = room_storepage2; nRoom <= room_storepage7; nRoom++)
		m_Room[nRoom].Init(6, 8);
	m_Room[room_equipment2].Init(5, 7);
	m_Room[room_trade].Init(TRADE_ROOM_WIDTH, TRADE_ROOM_HEIGHT);
	m_Room[room_tradeback].Init(EQUIPMENT_ROOM_WIDTH, EQUIPMENT_ROOM_HEIGHT);
	m_Room[room_immediacy].Init(IMMEDIACY_ROOM_WIDTH, IMMEDIACY_ROOM_HEIGHT);
#ifndef _SERVER
	m_Room[room_trade1].Init(TRADE_ROOM_WIDTH, TRADE_ROOM_HEIGHT);		// 这个的大小必须与 room_trade 的大小一样
#endif
	ZeroMemory(m_EquipItem, sizeof(m_EquipItem));				// 玩家装备的道具（对应游戏世界中道具数组的索引）
	ZeroMemory(m_Items, sizeof(m_Items));						// 玩家拥有的所有道具（包括装备着的和箱子里放的，对应游戏世界中道具数组的索引）
	m_nListCurIdx = 0;											// 用于 GetFirstItem 和 GetNextItem
	
	m_FreeIdx.Init(MAX_PLAYER_ITEM);
	m_UseIdx.Init(MAX_PLAYER_ITEM);

	for (int i = MAX_PLAYER_ITEM - 1; i > 0 ; i--)
	{
		m_FreeIdx.Insert(i);
	}
	return TRUE;
}

/*!*****************************************************************************
// Function		: KItemList::CanEquip
// Purpose		: 
// Return		: BOOL 
// Argumant		: int nIdx
// Argumant		: int nPlace
// Comments		:
// Author		: Spe
*****************************************************************************/
BOOL KItemList::CanEquip(int nIdx, int nPlace)
{
	if (m_PlayerIdx <= 0 || nIdx <= 0 || nIdx >= MAX_ITEM || Item[nIdx].GetGenre() != item_equip)
		return FALSE;

	int nNpcIdx = Player[m_PlayerIdx].m_nIndex;

	KMagicAttrib* pData = NULL;

	if (nPlace != -1 && !Fit(nIdx, nPlace))
	{
		return FALSE;
	}

	int nCount = 0;
	do
	{
		pData = (KMagicAttrib*)Item[nIdx].GetRequirement(nCount);
		if (pData && !EnoughAttrib(pData))
			return FALSE;
		nCount++;
	} while (pData != NULL);
	return TRUE;
}

BOOL KItemList::CanEquip(KItem* pItem, int nPlace /* = -1 */)
{
	if (m_PlayerIdx <= 0 || !pItem)
		return FALSE;

	int nNpcIdx = Player[m_PlayerIdx].m_nIndex;

	KMagicAttrib* pData = NULL;

	if (nPlace != -1 && !Fit(pItem, nPlace))
	{
		return FALSE;
	}

	int nCount = 0;
	do
	{
		pData = (KMagicAttrib*)pItem->GetRequirement(nCount);
		if (pData && !EnoughAttrib(pData))
			return FALSE;
		nCount++;
	} while (pData != NULL);
	return TRUE;
}

BOOL KItemList::EnoughAttrib(void* pAttrib)
{
	KMagicAttrib*	pData = (KMagicAttrib *)pAttrib;
	_ASSERT(pData);
	switch(pData->nAttribType)
	{
	case magic_requirestr:
		if (Player[m_PlayerIdx].m_nCurStrength < pData->nValue[0])
		{
			return FALSE;
		}
		break;
	case magic_requiredex:
		if (Player[m_PlayerIdx].m_nCurDexterity < pData->nValue[0])
		{
			return FALSE;
		}
		break;
	case magic_requirevit:
		if (Player[m_PlayerIdx].m_nCurVitality < pData->nValue[0])
		{
			return FALSE;
		}
		break;
	case magic_requireeng:
		if (Player[m_PlayerIdx].m_nCurEngergy < pData->nValue[0])
		{
			return FALSE;
		}
		break;
	case magic_requirelevel:
		if (Npc[Player[m_PlayerIdx].m_nIndex].m_Level <
			max(1, pData->nValue[0] - max(0, Npc[Player[m_PlayerIdx].m_nIndex].m_CurrentAdditionalAttrib[304])))
		{
			return FALSE;
		}
		break;
	case 305: // Current equipment templates store the raw requirelevel_newbirth ID.
	case CURRENT_MAGIC_ATTRIB_TAG + 305:
		if (Player[m_PlayerIdx].m_nRebirthCount <= 0 ||
			Npc[Player[m_PlayerIdx].m_nIndex].m_Level < pData->nValue[0])
			return FALSE;
		break;
	case magic_requiremenpai:
		// 当前封神资源的37表示职业（甲士0、道士1、异人2），不是旧剑侠门派。
		if (Npc[Player[m_PlayerIdx].m_nIndex].m_Series != pData->nValue[0])
		{
			return FALSE;
		}
		break;
	case magic_requireseries:
		if (Npc[Player[m_PlayerIdx].m_nIndex].m_Series != pData->nValue[0])
		{
			return FALSE;
		}
		break;
	case magic_requiresex:
		if (Npc[Player[m_PlayerIdx].m_nIndex].m_nSex != pData->nValue[0])
		{
			return FALSE;
		}
		break;
	default:
		break;
	}
	return TRUE;
}
/*!*****************************************************************************
// Function		: KItemList::Equip
// Purpose		: 
// Return		: BOOL
// Argumant		: int nIdx，游戏世界中的道具数组编号，要求一定是装备类道具
// Argumant		: int nPlace，身上装备的位置，-1自动找位置
// Comments		:
// Author		: Spe
*****************************************************************************/
BOOL KItemList::Equip(int nIdx, int nPlace /* = -1 */)
{
	int nNpcIdx = Player[m_PlayerIdx].m_nIndex;

	if (m_PlayerIdx <= 0 || nIdx <= 0 || nNpcIdx <= 0 || item_equip != Item[nIdx].GetGenre())
		return FALSE;

	int nItemListIdx = FindSame(nIdx);
	if (!nItemListIdx)
	{
		_ASSERT(0);
		return FALSE;
	}

	int nEquipPlace = nPlace;
	if (-1 == nEquipPlace)
	{
		nEquipPlace = GetEquipPlace(Item[nIdx].GetDetailType());
	}
	if (nEquipPlace < 0 || nEquipPlace >= itempart_num ||
		!Fit(nIdx, nEquipPlace) || m_EquipItem[nEquipPlace])
	{
		return FALSE;
	}
	// 换装
	switch(nEquipPlace)
	{
	case itempart_head:
		Npc[nNpcIdx].m_HelmType = g_ItemChangeRes.GetHelmRes(Item[nIdx].GetParticular(), Item[nIdx].GetLevel(), Item[nIdx].m_GeneratorParam.nVersion);
		break;
	case itempart_body:
		Npc[nNpcIdx].m_ArmorType = g_ItemChangeRes.GetArmorRes(Item[nIdx].GetParticular(), Item[nIdx].GetLevel(), Item[nIdx].m_GeneratorParam.nVersion);
		break;
	case itempart_weapon:
		Npc[nNpcIdx].m_WeaponType = g_ItemChangeRes.GetWeaponRes(Item[nIdx].GetDetailType(), Item[nIdx].GetParticular(), Item[nIdx].GetLevel(), Item[nIdx].m_GeneratorParam.nVersion);
		break;
	case itempart_pendant:
		Npc[nNpcIdx].m_ShoulderType = g_ItemChangeRes.GetPendantRes(Item[nIdx].GetParticular(), Item[nIdx].GetLevel(), Item[nIdx].m_GeneratorParam.nVersion);
		break;
	case itempart_horse:
		Npc[nNpcIdx].m_HorseType = g_ItemChangeRes.GetHorseRes(Item[nIdx].GetParticular(), Item[nIdx].GetLevel(), Item[nIdx].m_GeneratorParam.nVersion);
		if (Npc[nNpcIdx].m_HorseType >= 0)
		{
			Npc[nNpcIdx].m_bRideHorse = TRUE;
		}
		else
		{
			Npc[nNpcIdx].m_bRideHorse = FALSE;
		}
		break;
	default:
		break;
	}
	// 更新装备自身坐标
	m_EquipItem[nEquipPlace] = nIdx;
	m_Items[nItemListIdx].nPlace = pos_equip;
	m_Items[nItemListIdx].nX = nEquipPlace;
	m_Items[nItemListIdx].nY = 0;

#ifndef _SERVER
	int nActive = GetEquipEnhance(nEquipPlace);
	if (Item[nIdx].GetDurability() != 0)
	{
		Item[nIdx].ApplyMagicAttribToNPC(&Npc[nNpcIdx], nActive);
		InfectionNextEquip(nEquipPlace, TRUE);
	}

	if (itempart_weapon == nEquipPlace)
	{
#ifndef _SERVER
		Player[CLIENT_PLAYER_INDEX].UpdateWeaponSkill();
#endif
		Player[m_PlayerIdx].SetNpcDamageAttrib();
	}
#endif
#ifdef _SERVER
	Player[m_PlayerIdx].UpdataCurData();
	Player[m_PlayerIdx].SetNpcDamageAttrib();
	Player[m_PlayerIdx].SyncEquipmentAttributes();
	if (nEquipPlace == itempart_instrument)
		Npc[nNpcIdx].m_SkillList.RefreshInstrumentActiveSkill(FALSE);
#endif
	return TRUE;
}

/*!*****************************************************************************
// Function		: KItemList::InfectionNextEquip
// Purpose		: 装备影响其他装备
// Return		: void 
// Argumant		: int nEquipPlace
// Argumant		: BOOL bEquipUp 是装上（TRUE）还是卸下（FALSE）
// Comments		:
// Author		: Spe
*****************************************************************************/
void KItemList::InfectionNextEquip(int nEquipPlace, BOOL bEquip/* = FALSE */)
{
	if (m_PlayerIdx <= 0 || nEquipPlace < 0 || nEquipPlace >= itempart_num)
		return;

	int nNpcIdx = Player[m_PlayerIdx].m_nIndex;

	for (int i = 0; i < MAX_ITEM_ACTIVE; i++)
	{
		int nInfectionEquip = ms_ActiveEquip[nEquipPlace][i];
		if (nInfectionEquip < 0 || nInfectionEquip >= itempart_num ||
			!m_EquipItem[nInfectionEquip] || Item[m_EquipItem[nInfectionEquip]].GetDurability() == 0)
			continue;
		if (g_IsAccrue(Item[m_EquipItem[nEquipPlace]].GetSeries(),
			Item[m_EquipItem[nInfectionEquip]].GetSeries()))
		{
			int nActive = GetEquipEnhance(nInfectionEquip);
			_ASSERT(nActive > 0);
			if (bEquip)
				Item[m_EquipItem[nInfectionEquip]].ApplyHiddenMagicAttribToNPC(&Npc[nNpcIdx], nActive);
			else
				Item[m_EquipItem[nInfectionEquip]].RemoveHiddenMagicAttribFromNPC(&Npc[nNpcIdx], nActive);
		}
	}
}
/*!*****************************************************************************
// Function		: KItemList::UnEquip
// Purpose		: 移除装备
// Return		: BOOL 
// Argumant		: int nIdx 游戏世界中的道具数组索引
// Comments		: 
// Author		: Spe
*****************************************************************************/
BOOL KItemList::UnEquip(int nIdx, int nPos/* = -1*/)
{
	int i = 0;
	if (m_PlayerIdx <= 0)
		return FALSE;

	int nNpcIdx = Player[m_PlayerIdx].m_nIndex;
	if (nIdx <= 0)
		return FALSE;

	if (nPos <= 0)
	{
		for (i = 0; i < itempart_num; i++)
		{
			if (m_EquipItem[i] == nIdx)
			{
				break;
			}
		}
		// 没有发现身上有这个装备
		if (i == itempart_num)
			return FALSE;

	}
	else
	{
		if (nPos >= itempart_num || m_EquipItem[nPos] != nIdx)	// 东西不对
			return FALSE;
		i = nPos;
	}
#ifndef _SERVER
	// 移除该装备对NPC的属性调整
	int nActive = GetEquipEnhance(i);
	// 下马时坐骑属性已经移除，卸下物品不能再扣一次。
	if (Item[nIdx].GetDurability() != 0 && (i != itempart_horse || Npc[nNpcIdx].m_bRideHorse))
		Item[nIdx].RemoveMagicAttribFromNPC(&Npc[nNpcIdx], nActive);
	// 移除该装备可能对它激活的装备的影响。
	if (Item[nIdx].GetDurability() != 0)
		InfectionNextEquip(i, FALSE);
#endif
	// 这句话一定要放在上一句后，保证计算该装备激活的装备激活属性个数计算的正确性
	m_EquipItem[i] = 0;
	// 换装
	switch(i)
	{
	case itempart_head:
		Npc[nNpcIdx].m_HelmType = g_ItemChangeRes.GetHelmRes(0, 0);
		break;
	case itempart_body:
		Npc[nNpcIdx].m_ArmorType = g_ItemChangeRes.GetArmorRes(0, 0);
		break;
	case itempart_weapon:
		Npc[nNpcIdx].m_WeaponType = g_ItemChangeRes.GetWeaponRes(0, 0, 0);
		break;
	case itempart_pendant:
		Npc[nNpcIdx].m_ShoulderType = 0;
		break;
	case itempart_horse:
		Npc[nNpcIdx].m_HorseType = -1;
		Npc[nNpcIdx].m_bRideHorse = FALSE;
		break;
	default:
		break;
	}

	if (itempart_weapon == i)
	{
#ifndef _SERVER
		Player[CLIENT_PLAYER_INDEX].UpdateWeaponSkill();
#endif
		Player[m_PlayerIdx].SetNpcDamageAttrib();
	}	
#ifdef _SERVER
	Player[m_PlayerIdx].UpdataCurData();
	Player[m_PlayerIdx].SetNpcDamageAttrib();
	Player[m_PlayerIdx].SyncEquipmentAttributes();
	if (i == itempart_instrument)
		Npc[nNpcIdx].m_SkillList.RefreshInstrumentActiveSkill(FALSE);
#endif
	return TRUE;
}

int KItemList::GetEquipPlace(int nType)
{
	int nRet = -1;
	switch(nType)
	{
	case equip_meleeweapon:
	case equip_rangeweapon:
		nRet = itempart_weapon;
		break;
	case equip_armor:
		nRet = itempart_body;
		break;
	case equip_helm:
		nRet = itempart_head;
		break;
	case equip_boots:
		nRet = itempart_foot;
		break;
	case equip_ring:
		nRet = itempart_ring1;
		break;
	case equip_amulet:
		nRet = !m_EquipItem[itempart_amulet] ? itempart_amulet :
			(!m_EquipItem[itempart_amulet2] ? itempart_amulet2 : itempart_amulet);
		break;
	case equip_belt:
		nRet = itempart_belt;
		break;
	case equip_cuff:
		nRet = itempart_cuff;
		break;
	case equip_pendant:
		nRet = itempart_pendant;
		break;
	case equip_horse:
		nRet = itempart_horse;
		break;
	case equip_jadependant:
		nRet = itempart_jadependant;
		break;
	case equip_signet:
		nRet = itempart_signet;
		break;
	case equip_instrument:
		nRet = itempart_instrument;
		break;
	default:
		break;
	}
	return nRet;
}

/*!*****************************************************************************
// Function		: KItemList::Fit
// Purpose		: 
// Return		: BOOL 
// Argumant		: int nIdx
// Argumant		: int nPlace
// Comments		:
// Author		: Spe
*****************************************************************************/
BOOL KItemList::Fit(int nIdx, int nPlace)
{
	BOOL	bRet = FALSE;
	_ASSERT(Item[nIdx].GetGenre() == item_equip);
	switch(Item[nIdx].GetDetailType())
	{
	case equip_meleeweapon:
	case equip_rangeweapon:
		if (nPlace == itempart_weapon)
			bRet = TRUE;
		break;
	case equip_armor:
		if (nPlace == itempart_body)
			bRet = TRUE;
		break;
	case equip_belt:
		if (nPlace == itempart_belt)
			bRet = TRUE;
		break;
	case equip_boots:
		if (nPlace == itempart_foot)
			bRet = TRUE;
		break;
	case equip_cuff:
		if (nPlace == itempart_cuff)
			bRet = TRUE;
		break;
	case equip_ring:
		if (nPlace == itempart_ring1 || nPlace == itempart_ring2)
			bRet = TRUE;
		break;
	case equip_amulet:
		if (nPlace == itempart_amulet || nPlace == itempart_amulet2)
			bRet = TRUE;
		break;
	case equip_pendant:
		if (nPlace == itempart_pendant)
			bRet = TRUE;
		break;
	case equip_helm:
		if (nPlace == itempart_head)
			bRet = TRUE;
		break;
	case equip_horse:
		if (nPlace == itempart_horse)
			bRet = TRUE;
		break;
	case equip_jadependant:
		if (nPlace == itempart_jadependant)
			bRet = TRUE;
		break;
	case equip_signet:
		if (nPlace == itempart_signet)
			bRet = TRUE;
		break;
	case equip_instrument:
		if (nPlace == itempart_instrument)
			bRet = TRUE;
		break;
	}
	return bRet;
}

BOOL KItemList::Fit(KItem* pItem, int nPlace)
{
	BOOL	bRet = FALSE;
	_ASSERT(pItem->GetGenre() == item_equip);
	switch(pItem->GetDetailType())
	{
	case equip_meleeweapon:
	case equip_rangeweapon:
		if (nPlace == itempart_weapon)
			bRet = TRUE;
		break;
	case equip_armor:
		if (nPlace == itempart_body)
			bRet = TRUE;
		break;
	case equip_belt:
		if (nPlace == itempart_belt)
			bRet = TRUE;
		break;
	case equip_boots:
		if (nPlace == itempart_foot)
			bRet = TRUE;
		break;
	case equip_cuff:
		if (nPlace == itempart_cuff)
			bRet = TRUE;
		break;
	case equip_ring:
		if (nPlace == itempart_ring1 || nPlace == itempart_ring2)
			bRet = TRUE;
		break;
	case equip_amulet:
		if (nPlace == itempart_amulet || nPlace == itempart_amulet2)
			bRet = TRUE;
		break;
	case equip_pendant:
		if (nPlace == itempart_pendant)
			bRet = TRUE;
		break;
	case equip_helm:
		if (nPlace == itempart_head)
			bRet = TRUE;
		break;
	case equip_horse:
		if (nPlace == itempart_horse)
			bRet = TRUE;
		break;
	case equip_jadependant:
		if (nPlace == itempart_jadependant)
			bRet = TRUE;
		break;
	case equip_signet:
		if (nPlace == itempart_signet)
			bRet = TRUE;
		break;
	case equip_instrument:
		if (nPlace == itempart_instrument)
			bRet = TRUE;
		break;
	}
	return bRet;
}

int KItemList::GetEquipEnhance(int nPlace)
{
	if (m_PlayerIdx <= 0)
		return FALSE;

	int nNpcIdx = Player[m_PlayerIdx].m_nIndex;

	if (nPlace < 0 || nPlace >= itempart_num)
	{
		_ASSERT(0);
		return 0;
	}
	int nRet = 0;

	int nSeries = Item[m_EquipItem[nPlace]].GetSeries();
	if (g_IsAccrue(Npc[nNpcIdx].m_Series, nSeries))
		nRet ++;
	for (int i = 0; i < MAX_ITEM_ACTIVE; i++)
	{
		// 看看激活这个装备的装备中是否相生这个装备
		int nActivePart = ms_ActivedEquip[nPlace][i];
		if (nActivePart < 0 || nActivePart >= itempart_num)
			continue;
		int nActivedEquip = m_EquipItem[nActivePart];
		if (nActivedEquip && Item[nActivedEquip].GetDurability() != 0)
		{
			if (g_IsAccrue(Item[nActivedEquip].GetSeries(), nSeries))
				nRet++;
		}
	}
	return nRet;
}

BOOL KItemList::EatMecidine(int nIdx)
{
	if (m_PlayerIdx <= 0)
		return FALSE;

	if (nIdx <= 0 || nIdx >= MAX_ITEM || !FindSame(nIdx))
		return FALSE;
	if (Player[m_PlayerIdx].CheckTrading() ||
		Npc[Player[m_PlayerIdx].m_nIndex].m_CurrentLife <= 0)
		return FALSE;
	int nNpcIdx = Player[m_PlayerIdx].m_nIndex;
	int nGenre = Item[nIdx].GetGenre();

	_ASSERT(nGenre == item_medicine || nGenre == item_townportal);
	if (nGenre == item_medicine)
		Item[nIdx].ApplyMagicAttribToNPC(&Npc[nNpcIdx], 3);
	if (nGenre == item_townportal)
	{
		if (!Npc[Player[m_PlayerIdx].m_nIndex].m_FightMode)
		{
#ifndef _SERVER	// 客户端先看看是不是非战斗区，如果是的话就别发给Server了。
			// 系统消息
			KSystemMessage Msg;
			
			Msg.byConfirmType = SMCT_CLICK;
			Msg.byParamSize = 0;
			Msg.byPriority = 1;
			Msg.eType = SMT_PLAYER;
			strcpy(Msg.szMessage, "无法在这里使用土地符！");
			CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&Msg, NULL);
#endif
			return FALSE;
		}
#ifdef _SERVER
		Player[m_PlayerIdx].UseTownPortal();
#endif
	}
#ifdef _SERVER
	if (Item[nIdx].GetStackCount() > 1)
	{
		Item[nIdx].SetStackCount(Item[nIdx].GetStackCount() - 1);
		SyncItemCount(nIdx);
	}
	else
	{
		Remove(nIdx);
		ItemSet.Remove(nIdx);
	}
#endif
	if (Npc[Player[m_PlayerIdx].m_nIndex].m_Doing == do_sit)
	{
		Npc[Player[m_PlayerIdx].m_nIndex].SendCommand(do_stand);
	}
	return TRUE;
}

#ifndef _SERVER
int KItemList::UseItem(int nIdx)
{
	if (m_PlayerIdx <= 0)
		return FALSE;

	int nNpcIdx = Player[m_PlayerIdx].m_nIndex;

	if (0 == FindSame(nIdx))
	{
		return 0;
	}

	int		nRet = 0;
	switch(Item[nIdx].GetGenre())
	{
	case item_equip:
		break;
/*		if (Equip(nNpcIdx, nIdx))
			nRet = REQUEST_EQUIP_ITEM;*/
		break;
	case item_townportal:
	case item_medicine:
		if (EatMecidine(nIdx))
			nRet = REQUEST_EAT_MEDICINE;
		break;
	default:
		break;
	}
	return nRet;
}
#endif

#ifndef _SERVER
BOOL KItemList::SearchPosition(int nWidth, int nHeight, ItemPos* pPos)
{
	if (nWidth <= 0 || nHeight <= 0 || NULL == pPos)
	{
		return FALSE;
	}

	POINT	pPt;
	if (!m_Room[room_equipment].FindRoom(nWidth, nHeight, &pPt))
	{

		if (0 != m_Hand)
		{
			return FALSE;
		}
		pPos->nPlace = pos_hand;
		pPos->nX = 0;
		pPos->nY = 0;
	}
	else
	{
		pPos->nPlace = pos_equiproom;
		pPos->nX = pPt.x;
		pPos->nY = pPt.y;
	}
	return TRUE;
}
#endif

int KItemList::GetItemPlace(int nIdx)
{
	int nList = FindSame(nIdx);
	return nList ? m_Items[nList].nPlace : -1;
}

int	KItemList::SearchID(int nID)
{
	if (m_PlayerIdx <= 0)
		return 0;
	int nIdx = 0;
	while(1)
	{
		nIdx = m_UseIdx.GetNext(nIdx);
		if (!nIdx)
			break;
		if (Item[m_Items[nIdx].nIdx].GetID() == (DWORD)nID)
			return m_Items[nIdx].nIdx;
	}
	return 0;
}

void KItemList::ExchangeMoney(int pos1, int pos2, int nMoney)
{
	if (pos1 < 0 || pos2 < 0 || pos1 > room_trade || pos2 > room_trade)
		return;

	if (m_Room[pos1].AddMoney(-nMoney))		// 源位置能拿出这么多钱来
	{
		if (!m_Room[pos2].AddMoney(nMoney))	// 目的地能放不下去
		{
			m_Room[pos1].AddMoney(nMoney);	// 还原源位置的钱
		}
	}
	else
	{
		return;
	}

#ifndef _SERVER
	if (pos1 == room_equipment && pos2 == room_repository)
		SendClientCmdStoreMoney(0, nMoney);
	else if (pos1 == room_repository && pos2 == room_equipment)
		SendClientCmdStoreMoney(1, nMoney);
#endif
#ifdef _SERVER
	SendMoneySync();
#endif	
}

//----------------------------------------------------------------------
//	功能：得到物品栏和储物箱的总钱数
//----------------------------------------------------------------------
int KItemList::GetMoneyAmount()
{
	return (m_Room[room_equipment].GetMoney() + m_Room[room_repository].GetMoney());
}

//----------------------------------------------------------------------
//	功能：得到物品栏和储物箱的钱数
//----------------------------------------------------------------------
int KItemList::GetEquipmentMoney()
{
	return m_Room[room_equipment].GetMoney();
}

BOOL KItemList::AddMoney(int nRoom, int nMoney)
{
	if (nRoom < 0 || nRoom >= room_num)
		return FALSE;

	if ( !m_Room[nRoom].AddMoney(nMoney) )
		return FALSE;

#ifdef _SERVER
	SendMoneySync();
#endif

	return TRUE;
}

BOOL KItemList::CostMoney(int nMoney)
{
	if (nMoney > GetEquipmentMoney())
		return FALSE;

	if ( !m_Room[room_equipment].AddMoney(-nMoney) )
		return FALSE;

#ifdef _SERVER
	SendMoneySync();
#endif

	return TRUE;
}

BOOL KItemList::DecMoney(int nMoney)
{
	if (nMoney < 0)
		return FALSE;

	if (nMoney > m_Room[room_equipment].GetMoney())
	{
		nMoney -= m_Room[room_equipment].GetMoney();
		SetRoomMoney(room_equipment, 0);
		if (nMoney > m_Room[room_repository].GetMoney())
			SetRoomMoney(room_repository, 0);
		else
			AddMoney(room_repository, -nMoney);
	}
	else
	{
		AddMoney(room_equipment, -nMoney);
	}

#ifdef _SERVER
	SendMoneySync();
#endif

	return TRUE;
}

#ifdef _SERVER
//----------------------------------------------------------------------------------
//	功能：调用此接口必须保证传入的nMoney是一个有效数(正数且不超过所有钱数)
//----------------------------------------------------------------------------------
void	KItemList::TradeMoveMoney(int nMoney)
{
	// 自己钱的处理
	m_Room[room_trade].SetMoney(nMoney);
	SendMoneySync();

	// 给对方发消息
	TRADE_MONEY_SYNC	sMoney;
	sMoney.ProtocolType = s2c_trademoneysync;
	sMoney.m_nMoney = nMoney;
	g_pServer->PackDataToClient(Player[Player[m_PlayerIdx].m_cTrade.m_nTradeDest].m_nNetConnectIdx, (BYTE*)&sMoney, sizeof(TRADE_MONEY_SYNC));
}
#endif

#ifdef _SERVER
//----------------------------------------------------------------------------------
//	功能：服务器发money同步信息给客户端
//----------------------------------------------------------------------------------
void	KItemList::SendMoneySync()
{
	PLAYER_MONEY_SYNC	sMoney;
	sMoney.ProtocolType = s2c_syncmoney;
	sMoney.m_nMoney1 = m_Room[room_equipment].GetMoney();
	sMoney.m_nMoney2 = m_Room[room_repository].GetMoney();
	sMoney.m_nMoney3 = m_Room[room_trade].GetMoney();
	g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, (BYTE*)&sMoney, sizeof(PLAYER_MONEY_SYNC));
}
#endif

void KItemList::SetMoney(int nMoney1, int nMoney2, int nMoney3)
{
	m_Room[room_equipment].SetMoney(nMoney1);
	m_Room[room_repository].SetMoney(nMoney2);
	m_Room[room_trade].SetMoney(nMoney3);
#ifndef _SERVER
	KUiObjAtContRegion	sMoney;
	sMoney.Obj.uGenre = CGOG_MONEY;
	sMoney.Obj.uId = nMoney2;
	sMoney.eContainer = UOC_STORE_BOX;
	CoreDataChanged(GDCNI_OBJECT_CHANGED, (DWORD)&sMoney, 1);
#endif
}

void KItemList::SetRoomMoney(int nRoom, int nMoney)
{
	if (nRoom >= 0 && nRoom < room_num)
		m_Room[nRoom].SetMoney(nMoney);
}

void KItemList::ExchangeItem(ItemPos* SrcPos, ItemPos* DesPos)
{
	if (SrcPos->nPlace != DesPos->nPlace)
		return;

#ifdef _SERVER
	BOOL bTrading = Player[m_PlayerIdx].CheckTrading();
	if (bTrading && (!Player[m_PlayerIdx].CanTradeWith(Player[m_PlayerIdx].m_cTrade.m_nTradeDest) ||
		Player[m_PlayerIdx].m_cTrade.m_nTradeLock ||
		(!IsBagItemPlace(SrcPos->nPlace) && SrcPos->nPlace != pos_traderoom)))
		return;
	int nGridRoom = InventoryRoomFromPlace(SrcPos->nPlace);
	if (nGridRoom >= 0 && ((!bTrading && !Player[m_PlayerIdx].CanChangeInventory()) ||
		!Player[m_PlayerIdx].IsInventoryPosition(SrcPos->nPlace, SrcPos->nX, SrcPos->nY, 1, 1) ||
		!Player[m_PlayerIdx].IsInventoryPosition(DesPos->nPlace, DesPos->nX, DesPos->nY,
			m_Hand ? Item[m_Hand].GetWidth() : 1, m_Hand ? Item[m_Hand].GetHeight() : 1) ||
		(StoreBoxPageFromPlace(SrcPos->nPlace) >= 0 && !Player[m_PlayerIdx].CanUseStoreBox())))
		return;
#endif

#ifdef _SERVER
	// 快捷栏和背包共用原子交换；必须在改动矩阵前校验原模板权限。
	BOOL bImmediacy = SrcPos->nPlace == pos_immediacy;
	if (bImmediacy)
	{
		if (bTrading || !Player[m_PlayerIdx].CanChangeInventory() ||
			SrcPos->nX < 0 || SrcPos->nX >= IMMEDIACY_ROOM_WIDTH || SrcPos->nY != 0 ||
			DesPos->nX < 0 || DesPos->nX >= IMMEDIACY_ROOM_WIDTH || DesPos->nY != 0)
			return;
		if (m_Hand)
		{
			if (Item[m_Hand].GetWidth() != 1 || Item[m_Hand].GetHeight() != 1)
				return;
			int nGenre = Item[m_Hand].GetGenre();
			if (nGenre != item_medicine && nGenre != item_townportal)
			{
				const KBASICPROP_NORMALITEM* pTemplate = ItemGen.GetNormalItemTemplate(nGenre,
					Item[m_Hand].GetDetailType(), Item[m_Hand].GetParticular(),
					Item[m_Hand].GetLevel(), Item[m_Hand].GetItemParam()->nVersion);
				if (nGenre != item_magicorscript || !pTemplate || !pTemplate->m_bCanPlaceInImmediacy)
					return;
			}
		}
		nGridRoom = room_immediacy;
	}
#endif

	int nTempHand = m_Hand;
	int	nEquipIdx1 = 0;

#ifdef _SERVER
	PLAYER_MOVE_ITEM_SYNC	sMove;
	sMove.ProtocolType = s2c_playermoveitem;
	sMove.m_btDownPos = SrcPos->nPlace;
	sMove.m_btDownX = SrcPos->nX;
	sMove.m_btDownY = SrcPos->nY;
	sMove.m_btUpPos = DesPos->nPlace;
	sMove.m_btUpX = DesPos->nX;
	sMove.m_btUpY = DesPos->nY;
	// Quantity-only AD does not redraw the client cell. Recreate affected client entries
	// through the existing remove/add notifications, without running its implicit 78 merge.
	if (!bTrading && m_Hand && SrcPos->nX == DesPos->nX && SrcPos->nY == DesPos->nY &&
		(nGridRoom >= 0 ||
		SrcPos->nPlace == pos_immediacy))
	{
		int nRoom = nGridRoom;
		if (SrcPos->nPlace == pos_immediacy)
			nRoom = room_immediacy;
		int nTarget = m_Room[nRoom].FindItem(SrcPos->nX, SrcPos->nY);
		if (nTarget > 0 && nTarget != m_Hand && Item[nTarget].GetMaxStackCount() > 1 &&
			Item[m_Hand].GetMaxStackCount() > 1 &&
			Item[nTarget].GetGenre() == Item[m_Hand].GetGenre() &&
			Item[nTarget].GetDetailType() == Item[m_Hand].GetDetailType() &&
			Item[nTarget].GetParticular() == Item[m_Hand].GetParticular())
		{
			if (!Item[nTarget].CanStackWith(Item[m_Hand]))
				return;
			int nTransfer = Item[nTarget].GetMaxStackCount() - Item[nTarget].GetStackCount();
			if (nTransfer > Item[m_Hand].GetStackCount())
				nTransfer = Item[m_Hand].GetStackCount();
			if (nTransfer <= 0)
				return;
			int nRemaining = Item[m_Hand].GetStackCount() - nTransfer;
			Item[nTarget].SetStackCount(Item[nTarget].GetStackCount() + nTransfer);
			if (nRemaining > 0)
			{
				Item[m_Hand].SetStackCount(nRemaining);
				SyncItem(m_Hand, TRUE);
			}
			else
			{
				int nRemoved = m_Hand;
				Remove(nRemoved);
				ItemSet.Remove(nRemoved);
			}
			SyncItem(nTarget, TRUE);
			return;
		}
	}
	// Exchange requests and replies use current client slots; the equipment logic uses ITEM_PART.
	ItemPos SrcEquipmentPos = *SrcPos;
	ItemPos DesEquipmentPos = *DesPos;
	if (SrcPos->nPlace == pos_equip)
	{
		SrcEquipmentPos.nX = ClientEquipmentSlotToPart(SrcPos->nX);
		DesEquipmentPos.nX = ClientEquipmentSlotToPart(DesPos->nX);
		if (SrcEquipmentPos.nX < 0 || DesEquipmentPos.nX < 0)
		{
			g_DebugLog("[Item] Unsupported client equipment exchange slots: %d, %d", SrcPos->nX, DesPos->nX);
			return;
		}
		SrcPos = &SrcEquipmentPos;
		DesPos = &DesEquipmentPos;
	}

#endif

#ifdef _SERVER
	// Every bag/warehouse page has a separate matrix; use the same atomic cursor exchange.
	if (nGridRoom >= 0)
	{
		KInventory& Room = m_Room[nGridRoom];
		int nSource = Room.FindItem(SrcPos->nX, SrcPos->nY);
		if (nSource < 0 || (nSource && nSource == m_Hand)) return;
		if ((m_Hand && FindSame(m_Hand) <= 0) || (nSource && FindSame(nSource) <= 0)) return;
		// Do not send an implicit client stack merge while cancellation relies on
		// unchanged instances and quantities. Split/merge before opening trade.
		if (bTrading && m_Hand && nSource && Item[nSource].CanStackWith(Item[m_Hand]))
			return;
		if (nSource && !Room.PickUpItem(nSource, SrcPos->nX, SrcPos->nY,
			Item[nSource].GetWidth(), Item[nSource].GetHeight())) return;
		if (m_Hand && !Room.PlaceItem(DesPos->nX, DesPos->nY, m_Hand,
			Item[m_Hand].GetWidth(), Item[m_Hand].GetHeight()))
		{
			if (nSource) Room.PlaceItem(SrcPos->nX, SrcPos->nY, nSource,
				Item[nSource].GetWidth(), Item[nSource].GetHeight());
			return;
		}
		if (m_Hand)
		{
			PlayerItem& Entry = m_Items[FindSame(m_Hand)];
			Entry.nPlace = DesPos->nPlace;
			Entry.nX = DesPos->nX;
			Entry.nY = DesPos->nY;
		}
		m_Hand = nSource;
		if (nSource)
		{
			PlayerItem& Entry = m_Items[FindSame(nSource)];
			Entry.nPlace = pos_hand;
			Entry.nX = Entry.nY = 0;
		}
		g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, &sMove, sizeof(sMove));
		return;
	}
#endif

	// 源装备从SrcPos到手上，手上的装备到DesPos
	switch(SrcPos->nPlace)
	{
	case pos_hand:
		g_DebugLog("%s exchange item error", Npc[Player[m_PlayerIdx].m_nIndex].Name);
		return;
		break;
	case pos_equip:
		if (Player[this->m_PlayerIdx].CheckTrading())	// 如果正在交易
			return;
		if (SrcPos->nX < 0 || SrcPos->nX >= itempart_num || DesPos->nX < 0 || DesPos->nX >= itempart_num)
			return;
		nEquipIdx1 = m_EquipItem[SrcPos->nX];
		if (nEquipIdx1)
		{
			UnEquip(nEquipIdx1, SrcPos->nX);
		}
		if (m_Hand)
		{
			if (CanEquip(m_Hand, DesPos->nX))
			{
				Equip(m_Hand, DesPos->nX);
				m_Hand = nEquipIdx1;
				m_Items[FindSame(nEquipIdx1)].nPlace = pos_hand;
#ifdef _SERVER
				g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, (BYTE*)&sMove, sizeof(PLAYER_MOVE_ITEM_SYNC));
				if (SrcPos->nX == itempart_instrument || DesPos->nX == itempart_instrument)
					Npc[Player[m_PlayerIdx].m_nIndex].m_SkillList.RefreshInstrumentActiveSkill(TRUE);
#endif
			}
			else if (nEquipIdx1)
			{
				Equip(nEquipIdx1, SrcPos->nX);
			}
		}
		else
		{
			m_Hand = nEquipIdx1;
			m_Items[FindSame(nEquipIdx1)].nPlace = pos_hand;
#ifdef _SERVER
			g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, (BYTE*)&sMove, sizeof(PLAYER_MOVE_ITEM_SYNC));
			if (SrcPos->nX == itempart_instrument || DesPos->nX == itempart_instrument)
				Npc[Player[m_PlayerIdx].m_nIndex].m_SkillList.RefreshInstrumentActiveSkill(TRUE);
#endif
		}
		break;
	case pos_immediacy:
		if (Player[m_PlayerIdx].CheckTrading())	// 如果正在交易
			return;
		// 判断是否有同类型的物品，有的话不让放下去
		if (m_Hand)
		{
			if (m_Room[room_immediacy].CheckSameDetailType(Item[m_Hand].GetGenre(), Item[m_Hand].GetDetailType()))
			{
#ifdef _SERVER
				BYTE	byFinished = s2c_itemexchangefinish;
				if (g_pServer)
					g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, &byFinished, sizeof(BYTE));
#endif
#ifndef _SERVER
				KSystemMessage	sMsg;
				sMsg.eType = SMT_NORMAL;
				sMsg.byConfirmType = SMCT_NONE;
				sMsg.byPriority = 0;
				sMsg.byParamSize = 0;
				sprintf(sMsg.szMessage, MSG_ITEM_SAME_DETAIL_IN_IMMEDIATE);
				CoreDataChanged(GDCNI_SYSTEM_MESSAGE, (unsigned int)&sMsg, 0);
#endif
				return;
			}
		}
		nEquipIdx1 = m_Room[room_immediacy].FindItem(SrcPos->nX, SrcPos->nY);
		if (nEquipIdx1 < 0)
			return;
		
		// 先把东西拣起来
		if (nEquipIdx1)
		{
			if (!m_Room[room_immediacy].PickUpItem(nEquipIdx1, SrcPos->nX, SrcPos->nY, Item[nEquipIdx1].GetWidth(), Item[nEquipIdx1].GetHeight()))
				return;
		}

		// 如果鼠标上有东西，先试试能不能把他放下去，如果不行的话，还得把原来的东西放回去
		if (m_Hand)
		{
			if (m_Room[room_immediacy].PlaceItem(DesPos->nX, DesPos->nY, m_Hand, Item[m_Hand].GetWidth(), Item[m_Hand].GetHeight())
				&& (Item[m_Hand].GetGenre() == item_medicine || Item[m_Hand].GetGenre() == item_townportal))
			{
				int nListIdx = FindSame(m_Hand);
				m_Items[nListIdx].nPlace = pos_immediacy;
				m_Items[nListIdx].nX = DesPos->nX;
				m_Items[nListIdx].nY = DesPos->nY;
				m_Hand = nEquipIdx1;
				m_Items[FindSame(nEquipIdx1)].nPlace = pos_hand;
#ifdef _SERVER
				g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, (BYTE*)&sMove, sizeof(PLAYER_MOVE_ITEM_SYNC));
#endif
			}
			// 把原来的东西放回去
			else
			{
				m_Room[room_immediacy].PlaceItem(SrcPos->nX, SrcPos->nY, nEquipIdx1, Item[nEquipIdx1].GetWidth(), Item[nEquipIdx1].GetHeight());
			}
		}
		// 如果鼠标上没有东西，只需要把拣起来的东西放到鼠标上
		else
		{
			int nListIdx = FindSame(nEquipIdx1);
			if (nEquipIdx1 && nListIdx)
			{
				m_Items[nListIdx].nPlace = pos_hand;
				m_Hand = nEquipIdx1;
			}
#ifdef _SERVER
			g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, (BYTE*)&sMove, sizeof(PLAYER_MOVE_ITEM_SYNC));
#endif
		}
		break;
	case pos_repositoryroom:
		if (Player[m_PlayerIdx].CheckTrading())	// 如果正在交易
			return;
		nEquipIdx1 = m_Room[room_repository].FindItem(SrcPos->nX, SrcPos->nY);
		if (nEquipIdx1 < 0)
			return;

		// 先把东西拣起来
		if (nEquipIdx1)
		{
			if (!m_Room[room_repository].PickUpItem(nEquipIdx1, SrcPos->nX, SrcPos->nY, Item[nEquipIdx1].GetWidth(), Item[nEquipIdx1].GetHeight()))
				return;
		}

		// 如果鼠标上有东西，先试试能不能把他放下去，如果不行的话，还得把原来的东西放回去
		if (m_Hand)
		{
			if (m_Room[room_repository].PlaceItem(DesPos->nX, DesPos->nY, m_Hand, Item[m_Hand].GetWidth(), Item[m_Hand].GetHeight()))
			{
				int nListIdx = FindSame(m_Hand);
				m_Items[nListIdx].nPlace = pos_repositoryroom;
				m_Items[nListIdx].nX = DesPos->nX;
				m_Items[nListIdx].nY = DesPos->nY;
				m_Hand = nEquipIdx1;
				m_Items[FindSame(nEquipIdx1)].nPlace = pos_hand;
#ifdef _SERVER
				g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, (BYTE*)&sMove, sizeof(PLAYER_MOVE_ITEM_SYNC));
#endif
			}
			// 把原来的东西放回去
			else
			{
				m_Room[room_repository].PlaceItem(SrcPos->nX, SrcPos->nY, nEquipIdx1, Item[nEquipIdx1].GetWidth(), Item[nEquipIdx1].GetHeight());
			}
		}
		// 如果鼠标上没有东西，只需要把拣起来的东西放到鼠标上
		else
		{
			int nListIdx = FindSame(nEquipIdx1);
			if (nEquipIdx1 && nListIdx)
			{
				m_Items[nListIdx].nPlace = pos_hand;
				m_Hand = nEquipIdx1;
			}
#ifdef _SERVER
			g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, (BYTE*)&sMove, sizeof(PLAYER_MOVE_ITEM_SYNC));
#endif
		}
		break;
	case pos_equiproom:
		nEquipIdx1 = m_Room[room_equipment].FindItem(SrcPos->nX, SrcPos->nY);
		if (nEquipIdx1 < 0)
			return;

		// 先把东西拣起来
		if (nEquipIdx1)
		{
			if (!m_Room[room_equipment].PickUpItem(nEquipIdx1, SrcPos->nX, SrcPos->nY, Item[nEquipIdx1].GetWidth(), Item[nEquipIdx1].GetHeight()))
				return;
		}
		// 如果鼠标上有东西，先试试能不能把他放下去，如果不行的话，还得把原来的东西放回去
		if (m_Hand)
		{
			if (m_Room[room_equipment].PlaceItem(DesPos->nX, DesPos->nY, m_Hand, Item[m_Hand].GetWidth(), Item[m_Hand].GetHeight()))
			{
				int nListIdx = FindSame(m_Hand);
				m_Items[nListIdx].nPlace = pos_equiproom;
				m_Items[nListIdx].nX = DesPos->nX;
				m_Items[nListIdx].nY = DesPos->nY;
				m_Hand = nEquipIdx1;
				m_Items[FindSame(nEquipIdx1)].nPlace = pos_hand;
#ifdef _SERVER
				g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, (BYTE*)&sMove, sizeof(PLAYER_MOVE_ITEM_SYNC));
#endif
			}
			// 把原来的东西放回去
			else
			{
				m_Room[room_equipment].PlaceItem(SrcPos->nX, SrcPos->nY, nEquipIdx1, Item[nEquipIdx1].GetWidth(), Item[nEquipIdx1].GetHeight());
			}
		}
		// 如果鼠标上没有东西，只需要把拣起来的东西放到鼠标上
		else
		{
			int nListIdx = FindSame(nEquipIdx1);
			if (nEquipIdx1 && nListIdx)
			{
				m_Items[nListIdx].nPlace = pos_hand;
				m_Hand = nEquipIdx1;
			}

#ifdef _SERVER
			g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, (BYTE*)&sMove, sizeof(PLAYER_MOVE_ITEM_SYNC));
#endif
		}
		break;
	case pos_traderoom:
		if ( !Player[m_PlayerIdx].CheckTrading() )	// 不在交易
			return;
#ifdef _SERVER
		if (m_Hand && !Item[m_Hand].CanTrade())
		{
			Player[m_PlayerIdx].SendTradeNotice("该物品不能交易。");
			return;
		}
#endif
		nEquipIdx1 = m_Room[room_trade].FindItem(SrcPos->nX, SrcPos->nY);
		if (nEquipIdx1 < 0)
			return;
#ifdef _SERVER
		if (m_Hand && nEquipIdx1 && Item[nEquipIdx1].CanStackWith(Item[m_Hand])) return;
#endif

		// 先把东西拣起来
		if (nEquipIdx1)
		{
			if (!m_Room[room_trade].PickUpItem(nEquipIdx1, SrcPos->nX, SrcPos->nY, Item[nEquipIdx1].GetWidth(), Item[nEquipIdx1].GetHeight()))
				return;
		}
		// 如果鼠标上有东西，先试试能不能把他放下去，如果不行的话，还得把原来的东西放回去
		if (m_Hand)
		{
			if (m_Room[room_trade].PlaceItem(DesPos->nX, DesPos->nY, m_Hand, Item[m_Hand].GetWidth(), Item[m_Hand].GetHeight()))
			{
				int nListIdx = FindSame(m_Hand);
				m_Items[nListIdx].nPlace = pos_traderoom;
				m_Items[nListIdx].nX = DesPos->nX;
				m_Items[nListIdx].nY = DesPos->nY;
#ifdef _SERVER
				// 发消息给交易对方
				if (nEquipIdx1)	// 交易栏有东西被捡起
				{
					ITEM_REMOVE_SYNC	sRemove;
					sRemove.ProtocolType = s2c_removeitem;
					sRemove.m_ID = Item[nEquipIdx1].m_dwID;
					g_pServer->PackDataToClient(Player[Player[m_PlayerIdx].m_cTrade.m_nTradeDest].m_nNetConnectIdx, (BYTE*)&sRemove, sizeof(ITEM_REMOVE_SYNC));
				}
				// 手上的东西放在了交易栏
				SyncItemData(m_Hand, pos_trade1, DesPos->nX, DesPos->nY,
					Player[Player[m_PlayerIdx].m_cTrade.m_nTradeDest].m_nNetConnectIdx);

				g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, (BYTE*)&sMove, sizeof(PLAYER_MOVE_ITEM_SYNC));
#endif
				m_Hand = nEquipIdx1;
				if (FindSame(nEquipIdx1))
					m_Items[FindSame(nEquipIdx1)].nPlace = pos_hand;
			}
			// 把原来的东西放回去
			else
			{
				m_Room[room_trade].PlaceItem(SrcPos->nX, SrcPos->nY, nEquipIdx1, Item[nEquipIdx1].GetWidth(), Item[nEquipIdx1].GetHeight());
			}
		}
		// 如果鼠标上没有东西，只需要把拣起来的东西放到鼠标上
		else
		{
#ifdef _SERVER
			// 发消息给交易对方
			if (nEquipIdx1)	// 交易栏有东西被捡起
			{
				ITEM_REMOVE_SYNC	sRemove;
				sRemove.ProtocolType = s2c_removeitem;
				sRemove.m_ID = Item[nEquipIdx1].m_dwID;
				g_pServer->PackDataToClient(Player[Player[m_PlayerIdx].m_cTrade.m_nTradeDest].m_nNetConnectIdx, (BYTE*)&sRemove, sizeof(ITEM_REMOVE_SYNC));
			}
			g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, (BYTE*)&sMove, sizeof(PLAYER_MOVE_ITEM_SYNC));
#endif
			int nListIdx = FindSame(nEquipIdx1);
			if (nEquipIdx1 && nListIdx)
			{
				m_Items[nListIdx].nPlace = pos_hand;
				m_Hand = nEquipIdx1;
			}
		}
		break;
	}


#ifdef _SERVER
	// 拿起、放下和交换后同步实际数量；78只携带位置，不携带数量。
	if (nTempHand > 0 && FindSame(nTempHand))
		SyncItemCount(nTempHand);
	if (m_Hand > 0 && m_Hand != nTempHand && FindSame(m_Hand))
		SyncItemCount(m_Hand);
#endif
#ifndef _SERVER
	// Notify to Menu
	if (m_Hand != nTempHand)	// 交换成功了
	{
	//uParam = (KUiObjAtRegion*)pInfo -> 物品数据及其放置区域位置信息
	//nParam = bAdd -> 0值表示减少这个物品，非0值表示增加这个物品
		KUiObjAtContRegion pInfo1, pInfo2;
		if (nTempHand == 0)
		{
			pInfo2.Obj.uGenre = CGOG_NOTHING;
			pInfo2.Obj.uId = 0;
			pInfo2.Region.Width = 0;
			pInfo2.Region.Height = 0;
		}
		else
		{
			pInfo2.Obj.uGenre = CGOG_ITEM;	//源装备
			pInfo2.Obj.uId = nTempHand;
			pInfo2.Region.Width = Item[nTempHand].GetWidth();
			pInfo2.Region.Height = Item[nTempHand].GetHeight();
		}
		
		if (m_Hand == 0)
		{
			pInfo1.Obj.uGenre = CGOG_NOTHING;
			pInfo1.Obj.uId = 0;
			pInfo1.Region.Width = 0;
			pInfo1.Region.Height = 0;
		}
		else
		{
			pInfo1.Obj.uGenre = CGOG_ITEM;
			pInfo1.Obj.uId = m_Hand;
			pInfo1.Region.Width = Item[m_Hand].GetWidth();
			pInfo1.Region.Height = Item[m_Hand].GetHeight();
		}

		int PartConvert[itempart_num] = 
		{
			UIEP_HEAD,
			UIEP_BODY,
			UIEP_WAIST,
			UIEP_HAND,
			UIEP_FOOT,
			UIEP_FINESSE,
			UIEP_NECK,
			UIEP_FINGER1,
			UIEP_FINGER2,
			UIEP_WAIST_DECOR,
			UIEP_HORSE
		};

		switch(SrcPos->nPlace)
		{
		case pos_immediacy:
			pInfo1.Region.h = SrcPos->nX;
			pInfo1.Region.v = SrcPos->nY;
			pInfo2.Region.h = DesPos->nX;
			pInfo2.Region.v = DesPos->nY;
			pInfo1.eContainer = UOC_IMMEDIA_ITEM;
			pInfo2.eContainer = UOC_IMMEDIA_ITEM;
			break;
		case pos_equiproom:
			pInfo1.Region.h = SrcPos->nX;
			pInfo1.Region.v = SrcPos->nY;
			pInfo2.Region.h = DesPos->nX;
			pInfo2.Region.v = DesPos->nY;
			pInfo1.eContainer = UOC_ITEM_TAKE_WITH;
			pInfo2.eContainer = UOC_ITEM_TAKE_WITH;
			break;
		case pos_equip:
			pInfo1.Region.h = 0;
			pInfo1.Region.v = PartConvert[SrcPos->nX];
			pInfo2.Region.h = 0;
			pInfo2.Region.v = PartConvert[DesPos->nX];
			pInfo1.eContainer = UOC_EQUIPTMENT;
			pInfo2.eContainer = UOC_EQUIPTMENT;
			break;
		case pos_repositoryroom:
			pInfo1.Region.h = SrcPos->nX;
			pInfo1.Region.v = SrcPos->nY;
			pInfo2.Region.h = DesPos->nX;
			pInfo2.Region.v = DesPos->nY;
			pInfo1.eContainer = UOC_STORE_BOX;
			pInfo2.eContainer = UOC_STORE_BOX;
			break;
		case pos_traderoom:
			pInfo1.Region.h = SrcPos->nX;
			pInfo1.Region.v = SrcPos->nY;
			pInfo2.Region.h = DesPos->nX;
			pInfo2.Region.v = DesPos->nY;
			pInfo1.eContainer = UOC_TO_BE_TRADE;
			pInfo2.eContainer = UOC_TO_BE_TRADE;
			break;
		}
		CoreDataChanged(GDCNI_OBJECT_CHANGED, (DWORD)&pInfo1, 0);
		CoreDataChanged(GDCNI_HOLD_OBJECT, (DWORD)&pInfo2, 0);
		CoreDataChanged(GDCNI_HOLD_OBJECT, (DWORD)&pInfo1, 1);
		CoreDataChanged(GDCNI_OBJECT_CHANGED, (DWORD)&pInfo2, 1);
	}
#endif
	if (Npc[Player[m_PlayerIdx].m_nIndex].m_Doing == do_sit)
	{
		Npc[Player[m_PlayerIdx].m_nIndex].SendCommand(do_stand);
	}
}

#ifndef	_SERVER
//---------------------------------------------------------------------
//	功能：物品从一个地方直接移动到另一个地方，不经过鼠标这个中间过程
//---------------------------------------------------------------------
BOOL	KItemList::AutoMoveItem(ItemPos SrcPos,ItemPos DesPos)
{
	if (Player[this->m_PlayerIdx].CheckTrading())	// 如果正在交易
		return FALSE;

	BOOL	bMove = FALSE;
	int		nIdx, nListIdx;

	// 目前只支持从room_equipment到room_immediacy
	switch (SrcPos.nPlace)
	{
	case pos_equiproom:
		{
			switch (DesPos.nPlace)
			{
			case pos_immediacy:
				{
					nIdx = m_Room[room_equipment].FindItem(SrcPos.nX, SrcPos.nY);
					if (nIdx <= 0)
						return FALSE;
					if (Item[nIdx].GetGenre() != item_medicine)
					{
						_ASSERT(0);
						return FALSE;
					}
					if (!m_Room[room_equipment].PickUpItem(nIdx, SrcPos.nX, SrcPos.nY, Item[nIdx].GetWidth(), Item[nIdx].GetHeight()))
						return FALSE;
					m_Room[room_immediacy].PlaceItem(DesPos.nX, DesPos.nY, nIdx, Item[nIdx].GetWidth(), Item[nIdx].GetHeight());
					nListIdx = FindSame(nIdx);
					if (nListIdx <= 0)
						return FALSE;
					m_Items[nListIdx].nPlace = pos_immediacy;
					m_Items[nListIdx].nX = DesPos.nX;
					m_Items[nListIdx].nY = DesPos.nY;
					bMove = TRUE;
				}
				break;
			}
		}
		break;
	}

	if (!bMove)
		return bMove;

	// 通知界面
	KUiObjAtContRegion sSrcInfo, sDestInfo;

	sSrcInfo.Obj.uGenre		= CGOG_ITEM;
	sSrcInfo.Obj.uId		= nIdx;
	sSrcInfo.Region.Width	= Item[nIdx].GetWidth();
	sSrcInfo.Region.Height	= Item[nIdx].GetHeight();
	sSrcInfo.Region.h		= SrcPos.nX;
	sSrcInfo.Region.v		= SrcPos.nY;
	sSrcInfo.eContainer		= UOC_ITEM_TAKE_WITH;

	sDestInfo.Obj.uGenre	= CGOG_ITEM;
	sDestInfo.Obj.uId		= nIdx;
	sDestInfo.Region.Width	= Item[nIdx].GetWidth();
	sDestInfo.Region.Height	= Item[nIdx].GetHeight();
	sDestInfo.Region.h		= DesPos.nX;
	sDestInfo.Region.v		= DesPos.nY;
	sDestInfo.eContainer	= UOC_IMMEDIA_ITEM;

	CoreDataChanged(GDCNI_OBJECT_CHANGED, (DWORD)&sSrcInfo, 0);
	CoreDataChanged(GDCNI_OBJECT_CHANGED, (DWORD)&sDestInfo, 1);

	return bMove;
}
#endif

#ifndef	_SERVER
//---------------------------------------------------------------------
//	功能：物品从一个地方直接移动到另一个地方，不经过鼠标这个中间过程
//---------------------------------------------------------------------
void	KItemList::MenuSetMouseItem()
{
	KUiObjAtContRegion	sInfo;
	if (!m_Hand)
	{
		CoreDataChanged(GDCNI_HOLD_OBJECT, 0, 0);
	}
	else
	{
		sInfo.Obj.uGenre = CGOG_ITEM;
		sInfo.Obj.uId = m_Hand;
		sInfo.Region.Width = Item[m_Hand].GetWidth();
		sInfo.Region.Height = Item[m_Hand].GetHeight();
		sInfo.Region.h = 0;
		sInfo.Region.v = 0;
		sInfo.eContainer = UOC_IN_HAND;
		CoreDataChanged(GDCNI_HOLD_OBJECT, (DWORD)&sInfo, 0);
	}
}
#endif

#ifdef _SERVER
BOOL KItemList::EatMecidine(int nPlace, int nX, int nY)
{
	int nItemIdx = 0;
	switch(nPlace)
	{
	case pos_equiproom:
		nItemIdx = m_Room[room_equipment].FindItem(nX, nY);
		if (nItemIdx > 0)
			return EatMecidine(nItemIdx);
		break;
	case pos_immediacy:
		nItemIdx = m_Room[room_immediacy].FindItem(nX, nY);
		if (nItemIdx > 0)
		{
			if (Item[nItemIdx].GetGenre() != item_medicine)
				return EatMecidine(nItemIdx);
			int		nGenre, nDetailType, nIdx, nXpos, nYpos;
			BOOL	bEat;

			nGenre = item_medicine;
			nDetailType = Item[nItemIdx].GetDetailType();

			bEat = EatMecidine(nItemIdx);
			if (bEat == FALSE)
				return bEat;

			if (FALSE == FindSameDetailTypeInEquipment(nGenre, nDetailType, &nIdx, &nXpos, &nYpos))
				return bEat;

			this->AutoMoveMedicine(nIdx, nXpos, nYpos, nX, nY);

			return bEat;
		}
		break;
	default:
		break;
	}

	return FALSE;
}
#endif

PlayerItem* KItemList::GetFirstItem()
{
	m_nListCurIdx = m_UseIdx.GetNext(0);
	return &m_Items[m_nListCurIdx];
}

PlayerItem* KItemList::GetNextItem()
{
	if ( !m_nListCurIdx )
		return NULL;
	m_nListCurIdx = m_UseIdx.GetNext(m_nListCurIdx);
	return &m_Items[m_nListCurIdx];
}

void	KItemList::ClearRoom(int nRoom)
{
	if (nRoom >= 0 && nRoom < room_num)
		this->m_Room[nRoom].Clear();
}

void	KItemList::BackupTrade()
{
	if ( !m_Room[room_tradeback].m_pArray )
		m_Room[room_tradeback].Init(m_Room[room_equipment].m_nWidth, m_Room[room_equipment].m_nHeight);
	memcpy(m_Room[room_tradeback].m_pArray, m_Room[room_equipment].m_pArray, sizeof(int) * m_Room[room_tradeback].m_nWidth * m_Room[room_tradeback].m_nHeight);

	memcpy(this->m_sBackItems, this->m_Items, sizeof(PlayerItem) * MAX_PLAYER_ITEM);

	m_nBackHand = m_Hand;
}

void	KItemList::RecoverTrade()
{
#ifdef _SERVER
	int nMoney = GetEquipmentMoney();
	memcpy(m_Items, m_sBackItems, sizeof(m_Items));
	m_Hand = m_nBackHand;
	m_Room[room_equipment].Clear();
	m_Room[room_equipment2].Clear();
	m_Room[room_equipment].SetMoney(nMoney);
	m_Room[room_trade].Clear();
	for (int i = 1; i < MAX_PLAYER_ITEM; i++)
	{
		const PlayerItem& Entry = m_Items[i];
		if (Entry.nIdx > 0 && IsBagItemPlace(Entry.nPlace))
			m_Room[InventoryRoomFromPlace(Entry.nPlace)].PlaceItem(Entry.nX, Entry.nY,
				Entry.nIdx, Item[Entry.nIdx].GetWidth(), Item[Entry.nIdx].GetHeight());
	}
	return;
#endif

	memcpy(m_Room[room_equipment].m_pArray, m_Room[room_tradeback].m_pArray, sizeof(int) * m_Room[room_tradeback].m_nWidth * m_Room[room_tradeback].m_nHeight);

#ifndef _SERVER
	int nIdx = 0;
	while((nIdx = m_UseIdx.GetNext(nIdx)))
	{
		if (m_Items[nIdx].nPlace == pos_trade1)
			Remove(m_Items[nIdx].nIdx);
	}
/*	for (int i = 0; i < MAX_PLAYER_ITEM; i++)
	{
		if (m_Items[i].nIdx && m_Items[i].nPlace == pos_trade1)
			Remove(m_Items[i].nIdx);
	}*/
#endif
	memcpy(m_Items, m_sBackItems, sizeof(PlayerItem) * MAX_PLAYER_ITEM);
	m_Hand = m_nBackHand;
}

void	KItemList::StartTrade()
{
	BackupTrade();
	ClearRoom(room_trade);
	ClearRoom(room_trade1);
}

/*!*****************************************************************************
// Function		: KItemList::RemoveAll
// Purpose		: 退出时清除所有的装备
// Return		: void
// Comments		: 会实际地从游戏世界中的道具数组中去掉
// Author		: Spe
*****************************************************************************/
void KItemList::RemoveAll()
{
	int nIdx = m_UseIdx.GetNext(0);
	int nIdx1 = 0;
	while(nIdx)
	{
		nIdx1 = m_UseIdx.GetNext(nIdx);
		int nGameIdx = m_Items[nIdx].nIdx;
		Remove(m_Items[nIdx].nIdx);
#ifdef _SERVER
		// 客户端在上面KItemList::Remove()已经做了ItemSet.Remove()
		ItemSet.Remove(nGameIdx);
#endif
		nIdx = nIdx1;
	}
}

int KItemList::GetWeaponParticular()
{
	if (m_EquipItem[itempart_weapon])
		return Item[m_EquipItem[itempart_weapon]].GetParticular();
	return -1;
}

int KItemList::GetWeaponSkillType()
{
	int nItem = m_EquipItem[itempart_weapon];
	if (nItem <= 0)
		return 8;
	// 当前客户端从原始需求属性44取得武器类别；详细类别是物品标识，不能用于施法限制。
	// 无此属性的装备类别为9，无武器为8，与客户端默认值保持一致。
	const KItem& Weapon = Item[nItem];
	for (int i = 0; i < sizeof(Weapon.m_aryRequireAttrib) / sizeof(Weapon.m_aryRequireAttrib[0]); i++)
	{
		if (Weapon.m_aryRequireAttrib[i].nAttribType == magic_item_reserve1)
			return Weapon.m_aryRequireAttrib[i].nValue[0];
	}
	return 9;
}

#ifdef _SERVER
BOOL KItemList::IsTaskItemExist(int nDetailType)
{
	int nIdx = 0;
	while ((nIdx = m_UseIdx.GetNext(nIdx)))
	{
		int nGameIdx = m_Items[nIdx].nIdx;
		if (item_task != Item[nGameIdx].GetGenre())
			continue;
		if (nDetailType == Item[nGameIdx].GetDetailType())
		{
			return TRUE;
		}
	}
	return FALSE;
}
#endif

#ifdef _SERVER
int		KItemList::GetTaskItemNum(int nDetailType)
{
	int		nNo = 0;
	int		nIdx = 0;
	while ((nIdx = m_UseIdx.GetNext(nIdx)))
	{
		if (item_task != Item[m_Items[nIdx].nIdx].GetGenre())
			continue;
		if (nDetailType == Item[m_Items[nIdx].nIdx].GetDetailType())
			nNo += Item[m_Items[nIdx].nIdx].GetStackCount();
	}
	return nNo;
}
#endif

#ifdef _SERVER
BOOL KItemList::RemoveTaskItem(int nDetailType)
{
	int nIdx = 0;
	while ((nIdx = m_UseIdx.GetNext(nIdx)))
	{
		int nGameIdx = m_Items[nIdx].nIdx;
		if (item_task != Item[nGameIdx].GetGenre())
			continue;
		if (nDetailType == Item[nGameIdx].GetDetailType())
		{
			if (Item[nGameIdx].GetStackCount() > 1)
			{
				Item[nGameIdx].SetStackCount(Item[nGameIdx].GetStackCount() - 1);
				SyncItem(nGameIdx, TRUE);
			}
			else
			{
				Remove(nGameIdx);
				ItemSet.Remove(nGameIdx);
			}
			return TRUE;
		}
	}
	return FALSE;
}
#endif

#ifdef _SERVER
//--------------------------------------------------------------------------
//	功能：交易中把 trade room 中的 item 的 idx width height 信息写入 itemset 中的 m_psItemInfo 中去
//--------------------------------------------------------------------------
void	KItemList::GetTradeRoomItemInfo()
{
	_ASSERT(ItemSet.m_psItemInfo);
//	if (!ItemSet.m_psItemInfo)
//	{
//		ItemSet.m_psItemInfo = new TRADE_ITEM_INFO[TRADE_ROOM_WIDTH * TRADE_ROOM_HEIGHT];
//	}
	memset(ItemSet.m_psItemInfo, 0, sizeof(TRADE_ITEM_INFO) * TRADE_ROOM_WIDTH * TRADE_ROOM_HEIGHT);

	int		nItemIdx, nXpos, nYpos, nPos;

	nItemIdx = 0;
	nXpos = 0;
	nYpos = 0;
	nPos = 0;

	while (1)
	{
		nItemIdx = m_Room[room_trade].GetNextItem(nItemIdx, nXpos, nYpos, &nXpos, &nYpos);
		if (nItemIdx == 0)
			break;
		_ASSERT(nPos < TRADE_ROOM_WIDTH * TRADE_ROOM_HEIGHT);

		ItemSet.m_psItemInfo[nPos].m_nIdx = nItemIdx;
		ItemSet.m_psItemInfo[nPos].m_nWidth = Item[nItemIdx].GetWidth();
		ItemSet.m_psItemInfo[nPos].m_nHeight = Item[nItemIdx].GetHeight();
		nPos++;
	}

	// 从大到小排序
	TRADE_ITEM_INFO	sTemp;
	for (int i = nPos - 1; i >= 0; i--)
	{
		for (int j = 0; j < i; j++)
		{
			if (ItemSet.m_psItemInfo[j].m_nWidth * ItemSet.m_psItemInfo[j].m_nHeight < 
				ItemSet.m_psItemInfo[j + 1].m_nWidth * ItemSet.m_psItemInfo[j + 1].m_nHeight)
			{
				sTemp = ItemSet.m_psItemInfo[j];
				ItemSet.m_psItemInfo[j] = ItemSet.m_psItemInfo[j + 1];
				ItemSet.m_psItemInfo[j + 1] = sTemp;
			}
		}
	}
}
#endif

#ifdef _SERVER
//--------------------------------------------------------------------------
//	功能：交易中判断买进的物品能不能完全放进自己的物品栏
//--------------------------------------------------------------------------
BOOL	KItemList::TradeCheckCanPlace()
{
	LPINT	pnTempRoom;
	pnTempRoom = new int[EQUIPMENT_ROOM_WIDTH * EQUIPMENT_ROOM_HEIGHT];
	memcpy(pnTempRoom, m_Room[room_equipment].m_pArray, sizeof(int) * EQUIPMENT_ROOM_WIDTH * EQUIPMENT_ROOM_HEIGHT);

	int		nPos, i, j, a, b, nFind, nNext;
	for (nPos = 0; nPos < TRADE_ROOM_WIDTH * TRADE_ROOM_HEIGHT; nPos++)
	{
		if (!ItemSet.m_psItemInfo[nPos].m_nIdx)
			break;
		nFind = 0;
		for (i = 0; i < EQUIPMENT_ROOM_HEIGHT - ItemSet.m_psItemInfo[nPos].m_nHeight + 1; i++)
		{
			for (j = 0; j < EQUIPMENT_ROOM_WIDTH - ItemSet.m_psItemInfo[nPos].m_nWidth + 1; j++)
			{
				nNext = 0;
				for (a = 0; a < ItemSet.m_psItemInfo[nPos].m_nHeight; a++)
				{
					for (b = 0; b < ItemSet.m_psItemInfo[nPos].m_nWidth; b++)
					{
						if (pnTempRoom[(i + a) * EQUIPMENT_ROOM_WIDTH + j + b])
						{
							nNext = 1;
							break;
						}
					}
					if (nNext)
						break;
				}
				// 找到一个位置
				if (!nNext)
				{
					// 数据处理
					ItemSet.m_psItemInfo[nPos].m_nX = j;
					ItemSet.m_psItemInfo[nPos].m_nY = i;
					for (a = 0; a < ItemSet.m_psItemInfo[nPos].m_nHeight; a++)
					{
						for (b = 0; b < ItemSet.m_psItemInfo[nPos].m_nWidth; b++)
							pnTempRoom[(i + a) * EQUIPMENT_ROOM_WIDTH + j + b] = ItemSet.m_psItemInfo[nPos].m_nIdx;
					}

					nFind = 1;
					break;
				}
			}
			if (nFind)
				break;
		}
		if (!nFind)
		{
			delete []pnTempRoom;
			return FALSE;
		}
	}

	delete []pnTempRoom;
	return TRUE;
}
#endif

#ifdef _SERVER
//--------------------------------------------------------------------------
//	功能：判断一定长宽的物品能否放进物品栏 (为了服务器效率，本函数里面没有调用其他函数)
//--------------------------------------------------------------------------
BOOL KItemList::CheckCanPlaceInEquipment(int nWidth, int nHeight, int *pnX, int *pnY, int *pnPlace)
{
	if (!pnX || !pnY)
		return FALSE;
	POINT Pos;
	if (FindEquipmentRoom(m_Room[room_equipment], nWidth, nHeight, &Pos))
	{
		*pnX = Pos.x;
		*pnY = Pos.y;
		if (pnPlace) *pnPlace = pos_equiproom;
		return TRUE;
	}
	// 旧调用者未接收Place时只能返回第一页，避免将第二页坐标误写到第一页。
	if (!pnPlace) return FALSE;
	for (int y = 0; y < 7; y++)
		for (int x = 0; x < 5; x++)
			if (Player[m_PlayerIdx].IsInventoryPosition(pos_equipment2, x, y, nWidth, nHeight) &&
				m_Room[room_equipment2].CheckRoom(x, y, nWidth, nHeight))
			{
				*pnX = x; *pnY = y; *pnPlace = pos_equipment2;
				return TRUE;
			}
	return FALSE;
}

#endif

//------------------------------------------------------------------------------
//	功能：在room_equipment中查找指定Genre和DetailType的物品，得到ItemIdx和位置
//------------------------------------------------------------------------------
BOOL	KItemList::FindSameDetailTypeInEquipment(int nGenre, int nDetail, int *pnIdx, int *pnX, int *pnY)
{
	return m_Room[room_equipment].FindSameDetailType(nGenre, nDetail, pnIdx, pnX, pnY);
}

#ifdef _SERVER
//------------------------------------------------------------------------------
//	功能：自动把一个药品从room_equipment移动到room_immediacy
//------------------------------------------------------------------------------
BOOL	KItemList::AutoMoveMedicine(int nItemIdx, int nSrcX, int nSrcY, int nDestX, int nDestY)
{
	if (!m_Room[room_equipment].m_pArray || !m_Room[room_immediacy].m_pArray)
		return FALSE;
	if (nSrcX < 0 || nSrcX >= m_Room[room_equipment].m_nWidth || nSrcY < 0 || nSrcY >= m_Room[room_equipment].m_nHeight)
		return FALSE;
	if (nDestX < 0 || nDestX >= m_Room[room_immediacy].m_nWidth || nDestY < 0 || nDestY >= m_Room[room_immediacy].m_nHeight)
		return FALSE;
	if (nItemIdx != m_Room[room_equipment].m_pArray[nSrcY * m_Room[room_equipment].m_nWidth + nSrcX] ||
		0 != m_Room[room_immediacy].m_pArray[nDestY * m_Room[room_immediacy].m_nWidth + nDestX])
		return FALSE;

	_ASSERT(Item[nItemIdx].GetWidth() == 1 && Item[nItemIdx].GetHeight() == 1);
	if (!m_Room[room_equipment].PickUpItem(nItemIdx, nSrcX, nSrcY, Item[nItemIdx].GetWidth(), Item[nItemIdx].GetHeight()))
		return FALSE;
	if (!m_Room[room_immediacy].PlaceItem(nDestX, nDestY, nItemIdx, Item[nItemIdx].GetWidth(), Item[nItemIdx].GetHeight()))
	{
		m_Room[room_equipment].PlaceItem(nSrcX, nSrcY, nItemIdx, Item[nItemIdx].GetWidth(), Item[nItemIdx].GetHeight());
		return FALSE;
	}

	int nListIdx = FindSame(nItemIdx);
	_ASSERT(nListIdx > 0);
	m_Items[nListIdx].nPlace = pos_immediacy;
	m_Items[nListIdx].nX = nDestX;
	m_Items[nListIdx].nY = nDestY;

	ITEM_AUTO_MOVE_SYNC	sMove;
	sMove.ProtocolType = s2c_ItemAutoMove;
	sMove.m_btSrcPos = pos_equiproom;
	sMove.m_btSrcX = nSrcX;
	sMove.m_btSrcY = nSrcY;
	sMove.m_btDestPos = pos_immediacy;
	sMove.m_btDestX = nDestX;
	sMove.m_btDestY = nDestY;
	if (g_pServer)
		g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, (BYTE*)&sMove, sizeof(ITEM_AUTO_MOVE_SYNC));

	return TRUE;
}
#endif

#ifndef	_SERVER
void	KItemList::RemoveAllInOneRoom(int nRoom)
{
	if (nRoom < 0 || nRoom >= room_num)
		return;

	int		nItemIdx, nXpos, nYpos, nPos;

	nItemIdx = 0;
	nXpos = 0;
	nYpos = 0;
	nPos = 0;

	while (1)
	{
		nItemIdx = m_Room[nRoom].GetNextItem(nItemIdx, nXpos, nYpos, &nXpos, &nYpos);
		if (nItemIdx == 0)
			break;
		_ASSERT(nPos < m_Room[nRoom].m_nWidth * m_Room[nRoom].m_nHeight);

		Remove(nItemIdx);

		nPos++;
	}
}
#endif

#ifndef _SERVER
void KItemList::LockOperation()
{
	if (IsLockOperation())
	{
		_ASSERT(0);
		return;
	}
	m_bLockOperation = TRUE;
}
#endif

#ifndef _SERVER
void KItemList::UnlockOperation()
{
	if (!IsLockOperation())
	{
		return;
	}
	m_bLockOperation = FALSE;
}
#endif

int KItemList::GetActiveAttribNum(int nIdx)
{
	for (int i = 0; i < itempart_num; i++)
	{
		if (nIdx == m_EquipItem[i])
		{
			return GetEquipEnhance(i);
		}
	}
	return 0;
}

#ifdef _SERVER
//-------------------------------------------------------------------------------
//	功能：丢失随身物品
//-------------------------------------------------------------------------------
void	KItemList::AutoLoseItemFromEquipmentRoom(int nRate)
{
	if (Player[m_PlayerIdx].CheckTrading())
		return;
	if (nRate <= 0 || nRate > 100)
		return;

	int		nItemIdx, nXpos, nYpos, nPos;

	nItemIdx = 0;
	nXpos = 0;
	nYpos = 0;
	nPos = 0;

	// 先统计所有物品，排除任务物品
	while (1)
	{
		nItemIdx = m_Room[room_equipment].GetNextItem(nItemIdx, nXpos, nYpos, &nXpos, &nYpos);
		if (nItemIdx == 0)
			break;
		if (item_task == Item[nItemIdx].GetGenre() || Item[nItemIdx].IsBound())
			continue;
		ItemSet.m_sLoseItemFromEquipmentRoom[nPos].nIdx = nItemIdx;
		ItemSet.m_sLoseItemFromEquipmentRoom[nPos].nPlace = pos_equiproom;
		ItemSet.m_sLoseItemFromEquipmentRoom[nPos].nX = nXpos;
		ItemSet.m_sLoseItemFromEquipmentRoom[nPos].nY = nYpos;
		nPos++;
	}
	if (nPos == 0)
		return;

	KMapPos			sMapPos;
	int				nSelect;
	int				nObj;
	KObjItemInfo	sInfo;

	for (int i = 0; i < nPos; i++)
	{
		if (g_Random(100) >= nRate)
			continue;
		nItemIdx = ItemSet.m_sLoseItemFromEquipmentRoom[i].nIdx;
		Player[m_PlayerIdx].GetAboutPos(&sMapPos);
		// 丢弃
		if (Remove(nItemIdx))
		{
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
				Object[nObj].SetItemBelong(-1);
			}

			SHOW_MSG_SYNC	sMsg;
			sMsg.ProtocolType = s2c_msgshow;
			sMsg.m_wMsgID = enumMSG_ID_DEATH_LOSE_ITEM;
			sMsg.m_wLength = sizeof(SHOW_MSG_SYNC) - 1 - sizeof(LPVOID) + sizeof(sInfo.m_szName);
			sMsg.m_lpBuf = new BYTE[sMsg.m_wLength + 1];
			memcpy(sMsg.m_lpBuf, &sMsg, sizeof(SHOW_MSG_SYNC) - sizeof(LPVOID));
			memcpy((char*)sMsg.m_lpBuf + sizeof(SHOW_MSG_SYNC) - sizeof(LPVOID), sInfo.m_szName, sizeof(sInfo.m_szName));
			g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, sMsg.m_lpBuf, sMsg.m_wLength + 1);
		}
	}
}
#endif

#ifdef _SERVER
//-------------------------------------------------------------------------------
//	功能：丢失一个穿在身上的装备(马不会掉)
//-------------------------------------------------------------------------------
void	KItemList::AutoLoseEquip()
{
#ifndef defEQUIP_POWER
	int		i, nPos = 0;

	for (i = 0; i < itempart_num; i++)
	{
		if (m_EquipItem[i] <= 0 || Item[m_EquipItem[i]].IsBound())
			continue;
		if (i == itempart_horse)
			continue;
		ItemSet.m_sLoseEquipItem[nPos].nIdx = m_EquipItem[i];
		ItemSet.m_sLoseEquipItem[nPos].nPlace = nPos;
		nPos++;
	}
	if (nPos == 0)
		return;

	int		nSelect = g_Random(nPos);
#endif

#ifdef defEQUIP_POWER
	int		i, nPos = 0, nTotalPower = 0;

	for (i = 0; i < itempart_num; i++)
	{
		if (m_EquipItem[i] <= 0 || Item[m_EquipItem[i]].IsBound())
			continue;
		nTotalPower += g_nEquipPower[i];
		ItemSet.m_sLoseEquipItem[nPos].nIdx = m_EquipItem[i];
		ItemSet.m_sLoseEquipItem[nPos].nPlace = nPos;
		ItemSet.m_sLoseEquipItem[nPos].nX = nTotalPower;	// nX 借用一下
		nPos++;
	}
	if (nTotalPower == 0)
		return;
	int		nSelect = g_Random(nTotalPower);
	for (i = 0; i < nPos; i++)
	{
		if (ItemSet.m_sLoseEquipItem[i].nX > nSelect)
		{
			nSelect = i;
			break;
		}
	}
	if (i >= nPos)
		return;
#endif

	int			 nItemIdx;
	KMapPos		sMapPos;

	nItemIdx = ItemSet.m_sLoseEquipItem[nSelect].nIdx;
	Player[m_PlayerIdx].GetAboutPos(&sMapPos);
	if (Remove(nItemIdx))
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
			Object[nObj].SetItemBelong(-1);
		}

		SHOW_MSG_SYNC	sMsg;
		sMsg.ProtocolType = s2c_msgshow;
		sMsg.m_wMsgID = enumMSG_ID_DEATH_LOSE_ITEM;
		sMsg.m_wLength = sizeof(SHOW_MSG_SYNC) - 1 - sizeof(LPVOID) + sizeof(sInfo.m_szName);
		sMsg.m_lpBuf = new BYTE[sMsg.m_wLength + 1];
		memcpy(sMsg.m_lpBuf, &sMsg, sizeof(SHOW_MSG_SYNC) - sizeof(LPVOID));
		memcpy((char*)sMsg.m_lpBuf + sizeof(SHOW_MSG_SYNC) - sizeof(LPVOID), sInfo.m_szName, sizeof(sInfo.m_szName));
		g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, sMsg.m_lpBuf, sMsg.m_wLength + 1);
	}
}
#endif

#ifndef _SERVER
//-------------------------------------------------------------------------------
//	功能：
//-------------------------------------------------------------------------------
int		KItemList::GetSameDetailItemNum(int nImmediatePos)
{
	if (nImmediatePos < 0 || nImmediatePos >= IMMEDIACY_ROOM_WIDTH * IMMEDIACY_ROOM_HEIGHT)
		return 0;
	int		nIdx = m_Room[room_immediacy].FindItem(nImmediatePos, 0);
	if (nIdx <= 0)
		return 0;
	return m_Room[room_equipment].CalcSameDetailType(Item[nIdx].GetGenre(), Item[nIdx].GetDetailType()) + 1;
}
#endif
#ifdef _SERVER
void KItemList::Abrade(int nType)
{
	BOOL bBroken = FALSE;
	for (int i = 0; i < itempart_num; i++)
	{
		int nItemIdx = m_EquipItem[i];
		if (nItemIdx <= 0 || nItemIdx >= MAX_ITEM)
			continue;
		int nOldDur = Item[nItemIdx].GetDurability();
		if (nOldDur <= 0)
			continue;
		int nDur = Item[nItemIdx].Abrade(ItemSet.GetAbradeRange(nType, i));
		if (nDur < 0 || nOldDur == nDur)
			continue;
		// 新客户端支持0耐久装备，不能沿用旧版损毁即删除物品的行为。
		ITEM_DURABILITY_CHANGE sIDC;
		sIDC.ProtocolType = s2c_itemdurabilitychange;
		sIDC.dwItemID = Item[nItemIdx].GetID();
		sIDC.nChange = nDur - nOldDur;
		if (g_pServer && Player[m_PlayerIdx].m_nNetConnectIdx >= 0)
			g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, &sIDC, sizeof(sIDC));
		if (nDur == 0)
			bBroken = TRUE;
		Player[m_PlayerIdx].m_ulLastSaveTime = 0;
	}
	if (bBroken)
	{
		Player[m_PlayerIdx].UpdataCurData();
		Player[m_PlayerIdx].SetNpcDamageAttrib();
		Player[m_PlayerIdx].ActivePetRepair();
	}
}
#endif

#ifdef _SERVER
int KItemList::CountNormalItem(int nGenre, int nDetail, int nParticular, int nLevel, BOOL bQuick)
{
	int nCount = 0;
	for (PlayerItem* p = GetFirstItem(); p; p = GetNextItem())
	{
		if (!IsBagItemPlace(p->nPlace) && (!bQuick || p->nPlace != pos_immediacy))
			continue;
		KItem& Data = Item[p->nIdx];
		if (Data.GetGenre() == nGenre && Data.GetDetailType() == nDetail &&
			Data.GetParticular() == nParticular && Data.GetLevel() == nLevel)
			nCount += Data.GetStackCount();
	}
	return nCount;
}

BOOL KItemList::ConsumeItem(int nIdx, int nCount, BOOL bStorage)
{
	if (nIdx <= 0 || nIdx >= MAX_ITEM || nCount <= 0)
		return FALSE;
	BOOL bOwned = FALSE;
	for (PlayerItem* p = GetFirstItem(); p; p = GetNextItem())
	{
		if (p->nIdx == nIdx && (IsBagItemPlace(p->nPlace) || p->nPlace == pos_immediacy ||
			(bStorage && StoreBoxPageFromPlace(p->nPlace) >= 0)))
		{
			bOwned = TRUE;
			break;
		}
	}
	if (!bOwned || Item[nIdx].GetStackCount() < nCount)
		return FALSE;
	int nLeft = Item[nIdx].GetStackCount() - nCount;
	if (nLeft > 0)
	{
		if (!Item[nIdx].SetStackCount(nLeft))
			return FALSE;
		SyncItemCount(nIdx);
		return TRUE;
	}
	if (!Remove(nIdx))
		return FALSE;
	ItemSet.Remove(nIdx);
	return TRUE;
}

BOOL KItemList::ConsumeNormalItem(int nGenre, int nDetail, int nParticular, int nLevel, int nCount, BOOL bQuick)
{
	if (nCount <= 0 || CountNormalItem(nGenre, nDetail, nParticular, nLevel, bQuick) < nCount)
		return FALSE;
	int Indices[MAX_PLAYER_ITEM];
	int nItems = 0;
	for (PlayerItem* p = GetFirstItem(); p; p = GetNextItem())
	{
		if (!IsBagItemPlace(p->nPlace) && (!bQuick || p->nPlace != pos_immediacy))
			continue;
		KItem& Data = Item[p->nIdx];
		if (Data.GetGenre() == nGenre && Data.GetDetailType() == nDetail &&
			Data.GetParticular() == nParticular && Data.GetLevel() == nLevel)
			Indices[nItems++] = p->nIdx;
	}
	for (int i = 0; i < nItems && nCount > 0; i++)
	{
		int nTake = Item[Indices[i]].GetStackCount();
		if (nTake > nCount)
			nTake = nCount;
		if (!ConsumeItem(Indices[i], nTake))
			return FALSE;
		nCount -= nTake;
	}
	return nCount == 0;
}
#endif

#ifdef _SERVER
static void ReforgeMessage(int nPlayer, const char* pszMessage)
{
	PLAYER_SCRIPTACTION_SYNC Info;
	memset(&Info, 0, sizeof(Info));
	Info.m_bUIId = UI_MSGINFO;
	Info.m_bParam2 = 1;
	g_StrCpyLen(Info.m_pContent, pszMessage, sizeof(Info.m_pContent));
	Info.m_nBufferLen = strlen(Info.m_pContent);
	Player[nPlayer].DoScriptAction(&Info);
}


int KItemList::InventoryRoomFromPlace(int nPlace)
{
	if (nPlace == pos_equiproom) return room_equipment;
	if (nPlace == pos_equipment2) return room_equipment2;
	int nPage = StoreBoxPageFromPlace(nPlace);
	if (nPage == 0) return room_repository;
	return nPage > 0 ? room_storepage2 + nPage - 1 : -1;
}

int KItemList::GetCopperCashCount()
{
	int nCount = 0;
	for (int nList = m_UseIdx.GetNext(0); nList; nList = m_UseIdx.GetNext(nList))
	{
		KItem& Data = Item[m_Items[nList].nIdx];
		if (IsBagItemPlace(m_Items[nList].nPlace) && Data.GetGenre() == item_task &&
			Data.GetDetailType() == 47)
			nCount += Data.GetStackCount();
	}
	return nCount;
}

int KItemList::ReforgeItem(int nIdx, int nParticular, int nLevel, int nCostGenre,
	int nCostDetail, int nCostParticular, int nCostLevel, int nMaterialCount, int nCopperCount)
{
	int nBase, nLuckMin, nLuckMax;
	int nList = FindSame(nIdx);
	if (!nList || !IsBagItemPlace(m_Items[nList].nPlace) || m_Hand ||
		Player[m_PlayerIdx].CheckTrading() || Item[nIdx].GetGenre() != item_equip ||
		nMaterialCount <= 0 || nCopperCount <= 0 || nMaterialCount > 1000 || nCopperCount > 100000 ||
		!ItemGen.GetReforgeRule(&nBase, &nLuckMin, &nLuckMax))
	{
		ReforgeMessage(m_PlayerIdx, "当前无法重铸，请放下鼠标物品并确认装备位于背包中。 ");
		return -1;
	}
	KItem& Source = Item[nIdx];
	const KBASICPROP_EQUIPMENT* pTarget = ItemGen.GetEquipmentTemplate(Source.GetDetailType(),
		nParticular, nLevel, Source.m_GeneratorParam.nVersion);
	if (!pTarget)
	{
		ReforgeMessage(m_PlayerIdx, "没有找到对应的原始重铸装备资源，本次不扣费。");
		return -1;
	}
	BOOL bFull = TRUE;
	for (int i = 0; i < 10; i++)
	{
		if (Source.m_aryBaseAttrib[i].nValue[0] < pTarget->m_aryPropBasic[i].sRange.nMax)
			bFull = FALSE;
	}
	if (bFull)
	{
		ReforgeMessage(m_PlayerIdx, "该装备属性已经全满，无需再次重铸，本次不扣费。");
		return -1;
	}
	BOOL bMaterial = CountNormalItem(nCostGenre, nCostDetail, nCostParticular, nCostLevel) >= nMaterialCount;
	if (!bMaterial && GetCopperCashCount() < nCopperCount)
	{
		ReforgeMessage(m_PlayerIdx, "重铸材料及替代铜钱不足，本次不扣费。");
		return -1;
	}
	int nLuck = Source.m_btReforgeLuck + nLuckMin + g_Random(nLuckMax - nLuckMin + 1);
	if (nLuck > 100)
		nLuck = 100;
	int nRate = nBase + nLuck;
	if (nRate > 100)
		nRate = 100;
	BOOL bSuccess = nRate == 100 || g_Random(100) < nRate;
	KItem Result;
	if (!ItemGen.PrepareReforge(Source, nParticular, nLevel, bSuccess, nRate == 100, &Result))
	{
		ReforgeMessage(m_PlayerIdx, "装备属性无法按原资源完整还原，本次不扣费，请联系管理员查看日志。");
		return -1;
	}
	// 全部校验和结果生成完成后才进入扣费阶段。背包操作在同一游戏线程顺序执行。
	if (bMaterial)
	{
		if (!ConsumeNormalItem(nCostGenre, nCostDetail, nCostParticular, nCostLevel, nMaterialCount))
			return -1;
	}
	else
	{
		int nLeft = nCopperCount;
		int nCosts[MAX_PLAYER_ITEM];
		int nCostsCount = 0;
		for (int n = m_UseIdx.GetNext(0); n; n = m_UseIdx.GetNext(n))
		{
			int nItem = m_Items[n].nIdx;
			if (IsBagItemPlace(m_Items[n].nPlace) && Item[nItem].GetGenre() == item_task &&
				Item[nItem].GetDetailType() == 47)
				nCosts[nCostsCount++] = nItem;
		}
		for (int n = 0; n < nCostsCount && nLeft; n++)
		{
			int nTake = Item[nCosts[n]].GetStackCount();
			if (nTake > nLeft)
				nTake = nLeft;
			if (!ConsumeItem(nCosts[n], nTake))
				return -1;
			nLeft -= nTake;
		}
		GAME_CURRENCY_NOTICE_SYNC Notice;
		memset(&Notice, 0, sizeof(Notice));
		Notice.ProtocolType = 0xCC;
		Notice.Currency = 1;
		Notice.Amount = nCopperCount;
		g_pServer->PackDataToClient(Player[m_PlayerIdx].m_nNetConnectIdx, &Notice, sizeof(Notice));
	}
	// 同时只保留当前一件装备的幸运值，切换后旧件清零；元数据随物品存档。
	for (int n = m_UseIdx.GetNext(0); n; n = m_UseIdx.GetNext(n))
		Item[m_Items[n].nIdx].m_btReforgeLuck = 0;
	Result.m_btReforgeLuck = bSuccess ? 0 : nLuck;
	Item[nIdx] = Result;
	SyncItem(nIdx, TRUE);
	char szMessage[180];
	sprintf(szMessage, "本次重铸成功率%d%%，%s；当前幸运值%d。", nRate,
		bSuccess ? (nRate == 100 ? "重铸成功，属性全满" : "重铸成功，属性提升") : "魔法属性保持不变",
		Result.m_btReforgeLuck);
	ReforgeMessage(m_PlayerIdx, szMessage);
	g_DebugLog("[Reforge] player=%s item=%lu target=%d,%d,%d cost=%s:%d rate=%d success=%d luck=%d seed=%u",
		Player[m_PlayerIdx].m_PlayerName, Result.GetID(), Result.GetDetailType(), nParticular, nLevel,
		bMaterial ? "material" : "copper", bMaterial ? nMaterialCount : nCopperCount, nRate,
		bSuccess, Result.m_btReforgeLuck, Result.m_GeneratorParam.uRandomSeed);
	return bSuccess ? 1 : 0;
}
#endif

#ifdef _SERVER
int KItemList::CompoundItems(const GAME_COMPOUND_ITEM_POS* pPositions, int nCount, int nSocket, int nParameter)
{
	if (!pPositions || nCount != MAX_SCRIPT_SELECTED_ITEMS ||
		!Player[m_PlayerIdx].CanCompoundItems())
		return -1;
	int Indices[MAX_SCRIPT_SELECTED_ITEMS] = {0};
	int nItems = 0;
	for (int i = 0; i < nCount; i++)
	{
		const GAME_COMPOUND_ITEM_POS& Pos = pPositions[i];
		if (Pos.Place == 0 && Pos.X == 0 && Pos.Y == 0)
			continue;
		if (!IsBagItemPlace(Pos.Place) ||
			!Player[m_PlayerIdx].IsInventoryPosition(Pos.Place, Pos.X, Pos.Y, 1, 1))
			return -1;
		int nItem = 0;
		for (int n = m_UseIdx.GetNext(0); n; n = m_UseIdx.GetNext(n))
		{
			if (m_Items[n].nPlace == Pos.Place && m_Items[n].nX == Pos.X && m_Items[n].nY == Pos.Y)
			{
				nItem = m_Items[n].nIdx;
				break;
			}
		}
		if (nItem <= 0 || nItem >= MAX_ITEM ||
			Item[nItem].m_GeneratorParam.nVersion != g_SubWorldSet.GetGameVersion())
			return -1;
		for (int j = 0; j < nItems; j++)
		{
			if (Indices[j] == nItem)
				return -1;
		}
		Indices[nItems++] = nItem;
	}
	// 协议入口只核实本次提交的真实物品；费用、配方、概率和奖励由NPC脚本决定。
	KPlayer& Role = Player[m_PlayerIdx];
	KNpcScriptSelection Selection(m_PlayerIdx, Indices, nItems, nSocket, nParameter);
	if (!Selection.IsValid())
		return -1;
	int nResult = -1;
	{
		KNpcScriptTransaction Transaction(m_PlayerIdx);
		if (Role.ExecuteScript(Role.m_dwCompoundScriptID, Role.m_szCompoundFunction, 0) &&
			!Transaction.HasFailed() && Selection.GetResult() >= 0)
		{
			nResult = Selection.GetResult();
			Transaction.Commit();
		}
	}
	return nResult;
}
#endif

#ifdef _SERVER
// Build both resulting inventories without changing live ownership or sending packets.
// Existing item instances move intact: seeds, stack counts, durability, binding and sockets.
BOOL KItemList::CommitTrade(KItemList& Other)
{
	KItemList* Lists[2] = {this, &Other};
	struct State
	{
		std::vector<PlayerItem> Entries;
		std::vector<int> Bag[2];
		int Money;
	};
	State Before[2], After[2];
	std::vector<BYTE> SaveData[2];
	std::vector<int> Offered[2];
	const int Rooms[2] = {room_equipment, room_equipment2};
	const int Places[2] = {pos_equiproom, pos_equipment2};
	for (int side = 0; side < 2; side++)
	{
		KItemList& List = *Lists[side];
		if (List.m_Hand || Player[List.m_PlayerIdx].m_uMustSave != SAVE_IDLE ||
			!Player[List.m_PlayerIdx].CheckTrading() ||
			Player[List.m_PlayerIdx].m_cTrade.m_nTradeDest != Lists[1 - side]->m_PlayerIdx ||
			!Player[List.m_PlayerIdx].CanTradeWith(Lists[1 - side]->m_PlayerIdx))
			return FALSE;
		Before[side].Entries.assign(List.m_Items, List.m_Items + MAX_PLAYER_ITEM);
		Before[side].Money = List.GetEquipmentMoney();
		for (int page = 0; page < 2; page++)
		{
			KInventory& Bag = List.m_Room[Rooms[page]];
			if (!Bag.m_pArray) return FALSE;
			Before[side].Bag[page].assign(Bag.m_pArray, Bag.m_pArray + Bag.m_nWidth * Bag.m_nHeight);
		}
		After[side] = Before[side];
		SaveData[side].resize(sizeof(Player[List.m_PlayerIdx].m_SaveBuffer));
		for (int i = 1; i < MAX_PLAYER_ITEM; i++)
		{
			const PlayerItem& Entry = List.m_Items[i];
			if (!Entry.nIdx || Entry.nPlace != pos_traderoom) continue;
			int item = Entry.nIdx;
			if (item <= 0 || item >= MAX_ITEM || !Item[item].GetID() ||
				!Item[item].CanTrade() ||
				Lists[1 - side]->FindSame(item) ||
				List.m_Room[room_trade].FindItem(Entry.nX, Entry.nY) != item)
				return FALSE;
			Offered[side].push_back(item);
			ZeroMemory(&After[side].Entries[i], sizeof(PlayerItem));
		}
	}
	for (int side = 0; side < 2; side++)
	{
		KItemList& List = *Lists[side];
		int own = List.GetMoney(room_trade);
		int incoming = Lists[1 - side]->GetMoney(room_trade);
		__int64 money = (__int64)Before[side].Money - own + incoming;
		if (own < 0 || own > Before[side].Money || incoming < 0 || money < 0 || money > 0x7fffffff)
			return FALSE;
		After[side].Money = (int)money;
		for (size_t n = 0; n < Offered[1 - side].size(); n++)
		{
			int item = Offered[1 - side][n];
			int slot = 1;
			while (slot < MAX_PLAYER_ITEM && After[side].Entries[slot].nIdx) slot++;
			if (slot == MAX_PLAYER_ITEM) return FALSE;
			BOOL placed = FALSE;
			for (int page = 0; page < 2 && !placed; page++)
			{
				KInventory& Bag = List.m_Room[Rooms[page]];
				int width = Item[item].GetWidth(), height = Item[item].GetHeight();
				for (int y = 0; y <= Bag.m_nHeight - height && !placed; y++)
					for (int x = 0; x <= Bag.m_nWidth - width && !placed; x++)
					{
						if (!Player[List.m_PlayerIdx].IsInventoryPosition(Places[page], x, y, width, height))
							continue;
						BOOL empty = TRUE;
						for (int dy = 0; dy < height && empty; dy++)
							for (int dx = 0; dx < width; dx++)
								if (After[side].Bag[page][(y + dy) * Bag.m_nWidth + x + dx]) empty = FALSE;
						if (!empty) continue;
						for (int dy = 0; dy < height; dy++)
							for (int dx = 0; dx < width; dx++)
								After[side].Bag[page][(y + dy) * Bag.m_nWidth + x + dx] = item;
						PlayerItem& Entry = After[side].Entries[slot];
						Entry.nIdx = item; Entry.nPlace = Places[page]; Entry.nX = x; Entry.nY = y;
						placed = TRUE;
					}
			}
			if (!placed) return FALSE;
		}
	}
	// No allocation or packet emission in the application step. On serialization failure,
	// apply the complete previous state to BOTH sides before returning failure.
	for (int attempt = 0; attempt < 2; attempt++)
	{
		State* States = attempt == 0 ? After : Before;
		for (int side = 0; side < 2; side++)
		{
			KItemList& List = *Lists[side];
			for (int i = 1; i < MAX_PLAYER_ITEM; i++)
			{
				if (List.m_Items[i].nIdx && !States[side].Entries[i].nIdx)
				{
					List.m_UseIdx.Remove(i); List.m_FreeIdx.Insert(i);
				}
				else if (!List.m_Items[i].nIdx && States[side].Entries[i].nIdx)
				{
					List.m_FreeIdx.Remove(i); List.m_UseIdx.Insert(i);
				}
			}
			memcpy(List.m_Items, &States[side].Entries[0], sizeof(List.m_Items));
			for (int page = 0; page < 2; page++)
				memcpy(List.m_Room[Rooms[page]].m_pArray, &States[side].Bag[page][0],
					States[side].Bag[page].size() * sizeof(int));
			List.m_Room[room_equipment].SetMoney(States[side].Money);
		}
		if (attempt == 1) return FALSE;
		if (Player[m_PlayerIdx].UpdateDBPlayerInfo(&SaveData[0][0]) == 1 &&
			Player[Other.m_PlayerIdx].UpdateDBPlayerInfo(&SaveData[1][0]) == 1)
		{
			for (int side = 0; side < 2; side++)
				memcpy(Player[Lists[side]->m_PlayerIdx].m_SaveBuffer, &SaveData[side][0],
					SaveData[side].size());
			m_Room[room_trade].Clear(); Other.m_Room[room_trade].Clear();
			return TRUE;
		}
	}
	return FALSE;
}

void KItemList::SyncTradeInventory()
{
	// 88 restores/closes the client's trade backup first. Refresh every bag entry so
	// second-page positions and mouse operations agree with the authoritative state.
	for (int n = m_UseIdx.GetNext(0); n; n = m_UseIdx.GetNext(n))
		if (IsBagItemPlace(m_Items[n].nPlace) || m_Items[n].nPlace == pos_hand)
			SyncItem(m_Items[n].nIdx, TRUE);
	SendMoneySync();
}
#endif
