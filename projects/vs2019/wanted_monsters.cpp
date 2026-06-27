#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "squadmonster.h"
#include "soundent.h"
#include "game.h"
#include "player.h"
#include "effects.h"

class CWantedMonster : public CSquadMonster
{
public:
	void Spawn()
	{
		pev->solid = SOLID_SLIDEBOX;
		pev->movetype = MOVETYPE_STEP;
		pev->view_ofs = Vector(0, 0, 50); // position of the eyes relative to monster's origin.
		pev->yaw_speed = 100;

		m_bloodColor = BLOOD_COLOR_GREEN;
		m_flFieldOfView = VIEW_FIELD_WIDE; // NOTE: we need a wide field of view so scientists will notice player and say hello
		m_MonsterState = MONSTERSTATE_NONE;
		m_afCapability = bits_CAP_HEAR | bits_CAP_TURN_HEAD | bits_CAP_OPEN_DOORS | bits_CAP_AUTO_DOORS | bits_CAP_SQUAD;

		MonsterInit();
	}
	int Classify() { return CLASS_ALIEN_MONSTER; }
	void CustomGibMonster(const char* model)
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

				pGib->Spawn(model);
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

class CSnake : public CWantedMonster
{
	void Spawn()
	{
		Precache();
		CWantedMonster::Spawn();
		SET_MODEL(edict(), "models/snake.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_DUCK);
		m_bloodColor = BLOOD_COLOR_RED;
		InitBoneControllers();
	}
	void Precache()
	{
		PRECACHE_MODEL("models/snake.mdl");
		PRECACHE_MODEL("models/snakegibs.mdl");
		PRECACHE_SOUND("snake/snake_bite1.wav");
		PRECACHE_SOUND("snake/snake_bite2.wav");
		PRECACHE_SOUND("snake/snake_idle1.wav");
		PRECACHE_SOUND("snake/snake_idle2.wav");
		PRECACHE_SOUND("snake/snake_pain1.wav");
		PRECACHE_SOUND("snake/snake_pain2.wav");
	}
	void HandleAnimEvent(MonsterEvent_t* pEvent) override
	{
		switch (pEvent->event)
		{
		case 1:
		case 2:
		{
			if (m_hEnemy)
			{
				m_hEnemy->TakeDamage(pev, pev, gSkillData.headcrabDmgBite, DMG_CLUB);
				UTIL_BloodDrips(m_hEnemy->Center(), pev->velocity, m_hEnemy->BloodColor(), 255);
				UTIL_MakeVectors(pev->angles);
				SetBlending(0, UTIL_VecToAngles(ShootAtEnemy(pev->origin + Vector(0, 0, 55))).x);
			}
			EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("snake/snake_bite%d.wav", RANDOM_LONG(1, 2)), 1, ATTN_IDLE);
		}
		break;
		default:
			CWantedMonster::HandleAnimEvent(pEvent);
			break;
		}
	}
	void AlertSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("snake/snake_idle%d.wav", RANDOM_LONG(1, 2)), 1, ATTN_IDLE);
	}
	void DeathSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("snake/snake_pain%d.wav", RANDOM_LONG(1, 2)), 1, ATTN_IDLE);
	}
	bool TakeDamage(entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType) override
	{
		if ((pevAttacker->flags & FL_CLIENT) != 0 && (bitsDamageType & DMG_CLUB) != 0)
		{
			auto player = (CBasePlayer*)CBaseEntity::Instance(pevAttacker);
			player->Hunger += gSkillData.healthkitCapacity;
			if (player->Hunger > 1000)
				player->Hunger = 1000;
			EMIT_SOUND(player->edict(), CHAN_AUTO, "debris/flesh1.wav", 1, ATTN_IDLE);
		}
		return CWantedMonster::TakeDamage(pevInflictor, pevAttacker, flDamage, bitsDamageType);
	}
	void GibMonster() override
	{
		CustomGibMonster("models/snakegibs.mdl");
	}
};

LINK_ENTITY_TO_CLASS(monster_snake, CSnake)

