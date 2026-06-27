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

class CKnife : public CBaseEntity
{
	void Spawn()
	{
		SET_MODEL(edict(), "models/w_knife.mdl");
		UTIL_SetSize(pev, Vector(-2, -2, 0), Vector(2, 2, 2));
		pev->solid = SOLID_BBOX;
		pev->movetype = MOVETYPE_TOSS;
		pev->velocity = gpGlobals->v_forward * 2000;
		pev->nextthink = gpGlobals->time + 0.1f;
		pev->health = pev->max_health = 1000;
		pev->takedamage = DAMAGE_YES;
	}
	void Sparking()
	{
#ifndef CLIENT_DLL
		UTIL_Sparks(pev->origin);
#endif
	}
	bool TakeDamage(entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType) override
	{
		Sparking();
		pev->movetype = MOVETYPE_TOSS;
		pev->velocity = g_vecAttackDir * flDamage;
		return CBaseEntity::TakeDamage(pevInflictor, pevAttacker, flDamage, bitsDamageType);
	}
	void Think()
	{
		pev->nextthink = gpGlobals->time + 0.1f;
		if (pev->velocity != g_vecZero)
		{
			pev->angles = UTIL_VecToAngles(pev->velocity);
			pev->armortype = 0;
		}
	}
	void Touch(CBaseEntity* pOther)
	{
		if (pOther->pev->takedamage != DAMAGE_NO)
		{
			if (pOther->IsPlayer())
			{
#ifndef CLIENT_DLL
				auto player = (CBasePlayer*)pOther;
				player->GiveNamedItem("weapon_knife");
#endif
			}
			else
			{
				pOther->TakeDamage(VARS(pev->owner), VARS(pev->owner), gSkillData.plrDmg9MM, DMG_CLUB);
				UTIL_BloodDrips(pev->origin, pev->velocity, pOther->BloodColor(), 255);
				if (pOther->IsBSPModel())
				{
					if (pev->armortype == 0)
					{
						switch (RANDOM_LONG(0, 1))
						{
						case 0:
							EMIT_SOUND_DYN(ENT(pev), CHAN_ITEM, "weapons/knife_hit1.wav", 1, ATTN_NORM, 0, 98 + RANDOM_LONG(0, 3));
							break;
						case 1:
							EMIT_SOUND_DYN(ENT(pev), CHAN_ITEM, "weapons/knife_hit2.wav", 1, ATTN_NORM, 0, 98 + RANDOM_LONG(0, 3));
							break;
						}
						pev->armortype = 1;
					}
				}
				else
				{
					char* sound;
					switch (RANDOM_LONG(1, 3))
					{
					case 1: sound = "weapons/knife_hitbod1.wav"; break;
					case 2: sound = "weapons/knife_hitbod2.wav"; break;
					case 3: sound = "weapons/knife_hitbod3.wav"; break;
					}
					EMIT_SOUND(edict(), CHAN_ITEM, sound, 1, ATTN_NORM);
				}
				Create("weapon_knife", pev->origin, pev->angles, edict());
			}
			UTIL_Remove(this);
		}
		else
		{
			pev->movetype = MOVETYPE_FLY;
			pev->velocity = g_vecZero;
			pev->owner = NULL;
			Sparking();
		}
	}
};

LINK_ENTITY_TO_CLASS(knife, CKnife)

//LINK_ENTITY_TO_CLASS(weapon_glock, CGlock)
//LINK_ENTITY_TO_CLASS(weapon_9mmhandgun, CGlock)
LINK_ENTITY_TO_CLASS(weapon_knife, CGlock)

void CGlock::Spawn()
{
	//pev->classname = MAKE_STRING("weapon_9mmhandgun"); // hack to allow for old names
	Precache();
	m_iId = WEAPON_GLOCK;
	SET_MODEL(ENT(pev), "models/w_knife.mdl");

	m_iDefaultAmmo = 1;

	FallInit(); // get ready to fall down.
}


void CGlock::Precache()
{
	PRECACHE_MODEL("models/v_knife.mdl");
	PRECACHE_MODEL("models/w_knife.mdl");
	PRECACHE_MODEL("models/p_knife.mdl");

	PRECACHE_SOUND("items/9mmclip1.wav");

	PRECACHE_SOUND("weapons/knife_hit1.wav");
	PRECACHE_SOUND("weapons/knife_hit2.wav");
	PRECACHE_SOUND("weapons/knife_hitbod1.wav");
	PRECACHE_SOUND("weapons/knife_hitbod2.wav");
	PRECACHE_SOUND("weapons/knife_hitbod3.wav");
	PRECACHE_SOUND("weapons/knife_miss1.wav");
}

