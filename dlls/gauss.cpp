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

LINK_ENTITY_TO_CLASS(weapon_buffalo, CGauss)

void CGauss::Spawn()
{
	Precache();
	m_iId = WEAPON_GAUSS;
	SET_MODEL(ENT(pev), "models/w_buffalogun.mdl");

	m_iDefaultAmmo = 1;

	FallInit(); // get ready to fall down.
}


void CGauss::Precache()
{
	PRECACHE_MODEL("models/w_buffalogun.mdl");
	PRECACHE_MODEL("models/v_buffalogun.mdl");
	PRECACHE_MODEL("models/p_buffalogun.mdl");

	PRECACHE_SOUND("items/9mmclip1.wav");
	PRECACHE_SOUND("weapons/buffalo_shoot.wav");
	PRECACHE_SOUND("weapons/buffalo_dryfire.wav");

	m_iShell = PRECACHE_MODEL("models/shell.mdl");
}

bool CGauss::GetItemInfo(ItemInfo* p)
{
	p->pszName = STRING(pev->classname);
	p->pszAmmo1 = "uranium";
	p->iMaxAmmo1 = 30;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 1;
	p->iSlot = 2;
	p->iPosition = 3;
	p->iId = m_iId = WEAPON_GAUSS;
	p->iFlags = 0;
	p->iWeight = GAUSS_WEIGHT;

	return true;
}

void CGauss::Reload()
{
	if (DefaultReload(1, BUFFALO_RELOAD, 2.5f))
		EjectBrass(Center(), pev->velocity, pev->angles.y, m_iShell, TE_BOUNCE_SHELL);
}

bool CGauss::Deploy()
{
	return DefaultDeploy("models/v_buffalogun.mdl", "models/p_buffalogun.mdl", BUFFALO_DRAW, "gauss");
}

void CGauss::Holster()
{
	SendWeaponAnim(BUFFALO_HOLSTER);
	CBasePlayerWeapon::Holster();
	m_pPlayer->m_iFOV = 0;
	pev->armortype = 0;
	pev->armorvalue = 0;
	m_fInReload = false;
}

void CGauss::PrimaryAttack()
{
	if (m_iClip <= 0 || pev->armorvalue != 0)
	{
		EMIT_SOUND(m_pPlayer->edict(), CHAN_ITEM, "weapons/buffalo_dryfire.wav", 1, ATTN_NORM);
		m_flNextSecondaryAttack = m_flNextPrimaryAttack = GetNextAttackDelay(0.5f);
		return;
	}

	pev->armorvalue = gpGlobals->time + 0.5f;
	EMIT_SOUND(m_pPlayer->edict(), CHAN_WEAPON, "weapons/357_cock1.wav", 1, ATTN_NORM);
	SendWeaponAnim(BUFFALO_DRYFIRE);
	m_flTimeWeaponIdle = 1;
}

void CGauss::SecondaryAttack()
{
	m_flNextPrimaryAttack = m_flNextSecondaryAttack = 0.5f;
	if (pev->armortype == 0)
	{
		pev->armortype = 1;
		m_pPlayer->m_iFOV = 10;
	}
	else
	{
		pev->armortype = 0;
		m_pPlayer->m_iFOV = 0;
	}
}

void CGauss::WeaponIdle()
{
	ResetEmptySound();

	if (m_flTimeWeaponIdle > UTIL_WeaponTimeBase())
		return;
	
	SendWeaponAnim(BUFFALO_FIDGET);
	m_flTimeWeaponIdle = 10;
}

void CGauss::ItemPostFrame()
{
	if (pev->armorvalue < gpGlobals->time && pev->armorvalue != 0)
	{
		m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
		m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;
		m_iClip--;
		m_fInAttack = 0;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 2;
		m_flNextPrimaryAttack = m_flNextSecondaryAttack = 2;

		SendWeaponAnim(BUFFALO_FIRE);
		EMIT_SOUND(m_pPlayer->edict(), CHAN_WEAPON, "weapons/buffalo_shoot.wav", 1, ATTN_NORM);

		Vector vecSrc = m_pPlayer->GetGunPosition();
		Vector vecAiming = m_pPlayer->GetAutoaimVector(AUTOAIM_10DEGREES);
		m_pPlayer->FireBullets(1, vecSrc, vecAiming, g_vecZero, 8192, BULLET_PLAYER_BUFFALO, 1);
		m_pPlayer->pev->punchangle.x -= 10;
		m_pPlayer->pev->punchangle.y += RANDOM_LONG(-10, 10);
		m_pPlayer->m_iFOV = 0;
		pev->armortype = 0;
		pev->armorvalue = 0;
	}
	CBasePlayerWeapon::ItemPostFrame();
}

class CGaussAmmo : public CBasePlayerAmmo
{
	void Spawn() override
	{
		Precache();
		SET_MODEL(ENT(pev), "models/w_buffalobox.mdl");
		CBasePlayerAmmo::Spawn();
	}
	void Precache() override
	{
		PRECACHE_MODEL("models/w_buffalobox.mdl");
		PRECACHE_SOUND("items/9mmclip1.wav");
	}
	bool AddAmmo(CBaseEntity* pOther) override
	{
		if (pOther->GiveAmmo(5, "uranium", 30) != -1)
		{
			EMIT_SOUND(ENT(pev), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM);
			return true;
		}
		return false;
	}
};

LINK_ENTITY_TO_CLASS(ammo_buffalo, CGaussAmmo)