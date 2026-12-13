#include "PreRTS.h"
#include "GameClient/GenOnlineProRulesDialog.h"
#include "Common/NameKeyGenerator.h"
#include "GameClient/Gadget.h"
#include "GameClient/GadgetCheckBox.h"
#include "GameClient/GadgetPushButton.h"
#include "GameClient/GadgetStaticText.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/KeyDefs.h"
#include "GameClient/MapUtil.h"
#include "GameClient/WindowLayout.h"
#include "GameNetwork/GenOnline/GenOnlineGame.h"
#include "GameNetwork/GenOnline/GenOnlineInterfaces.h"
#include <format>
#include <initializer_list>
#include <map>

namespace GenOnlineProRules
{
namespace
{
struct AutoApplied
{
	int64_t lobbyID = -1;
	std::string path;
};
AutoApplied autoApplied;

struct Dialog
{
	WindowLayout* layout = nullptr;
	GameWindow* root = nullptr;
	int64_t lobbyID = -1;
	std::string path;
	bool editable = false;
	std::wstring mapName;
	Preset suggested = Preset::Defcon;
	Rules original;
	Rules draft;
};
Dialog dialog;

GameWindow* field(const char* name)
{
	AsciiString key;
	key.format("GenOnlineProRules.wnd:%s", name);
	return TheWindowManager->winGetWindowFromId(nullptr, TheNameKeyGenerator->nameToKey(key.str()));
}

bool available(const LobbyEntry& entry)
{
	return entry.lobby_type == ELobbyType::CustomGame && TheGenOnlineGame &&
		!TheGenOnlineGame->isQMGame() && TheGenOnlineGame->GetStartPhase() == EStartPhase::Idle;
}

bool current(GenOnlineLobbyInterface& lobby)
{
	const auto& entry = lobby.GetCurrentLobby();
	return lobby.IsInLobby() && available(entry) && dialog.lobbyID == entry.lobbyID &&
		dialog.path == entry.map_path && dialog.original == entry.proRules &&
		dialog.editable == lobby.CanChangeLobbySettings();
}

Preset suggest(const LobbyEntry& entry)
{
#if RTS_ZEROHOUR
	std::map<int, int> teams;
	for (int i = 0; i < TheGenOnlineGame->getSlotCount(); ++i)
	{
		const auto* slot = TheGenOnlineGame->getConstSlot(i);
		if (slot && slot->isOccupied() && slot->getPlayerTemplate() != PLAYERTEMPLATE_OBSERVER)
			++teams[slot->getTeamNumber()];
	}
	const bool threeVsThree = teams.size() == 2 && teams.begin()->first >= 0 &&
		teams.begin()->second == 3 && teams.rbegin()->second == 3;
	return suggestedPreset(entry.map_path, entry.starting_cash, threeVsThree);
#else
	return Preset::Defcon;
#endif
}

void note(const char* name, const std::wstring& text)
{
	GadgetStaticTextSetText(field(name), UnicodeString(text.c_str()));
}

void button(const char* name, const std::wstring& text)
{
	auto* window = field(name);
	UnicodeString label(text.c_str());
	if (window->winGetText().compare(label) != 0)
		GadgetButtonSetText(window, label);
}

void toggle(const char* name, const std::wstring& text, bool checked, bool enabled)
{
	auto* window = field(name);
	UnicodeString label(text.c_str());
	if (window->winGetText().compare(label) != 0)
		GadgetCheckBoxSetText(window, label);
	// GadgetCheckBoxSetChecked reports a click to the dialog, which would redraw it without end.
	WinInstanceData* data = window->winGetInstanceData();
	if (checked) BitSet(data->m_state, WIN_STATE_SELECTED);
	else BitClear(data->m_state, WIN_STATE_SELECTED);
	window->winEnable(enabled);
}

#if RTS_ZEROHOUR
bool optionsMatch(Rules a, const Rules& b)
{
	a.enabled = b.enabled;
	return a == b;
}
#endif

void draw()
{
	const auto& r = dialog.draft;
	const bool edit = dialog.editable;
	note("Title", L"PRO RULES");
	note("Subtitle", std::format(L"{}   /   {}", dialog.mapName, edit ? L"You are the host" : L"Set by the host"));
	toggle("Enabled", L"Play with Pro Rules", r.enabled, edit);
	note("Status", r.enabled ? L"Every player gets the same rules. The game enforces them." :
		L"Pro Rules are off. The match plays with the normal game rules.");
	note("CoreTitle", L"ALWAYS IN EFFECT");
#if RTS_ZEROHOUR
	note("Core1", L"No Scud Storm, Aurora, Tactical Nuke MiGs, terrorist bikes or other Particle Cannons.");
	note("Core2", L"Nuclear Missile Silo can still research but not fire.");
	note("OptionsTitle", L"OPTIONS");
	note("PresetTitle", L"Preset");
	const bool options = edit && r.enabled;
	const bool custom = !optionsMatch(defaults(r.preset), r);
	toggle("PresetDefcon", r.preset == Preset::Defcon && custom ? L"Defcon (changed)" : L"Defcon",
		r.preset == Preset::Defcon, options);
	toggle("PresetTwilight", r.preset == Preset::Twilight && custom ? L"Twilight Flame (changed)" : L"Twilight Flame",
		r.preset == Preset::Twilight, options);
	toggle("Particle", L"Superweapon General Particle Cannon", r.particle, options);
	toggle("Stealth", L"Stealth Comanche", r.stealth, options);
	toggle("Neutron", L"Neutron Shells", r.neutron, options);
	toggle("Demo", L"Demolitions upgrade", r.demo, options);
#else
	note("Core1", L"No superweapons and no Aurora Bombers.");
	note("Core2", L"Nuclear Missile Silo can still research but not fire.");
#endif
	note("Saved", edit ? L"Your choices are saved and used again in the next lobby you host." :
		L"Only the host can change Pro Rules.");
	button("Apply", L"Apply");
	button("Cancel", edit ? L"Cancel" : L"Close");
	field("Apply")->winHide(!edit);
}

void apply(GenOnlineLobbyInterface& lobby)
{
	GenOnlineServicesManager::Settings.Lobby_SetProRules(dialog.draft);
	const auto& entry = lobby.GetCurrentLobby();
	autoApplied = {entry.lobbyID, entry.map_path};
	lobby.SetProRules(dialog.draft);
	close();
}

WindowMsgHandledType systemMessage(GameWindow*, UnsignedInt msg, WindowMsgData data, WindowMsgData result)
{
	if (msg == GWM_INPUT_FOCUS)
	{
		if (data == TRUE) *(Bool*)result = TRUE;
		return MSG_HANDLED;
	}
	if (!dialog.layout || msg != GBM_SELECTED) return MSG_IGNORED;
	auto clicked = [data](const char* name) { return (GameWindow*)data == field(name); };
	auto* lobby = GenOnlineServicesManager::GetInterface<GenOnlineLobbyInterface>();
	if (clicked("Cancel") || !lobby || !current(*lobby))
	{
		close();
		return MSG_HANDLED;
	}
	auto& r = dialog.draft;
	if (!dialog.editable)
	{
		draw();
		return MSG_HANDLED;
	}
	if (clicked("Apply"))
	{
		apply(*lobby);
		return MSG_HANDLED;
	}
	auto select = [&r](Preset preset)
	{
		const bool enabled = r.enabled;
		r = defaults(preset);
		r.enabled = enabled;
	};
	if (clicked("Enabled")) r.enabled = !r.enabled;
	else if (clicked("PresetDefcon")) select(Preset::Defcon);
	else if (clicked("PresetTwilight")) select(Preset::Twilight);
	else if (clicked("Particle")) r.particle = !r.particle;
	else if (clicked("Stealth")) r.stealth = !r.stealth;
	else if (clicked("Neutron")) r.neutron = !r.neutron;
	else if (clicked("Demo")) r.demo = !r.demo;
	draw();
	return MSG_HANDLED;
}

WindowMsgHandledType input(GameWindow*, UnsignedInt msg, WindowMsgData key, WindowMsgData state)
{
	if (msg != GWM_CHAR || (UnsignedByte)key != KEY_ESC) return MSG_IGNORED;
	if (BitIsSet((UnsignedByte)state, KEY_STATE_UP)) close();
	return MSG_HANDLED;
}

void shiftUp(std::initializer_list<const char*> names, Int distance)
{
	for (auto name : names)
	{
		Int x, y;
		field(name)->winGetPosition(&x, &y);
		field(name)->winSetPosition(x, y - distance);
	}
}
}

void open()
{
	auto* lobby = GenOnlineServicesManager::GetInterface<GenOnlineLobbyInterface>();
	if (dialog.layout || !lobby || !lobby->IsInLobby() || !available(lobby->GetCurrentLobby())) return;
	auto* layout = TheWindowManager->winCreateLayout("Menus/GenOnlineProRules.wnd");
	if (!layout) return;
	for (auto name : {"Root", "Title", "Subtitle", "Enabled", "Status", "CoreTitle", "Core1", "Core2", "LineOptions",
		"OptionsTitle", "PresetTitle", "PresetDefcon", "PresetTwilight", "Particle", "Stealth", "Neutron", "Demo",
		"LineSaved", "Saved", "Apply", "Cancel"})
	{
		if (!field(name))
		{
			layout->destroyWindows();
			deleteInstance(layout);
			return;
		}
	}
	const auto& entry = lobby->GetCurrentLobby();
	const auto& settings = GenOnlineServicesManager::Settings;
	dialog.layout = layout;
	dialog.root = field("Root");
	dialog.lobbyID = entry.lobbyID;
	dialog.path = entry.map_path;
	dialog.mapName = from_utf8(entry.map_name);
	if (dialog.mapName.size() > 32) dialog.mapName = L"Custom map";
	dialog.editable = lobby->CanChangeLobbySettings();
	dialog.suggested = suggest(entry);
	dialog.original = entry.proRules;
	dialog.draft = entry.proRules.enabled || !dialog.editable ? entry.proRules
		: settings.Lobby_HasProRules() ? settings.Lobby_ProRules() : defaults(dialog.suggested);
	dialog.draft.enabled = entry.proRules.enabled;
	if (!dialog.editable)
	{
		Int x, y;
		field("Apply")->winGetPosition(&x, &y);
		field("Cancel")->winSetPosition(x, y);
	}
#if !RTS_ZEROHOUR
	Int left, top, right, bottom, width, height;
	field("LineOptions")->winGetPosition(&left, &top);
	field("LineSaved")->winGetPosition(&right, &bottom);
	for (auto name : {"LineOptions", "OptionsTitle", "PresetTitle", "PresetDefcon", "PresetTwilight", "Particle",
		"Stealth", "Neutron", "Demo"})
		field(name)->winHide(TRUE);
	shiftUp({"LineSaved", "Saved", "Apply", "Cancel"}, bottom - top);
	dialog.root->winGetSize(&width, &height);
	dialog.root->winSetSize(width, height - (bottom - top));
	Int rootX, rootY;
	dialog.root->winGetPosition(&rootX, &rootY);
	dialog.root->winSetPosition(rootX, rootY + (bottom - top) / 2);
#endif
	dialog.root->winSetSystemFunc(systemMessage);
	dialog.root->winSetInputFunc(input);
	layout->hide(FALSE);
	draw();
	layout->bringForward();
	dialog.root->winBringToTop();
	TheWindowManager->winSetModal(dialog.root);
	TheWindowManager->winSetFocus(dialog.root);
}

void refresh(GameWindow* control, GenOnlineLobbyInterface& lobby)
{
	const auto& entry = lobby.GetCurrentLobby();
	if (dialog.layout && !current(lobby))
	{
		// A guest follows the host's changes while the dialog is open, and the host keeps unapplied choices.
		if (lobby.IsInLobby() && available(entry) && dialog.lobbyID == entry.lobbyID &&
			dialog.editable == lobby.CanChangeLobbySettings())
		{
			dialog.path = entry.map_path;
			dialog.mapName = from_utf8(entry.map_name);
			if (dialog.mapName.size() > 32) dialog.mapName = L"Custom map";
			dialog.original = entry.proRules;
			if (!dialog.editable) dialog.draft = entry.proRules;
			draw();
		}
		else
		{
			close();
		}
	}
	// The rules the host last applied return in each lobby and after each map change until the host changes them.
	const auto& settings = GenOnlineServicesManager::Settings;
	if (lobby.IsInLobby() && available(entry) && lobby.CanChangeLobbySettings() &&
		(autoApplied.lobbyID != entry.lobbyID || autoApplied.path != entry.map_path))
	{
		autoApplied = {entry.lobbyID, entry.map_path};
		if (settings.Lobby_HasProRules() && settings.Lobby_ProRules().enabled && !entry.proRules.enabled)
			lobby.SetProRules(settings.Lobby_ProRules());
	}
	if (!control) return;
	control->winHide(entry.lobby_type != ELobbyType::CustomGame);
	control->winEnable(available(entry));
	UnicodeString label(entry.proRules.enabled ? L"Pro Rules ON" : L"Pro Rules OFF");
	if (control->winGetText().compare(label) != 0)
		GadgetButtonSetText(control, label);
}

void close()
{
	if (!dialog.layout) return;
	TheWindowManager->winUnsetModal(dialog.root);
	dialog.layout->destroyWindows();
	deleteInstance(dialog.layout);
	dialog = {};
}
}