class CPuma : public CWantedMonster
{
	void Spawn()
	{
		Precache();
		CWantedMonster::Spawn();
		SET_MODEL(edict(), "models/puma.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_DUCK);
		m_bloodColor = BLOOD_COLOR_RED;
	}
	void Precache()
	{
		PRECACHE_MODEL("models/puma.mdl");
		PRECACHE_MODEL("models/pumagibs.mdl");
		PRECACHE_SOUND("puma/alert1.wav");
		PRECACHE_SOUND("puma/alert2.wav");
		PRECACHE_SOUND("puma/alert3.wav");
		PRECACHE_SOUND("puma/attack1.wav");
		PRECACHE_SOUND("puma/attack2.wav");
		PRECACHE_SOUND("puma/die1.wav");
		PRECACHE_SOUND("puma/die2.wav");
		PRECACHE_SOUND("puma/die3.wav");
		PRECACHE_SOUND("puma/hunt1.wav");
		PRECACHE_SOUND("puma/hunt2.wav");
		PRECACHE_SOUND("puma/hunt3.wav");
		PRECACHE_SOUND("puma/idle1.wav");
		PRECACHE_SOUND("puma/idle2.wav");
		PRECACHE_SOUND("puma/idle3.wav");
		PRECACHE_SOUND("puma/miss1.wav");
		PRECACHE_SOUND("puma/miss2.wav");
		PRECACHE_SOUND("puma/pain1.wav");
		PRECACHE_SOUND("puma/pain2.wav");
		PRECACHE_SOUND("puma/pain3.wav");
	}
	void HandleAnimEvent(MonsterEvent_t* pEvent) override
	{
		switch (pEvent->event)
		{
		case 1:
		{
			if (m_hEnemy)
			{
				m_hEnemy->TakeDamage(pev, pev, gSkillData.headcrabDmgBite, DMG_CLUB);
				UTIL_BloodDrips(m_hEnemy->Center(), pev->velocity, m_hEnemy->BloodColor(), 255);
				EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("puma/attack%d.wav", RANDOM_LONG(1, 2)), 1, ATTN_IDLE);
			}
			else
				EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("puma/miss%d.wav", RANDOM_LONG(1, 2)), 1, ATTN_IDLE);
		}
		break;
		case 2:
		{
			ClearBits(pev->flags, FL_ONGROUND);

			UTIL_SetOrigin(pev, pev->origin + Vector(0, 0, 1)); // take him off ground so engine doesn't instantly reset onground
			UTIL_MakeVectors(pev->angles);

			Vector vecJumpDir;
			if (m_hEnemy != NULL)
			{
				float gravity = g_psv_gravity->value;
				if (gravity <= 1)
					gravity = 1;

				// How fast does the headcrab need to travel to reach that height given gravity?
				float height = (m_hEnemy->pev->origin.z + m_hEnemy->pev->view_ofs.z - pev->origin.z);
				if (height < 16)
					height = 16;
				float speed = sqrt(2 * gravity * height);
				float time = speed / gravity;

				// Scale the sideways velocity to get there at the right time
				vecJumpDir = (m_hEnemy->pev->origin + m_hEnemy->pev->view_ofs - pev->origin);
				vecJumpDir = vecJumpDir * (1.0 / time);

				// Speed to offset gravity at the desired height
				vecJumpDir.z = speed;

				// Don't jump too far/fast
				float distance = vecJumpDir.Length();

				if (distance > 650)
				{
					vecJumpDir = vecJumpDir * (650.0 / distance);
				}
			}
			else
			{
				// jump hop, don't care where
				vecJumpDir = Vector(gpGlobals->v_forward.x, gpGlobals->v_forward.y, gpGlobals->v_up.z) * 350;
			}

			EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("puma/hunt%d.wav", RANDOM_LONG(1, 3)), 1, ATTN_IDLE);

			pev->velocity = vecJumpDir;
			m_flNextAttack = gpGlobals->time + 2;
		}
		break;
		default:
			CWantedMonster::HandleAnimEvent(pEvent);
			break;
		}
	}
	bool CheckRangeAttack1(float flDot, float flDist)
	{
		if (FBitSet(pev->flags, FL_ONGROUND) && flDist <= 256 && flDot >= 0.65f && m_flNextAttack < gpGlobals->time)
			return true;
		return false;
	}
	void EXPORT LeapTouch(CBaseEntity* pOther)
	{
		if (0 == pOther->pev->takedamage || pOther->Classify() == Classify())
			return;

		// Don't hit if back on ground
		if (!FBitSet(pev->flags, FL_ONGROUND))
		{
			EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("puma/attack%d.wav", RANDOM_LONG(1, 2)), 1, ATTN_IDLE);
			pOther->TakeDamage(pev, pev, gSkillData.headcrabDmgBite, DMG_SLASH);
		}

		SetTouch(NULL);
	}
	void StartTask(Task_t* pTask)
	{
		m_iTaskStatus = TASKSTATUS_RUNNING;

		switch (pTask->iTask)
		{
		case TASK_RANGE_ATTACK1:
		{
			EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("puma/hunt%d.wav", RANDOM_LONG(1, 3)), 1, ATTN_IDLE);
			m_IdealActivity = ACT_RANGE_ATTACK1;
			SetTouch(&CPuma::LeapTouch);
			break;
		}
		default:
		{
			CBaseMonster::StartTask(pTask);
		}
		}
	}
	void IdleSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("puma/idle%d.wav", RANDOM_LONG(1, 3)), 1, ATTN_IDLE);
	}
	void AlertSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("puma/alert%d.wav", RANDOM_LONG(1, 2)), 1, ATTN_IDLE);
	}
	void PainSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("puma/pain%d.wav", RANDOM_LONG(1, 3)), 1, ATTN_IDLE);
	}
	void DeathSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("puma/die%d.wav", RANDOM_LONG(1, 3)), 1, ATTN_IDLE);
	}
	bool TakeDamage(entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType) override
	{
		if ((pevAttacker->flags & FL_CLIENT) != 0 && (bitsDamageType & DMG_CLUB) != 0)
		{
			auto player = (CBasePlayer*)CBaseEntity::Instance(pevAttacker);
			player->Hunger += gSkillData.healthkitCapacity;
			if (player->Hunger > 1000)
				player->Hunger = 1000;
			EMIT_SOUND(player->edict(), CHAN_AUTO, "debris/flesh1.wav", 1, ATTN_IDLE);
		}
		return CWantedMonster::TakeDamage(pevInflictor, pevAttacker, flDamage, bitsDamageType);
	}
	void GibMonster() override
	{
		CustomGibMonster("models/pumagibs.mdl");
	}
};

