/***
*
*	Copyright (c) 1996-2001, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "weapons.h"
#include "player.h"
#include "gamerules.h"

// If you want the "legacy" controls where primary attack is "throw first charge / detonate" and secondary attack is
// "throw extra" charge, simply comment this define.
#define MODERN_SATCHEL_CONTROLS

class CSatchelCharge : public CGrenade
{
	void Spawn() override;
	void Precache() override;
	void BounceSound() override;

	void EXPORT SatchelSlide(CBaseEntity* pOther);
	void EXPORT SatchelThink();

	void TraceAttack(entvars_t* pevAttacker, float flDamage, Vector vecDir, TraceResult* ptr, int bitsDamageType) override;
	void Killed(entvars_t* pevAttacker, int iGib);

public:
	void Deactivate();
};
LINK_ENTITY_TO_CLASS(monster_satchel, CSatchelCharge);

//=========================================================
// Deactivate - do whatever it is we do to an orphaned
// satchel when we don't want it in the world anymore.
//=========================================================
void CSatchelCharge::Deactivate()
{
	pev->solid = SOLID_NOT;
	UTIL_Remove(this);
}


void CSatchelCharge::Spawn()
{
	Precache();
	// motor
	pev->movetype = MOVETYPE_TOSS;
	pev->solid = SOLID_BBOX;
	pev->takedamage = DAMAGE_YES;
	pev->health = 100;

	SET_MODEL(ENT(pev), "models/w_beartrap.mdl");
	//UTIL_SetSize(pev, Vector( -16, -16, -4), Vector(16, 16, 32));	// Old box -- size of headcrab monsters/players get blocked by this
	UTIL_SetSize(pev, Vector(-4, -4, -4), Vector(4, 4, 4)); // Uses point-sized, and can be stepped over
	UTIL_SetOrigin(pev, pev->origin);

	SetTouch(&CSatchelCharge::SatchelSlide);
	//SetUse(&CSatchelCharge::DetonateUse);
	SetThink(&CSatchelCharge::SatchelThink);
	pev->nextthink = gpGlobals->time + 0.1f;

	pev->gravity = 0.5f;
	pev->friction = 0.8f;

	pev->dmg = 1;
	// ResetSequenceInfo( );
	m_iBodyGibs = PRECACHE_MODEL("models/shrapnel.mdl");
}

void CSatchelCharge::SatchelSlide(CBaseEntity* pOther)
{
	if (pev->velocity != g_vecZero)
	{
		BounceSound();
		pev->owner = NULL;
	}
}

void CSatchelCharge::SatchelThink()
{
	StudioFrameAdvance();
	pev->nextthink = gpGlobals->time + 0.1f;

	if (!IsInWorld())
	{
		UTIL_Remove(this);
		return;
	}

	if (pev->sequence == 1 && m_fSequenceFinished)
	{
		pev->sequence = 2;
		ResetSequenceInfo();
		return;
	}

	CBaseEntity* pEntity = NULL;
	// iterate on all entities in the vicinity.
	while ((pEntity = UTIL_FindEntityInSphere(pEntity, pev->origin, 8)) != NULL)
	{
		if (pEntity != this && pev->owner == NULL)
		{
			if (pev->sequence == 0)
			{
				if ((pEntity->pev->flags & FL_MONSTER) != 0)
				{
					pev->sequence = 1;
					ResetSequenceInfo();
					FadeMonster();
					UTIL_BloodDrips(pev->origin, pev->velocity, pEntity->BloodColor(), 255);
					EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/cbar_hitbod1.wav", 1, ATTN_NORM);
					pEntity->TakeDamage(pev, pev, pEntity->pev->max_health / 2, DMG_CLUB | DMG_NEVERGIB);
					pEntity->pev->armortype = 1;
				}
				else if (pEntity->IsPlayer())
				{
					pev->sequence = 1;
					ResetSequenceInfo();
					UTIL_BloodDrips(pev->origin, pev->velocity, pEntity->BloodColor(), 255);
					EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/cbar_hitbod1.wav", 1, ATTN_NORM);
					pEntity->TakeDamage(pev, pev, gSkillData.plrDmgHandGrenade, DMG_CLUB | DMG_NEVERGIB);
					pEntity->pev->velocity = g_vecZero;
					pEntity->pev->basevelocity = g_vecZero;
					pEntity->pev->maxspeed = 1;
				}
			}
		}
	}
}

void CSatchelCharge::TraceAttack(entvars_t* pevAttacker, float flDamage, Vector vecDir, TraceResult* ptr, int bitsDamageType)
{
#ifndef CLIENT_DLL
	UTIL_Sparks(ptr->vecEndPos);
#endif
	CGrenade::TraceAttack(pevAttacker, flDamage, vecDir, ptr, bitsDamageType);
}

void CSatchelCharge::Killed(entvars_t* pevAttacker, int iGib)
{
	CBaseEntity* pEntity = NULL;
	// iterate on all entities in the vicinity.
	while ((pEntity = UTIL_FindEntityInSphere(pEntity, pev->origin, 8)) != NULL)
	{
		if (pEntity != this && pev->owner == NULL)
			pEntity->pev->maxspeed = 0;
	}
	Vector vecSpot = pev->origin + Vector(0, 0, 8);
	MESSAGE_BEGIN(MSG_PVS, SVC_TEMPENTITY, vecSpot);
	WRITE_BYTE(TE_BREAKMODEL);

	// position
	WRITE_COORD(vecSpot.x);
	WRITE_COORD(vecSpot.y);
	WRITE_COORD(vecSpot.z);

	// size
	WRITE_COORD(8);
	WRITE_COORD(8);
	WRITE_COORD(8);

	// velocity
	WRITE_COORD(pev->velocity.x);
	WRITE_COORD(pev->velocity.y);
	WRITE_COORD(pev->velocity.z);

	// randomization
	WRITE_BYTE(50);

	// Model
	WRITE_SHORT(m_iBodyGibs); // model id#

	// # of shards
	WRITE_BYTE(10); // let client decide

	// duration
	WRITE_BYTE(30); // 3.0 seconds

	// flags

	WRITE_BYTE(BREAK_SMOKE);
	MESSAGE_END();

	UTIL_Remove(this);
}

void CSatchelCharge::Precache()
{
}

void CSatchelCharge::BounceSound()
{
	switch (RANDOM_LONG(0, 2))
	{
	case 0:
		EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/g_bounce1.wav", 1, ATTN_NORM);
		break;
	case 1:
		EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/g_bounce2.wav", 1, ATTN_NORM);
		break;
	case 2:
		EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/g_bounce3.wav", 1, ATTN_NORM);
		break;
	}
}


LINK_ENTITY_TO_CLASS(weapon_beartrap, CSatchel)


//=========================================================
// CALLED THROUGH the newly-touched weapon's instance. The existing player weapon is pOriginal
//=========================================================
bool CSatchel::AddDuplicate(CBasePlayerItem* pOriginal)
{
	CSatchel* pSatchel = nullptr;

#ifdef CLIENT_DLL
	if (bIsMultiplayer())
#else
	if (g_pGameRules->IsMultiplayer())
#endif
	{
		pSatchel = (CSatchel*)pOriginal;

		if (pOriginal->m_pPlayer == NULL)
			return true;

		int nSatchelsInPocket = pSatchel->m_pPlayer->m_rgAmmo[pSatchel->PrimaryAmmoIndex()];
		int nNumSatchels = 0;
		CBaseEntity* pLiveSatchel = NULL;

		while ((pLiveSatchel = UTIL_FindEntityInSphere(pLiveSatchel, pOriginal->m_pPlayer->pev->origin, 4096)) != NULL)
		{
			if (FClassnameIs(pLiveSatchel->pev, "monster_satchel"))
			{
				if (pLiveSatchel->pev->owner == pOriginal->m_pPlayer->edict())
				{
					nNumSatchels++;
				}
			}
		}

		if (pSatchel->m_chargeReady != 0 && (nSatchelsInPocket + nNumSatchels) >= SATCHEL_MAX_CARRY)
		{
			// player has some satchels deployed. Refuse to add more.
			return false;
		}
	}

	return CBasePlayerWeapon::AddDuplicate(pOriginal);
}

//=========================================================
//=========================================================
void CSatchel::AddToPlayer(CBasePlayer* pPlayer)
{
	m_chargeReady = 0; // this satchel charge weapon now forgets that any satchels are deployed by it.
	CBasePlayerWeapon::AddToPlayer(pPlayer);
}

void CSatchel::Spawn()
{
	Precache();
	m_iId = WEAPON_SATCHEL;
	SET_MODEL(ENT(pev), "models/w_beartrapammo.mdl");

	m_iDefaultAmmo = 2;

	FallInit(); // get ready to fall down.
}


void CSatchel::Precache()
{
	PRECACHE_MODEL("models/v_beartrap.mdl");
	PRECACHE_MODEL("models/w_beartrap.mdl");
	PRECACHE_MODEL("models/w_beartrapammo.mdl");
	PRECACHE_MODEL("models/p_beartrap.mdl");
	PRECACHE_MODEL("models/grenade.mdl");
	PRECACHE_SOUND("weapons/g_bounce1.wav");
	PRECACHE_SOUND("weapons/g_bounce2.wav");
	PRECACHE_SOUND("weapons/g_bounce3.wav");
}


bool CSatchel::GetItemInfo(ItemInfo* p)
{
	p->pszName = STRING(pev->classname);
	p->pszAmmo1 = "Satchel Charge";
	p->iMaxAmmo1 = SATCHEL_MAX_CARRY;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = WEAPON_NOCLIP;
	p->iSlot = 4;
	p->iPosition = 1;
	p->iFlags = ITEM_FLAG_SELECTONEMPTY | ITEM_FLAG_LIMITINWORLD | ITEM_FLAG_EXHAUSTIBLE;
	p->iId = m_iId = WEAPON_SATCHEL;
	p->iWeight = SATCHEL_WEIGHT;

	return true;
}

//=========================================================
//=========================================================
bool CSatchel::IsUseable()
{
	if (m_pPlayer->m_rgAmmo[PrimaryAmmoIndex()] > 0)
	{
		// player is carrying some satchels
		return true;
	}

	if (m_chargeReady != 0)
	{
		// player isn't carrying any satchels, but has some out
		return true;
	}

	return false;
}

bool CSatchel::CanDeploy()
{
	if (m_pPlayer->m_rgAmmo[PrimaryAmmoIndex()] > 0)
	{
		// player is carrying some satchels
		return true;
	}

	if (m_chargeReady != 0)
	{
		// player isn't carrying any satchels, but has some out
		return true;
	}

	return false;
}

bool CSatchel::Deploy()
{
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 1.0;
	return DefaultDeploy("models/v_beartrap.mdl", "models/p_beartrap.mdl", BEARTRAP_DRAW, "crowbar");
}

void CSatchel::Holster()
{
	CBasePlayerWeapon::Holster();
	
	SendWeaponAnim(BEARTRAP_HOLSTER);
	EMIT_SOUND(ENT(m_pPlayer->pev), CHAN_WEAPON, "common/null.wav", 1.0, ATTN_NORM);

	if (0 == m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType])
	{
		m_pPlayer->ClearWeaponBit(m_iId);
		SetThink(&CSatchel::DestroyItem);
		pev->nextthink = gpGlobals->time + 0.1f;
	}
}

void CSatchel::PrimaryAttack()
{
	Vector vecSrc = m_pPlayer->pev->origin;
	Vector vecThrow = gpGlobals->v_forward * 274 + m_pPlayer->pev->velocity;

#ifndef CLIENT_DLL
	CBaseEntity* pSatchel = Create("monster_satchel", vecSrc, Vector(0, 0, 0), m_pPlayer->edict());
	pSatchel->pev->velocity = vecThrow;
	pSatchel->pev->avelocity.y = 400;
#endif

	m_pPlayer->SetAnimation(PLAYER_ATTACK1);
	m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType]--;
	m_flNextPrimaryAttack = GetNextAttackDelay(1);
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.5f;
	m_flTimeWeaponIdle = 1;

	if (0 == m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType])
		RetireWeapon();
	else
		SendWeaponAnim(BEARTRAP_DRAW);

			m_pPlayer->pev->punchangle.x -= 2;
}

void CSatchel::WeaponIdle()
{
	if (m_flTimeWeaponIdle > UTIL_WeaponTimeBase())
		return;
	
	SendWeaponAnim(BEARTRAP_IDLE);
	m_flTimeWeaponIdle = 10;
}

void CSatchel::SecondaryAttack()
{
}

void CSatchel::Throw()
{
}

void CSatchel::Detonate()
{
}

//=========================================================
// DeactivateSatchels - removes all satchels owned by
// the provided player. Should only be used upon death.
//
// Made this global on purpose.
//=========================================================
void DeactivateSatchels(CBasePlayer* pOwner)
{
	edict_t* pFind;

	pFind = FIND_ENTITY_BY_CLASSNAME(NULL, "monster_satchel");

	while (!FNullEnt(pFind))
	{
		CBaseEntity* pEnt = CBaseEntity::Instance(pFind);
		CSatchelCharge* pSatchel = (CSatchelCharge*)pEnt;

		if (pSatchel)
		{
			if (pSatchel->pev->owner == pOwner->edict())
			{
				pSatchel->Deactivate();
			}
		}

		pFind = FIND_ENTITY_BY_CLASSNAME(pFind, "monster_satchel");
	}
}
