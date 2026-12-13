#include <gtest/gtest.h>

#include "GameNetwork/GenOnline/GenOnlineProRules.h"


namespace GenOnlineProRules
{
TEST(GenOnlineProRules, SuggestsOnlyMatchingFormats)
{
	EXPECT_EQ(suggestedPreset("maps\\Twilight Flame\\TWILIGHT FLAME.map", 50000, true), Preset::Twilight);
	EXPECT_EQ(suggestedPreset("Twilight Flame.map", 10000, true), Preset::Defcon);
	EXPECT_EQ(suggestedPreset("Twilight Flame.map", 50000, false), Preset::Defcon);
	EXPECT_EQ(suggestedPreset("Twilight Flame Custom.map", 50000, true), Preset::Defcon);
	EXPECT_EQ(suggestedPreset("maps/Defcon 6/Defcon6.map", 50000, false), Preset::Defcon);
}

TEST(GenOnlineProRules, DistinguishesTwilightConventions)
{
	const auto defcon = defaults(Preset::Defcon);
	EXPECT_TRUE(defcon.particle && defcon.stealth && defcon.neutron);
	EXPECT_FALSE(defcon.demo);
	const auto tf = defaults(Preset::Twilight);
	EXPECT_TRUE(tf.neutron && tf.demo);
	EXPECT_FALSE(tf.particle || tf.stealth);
}

TEST(GenOnlineProRules, KeepsSiloResearchButNeverPermitsTacticalMigs)
{
	EXPECT_FALSE(bannedUpgrade(matchFlags(Rules{}), "Upgrade_ChinaTacticalNukeMig"));
	for (const auto preset : {Preset::Defcon, Preset::Twilight})
	{
		auto r = defaults(preset);
		for (int i = 0; i < 8; ++i)
		{
			r.neutron = i & 1;
			r.stealth = i & 2;
			r.demo = i & 4;
			const unsigned flags = matchFlags(r);
			EXPECT_NE(flags & Active, 0u);
			EXPECT_TRUE(bannedUpgrade(flags, "Upgrade_ChinaTacticalNukeMig"));
			EXPECT_FALSE(bannedUpgrade(flags, "Upgrade_ChinaNuclearTanks"));
			EXPECT_FALSE(bannedUpgrade(flags, "Upgrade_ChinaUraniumShells"));
			EXPECT_EQ(bannedUpgrade(flags, "Upgrade_ChinaNeutronShells"), !r.neutron);
			EXPECT_EQ(bannedUpgrade(flags, "AirF_Upgrade_StealthComanche"), !r.stealth);
			EXPECT_EQ(bannedUpgrade(flags, "Demo_Upgrade_SuicideBomb"), !r.demo);
			Rules decoded;
			ASSERT_TRUE(decode(flags, decoded));
			EXPECT_EQ(decoded, r);
		}
	}
}

TEST(GenOnlineProRules, PreservesOptions)
{
	for (int preset = 0; preset < 2; ++preset)
	for (int flags = 0; flags < 16; ++flags)
	{
		auto r = defaults(Preset(preset));
		r.particle = flags & 1;
		r.stealth = flags & 2;
		r.neutron = flags & 4;
		r.demo = flags & 8;
		Rules decoded;
		ASSERT_TRUE(decode(matchFlags(r), decoded));
		ASSERT_EQ(decoded, r);
		ASSERT_TRUE(decode(0, decoded));
		ASSERT_FALSE(decoded.enabled);
	}
}

TEST(GenOnlineProRules, RejectsAgreementsOfOlderBuilds)
{
	Rules decoded;
	EXPECT_FALSE(decode(Active | 32, decoded));
	EXPECT_FALSE(decode(Active | (1u << 8), decoded));
	EXPECT_FALSE(decode(Active | (1u << 22), decoded));
	EXPECT_FALSE(decode(2, decoded));
}

TEST(GenOnlineProRules, ChecksBuildingsAndAircraftAcrossFactions)
{
	const auto flags = matchFlags(defaults(Preset::Defcon));
	for (auto name : {"AmericaJetAurora", "AirF_AmericaJetAurora", "SupW_AmericaJetAurora", "Lazr_AmericaJetAurora",
		"GLAScudStorm", "Demo_GLAScudStorm", "Slth_GLAScudStorm", "Chem_GLAScudStorm", "GLAVehicleCombatBikeTerrorist",
		"AmericaParticleCannonUplink", "Lazr_AmericaParticleCannonUplink", "AirF_AmericaParticleCannonUplink"})
	{
		EXPECT_EQ(limit(flags, category(name)), 0);
		EXPECT_EQ(limit(0, category(name)), -1);
	}
	EXPECT_EQ(limit(flags, category("SupW_AmericaParticleCannonUplink")), 1);
	EXPECT_EQ(limit(matchFlags(defaults(Preset::Twilight)), category("SupW_AmericaParticleCannonUplink")), 0);
	for (auto name : {"ChinaNuclearMissileLauncher", "Demo_GLAVehicleCombatBike", "Lazr_AmericaPatriotBattery",
		"Tank_ChinaGattlingCannon", "Slth_GLAStingerSite"})
		EXPECT_EQ(limit(flags, category(name)), -1);
}
}
