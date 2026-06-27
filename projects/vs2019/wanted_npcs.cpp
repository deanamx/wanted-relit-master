#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "talkmonster.h"
#include "effects.h"
#include "soundent.h"
#include "weapons.h"
#include "player.h"

class CWantedNPCs : public CTalkMonster
{
public:
	void Spawn();
	void Precache()
	{
		CTalkMonster::Precache();
		TalkInit();
	}
	int Classify() { return CLASS_PLAYER_ALLY; }
	int ObjectCaps() override { return CTalkMonster::ObjectCaps() | FCAP_IMPULSE_USE; }
	int ISoundMask()
	{
		return bits_SOUND_WORLD |
			   bits_SOUND_COMBAT |
			   bits_SOUND_CARCASS |
			   bits_SOUND_MEAT |
			   bits_SOUND_GARBAGE |
			   bits_SOUND_DANGER |
			   bits_SOUND_PLAYER;
	}
	Schedule_t* GetSchedule() override;
	Schedule_t* GetScheduleOfType(int Type);
	CUSTOM_SCHEDULES;
};

void CWantedNPCs::Spawn()
{
	Precache();

	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_STEP;
	pev->health = gSkillData.scientistHealth;
	pev->view_ofs = Vector(0, 0, 50); // position of the eyes relative to monster's origin.
	pev->yaw_speed = 100;

	m_bloodColor = BLOOD_COLOR_RED;
	m_flFieldOfView = VIEW_FIELD_WIDE; // NOTE: we need a wide field of view so scientists will notice player and say hello
	m_MonsterState = MONSTERSTATE_NONE;
	m_afCapability = bits_CAP_HEAR | bits_CAP_TURN_HEAD | bits_CAP_OPEN_DOORS | bits_CAP_AUTO_DOORS | bits_CAP_USE;
	m_voicePitch = 100;

	MonsterInit();
	SetUse(&CWantedNPCs::FollowerUse);
}

//=========================================================
// AI Schedules Specific to this monster
//=========================================================
Task_t tlDaveFollow[] =
	{
		{TASK_SET_FAIL_SCHEDULE, (float)SCHED_CANT_FOLLOW}, // If you fail, bail out of follow
		{TASK_MOVE_TO_TARGET_RANGE, (float)128},			// Move within 128 of target ent (client)
};

Schedule_t slDaveFollow[] =
	{
		{tlDaveFollow,
			ARRAYSIZE(tlDaveFollow),
			bits_COND_NEW_ENEMY |
				bits_COND_LIGHT_DAMAGE |
				bits_COND_HEAVY_DAMAGE |
				bits_COND_HEAR_SOUND |
				bits_COND_PROVOKED,
			bits_SOUND_DANGER,
			"DaveFollow"},
};

Task_t tlDaveFaceTarget[] =
	{
		{TASK_STOP_MOVING, (float)0},
		{TASK_FACE_TARGET, (float)0},
		{TASK_SET_ACTIVITY, (float)ACT_IDLE},
		{TASK_SET_SCHEDULE, (float)SCHED_TARGET_CHASE},
};

Schedule_t slDaveFaceTarget[] =
	{
		{tlDaveFaceTarget,
			ARRAYSIZE(tlDaveFaceTarget),
			bits_COND_CLIENT_PUSH |
				bits_COND_NEW_ENEMY |
				bits_COND_LIGHT_DAMAGE |
				bits_COND_HEAVY_DAMAGE |
				bits_COND_HEAR_SOUND |
				bits_COND_PROVOKED,
			bits_SOUND_DANGER,
			"DaveFaceTarget"},
};

DEFINE_CUSTOM_SCHEDULES(CWantedNPCs){
	slDaveFaceTarget,
	slDaveFollow,
};

IMPLEMENT_CUSTOM_SCHEDULES(CWantedNPCs, CTalkMonster)

Schedule_t* CWantedNPCs::GetSchedule()
{
	if (HasConditions(bits_COND_HEAR_SOUND))
	{
		CSound* pSound;
		pSound = PBestSound();

		ASSERT(pSound != NULL);
		if (pSound && (pSound->m_iType & bits_SOUND_DANGER) != 0)
			return GetScheduleOfType(SCHED_TAKE_COVER_FROM_BEST_SOUND);
	}

	switch (m_MonsterState)
	{
	case MONSTERSTATE_COMBAT:
	{
		if (HasConditions(bits_COND_HEAVY_DAMAGE))
			return GetScheduleOfType(SCHED_TAKE_COVER_FROM_ENEMY);
	}
	break;

	case MONSTERSTATE_ALERT:
	case MONSTERSTATE_IDLE:
		if (HasConditions(bits_COND_LIGHT_DAMAGE | bits_COND_HEAVY_DAMAGE))
		{
			// flinch if hurt
			return GetScheduleOfType(SCHED_SMALL_FLINCH);
		}

		if (IsFollowing())
		{
			if (!m_hTargetEnt->IsAlive())
			{
				// UNDONE: Comment about the recently dead player here?
				StopFollowing(false);
				break;
			}
			else
			{
				if (HasConditions(bits_COND_CLIENT_PUSH))
				{
					return GetScheduleOfType(SCHED_MOVE_AWAY_FOLLOW);
				}
				return GetScheduleOfType(SCHED_TARGET_FACE);
			}
		}

		if (HasConditions(bits_COND_CLIENT_PUSH))
		{
			return GetScheduleOfType(SCHED_MOVE_AWAY);
		}

		// try to say something about smells
		TrySmellTalk();
		break;
	}

	return CTalkMonster::GetSchedule();
}

Schedule_t* CWantedNPCs::GetScheduleOfType(int Type)
{
	switch (Type)
	{
	// Hook these to make a looping schedule
	case SCHED_TARGET_FACE:
		return slDaveFaceTarget; // override this for different target face behavior

	case SCHED_TARGET_CHASE:
		return slDaveFollow;
	}

	return CTalkMonster::GetScheduleOfType(Type);
}

