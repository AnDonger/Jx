#ifndef	KSubWorldSetH
#define	KSubWorldSetH

#include "KTimer.h"
#ifndef _SERVER
#include "KMapMusic.h"
#else
#include "KSubWorld.h"

#endif

class CORE_API KSubWorldSet
{
public:
	int		m_nLoopRate;		// 循环帧数
	
#ifndef _SERVER
	KMapMusic	m_cMusic;
#endif
private:
	KTimer	m_Timer;			// 计时器
	int		m_nGameVersion;
#ifndef _SERVER
	DWORD	m_dwPing;
#endif
public:
	KSubWorldSet();
	BOOL	Load(LPSTR szFileName);
	int		SearchWorld(DWORD dwID);
	void	MainLoop();
	void	MessageLoop();
	BOOL	SendMessage(int nSubWorldID, DWORD	dwMsgType, int nParam1 = 0, int nParam2 = 0, int nParam3 = 0);
	int		GetGameTime(){return m_nLoopRate;};
	int		GetGameVersion() { return m_nGameVersion; }
	void	Close();
// Server上才有的几个方法
#ifdef _SERVER
	struct WANXIAN_SCHEDULE_SLOT
	{
		int nElement;		// 0=Tu, 1=Shui, 2=Huo, 3=Feng, 4=Huan
		int nWeekdayMask;	// bitmask bits 1..7 (1=Mon .. 7=Sun)
		int nStartMinute;	// 0..1439
		int nLastReviewStamp;
		int nLastOpenStamp;
	};
	enum { MAX_WANXIAN_SCHEDULE_SLOTS = 64 };
	WANXIAN_SCHEDULE_SLOT m_WanXianSlots[MAX_WANXIAN_SCHEDULE_SLOTS];
	int		m_nWanXianSlotCount;
	BOOL	m_bWanXianEnabled;
	int		m_nWanXianLeadMinutes;
	int		m_nWanXianPrepMinutes;
	int		m_nWanXianFightMinutes;
	int		m_nWanXianHuanStartIndex;
	DWORD	m_dwLastWanXianCheckTick;
	int		m_nLastWanXianMinuteKey;
	void	GetRevivalPosFromId(DWORD dwSubWorldId, int nRevivalId, POINT* pPos);
	void	LoadWanXianSchedule();
	void	ActivateWanXianSchedule();
	int		TriggerWanXianScheduleAt(int nWeekDay1To7, int nHour, int nMinute, int nDateYmd);
#endif
// Client上才有的几个方法
#ifndef _SERVER
	void	SetPing(DWORD dwTimer) { m_dwPing = dwTimer; }
	DWORD	GetPing() { return m_dwPing; }
	void	Paint();
#endif
};
extern CORE_API KSubWorldSet g_SubWorldSet;
#endif
