#include "hud.h"
#include "hud_npc_health.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "pm_defs.h"
#include "triangleapi.h"

DECLARE_MESSAGE(m_NPCHealth, NPCHealth)

bool CHudNPCHealth::Init()
{
	HOOK_MESSAGE(NPCHealth);
	gHUD.AddHudElem(this);
	return true;
}

bool CHudNPCHealth::VidInit()
{
	return true;
}

bool CHudNPCHealth::MsgFunc_NPCHealth(const char* pszName, int iSize, void* pbuf)
{
	m_iFlags |= HUD_ACTIVE;
	BEGIN_READ(pbuf, iSize);
	int health = READ_SHORT();
	int maxhealth = READ_SHORT();
	Vector pos;
	pos.x = READ_COORD();
	pos.y = READ_COORD();
	pos.z = READ_COORD();
	m_NPCStates.health = health;
	m_NPCStates.maxhealth = maxhealth;
	m_NPCStates.pos.x = pos.x;
	m_NPCStates.pos.y = pos.y;
	m_NPCStates.pos.z = pos.z;
	return true;
}

bool CHudNPCHealth::Draw(float time)
{
	if (m_NPCStates.health <= 0 || m_NPCStates.maxhealth <= 0)
		return false;
	
	static float lastFrame = 0;
	if (gHUD.m_flTime == lastFrame)
		return true;
	lastFrame = gHUD.m_flTime;
	
	int x = ScreenWidth / 2;
	int y = ScreenHeight * 0.4f;

	// Update damage tracking
	npc_health_state_t& state = m_NPCStates;
	bool recentlyHit = false;

	if (state.lastHealth > state.health)
	{
		state.lastHitTime = time;
		recentlyHit = true;
	}

	if (state.maxhealth == 0)
		state.maxhealth = state.lastHealth;

	state.lastHealth = state.health;

	// Fade logic
	float elapsed = time - state.lastHitTime;
	if (elapsed > NPC_HEALTH_FADE_TIME)
		return true;

	float alpha = 1.0f - (elapsed / NPC_HEALTH_FADE_TIME);
	if (alpha < 0) alpha = 0;

	Vector screen;
	gEngfuncs.pTriAPI->WorldToScreen(state.pos, screen);
	if (screen.z < 0)
		return false;

	x = (int)((screen.x + 1.0f) * 0.5f * ScreenWidth);
	y = (int)((1.0f - screen.y) * 0.5f * ScreenHeight);

	// Boss detection (simple rule)
	bool isBoss = (state.maxhealth >= 500);

	DrawHealthBar(
		x,
		y,
		state.health,
		state.maxhealth,
		alpha,
		isBoss,
		recentlyHit);
}

void CHudNPCHealth::DrawHealthBar(
	int x, int y,
	float health, float maxHealth,
	float alpha,
	bool isBoss,
	bool wasRecentlyHit)
{
	float frac = health / maxHealth;
	if (frac < 0)
		frac = 0;

	int width = gHUD.m_iFontHeight * (isBoss ? 16 : 8);
	int height = gHUD.m_iFontHeight / (isBoss ? 4 : 2);

	int a = (int)(alpha * 180);
	int g = frac * 255;
	int r = 255 - g;
	int b = 0;
	ScaleColors(r, g, b, a);

	// Background
	FillRGBA(
		x - width / 2,
		y,
		width,
		height,
		//10, 10, 10,
		32, 32, 32,
		a);

	// Flash white when hit
	if (wasRecentlyHit)
	{
		FillRGBA(
			x - width / 2 + 1,
			y + 1,
			(int)((width - 2) * frac),
			height - 2,
			255, 220, 220,
			220);
	}
	else
	{
		FillRGBA(
			x - width / 2 + 1,
			y + 1,
			(int)((width - 2) * frac),
			height - 2,
			r, g, b,
			a);
	}
}