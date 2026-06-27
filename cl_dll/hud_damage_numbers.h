#pragma once
#define MAX_DAMAGE_NUMBERS 32

struct dmg_num_t
{
	Vector pos;
	int amount;
	float startTime;
};

struct hit_dir_t
{
	Vector dir;
	float damage;
	float time;
};

class CHudDamageNumbers : public CHudBase
{
public:
	bool Init();
	bool VidInit();
	bool Draw(float time);

	bool MsgFunc_DmgNum(const char* pszName, int iSize, void* pbuf);
	bool MsgFunc_HitDir(const char* pszName, int iSize, void* pbuf);
	void DrawHitArc(float angle, float alpha);

private:
	dmg_num_t m_Numbers[MAX_DAMAGE_NUMBERS];
	hit_dir_t m_Hits[8];
};
