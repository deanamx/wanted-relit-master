#pragma once

class CHudCompass : public CHudBase
{
public:
	bool Init();
	bool VidInit();
	bool Draw(float time);

	bool MsgFunc_Compass(const char* pszName, int iSize, void* pbuf);
	bool MsgFunc_Herbs(const char* pszName, int iSize, void* pbuf);
	bool MsgFunc_Crosshair(const char* pszName, int iSize, void* pbuf);
	bool MsgFunc_Telegram(const char* pszName, int iSize, void* pbuf);
	bool MsgFunc_Counter(const char* pszName, int iSize, void* pbuf);
	bool MsgFunc_Cinematic(const char* pszName, int iSize, void* pbuf);
	bool MsgFunc_Tracker(const char* pszName, int iSize, void* pbuf);

	void TelegramDraw();
	void Fader(float& fade, int& a);
	void DrawBar(int xmin, int ymin, int xmax, int ymax);
	void DrawNPCMarker(Vector worldPos);

private:
	int m_iHerbs;
	HSPRITE m_hHerbs;
	Rect m_rcHerbs;
	float m_iPunchAngle;
	int m_iType;
	int m_iHunger;
	int m_iThirst;
	std::string m_sName;
	int m_iJuice;
	float m_fFadeHunger;
	float m_fFadeThirst;
	HSPRITE m_hHunger;
	Rect m_rcHunger;
	HSPRITE m_hThirst;
	Rect m_rcThirst;
	float m_iTelegramStart;
	float m_iTelegramEnd;
	float m_iTelegramCurrent;
	std::string m_ccImage;
	HSPRITE m_hTelegram;
	Rect m_rcTelegram;
	int m_iOxy;
	HSPRITE m_hOxy;
	Rect m_rcOxy;
	int m_iCounter;
	int m_iCounterLimit;
	int m_iCinematic;

#define MAX_NPCS 32
	Vector g_NPCPos[MAX_NPCS];
	int g_iNPCCount = 0;
};