class CTwnwesta : public CWantedNPCs
{
public:
	void Spawn()
	{
		Precache();
		CWantedNPCs::Spawn();
		SET_MODEL(edict(), "models/twnwesta.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);
		pev->weapons = -1;
	}
	void Precache()
	{
		PRECACHE_MODEL("models/twnwesta.mdl");
		TalkInit();
		CWantedNPCs::Precache();
	}
	void TalkInit()
	{
		m_szGrp[TLK_ANSWER] = "WA_ANSWER";
		m_szGrp[TLK_QUESTION] = "WA_QUESTION";
		m_szGrp[TLK_IDLE] = "WA_IDLE";
		m_szGrp[TLK_STARE] = "WA_STARE";
		m_szGrp[TLK_USE] = "WA_OK";
		m_szGrp[TLK_UNUSE] = "WA_WAIT";
		m_szGrp[TLK_STOP] = "WA_STOP";

		m_szGrp[TLK_NOSHOOT] = "WA_SCARED";
		m_szGrp[TLK_HELLO] = "WA_HELLO";

		m_szGrp[TLK_PLHURT1] = "!WA_CUREA";
		m_szGrp[TLK_PLHURT2] = "!WA_CUREB";
		m_szGrp[TLK_PLHURT3] = "!WA_CUREC";

		m_szGrp[TLK_PHELLO] = NULL;			  //"BA_PHELLO";		// UNDONE
		m_szGrp[TLK_PIDLE] = NULL;			  //"BA_PIDLE";			// UNDONE
		m_szGrp[TLK_PQUESTION] = "WA_PQUEST"; // UNDONE

		m_szGrp[TLK_SMELL] = "WA_SMELL";

		m_szGrp[TLK_WOUND] = "WA_WOUND";
		m_szGrp[TLK_MORTAL] = "WA_MORTAL";

		CWantedNPCs::TalkInit();
	}
	int Classify() { return CLASS_PLAYER_ALLY; }
	Schedule_t* GetSchedule() override
	{
		if (m_hEnemy && m_hEnemy->IsPlayer())
		{
			if (pev->weapons == -1)
			{
				pev->weapons = 2;
				return GetScheduleOfType(SCHED_ARM_WEAPON);
			}

			if (HasConditions(bits_COND_SEE_ENEMY) && !IsFollowing())
			{
				if (pev->weapons == 0)
				{
					pev->weapons = 1;
					const char* sentence = 0;
					switch (RANDOM_LONG(1, 3))
					{
					case 1: sentence = "!WA_CUREA"; break;
					case 2: sentence = "!WA_CUREB"; break;
					case 3: sentence = "!WA_CUREC"; break;
					}
					PlaySentence(sentence, 3, 1, ATTN_IDLE);
					return GetScheduleOfType(SCHED_ARM_WEAPON);
				}

				if ((m_hEnemy->Center() - Center()).Length() > 64)
					return GetScheduleOfType(SCHED_CHASE_ENEMY);
				else
				{
					if (pev->weapons == 1)
					{
						pev->weapons = 2;
						PlaySentence("WA_HEAL", 3, 1, ATTN_IDLE);
						return GetScheduleOfType(SCHED_MELEE_ATTACK1);
					}
				}
				return GetScheduleOfType(SCHED_TAKE_COVER_FROM_ENEMY);
			}

			if (pev->weapons == 2)
			{
				pev->weapons = 0;
				return GetScheduleOfType(SCHED_HOLSTER_WEAPON);
			}
		}

		return CWantedNPCs::GetSchedule();
	}
	Schedule_t* GetScheduleOfType(int Type)
	{
		switch (Type)
		{
		case SCHED_CHASE_ENEMY:
			if (m_hEnemy->IsPlayer())
				return CWantedNPCs::GetScheduleOfType(Type);
			return GetScheduleOfType(SCHED_STANDOFF);
		}

		return CWantedNPCs::GetScheduleOfType(Type);
	}
	int IRelationship(CBaseEntity* pTarget) override
	{
		if (pTarget->IsPlayer())
		{
			auto player = (CBasePlayer*)pTarget;
			if (player->pev->health <= 25 || player->Hunger <= 250 || player->Thirst <= 250)
				return R_DL;
		}
		return CBaseMonster::IRelationship(pTarget);
	}
	void HandleAnimEvent(MonsterEvent_t* pEvent) override
	{
		switch (pEvent->event)
		{
		case 1:
		{
			if (m_hEnemy && m_hEnemy->IsPlayer())
			{
				CBaseEntity* target = m_hEnemy;
				auto player = (CBasePlayer*)target;
				if (player->pev->health <= 25)
					player->pev->health += gSkillData.healthkitCapacity;
				if (player->Hunger <= 250)
					player->Hunger += gSkillData.healthkitCapacity * 10;
				if (player->Thirst <= 250)
					player->Thirst += gSkillData.healthkitCapacity * 10;
				UTIL_ScreenFade(player, Vector(0, 255, 0), 1, 0, 64, 0);
				EMIT_SOUND(player->edict(), CHAN_AUTO, "player/fallscream.wav", 1, ATTN_IDLE);
				m_hEnemy = NULL;
			}
		}
		break;
		case 2:
		{
			// SetBodygroup(2, 1);
			int oldBody = pev->body;
			pev->body = (oldBody % 4) + 4 * 1;
		}
		break;
		case 3:
		{
			// SetBodygroup(2, 0);
			int oldBody = pev->body;
			pev->body = (oldBody % 4) + 4 * 0;
		}
		break;
		default: CTalkMonster::HandleAnimEvent(pEvent); break;
		}
	}
};

LINK_ENTITY_TO_CLASS(monster_twnwesta, CTwnwesta)

class CTwnwestb : public CTwnwesta
{
	void Spawn()
	{
		Precache();
		CWantedNPCs::Spawn();
		SET_MODEL(edict(), "models/twn2west.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);
		if (pev->body == -1)
			pev->body = RANDOM_LONG(0, 3);
	}
	void Precache()
	{
		PRECACHE_MODEL("models/twn2west.mdl");
		CTwnwesta::Precache();
	}
};

LINK_ENTITY_TO_CLASS(monster_twnwestb, CTwnwestb)

class CColonel : public CBaseMonster
{
	void Spawn()
	{
		Precache();

		SET_MODEL(ENT(pev), "models/colonel.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);

		pev->solid = SOLID_SLIDEBOX;
		pev->movetype = MOVETYPE_STEP;
		pev->health = gSkillData.zombieHealth;
		pev->view_ofs = VEC_VIEW; // position of the eyes relative to monster's origin.
		pev->yaw_speed = 100;

		m_bloodColor = BLOOD_COLOR_RED;
		m_flFieldOfView = 0.5f;	  // indicates the width of this monster's forward view cone ( as a dotproduct result )
		m_MonsterState = MONSTERSTATE_NONE;
		m_afCapability = bits_CAP_DOORS_GROUP;

		MonsterInit();
	}
	void Precache()
	{
		PRECACHE_MODEL("models/colonel.mdl");
	}
};

LINK_ENTITY_TO_CLASS(monster_colonel, CColonel)

class CTiedColonel : public CBaseMonster
{
	void Spawn()
	{
		Precache();
		SET_MODEL(edict(), "models/colonel_tied.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_DUCK);

		pev->solid = SOLID_SLIDEBOX;
		pev->movetype = MOVETYPE_STEP;
		pev->health = gSkillData.scientistHealth;
		pev->view_ofs = Vector(0, 0, 0); // position of the eyes relative to monster's origin.

		m_bloodColor = BLOOD_COLOR_RED;
		m_flFieldOfView = VIEW_FIELD_WIDE; // NOTE: we need a wide field of view so scientists will notice player and say hello
		m_MonsterState = MONSTERSTATE_NONE;
		
		MonsterInit();
	}
	void Precache()
	{
		PRECACHE_MODEL("models/colonel_tied.mdl");
	}
	void Use(CBaseEntity* pActivator, CBaseEntity* pCaller, USE_TYPE useType, float value) override
	{
		pev->sequence++;
		ResetSequenceInfo();
	}
};

LINK_ENTITY_TO_CLASS(monster_tied_colonel, CTiedColonel)

class CFeathers : public CBaseMonster
{
public:
	void Spawn()
	{
		pev->movetype = MOVETYPE_TOSS;
		pev->solid = SOLID_BBOX;
		SET_MODEL(edict(), "models/feathers.mdl");
		UTIL_SetSize(pev, Vector(0, 0, 0), Vector(0, 0, 0));
		pev->nextthink = gpGlobals->time + 0.1f;
		pev->dmgtime = gpGlobals->time + 10;
		pev->renderamt = 255;
		pev->framerate = 1;
		ResetSequenceInfo();
	}
	void Think()
	{
		pev->nextthink = gpGlobals->time + 0.1f;
		if (pev->dmgtime < gpGlobals->time)
		{
			pev->rendermode = kRenderTransTexture;
			pev->renderamt--;
		}
		if (pev->renderamt <= 0)
			UTIL_Remove(this);
		CBaseMonster::Think();
	}
};

LINK_ENTITY_TO_CLASS(feathers, CFeathers)

class CChicken : public CWantedNPCs
{
	void Spawn()
	{
		Precache();
		CWantedNPCs::Spawn();
		SET_MODEL(edict(), "models/chicken.mdl");
		UTIL_SetSize(pev, Vector(-8, -8, 0), Vector(8, 8, 16));
	}
	void Precache()
	{
		PRECACHE_MODEL("models/chicken.mdl");
		PRECACHE_MODEL("models/chickengibs.mdl");
		PRECACHE_MODEL("models/feathers.mdl");
		PRECACHE_MODEL("sprites/ballsmoke.spr");
		PRECACHE_SOUND("chicken/chick_attack.wav");
		PRECACHE_SOUND("chicken/chick_scream1.wav");
		PRECACHE_SOUND("chicken/chick_scream2.wav");
		PRECACHE_SOUND("chicken/chick_scream3.wav");
		PRECACHE_SOUND("chicken/chick_scream4.wav");
		PRECACHE_SOUND("chicken/chick_scream5.wav");
		PRECACHE_SOUND("chicken/chick_spawn.wav");
	}
	int Classify() { return CLASS_INSECT; }
	void IdleSound()
	{
		if (RANDOM_LONG(0, 1))
			EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("chicken/chick_scream%d.wav", RANDOM_LONG(3, 5)), 1, ATTN_IDLE);
	}
	void AlertSound()
	{
		if (RANDOM_LONG(0, 1))
			EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("chicken/chick_scream%d.wav", RANDOM_LONG(1, 2)), 1, ATTN_IDLE);
	}
	void DeathSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, "chicken/chick_attack.wav", 1, ATTN_IDLE);
	}
	void GibMonster()
	{
		TraceResult tr;
		bool gibbed = false;

		EMIT_SOUND(ENT(pev), CHAN_WEAPON, "chicken/chick_attack.wav", 1, ATTN_IDLE);

		if (CVAR_GET_FLOAT("violence_hgibs") != 0) // Only the player will ever get here
		{
			int cSplat;
			Create("feathers", pev->origin, pev->angles, edict());
			auto spr = CSprite::SpriteCreate("sprites/ballsmoke.spr", Center(), true);
			spr->SetTransparency(kRenderTransAdd, 255, 0, 0, 255, kRenderFxNoDissipation);
			spr->AnimateAndDie(15);
			spr->SetScale(0.5f);
			for (cSplat = 0; cSplat < 4; cSplat++)
			{
				CGib* pGib = GetClassPtr((CGib*)NULL);

				pGib->Spawn("models/chickengibs.mdl");
				pGib->pev->body = RANDOM_LONG(0, 3); // start at one to avoid throwing random amounts of skulls (0th gib)

				// spawn the gib somewhere in the monster's bounding volume
				pGib->pev->origin.x = pev->absmin.x + pev->size.x * (RANDOM_FLOAT(0, 1));
				pGib->pev->origin.y = pev->absmin.y + pev->size.y * (RANDOM_FLOAT(0, 1));
				pGib->pev->origin.z = pev->absmin.z + pev->size.z * (RANDOM_FLOAT(0, 1)) + 1; // absmin.z is in the floor because the engine subtracts 1 to enlarge the box

				// make the gib fly away from the attack vector
				pGib->pev->velocity = g_vecAttackDir * -1;

				// mix in some noise
				pGib->pev->velocity.x += RANDOM_FLOAT(-0.25, 0.25);
				pGib->pev->velocity.y += RANDOM_FLOAT(-0.25, 0.25);
				pGib->pev->velocity.z += RANDOM_FLOAT(-0.25, 0.25);

				pGib->pev->velocity = pGib->pev->velocity * RANDOM_FLOAT(300, 400);

				pGib->pev->avelocity.x = RANDOM_FLOAT(100, 200);
				pGib->pev->avelocity.y = RANDOM_FLOAT(100, 300);

				// copy owner's blood color
				pGib->m_bloodColor = (CBaseEntity::Instance(pev))->BloodColor();

				if (pev->health > -50)
				{
					pGib->pev->velocity = pGib->pev->velocity * 0.7;
				}
				else if (pev->health > -200)
				{
					pGib->pev->velocity = pGib->pev->velocity * 2;
				}
				else
				{
					pGib->pev->velocity = pGib->pev->velocity * 4;
				}

				pGib->pev->solid = SOLID_BBOX;
				UTIL_SetSize(pGib->pev, Vector(0, 0, 0), Vector(0, 0, 0));

				pGib->LimitVelocity();
			}
			gibbed = true;
		}

		if (gibbed)
		{
			// don't remove players!
			SetThink(&CBaseMonster::SUB_Remove);
			pev->nextthink = gpGlobals->time;
		}
		else
		{
			FadeMonster();
		}
	}
	Schedule_t* GetSchedule() override
	{
		// so we don't keep calling through the EHANDLE stuff
		CBaseEntity* pEnemy = m_hEnemy;

		if (HasConditions(bits_COND_HEAR_SOUND))
		{
			CSound* pSound;
			pSound = PBestSound();

			ASSERT(pSound != NULL);
			if (pSound && (pSound->m_iType & bits_SOUND_DANGER | bits_SOUND_COMBAT) != 0)
				return GetScheduleOfType(SCHED_TAKE_COVER_FROM_BEST_SOUND);
		}
		return CWantedNPCs::GetSchedule();
	}
	void Use(CBaseEntity* pActivator, CBaseEntity* pCaller, USE_TYPE useType, float value) override
	{
		if (!pActivator->IsPlayer())
			return;
		AlertSound();
		UTIL_Remove(this);
		Create("weapon_chicken", pActivator->Center(), pev->angles, edict());
		CSoundEnt::InsertSound(bits_SOUND_COMBAT, pev->origin, BRIGHT_GUN_FLASH, 1);
	}
	void Touch(CBaseEntity* pOther)
	{
		if (pev->owner && (pev->owner->v.flags & FL_CLIENT) != 0)
			pev->owner = NULL;
		CBaseMonster::Touch(pOther);
	}
	void MonsterThink()
	{
		if (pev->weapons == 1)
		{
			pev->dmgtime = gpGlobals->time + 10;
			pev->weapons = 0;
		}
		if (pev->dmgtime < gpGlobals->time && pev->dmgtime != 0)
			CGrenade::ShootContact(pev, Center(), pev->velocity);
		if (pev->dmgtime > gpGlobals->time)
			UTIL_Sparks(Center());
		CWantedNPCs::MonsterThink();
	}
};

