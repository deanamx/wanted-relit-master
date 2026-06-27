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
#include "gamerules.h"
#include "UserMessages.h"

LINK_ENTITY_TO_CLASS(weapon_gattlinggun, CMP5)

//=========================================================
// Gattling Gun (MP5)
//=========================================================
void CMP5::Spawn()
{
	Precache();
	SET_MODEL(ENT(pev), "models/w_gattlinggun.mdl");
	m_iId = WEAPON_MP5;
	m_iDefaultAmmo = RANDOM_LONG(50, 100);
	FallInit(); // get ready to fall down.
}


void CMP5::Precache()
{
	PRECACHE_MODEL("models/w_gattlinggun.mdl");
	PRECACHE_MODEL("models/v_gattlinggun.mdl");
	PRECACHE_MODEL("models/p_gattlinggun.mdl");

	m_iShell = PRECACHE_MODEL("models/gattling_belt.mdl"); // brass shellTE_MODEL

	PRECACHE_MODEL("models/w_9mmARclip.mdl");
	PRECACHE_SOUND("items/9mmclip1.wav");

	PRECACHE_SOUND("player/gat_jamb.wav");
	PRECACHE_SOUND("weapons/357_cock1.wav");
	PRECACHE_SOUND("weapons/gat_dryfire.wav");
	PRECACHE_SOUND("weapons/gat_jamb.wav");
	PRECACHE_SOUND("weapons/gat_reload.wav");
	PRECACHE_SOUND("weapons/gat_shoot1.wav");
	PRECACHE_SOUND("weapons/gat_spindown.wav");
	PRECACHE_SOUND("weapons/gat_spinup.wav");
	PRECACHE_SOUND("weapons/gat_unjamb.wav");
}

bool CMP5::GetItemInfo(ItemInfo* p)
{
	p->pszName = STRING(pev->classname);
	p->pszAmmo1 = "9mm";
	p->iMaxAmmo1 = 200;
	p->pszAmmo2 = "heat";
	p->iMaxAmmo2 = 100;
	p->iMaxClip = 100;
	p->iSlot = 3;
	p->iPosition = 0;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_MP5;
	p->iWeight = MP5_WEIGHT;

	return true;
}

bool CMP5::Deploy()
{
	pev->weapons = 0;
	pev->armortype = 0;
	m_pPlayer->m_rgAmmo[m_iSecondaryAmmoType] = m_pPlayer->GatlingJamb / 100;
	return DefaultDeploy("models/v_gattlinggun.mdl", "models/p_gattlinggun.mdl", GAT_DRAW, "mp5");
}

void CMP5::PrimaryAttack()
{
	if (m_pPlayer->pev->waterlevel == 3 || m_iClip <= 0 || pev->weapons == 1)
	{
		EMIT_SOUND(m_pPlayer->edict(), CHAN_WEAPON, "weapons/gat_dryfire.wav", 1, ATTN_NORM);
		m_flNextPrimaryAttack = 0.15f;
		return;
	}

	if (pev->armortype == 0)
	{
		pev->armortype = 1;
		m_flNextPrimaryAttack = 0.5f;
		SendWeaponAnim(GAT_SPIN_UP);
		EMIT_SOUND(m_pPlayer->edict(), CHAN_WEAPON, "weapons/gat_spinup.wav", 1, ATTN_NORM);
		return;
	}

	m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;
	m_iClip--;
	m_pPlayer->pev->effects = (int)(m_pPlayer->pev->effects) | EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation(PLAYER_ATTACK1);

	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecAiming = m_pPlayer->GetAutoaimVector(AUTOAIM_5DEGREES);
	m_pPlayer->FireBullets(1, vecSrc, vecAiming, VECTOR_CONE_3DEGREES, 8192, BULLET_PLAYER_MP5, 1);

	SendWeaponAnim(GAT_FIRE);
	EMIT_SOUND(m_pPlayer->edict(), CHAN_WEAPON, "weapons/gat_shoot1.wav", 1, ATTN_NORM);

	Vector vecShellOrigin = pev->origin + m_pPlayer->pev->view_ofs + gpGlobals->v_up * -12 + gpGlobals->v_forward * 32 + gpGlobals->v_right * 16;
	Vector vecShellVelocity = m_pPlayer->pev->velocity - gpGlobals->v_right * RANDOM_FLOAT(50, 100) + gpGlobals->v_up * RANDOM_FLOAT(100, 200) + gpGlobals->v_forward * RANDOM_FLOAT(16, 32);
	EjectBrass(vecShellOrigin, vecShellVelocity, pev->angles.y, m_iShell, TE_BOUNCE_SHELL);

	if (0 == m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0)
		// HEV suit - indicate out of ammo condition
		m_pPlayer->SetSuitUpdate("!HEV_AMO0", false, 0);

	m_flNextPrimaryAttack = GetNextAttackDelay(0.1f);
	m_flTimeWeaponIdle = 1;

	m_pPlayer->pev->punchangle.x -= 1;
	m_pPlayer->pev->punchangle.y += RANDOM_FLOAT(-1, 1);

	if (m_pPlayer->m_rgAmmo[m_iSecondaryAmmoType] < 100)
		m_pPlayer->m_rgAmmo[m_iSecondaryAmmoType] += 2;
	else
	{
		pev->weapons = 1;
		EMIT_SOUND(edict(), CHAN_WEAPON, "weapons/gat_jamb.wav", 1, ATTN_NORM);
		EMIT_SOUND(edict(), CHAN_AUTO, "player/gat_jamb.wav", 1, ATTN_NORM);
	}
	m_pPlayer->pev->maxspeed = 128;
}

