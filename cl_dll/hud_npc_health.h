#pragma once

#define NPC_HEALTH_FADE_TIME 3.0f
#define NPC_HEALTH_MAX_DIST 700.0f
#define NPC_MAX_DIST 700.0f
#define LOW_HEALTH_PULSE 0.3f

struct npc_health_state_t
{
	float health;
	float maxhealth;
	Vector pos;
	float lastHealth;
	float lastHitTime;
};

class CHudNPCHealth : public CHudBase
{
public:
	bool Init();
	bool VidInit();
	bool Draw(float time);
	bool MsgFunc_NPCHealth(const char* pszName, int iSize, void* pbuf);

private:
	npc_health_state_t m_NPCStates;

	void DrawHealthBar(
		int x, int y,
		float health, float maxHealth,
		float alpha,
		bool isBoss,
		bool wasRecentlyHit);
};
