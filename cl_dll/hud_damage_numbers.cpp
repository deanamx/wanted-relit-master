#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "triangleapi.h"

DECLARE_MESSAGE(m_HudDamageNumbers, DmgNum)
DECLARE_MESSAGE(m_HudDamageNumbers, HitDir)

bool CHudDamageNumbers::Init()
{
	HOOK_MESSAGE(DmgNum);
	HOOK_MESSAGE(HitDir);
	memset(m_Numbers, 0, sizeof(m_Numbers));
	memset(m_Hits, 0, sizeof(m_Hits));
	gHUD.AddHudElem(this);
	return true;
}

bool CHudDamageNumbers::VidInit()
{
	memset(m_Numbers, 0, sizeof(m_Numbers));
	memset(m_Hits, 0, sizeof(m_Hits));
	return true;
}

bool CHudDamageNumbers::MsgFunc_DmgNum(const char* pszName, int iSize, void* pbuf)
{
	m_iFlags |= HUD_ACTIVE;
	BEGIN_READ(pbuf, iSize);
	int dmg = READ_SHORT();
	Vector pos;
	pos.x = READ_COORD();
	pos.y = READ_COORD();
	pos.z = READ_COORD();

	for (int i = 0; i < MAX_DAMAGE_NUMBERS; i++)
	{
		if (m_Numbers[i].amount == 0)
		{
			m_Numbers[i].amount = dmg;
			m_Numbers[i].pos = pos;
			m_Numbers[i].startTime = gHUD.m_flTime;

			break;
		}
	}

	return true;
}

bool CHudDamageNumbers::MsgFunc_HitDir(const char* pszName, int iSize, void* pbuf)
{
	m_iFlags |= HUD_ACTIVE;
	BEGIN_READ(pbuf, iSize);
	int dmg = READ_SHORT();
	Vector dir;
	dir.x = READ_COORD();
	dir.y = READ_COORD();
	dir.z = READ_COORD();

	for (int i = 0; i < 8; i++)
	{
		if (m_Hits[i].time <= 0)
		{
			m_Hits[i].dir = dir;
			m_Hits[i].damage = dmg;
			m_Hits[i].time = gHUD.m_flTime;
			break;
		}
	}

	return true;
}

bool CHudDamageNumbers::Draw(float time)
{
	for (int i = 0; i < MAX_DAMAGE_NUMBERS; i++)
	{
		dmg_num_t& d = m_Numbers[i];
		if (d.amount <= 0)
			continue;

		float t = time - d.startTime;
		if (t > 1.2f)
		{
			d.amount = 0;
			continue;
		}

		Vector p = d.pos;
		p.z += t * 24;

		Vector s;
		gEngfuncs.pTriAPI->WorldToScreen(p, s);
		if (s.z < 0)
			continue;

		int x = (int)((s.x + 1) * 0.5f * ScreenWidth);
		int y = (int)((1 - s.y) * 0.5f * ScreenHeight);
		int a = (int)((1.0f - t / 1.2f) * 255);

		char txt[16];
		sprintf(txt, "%d", d.amount);

		gHUD.DrawHudString(x, y, 0, txt, 255, 210, 160);
	}
	
	Vector fwd, right;
	gEngfuncs.pfnAngleVectors(gHUD.m_vecAngles, fwd, right, NULL);

	for (int i = 0; i < 8; i++)
	{
		hit_dir_t& h = m_Hits[i];
		if (h.time <= 0)
			continue;

		float t = time - h.time;
		if (t > 0.7f)
		{
			h.time = 0;
			continue;
		}

		float side = DotProduct(right, h.dir);
		float front = DotProduct(fwd, h.dir);

		float angle = atan2(side, -front);
		float radius = gHUD.m_iFontHeight + V_min(h.damage, 40); // 30

		int cx = ScreenWidth / 2;
		int cy = ScreenHeight / 2;

		int x = cx + (int)(cos(angle) * radius);
		int y = cy - (int)(sin(angle) * radius);

		int a = (int)((1.0f - t / 0.7f) * 200);

		// Minimal wedge (cowboy-friendly)
		// FillRGBA(x - 2, y - 2, 4, 4, 255, 255, 255, a);

		DrawHitArc(angle + 90, a);
	}

	return true;
}

void CHudDamageNumbers::DrawHitArc(float angle, float alpha)
{
	int cx = ScreenWidth / 2;
	int cy = ScreenHeight / 2;

	int r = ScreenHeight / 5; // 32
	int w = ScreenHeight / 50;

	//for (int i = -2; i <= 2; i++)
	for (int i = -w; i <= w; i++)
	{
		float a = angle + i * 0.08f;
		int x = cx + cos(a) * r;
		int y = cy - sin(a) * r;

		//FillRGBA(x, y, 3, 3, 255, 240, 200, alpha);
		FillRGBA(x, y, w, w, 255, 0, 0, alpha);
	}
}