void CMP5::SecondaryAttack()
{
	m_flNextPrimaryAttack = m_flNextSecondaryAttack = 1;
	if (m_pPlayer->m_rgAmmo[m_iSecondaryAmmoType] > 0)
	{
		m_pPlayer->m_rgAmmo[m_iSecondaryAmmoType] -= 50;
		if (m_pPlayer->m_rgAmmo[m_iSecondaryAmmoType] < 0)
			m_pPlayer->m_rgAmmo[m_iSecondaryAmmoType] = 0;
		m_flTimeWeaponIdle = 2;
		SendWeaponAnim(GAT_UNJAMB);
		EMIT_SOUND(edict(), CHAN_WEAPON, "weapons/gat_unjamb.wav", 1, ATTN_NORM);
		pev->dmgtime = gpGlobals->time + 2;
		pev->weapons = 0;
	}
}

void CMP5::Reload()
{
	if (DefaultReload(100, GAT_RELOAD, 2.5f))
	{
		EMIT_SOUND(edict(), CHAN_WEAPON, "weapons/gat_reload.wav", 1, ATTN_NORM);
		pev->armortype = 0;
		m_pPlayer->pev->maxspeed = 0;
		pev->weapons = 0;
	}
}

void CMP5::WeaponIdle()
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector(AUTOAIM_5DEGREES);

	if (pev->armorvalue < gpGlobals->time && m_pPlayer->m_rgAmmo[m_iSecondaryAmmoType] > 0)
	{
#ifndef CLIENT_DLL
		Vector vecSrc = m_pPlayer->GetGunPosition();
		auto spr = CSprite::SpriteCreate("sprites/pistol_smoke1.spr", vecSrc + gpGlobals->v_forward * 16, true);
		spr->SetTransparency(kRenderTransAdd, 255, 255, 255, 16, kRenderFxNoDissipation);
		spr->AnimateAndDie(RANDOM_LONG(15, 30));
#endif
		if (m_pPlayer->m_rgAmmo[m_iSecondaryAmmoType] > 75)
			pev->armorvalue = gpGlobals->time + 0.25f;
		else if (m_pPlayer->m_rgAmmo[m_iSecondaryAmmoType] > 50)
			pev->armorvalue = gpGlobals->time + 0.5f;
		else if (m_pPlayer->m_rgAmmo[m_iSecondaryAmmoType] > 25)
			pev->armorvalue = gpGlobals->time + 0.75f;
		else
			pev->armorvalue = gpGlobals->time + 1;
	}

	if (m_flTimeWeaponIdle > UTIL_WeaponTimeBase())
		return;

	pev->weapons = 0;
	m_flTimeWeaponIdle = 2;
	m_pPlayer->pev->maxspeed = 0;

	if (pev->armortype == 1)
	{
		pev->armortype = 0;
		m_flNextPrimaryAttack = 1;
		SendWeaponAnim(GAT_SPIN_DOWN);
		EMIT_SOUND(m_pPlayer->edict(), CHAN_WEAPON, "weapons/gat_spindown.wav", 1, ATTN_NORM);
		return;
	}

	SendWeaponAnim(RANDOM_LONG(GAT_IDLE1, GAT_IDLE3));
	if (m_pPlayer->m_rgAmmo[m_iSecondaryAmmoType] > 0)
		m_pPlayer->m_rgAmmo[m_iSecondaryAmmoType] -= 16;
	if (m_pPlayer->m_rgAmmo[m_iSecondaryAmmoType] < 0)
		m_pPlayer->m_rgAmmo[m_iSecondaryAmmoType] = 0;
}

