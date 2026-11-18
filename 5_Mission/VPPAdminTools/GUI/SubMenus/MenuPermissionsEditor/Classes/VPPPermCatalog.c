/*
	Permissions Editor catalog: turns the flat permission list from the server into tool categories with readable
	labels. A permission without a colon is the menu-access permission of its tool (MenuPlayerManager, EspToolsMenu),
	except the hotkey permissions, which share the General category. Unknown prefixes (other mods) get a category of
	their own after the built-in ones.
*/
class VPPPermEntry : Managed
{
	string Key;
	string Label;
	string CategoryKey;
	bool MenuAccess;
	bool Sensitive;
	string SearchText;

	void VPPPermEntry(string key, string label, string categoryKey, bool menuAccess, bool sensitive)
	{
		Key = key;
		Label = label;
		CategoryKey = categoryKey;
		MenuAccess = menuAccess;
		Sensitive = sensitive;
	}
};

class VPPPermCategory : Managed
{
	string Key;
	string Title;
	string Desc;
	string IconName;
	string HudImage;
	int Order;
	ref array<ref VPPPermEntry> Entries;

	void VPPPermCategory(string key)
	{
		Key = key;
		Entries = new array<ref VPPPermEntry>;
	}
};

class VPPPermCatalog : Managed
{
	const static string CAT_GENERAL = "General";
	const static int ORDER_UNKNOWN = 1000;

	protected static ref array<string> s_CatKeys;
	protected static ref array<string> s_CatIds;
	protected static ref array<string> s_CatIcons;
	protected static ref array<string> s_HotkeyPerms;
	protected static ref array<string> s_Sensitive;

	protected ref array<ref VPPPermCategory> m_Categories;

	void VPPPermCatalog(array<string> perms)
	{
		EnsureTables();
		m_Categories = new array<ref VPPPermCategory>;
		if (!perms)
		{
			return;
		}

		foreach (string perm : perms)
		{
			if (perm == "")
			{
				continue;
			}

			string catKey = CategoryKeyOf(perm);
			VPPPermCategory cat = FindOrCreate(catKey);
			bool menuAccess = IsMenuAccess(perm);
			bool sensitive = IsSensitive(perm);
			string label = LabelOf(perm);
			VPPPermEntry entry = new VPPPermEntry(perm, label, catKey, menuAccess, sensitive);
			if (menuAccess)
			{
				cat.Entries.InsertAt(entry, 0);
			}
			else
			{
				cat.Entries.Insert(entry);
			}
		}

		SortCategories();
	}

	array<ref VPPPermCategory> GetCategories()
	{
		return m_Categories;
	}

	protected VPPPermCategory FindOrCreate(string catKey)
	{
		foreach (VPPPermCategory existing : m_Categories)
		{
			if (existing.Key == catKey)
			{
				return existing;
			}
		}

		VPPPermCategory cat = new VPPPermCategory(catKey);
		int known = s_CatKeys.Find(catKey);
		if (known > -1)
		{
			string catId = s_CatIds.Get(known);
			cat.Title = "#VSTR_PE_CAT_" + catId;
			cat.Desc = "#VSTR_PE_CAT_" + catId + "_DESC";
			cat.IconName = s_CatIcons.Get(known);
			cat.Order = known;
		}
		else
		{
			cat.Title = SplitWords(catKey);
			cat.Desc = "#VSTR_PE_CAT_OTHER_DESC";
			cat.IconName = "key_round";
			cat.Order = ORDER_UNKNOWN;
		}

		m_Categories.Insert(cat);
		return cat;
	}

	protected void SortCategories()
	{
		array<ref VPPPermCategory> sorted = new array<ref VPPPermCategory>;
		foreach (VPPPermCategory cat : m_Categories)
		{
			int insertAt = sorted.Count();
			for (int i = 0; i < sorted.Count(); i++)
			{
				VPPPermCategory other = sorted.Get(i);
				if (cat.Order < other.Order)
				{
					insertAt = i;
					break;
				}
			}

			sorted.InsertAt(cat, insertAt);
		}

		m_Categories = sorted;
	}

