#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "squadmonster.h"
#include "talkmonster.h"
#include "soundent.h"
#include "weapons.h"
#include "player.h"

class CSmallMiner : public CSquadMonster
{
public:
	void Spawn()
	{
		Precache();

		SET_MODEL(ENT(pev), "models/smallminer.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);

		pev->solid = SOLID_SLIDEBOX;
		pev->movetype = MOVETYPE_STEP;
		pev->effects = 0;
		pev->health = gSkillData.hgruntHealth;
		pev->yaw_speed = 100;
		pev->body = RANDOM_LONG(0, 3);
		pev->armortype = 110;

		m_bloodColor = BLOOD_COLOR_RED;
		m_flFieldOfView = 0.2f; // indicates the width of this monster's forward view cone ( as a dotproduct result )
		m_MonsterState = MONSTERSTATE_NONE;
		m_afCapability = bits_CAP_SQUAD | bits_CAP_TURN_HEAD | bits_CAP_DOORS_GROUP | bits_CAP_HEAR;
		m_fEnemyEluded = false;
		m_HackedGunPos = Vector(0, 0, 55);

		CTalkMonster::g_talkWaitTime = 0;
		MonsterInit();
	}
	void Precache()
	{
		PRECACHE_MODEL("models/smallminer.mdl");
		PRECACHE_SOUND("miner/pain1.wav");
		PRECACHE_SOUND("miner/pain2.wav");
		PRECACHE_SOUND("miner/pain3.wav");
		PRECACHE_SOUND("zombie/claw_miss2.wav");
		PRECACHE_SOUND("weapons/cbar_hit1.wav");
		PRECACHE_SOUND("weapons/cbar_hitbod1.wav");
	}
	Schedule_t* GetSchedule()
	{
		if (HasConditions(bits_COND_HEAR_SOUND))
		{
			CSound* pSound;
			pSound = PBestSound();

			ASSERT(pSound != NULL);
			if (pSound)
			{
				if ((pSound->m_iType & bits_SOUND_DANGER) != 0)
				{
					SENTENCEG_PlayRndSz(ENT(pev), "MI_GREN", 1, ATTN_IDLE, 0, pev->armortype);
					return GetScheduleOfType(SCHED_TAKE_COVER_FROM_BEST_SOUND);
				}
			}
		}
		switch (m_MonsterState)
		{
		case MONSTERSTATE_COMBAT:
		{
			if (HasConditions(bits_COND_NEW_ENEMY))
				if (m_hEnemy != NULL)
					if (m_hEnemy->IsPlayer())
						SENTENCEG_PlayRndSz(ENT(pev), "MI_ALERT", 1, ATTN_IDLE, 0, pev->armortype);
					else
						SENTENCEG_PlayRndSz(ENT(pev), "MI_MONST", 1, ATTN_IDLE, 0, pev->armortype);
		}
		break;
		}
		return CSquadMonster::GetSchedule();
	}
	void HandleAnimEvent(MonsterEvent_t* pEvent) override
	{
		switch (pEvent->event)
		{
		case 3:
		{
			if (m_hEnemy)
			{
				m_hEnemy->TakeDamage(pev, pev, gSkillData.hgruntDmgKick, DMG_CLUB);
				UTIL_BloodDrips(m_hEnemy->Center(), pev->velocity, m_hEnemy->BloodColor(), 255);
			}
			if (RANDOM_LONG(0, 1))
				SENTENCEG_PlayRndSz(ENT(pev), "MI_PUNCH", 1, ATTN_IDLE, 0, pev->armortype);
		}
		break;
		case 7:
		case 8:
		{
			if (pev->armorvalue > gpGlobals->time)
				break;
			Vector vecToss = VecCheckThrow(pev, GetGunPosition(), m_vecEnemyLKP, gSkillData.hgruntGrenadeSpeed, 0.5f);
			CGrenade::ShootContactPickaxe(pev, GetGunPosition(), vecToss);
			if (RANDOM_LONG(0, 1))
				SENTENCEG_PlayRndSz(ENT(pev), "MI_THROW", 1, ATTN_IDLE, 0, pev->armortype);
			pev->armorvalue = gpGlobals->time + 6;

			UTIL_MakeVectors(pev->angles);
			SetBlending(0, UTIL_VecToAngles(ShootAtEnemy(pev->origin + Vector(0, 0, 55))).x);
		}
		break;
		case 11:
		{
			if (GetBodygroup(2) != 1) // drop the gun!
			{
				Vector vecGunPos;
				Vector vecGunAngles;
				SetBodygroup(2, 1);
				GetAttachment(0, vecGunPos, vecGunAngles);
				DropItem("weapon_pick", vecGunPos, vecGunAngles);
			}
		}
		break;
		default: CSquadMonster::HandleAnimEvent(pEvent); break;
		}
	}
	bool CheckRangeAttack2(float flDot, float flDist) override
	{
		if (m_hEnemy != NULL && m_hEnemy->IsPlayer() && pev->armorvalue < gpGlobals->time)
		{
			auto player = (CBasePlayer*)CBaseEntity::Instance(m_hEnemy->pev);
			if (player->HasNamedPlayerItem("weapon_buffalo"))
			{
				Vector vecToss = VecCheckThrow(pev, GetGunPosition(), m_vecEnemyLKP, gSkillData.hgruntGrenadeSpeed, 0.5f);
				if (vecToss == g_vecZero)
					return false;
				return CSquadMonster::CheckRangeAttack1(flDot, flDist);
			}
		}
		return false;
	}
	bool CheckRangeAttack1(float flDot, float flDist) override { return false; }
	int Classify() { return CLASS_HUMAN_MILITARY; }
	int ISoundMask()
	{
		return bits_SOUND_WORLD |
			   bits_SOUND_COMBAT |
			   bits_SOUND_DANGER |
			   bits_SOUND_PLAYER;
	}
	void IdleSound()
	{
		if (RANDOM_LONG(0, 1))
			SENTENCEG_PlayRndSz(ENT(pev), "MI_IDLE", 1, ATTN_IDLE, 0, pev->armortype);
	}
	void AlertSound()
	{
		if (RANDOM_LONG(0, 1))
			SENTENCEG_PlayRndSz(ENT(pev), "MI_CHECK", 1, ATTN_IDLE, 0, pev->armortype);
	}
	void PainSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("miner/pain%d.wav", RANDOM_LONG(1, 3)), 1, ATTN_IDLE);
	}
	void DeathSound()
	{
		PainSound();
	}
	void SetActivity(Activity NewActivity) override
	{
		int iSequence = -1;
		switch (NewActivity)
		{
		case ACT_RANGE_ATTACK2:
			iSequence = LookupSequence("throwgrenade");
			break;
		default:
			iSequence = LookupActivity(NewActivity);
			break;
		}

		m_Activity = NewActivity; // Go ahead and set this so it doesn't keep trying when the anim is not present

		// Set to the desired anim, or default anim if the desired is not present
		if (iSequence > -1)
		{
			if (pev->sequence != iSequence || !m_fSequenceLoops)
			{
				pev->frame = 0;
			}

			pev->sequence = iSequence; // Set to the reset anim (if it's there)
			ResetSequenceInfo();
			SetYawSpeed();
		}
		else
		{
			// Not available try to get default anim
			ALERT(at_console, "%s has no sequence for act:%d\n", STRING(pev->classname), NewActivity);
			pev->sequence = 0; // Set to the reset anim (if it's there)
		}
	}
};

