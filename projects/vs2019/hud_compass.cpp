#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "triangleapi.h"
#include "pm_defs.h"
#include "event_api.h"

//#include "vgui_TeamFortressViewport.h"
#include <iostream>
#include <string>

DECLARE_MESSAGE(m_Compass, Compass)
DECLARE_MESSAGE(m_Compass, Herbs)
DECLARE_MESSAGE(m_Compass, Crosshair)
DECLARE_MESSAGE(m_Compass, Telegram)
DECLARE_MESSAGE(m_Compass, Counter)
DECLARE_MESSAGE(m_Compass, Cinematic)
DECLARE_MESSAGE(m_Compass, Tracker)

bool CHudCompass::Init()
{
	HOOK_MESSAGE(Compass);
	HOOK_MESSAGE(Herbs);
	HOOK_MESSAGE(Crosshair);
	HOOK_MESSAGE(Telegram);
	HOOK_MESSAGE(Counter);
	HOOK_MESSAGE(Cinematic);
	HOOK_MESSAGE(Tracker);

	gHUD.AddHudElem(this);
	return true;
}

bool CHudCompass::VidInit()
{
	m_iHerbs = 0;
	m_hHerbs = gHUD.GetSpriteIndex("item_herbs");
	m_rcHerbs = gHUD.GetSpriteRect(m_hHerbs);
	m_iPunchAngle = 0;
	m_iType = 0;
	m_iHunger = 0;
	m_iThirst = 0;
	m_hHunger = gHUD.GetSpriteIndex("hunger");
	m_rcHunger = gHUD.GetSpriteRect(m_hHunger);
	m_hThirst = gHUD.GetSpriteIndex("thirst");
	m_rcThirst = gHUD.GetSpriteRect(m_hThirst);
	m_iTelegramStart = 0;
	m_iTelegramEnd = 0;
	m_iTelegramCurrent = 0;
	m_hTelegram = 0;
	m_fFadeHunger = 0;
	m_fFadeThirst = 0;
	m_iOxy = 0;
	m_hOxy = gHUD.GetSpriteIndex("dmg_drown");
	m_rcOxy = gHUD.GetSpriteRect(m_hOxy);
	m_iCounter = 0;
	m_iCounterLimit = 0;
	m_iCinematic = 0;
	Vector g_NPCPos[MAX_NPCS];
	int g_iNPCCount = 0;
	m_iJuice = 0;
	return true;
}

bool CHudCompass::MsgFunc_Compass(const char* pszName, int iSize, void* pbuf)
{
	m_iFlags |= HUD_ACTIVE;
	BEGIN_READ(pbuf, iSize);
	return true;
}

bool CHudCompass::MsgFunc_Herbs(const char* pszName, int iSize, void* pbuf)
{
	m_iFlags |= HUD_ACTIVE;
	BEGIN_READ(pbuf, iSize);
	m_iHerbs = READ_BYTE();
	m_iOxy = READ_BYTE();
	return true;
}

bool CHudCompass::MsgFunc_Crosshair(const char* pszName, int iSize, void* pbuf)
{
	m_iFlags |= HUD_ACTIVE;
	BEGIN_READ(pbuf, iSize);
	m_iPunchAngle = READ_LONG();
	m_iType = READ_BYTE();

	int hunger = READ_SHORT();
	if (hunger != m_iHunger)
	{
		m_fFadeHunger = FADE_TIME;
		m_iHunger = hunger;
	}

	int thirst = READ_SHORT();
	if (thirst != m_iThirst)
	{
		m_fFadeThirst = FADE_TIME;
		m_iThirst = thirst;
	}

	m_sName = READ_STRING();
	m_iJuice = READ_BYTE();

	return true;
}

bool CHudCompass::MsgFunc_Telegram(const char* pszName, int iSize, void* pbuf)
{
	m_iFlags |= HUD_ACTIVE;
	BEGIN_READ(pbuf, iSize);
	m_iTelegramStart = READ_FLOAT();
	m_iTelegramEnd = READ_FLOAT();
	m_iTelegramCurrent = READ_FLOAT();
	m_ccImage = READ_STRING();
	return true;
}

bool CHudCompass::MsgFunc_Counter(const char* pszName, int iSize, void* pbuf)
{
	m_iFlags |= HUD_ACTIVE;
	BEGIN_READ(pbuf, iSize);
	m_iCounter = READ_BYTE();
	m_iCounterLimit = READ_BYTE();
	return true;
}