bool CGlock::GetItemInfo(ItemInfo* p)
{
	p->pszName = STRING(pev->classname);
	p->pszAmmo1 = "knife_ammo";
	p->iMaxAmmo1 = 5;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = WEAPON_NOCLIP;
	p->iSlot = 0;
	p->iPosition = 1;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_GLOCK;
	p->iWeight = GLOCK_WEIGHT;

	return true;
}

bool CGlock::Deploy()
{
	return DefaultDeploy("models/v_knife.mdl", "models/p_knife.mdl", KNIFE_DRAW, "onehanded");
}

void CGlock::Holster()
{
	CBasePlayerWeapon::Holster();
	SendWeaponAnim(KNIFE_HOLSTER);
}

void CGlock::SecondaryAttack()
{
	m_flNextPrimaryAttack = m_flNextSecondaryAttack = 0.5f;
	if (pev->armortype == 0)
	{
		pev->armortype = gpGlobals->time + 0.68f;
		SendWeaponAnim(KNIFE_IDLE3);
	}
}

void CGlock::PrimaryAttack()
{
	bool fDidHit = false;

	TraceResult tr;

	UTIL_MakeVectors(m_pPlayer->pev->v_angle);
	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecEnd = vecSrc + gpGlobals->v_forward * 32;

	UTIL_TraceLine(vecSrc, vecEnd, dont_ignore_monsters, ENT(m_pPlayer->pev), &tr);

#ifndef CLIENT_DLL
	if (tr.flFraction >= 1.0)
	{
		UTIL_TraceHull(vecSrc, vecEnd, dont_ignore_monsters, head_hull, ENT(m_pPlayer->pev), &tr);
		if (tr.flFraction < 1.0)
		{
			// Calculate the point of intersection of the line (or hull) and the object we hit
			// This is and approximation of the "best" intersection
			CBaseEntity* pHit = CBaseEntity::Instance(tr.pHit);
			if (!pHit || pHit->IsBSPModel())
				FindHullIntersection(vecSrc, tr, VEC_DUCK_HULL_MIN, VEC_DUCK_HULL_MAX, m_pPlayer->edict());
			vecEnd = tr.vecEndPos; // This is the point on the actual surface (the hull could have hit space)
		}
	}
#endif

	switch (RANDOM_LONG(1, 3))
	{
	case 1: SendWeaponAnim(KNIFE_ATTACK1); break;
	case 2: SendWeaponAnim(KNIFE_ATTACK2); break;
	case 3: SendWeaponAnim(KNIFE_ATTACK3); break;
	}

	EMIT_SOUND(m_pPlayer->edict(), CHAN_AUTO, "weapons/knife_miss1.wav", 1, ATTN_NORM);

	if (tr.flFraction >= 1.0)
	{
		// miss
		m_flNextPrimaryAttack = GetNextAttackDelay(0.5f);
		// player "shoot" animation
		m_pPlayer->SetAnimation(PLAYER_ATTACK1);
	}
	else
	{
		switch (RANDOM_LONG(1, 3))
		{
		case 1: SendWeaponAnim(KNIFE_ATTACK1_MISS); break;
		case 2: SendWeaponAnim(KNIFE_ATTACK2_MISS); break;
		case 3: SendWeaponAnim(KNIFE_ATTACK3_MISS); break;
		}

		// player "shoot" animation
		m_pPlayer->SetAnimation(PLAYER_ATTACK1);

#ifndef CLIENT_DLL

		// hit
		fDidHit = true;
		CBaseEntity* pEntity = CBaseEntity::Instance(tr.pHit);

		ClearMultiDamage();

		// JoshA: Changed from < -> <= to fix the full swing logic since client weapon prediction.
		// -1.0f + 1.0f = 0.0f. UTIL_WeaponTimeBase is always 0 with client weapon prediction (0 time base vs curtime base)
		if ((m_flNextPrimaryAttack + 1.0f <= UTIL_WeaponTimeBase()) || g_pGameRules->IsMultiplayer())
		{
			// first swing does full damage
			pEntity->TraceAttack(m_pPlayer->pev, gSkillData.plrDmgCrowbar, gpGlobals->v_forward, &tr, DMG_CLUB);
		}
		else
		{
			// subsequent swings do half
			pEntity->TraceAttack(m_pPlayer->pev, gSkillData.plrDmgCrowbar / 2, gpGlobals->v_forward, &tr, DMG_CLUB);
		}
		ApplyMultiDamage(m_pPlayer->pev, m_pPlayer->pev);

#endif

		m_flNextPrimaryAttack = GetNextAttackDelay(0.25);

#ifndef CLIENT_DLL
		// play thwack, smack, or dong sound
		float flVol = 1.0;
		bool fHitWorld = true;

		if (pEntity)
		{
			if (pEntity->Classify() != CLASS_NONE && pEntity->Classify() != CLASS_MACHINE)
			{
				// play thwack or smack sound
				switch (RANDOM_LONG(0, 2))
				{
				case 0:
					EMIT_SOUND(ENT(m_pPlayer->pev), CHAN_ITEM, "weapons/knife_hitbod1.wav", 1, ATTN_NORM);
					break;
				case 1:
					EMIT_SOUND(ENT(m_pPlayer->pev), CHAN_ITEM, "weapons/knife_hitbod2.wav", 1, ATTN_NORM);
					break;
				case 2:
					EMIT_SOUND(ENT(m_pPlayer->pev), CHAN_ITEM, "weapons/knife_hitbod3.wav", 1, ATTN_NORM);
					break;
				}
				m_pPlayer->m_iWeaponVolume = 128;
				flVol = 0.1;
				fHitWorld = false;
			}
		}

		// play texture hit sound
		// UNDONE: Calculate the correct point of intersection when we hit with the hull instead of the line

		if (fHitWorld)
		{
			float fvolbar = TEXTURETYPE_PlaySound(&tr, vecSrc, vecSrc + (vecEnd - vecSrc) * 2, BULLET_PLAYER_CROWBAR);

			if (g_pGameRules->IsMultiplayer())
			{
				// override the volume here, cause we don't play texture sounds in multiplayer,
				// and fvolbar is going to be 0 from the above call.

				fvolbar = 1;
			}

			// also play crowbar strike
			switch (RANDOM_LONG(0, 1))
			{
			case 0:
				EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_ITEM, "weapons/knife_hit1.wav", fvolbar, ATTN_NORM, 0, 98 + RANDOM_LONG(0, 3));
				break;
			case 1:
				EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_ITEM, "weapons/knife_hit2.wav", fvolbar, ATTN_NORM, 0, 98 + RANDOM_LONG(0, 3));
				break;
			}
			
			DecalGunshot(&tr, BULLET_PLAYER_CROWBAR);
		}

		m_pPlayer->m_iWeaponVolume = flVol * 512;