	protected static void EnsureTables()
	{
		if (s_CatKeys)
		{
			return;
		}

		s_CatKeys = {"PlayerManager", "ItemManager", "TeleportManager", "EspTools", "ObjectManager", "WeatherManager", "ServerManager", "BansManager", "SpectateTools", "CommandsConsole", "ContextMenu", "Chat", "General", "XMLEditor", "WebHooks", "PermissionsEditor"};
		s_CatIds = {"PLAYERS", "ITEMS", "TELEPORT", "ESP", "OBJECTS", "WEATHER", "SERVER", "BANS", "SPECTATE", "CONSOLE", "CONTEXT", "CHAT", "GENERAL", "XML", "WEBHOOKS", "PERMS"};
		s_CatIcons = {"users", "package", "map_pin", "eye", "hammer", "sun", "activity", "gavel", "eye", "list", "crosshair", "message_square", "zap", "file_code", "message_square", "key_round"};
		s_HotkeyPerms = {"DeleteObjectAtCrosshair", "TeleportToCrosshair", "FreeCamera", "RepairVehiclesAtCrosshair"};
		s_Sensitive = {"MenuPermissionsEditor", "PermissionsEditor:RemoveUser", "PermissionsEditor:AddUser", "PermissionsEditor:CreateUserGroup", "PermissionsEditor:DeleteUserGroup", "PermissionsEditor:ChangePermLevel"};
		s_Sensitive.InsertAll({"ServerManager:RestartServer", "ServerManager:LockServer", "ServerManager:KickAllPlayers", "PlayerManager:BanPlayer", "PlayerManager:KickPlayer", "PlayerManager:KillPlayers", "PlayerManager:ClearInventory", "PlayerManager:GiveGodmode", "PlayerManager:SetPlayerInvisible"});
		s_Sensitive.InsertAll({"BansManager:UnbanPlayer", "DeleteObjectAtCrosshair", "EspToolsMenu:DeleteObjects", "EspToolsMenu:RetriveCodeFromObj", "EspToolsMenu:RestPasscodeFence", "MenuObjectManager:DeleteSet", "TeleportManager:TeleportEntity"});
		s_Sensitive.InsertAll({"MenuXMLEditor:EditTypes", "MenuXMLEditor:AddRemoveTypes", "MenuXMLEditor:RestoreBackup", "MenuXMLEditor:DeleteBackup", "MenuXMLEditor:DeleteObjects", "MenuXMLEditor:EditMessages", "MenuXMLEditor:EditEvents", "MenuXMLEditor:EditSpawnables"});
		s_Sensitive.InsertAll({"MenuWebHooks:Edit", "MenuWebHooks:Delete", "MenuWebHooks:EditTemplates", "MenuWebHooks:ViewURL"});
	}

	static string HeadOf(string perm)
	{
		int colon = perm.IndexOf(":");
		if (colon < 0)
		{
			return perm;
		}

		return perm.Substring(0, colon);
	}

	static string CategoryKeyOf(string perm)
	{
		EnsureTables();
		string head = HeadOf(perm);
		if (s_HotkeyPerms.Find(head) > -1)
		{
			return CAT_GENERAL;
		}

		int len = head.Length();
		if (len > 4 && head.IndexOf("Menu") == 0)
		{
			string afterMenu = head.Substring(4, 1);
			if (IsUpper(afterMenu))
			{
				head = head.Substring(4, len - 4);
				len = head.Length();
			}
		}

		if (len > 4 && head != "ContextMenu")
		{
			string tail = head.Substring(len - 4, 4);
			if (tail == "Menu")
			{
				head = head.Substring(0, len - 4);
			}
		}

		return head;
	}

	static bool IsMenuAccess(string perm)
	{
		if (perm.IndexOf(":") > -1)
		{
			return false;
		}

		string catKey = CategoryKeyOf(perm);
		return catKey != CAT_GENERAL;
	}

	static bool IsSensitive(string perm)
	{
		EnsureTables();
		return s_Sensitive.Find(perm) > -1;
	}

	static string LabelOf(string perm)
	{
		if (IsMenuAccess(perm))
		{
			return "#VSTR_PE_MENU_ACCESS";
		}

		int colon = perm.IndexOf(":");
		string action = perm;
		if (colon > -1)
		{
			int len = perm.Length();
			action = perm.Substring(colon + 1, len - colon - 1);
		}

		return SplitWords(action);
	}

	static bool IsUpper(string ch)
	{
		string lower = ch;
		lower.ToLower();
		return lower != ch;
	}

	static bool IsLower(string ch)
	{
		string upper = ch;
		upper.ToUpper();
		return upper != ch;
	}

	//"TeleportPlayerTo" -> "Teleport Player To", "TPPlayers" -> "TP Players"
	static string SplitWords(string word)
	{
		string result = "";
		int len = word.Length();
		for (int i = 0; i < len; i++)
		{
			string ch = word.Substring(i, 1);
			if (i > 0 && IsUpper(ch))
			{
				string prev = word.Substring(i - 1, 1);
				bool nextLower = false;
				if (i + 1 < len)
				{
					string next = word.Substring(i + 1, 1);
					nextLower = IsLower(next);
				}

				bool prevLower = IsLower(prev);
				bool prevUpper = IsUpper(prev);
				if (prevLower || (prevUpper && nextLower))
				{
					result += " ";
				}
			}

			result += ch;
		}

		return result;
	}
};
