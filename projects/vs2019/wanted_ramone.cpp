#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "squadmonster.h"
#include "talkmonster.h"
#include "soundent.h"
#include "weapons.h"

extern int gmsgNPCHealth;

class CRamone : public CSquadMonster
{
	int m_iBrassShell;
	float TauntDelay;
	void Spawn()
	{
		Precache();

		SET_MODEL(ENT(pev), "models/ramone.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);

		pev->solid = SOLID_SLIDEBOX;
		pev->movetype = MOVETYPE_STEP;
		pev->effects = 0;
		pev->health = gSkillData.nihilanthHealth;
		pev->yaw_speed = 100;

		m_bloodColor = BLOOD_COLOR_RED;
		m_flFieldOfView = VIEW_FIELD_WIDE;
		m_MonsterState = MONSTERSTATE_NONE;
		m_afCapability = bits_CAP_SQUAD | bits_CAP_TURN_HEAD | bits_CAP_DOORS_GROUP | bits_CAP_HEAR;
		m_fEnemyEluded = false;
		m_HackedGunPos = Vector(0, 0, 55);
		m_cAmmoLoaded = 100;

		CTalkMonster::g_talkWaitTime = 0;
		MonsterInit();
	}
	void Precache()
	{
		PRECACHE_MODEL("models/ramone.mdl");

		PRECACHE_SOUND("ramone/ra_die1.wav");
		PRECACHE_SOUND("ramone/ra_die2.wav");
		PRECACHE_SOUND("ramone/ra_die3.wav");
		PRECACHE_SOUND("ramone/ra_pain1.wav");
		PRECACHE_SOUND("ramone/ra_pain2.wav");
		PRECACHE_SOUND("ramone/ra_pain3.wav");
		PRECACHE_SOUND("ramone/ra_pain4.wav");
		PRECACHE_SOUND("ramone/ra_pain5.wav");

		PRECACHE_SOUND("weapons/cbar_hitbod1.wav");
		PRECACHE_SOUND("zombie/claw_miss2.wav");

		PRECACHE_SOUND("ramone/isthisit.wav");
		PRECACHE_SOUND("ramone/meet.wav");
		PRECACHE_SOUND("ramone/present.wav");
		PRECACHE_SOUND("ramone/until.wav");

		m_iBrassShell = PRECACHE_MODEL("models/shell.mdl");
	}
	int Classify() { return CLASS_HUMAN_MILITARY; }
	int ISoundMask()
	{
		return bits_SOUND_WORLD |
			   bits_SOUND_COMBAT |
			   bits_SOUND_DANGER |
			   bits_SOUND_PLAYER;
	}
	void PainSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("ramone/ra_pain%d.wav", RANDOM_LONG(1, 5)), 1, ATTN_NORM);
	}
	void DeathSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("ramone/ra_die%d.wav", RANDOM_LONG(1, 3)), 1, ATTN_NORM);
	}
	void HandleAnimEvent(MonsterEvent_t* pEvent) override
	{
		Vector ori, angle;
		GetAttachment(0, ori, angle);
		switch (pEvent->event)
		{ 
		case 10:
		{
			CBaseEntity* pEntity = NULL; // iterate on all entities in the vicinity.
			while ((pEntity = UTIL_FindEntityByTargetname(pEntity, "ramone_summon")) != 0)
			{
				if (pEntity)
					pEntity->Use(this, this, USE_TOGGLE, 0);
			}
		}
		break;
		case 11:
		{
			DropItem("weapon_gattlinggun", ori, angle);
			pev->body = 1;
		}
		break;
		case 2:
		{
			m_cAmmoLoaded = 100;
			EMIT_SOUND(edict(), CHAN_AUTO, "weapons/gat_reload.wav", 1, ATTN_NORM);
		}
		break;
		case 3:
		{
			if (m_hEnemy != NULL && (m_hEnemy->Center() - Center()).Length() < 128)
			{
				m_hEnemy->TakeDamage(pev, pev, gSkillData.hgruntDmgKick, DMG_CLUB);
				UTIL_BloodDrips(m_hEnemy->Center(), pev->velocity, m_hEnemy->BloodColor(), 255);
				EMIT_SOUND(edict(), CHAN_AUTO, "weapons/cbar_hitbod1.wav", 1, ATTN_NORM);
			}
		}
		break;
		case 4:
		case 5:
		case 6:
		{
			if (m_hEnemy == NULL)
				break;

			if (m_cAmmoLoaded <= 0)
			{
				EMIT_SOUND(ENT(pev), CHAN_ITEM, "weapons/357_cock1.wav", 1, ATTN_NORM);
				break;
			}

			Vector angle;
			Vector vecShootOrigin = GetGunPosition();
			GetAttachment(0, vecShootOrigin, angle);
			Vector vecShootDir = ShootAtEnemy(vecShootOrigin);

			UTIL_MakeVectors(pev->angles);

			Vector spread;
			switch (gSkillData.iSkillLevel)
			{
			case SKILL_EASY: spread = VECTOR_CONE_10DEGREES; break;
			case SKILL_MEDIUM: spread = VECTOR_CONE_5DEGREES; break;
			case SKILL_HARD: spread = VECTOR_CONE_2DEGREES; break;
			}
			FireBullets(1, vecShootOrigin, vecShootDir, spread, 2048, BULLET_PLAYER_MP5, 1);
			EMIT_SOUND(ENT(pev), CHAN_WEAPON, "weapons/gat_shoot1.wav", 1, ATTN_NORM);

			m_cAmmoLoaded--; // take away a bullet!
			pev->effects |= EF_MUZZLEFLASH;
			pev->weapons++;
			pev->framerate = 1.5f;

			Vector angDir = UTIL_VecToAngles(vecShootDir);
			SetBlending(0, angDir.x);
			
		}
		break;
		case 7:
		{
			UTIL_MakeVectors(pev->angles);
			EMIT_SOUND(ENT(pev), CHAN_VOICE, "ramone/present.wav", 1, ATTN_NORM);
			Vector vecToss = VecCheckToss(pev, GetGunPosition(), m_vecEnemyLKP, 0.5f);
			CGrenade::ShootTimed(pev, GetGunPosition(), vecToss, 3.5f);
			pev->dmgtime = gpGlobals->time + 6;
			pev->weapons = 0;
		}
		break;
		default:
			CSquadMonster::HandleAnimEvent(pEvent);
			break;
		}
	}
	Schedule_t* GetSchedule() override;
	CUSTOM_SCHEDULES;
	void SetActivity(Activity NewActivity) override;
	bool FCanCheckAttacks() override;
	bool CheckRangeAttack1(float flDot, float flDist) override;
	bool CheckRangeAttack2(float flDot, float flDist) override;
	bool TakeDamage(entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType) override;
};