LINK_ENTITY_TO_CLASS(monster_chicken, CChicken)

class CHorse : public CWantedNPCs
{
	void Spawn()
	{
		Precache();
		CWantedNPCs::Spawn();
		SET_MODEL(edict(), "models/horse.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);
	}
	void Precache()
	{
		PRECACHE_MODEL("models/horse.mdl");
		PRECACHE_MODEL("models/horsegibs.mdl");
		PRECACHE_SOUND("horse/horse1.wav");
		PRECACHE_SOUND("horse/horse2.wav");
		PRECACHE_SOUND("horse/horse3.wav");
		PRECACHE_SOUND("horse/horse4.wav");
		PRECACHE_SOUND("horse/horse5.wav");
		PRECACHE_SOUND("horse/horse6.wav");
		PRECACHE_SOUND("horse/horse7.wav");
		PRECACHE_SOUND("horse/horse8.wav");
		PRECACHE_SOUND("horse/horse9.wav");
		PRECACHE_SOUND("horse/pain.wav");
	}
	int Classify() { return CLASS_INSECT; }
	void IdleSound()
	{
		if (RANDOM_LONG(0, 1))
			EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("horse/horse%d.wav", RANDOM_LONG(1, 9)), 1, ATTN_IDLE);
	}
	void AlertSound()
	{
		IdleSound();
	}
	void PainSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, "horse/pain.wav", 1, ATTN_IDLE);
	}
	void DeathSound()
	{
		PainSound();
	}
	void HandleAnimEvent(MonsterEvent_t* pEvent) override
	{
		switch (pEvent->event)
		{
		case 1: break;
		default: CTalkMonster::HandleAnimEvent(pEvent); break;
		}
	}
	Schedule_t* GetSchedule() override
	{
		// so we don't keep calling through the EHANDLE stuff
		CBaseEntity* pEnemy = m_hEnemy;

		if (HasConditions(bits_COND_HEAR_SOUND))
		{
			CSound* pSound;
			pSound = PBestSound();

			ASSERT(pSound != NULL);
			if (pSound && (pSound->m_iType & bits_SOUND_DANGER | bits_SOUND_COMBAT) != 0)
				return GetScheduleOfType(SCHED_TAKE_COVER_FROM_BEST_SOUND);
		}
		return CWantedNPCs::GetSchedule();
	}
	bool DeadTakeDamage(entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType)
	{
		if ((pevAttacker->flags & FL_CLIENT) != 0 && (bitsDamageType & DMG_CLUB) != 0)
		{
			auto player = (CBasePlayer*)CBaseEntity::Instance(pevAttacker);
			player->Hunger += gSkillData.healthkitCapacity;
			if (player->Hunger > 1000)
				player->Hunger = 1000;
			EMIT_SOUND(player->edict(), CHAN_AUTO, "debris/flesh1.wav", 1, ATTN_IDLE);
			UTIL_Remove(this);
			auto spr = CSprite::SpriteCreate("sprites/pistol_smoke1.spr", pev->origin, true);
			spr->SetTransparency(kRenderTransAdd, 255, 0, 0, 16, kRenderFxNoDissipation);
			spr->AnimateAndDie(RANDOM_LONG(15, 30));
			pev->frags++;
			if (pev->frags >= 5)
			{
				Killed(pevAttacker, GIB_ALWAYS);
				return false;
			}
			return true;
		}
		return CWantedNPCs::DeadTakeDamage(pevInflictor, pevAttacker, flDamage, bitsDamageType);
	}
	void GibMonster()
	{
		TraceResult tr;
		bool gibbed = false;

		EMIT_SOUND(ENT(pev), CHAN_WEAPON, "common/bodysplat.wav", 1, ATTN_IDLE);

		if (CVAR_GET_FLOAT("violence_hgibs") != 0) // Only the player will ever get here
		{
			int cSplat;
			auto spr = CSprite::SpriteCreate("sprites/ballsmoke.spr", Center(), true);
			spr->SetTransparency(kRenderTransAdd, 255, 0, 0, 255, kRenderFxNoDissipation);
			spr->AnimateAndDie(15);
			spr->SetScale(0.5f);
			for (cSplat = 0; cSplat < 4; cSplat++)
			{
				CGib* pGib = GetClassPtr((CGib*)NULL);

				pGib->Spawn("models/horsegibs.mdl");
				pGib->pev->body = RANDOM_LONG(0, 3); // start at one to avoid throwing random amounts of skulls (0th gib)

				// spawn the gib somewhere in the monster's bounding volume
				pGib->pev->origin.x = pev->absmin.x + pev->size.x * (RANDOM_FLOAT(0, 1));
				pGib->pev->origin.y = pev->absmin.y + pev->size.y * (RANDOM_FLOAT(0, 1));
				pGib->pev->origin.z = pev->absmin.z + pev->size.z * (RANDOM_FLOAT(0, 1)) + 1; // absmin.z is in the floor because the engine subtracts 1 to enlarge the box

				// make the gib fly away from the attack vector
				pGib->pev->velocity = g_vecAttackDir * -1;

				// mix in some noise
				pGib->pev->velocity.x += RANDOM_FLOAT(-0.25, 0.25);
				pGib->pev->velocity.y += RANDOM_FLOAT(-0.25, 0.25);
				pGib->pev->velocity.z += RANDOM_FLOAT(-0.25, 0.25);

				pGib->pev->velocity = pGib->pev->velocity * RANDOM_FLOAT(300, 400);

				pGib->pev->avelocity.x = RANDOM_FLOAT(100, 200);
				pGib->pev->avelocity.y = RANDOM_FLOAT(100, 300);

				// copy owner's blood color
				pGib->m_bloodColor = (CBaseEntity::Instance(pev))->BloodColor();

				if (pev->health > -50)
				{
					pGib->pev->velocity = pGib->pev->velocity * 0.7;
				}
				else if (pev->health > -200)
				{
					pGib->pev->velocity = pGib->pev->velocity * 2;
				}
				else
				{
					pGib->pev->velocity = pGib->pev->velocity * 4;
				}

				pGib->pev->solid = SOLID_BBOX;
				UTIL_SetSize(pGib->pev, Vector(0, 0, 0), Vector(0, 0, 0));

				pGib->LimitVelocity();
			}
			gibbed = true;
		}

		if (gibbed)
		{
			// don't remove players!
			SetThink(&CBaseMonster::SUB_Remove);
			pev->nextthink = gpGlobals->time;
		}
		else
		{
			FadeMonster();
		}
	}
};