bool CHudCompass::MsgFunc_Cinematic(const char* pszName, int iSize, void* pbuf)
{
	m_iFlags |= HUD_ACTIVE;
	BEGIN_READ(pbuf, iSize);
	m_iCinematic = READ_BYTE();
	return true;
}

bool CHudCompass::MsgFunc_Tracker(const char* pszName, int iSize, void* pbuf)
{
	BEGIN_READ(pbuf, iSize);

	g_iNPCCount = READ_BYTE();
	for (int i = 0; i < g_iNPCCount; i++)
	{
		g_NPCPos[i].x = READ_COORD();
		g_NPCPos[i].y = READ_COORD();
		g_NPCPos[i].z = READ_COORD();
	}

	return true;
}

bool CHudCompass::Draw(float flTime)
{
	TelegramDraw();

	if (m_iCinematic > 0)
	{
		int height = ScreenHeight / 25;
		DrawBar(0, 0, ScreenWidth, height);
		DrawBar(0, ScreenHeight - height, ScreenWidth, ScreenHeight);
	}

	if ((gHUD.m_iHideHUDDisplay & HIDEHUD_HEALTH) != 0 || !gHUD.HasSuit())
		return true;

	if (g_iNPCCount > 0)
	{
		for (int i = 0; i < g_iNPCCount; i++)
		{
			DrawNPCMarker(g_NPCPos[i]);
		}
	}

	int r, g, b;
	int a = 255;

	int x = ScreenWidth / 2; // position
	int y = ScreenHeight - gHUD.m_iFontHeight;

	const char *left, *center, *right;
	float yaw = gEngfuncs.GetLocalPlayer()->angles[1];
	if (yaw < 0)
		yaw += 360;

	if (yaw >= 337.5 || yaw < 22.5)
		left = "NW |", center = "N", right = "| NE";
	else if (yaw < 67.5)
		left = "W |", center = "NW", right = "| N";
	else if (yaw < 112.5)
		left = "SW |", center = "W", right = "| NW";
	else if (yaw < 157.5)
		left = "S |", center = "SW", right = "| W";
	else if (yaw < 202.5)
		left = "SE |", center = "S", right = "| SW";
	else if (yaw < 247.5)
		left = "E |", center = "SE", right = "| S";
	else if (yaw < 292.5)
		left = "NE |", center = "E", right = "| SE";
	else
		left = "N |", center = "NE", right = "| E";

	int offset = gHUD.m_iFontHeight * 2;

	UnpackRGB(r, g, b, RGB_REDISH);
	ScaleColors(r, g, b, a);
	gHUD.DrawHudString(x - offset, y, 0, left, r, g, b);

	UnpackRGB(r, g, b, RGB_YELLOWISH);
	ScaleColors(r, g, b, a);
	gHUD.DrawHudString(x, y, 0, center, r, g, b);

	UnpackRGB(r, g, b, RGB_REDISH);
	ScaleColors(r, g, b, a);
	gHUD.DrawHudString(x + offset, y, 0, right, r, g, b);

	y -= gHUD.m_iFontHeight;
	UnpackRGB(r, g, b, RGB_YELLOWISH);
	ScaleColors(r, g, b, a);
	gHUD.DrawHudNumberString(x, y, 0, 360 - yaw, r, g, b);

	if (m_iHerbs == 1)
	{
		x = (ScreenWidth / 2) - ((m_rcHerbs.right - m_rcHerbs.left) / 2);
		y = ScreenHeight * 3 / 4;

		a = (int)(fabs(sin(flTime * 5)) * 256.0);
		UnpackRGB(r, g, b, RGB_GREENISH);
		ScaleColors(r, g, b, a);

		SPR_Set(gHUD.GetSprite(m_hHerbs), r, g, b);
		SPR_DrawAdditive(0, x, y, &m_rcHerbs);
	}

	// Crosshair
	x = ScreenWidth / 2;
	y = ScreenHeight / 2;

	a = 255;

	if (m_iType == 0)
		UnpackRGB(r, g, b, RGB_YELLOWISH);
	else if (m_iType == 1)
		UnpackRGB(r, g, b, RGB_GREENISH);
	else if (m_iType == 2)
		UnpackRGB(r, g, b, RGB_REDISH);
	else if (m_iType == 3)
		r = 0, g = 255, b = 255;

	ScaleColors(r, g, b, a);
	int len = gHUD.m_iFontHeight / 2;
	int sho = len / 5;
	float pun = (m_iPunchAngle / -100) * gHUD.m_iFontHeight/ 2;
	if (pun <= 1)
		pun = 2;

	FillRGBA(x - sho, y - len - sho - pun, sho * 2, len, r, g, b, a); // up
	FillRGBA(x + pun + sho, y - sho, len, sho * 2, r, g, b, a);		  // right
	FillRGBA(x - sho, y + pun + sho, sho * 2, len, r, g, b, a);		  // down
	FillRGBA(x - len - pun - sho, y - sho, len, sho * 2, r, g, b, a); // left

	if (m_iType == 3)
	{
		y += gHUD.m_iFontHeight;
		char* text = "Extract juice";
		int length, height;
		gEngfuncs.pfnDrawConsoleStringLen(text, &length, &height);
		x = ScreenWidth / 2 - length / 2;
		gEngfuncs.pfnDrawString(x, y, text, r, g, b);

		y += gHUD.m_iFontHeight;
		char text2[64];
		sprintf(text2, "Juice left: %d", m_iJuice);
		gHUD.DrawHudString(x, y, 0, text2, r, g, b);
	}

	const char* name = m_sName.c_str();
	x = ScreenWidth / 2 - m_sName.size();
	y = ScreenHeight * 0.6f;
	gHUD.DrawHudString(x, y, 0, name, r, g, b);

	if (gEngfuncs.pfnGetCvarFloat("cl_allow_hunger_thirst") == 1)
	{
		//===========================
		// Hunger
		//===========================
		if (m_iHunger > 25)
			Fader(m_fFadeHunger, a);
		else
			a = 255;
		int hunger = m_iHunger;
		if (hunger > 25)
			hunger -= 25;
		else if (hunger < 0)
			hunger = 0;

		g = hunger * 255 / 100;
		r = 255 - g;
		b = 0;
		ScaleColors(r, g, b, a);

		int HealthWidth = gHUD.GetSpriteRect(gHUD.m_HUD_number_0).right - gHUD.GetSpriteRect(gHUD.m_HUD_number_0).left;
		int CrossWidth = gHUD.GetSpriteRect(m_hHunger).right - gHUD.GetSpriteRect(m_hHunger).left;

		y = ScreenHeight - gHUD.m_iFontHeight * 6;
		x = CrossWidth / 2;

		SPR_Set(gHUD.GetSprite(m_hHunger), r, g, b);
		SPR_DrawAdditive(0, x, y, &m_rcHunger);

		x = CrossWidth + HealthWidth / 2;
		x = gHUD.DrawHudNumber(x, y, DHN_3DIGITS | DHN_DRAWZERO, m_iHunger, r, g, b);
		x += HealthWidth / 2;

		int iHeight = gHUD.m_iFontHeight;
		int iWidth = (HealthWidth) / 10;
		FillRGBA(x, y, iWidth, iHeight, r, g, b, a);

		x += HealthWidth / 2;
		FillRGBA(x, y + (iHeight / 4), m_iHunger * (ScreenWidth / 500), iHeight / 2, r, g, b, a);

		//===========================
		// Thirst
		//===========================
		if (m_iThirst > 25)
			Fader(m_fFadeThirst, a);
		else
			a = 255;
		int thirst = m_iThirst;
		if (thirst > 25)
			thirst -= 25;
		else if (thirst < 0)
			thirst = 0;

		g = thirst * 255 / 100;
		r = 255 - g;
		b = 0;
		ScaleColors(r, g, b, a);

		y = ScreenHeight - gHUD.m_iFontHeight * 4.5f;
		x = CrossWidth / 2;

		SPR_Set(gHUD.GetSprite(m_hThirst), r, g, b);
		SPR_DrawAdditive(0, x, y, &m_rcThirst);

		x = CrossWidth + HealthWidth / 2;
		x = gHUD.DrawHudNumber(x, y, DHN_3DIGITS | DHN_DRAWZERO, m_iThirst, r, g, b);
		x += HealthWidth / 2;

		FillRGBA(x, y, iWidth, iHeight, r, g, b, a);

		x += HealthWidth / 2;
		FillRGBA(x, y + (iHeight / 4), m_iThirst * (ScreenWidth / 500), iHeight / 2, r, g, b, a);
	}
	// Oxy Meter
	if (m_iOxy > 0)
	{
		int oxy = m_iOxy;
		float percent = m_iOxy * 100 / 12;

		if (oxy > 3)
			oxy -= 3;
		else if (oxy < 0)
			oxy = 0;

		g = oxy * 255 / 13;
		r = 255 - g;
		b = 0;
		a = 255;

		x = ScreenWidth / 2;
		y = ScreenHeight * 0.75f;

		ScaleColors(r, g, b, a);
		gHUD.DrawCircular(x, y, (m_rcOxy.right - m_rcOxy.left) / 2, percent, r, g, b, a);

		x -= (m_rcOxy.right - m_rcOxy.left) / 2;
		y -= (m_rcOxy.bottom - m_rcOxy.top) / 2;
		SPR_Set(gHUD.GetSprite(m_hOxy), r, g, b);
		SPR_DrawAdditive(0, x, y, &m_rcOxy);
	}

	if (m_iCounter != m_iCounterLimit)
	{
		char text[128];
		sprintf(text, "Kill(s) left: %d / %d", m_iCounter, m_iCounterLimit);

		x = ScreenWidth / 2 - sizeof(text) / 2;
		y = ScreenHeight * 0.4f;
		a = 255;

		UnpackRGB(r, g, b, RGB_REDISH);
		ScaleColors(r, g, b, a);

		gHUD.DrawHudString(x, y, 0, text, r, g, b);
	}

	return true;
}

