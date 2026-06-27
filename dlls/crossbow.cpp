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

LINK_ENTITY_TO_CLASS(weapon_winchester, CCrossbow)

void CCrossbow::Spawn()
{
	Precache();
	m_iId = WEAPON_CROSSBOW;
	SET_MODEL(ENT(pev), "models/w_winchester.mdl");

	m_iDefaultAmmo = 11;

	FallInit(); // get ready to fall down.
}

void CCrossbow::Precache()
{
	PRECACHE_MODEL("models/w_winchester.mdl");
	PRECACHE_MODEL("models/v_winchester.mdl");
	PRECACHE_MODEL("models/p_winchester.mdl");

	PRECACHE_SOUND("weapons/winchester_fire.wav");
	PRECACHE_SOUND("items/9mmclip1.wav");

	m_iShell = PRECACHE_MODEL("models/shell.mdl");
}


bool CCrossbow::GetItemInfo(ItemInfo* p)
{
	p->pszName = STRING(pev->classname);
	p->pszAmmo1 = "winchester";
	p->iMaxAmmo1 = 110;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 11;
	p->iSlot = 2;
	p->iPosition = 2;
	p->iId = WEAPON_CROSSBOW;
	p->iFlags = 0;
	p->iWeight = CROSSBOW_WEIGHT;
	return true;
}


bool CCrossbow::Deploy()
{
	return DefaultDeploy("models/v_winchester.mdl", "models/p_winchester.mdl", WINCHESTER_DRAW, "bow");
}

void CCrossbow::Holster()
{
	CBasePlayerWeapon::Holster();
	SendWeaponAnim(WINCHESTER_DRAW);
	m_pPlayer->m_iFOV = 0;
	m_fInReload = false;
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.1f;
}

void CCrossbow::PrimaryAttack()
{
	if (m_iClip <= 0)
	{
		PlayEmptySound();
		m_flNextPrimaryAttack = m_flNextSecondaryAttack = 0.5f;
		return;
	}

	SendWeaponAnim(WINCHESTER_FIRE);
	EMIT_SOUND(m_pPlayer->edict(), CHAN_WEAPON, "weapons/winchester_fire.wav", 1, ATTN_NORM);
	UTIL_MakeVectors(m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle);

	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecAiming = m_pPlayer->GetAutoaimVector(AUTOAIM_2DEGREES);
	m_pPlayer->FireBullets(1, vecSrc, vecAiming, VECTOR_CONE_1DEGREES, 8192, BULLET_PLAYER_WINCHESTER, 1);

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = 0.5f;
	m_flTimeWeaponIdle = 1;
	m_fInSpecialReload = 0;
	m_iClip--;

	m_pPlayer->pev->punchangle.x -= 2;
	m_pPlayer->pev->punchangle.y += RANDOM_LONG(-2, 2);
	m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;
	m_pPlayer->pev->effects = (int)(m_pPlayer->pev->effects) | EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation(PLAYER_ATTACK1);

	pev->armortype = gpGlobals->time + 0.25f;
}

void CCrossbow::SecondaryAttack()
{
	if (m_pPlayer->m_iFOV != 0)
	{
		m_pPlayer->m_iFOV = 0; // 0 means reset to default fov
	}
	else if (m_pPlayer->m_iFOV != 20)
	{
		m_pPlayer->m_iFOV = 20;
	}

	pev->nextthink = UTIL_WeaponTimeBase() + 0.1f;
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 1;
}


void CCrossbow::Reload()
{
	if (m_iClip >= 11 || m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0)
		return;

	m_pPlayer->m_iFOV = 0;

	if (m_fInSpecialReload == 0)
	{
		SendWeaponAnim(WINCHESTER_OPEN);
		m_fInSpecialReload = 1;
		m_flNextPrimaryAttack = m_flNextSecondaryAttack = m_flTimeWeaponIdle = m_pPlayer->m_flNextAttack = 0.25f;
	}
	else if (m_fInSpecialReload == 1)
	{
		SendWeaponAnim(WINCHESTER_RELOAD);
		EMIT_SOUND(m_pPlayer->edict(), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM);
		m_fInSpecialReload = 2;
		m_flNextPrimaryAttack = m_flNextSecondaryAttack = m_flTimeWeaponIdle = m_pPlayer->m_flNextAttack = 0.25f;
	}
	else
	{
		m_fInSpecialReload = 1;
		m_iClip++;
		m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType]--;
	}
}

void CCrossbow::WeaponIdle()
{
	m_pPlayer->GetAutoaimVector(AUTOAIM_2DEGREES); // get the autoaim vector but ignore it;  used for autoaim crosshair in DM
	ResetEmptySound();

	if (m_flTimeWeaponIdle > UTIL_WeaponTimeBase())
		return;

	if (m_fInSpecialReload != 0)
	{
		if (m_iClip < 11 && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] > 0)
			Reload();
		else
		{
			SendWeaponAnim(WINCHESTER_CLOSE);
			m_flNextPrimaryAttack = m_flNextSecondaryAttack = m_flTimeWeaponIdle = m_pPlayer->m_flNextAttack = 0.25f;
			m_fInSpecialReload = 0;
		}
		return;
	}

	SendWeaponAnim(WINCHESTER_IDLE);
	m_flTimeWeaponIdle = 10;
}

void CCrossbow::ItemPostFrame()
{
	if (pev->armortype < gpGlobals->time && pev->armortype != 0)
	{
		pev->armortype = 0;
		Vector vecShellVelocity = m_pPlayer->pev->velocity + gpGlobals->v_right * RANDOM_FLOAT(50, 70) + gpGlobals->v_up * RANDOM_FLOAT(100, 150) + gpGlobals->v_forward * 25;
		EjectBrass(pev->origin + m_pPlayer->pev->view_ofs + gpGlobals->v_up * -12 + gpGlobals->v_forward * 32 + gpGlobals->v_right * 6, vecShellVelocity, pev->angles.y, m_iShell, TE_BOUNCE_SHELL); 

	}
	CBasePlayerWeapon::ItemPostFrame();
}

class CCrossbowAmmo : public CBasePlayerAmmo
{
	void Spawn() override
	{
		Precache();
		SET_MODEL(ENT(pev), "models/w_winchesterclip.mdl");
		CBasePlayerAmmo::Spawn();
	}
	void Precache() override
	{
		PRECACHE_MODEL("models/w_winchesterclip.mdl");
		PRECACHE_SOUND("items/9mmclip1.wav");
	}
	bool AddAmmo(CBaseEntity* pOther) override
	{
		if (pOther->GiveAmmo(11, "winchester", 110) != -1)
		{
			EMIT_SOUND(ENT(pev), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM);
			return true;
		}
		return false;
	}
};
LINK_ENTITY_TO_CLASS(ammo_winchesterclip, CCrossbowAmmo)