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
#include "UserMessages.h"

LINK_ENTITY_TO_CLASS(weapon_colts, CRpg)

void CRpg::Reload()
{
	if (DefaultReload(12, COLTS_RELOAD, 0.9f))
	{
		EMIT_SOUND(m_pPlayer->edict(), CHAN_WEAPON, "weapons/coltsreload1.wav", 1, ATTN_NORM);
		for (int i = 0; i < 12 - m_iClip; i++)
			EjectBrass(Center(), Vector(RANDOM_LONG(-32, 32), RANDOM_LONG(-32, 32), RANDOM_LONG(-32, 32)), pev->angles.y, m_iShell, TE_BOUNCE_SHELL);
	}
}

void CRpg::Spawn()
{
	Precache();
	m_iId = WEAPON_RPG;
	SET_MODEL(ENT(pev), "models/w_colts.mdl");
	m_iDefaultAmmo = 12;
	FallInit(); // get ready to fall down.
}

void CRpg::Precache()
{
	PRECACHE_MODEL("models/w_colts.mdl");
	PRECACHE_MODEL("models/v_colts.mdl");
	PRECACHE_MODEL("models/p_colts.mdl");

	PRECACHE_SOUND("items/9mmclip1.wav");
	PRECACHE_SOUND("weapons/colts_dryfire.wav");
	PRECACHE_SOUND("weapons/coltsfire1.wav");
	PRECACHE_SOUND("weapons/coltsfire2.wav");
	PRECACHE_SOUND("weapons/coltsreload1.wav");

	m_iShell = PRECACHE_MODEL("models/shell.mdl");
}

bool CRpg::GetItemInfo(ItemInfo* p)
{
	p->pszName = STRING(pev->classname);
	p->pszAmmo1 = "colts";
	p->iMaxAmmo1 = 120;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 12;
	p->iSlot = 1;
	p->iPosition = 1;
	p->iId = m_iId = WEAPON_RPG;
	p->iFlags = 0;
	p->iWeight = RPG_WEIGHT;

	return true;
}

bool CRpg::Deploy()
{
	return DefaultDeploy("models/v_colts.mdl", "models/p_colts.mdl", COLTS_DRAW, "rpg");
}

void CRpg::Holster()
{
	m_fInReload = false; // cancel any reload in progress.
	CBasePlayerWeapon::Holster();
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.1f;
	SendWeaponAnim(COLTS_DRAW);
}

void CRpg::PrimaryAttack()
{
	if ((m_pPlayer->m_afButtonLast & IN_ATTACK) != 0)
		return;

	if (m_pPlayer->pev->waterlevel == 3 || m_iClip <= 0)
	{
		EMIT_SOUND(m_pPlayer->edict(), CHAN_ITEM, "weapons/colts_dryfire.wav", 1, ATTN_NORM);
		m_flNextPrimaryAttack = 0.15f;
		return;
	}

	m_pPlayer->m_iWeaponVolume = NORMAL_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = NORMAL_GUN_FLASH;
	m_pPlayer->pev->effects = (int)(m_pPlayer->pev->effects) | EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation(PLAYER_ATTACK1); // player "shoot" animation

	UTIL_MakeVectors(m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle);

	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecAiming = m_pPlayer->GetAutoaimVector(AUTOAIM_10DEGREES);
	m_pPlayer->FireBullets(1, vecSrc, vecAiming, VECTOR_CONE_1DEGREES, 8192, BULLET_PLAYER_COLTS);
	if (pev->armortype == 0)
	{
		SendWeaponAnim(COLTS_FIRE_LEFT);
		pev->armortype = 1;
	}
	else
	{
		SendWeaponAnim(COLTS_FIRE_RIGHT);
		pev->armortype = 0;
	}

	EMIT_SOUND(m_pPlayer->edict(), CHAN_WEAPON, "weapons/coltsfire1.wav", 1, ATTN_NORM);

	if (0 == m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0) // HEV suit - indicate out of ammo condition
		m_pPlayer->SetSuitUpdate("!HEV_AMO0", false, 0);

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = 0.2f;
	m_flTimeWeaponIdle = 1;
	m_iClip--;

	m_pPlayer->pev->punchangle.x -= 2;
	m_pPlayer->pev->punchangle.y += RANDOM_LONG(-2, 2);
}

void CRpg::SecondaryAttack()
{
	if (m_pPlayer->pev->waterlevel == 3 || m_iClip <= 1)
	{
		EMIT_SOUND(m_pPlayer->edict(), CHAN_ITEM, "weapons/colts_dryfire.wav", 1, ATTN_NORM);
		m_flNextPrimaryAttack = m_flNextSecondaryAttack = 0.15f;
		if (m_iClip <= 1)
			Reload();
		return;
	}

	m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;
	m_pPlayer->pev->effects = (int)(m_pPlayer->pev->effects) | EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation(PLAYER_ATTACK1); // player "shoot" animation

	UTIL_MakeVectors(m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle);

	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecAiming = m_pPlayer->GetAutoaimVector(AUTOAIM_10DEGREES);
	m_pPlayer->FireBullets(2, vecSrc, vecAiming, VECTOR_CONE_3DEGREES, 8192, BULLET_PLAYER_COLTS);

	SendWeaponAnim(COLTS_FIRE_DUAL);
	EMIT_SOUND(m_pPlayer->edict(), CHAN_WEAPON, "weapons/coltsfire2.wav", 1, ATTN_NORM);
	EMIT_SOUND(m_pPlayer->edict(), CHAN_AUTO, "weapons/coltsfire2.wav", 1, ATTN_NORM);

	if (0 == m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0) // HEV suit - indicate out of ammo condition
		m_pPlayer->SetSuitUpdate("!HEV_AMO0", false, 0);

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = 0.4f;
	m_flTimeWeaponIdle = 3;
	m_iClip -= 2;

	m_pPlayer->pev->punchangle.x -= 4;
	m_pPlayer->pev->punchangle.y += RANDOM_LONG(-4, 4);
}

void CRpg::WeaponIdle()
{
	if (m_flTimeWeaponIdle > UTIL_WeaponTimeBase())
		return;

	switch (RANDOM_LONG(1, 3))
	{
	case 1: SendWeaponAnim(COLTS_IDLE1), m_flTimeWeaponIdle = 2.8f; break;
	case 2: SendWeaponAnim(COLTS_IDLE2), m_flTimeWeaponIdle = 1.87; break;
	case 3: SendWeaponAnim(COLTS_FIDGET), m_flTimeWeaponIdle = 3.5; break;
	}
}

class CRpgAmmo : public CBasePlayerAmmo
{
	void Spawn() override
	{
		Precache();
		SET_MODEL(ENT(pev), "models/w_coltsbox.mdl");
		CBasePlayerAmmo::Spawn();
	}
	void Precache() override
	{
		PRECACHE_MODEL("models/w_coltsbox.mdl");
		PRECACHE_SOUND("items/9mmclip1.wav");
	}
	bool AddAmmo(CBaseEntity* pOther) override
	{
		if (pOther->GiveAmmo(12, "colts", 120) != -1)
		{
			EMIT_SOUND(ENT(pev), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM);
			return true;
		}
		return false;
	}
};
LINK_ENTITY_TO_CLASS(ammo_colts, CRpgAmmo)