void CHudCompass::TelegramDraw()
{
	if (m_iTelegramCurrent > 0)
	{
		int xmin = ScreenWidth / 4;
		int ymin = ScreenHeight / 4;
		int xmax = ScreenWidth * 3 / 4;
		int ymax = ScreenHeight * 3 / 4;
		char sz[256];
		sprintf(sz, "sprites/telegram/%s.spr", m_ccImage.c_str());

		// setup
		gEngfuncs.pTriAPI->RenderMode(kRenderTransTexture);
		gEngfuncs.pTriAPI->Brightness(1);
		gEngfuncs.pTriAPI->Color4ub(255, 255, 255, 255);
		gEngfuncs.pTriAPI->CullFace(TRI_NONE);
		gEngfuncs.pTriAPI->SpriteTexture((struct model_s*)gEngfuncs.GetSpritePointer(SPR_Load(sz)), 0);

		// start drawing
		gEngfuncs.pTriAPI->Begin(TRI_QUADS);

		// top left
		gEngfuncs.pTriAPI->TexCoord2f(0, 0);
		gEngfuncs.pTriAPI->Vertex3f(xmin, ymin, 0);
		// bottom left
		gEngfuncs.pTriAPI->TexCoord2f(0, 1);
		gEngfuncs.pTriAPI->Vertex3f(xmin, ymax, 0);
		// bottom right
		gEngfuncs.pTriAPI->TexCoord2f(1, 1);
		gEngfuncs.pTriAPI->Vertex3f(xmax, ymax, 0);
		// top right
		gEngfuncs.pTriAPI->TexCoord2f(1, 0);
		gEngfuncs.pTriAPI->Vertex3f(xmax, ymin, 0);

		// end
		gEngfuncs.pTriAPI->End();
		gEngfuncs.pTriAPI->RenderMode(kRenderNormal);

		// BAR
		xmin = ScreenWidth / 4;
		ymin = ScreenHeight * 0.8f;
		xmax = xmin + (m_iTelegramCurrent * (ScreenWidth / 2) / m_iTelegramEnd);
		ymax = ScreenHeight * 0.81f;

		// setup
		gEngfuncs.pTriAPI->RenderMode(kRenderTransTexture);
		gEngfuncs.pTriAPI->Brightness(1);
		gEngfuncs.pTriAPI->Color4ub(255, 255, 255, 255);
		gEngfuncs.pTriAPI->CullFace(TRI_NONE);
		gEngfuncs.pTriAPI->SpriteTexture((struct model_s*)gEngfuncs.GetSpritePointer(SPR_Load("sprites/subtitle.spr")), 0);

		// start drawing
		gEngfuncs.pTriAPI->Begin(TRI_QUADS);

		// top left
		gEngfuncs.pTriAPI->TexCoord2f(0, 0);
		gEngfuncs.pTriAPI->Vertex3f(xmin, ymin, 0);
		// bottom left
		gEngfuncs.pTriAPI->TexCoord2f(0, 1);
		gEngfuncs.pTriAPI->Vertex3f(xmin, ymax, 0);
		// bottom right
		gEngfuncs.pTriAPI->TexCoord2f(1, 1);
		gEngfuncs.pTriAPI->Vertex3f(xmax, ymax, 0);
		// top right
		gEngfuncs.pTriAPI->TexCoord2f(1, 0);
		gEngfuncs.pTriAPI->Vertex3f(xmax, ymin, 0);

		// end
		gEngfuncs.pTriAPI->End();
		gEngfuncs.pTriAPI->RenderMode(kRenderNormal);

		// if (gViewPort)
		//	gViewPort->ShowVGUIMenu(MENU_TELEGRAM);
	}
}

