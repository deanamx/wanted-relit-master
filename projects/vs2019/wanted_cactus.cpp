#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "player.h"

class CItemCactus : public CBaseMonster
{
	void Spawn() override
	{
		Precache();

		SET_MODEL(ENT(pev), "models/cactus.mdl");
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);

		pev->solid = SOLID_SLIDEBOX;
		pev->movetype = MOVETYPE_STEP;
		pev->health = 100;

		MonsterInit();
	}
	void Precache() override
	{
		PRECACHE_MODEL("models/cactus.mdl");
		PRECACHE_MODEL("models/cactusgibs.mdl");
		PRECACHE_SOUND("items/smallmedkit1.wav");
	}
	bool TakeDamage(entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType) override
	{
		GibMonster(1);
		if ((pevAttacker->flags & FL_CLIENT) != 0 && (bitsDamageType & (DMG_CLUB | DMG_SLASH)) != 0)
		{
			auto player = (CBasePlayer*)CBaseEntity::Instance(pevAttacker);
			if (player->Thirst < 1000)
			{
				player->Thirst += gSkillData.healthkitCapacity;
				if (player->Thirst > 1000)
					player->Thirst = 1000;
			}
			else if (player->Hunger < 1000)
			{
				player->Hunger += gSkillData.healthkitCapacity;
				if (player->Hunger > 1000)
					player->Hunger = 1000;
			}
			EMIT_SOUND(ENT(player->pev), CHAN_ITEM, "items/smallmedkit1.wav", 1, ATTN_NORM);
		}
		return CBaseMonster::TakeDamage(pevInflictor, pevAttacker, flDamage, bitsDamageType);
	}
	void Killed(entvars_t* pevAttacker, int iGib)
	{
		GibMonster(10);
		UTIL_Remove(this);
	}
	void GibMonster(int number)
	{
		for (int cSplat = 0; cSplat < number; cSplat++)
		{
			CGib* pGib = GetClassPtr((CGib*)NULL);
			pGib->Spawn("models/cactusgibs.mdl");
			pGib->pev->owner = edict();
			pGib->pev->body = RANDOM_LONG(0, 3);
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
				pGib->pev->velocity = pGib->pev->velocity * 0.7f;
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
	}
};

LINK_ENTITY_TO_CLASS(item_cactus, CItemCactus)