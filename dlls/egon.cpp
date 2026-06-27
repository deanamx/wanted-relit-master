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
#include "player.h"
#include "monsters.h"
#include "weapons.h"
#include "effects.h"
#include "customentity.h"
#include "gamerules.h"
#include "UserMessages.h"

LINK_ENTITY_TO_CLASS(weapon_bow, CEgon)

void CEgon::Spawn()
{
	Precache();
	m_iId = WEAPON_EGON;
	SET_MODEL(ENT(pev), "models/w_bow.mdl");
	m_iDefaultAmmo = 1;
	FallInit(); // get ready to fall down.
}


void CEgon::Precache()
{
	PRECACHE_MODEL("models/w_bow.mdl");
	PRECACHE_MODEL("models/v_bow.mdl");
	PRECACHE_MODEL("models/p_bow.mdl");
	PRECACHE_MODEL("models/arrow.mdl");
	PRECACHE_MODEL("models/w_9mmclip.mdl");

	PRECACHE_SOUND("items/9mmclip1.wav");
	PRECACHE_SOUND("weapons/357_cock1.wav");
	PRECACHE_SOUND("weapons/cbar_hitbod3.wav");
	PRECACHE_SOUND("weapons/bow_fire1.wav");
	PRECACHE_SOUND("weapons/bow_hit1.wav");
	PRECACHE_SOUND("weapons/bow_hitbod1.wav");
	PRECACHE_SOUND("weapons/bow_reload1.wav");
}


bool CEgon::Deploy()
{
	pev->armortype = 0;
	m_pPlayer->m_flNextAttack = gpGlobals->time + 1;
	return DefaultDeploy("models/v_bow.mdl", "models/p_bow.mdl", BOW_DRAW, "egon");
}

void CEgon::Holster()
{
	CBasePlayerWeapon::Holster();
	SendWeaponAnim(BOW_HOLSTER);
	m_pPlayer->pev->maxspeed = 0;
}

bool CEgon::GetItemInfo(ItemInfo* p)
{
	p->pszName = STRING(pev->classname);
	p->pszAmmo1 = "bow";
	p->iMaxAmmo1 = 30;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = WEAPON_NOCLIP;
	p->iSlot = 3;
	p->iPosition = 2;
	p->iId = m_iId = WEAPON_EGON;
	p->iFlags = 0;
	p->iWeight = EGON_WEIGHT;

	return true;
}

void CEgon::PrimaryAttack()
{
	if (m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0)
	{
		PlayEmptySound();
		m_flNextSecondaryAttack = m_flNextPrimaryAttack = GetNextAttackDelay(0.5f);
		return;
	}
	
	m_pPlayer->m_iWeaponVolume = QUIET_GUN_VOLUME;
	m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType]--;

	SendWeaponAnim(BOW_FIRE);
	EMIT_SOUND(m_pPlayer->edict(), CHAN_WEAPON, "weapons/bow_fire1.wav", 1, ATTN_NORM);

#ifndef CLIENT_DLL
	auto arrow = Create("arrow_curve", m_pPlayer->GetGunPosition(), m_pPlayer->pev->angles, m_pPlayer->edict());
	arrow->pev->velocity = gpGlobals->v_forward * 2000;
	arrow->pev->angles = UTIL_VecToAngles(arrow->pev->velocity);

	auto spr = CSprite::SpriteCreate("sprites/pistol_smoke1.spr", m_pPlayer->GetGunPosition() + gpGlobals->v_forward * 8, true);
	spr->SetTransparency(kRenderTransAdd, 255, 255, 255, 16, kRenderFxNoDissipation);
	spr->AnimateAndDie(RANDOM_LONG(15, 30));
#endif

	m_pPlayer->pev->punchangle.x -= 5;
	m_pPlayer->pev->punchangle.y += RANDOM_LONG(-5, 5);
	m_flNextPrimaryAttack = m_flNextSecondaryAttack = GetNextAttackDelay(0.5f);
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.5f;
}

void CEgon::SecondaryAttack()
{
	if (0 == m_flStartThrow && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] > 0)
	{
		m_flReleaseThrow = 0;
		m_flStartThrow = gpGlobals->time;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.5f;
		SendWeaponAnim(BOW_PULLBACK);
	}

	if (0 != m_flStartThrow)
		m_pPlayer->pev->maxspeed = 128;
}

void CEgon::WeaponIdle()
{
	ResetEmptySound();

	if (m_flReleaseThrow == 0 && 0 != m_flStartThrow)
		m_flReleaseThrow = gpGlobals->time;

	if (m_flTimeWeaponIdle > UTIL_WeaponTimeBase())
		return;

	if (0 != m_flStartThrow)
	{
		m_pPlayer->m_iWeaponVolume = NORMAL_GUN_VOLUME;
		m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType]--;

		SendWeaponAnim(BOW_FIRE);
		EMIT_SOUND(m_pPlayer->edict(), CHAN_WEAPON, "weapons/cbar_hitbod3.wav", 1, ATTN_NORM);

		Vector vecSrc = m_pPlayer->GetGunPosition();

#ifndef CLIENT_DLL
		auto arrow = Create("arrow_straight", vecSrc, m_pPlayer->pev->angles, m_pPlayer->edict());
		arrow->pev->velocity = gpGlobals->v_forward * 2000;
		arrow->pev->angles = UTIL_VecToAngles(arrow->pev->velocity);

		auto spr = CSprite::SpriteCreate("sprites/pistol_smoke1.spr", vecSrc + gpGlobals->v_forward * 8, true);
		spr->SetTransparency(kRenderTransAdd, 255, 255, 255, 32, kRenderFxNoDissipation);
		spr->AnimateAndDie(RANDOM_LONG(15, 30));
#endif

		m_pPlayer->pev->punchangle.x -= 10;
		m_pPlayer->pev->punchangle.y += RANDOM_LONG(-10, 10);
		m_flStartThrow = 0;
		m_flNextPrimaryAttack = m_flNextSecondaryAttack = GetNextAttackDelay(1);
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.5f;
		pev->armortype = 0;
		m_pPlayer->pev->maxspeed = 0;
		return;
	}

	if (m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] > 0)
	{
		if (pev->armortype == 0)
		{
			pev->armortype = 1;
			m_flTimeWeaponIdle = 0.5f;
			SendWeaponAnim(BOW_RELOAD);
			EMIT_SOUND(m_pPlayer->edict(), CHAN_ITEM, "weapons/bow_reload1.wav", 1, ATTN_NORM);
		}
		else if (pev->armortype == 1)
		{
			m_flTimeWeaponIdle = 3;
			SendWeaponAnim(RANDOM_LONG(0, 1) ? BOW_IDLE3 : BOW_IDLE4);
		}
	}
	else
	{
		m_flTimeWeaponIdle = 3;
		SendWeaponAnim(RANDOM_LONG(0, 1) ? BOW_IDLE1 : BOW_IDLE2);
	}
}