LINK_ENTITY_TO_CLASS(monster_horse, CHorse)

class CAnnie : public CWantedNPCs
{
	void Spawn()
	{
		Precache();
		CWantedNPCs::Spawn();
		SET_MODEL(edict(), "models/annie.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);
	}
	void Precache()
	{
		PRECACHE_MODEL("models/annie.mdl");
		PRECACHE_SOUND("annie/an_pain0.wav");
		PRECACHE_SOUND("annie/an_pain1.wav");
		PRECACHE_SOUND("annie/an_pain2.wav");
		PRECACHE_SOUND("annie/an_pain3.wav");
		PRECACHE_SOUND("annie/an_die0.wav");
		PRECACHE_SOUND("annie/an_die2.wav");
		PRECACHE_SOUND("annie/an_die3.wav");
		TalkInit();
		CTalkMonster::Precache();
	}
	void TalkInit()
	{
		m_szGrp[TLK_ANSWER] = "AN_ANSWER";
		m_szGrp[TLK_QUESTION] = "AN_QUESTION";
		m_szGrp[TLK_IDLE] = "AN_IDLE";
		m_szGrp[TLK_STARE] = "AN_STARE";
		m_szGrp[TLK_USE] = "AN_OK";
		m_szGrp[TLK_UNUSE] = "AN_WAIT";
		m_szGrp[TLK_STOP] = "AN_STOP";

		m_szGrp[TLK_NOSHOOT] = "AN_SCARED";
		m_szGrp[TLK_HELLO] = "AN_HELLO";

		m_szGrp[TLK_PLHURT1] = "!AN_CUREA";
		m_szGrp[TLK_PLHURT2] = "!AN_CUREB";
		m_szGrp[TLK_PLHURT3] = "!AN_CUREC";

		m_szGrp[TLK_PHELLO] = NULL;			  //"BA_PHELLO";		// UNDONE
		m_szGrp[TLK_PIDLE] = NULL;			  //"BA_PIDLE";			// UNDONE
		m_szGrp[TLK_PQUESTION] = "AN_PQUEST"; // UNDONE

		m_szGrp[TLK_SMELL] = "AN_SMELL";

		m_szGrp[TLK_WOUND] = "AN_WOUND";
		m_szGrp[TLK_MORTAL] = "AN_MORTAL";

		CTalkMonster::TalkInit();
	}
	void HandleAnimEvent(MonsterEvent_t* pEvent)
	{
		switch (pEvent->event)
		{
		case 3:
		{
			Vector vecShootOrigin;

			UTIL_MakeVectors(pev->angles);
			vecShootOrigin = pev->origin + Vector(0, 0, 55);
			Vector vecShootDir = ShootAtEnemy(vecShootOrigin);

			Vector angDir = UTIL_VecToAngles(vecShootDir);
			SetBlending(0, angDir.x);
			pev->effects = EF_MUZZLEFLASH;

			FireBullets(1, vecShootOrigin, vecShootDir, VECTOR_CONE_2DEGREES, 1024, BULLET_MONSTER_9MM);

			int pitchShift = RANDOM_LONG(0, 20);

			// Only shift about half the time
			if (pitchShift > 10)
				pitchShift = 0;
			else
				pitchShift -= 5;
			EMIT_SOUND_DYN(ENT(pev), CHAN_WEAPON, "weapons/357_shot1.wav", 1, ATTN_NORM, 0, 100 + pitchShift);

			CSoundEnt::InsertSound(bits_SOUND_COMBAT, pev->origin, 384, 0.3);

			// UNDONE: Reload?
			m_cAmmoLoaded--; // take away a bullet!
		}
		break;

		case 2:
			pev->body = 1;
			break;

		case 4:
			pev->body = 0;
			break;

		default:
			CTalkMonster::HandleAnimEvent(pEvent);
			break;
		}

	}
	Schedule_t* GetSchedule()
	{
		if (pev->body == 0)
			return GetScheduleOfType(SCHED_ARM_WEAPON);
		if (HasConditions(bits_COND_NEW_ENEMY))
			PlaySentence("AN_ATTACK", RANDOM_FLOAT(2.8, 3.2), VOL_NORM, ATTN_IDLE);
		return CWantedNPCs::GetSchedule();
	}
	bool CheckRangeAttack1(float flDot, float flDist) override
	{
		if (flDist <= 1024 && flDot >= 0.5f)
			return true;
		return false;
	}
	void PainSound()
	{
		const char* sound;
		switch (RANDOM_LONG(1, 4))
		{
		case 1: sound = "annie/an_pain0.wav"; break;
		case 2: sound = "annie/an_pain1.wav"; break;
		case 3: sound = "annie/an_pain2.wav"; break;
		case 4: sound = "annie/an_pain3.wav"; break;
		}
		EMIT_SOUND(edict(), CHAN_VOICE, sound, 1, ATTN_IDLE);
	}
	void DeathSound()
	{
		const char* sound;
		switch (RANDOM_LONG(1, 3))
		{
		case 1: sound = "annie/an_die0.wav"; break;
		case 2: sound = "annie/an_die2.wav"; break;
		case 3: sound = "annie/an_die3.wav"; break;
		}
		EMIT_SOUND(edict(), CHAN_VOICE, sound, 1, ATTN_IDLE);
	}
};

LINK_ENTITY_TO_CLASS(monster_annie, CAnnie)

class CCrispen : public CWantedNPCs
{
	void Spawn()
	{
		Precache();
		CWantedNPCs::Spawn();
		SET_MODEL(edict(), "models/crispen.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);
		if (pev->body == -1)
			pev->body = RANDOM_LONG(0, 1);
	}
	void Precache()
	{
		PRECACHE_MODEL("models/crispen.mdl");
		TalkInit();
		CWantedNPCs::Precache();
	}
	void TalkInit()
	{
		m_szGrp[TLK_ANSWER] = "CS_ANSWER";
		m_szGrp[TLK_QUESTION] = "CS_QUESTION";
		m_szGrp[TLK_IDLE] = "CS_IDLE";
		m_szGrp[TLK_STARE] = "CS_STARE";
		m_szGrp[TLK_USE] = "CS_OK";
		m_szGrp[TLK_UNUSE] = "CS_WAIT";
		m_szGrp[TLK_STOP] = "CS_STOP";

		m_szGrp[TLK_NOSHOOT] = "CS_SCARED";
		m_szGrp[TLK_HELLO] = "CS_HELLO";

		m_szGrp[TLK_PLHURT1] = "!CS_CUREA";
		m_szGrp[TLK_PLHURT2] = "!CS_CUREB";
		m_szGrp[TLK_PLHURT3] = "!CS_CUREC";

		m_szGrp[TLK_PHELLO] = NULL;			  //"BA_PHELLO";		// UNDONE
		m_szGrp[TLK_PIDLE] = NULL;			  //"BA_PIDLE";			// UNDONE
		m_szGrp[TLK_PQUESTION] = "CS_PQUEST"; // UNDONE

		m_szGrp[TLK_SMELL] = "CS_SMELL";

		m_szGrp[TLK_WOUND] = "CS_WOUND";
		m_szGrp[TLK_MORTAL] = "CS_MORTAL";

		CTalkMonster::TalkInit();
	}
};

LINK_ENTITY_TO_CLASS(monster_crispen, CCrispen)

class CHoss : public CWantedNPCs
{
	void Spawn()
	{
		Precache();
		CWantedNPCs::Spawn();
		SET_MODEL(edict(), "models/hoss.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);
		m_cAmmoLoaded = 6;
	}
	void Precache()
	{
		PRECACHE_MODEL("models/hoss.mdl");
		PRECACHE_SOUND("hoss/ho_pain0.wav");
		PRECACHE_SOUND("hoss/ho_pain1.wav");
		PRECACHE_SOUND("hoss/ho_pain2.wav");
		PRECACHE_SOUND("hoss/ho_die0.wav");
		PRECACHE_SOUND("hoss/ho_die2.wav");
		PRECACHE_SOUND("hoss/ho_die3.wav");
		TalkInit();
		CWantedNPCs::Precache();
	}
	void TalkInit()
	{
		m_szGrp[TLK_ANSWER] = "HO_ANSWER";
		m_szGrp[TLK_QUESTION] = "HO_QUESTION";
		m_szGrp[TLK_IDLE] = "HO_IDLE";
		m_szGrp[TLK_STARE] = "HO_STARE";
		m_szGrp[TLK_USE] = "HO_OK";
		m_szGrp[TLK_UNUSE] = "HO_WAIT";
		m_szGrp[TLK_STOP] = "HO_STOP";

		m_szGrp[TLK_NOSHOOT] = "HO_SCARED";
		m_szGrp[TLK_HELLO] = "HO_HELLO";

		m_szGrp[TLK_PLHURT1] = "!HO_CUREA";
		m_szGrp[TLK_PLHURT2] = "!HO_CUREB";
		m_szGrp[TLK_PLHURT3] = "!HO_CUREC";

		m_szGrp[TLK_PHELLO] = NULL;			  //"BA_PHELLO";		// UNDONE
		m_szGrp[TLK_PIDLE] = NULL;			  //"BA_PIDLE";			// UNDONE
		m_szGrp[TLK_PQUESTION] = "AN_PQUEST"; // UNDONE

		m_szGrp[TLK_SMELL] = "HO_SMELL";

		m_szGrp[TLK_WOUND] = "HO_WOUND";
		m_szGrp[TLK_MORTAL] = "HO_MORTAL";

		CWantedNPCs::TalkInit();
	}
	void PainSound()
	{
		const char* sound;
		switch (RANDOM_LONG(1, 3))
		{
		case 1: sound = "hoss/ho_pain0.wav"; break;
		case 2: sound = "hoss/ho_pain1.wav"; break;
		case 3: sound = "hoss/ho_pain2.wav"; break;
		}
		EMIT_SOUND(edict(), CHAN_VOICE, sound, 1, ATTN_IDLE);
	}
	void DeathSound()
	{
		const char* sound;
		switch (RANDOM_LONG(1, 3))
		{
		case 1: sound = "hoss/ho_die0.wav"; break;
		case 2: sound = "hoss/ho_die2.wav"; break;
		case 3: sound = "hoss/ho_die3.wav"; break;
		}
		EMIT_SOUND(edict(), CHAN_VOICE, sound, 1, ATTN_IDLE);
	}
	bool CheckRangeAttack1(float flDot, float flDist) override
	{
		if (flDist <= 1024 && flDot >= 0.5f)
			return true;
		return false;
	}
	void HandleAnimEvent(MonsterEvent_t* pEvent) override
	{
		switch (pEvent->event)
		{
		case 3:
		{
			Vector vecShootOrigin;

			UTIL_MakeVectors(pev->angles);
			vecShootOrigin = pev->origin + Vector(0, 0, 55);
			Vector vecShootDir = ShootAtEnemy(vecShootOrigin);

			Vector angDir = UTIL_VecToAngles(vecShootDir);
			SetBlending(0, angDir.x);
			pev->effects |= EF_MUZZLEFLASH;

			FireBullets(1, vecShootOrigin, vecShootDir, VECTOR_CONE_2DEGREES, 1024, BULLET_MONSTER_9MM);

			int pitchShift = RANDOM_LONG(0, 20);

			// Only shift about half the time
			if (pitchShift > 10)
				pitchShift = 0;
			else
				pitchShift -= 5;
			EMIT_SOUND_DYN(ENT(pev), CHAN_WEAPON, "weapons/357_shot1.wav", 1, ATTN_NORM, 0, 100 + pitchShift);

			CSoundEnt::InsertSound(bits_SOUND_COMBAT, pev->origin, 384, 0.3);

			// UNDONE: Reload?
			m_cAmmoLoaded--; // take away a bullet!
		}
		break;
		case 2:
			// barney's bodygroup switches here so he can pull gun from holster
			pev->body = 1;
			break;

		case 4:
			// change bodygroup to replace gun in holster
			pev->body = 0;
			break;

		default:
			CTalkMonster::HandleAnimEvent(pEvent);
		}
	}
	Schedule_t* GetSchedule() override
	{
		if (HasConditions(bits_COND_ENEMY_DEAD) && m_hEnemy == NULL)
		{
			PlaySentence("HO_KILL", 4, VOL_NORM, ATTN_IDLE);
			if (pev->body == 1)
				return GetScheduleOfType(SCHED_HOLSTER_WEAPON);
		}

		if (pev->body == 0 && HasConditions(bits_COND_SEE_ENEMY))
			return GetScheduleOfType(SCHED_ARM_WEAPON);

		if (m_cAmmoLoaded <= 0)
		{
			m_cAmmoLoaded = 6;
			return GetScheduleOfType(SCHED_RELOAD);
		}

		CWantedNPCs::GetSchedule();
	}
};

LINK_ENTITY_TO_CLASS(monster_hoss, CHoss)

class CDave : public CWantedNPCs
{
	void Spawn()
	{
		Precache();
		CWantedNPCs::Spawn();
		SET_MODEL(edict(), "models/dyndave.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);
		SetUse(&CDave::FollowerUse);
	}
	void Precache()
	{
		PRECACHE_MODEL("models/dyndave.mdl");
		PRECACHE_SOUND("dyndave/spit.wav");
		TalkInit();
		CWantedNPCs::Precache();
	}
	void TalkInit()
	{
		m_szGrp[TLK_ANSWER] = "DD_ANSWER";
		m_szGrp[TLK_QUESTION] = "DD_QUESTION";
		m_szGrp[TLK_IDLE] = "DD_IDLE";
		m_szGrp[TLK_STARE] = "DD_STARE";
		m_szGrp[TLK_USE] = "DD_OK";
		m_szGrp[TLK_UNUSE] = "DD_WAIT";
		m_szGrp[TLK_STOP] = "DD_STOP";

		m_szGrp[TLK_NOSHOOT] = "DD_SCARED";
		m_szGrp[TLK_HELLO] = "DD_HELLO";

		m_szGrp[TLK_PLHURT1] = "!DD_CUREA";
		m_szGrp[TLK_PLHURT2] = "!DD_CUREB";
		m_szGrp[TLK_PLHURT3] = "!DD_CUREC";

		m_szGrp[TLK_PHELLO] = NULL;			  //"BA_PHELLO";		// UNDONE
		m_szGrp[TLK_PIDLE] = NULL;			  //"BA_PIDLE";			// UNDONE
		m_szGrp[TLK_PQUESTION] = "DD_PQUEST"; // UNDONE

		m_szGrp[TLK_SMELL] = "DD_SMELL";

		m_szGrp[TLK_WOUND] = "DD_WOUND";
		m_szGrp[TLK_MORTAL] = "DD_MORTAL";

		CTalkMonster::TalkInit();
	}
};

LINK_ENTITY_TO_CLASS(monster_dave, CDave)

class CSkelly : public CBaseMonster
{
	void Spawn()
	{
		Precache();
		SET_MODEL(edict(), "models/skeleton.mdl");
		pev->solid = SOLID_BBOX;
		pev->movetype = MOVETYPE_TOSS;
	}
	void Precache()
	{
		PRECACHE_MODEL("models/skeleton.mdl");
	}
};

LINK_ENTITY_TO_CLASS(monster_skelly, CSkelly)

//=========================================================
// ********** Dead Props **********
//=========================================================

class CDeadProps : public CBaseMonster
{
public:
	void Spawn() override;
	int Classify() override { return CLASS_PLAYER_ALLY; }