LINK_ENTITY_TO_CLASS(monster_ramone, CRamone)


void CRamone::SetActivity(Activity NewActivity)
{
	int iSequence = -1;
	switch (NewActivity)
	{
	case ACT_RANGE_ATTACK1:
		iSequence = LookupSequence("crouching_mp5");
		break;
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

Task_t tlRamoneHideReload[] =
	{
		{TASK_STOP_MOVING, (float)0},
		{TASK_SET_FAIL_SCHEDULE, (float)SCHED_RELOAD},
		{TASK_PLAY_SEQUENCE_FACE_ENEMY, (float)ACT_SIGNAL1},
		{TASK_FIND_COVER_FROM_ENEMY, (float)0},
		{TASK_RUN_PATH, (float)0},
		{TASK_WAIT_FOR_MOVEMENT, (float)0},
		{TASK_REMEMBER, (float)bits_MEMORY_INCOVER},
		{TASK_FACE_ENEMY, (float)0},
		{TASK_PLAY_SEQUENCE, (float)ACT_RELOAD},
};

Schedule_t slRamoneHideReload[] =
	{
		{tlRamoneHideReload,
			ARRAYSIZE(tlRamoneHideReload),
			bits_COND_HEAVY_DAMAGE |
				bits_COND_HEAR_SOUND,

			bits_SOUND_DANGER,
			"RamoneHideReload"}};

Task_t tlRamoneVictoryDance[] =
	{
		{TASK_STOP_MOVING, (float)0},
		{TASK_SET_ACTIVITY, (float)ACT_IDLE},
		{TASK_FACE_ENEMY, (float)0},
		{TASK_WAIT, (float)1.5},
		{TASK_GET_PATH_TO_ENEMY_CORPSE, (float)0},
		{TASK_WALK_PATH, (float)0},
		{TASK_WAIT_FOR_MOVEMENT, (float)0},
		{TASK_FACE_ENEMY, (float)0},
		{TASK_PLAY_SEQUENCE, (float)ACT_VICTORY_DANCE},
};

Schedule_t slRamoneVictoryDance[] =
	{
		{tlRamoneVictoryDance,
			ARRAYSIZE(tlRamoneVictoryDance),
			bits_COND_NEW_ENEMY |
				bits_COND_LIGHT_DAMAGE |
				bits_COND_HEAVY_DAMAGE,
			0,
			"RamoneVictoryDance"},
};

DEFINE_CUSTOM_SCHEDULES(CRamone){
	slRamoneHideReload,
	slRamoneVictoryDance,
};

IMPLEMENT_CUSTOM_SCHEDULES(CRamone, CSquadMonster)

Schedule_t* CRamone::GetSchedule()
{
	if (HasConditions(bits_COND_HEAR_SOUND))
	{
		CSound* pSound;
		pSound = PBestSound();

		ASSERT(pSound != NULL);
		if (pSound && (pSound->m_iType & bits_SOUND_DANGER) != 0)
		{
			return GetScheduleOfType(SCHED_TAKE_COVER_FROM_BEST_SOUND);
		}
	}

	if (m_hEnemy != NULL)
	{
		if (HasConditions(bits_COND_ENEMY_DEAD) && m_hEnemy->IsPlayer())
			return slRamoneVictoryDance;

		else if (HasConditions(bits_COND_NEW_ENEMY) && m_hEnemy->IsPlayer())
		{
			EMIT_SOUND(edict(), CHAN_VOICE, "ramone/meet.wav", 1, ATTN_NORM);
			return GetScheduleOfType(SCHED_MELEE_ATTACK1);
		}
	}

	if (m_cAmmoLoaded <= 0)
	{
		EMIT_SOUND(edict(), CHAN_VOICE, "ramone/until.wav", 1, ATTN_NORM);
		return slRamoneHideReload;
	}
	
	if (HasConditions(bits_COND_ENEMY_OCCLUDED))
	{
		if (TauntDelay < gpGlobals->time)
		{
			SENTENCEG_PlayRndSz(edict(), "RA_TAUNT", 1, ATTN_NORM, 0, 100);
			TauntDelay = gpGlobals->time + 6;
		}

		if (HasConditions(bits_COND_CAN_RANGE_ATTACK2))
			return GetScheduleOfType(SCHED_RANGE_ATTACK2);
		else if (OccupySlot(bits_SLOTS_HGRUNT_ENGAGE))
			return GetScheduleOfType(SCHED_RANGE_ATTACK1);

		return GetScheduleOfType(SCHED_CHASE_ENEMY);
	}

	if (m_hEnemy != NULL && m_hEnemy->pev->health < m_hEnemy->pev->max_health / 4 && !m_fEnemyEluded)
	{
		EMIT_SOUND(edict(), CHAN_VOICE, "ramone/isthisit.wav", 1, ATTN_NORM);
		m_fEnemyEluded = true;
		return GetScheduleOfType(SCHED_MELEE_ATTACK1);
	}

	return CSquadMonster::GetSchedule();
}

bool CRamone::FCanCheckAttacks()
{
	if (!HasConditions(bits_COND_ENEMY_TOOFAR))
	{
		return true;
	}
	else
	{
		return false;
	}
}

bool CRamone::CheckRangeAttack1(float flDot, float flDist)
{
	if (m_cAmmoLoaded <= 0)
		return false;

	if (!HasConditions(bits_COND_ENEMY_OCCLUDED) && flDist <= 2048 && flDot >= 0.5 && NoFriendlyFire())
	{
		TraceResult tr;

		if (!m_hEnemy->IsPlayer() && flDist <= 64)
		{
			// kick nonclients, but don't shoot at them.
			return false;
		}

		if (pev->weapons >= 50)
			return false;

		Vector vecSrc = GetGunPosition();

		// verify that a bullet fired from the gun will hit the enemy before the world.
		UTIL_TraceLine(vecSrc, m_hEnemy->BodyTarget(vecSrc), ignore_monsters, ignore_glass, ENT(pev), &tr);

		if (tr.flFraction == 1.0)
		{
			return true;
		}
	}

	return false;
}

//=========================================================
// CheckRangeAttack2 - this checks the Grunt's grenade
// attack.
//=========================================================
bool CRamone::CheckRangeAttack2(float flDot, float flDist)
{
	if (pev->dmgtime > gpGlobals->time)
		return false;

	Vector vecTarget = m_vecEnemyLKP; // toss it to where you last saw them

	if (RANDOM_LONG(0, 1)) // find feet
		vecTarget = Vector(m_hEnemy->pev->origin.x, m_hEnemy->pev->origin.y, m_hEnemy->pev->absmin.z); // magically know where they are

	if (VecCheckToss(pev, GetGunPosition(), vecTarget, 0.5f) != g_vecZero)
		return true;

	return false;
}

bool CRamone::TakeDamage(entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType)
{
	return CSquadMonster::TakeDamage(pevInflictor, pevAttacker, flDamage, bitsDamageType);
}