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

LINK_ENTITY_TO_CLASS(weapon_cannon, CHgun)

void CHgun::Spawn()
{
	Precache();
	m_iId = WEAPON_HORNETGUN;
	SET_MODEL(ENT(pev), "models/w_cannon.mdl");
	m_iDefaultAmmo = 1;
	FallInit(); // get ready to fall down.
}

void CHgun::Precache()
{
	PRECACHE_MODEL("models/v_cannon.mdl");
	PRECACHE_MODEL("models/w_cannon.mdl");
	PRECACHE_MODEL("models/p_cannon.mdl");
	PRECACHE_MODEL("models/cannonball.mdl");
	PRECACHE_SOUND("weapons/cannon_empty.wav");
	PRECACHE_SOUND("weapons/cannon_fire1.wav");
	PRECACHE_SOUND("weapons/cannon_reload1.wav");
	UTIL_PrecacheOther("hornet");
}

bool CHgun::GetItemInfo(ItemInfo* p)
{
	p->pszName = STRING(pev->classname);
	p->pszAmmo1 = "cannon";
	p->iMaxAmmo1 = 10;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = WEAPON_NOCLIP;
	p->iSlot = 3;
	p->iPosition = 3;
	p->iId = m_iId = WEAPON_HORNETGUN;
	//p->iFlags = ITEM_FLAG_NOAUTOSWITCHEMPTY | ITEM_FLAG_NOAUTORELOAD;
	p->iWeight = HORNETGUN_WEIGHT;

	return true;
}

bool CHgun::Deploy()
{
	return DefaultDeploy("models/v_cannon.mdl", "models/p_cannon.mdl", CANNON_DRAW, "hive");
}

void CHgun::Holster()
{
	SendWeaponAnim(CANNON_HOLSTER);
	CBasePlayerWeapon::Holster();
}

void CHgun::CannonPreFire(bool contact)
{
	if (m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0)
	{
		SendWeaponAnim(CANNON_DRYFIRE);
		EMIT_SOUND(m_pPlayer->edict(), CHAN_WEAPON, "weapons/cannon_empty.wav", 1, ATTN_NORM);
		m_flNextPrimaryAttack = m_flNextSecondaryAttack = 2;
		return;
	}
	
	pev->dmgtime = gpGlobals->time + 0.5f;
	pev->weapons = contact;
	m_flNextPrimaryAttack = m_flNextSecondaryAttack = m_flTimeWeaponIdle = 2;
	SendWeaponAnim(CANNON_FIRE);
	EMIT_SOUND(m_pPlayer->edict(), CHAN_WEAPON, "weapons/cannon_fire1.wav", 1, ATTN_NORM);
}

void CHgun::PrimaryAttack()
{
	CannonPreFire(true);
}

void CHgun::SecondaryAttack()
{
	CannonPreFire(false);
}

void CHgun::CannonFire()
{
	m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType]--;
	m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;

	if (pev->weapons)
		CGrenade::ShootContact(m_pPlayer->pev, m_pPlayer->GetGunPosition(), gpGlobals->v_forward * 2000);
	else
		CGrenade::ShootTimedCannon(m_pPlayer->pev, m_pPlayer->GetGunPosition(), gpGlobals->v_forward * 2000, 3);

	// player "shoot" animation
	m_pPlayer->SetAnimation(PLAYER_ATTACK1);
	m_pPlayer->pev->punchangle.x -= 10;
	pev->armortype = 1;
}

void CHgun::ItemPostFrame()
{
	if (pev->dmgtime < gpGlobals->time && pev->dmgtime != 0)
	{
		CannonFire();
		pev->dmgtime = 0;
	}

	CBasePlayerWeapon::ItemPostFrame();
}

void CHgun::WeaponIdle()
{
	if (m_flTimeWeaponIdle > UTIL_WeaponTimeBase())
		return;

	if (pev->armortype == 1)
	{
		SendWeaponAnim(CANNON_RELOAD);
		EMIT_SOUND(m_pPlayer->edict(), CHAN_WEAPON, "weapons/cannon_reload1.wav", 1, ATTN_NORM);
		m_flTimeWeaponIdle = 2;
		m_pPlayer->m_flNextAttack = 2;
		pev->armortype = 0;
	}
	else
	{
		SendWeaponAnim(RANDOM_LONG(0, 1) ? CANNON_IDLE1 : CANNON_IDLE2);
		m_flTimeWeaponIdle = 2.73f;
	}
}

class CCannonAmmo : public CBasePlayerAmmo
{
	void Spawn() override
	{
		Precache();
		SET_MODEL(ENT(pev), "models/w_cannonball.mdl");
		CBasePlayerAmmo::Spawn();
	}
	void Precache() override
	{
		PRECACHE_MODEL("models/w_cannonball.mdl");
		PRECACHE_SOUND("items/9mmclip1.wav");
	}
	bool AddAmmo(CBaseEntity* pOther) override
	{
		if (pOther->GiveAmmo(1, "cannon", 10) != -1)
		{
			EMIT_SOUND(ENT(pev), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM);
			return true;
		}
		return false;
	}
};
LINK_ENTITY_TO_CLASS(ammo_cannon, CCannonAmmo)