#endif
	}
	m_flTimeWeaponIdle = 3;
	m_pPlayer->pev->punchangle.x -= 1;
}

void CGlock::WeaponIdle()
{
	ResetEmptySound();

	m_pPlayer->GetAutoaimVector(AUTOAIM_10DEGREES);

	if (m_flTimeWeaponIdle > UTIL_WeaponTimeBase())
		return;

	if (0 != m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType])
	{
		switch (RANDOM_LONG(1, 2))
		{
		case 1: SendWeaponAnim(KNIFE_IDLE), m_flTimeWeaponIdle = 2.31f; break;
		case 2: SendWeaponAnim(KNIFE_IDLE2), m_flTimeWeaponIdle = 2; break;
		}
	}
	else
		RetireWeapon();
}

void CGlock::ItemPostFrame()
{
	if (pev->armortype < gpGlobals->time && pev->armortype != 0)
	{
		m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType]--;
		Create("knife", m_pPlayer->GetGunPosition(), m_pPlayer->pev->angles, m_pPlayer->edict());
		if (0 != m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType])
			SendWeaponAnim(KNIFE_DRAW);
		else
		{
			m_pPlayer->ClearWeaponBit(m_iId);
			SetThink(&CGlock::DestroyItem);
			pev->nextthink = gpGlobals->time + 0.1f;
		}
		m_pPlayer->pev->punchangle.x -= 5;
		pev->armortype = 0;
		EMIT_SOUND(m_pPlayer->edict(), CHAN_ITEM, "weapons/knife_miss1.wav", 1, ATTN_NORM);
	}
	CBasePlayerWeapon::ItemPostFrame();
}