void CHudCompass::Fader(float& fade, int& a)
{
	// Has health changed? Flash the health #
	if (0 != fade)
	{
		if (fade > FADE_TIME)
			fade = FADE_TIME;

		fade -= (gHUD.m_flTimeDelta * 20);
		if (fade <= 0)
		{
			a = 128;
			fade = 0;
		}

		// Fade the health number back to dim

		a = MIN_ALPHA + (fade / FADE_TIME) * 128;
	}
	else
		a = MIN_ALPHA;
}

void CHudCompass::DrawBar(int xmin, int ymin, int xmax, int ymax)
{
	// setup
	gEngfuncs.pTriAPI->RenderMode(kRenderNormal);
	gEngfuncs.pTriAPI->Brightness(1);
	gEngfuncs.pTriAPI->Color4ub(1, 1, 1, 255);
	gEngfuncs.pTriAPI->CullFace(TRI_NONE);
	gEngfuncs.pTriAPI->SpriteTexture((struct model_s*)gEngfuncs.GetSpritePointer(SPR_Load("sprites/subtitle.spr")), 0);

	// start drawing
	gEngfuncs.pTriAPI->Begin(TRI_QUADS);

	// top left
	gEngfuncs.pTriAPI->TexCoord2f(0, 0);
	gEngfuncs.pTriAPI->Vertex3f(xmin, ymin, 0);
	// bottom left
	gEngfuncs.pTriAPI->TexCoord2f(0, 1);
	gEngfuncs.pTriAPI->Vertex3f(xmin, ymax, 0);
	// bottom right
	gEngfuncs.pTriAPI->TexCoord2f(1, 1);
	gEngfuncs.pTriAPI->Vertex3f(xmax, ymax, 0);
	// top right
	gEngfuncs.pTriAPI->TexCoord2f(1, 0);
	gEngfuncs.pTriAPI->Vertex3f(xmax, ymin, 0);

	// end
	gEngfuncs.pTriAPI->End();
	gEngfuncs.pTriAPI->RenderMode(kRenderNormal);
}

