#pragma once

#include "Common/SpecialPower.h"
#include "Common/ThingTemplate.h"
#include "GameLogic/Object.h"
#include "GameNetwork/GameInfo.h"
#include "GameNetwork/GenOnline/GenOnlineProRules.h"
#if RTS_ZEROHOUR
#include "Common/Upgrade.h"
#include "Common/Player.h"
#endif

class Player;

namespace GenOnlineProRules
{
// A source of null applies the rules without the launching structure.
inline bool launchBlocked(const SpecialPowerTemplate* power, const Object* source = nullptr)
{
	if (!TheGameInfo || !(TheGameInfo->genOnlineProRules & Active) || !power) return false;
	const SpecialPowerType type = power->getSpecialPowerType();
	// A superweapon placed by the map or created by a script keeps its scripted countdown and launch.
	if (source && source->getBuilderID() == INVALID_ID) return false;
#if RTS_ZEROHOUR
	// Every Zero Hour Particle Cannon fires the same power, so only the launching structure tells the allowed one apart.
	if (type == SPECIAL_PARTICLE_UPLINK_CANNON)
		return !(TheGameInfo->genOnlineProRules & AllowParticle) ||
			(source && category(source->getTemplate()->getName().str()) != Category::Particle);
	if (type == SUPW_SPECIAL_PARTICLE_UPLINK_CANNON) return !(TheGameInfo->genOnlineProRules & AllowParticle);
	if (type == LAZR_SPECIAL_PARTICLE_UPLINK_CANNON) return true;
	if (type == NUKE_SPECIAL_NEUTRON_MISSILE || type == SUPW_SPECIAL_NEUTRON_MISSILE) return true;
#endif
	return type == SPECIAL_NEUTRON_MISSILE || type == SPECIAL_PARTICLE_UPLINK_CANNON || type == SPECIAL_SCUD_STORM;
}

inline bool buildBanned(const ThingTemplate* thing)
{
	return TheGameInfo && thing && limit(TheGameInfo->genOnlineProRules, category(thing->getName().str())) == 0;
}

#if RTS_ZEROHOUR
inline bool upgradeBlocked(const UpgradeTemplate* upgrade)
{
	return TheGameInfo && TheGameInfo->genOnlineProRules && upgrade &&
		bannedUpgrade(TheGameInfo->genOnlineProRules, upgrade->getUpgradeName().str());
}
#endif
}