LINK_ENTITY_TO_CLASS(monster_smallminer, CSmallMiner)

class CBigMiner : public CSmallMiner
{
	void Spawn()
	{
		CSmallMiner::Spawn();
		SET_MODEL(ENT(pev), "models/bigminer.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);
		pev->armortype = 90;
		pev->weapons = 0;
	}
	void Precache()
	{
		CSmallMiner::Precache();
		PRECACHE_MODEL("models/bigminer.mdl");
	}
	void HandleAnimEvent(MonsterEvent_t* pEvent) override
	{
		switch (pEvent->event)
		{
		case 3:
		{
			if (m_hEnemy)
			{
				m_hEnemy->TakeDamage(pev, pev, gSkillData.hgruntDmgKick, DMG_CLUB);
				UTIL_BloodDrips(m_hEnemy->Center(), pev->velocity, m_hEnemy->BloodColor(), 255);
			}
			SENTENCEG_PlayRndSz(ENT(pev), "MI_PUNCH", 1, ATTN_IDLE, 0, pev->armortype);
		}
		break;
		case 7:
		case 8:
		{
			Vector vecToss = VecCheckToss(pev, GetGunPosition(), m_vecEnemyLKP, 0.5f);
			CGrenade::ShootTimed(pev, pev->origin, vecToss, 3.5f);
			SENTENCEG_PlayRndSz(ENT(pev), "MI_THROW", 1, ATTN_IDLE, 0, pev->armortype);
			pev->armorvalue = gpGlobals->time + 10;
		}
		break;
		case 11:
		{
			if (pev->weapons == 0)
			{
				pev->weapons = 1;
				DropItem("weapon_dynamite", Center(), pev->angles);
			}
		}
		break;
		default: CSquadMonster::HandleAnimEvent(pEvent); break;
		}
	}
	bool CheckRangeAttack1(float flDot, float flDist) override { return false; }
	bool CheckRangeAttack2(float flDot, float flDist) override
	{
		if (pev->armorvalue < gpGlobals->time)
		{
			Vector vecToss = VecCheckToss(pev, GetGunPosition(), m_vecEnemyLKP, 0.5f);
			if (vecToss == g_vecZero)
				return false;
			return true;
		}
		return false;
	}
};

LINK_ENTITY_TO_CLASS(monster_bigminer, CBigMiner)


//=========================================================
// DEAD BIG MINER PROP
//=========================================================
class CDeadBigMiner : public CBaseMonster
{
public:
	void Spawn() override;
	int Classify() override { return CLASS_HUMAN_MILITARY; }

