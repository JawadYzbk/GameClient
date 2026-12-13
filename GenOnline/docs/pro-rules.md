# Pro Rules in Generals Online

Pro Rules are a public agreement for a custom lobby. The host turns them on with the Play with Pro Rules check box in the Pro Rules dialog, and every player can open the dialog to see what the host chose. The client enforces every rule: production, launches and research. Map scripts and the existing Limit Superweapons setting still apply. Applying a preset does not change starting cash, teams or the map.

The host's last applied choices, the on or off state included, are saved in `settings.client.json` under `lobby.pro_rules`. They are applied again in each lobby the host creates and after each map change, until the host changes them.

## Zero Hour presets

| Rule | Defcon | Twilight Flame |
| --- | --- | --- |
| Super Weapon General Particle Cannon | One | None |
| Air Force Stealth Comanche upgrade | Allowed | Banned |
| Neutron Shells | Allowed | Allowed |
| Demolition General Demolitions upgrade | Banned | Allowed |

The host picks a preset with its check box, which fills in the four options. Each option can then be changed on its own, and the preset shows as changed.

Both presets bar Scud Storms, Nuclear Missile launches, every Particle Cannon except the one stated above, both Aurora variants, Tactical Nuke MiG research and a Terrorist on a Combat Cycle. A Demolition General Combat Cycle comes with a Rebel instead. Silos can be built for research. China and Tank retain Nuclear Tanks and Uranium Shells. The Stealth Comanche restriction concerns the upgrade. The Neutron Shells option concerns the Nuke Cannon upgrade.

Superweapons placed by the map or created by a map script keep their scripted countdown and launch.

[Legionnaire Generals' FAQ](https://www.legi.cc/bugs-solutions-and-faq/) describes a common baseline. [Generals Style](https://generals-style.com/en/pro-rules) also documents hosts allowing silo research in ordinary matches, banning the single Particle Cannon or varying the Demolitions rule. A lobby called Pro Rules does not imply tournament, Noob Rules, Ground War, no rush or a particular map script.

## Map and host choices

When the host has no saved choices, the dialog suggests the Twilight Flame preset on Twilight Flame with exactly two teams of three and $50,000, and Defcon otherwise.

Original Generals uses a house variant with superweapon, silo and Aurora rules and no options.

## Transport and verification

The host keeps rules in the lobby and sends them over reliable peer connections. The host waits for matching acknowledgements before starting with changed rules. All peers need this build. A peer rejects an agreement that carries flags it does not know. The game records the settings in the replay options and shows PRO RULES in the HUD only when active.

For a live check use a custom lobby with two clients. Check Apply and Cancel, guest visibility, a late join, a host change, map selection, slot availability, readiness and countdown. Verify that all players see the same options, the HUD matches the lobby, the replay retains the rules and a new lobby starts with the saved choices.
