#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "squadmonster.h"
#include "talkmonster.h"
#include "soundent.h"
#include "weapons.h"

class CKaiewi : public CSquadMonster
{
	int m_iBrassShell;
	void Spawn()
	{
		Precache();

		SET_MODEL(ENT(pev), "models/kaiewi.mdl");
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
			m_cAmmoLoaded = 3;
		else
			m_cAmmoLoaded = 11;

		CTalkMonster::g_talkWaitTime = 0;
		MonsterInit();
		m_flDistTooFar = 2048;
		m_flDistLook = 4096;
	}
	void Precache()
	{
		PRECACHE_MODEL("models/kaiewi.mdl");
		PRECACHE_SOUND("kaiewi/ka_die1.wav");
		PRECACHE_SOUND("kaiewi/ka_die2.wav");
		PRECACHE_SOUND("kaiewi/ka_die3.wav");
		PRECACHE_SOUND("kaiewi/ka_pain1.wav");
		PRECACHE_SOUND("kaiewi/ka_pain2.wav");
		PRECACHE_SOUND("kaiewi/ka_pain3.wav");
		PRECACHE_SOUND("kaiewi/ka_pain4.wav");
		PRECACHE_SOUND("kaiewi/ka_pain5.wav");
		PRECACHE_SOUND("weapons/cbar_hitbod1.wav");
		PRECACHE_SOUND("weapons/bow_fire1.wav");
		PRECACHE_SOUND("weapons/winchester_fire.wav");
		PRECACHE_SOUND("zombie/claw_miss2.wav");
		m_iBrassShell = PRECACHE_MODEL("models/shell.mdl");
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
			if (pSound && (pSound->m_iType & bits_SOUND_COMBAT) != 0)
			{
				return GetScheduleOfType(SCHED_INVESTIGATE_SOUND);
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
					SENTENCEG_PlayRndSz(ENT(pev), "KA_SPEAK", 1, ATTN_IDLE, 0, pev->armortype);
		}
		break;
		}
		return CSquadMonster::GetSchedule();
	}
	void IdleSound()
	{
		if (RANDOM_LONG(0, 1))
			SENTENCEG_PlayRndSz(ENT(pev), "KA_SPEAK", 1, ATTN_IDLE, 0, pev->armortype);
	}
	void AlertSound()
	{
		if (RANDOM_LONG(0, 1))
			SENTENCEG_PlayRndSz(ENT(pev), "KA_SPEAK", 1, ATTN_IDLE, 0, pev->armortype);
	}
	void PainSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("kaiewi/ka_pain%d.wav", RANDOM_LONG(1, 5)), 1, ATTN_IDLE);
	}
	void DeathSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("kaiewi/ka_die%d.wav", RANDOM_LONG(1, 3)), 1, ATTN_IDLE);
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
			{
				DropItem("weapon_bow", ori, angle);
				DropItem("ammo_bow", Center(), pev->angles);
			}
			else
				DropItem("weapon_winchester", ori, angle);
			SetBodygroup(2, 2);
		}
		break;
		case 2:
		{
			m_cAmmoLoaded = GetBodygroup(2) == 0 ? 1 : 11;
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
			if (GetBodygroup(2) == 0)
			{
				vecShootDir.z = -vecShootDir.z;
				auto pHornet = Create("arrow_kaiewi", vecShootOrigin, UTIL_VecToAngles(vecShootDir), edict());
				UTIL_MakeVectors(pHornet->pev->angles);
				pHornet->pev->velocity = gpGlobals->v_forward * gSkillData.hgruntGrenadeSpeed;
				EMIT_SOUND(ENT(pev), CHAN_WEAPON, "weapons/bow_fire1.wav", 1, ATTN_NORM);
				auto spr = CSprite::SpriteCreate("sprites/pistol_smoke1.spr", vecShootOrigin + gpGlobals->v_forward * 8, true);
				spr->SetTransparency(kRenderTransAdd, 255, 255, 255, 16, kRenderFxNoDissipation);
				spr->AnimateAndDie(RANDOM_LONG(15, 30));
			}
			else
			{
				Vector spread;

				switch (gSkillData.iSkillLevel)
				{
				case SKILL_EASY: spread = VECTOR_CONE_10DEGREES; break;
				case SKILL_MEDIUM: spread = VECTOR_CONE_5DEGREES; break;
				case SKILL_HARD: spread = VECTOR_CONE_2DEGREES; break;
				}

				UTIL_MakeVectors(pev->angles);
				FireBullets(1, vecShootOrigin, vecShootDir, spread, 2048, BULLET_MONSTER_MP5, 1);
				EMIT_SOUND(ENT(pev), CHAN_WEAPON, "weapons/winchester_fire.wav", 1, ATTN_NORM);
				EjectBrass(ori, Vector(RANDOM_LONG(-32, 32), RANDOM_LONG(-32, 32), RANDOM_LONG(-32, 32)), pev->angles.y, m_iBrassShell, TE_BOUNCE_SHOTSHELL);
				pev->effects |= EF_MUZZLEFLASH;
				SetBlending(0, UTIL_VecToAngles(vecShootDir).x);
			}

			m_cAmmoLoaded--; // take away a bullet!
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

LINK_ENTITY_TO_CLASS(monster_kaiewi, CKaiewi)

class CArrowKaiewi : public CBaseEntity
{
	void Spawn()
	{
		SET_MODEL(edict(), "models/arrow.mdl");
		pev->solid = SOLID_BBOX;
		pev->movetype = MOVETYPE_FLY;
		pev->nextthink = gpGlobals->time + 0.1f;
		// trail
		int iGrenadeTrail = PRECACHE_MODEL("sprites/laserbeam.spr");
		MESSAGE_BEGIN(MSG_BROADCAST, SVC_TEMPENTITY);
		WRITE_BYTE(TE_BEAMFOLLOW);
		WRITE_SHORT(entindex());	// entity
		WRITE_SHORT(iGrenadeTrail); // model
		WRITE_BYTE(10);				// life
		WRITE_BYTE(2);				// width
		WRITE_BYTE(128);			// r, g, b
		WRITE_BYTE(128);			// r, g, b
		WRITE_BYTE(128);			// r, g, b
		WRITE_BYTE(128);			// brightness
		MESSAGE_END();
	}
	void Think()
	{
		pev->nextthink = gpGlobals->time + 0.1f;
		pev->angles = UTIL_VecToAngles(pev->velocity);
	}
	void Touch(CBaseEntity* pOther)
	{
		TraceResult tr;
		UTIL_TraceLine(pev->origin, pev->velocity, dont_ignore_monsters, edict(), &tr);
		if (pOther->pev->takedamage != DAMAGE_NO)
		{
			ClearMultiDamage();
			pOther->TraceAttack(VARS(pev->owner), gSkillData.plrDmgCrossbowClient, pev->velocity, &tr, DMG_BULLET);
			ApplyMultiDamage(VARS(pev->owner), VARS(pev->owner));
			if (pOther->BloodColor() == DONT_BLEED)
			{
				EMIT_SOUND(edict(), CHAN_WEAPON, "weapons/bow_hit1.wav", 0.5f, ATTN_IDLE);
				TEXTURETYPE_PlaySound(&tr, Center(), tr.vecEndPos, BULLET_MONSTER_12MM);
				DecalGunshot(&tr, BULLET_MONSTER_12MM);
			}
			else
			{
				EMIT_SOUND(edict(), CHAN_WEAPON, "weapons/cbar_hitbod1.wav", 0.5f, ATTN_IDLE);
				UTIL_BloodDrips(tr.vecEndPos, pev->velocity, pOther->BloodColor(), 255);
			}
		}
		else
		{
			EMIT_SOUND(edict(), CHAN_WEAPON, "weapons/bow_hit1.wav", 0.5f, ATTN_IDLE);
			TEXTURETYPE_PlaySound(&tr, Center(), tr.vecEndPos, BULLET_MONSTER_12MM);
			DecalGunshot(&tr, BULLET_MONSTER_12MM);
		}
		UTIL_Remove(this);
	}
};

LINK_ENTITY_TO_CLASS(arrow_kaiewi, CArrowKaiewi)


//=========================================================
// DEAD KAIEWI PROP
//=========================================================
class CDeadKaiewi : public CBaseMonster
{
public:
	void Spawn() override;
	int Classify() override { return CLASS_HUMAN_MILITARY; }

	bool KeyValue(KeyValueData* pkvd) override;

	int m_iPose; // which sequence to display	-- temporary, don't need to save
	static const char* m_szPoses[3];
};

const char* CDeadKaiewi::m_szPoses[] = {"deadstomach", "deadside", "deadsitting"};

bool CDeadKaiewi::KeyValue(KeyValueData* pkvd)
{
	if (FStrEq(pkvd->szKeyName, "pose"))
	{
		m_iPose = atoi(pkvd->szValue);
		return true;
	}

	return CBaseMonster::KeyValue(pkvd);
}

LINK_ENTITY_TO_CLASS(monster_kaiewi_dead, CDeadKaiewi);

//=========================================================
// ********** CDeadKaiewi SPAWN **********
//=========================================================
void CDeadKaiewi::Spawn()
{
	PRECACHE_MODEL("models/kaiewi.mdl");
	SET_MODEL(ENT(pev), "models/kaiewi.mdl");

	pev->effects = 0;
	pev->yaw_speed = 8;
	pev->sequence = 0;
	m_bloodColor = BLOOD_COLOR_RED;

	pev->sequence = LookupSequence(m_szPoses[m_iPose]);

	if (pev->sequence == -1)
	{
		ALERT(at_console, "Dead hgrunt with bad pose\n");
	}

	// Corpses have less health
	pev->health = 8;

	// map old bodies onto new bodies
	switch (pev->body)
	{
	case 0: // Grunt with Gun
		pev->body = 0;
		pev->skin = 0;
		SetBodygroup(1, 0);
		break;
	case 1: // Commander with Gun
		pev->body = 0;
		pev->skin = 0;
		SetBodygroup(1, 1);
		break;
	case 2: // Grunt no Gun
		pev->body = 0;
		pev->skin = 0;
		SetBodygroup(1, 2);
		break;
	case 3: // Commander no Gun
		pev->body = 0;
		pev->skin = 0;
		SetBodygroup(1, 3);
		break;
	}

	MonsterInitDead();
}
