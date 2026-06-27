#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "squadmonster.h"
#include "talkmonster.h"
#include "soundent.h"
#include "weapons.h"

class CCowboy : public CSquadMonster
{
	int m_iBrassShell;
	int m_iShotgunShell;
	void Spawn()
	{
		Precache();

		SET_MODEL(ENT(pev), "models/cowboy.mdl");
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
		SetBodygroup(2, RANDOM_LONG(0, 1));

		if (GetBodygroup(2) == 0)
			m_cAmmoLoaded = 6;
		else
			m_cAmmoLoaded = 2;

		CTalkMonster::g_talkWaitTime = 0;
		MonsterInit();
	}
	void Precache()
	{
		PRECACHE_MODEL("models/cowboy.mdl");
		PRECACHE_SOUND("cowboy/co_die1.wav");
		PRECACHE_SOUND("cowboy/co_die2.wav");
		PRECACHE_SOUND("cowboy/co_die3.wav");
		PRECACHE_SOUND("cowboy/co_pain1.wav");
		PRECACHE_SOUND("cowboy/co_pain2.wav");
		PRECACHE_SOUND("cowboy/co_pain3.wav");
		PRECACHE_SOUND("cowboy/co_pain4.wav");
		PRECACHE_SOUND("cowboy/co_pain5.wav");
		PRECACHE_SOUND("weapons/cbar_hitbod1.wav");
		PRECACHE_SOUND("weapons/sbarrel1.wav");
		PRECACHE_SOUND("zombie/claw_miss2.wav");
		m_iBrassShell = PRECACHE_MODEL("models/shell.mdl");
		m_iShotgunShell = PRECACHE_MODEL("models/shotgunshell.mdl");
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
						SENTENCEG_PlayRndSz(ENT(pev), "OL_ALERT", 1, ATTN_IDLE, 0, pev->armortype);
					else
						SENTENCEG_PlayRndSz(ENT(pev), "OL_MONST", 1, ATTN_IDLE, 0, pev->armortype);
			else if (HasConditions(bits_COND_ENEMY_OCCLUDED))
					SENTENCEG_PlayRndSz(ENT(pev), "OL_TAUNT", 1, ATTN_IDLE, 0, pev->armortype);
			else if (!HasConditions(bits_COND_SEE_ENEMY))
				SENTENCEG_PlayRndSz(ENT(pev), "OL_CHARGE", 1, ATTN_IDLE, 0, pev->armortype);
		}
		break;
		}
		return CSquadMonster::GetSchedule();
	}
	void IdleSound()
	{
		if (RANDOM_LONG(1, 4) == 1 && (pev->spawnflags & SF_MONSTER_GAG) == 0)
			SENTENCEG_PlayRndSz(ENT(pev), "OL_IDLE", 1, ATTN_IDLE, 0, pev->armortype);
	}
	void AlertSound()
	{
		if (RANDOM_LONG(1, 4) == 1 && (pev->spawnflags & SF_MONSTER_GAG) == 0)
			SENTENCEG_PlayRndSz(ENT(pev), "OL_CHECK", 1, ATTN_IDLE, 0, pev->armortype);
	}
	void PainSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("cowboy/co_pain%d.wav", RANDOM_LONG(1, 5)), 1, ATTN_IDLE);
	}
	void DeathSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("cowboy/co_die%d.wav", RANDOM_LONG(1, 3)), 1, ATTN_IDLE);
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
				DropItem("weapon_shotgun", ori, angle);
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
			if (pev->dmgtime > gpGlobals->time)
				break;

			if (GetBodygroup(2) == 0)
			{
				m_cAmmoLoaded = 6;
				for (int i = 0; i < 6; i++)
					EjectBrass(ori, Vector(RANDOM_LONG(-32, 32), RANDOM_LONG(-32, 32), RANDOM_LONG(-32, 32)), pev->angles.y, m_iBrassShell, TE_BOUNCE_SHELL);
			}
			else
			{
				m_cAmmoLoaded = 2;
				for (int i = 0; i < 2; i++)
					EjectBrass(ori, Vector(RANDOM_LONG(-32, 32), RANDOM_LONG(-32, 32), RANDOM_LONG(-32, 32)), pev->angles.y, m_iShotgunShell, TE_BOUNCE_SHOTSHELL);
			}

			pev->dmgtime = gpGlobals->time + 1;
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

			UTIL_MakeVectors(pev->angles);
			
			if (GetBodygroup(2) == 0)
			{
				Vector spread;
				switch (gSkillData.iSkillLevel)
				{
				case SKILL_EASY: spread = VECTOR_CONE_10DEGREES; break;
				case SKILL_MEDIUM: spread = VECTOR_CONE_5DEGREES; break;
				case SKILL_HARD: spread = VECTOR_CONE_2DEGREES; break;
				}
				FireBullets(1, vecShootOrigin, vecShootDir, spread, 2048, BULLET_MONSTER_9MM, 1);
				EMIT_SOUND(ENT(pev), CHAN_WEAPON, RANDOM_LONG(0, 1) ? "weapons/357_shot1.wav" : "weapons/357_shot2.wav", 1, ATTN_IDLE);
			}
			else
			{
				FireBullets(gSkillData.hgruntShotgunPellets, vecShootOrigin, vecShootDir, VECTOR_CONE_10DEGREES, 2048, BULLET_PLAYER_BUCKSHOT, 1); // shoot +-7.5 degrees
				EMIT_SOUND(ENT(pev), CHAN_WEAPON, "weapons/sbarrel1.wav", 1, ATTN_IDLE);
			}

			pev->effects |= EF_MUZZLEFLASH;

			m_cAmmoLoaded--; // take away a bullet!

			Vector angDir = UTIL_VecToAngles(vecShootDir);
			SetBlending(0, angDir.x);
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
			if (GetBodygroup(2) == 0)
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
};

LINK_ENTITY_TO_CLASS(monster_cowboy, CCowboy)