void CHudCompass::DrawNPCMarker(Vector worldPos)
{
	Vector screen;

	if (gEngfuncs.pTriAPI->WorldToScreen(worldPos, screen))
		return; // behind camera

	int x = (screen.x * ScreenWidth / 2) + ScreenWidth / 2;
	int y = (-screen.y * ScreenHeight / 2) + ScreenHeight / 2;
	
	float dist = (worldPos - gHUD.m_vecOrigin).Length();

	int size = 24 - (int)(dist * 0.01f);
	if (size < 10)
		size = 10;
	if (size > 24)
		size = 24;

	int half = size / 2;
	int thickness = 2; // constant thickness (recommended)

	for (int i = -half; i <= half; i++)
	{
		pmtrace_t tr;
		gEngfuncs.pEventAPI->EV_PlayerTrace(
			gHUD.m_vecOrigin,
			worldPos,
			PM_STUDIO_IGNORE,
			-1,
			&tr);

		if (tr.fraction == 1.0f)
			continue; // show only when behind world

		int alpha = 100 * fabs(sin(gHUD.m_flTime * 4.0f));
		FillRGBA(x + i, y + i, thickness, thickness, 255, 0, 0, alpha);
		FillRGBA(x + i, y - i, thickness, thickness, 255, 0, 0, alpha);
	}
}