	bool KeyValue(KeyValueData* pkvd) override;

	int m_iPose; // which sequence to display	-- temporary, don't need to save
	static const char* m_szPoses[3];
};

const char* CDeadBigMiner::m_szPoses[] = {"deadstomach", "deadside", "deadsitting"};

bool CDeadBigMiner::KeyValue(KeyValueData* pkvd)
{
	if (FStrEq(pkvd->szKeyName, "pose"))
	{
		m_iPose = atoi(pkvd->szValue);
		return true;
	}

	return CBaseMonster::KeyValue(pkvd);
}

LINK_ENTITY_TO_CLASS(monster_bigminer_dead, CDeadBigMiner)

//=========================================================
// ********** DeadBigMiner SPAWN **********
//=========================================================
void CDeadBigMiner::Spawn()
{
	PRECACHE_MODEL("models/bigminer.mdl");
	SET_MODEL(ENT(pev), "models/bigminer.mdl");

	pev->effects = 0;
	pev->yaw_speed = 8;
	pev->sequence = 0;
	m_bloodColor = BLOOD_COLOR_RED;

	pev->sequence = LookupSequence(m_szPoses[m_iPose]);

	if (pev->sequence == -1)
	{
		ALERT(at_console, "Dead Big Miner with bad pose\n");
	}

	// Corpses have less health
	pev->health = 8;

	// map old bodies onto new bodies
	switch (pev->body)
	{
	case 0:
		pev->body = 0;
		pev->skin = 0;
		SetBodygroup(1, 0);
		break;
	case 1:
		pev->body = 0;
		pev->skin = 0;
		SetBodygroup(1, 1);
		break;
	case 2:
		pev->body = 0;
		pev->skin = 0;
		SetBodygroup(1, 2);
		break;
	case 3: 
		pev->body = 0;
		pev->skin = 0;
		SetBodygroup(1, 3);
		break;
	}

	MonsterInitDead();
}
