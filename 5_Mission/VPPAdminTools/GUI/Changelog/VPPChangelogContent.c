/*
	In-game changelog content (VPP Admin Tools). Newest section first.

	Authoring rules
	- One builder call per physical line (Enforce: a call statement cannot span lines).
	- Rows: Section(version, date), Added, Changed, Fixed, Removed, Known, Paragraph, Bullet, LinkRow(label, url), Gap().
	- Inline colour: {orange} {blue} {green} {yellow} {red} {muted} {white} ... {/}. No nesting; an unclosed span is closed automatically.
	- Do not put the hash sign, angle brackets or double quotes inside the text. A text that is only a VSTR key (starting with the hash sign) is translated.
	- LinkRow only opens http:// or https:// URLs.
	- After adding a section, bump changelogVersion in assets/config.cpp: the window opens with the toolbar again for every admin and their Don't show again choice resets.

	Other mods can add their own section (shown above VPP's; only VPP's changelogVersion drives the auto-open):

	modded class VPPChangelogContent
	{
		override void Build(VPPChangelogBuilder b)
		{
			b.Section("MyMod 1.2", "2026-10-01");
			b.Added("Something new");
			super.Build(b);
		}
	};
*/
class VPPChangelogContent : Managed
{
	void Build(VPPChangelogBuilder b)
	{
		b.Section("1.9.1", "2026-12-09");
		b.Fixed("{orange}XML Editor{/}: the game froze while loading the types on servers with many types files. The files now load in batches.");
		b.Fixed("Dropdown lists stopped at 50 entries. The XML Editor TYPES file list now shows every types file.");
		b.Added("XML Editor EVENTS: double-click the SPAWNS or GROUPS map to teleport there, like on the MAP tab.");
		b.Gap();
		b.Section("1.9", "2026-11-18");
		b.Changed("{orange}Weather Manager rebuilt{/}: every weather phenomenon in one place, with tabs for LIVE, PRESETS, SCHEDULE, SERVER DEFAULTS, TIME and HELP. Old weather and time presets are not carried over.");
		b.Bullet("Three {orange}modes{/}: NATURAL (the map or cfgweather.xml decides), HOLD (the weather stays exactly as you set it) and DYNAMIC (random weather inside ranges you choose). The mode comes back after a restart.");
		b.Bullet("{orange}LIVE{/}: overcast, fog, rain, snowfall, wind speed and direction (with a compass), lightning, volumetric fog and the sandstorm on maps that have them. Each row shows the current value, the target and the time to the next change.");
		b.Bullet("New sliders with a live marker: drag, hold Shift for fine steps, use the mouse wheel or type the value. Open a row to set its own transition and hold, its rules and its DYNAMIC ranges.");
		b.Bullet("Changes now take effect the first time: rain and snow get the clouds they need, the wind limit and the allowed ranges are raised when needed, and the map's own weather script cannot undo a change before its time is up. You get a message for every adjustment.");
		b.Bullet("{orange}PRESETS{/}: built-in weather (clear, rain, thunderstorm, fog, snow, blizzard, sandstorm) and your own, saved from the current weather.");
		b.Bullet("{orange}SCHEDULE{/}: run presets at set times on the real server clock, every day or on chosen weekdays.");
		b.Bullet("{orange}SERVER DEFAULTS{/}: edit cfgweather.xml in game, with a backup, without touching its comments. Ranges can be copied to and from DYNAMIC mode.");
		b.Bullet("{orange}TIME{/}: a game clock, quick times of day, exact date and time, time presets and an experimental time speed.");
		b.Bullet("{orange}HELP{/}: ten topics explaining the modes, why a change may not show, and how restarts and cfgweather.xml affect the weather.");
		b.Added("New permissions {yellow}WeatherManager:ChangeMode, EditDynamic, Schedule, EditServerDefaults{/}. Groups that could already apply weather, save presets or edit dynamic weather get the matching ones automatically.");
		b.Gap();
		b.Section("1.8.2", "2026-11-18");
		b.Changed("{orange}Permissions Editor rebuilt{/}: a new layout with two tabs, GROUPS and HELP & GUIDE, and no more popup dialogs.");
		b.Bullet("The group list shows each group's rank, members and permission count. Your own group is marked, and groups you cannot change show a shield.");
		b.Bullet("Create a group by typing its name above the list and pressing {orange}+{/} or Enter. Change the rank with the {orange}-{/} and {orange}+{/} buttons (0 is the highest).");
		b.Bullet("{orange}Permissions{/} are grouped by tool, with the same icons as the admin toolbar. Groups start folded; click one to open it, or tick it to grant or remove all of it.");
		b.Bullet("Search, a GRANTED and NOT GRANTED filter, and GRANT SHOWN and REMOVE SHOWN buttons. Each permission has a readable name with its key underneath, and tags for {yellow}MENU ACCESS{/} and {red}SENSITIVE{/} ones.");
		b.Bullet("{orange}Members{/}: online status, copy Steam ID, and ADD PLAYERS to pick online players from a list inside the menu.");
		b.Bullet("{orange}Settings{/}: Force saved name, with an explanation, and deleting the group.");
		b.Bullet("Rank, permission and setting edits wait for {green}SAVE CHANGES{/}; DISCARD undoes them. Deleting a group or removing a member asks for a second click to confirm.");
		b.Bullet("Groups at or above your own rank open read-only and say why, and permissions you do not have yourself show a key and cannot be ticked.");
		b.Added("{orange}HELP & GUIDE{/} tab in the Permissions Editor: eight short topics on groups, ranks, permissions, members, super admins and troubleshooting.");
		b.Gap();
		b.Section("1.8.1", "2026-10-29");
		b.Fixed("Infected and animals could change size on their own after 1.8.");
		b.Removed("{orange}Set scale{/} for animals, infected and buildings. It now works on players and AI only. Scale saved in building sets is not affected.");
		b.Fixed("{orange}Context Action Menu{/}: long labels and hints were cut off. The menu now widens to fit its text, scales with the screen resolution and always stays on screen.");
		b.Fixed("This changelog window clipped its content at resolutions above 1080p.");
		b.Gap();
		b.Section("1.8", "2026-10-28");
		b.Added("{orange}Context Action Menu{/}: two new actions.");
		b.Bullet("{orange}Set scale{/}: type a size from 0.01 to 100 (1 is normal). Works on players, AI, animals, infected, building set objects and the map's own buildings, and lasts until the server restarts.");
		b.Bullet("{orange}Ragdoll{/}: knocks a player or AI down (the game's unconscious state) and gets them back up when switched off.");
		b.Added("New permissions {yellow}ContextMenu:SetScale, ContextMenu:Ragdoll{/}. Existing groups do not get them automatically, so grant them in the Permissions Editor.");
		b.Added("{orange}Object Builder{/}: a Scale field in the attributes window of a placed object. The scale is saved with the set and included by Export to code.");
		b.Added("{orange}Conform To Terrain{/} in the Object Builder toolbar: while you drag an object it tilts to the slope of the ground under it and keeps its heading.");
		b.Changed("{orange}Building sets are saved as JSON{/}, one SetName.json per set, so they can be read and edited in a text editor. Old .vpp sets are converted automatically when the server starts and the originals are moved to Backups/BuildingSets in the VPPAdminTools profile folder. Every save keeps the previous file as a .bak.");
		b.Fixed("Object Builder: positions and rotations lost their decimals. The position and YPR boxes showed only 6 digits and moved the object to that rounded value, so a saved set loaded slightly off. The boxes now show up to 4 decimals and only move the object when you type in them, and Export to code keeps 6 decimals.");
		b.Added("XML Editor TYPES: a highlighted {orange}FIND IN WORLD{/} button opens the map with its side panel and runs a live scan for the type. When nothing is found, the map says so.");
		b.Changed("XML Editor MAP: a type opens with only the Live layer shown. The other layers are one click away.");
		b.Fixed("XML Editor MAP: tiers were unavailable for areaflags.map files saved by other editors. The file is now read the way the server reads it, which also makes the tier and usage values on the map more accurate on every map.");
		b.LinkRow("areaflags.map issue on GitHub", "https://github.com/VanillaPlusPlus/VPP-Admin-Tools/issues/221");
		b.Fixed("XML Editor panels clipped into each other at resolutions above 1080p.");
		b.Removed("The outdated note in the XML Editor FILES tab saying that only types files could be edited.");
		b.Gap();
		b.Section("1.7", "2026-09-29");
		b.Added("{orange}XML Editor rebuilt{/}: edit the Central Economy files in game. Every save makes a backup first and only changes the lines you edited, so comments and formatting stay as they were.");
		b.Bullet("{orange}TYPES{/}: search and filters, an inspector with a 3D preview, bulk edits, and add, rename, duplicate, move or delete. A filter lists game items that are in no types file yet, ready to register.");
		b.Bullet("{orange}MAP{/}: see where a type can spawn (buildings, event wrecks, trees, infected) as a heat map or pins. Live scan shows what is on the server right now, and its teleport takes you to the exact spot of the item, upper floors included.");
		b.Bullet("{orange}MESSAGES{/}: edit the server messages (on connect, repeating, countdown to a shutdown, at a set time) with a preview.");
		b.Bullet("{orange}EVENTS{/}: edit dynamic events, their spawn positions on a map (click to add, or add at your position) and event groups. Warnings show what the server will do with each event.");
		b.Bullet("Event groups can be built in the {orange}Object Manager{/}: lay the objects out in the world, then send them back to the group.");
		b.Bullet("{orange}SPAWNABLES{/}: edit what spawns on and in items (attachments, cargo, presets) with the real odds, a 3D preview of a roll, and a test spawn in front of you.");
		b.Bullet("{orange}BACKUPS{/}, {orange}FILES{/} and {orange}CREATE{/}: compare, restore and pin backups, see the problems across all economy files, and create new custom economy files that are registered for you.");
		b.Added("New XML Editor permissions for each part: editing types, messages, events and spawnables, backups, the map, live scan and deleting live objects. Groups that already had the XML Editor get the matching ones automatically.");
		b.Added("{orange}WebHooks rebuilt{/}: every message is now a template you can change, and webhooks are no longer limited to Discord.");
		b.Bullet("A new WebHooks menu lists your webhooks with their delivery health ({green}OK{/}, {red}FAIL{/}, OFF, IDLE) and has three tabs: EVENTS, TEMPLATE and SETTINGS.");
		b.Bullet("{orange}EVENTS{/}: switch each event on or off: admin actions, kills, hits, player joined, left, left during logout, logout started or canceled, server status and server started. Filters: PvP only, skip AI, minimum distance, and which admin tools to include or leave out.");
		b.Bullet("{orange}TEMPLATE{/}: change the message of each event in game, with values such as the victim, killer, weapon, distance and positions. VALIDATE checks it and shows a preview, TEST SEND posts a real message, and RESET TO PRESET brings the original back.");
		b.Bullet("Ready-made presets for {orange}Discord{/} and {orange}Lolka{/} (embed or simple text), Slack, Microsoft Teams, Telegram, generic JSON and plain text.");
		b.Bullet("{orange}SETTINGS{/}: name, URL, preset, messages per minute, hiding Steam IDs or the server address, and your own values such as the bot name and avatar.");
		b.Bullet("Messages are queued and paced to each service's limits, and failed ones are tried again. The health bar shows delivered and failed messages and the last error.");
		b.Bullet("Existing webhooks are converted automatically and keep sending the same messages. The templates are also files on the server that you can edit in a text editor.");
		b.Added("New permissions {yellow}MenuWebHooks:EditTemplates, TestSend, ViewURL{/}. Groups that could edit webhooks get them automatically. Without ViewURL, webhook addresses are hidden.");
		b.Added("Item Manager: double right-click an item to copy its class name to the clipboard. Hold {orange}Ctrl{/} to add it to a list instead, one name per line.");
		b.Changed("The Stats HUD remembers its corner and direction between sessions, and starts vertical.");
		b.Fixed("The {orange}K{/} repair key, /refuel and the Repair + replace missing parts action now work on boats and motorbikes.");
		b.Fixed("Notifications could get stuck on screen when many arrived at once.");
		b.Fixed("The admin free camera clashed with the new motorbike camera of DayZ 1.30.");
		b.Fixed("A crash when quitting the game or stopping the server after using the free camera.");
		b.Fixed("{orange}Building sets{/} were no longer found on DayZ 1.30, which broke listing the files of a folder. They load again with Community Framework's fix, and the server also keeps a list of every set it saves (BuildingSetJournal.json in the building sets folder) so they keep loading either way.");
		b.Gap();
		b.Section("1.6", "2026-09-23");
		b.Added("{orange}Context Action Menu{/}: right-click players, items, weapons, vehicles and creatures to act on them directly.");
		b.Bullet("Look mode: with the admin tools on, hold {orange}RMB{/} on the object under your crosshair and click an action with {orange}LMB{/}. Release RMB to close. The mouse wheel or the arrow keys move through the rows, and Left goes back.");
		b.Bullet("Look mode is off by default. Press {orange}O{/} to turn it on or off. The choice is saved per client, and the key can be rebound in Controls under VPPAdminTools.");
		b.Bullet("While the look menu has the mouse, freecam movement and FOV zoom pause.");
		b.Bullet("Right-click a player in the Player Manager to open the same menu. With several players checked, the action applies to all of them.");
		b.Added("Player actions: heal, stop bleeding, spectate, in hands, copy Steam64 ID, clear inventory, kill, godmode, unlimited ammo, invisible, frozen, go to, bring to me, return to previous position, send message, kick and ban. They use the existing {yellow}PlayerManager{/} permissions.");
		b.Added("Weapon actions: jam and unjam, eject the chambered round, refill the magazine (it also chambers a round when the chamber is empty), and load a magazine or ammunition directly.");
		b.Added("Attachments and equipment: browse every slot of an item, weapon, vehicle or player, then spawn a compatible item into it, swap it or remove it. Weapons get separate Magazine and Ammunition pages.");
		b.Added("Item actions (repair to pristine, ruin, fill, empty), vehicle actions (repair, replace missing parts, refill all fluids), creature actions (heal, kill) and common actions (copy position, copy class name, delete).");
		b.Added("Dangerous actions such as {red}Delete{/}, {red}Kill{/}, {red}Ban{/} and {red}Ruin{/} need a second click. The row turns red and asks you to click again.");
		b.Added("New permissions: {yellow}ContextMenu:WeaponJam, WeaponEject, WeaponRefill, WeaponLoad, SpawnAttachment, ItemHealth, ItemQuantity, VehicleRefuel, CreatureHeal, CreatureKill{/}. Existing groups do not get them automatically, so grant them in the Permissions Editor.");
		b.Added("Modding API: other mods can add their own rows, submenus and permissions. The VPPContextMenuExample sample mod shows how.");
		b.Added("This changelog. It opens with the toolbar until you tick {muted}Don't show again{/}, and the next update brings it back. The {orange}changelog button{/} on the Stats HUD opens it any time.");
		b.Changed("{orange}Dynamic sidebar{/}: the toolbar grows by up to 3 rows for extra modules before it scrolls (2 at 1366x768, 3 at 1080p and taller). Thanks to DevDash-LM.");
		b.LinkRow("Dynamic sidebar pull request on GitHub", "https://github.com/VanillaPlusPlus/VPP-Admin-Tools/pull/212");
		b.Known("ESP Tools: showing and clearing combination-lock codes on base-building items is disabled until it is updated for DayZ 1.30.");
		b.Gap();
		b.LinkRow("Vanilla++ Discord", "https://discord.dayzvpp.com");
		b.LinkRow("VPP Admin Tools on GitHub", "https://github.com/VanillaPlusPlus/VPP-Admin-Tools");
	}
};