class CEgonAmmo : public CBasePlayerAmmo
{
	void Spawn() override
	{
		Precache();
		SET_MODEL(ENT(pev), "models/w_bowammo.mdl");
		CBasePlayerAmmo::Spawn();
	}
	void Precache() override
	{
		PRECACHE_MODEL("models/w_bowammo.mdl");
		PRECACHE_SOUND("items/9mmclip1.wav");
	}
	bool AddAmmo(CBaseEntity* pOther) override
	{
		if (pOther->GiveAmmo(4, "bow", 30) != -1)
		{
			EMIT_SOUND(ENT(pev), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM);
			return true;
		}
		return false;
	}
};

LINK_ENTITY_TO_CLASS(ammo_bow, CEgonAmmo)

#ifndef CLIENT_DLL
class CArrow : public CBaseEntity
{
	void Spawn()
	{
		SET_MODEL(edict(), "models/arrow.mdl");
		pev->solid = SOLID_BBOX;
		if (FClassnameIs(pev, "arrow_curve"))
			pev->movetype = MOVETYPE_TOSS;
		else
			pev->movetype = MOVETYPE_FLY;
		pev->nextthink = gpGlobals->time + 0.1f;
		// trail
		int iGrenadeTrail = PRECACHE_MODEL("sprites/laserbeam.spr");
		MESSAGE_BEGIN(MSG_BROADCAST, SVC_TEMPENTITY);
		WRITE_BYTE(TE_BEAMFOLLOW);
		WRITE_SHORT(entindex());	// entity
		WRITE_SHORT(iGrenadeTrail); // model
		WRITE_BYTE(10);				// life
		WRITE_BYTE(2);				// width
		if (FClassnameIs(pev, "arrow_curve"))
		{
			WRITE_BYTE(128); // r, g, b
			WRITE_BYTE(128); // r, g, b
			WRITE_BYTE(128); // r, g, b
			WRITE_BYTE(128); // brightness
		}
		else
		{
			WRITE_BYTE(255); // r, g, b
			WRITE_BYTE(255); // r, g, b
			WRITE_BYTE(255); // r, g, b
			WRITE_BYTE(255); // brightness
		}
		MESSAGE_END();
	}
	void Think()
	{
		pev->angles = UTIL_VecToAngles(pev->velocity);
	}
	void Touch(CBaseEntity* pOther)
	{
		TraceResult tr;
		UTIL_TraceLine(pev->origin, pev->velocity, dont_ignore_monsters, edict(), &tr);
		if (pOther->pev->takedamage != DAMAGE_NO)
		{
			ClearMultiDamage();
			if (FClassnameIs(pev, "arrow_curve"))
				pOther->TraceAttack(VARS(pev->owner), gSkillData.plrDmg357, pev->velocity, &tr, DMG_BULLET | DMG_NEVERGIB);
			else
				pOther->TraceAttack(VARS(pev->owner), gSkillData.plrDmgCrossbowMonster, pev->velocity, &tr, DMG_BULLET | DMG_NEVERGIB);
			ApplyMultiDamage(VARS(pev->owner), VARS(pev->owner));
			if (pOther->BloodColor() == DONT_BLEED)
			{
				EMIT_SOUND(edict(), CHAN_WEAPON, "weapons/bow_hit1.wav", 0.5f, ATTN_IDLE);
				TEXTURETYPE_PlaySound(&tr, Center(), tr.vecEndPos, BULLET_MONSTER_12MM);
				DecalGunshot(&tr, BULLET_MONSTER_12MM);
			}
			else
			{
				EMIT_SOUND(edict(), CHAN_WEAPON, "weapons/cbar_hitbod1.wav", 0.5f, ATTN_IDLE);
				UTIL_BloodDrips(tr.vecEndPos, pev->velocity, pOther->BloodColor(), 255);
			}
		}
		else
		{
			EMIT_SOUND(edict(), CHAN_WEAPON, "weapons/bow_hit1.wav", 0.5f, ATTN_IDLE);
			TEXTURETYPE_PlaySound(&tr, Center(), tr.vecEndPos, BULLET_MONSTER_12MM);
			DecalGunshot(&tr, BULLET_MONSTER_12MM);
		}
		UTIL_Remove(this);
	}
};

LINK_ENTITY_TO_CLASS(arrow_curve, CArrow)
LINK_ENTITY_TO_CLASS(arrow_straight, CArrow)

#endif