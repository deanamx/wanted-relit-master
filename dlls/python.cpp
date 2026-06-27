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
#include "weapons.h"
#include "monsters.h"
#include "player.h"
#include "gamerules.h"
#include "UserMessages.h"

//LINK_ENTITY_TO_CLASS(weapon_python, CPython)
//LINK_ENTITY_TO_CLASS(weapon_357, CPython)
LINK_ENTITY_TO_CLASS(weapon_pistol, CPython)

bool CPython::GetItemInfo(ItemInfo* p)
{
	p->pszName = STRING(pev->classname);
	p->pszAmmo1 = "pistol";
	p->iMaxAmmo1 = 36;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 6;
	p->iFlags = 0;
	p->iSlot = 1;
	p->iPosition = 0;
	p->iId = m_iId = WEAPON_PYTHON;
	p->iWeight = PYTHON_WEIGHT;

	return true;
}

void CPython::Spawn()
{
	//pev->classname = MAKE_STRING("weapon_357"); // hack to allow for old names
	Precache();
	m_iId = WEAPON_PYTHON;
	SET_MODEL(ENT(pev), "models/w_pistol.mdl");

	m_iDefaultAmmo = PYTHON_DEFAULT_GIVE;

	FallInit(); // get ready to fall down.
}


void CPython::Precache()
{
	PRECACHE_MODEL("models/v_pistol.mdl");
	PRECACHE_MODEL("models/w_pistol.mdl");
	PRECACHE_MODEL("models/p_pistol.mdl");

	PRECACHE_MODEL("models/w_357ammobox.mdl");
	PRECACHE_SOUND("items/9mmclip1.wav");

	PRECACHE_SOUND("weapons/357_reload1.wav");
	PRECACHE_SOUND("weapons/357_cock1.wav");
	PRECACHE_SOUND("weapons/357_shot1.wav");
	PRECACHE_SOUND("weapons/357_shot2.wav");

	m_usFirePython = PRECACHE_EVENT(1, "events/python.sc");
	m_iShell = PRECACHE_MODEL("models/shell.mdl");
}

bool CPython::Deploy()
{
	return DefaultDeploy("models/v_pistol.mdl", "models/p_pistol.mdl", PYTHON_DRAW, "python", pev->body);
}


void CPython::Holster()
{
	m_fInReload = false; // cancel any reload in progress.

	if (m_pPlayer->m_iFOV != 0)
		SecondaryAttack();

	CBasePlayerWeapon::Holster();
	m_pPlayer->pev->maxspeed = 0;
	pev->armortype = 0;
	SendWeaponAnim(PYTHON_HOLSTER);
}

void CPython::SecondaryAttack()
{
	m_flNextPrimaryAttack = m_flNextSecondaryAttack = m_flTimeWeaponIdle = 0.5f;

	if (pev->armortype == 0)
	{
		pev->armortype = 1;
		SendWeaponAnim(PYTHON_QUICKFIRE_READY);
	}
	else
	{
		pev->armortype = 0;
		SendWeaponAnim(PYTHON_QUICKFIRE_RELAX);
		m_flTimeWeaponIdle = 1.25f;
	}
}

void CPython::PrimaryAttack()
{
	if ((m_pPlayer->m_afButtonLast & IN_ATTACK) != 0)
		return;

	if (m_pPlayer->pev->waterlevel == 3) // don't fire underwater
	{
		PlayEmptySound();
		m_flNextPrimaryAttack = 0.15;
		return;
	}

	if (m_iClip <= 0)
	{
		if (m_fFireOnEmpty)
		{
			PlayEmptySound();
			m_flNextPrimaryAttack = 0.15;
		}

		return;
	}

	m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;
	m_pPlayer->pev->effects = (int)(m_pPlayer->pev->effects) | EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation(PLAYER_ATTACK1); // player "shoot" animation

	UTIL_MakeVectors(m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle);

	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecAiming = m_pPlayer->GetAutoaimVector(AUTOAIM_10DEGREES);
	m_pPlayer->FireBullets(1, vecSrc, vecAiming, VECTOR_CONE_1DEGREES, 8192, BULLET_PLAYER_357, 1);
	SendWeaponAnim(pev->armortype == 0 ? PYTHON_FIRE1 : PYTHON_QUICKFIRE_SHOOT);
	EMIT_SOUND(m_pPlayer->edict(), CHAN_WEAPON, RANDOM_LONG(0, 1) ? "weapons/357_shot1.wav" : "weapons/357_shot2.wav", 1, ATTN_NORM);

	if (0 == m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0) // HEV suit - indicate out of ammo condition
		m_pPlayer->SetSuitUpdate("!HEV_AMO0", false, 0);

	m_flNextPrimaryAttack = pev->armortype == 0 ? 0.5f : 0.25f;
	m_flTimeWeaponIdle = 3;
	m_iClip--;

	if (pev->armortype == 0)
	{
		m_pPlayer->pev->punchangle.x -= 5;
		m_pPlayer->pev->punchangle.y += RANDOM_LONG(-5, 5);
	}
	else
	{
		m_pPlayer->pev->punchangle.x -= 2.5f;
		m_pPlayer->pev->punchangle.y += RANDOM_LONG(-2.5f, 2.5f);
	}
}

void CPython::Reload()
{

	if (DefaultReload(6, PYTHON_RELOAD, 2.5f))
	{
		pev->armortype = 0;
		m_pPlayer->pev->maxspeed = 0;
		EMIT_SOUND(m_pPlayer->edict(), CHAN_ITEM, "weapons/357_reload1.wav", 1, ATTN_NORM);
		for (int i = 0; i < 6 - m_iClip; i++)
			EjectBrass(Center(), Vector(RANDOM_LONG(-32, 32), RANDOM_LONG(-32, 32), RANDOM_LONG(-32, 32)), pev->angles.y, m_iShell, TE_BOUNCE_SHELL);
	}
}

void CPython::WeaponIdle()
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector(AUTOAIM_10DEGREES);
	m_pPlayer->pev->maxspeed = pev->armortype == 0 ? 0 : 128;

	if (m_flTimeWeaponIdle > UTIL_WeaponTimeBase())
		return;

	if (pev->armortype == 0)
	{
		switch (RANDOM_LONG(1, 4))
		{
		case 1: SendWeaponAnim(PYTHON_IDLE1), m_flTimeWeaponIdle = 2.37f; break;
		case 2: SendWeaponAnim(PYTHON_IDLE2), m_flTimeWeaponIdle = 2; break;
		case 3: SendWeaponAnim(PYTHON_IDLE3), m_flTimeWeaponIdle = 3; break;
		case 4: SendWeaponAnim(PYTHON_FIDGET), m_flTimeWeaponIdle = 5.7; break;
		}
	}
}

class CPythonAmmo : public CBasePlayerAmmo
{
	void Spawn() override
	{
		Precache();
		SET_MODEL(ENT(pev), "models/w_pistolammobox.mdl");
		CBasePlayerAmmo::Spawn();
	}
	void Precache() override
	{
		PRECACHE_MODEL("models/w_pistolammobox.mdl");
		PRECACHE_SOUND("items/9mmclip1.wav");
	}
	bool AddAmmo(CBaseEntity* pOther) override
	{
		if (pOther->GiveAmmo(6, "pistol", 36) != -1)
		{
			EMIT_SOUND(ENT(pev), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM);
			return true;
		}
		return false;
	}
};

LINK_ENTITY_TO_CLASS(ammo_pistol, CPythonAmmo)