	bool KeyValue(KeyValueData* pkvd) override;

	int m_iPose; // which sequence to display	-- temporary, don't need to save
};

void CDeadProps::Spawn()
{
	pev->effects = 0;
	pev->yaw_speed = 8;
	pev->sequence = 0;
	m_bloodColor = BLOOD_COLOR_RED;
	pev->health = 8; // Corpses have less health
	MonsterInitDead();
}

bool CDeadProps::KeyValue(KeyValueData* pkvd)
{
	if (FStrEq(pkvd->szKeyName, "pose"))
	{
		m_iPose = atoi(pkvd->szValue);
		return true;
	}

	return CBaseMonster::KeyValue(pkvd);
}

//=========================================================
// Dead Town West A
//=========================================================

class CDeadTwnWestA : public CDeadProps
{
public:
	void Spawn() override;
	static const char* m_szPoses[7];
};

const char* CDeadTwnWestA::m_szPoses[] = {"lying_on_back", "lying_on_stomach", "dead_sitting", "dead_hang", "dead_table1", "dead_table2", "dead_table3"};

LINK_ENTITY_TO_CLASS(monster_twnwesta_dead, CDeadTwnWestA)

void CDeadTwnWestA::Spawn()
{
	CDeadProps::Spawn();
	PRECACHE_MODEL("models/twnwesta.mdl");
	SET_MODEL(ENT(pev), "models/twnwesta.mdl");
	pev->sequence = LookupSequence(m_szPoses[m_iPose]);
	if (pev->sequence == -1)
	{
		ALERT(at_console, "Dead twnwesta with bad pose\n");
	}
	MonsterInitDead();
}

//=========================================================
// Dead Town West B
//=========================================================

class CDeadTwnWestB : public CDeadProps
{
public:
	void Spawn() override;
	static const char* m_szPoses[7];
};

const char* CDeadTwnWestB::m_szPoses[] = {"lying_on_back", "lying_on_stomach", "dead_sitting", "dead_hang", "dead_table1", "dead_table2", "dead_table3"};

LINK_ENTITY_TO_CLASS(monster_twnwestb_dead, CDeadTwnWestB)

void CDeadTwnWestB::Spawn()
{
	CDeadProps::Spawn();
	PRECACHE_MODEL("models/twn2west.mdl");
	SET_MODEL(ENT(pev), "models/twn2west.mdl");
	pev->sequence = LookupSequence(m_szPoses[m_iPose]);
	if (pev->sequence == -1)
	{
		ALERT(at_console, "Dead twnwestb with bad pose\n");
	}
	MonsterInitDead();
}

//=========================================================
// Dead Hoss
//=========================================================

class CDeadHoss : public CDeadProps
{
public:
	void Spawn() override;
	static const char* m_szPoses[7];
};

const char* CDeadHoss::m_szPoses[] = {"lying_on_back", "lying_on_stomach", "dead_sitting", "dead_hang", "dead_table1", "dead_table2", "dead_table3"};

LINK_ENTITY_TO_CLASS(monster_hoss_dead, CDeadHoss)

void CDeadHoss::Spawn()
{
	CDeadProps::Spawn();
	PRECACHE_MODEL("models/hoss.mdl");
	SET_MODEL(ENT(pev), "models/hoss.mdl");
	pev->sequence = LookupSequence(m_szPoses[m_iPose]);
	if (pev->sequence == -1)
	{
		ALERT(at_console, "Dead hoss with bad pose\n");
	}
	MonsterInitDead();
}

//=========================================================
// Dead Cowboy
//=========================================================

class CDeadCowboy : public CDeadProps
{
public:
	void Spawn() override;
	static const char* m_szPoses[3];
};

const char* CDeadCowboy::m_szPoses[] = {"deadstomach", "deadside", "deadsitting"};

LINK_ENTITY_TO_CLASS(monster_cowboy_dead, CDeadCowboy)

void CDeadCowboy::Spawn()
{
	CDeadProps::Spawn();
	PRECACHE_MODEL("models/cowboy.mdl");
	SET_MODEL(ENT(pev), "models/cowboy.mdl");
	pev->sequence = LookupSequence(m_szPoses[m_iPose]);
	if (pev->sequence == -1)
	{
		ALERT(at_console, "Dead Cowboy with bad pose\n");
	}
}

//=========================================================
// Flags
//=========================================================

class CFlags : public CBaseAnimating
{
	void Spawn()
	{
		Precache();
		if (FClassnameIs(pev, "monster_flag1"))
			SET_MODEL(edict(), "models/flag1.mdl");
		else if (FClassnameIs(pev, "monster_flag2"))
			SET_MODEL(edict(), "models/flag2.mdl");
		else if (FClassnameIs(pev, "monster_flag3"))
			SET_MODEL(edict(), "models/flag3.mdl");
		else
			SET_MODEL(edict(), "models/flag4.mdl");
		ResetSequenceInfo();
	}
	void Precache()
	{
		if (FClassnameIs(pev, "monster_flag1"))
			PRECACHE_MODEL("models/flag1.mdl");
		else if (FClassnameIs(pev, "monster_flag2"))
			PRECACHE_MODEL("models/flag2.mdl");
		else if (FClassnameIs(pev, "monster_flag3"))
			PRECACHE_MODEL("models/flag3.mdl");
		else
			PRECACHE_MODEL("models/flag4.mdl");
	}
};

LINK_ENTITY_TO_CLASS(monster_flag1, CFlags)
LINK_ENTITY_TO_CLASS(monster_flag2, CFlags)
LINK_ENTITY_TO_CLASS(monster_flag3, CFlags)
LINK_ENTITY_TO_CLASS(monster_flag4, CFlags)

class CMasala : public CWantedNPCs
{
public:
	void Spawn()
	{
		Precache();
		CWantedNPCs::Spawn();
		SET_MODEL(edict(), "models/masala.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);
	}
	void Precache()
	{
		PRECACHE_MODEL("models/masala.mdl");
		TalkInit();
		CTalkMonster::Precache();
	}
	void TalkInit()
	{
		m_szGrp[TLK_ANSWER] = "NB_ANSWER";
		m_szGrp[TLK_QUESTION] = "NB_QUESTION";
		m_szGrp[TLK_IDLE] = "NB_IDLE";
		m_szGrp[TLK_STARE] = "NB_STARE";
		m_szGrp[TLK_USE] = "NB_OK";
		m_szGrp[TLK_UNUSE] = "NB_WAIT";
		m_szGrp[TLK_STOP] = "NB_STOP";

		m_szGrp[TLK_NOSHOOT] = "NB_SCARED";
		m_szGrp[TLK_HELLO] = "NB_HELLO";

		m_szGrp[TLK_PLHURT1] = "!NB_CUREA";
		m_szGrp[TLK_PLHURT2] = "!NB_CUREB";
		m_szGrp[TLK_PLHURT3] = "!NB_CUREC";

		m_szGrp[TLK_PHELLO] = NULL;			  //"BA_PHELLO";		// UNDONE
		m_szGrp[TLK_PIDLE] = NULL;			  //"BA_PIDLE";			// UNDONE
		m_szGrp[TLK_PQUESTION] = "NB_PQUEST"; // UNDONE

		m_szGrp[TLK_SMELL] = "NB_SMELL";

		m_szGrp[TLK_WOUND] = "NB_WOUND";
		m_szGrp[TLK_MORTAL] = "NB_MORTAL";

		CTalkMonster::TalkInit();
	}
};

LINK_ENTITY_TO_CLASS(monster_masala, CMasala)

class CNagatow : public CWantedNPCs
{
public:
	void Spawn()
	{
		Precache();
		CWantedNPCs::Spawn();
		SET_MODEL(edict(), "models/nagatow.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);
	}
	void Precache()
	{
		PRECACHE_MODEL("models/nagatow.mdl");
		TalkInit();
		CTalkMonster::Precache();
	}
	void TalkInit()
	{
		m_szGrp[TLK_ANSWER] = "NI_ANSWER";
		m_szGrp[TLK_QUESTION] = "NI_QUESTION";
		m_szGrp[TLK_IDLE] = "NI_IDLE";
		m_szGrp[TLK_STARE] = "NI_STARE";
		m_szGrp[TLK_USE] = "NI_OK";
		m_szGrp[TLK_UNUSE] = "NI_WAIT";
		m_szGrp[TLK_STOP] = "NI_STOP";

		m_szGrp[TLK_NOSHOOT] = "NI_SCARED";
		m_szGrp[TLK_HELLO] = "NI_HELLO";

		m_szGrp[TLK_PLHURT1] = "!NI_CUREA";
		m_szGrp[TLK_PLHURT2] = "!NI_CUREB";
		m_szGrp[TLK_PLHURT3] = "!NI_CUREC";

		m_szGrp[TLK_PHELLO] = NULL;			  //"BA_PHELLO";		// UNDONE
		m_szGrp[TLK_PIDLE] = NULL;			  //"BA_PIDLE";			// UNDONE
		m_szGrp[TLK_PQUESTION] = "NI_PQUEST"; // UNDONE

		m_szGrp[TLK_SMELL] = "NI_SMELL";

		m_szGrp[TLK_WOUND] = "NI_WOUND";
		m_szGrp[TLK_MORTAL] = "NI_MORTAL";

		CTalkMonster::TalkInit();
	}
};

LINK_ENTITY_TO_CLASS(monster_nagatow, CNagatow)

//=========================================================
// Dead Nagatow
//=========================================================

class CDeadNagatow : public CDeadProps
{
public:
	void Spawn() override;
	static const char* m_szPoses[7];
};

const char* CDeadNagatow::m_szPoses[] = {"lying_on_back", "lying_on_stomach", "dead_sitting", "dead_hang", "dead_table1", "dead_table2", "dead_table3"};

LINK_ENTITY_TO_CLASS(monster_nagatow_dead, CDeadNagatow)

void CDeadNagatow::Spawn()
{
	CDeadProps::Spawn();
	PRECACHE_MODEL("models/nagatow.mdl");
	SET_MODEL(ENT(pev), "models/nagatow.mdl");
	pev->sequence = LookupSequence(m_szPoses[m_iPose]);
	if (pev->sequence == -1)
	{
		ALERT(at_console, "Dead nagatow with bad pose\n");
	}
	MonsterInitDead();
}

//=========================================================
// Mexican Townies
//=========================================================

class CTownMex : public CTwnwesta
{
public:
	void Spawn()
	{
		Precache();
		CWantedNPCs::Spawn();
		SET_MODEL(edict(), "models/townmex.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);
		if (pev->body == -1)
			pev->body = RANDOM_LONG(0, 3);
	}
	void Precache()
	{
		PRECACHE_MODEL("models/townmex.mdl");
		TalkInit();
		CWantedNPCs::Precache();
	}
	void TalkInit()
	{
		m_szGrp[TLK_ANSWER] = "MN_ANSWER";
		m_szGrp[TLK_QUESTION] = "MN_QUESTION";
		m_szGrp[TLK_IDLE] = "MN_IDLE";
		m_szGrp[TLK_STARE] = "MN_STARE";
		m_szGrp[TLK_USE] = "MN_OK";
		m_szGrp[TLK_UNUSE] = "MN_WAIT";
		m_szGrp[TLK_STOP] = "MN_STOP";

		m_szGrp[TLK_NOSHOOT] = "MN_SCARED";
		m_szGrp[TLK_HELLO] = "MN_HELLO";

		m_szGrp[TLK_PLHURT1] = "!MN_CUREA";
		m_szGrp[TLK_PLHURT2] = "!MN_CUREB";
		m_szGrp[TLK_PLHURT3] = "!MN_CUREC";

		m_szGrp[TLK_PHELLO] = NULL;			  //"BA_PHELLO";		// UNDONE
		m_szGrp[TLK_PIDLE] = NULL;			  //"BA_PIDLE";			// UNDONE
		m_szGrp[TLK_PQUESTION] = "MN_PQUEST"; // UNDONE

		m_szGrp[TLK_SMELL] = "MN_SMELL";

		m_szGrp[TLK_WOUND] = "MN_WOUND";
		m_szGrp[TLK_MORTAL] = "MN_MORTAL";

		CWantedNPCs::TalkInit();
	}
};

LINK_ENTITY_TO_CLASS(monster_townmex, CTownMex)

//=========================================================
// Dead Mexican Townies
//=========================================================

class CDeadTownMex : public CDeadProps
{
public:
	void Spawn() override;
	static const char* m_szPoses[7];
};

const char* CDeadTownMex::m_szPoses[] = {"lying_on_back", "lying_on_stomach", "dead_sitting", "dead_hang", "dead_table1", "dead_table2", "dead_table3"};

LINK_ENTITY_TO_CLASS(monster_townmex_dead, CDeadTownMex)

void CDeadTownMex::Spawn()
{
	CDeadProps::Spawn();
	PRECACHE_MODEL("models/townmex.mdl");
	SET_MODEL(ENT(pev), "models/townmex.mdl");
	pev->sequence = LookupSequence(m_szPoses[m_iPose]);
	if (pev->sequence == -1)
	{
		ALERT(at_console, "Dead townmex with bad pose\n");
	}
	MonsterInitDead();
}