LINK_ENTITY_TO_CLASS(monster_puma, CPuma)

class CBear : public CWantedMonster
{
	void Spawn()
	{
		Precache();
		CWantedMonster::Spawn();
		SET_MODEL(edict(), "models/bear.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);
		pev->health = gSkillData.gargantuaHealth;
		m_bloodColor = BLOOD_COLOR_RED;
		MonsterInit();
	}
	void Precache()
	{
		PRECACHE_MODEL("models/bear.mdl");
		PRECACHE_MODEL("models/beargibs.mdl");
		PRECACHE_SOUND("grizzly/alert1.wav");
		PRECACHE_SOUND("grizzly/alert2.wav");
		PRECACHE_SOUND("grizzly/alert3.wav");
		PRECACHE_SOUND("grizzly/attack1.wav");
		PRECACHE_SOUND("grizzly/attack2.wav");
		PRECACHE_SOUND("grizzly/die1.wav");
		PRECACHE_SOUND("grizzly/die2.wav");
		PRECACHE_SOUND("grizzly/die3.wav");
		PRECACHE_SOUND("grizzly/hunt1.wav");
		PRECACHE_SOUND("grizzly/hunt2.wav");
		PRECACHE_SOUND("grizzly/hunt3.wav");
		PRECACHE_SOUND("grizzly/idle1.wav");
		PRECACHE_SOUND("grizzly/idle2.wav");
		PRECACHE_SOUND("grizzly/idle3.wav");
		PRECACHE_SOUND("grizzly/miss1.wav");
		PRECACHE_SOUND("grizzly/miss2.wav");
		PRECACHE_SOUND("grizzly/pain1.wav");
		PRECACHE_SOUND("grizzly/pain2.wav");
		PRECACHE_SOUND("grizzly/pain3.wav");
	}
	void IdleSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("grizzly/idle%d.wav", RANDOM_LONG(1, 3)), 1, ATTN_IDLE);
	}
	void AlertSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("grizzly/alert%d.wav", RANDOM_LONG(1, 3)), 1, ATTN_IDLE);
	}
	void PainSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("grizzly/pain%d.wav", RANDOM_LONG(1, 3)), 1, ATTN_IDLE);
	}
	void DeathSound()
	{
		EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("grizzly/die%d.wav", RANDOM_LONG(1, 3)), 1, ATTN_IDLE);
	}
	bool CheckRangeAttack1(float flDot, float flDist) { return false; }
	bool CheckMeleeAttack1(float flDot, float flDist) { return false; }
	bool CheckMeleeAttack2(float flDot, float flDist)
	{
		if (flDist <= 128 && flDot >= 0.7)
		{
			return true;
		}
		return false;
	}
	void HandleAnimEvent(MonsterEvent_t* pEvent) override
	{
		switch (pEvent->event)
		{
		case 1:
		{
			if (m_hEnemy)
			{
				if ((m_hEnemy->Center() - Center()).Length2D() < 256)
				{
					m_hEnemy->TakeDamage(pev, pev, gSkillData.gargantuaDmgSlash, DMG_CLUB);
					UTIL_BloodDrips(m_hEnemy->Center(), pev->velocity, m_hEnemy->BloodColor(), 255);
					EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("grizzly/attack%d.wav", RANDOM_LONG(1, 2)), 1, ATTN_IDLE);
				}
				else
					EMIT_SOUND(edict(), CHAN_VOICE, UTIL_VarArgs("grizzly/miss%d.wav", RANDOM_LONG(1, 2)), 1, ATTN_IDLE);
			}
		}
		break;
		default:
			CWantedMonster::HandleAnimEvent(pEvent);
			break;
		}
	}
	void GibMonster() override
	{
		CustomGibMonster("models/beargibs.mdl");
	}
};

LINK_ENTITY_TO_CLASS(monster_bear, CBear)