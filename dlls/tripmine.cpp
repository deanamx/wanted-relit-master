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
#include "soundent.h"

LINK_ENTITY_TO_CLASS(weapon_chicken, CTripmine)

void CTripmine::Spawn()
{
	Precache();
	m_iId = WEAPON_TRIPMINE;
	m_iDefaultAmmo = 1;
	SET_MODEL(ENT(pev), "models/chicken.mdl");
	FallInit(); // get ready to fall down
}

void CTripmine::Precache()
{
	PRECACHE_MODEL("models/v_chicken.mdl");
	PRECACHE_MODEL("models/chicken.mdl");
	PRECACHE_MODEL("models/p_tripmine.mdl");
	UTIL_PrecacheOther("monster_chicken");
}

bool CTripmine::GetItemInfo(ItemInfo* p)
{
	p->pszName = STRING(pev->classname);
	p->pszAmmo1 = "chicken";
	p->iMaxAmmo1 = 5;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = WEAPON_NOCLIP;
	p->iSlot = 4;
	p->iPosition = 2;
	p->iId = m_iId = WEAPON_TRIPMINE;
	p->iWeight = TRIPMINE_WEIGHT;
	p->iFlags = ITEM_FLAG_LIMITINWORLD | ITEM_FLAG_EXHAUSTIBLE;

	return true;
}

bool CTripmine::Deploy()
{
	ClientPrint(m_pPlayer->pev, HUD_PRINTCENTER, "Left Click: Eat, Right Click: Attach Dynamite");
	EMIT_SOUND(m_pPlayer->edict(), CHAN_WEAPON, "chicken/chick_spawn.wav", 1, ATTN_NORM);
	return DefaultDeploy("models/v_chicken.mdl", "models/p_tripmine.mdl", CHICKEN_DEPLOY, "trip");
}

void CTripmine::Holster()
{
	CBasePlayerWeapon::Holster();

	if (0 == m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType])
	{
		// out of mines
		m_pPlayer->ClearWeaponBit(m_iId);
		SetThink(&CTripmine::DestroyItem);
		pev->nextthink = gpGlobals->time + 0.1f;
	}

	SendWeaponAnim(CHICKEN_DROP);
	EMIT_SOUND(ENT(m_pPlayer->pev), CHAN_WEAPON, "common/null.wav", 1.0, ATTN_NORM);
}

void CTripmine::PrimaryAttack()
{
	if (m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 || m_pPlayer->Hunger >= 1000)
		return;

	SendWeaponAnim(CHICKEN_SHOOT);
	EMIT_SOUND(m_pPlayer->edict(), CHAN_WEAPON, "chicken/chick_attack.wav", 1, ATTN_NORM);

	// player "shoot" animation
	m_pPlayer->SetAnimation(PLAYER_ATTACK1);

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = GetNextAttackDelay(1.5f);
	m_flTimeWeaponIdle = 1.5f;
	pev->dmgtime = gpGlobals->time + 1;
	pev->armortype = 1;
}

void CTripmine::SecondaryAttack()
{
	if (m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0)
		return;

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = GetNextAttackDelay(0.3f);
	m_flTimeWeaponIdle = 1;

	UTIL_MakeVectors(m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle);
	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecAiming = gpGlobals->v_forward;

	TraceResult tr;
	UTIL_TraceLine(vecSrc, vecSrc + vecAiming * 128, dont_ignore_monsters, ENT(m_pPlayer->pev), &tr);

	if (tr.flFraction == 1.0)
	{
		CBaseEntity* pEntity = CBaseEntity::Instance(tr.pHit);
		if (pEntity && (pEntity->pev->flags & FL_CONVEYOR) == 0)
		{
			SendWeaponAnim(CHICKEN_DEPLOY);
			CSoundEnt::InsertSound(bits_SOUND_COMBAT, pev->origin, WEAPON_ACTIVITY_VOLUME, 1);
			Vector ori = m_pPlayer->pev->origin + m_pPlayer->pev->view_ofs + gpGlobals->v_forward * 64;

			#ifndef CLIENT_DLL
			auto chicken = Create("monster_chicken", ori, pev->angles, m_pPlayer->edict());
			chicken->pev->angles.x = chicken->pev->angles.z = 0;
			chicken->pev->velocity = gpGlobals->v_forward * 128;
			chicken->pev->spawnflags |= SF_MONSTER_FALL_TO_GROUND;
			chicken->pev->weapons = 1;
			#endif

			m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType]--;
			m_pPlayer->SetAnimation(PLAYER_ATTACK1); // player "shoot" animation

			if (m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0) // no more chickens!
				RetireWeapon();
		}
	}
}

void CTripmine::WeaponIdle()
{
	if (m_flTimeWeaponIdle > UTIL_WeaponTimeBase())
		return;

	if (m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] > 0)
	{
		if (pev->armortype == 1)
			SendWeaponAnim(CHICKEN_DEPLOY), m_flTimeWeaponIdle = 1, pev->armortype = 0;
		else
		{
			if (RANDOM_LONG(0, 1))
				SendWeaponAnim(CHICKEN_IDLE), m_flTimeWeaponIdle = 1.67f;
			else
				SendWeaponAnim(CHICKEN_IDLE_LONG), m_flTimeWeaponIdle = 1.36f;
		}
	}
	else
	{
		RetireWeapon();
		return;
	}
}

void CTripmine::ItemPostFrame()
{
	if (pev->dmgtime < gpGlobals->time && pev->dmgtime != 0)
	{
		pev->dmgtime = 0;

		m_pPlayer->Hunger += gSkillData.healthkitCapacity * 20;
		if (m_pPlayer->Hunger >= 1000)
			m_pPlayer->Hunger = 1000;
		m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType]--;

		Create("feathers", pev->origin, pev->angles, edict());
		UTIL_BloodDrips(m_pPlayer->Center(), m_pPlayer->pev->velocity, BLOOD_COLOR_RED, 255);
		EMIT_SOUND(m_pPlayer->edict(), CHAN_AUTO, "common/bodysplat.wav", 1, ATTN_NORM);
		CSoundEnt::InsertSound(bits_SOUND_COMBAT, pev->origin, SMALL_EXPLOSION_VOLUME, 1);

		if (m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0)
		{
			// no more mines!
			RetireWeapon();
			return;
		}
	}

	CBasePlayerWeapon::ItemPostFrame();
}