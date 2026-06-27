#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "squadmonster.h"
#include "talkmonster.h"
#include "soundent.h"
#include "weapons.h"

class CMexBandit : public CSquadMonster
{
	int m_iBrassShell;
	void Spawn()
	{
		Precache();

		SET_MODEL(ENT(pev), "models/bandit_mex.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);

		pev->solid = SOLID_SLIDEBOX;
		pev->movetype = MOVETYPE_STEP;
		pev->effects = 0;
		pev->health = gSkillData.hgruntHealth;
		pev->yaw_speed = 100;
		pev->armortype = RANDOM_LONG(90, 110);

		m_bloodColor = BLOOD_COLOR_RED;
		m_flFieldOfView = VIEW_FIELD_WIDE;
		m_MonsterState = MONSTERSTATE_NONE;
		m_afCapability = bits_CAP_SQUAD | bits_CAP_TURN_HEAD | bits_CAP_DOORS_GROUP | bits_CAP_HEAR;
		m_fEnemyEluded = false;
		m_HackedGunPos = Vector(0, 0, 55);

		SetBodygroup(1, RANDOM_LONG(0, 3));

		if (RANDOM_LONG(1, 100) < 75)
			SetBodygroup(2, 0);
		else
			SetBodygroup(2, 1);

		if (GetBodygroup(2) == 0)
			m_cAmmoLoaded = 6;
		else
			m_cAmmoLoaded = 100;

		CTalkMonster::g_talkWaitTime = 0;
		MonsterInit();
		m_flDistTooFar = 2048;
		m_flDistLook = 4096;
	}
	void Precache()
	{
		PRECACHE_MODEL("models/bandit_mex.mdl");
		PRECACHE_SOUND("weapons/gat_shoot1.wav");
		PRECACHE_SOUND("mexbandit/mb_die1.wav");
		PRECACHE_SOUND("mexbandit/mb_die2.wav");
		PRECACHE_SOUND("mexbandit/mb_die3.wav");
		PRECACHE_SOUND("mexbandit/mb_pain1.wav");
		PRECACHE_SOUND("mexbandit/mb_pain2.wav");
		PRECACHE_SOUND("mexbandit/mb_pain3.wav");
		PRECACHE_SOUND("mexbandit/mb_pain4.wav");
		PRECACHE_SOUND("mexbandit/mb_pain5.wav");
		PRECACHE_SOUND("weapons/cbar_hitbod1.wav");
		PRECACHE_SOUND("weapons/sbarrel1.wav");
		PRECACHE_SOUND("zombie/claw_miss2.wav");
		m_iBrassShell = PRECACHE_MODEL("models/shell.mdl");
		UTIL_PrecacheOther("item_healthkit");
		UTIL_PrecacheOther("item_battery");
	}
	Schedule_t* GetSchedule()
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
		if (m_cAmmoLoaded <= 0)
			return GetScheduleOfType(SCHED_RELOAD);
		switch (m_MonsterState)
		{
		case MONSTERSTATE_COMBAT:
		{
			if (HasConditions(bits_COND_NEW_ENEMY))
				if (m_hEnemy != NULL)
					if (m_hEnemy->IsPlayer())
						SENTENCEG_PlayRndSz(ENT(pev), "MB_ALERT", 1, ATTN_IDLE, 0, pev->armortype);
					else
						SENTENCEG_PlayRndSz(ENT(pev), "MB_MONST", 1, ATTN_IDLE, 0, pev->armortype);
				else if (HasConditions(bits_COND_ENEMY_OCCLUDED))
					SENTENCEG_PlayRndSz(ENT(pev), "MB_TAUNT", 1, ATTN_IDLE, 0, pev->armortype);
				else if (!HasConditions(bits_COND_SEE_ENEMY))
					SENTENCEG_PlayRndSz(ENT(pev), "MB_CHARGE", 1, ATTN_IDLE, 0, pev->armortype);
		}
		break;
		}
		return CSquadMonster::GetSchedule();
	}
	void IdleSound()
	{
		if (RANDOM_LONG(1, 4) == 1)
			SENTENCEG_PlayRndSz(ENT(pev), "MB_IDLE", 1, ATTN_IDLE, 0, pev->armortype);
	}
	void AlertSound()
	{
		if (RANDOM_LONG(1, 4) == 1)
			SENTENCEG_PlayRndSz(ENT(pev), "MB_CHECK", 1, ATTN_IDLE, 0, pev->armortype);
	}
	void PainSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("mexbandit/mb_pain%d.wav", RANDOM_LONG(1, 5)), 1, ATTN_IDLE);
	}
	void DeathSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("mexbandit/mb_die%d.wav", RANDOM_LONG(1, 3)), 1, ATTN_IDLE);
	}
	void HandleAnimEvent(MonsterEvent_t* pEvent) override
	{
		Vector ori, angle;
		GetAttachment(0, ori, angle);
		switch (pEvent->event)
		{
		case 11:
		{
			if (GetBodygroup(2) == 0)
				DropItem("weapon_pistol", ori, angle);
			else
				DropItem("weapon_gattlinggun", ori, angle);
			SetBodygroup(2, 2);
			if (m_hEnemy != NULL && m_hEnemy->IsPlayer())
			{
				if (m_hEnemy->pev->health <= 25)
					DropItem("item_healthkit", ori, angle);
				if (m_hEnemy->pev->armorvalue <= 0)
					DropItem("item_battery", ori, angle);
			}
		}
		break;
		case 2:
		{
			if (GetBodygroup(2) == 0)
			{
				m_cAmmoLoaded = 6;
				for (int i = 0; i < 6; i++)
					EjectBrass(ori, Vector(RANDOM_LONG(-32, 32), RANDOM_LONG(-32, 32), RANDOM_LONG(-32, 32)), pev->angles.y, m_iBrassShell, TE_BOUNCE_SHELL);
			}
			else
			{
				m_cAmmoLoaded = 100;
			}
		}
		break;
		case 3:
		{
			if (m_hEnemy)
			{
				m_hEnemy->TakeDamage(pev, pev, gSkillData.hgruntDmgKick, DMG_CLUB);
				UTIL_BloodDrips(m_hEnemy->Center(), pev->velocity, m_hEnemy->BloodColor(), 255);
				EMIT_SOUND(edict(), CHAN_AUTO, "weapons/cbar_hitbod1.wav", 1, ATTN_IDLE);
			}
		}
		break;
		case 4:
		{
			if (m_hEnemy == NULL)
				break;

			Vector vecShootOrigin = GetGunPosition();
			Vector vecShootDir = ShootAtEnemy(vecShootOrigin);

			Vector angDir = UTIL_VecToAngles(vecShootDir);
			SetBlending(0, angDir.x);

			UTIL_MakeVectors(pev->angles);
			Vector spread;
			if (GetBodygroup(2) == 0)
			{
				switch (gSkillData.iSkillLevel)
				{
				case SKILL_EASY: spread = VECTOR_CONE_10DEGREES; break;
				case SKILL_MEDIUM: spread = VECTOR_CONE_5DEGREES; break;
				case SKILL_HARD: spread = VECTOR_CONE_2DEGREES; break;
				}
				FireBullets(1, vecShootOrigin, vecShootDir, spread, 2048, BULLET_MONSTER_9MM, 1);
				EMIT_SOUND(ENT(pev), CHAN_WEAPON, RANDOM_LONG(0, 1) ? "weapons/357_shot1.wav" : "weapons/357_shot2.wav", 1, ATTN_NORM);
				pev->effects |= EF_MUZZLEFLASH;
				m_cAmmoLoaded--; // take away a bullet!
			}
			else
			{
				if (pev->dmgtime == 0)
				{
					EMIT_SOUND(ENT(pev), CHAN_ITEM, "weapons/gat_spinup.wav", 0.5f, ATTN_IDLE);
					float time;
					switch (gSkillData.iSkillLevel)
					{
					case SKILL_EASY: time = 1; break;
					case SKILL_MEDIUM: time = 0.5f; break;
					case SKILL_HARD: time = 0.25f; break;
					}
					pev->dmgtime = gpGlobals->time + time;
					break;
				}

				if (pev->dmgtime > gpGlobals->time)
					break;

				switch (gSkillData.iSkillLevel)
				{
				case SKILL_EASY: spread = VECTOR_CONE_15DEGREES; break;
				case SKILL_MEDIUM: spread = VECTOR_CONE_10DEGREES; break;
				case SKILL_HARD: spread = VECTOR_CONE_5DEGREES; break;
				}
				FireBullets(1, vecShootOrigin, vecShootDir, spread, 2048, BULLET_MONSTER_MP5, 1); // shoot +-7.5 degrees
				EMIT_SOUND(ENT(pev), CHAN_WEAPON, "weapons/gat_shoot1.wav", 1, ATTN_NORM);
				pev->effects |= EF_MUZZLEFLASH;
				m_cAmmoLoaded--; // take away a bullet!
			}
		}
		break;
		default:
			CSquadMonster::HandleAnimEvent(pEvent);
			break;
		}
	}
	void SetActivity(Activity NewActivity)
	{
		int iSequence = -1;
		switch (NewActivity)
		{
		case ACT_RANGE_ATTACK1:
		{
			if (GetBodygroup(2) == 1)
				iSequence = LookupSequence("crouching_mp5");
			else
				iSequence = LookupSequence("crouching_shotgun");
		}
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
	bool CheckRangeAttack1(float flDot, float flDist) override
	{
		if (m_cAmmoLoaded > 0)
			return true;
		return false;
	}
	bool CheckRangeAttack2(float flDot, float flDist) override { return false; }
	int Classify() { return CLASS_HUMAN_MILITARY; }
	int ISoundMask()
	{
		return bits_SOUND_WORLD |
			   bits_SOUND_COMBAT |
			   bits_SOUND_DANGER |
			   bits_SOUND_PLAYER;
	}
	int IRelationship(CBaseEntity* pTarget) override
	{
		if (pTarget->Classify() == CLASS_PLAYER_ALLY)
			return R_NM;
		return CBaseMonster::IRelationship(pTarget);
	}
};

LINK_ENTITY_TO_CLASS(monster_mexbandit, CMexBandit)