#pragma once

#include <string>
#include <string_view>

namespace GenOnlineProRules
{
enum class Preset { Defcon, Twilight };

struct Rules
{
	bool enabled = false;
	Preset preset = Preset::Defcon;
	bool particle = true;
	bool stealth = true;
	bool neutron = true;
	bool demo = false;
	bool operator==(const Rules&) const = default;
};

enum MatchFlag : unsigned
{
	Active = 1,
	BanNeutron = 2,
	BanStealth = 4,
	BanDemolitions = 8,
	AllowParticle = 16,
	TwilightPreset = 1u << 20
};

// Older builds used the other bits for defence caps, areas and the Carpet Bomb, so a flag outside this set marks a foreign agreement.
constexpr unsigned KnownFlags = Active | BanNeutron | BanStealth | BanDemolitions | AllowParticle | TwilightPreset;

inline unsigned matchFlags(const Rules& r)
{
	if (!r.enabled) return 0;
	unsigned flags = Active;
	if (!r.neutron) flags |= BanNeutron;
	if (!r.stealth) flags |= BanStealth;
	if (!r.demo) flags |= BanDemolitions;
	if (r.particle) flags |= AllowParticle;
	if (r.preset == Preset::Twilight) flags |= TwilightPreset;
	return flags;
}

inline bool bannedUpgrade(unsigned flags, std::string_view name)
{
	return (flags & Active) && (name == "Upgrade_ChinaTacticalNukeMig" ||
		((flags & BanNeutron) && name == "Upgrade_ChinaNeutronShells") ||
		((flags & BanStealth) && name == "AirF_Upgrade_StealthComanche") ||
		((flags & BanDemolitions) && name == "Demo_Upgrade_SuicideBomb"));
}

inline Rules defaults(Preset preset)
{
	Rules r;
	r.enabled = true;
	r.preset = preset;
	if (preset == Preset::Twilight)
	{
		r.particle = false;
		r.stealth = false;
		r.demo = true;
	}
	return r;
}

inline Preset suggestedPreset(std::string_view path, unsigned cash, bool threeVsThree)
{
	path.remove_prefix(path.find_last_of("/\\") + 1);
	std::string key;
	for (char c : path)
	{
		if (c == '.') break;
		if (c != ' ' && c != '_' && c != '-')
			key += c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c;
	}
	return key == "twilightflame" && cash == 50000 && threeVsThree ? Preset::Twilight : Preset::Defcon;
}

inline bool decode(unsigned flags, Rules& r)
{
	if (!flags)
	{
		r = {};
		return true;
	}
	if (!(flags & Active) || (flags & ~KnownFlags)) return false;
	Rules value;
	value.enabled = true;
	value.preset = flags & TwilightPreset ? Preset::Twilight : Preset::Defcon;
	value.particle = flags & AllowParticle;
	value.stealth = !(flags & BanStealth);
	value.neutron = !(flags & BanNeutron);
	value.demo = !(flags & BanDemolitions);
	r = value;
	return true;
}

enum class Category { Other, Banned, Particle };

inline Category category(std::string_view name)
{
	if (name.ends_with("VehicleCombatBikeTerrorist") || name.ends_with("JetAurora") || name.ends_with("ScudStorm"))
		return Category::Banned;
	if (name.ends_with("ParticleCannonUplink"))
		return name == "SupW_AmericaParticleCannonUplink" ? Category::Particle : Category::Banned;
	return Category::Other;
}

inline int limit(unsigned flags, Category type)
{
	if (!(flags & Active) || type == Category::Other) return -1;
	if (type == Category::Banned) return 0;
	return flags & AllowParticle ? 1 : 0;
}
}