void CMP5::ItemPostFrame()
{
	if (pev->dmgtime < gpGlobals->time && pev->dmgtime != 0)
	{
		m_pPlayer->pev->punchangle.x -= 2;
		pev->dmgtime = 0;
	}
	CBasePlayerWeapon::ItemPostFrame();
}

void CMP5::Holster()
{
	SendWeaponAnim(GAT_HOLSTER);
	m_pPlayer->GatlingJamb = m_pPlayer->m_rgAmmo[m_iSecondaryAmmoType] * 100;
	CBasePlayerWeapon::Holster();
}

class CMP5AmmoClip : public CBasePlayerAmmo
{
	void Spawn() override
	{
		Precache();
		SET_MODEL(ENT(pev), "models/w_gattlinggun_belt.mdl");
		CBasePlayerAmmo::Spawn();
	}
	void Precache() override
	{
		PRECACHE_MODEL("models/w_gattlinggun_belt.mdl");
		PRECACHE_SOUND("items/9mmclip1.wav");
	}
	bool AddAmmo(CBaseEntity* pOther) override
	{
		bool bResult = (pOther->GiveAmmo(100, "9mm", 200) != -1);
		if (bResult)
		{
			EMIT_SOUND(ENT(pev), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM);
		}
		return bResult;
	}
};

LINK_ENTITY_TO_CLASS(ammo_gattlinggun, CMP5AmmoClip)

class CMP5Chainammo : public CBasePlayerAmmo
{
	void Spawn() override
	{
		Precache();
		SET_MODEL(ENT(pev), "models/w_chainammo.mdl");
		CBasePlayerAmmo::Spawn();
	}
	void Precache() override
	{
		PRECACHE_MODEL("models/w_chainammo.mdl");
		PRECACHE_SOUND("items/9mmclip1.wav");
	}
	bool AddAmmo(CBaseEntity* pOther) override
	{
		bool bResult = (pOther->GiveAmmo(AMMO_CHAINBOX_GIVE, "9mm", _9MM_MAX_CARRY) != -1);
		if (bResult)
		{
			EMIT_SOUND(ENT(pev), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM);
		}
		return bResult;
	}
};
LINK_ENTITY_TO_CLASS(ammo_9mmbox, CMP5Chainammo);


class CMP5AmmoGrenade : public CBasePlayerAmmo
{
	void Spawn() override
	{
		Precache();
		SET_MODEL(ENT(pev), "models/w_ARgrenade.mdl");
		CBasePlayerAmmo::Spawn();
	}
	void Precache() override
	{
		PRECACHE_MODEL("models/w_ARgrenade.mdl");
		PRECACHE_SOUND("items/9mmclip1.wav");
	}
	bool AddAmmo(CBaseEntity* pOther) override
	{
		bool bResult = (pOther->GiveAmmo(AMMO_M203BOX_GIVE, "ARgrenades", M203_GRENADE_MAX_CARRY) != -1);

		if (bResult)
		{
			EMIT_SOUND(ENT(pev), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM);
		}
		return bResult;
	}
};
LINK_ENTITY_TO_CLASS(ammo_mp5grenades, CMP5AmmoGrenade);
LINK_ENTITY_TO_CLASS(ammo_ARgrenades, CMP5AmmoGrenade);
