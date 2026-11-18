/*
	Permissions Editor: GROUPS tab (group list + the selected group's permissions, members and settings) and a
	HELP & GUIDE tab. Rank, permission and setting edits are kept locally until SAVE CHANGES; member changes are
	sent right away. What the local admin may change mirrors the server's rules (groups ranked below theirs, only
	permissions they hold), so locked controls are disabled instead of failing on the server.
*/
class MenuPermissionsEditor extends AdminHudSubMenu
{
	const static int TAB_GROUPS = 0;
	const static int TAB_HELP = 1;
	const static int SUB_PERMS = 0;
	const static int SUB_MEMBERS = 1;
	const static int SUB_SETTINGS = 2;
	const static int FILTER_ALL = 0;
	const static int FILTER_ON = 1;
	const static int FILTER_OFF = 2;
	const static int RANK_MAX = 999;
	const static float HEADER_H = 36.0;

	protected Widget m_HeaderTitle;
	protected Widget m_ScaleProbe;
	protected TextWidget m_TxtSubTitle;
	protected ButtonWidget m_BtnRefresh;
	protected ButtonWidget m_BtnTabGroups;
	protected ButtonWidget m_BtnTabHelp;
	protected Widget m_AccessChip;
	protected ImageWidget m_ImgAccess;
	protected TextWidget m_TxtAccess;
	protected Widget m_ViewGroups;
	protected Widget m_ViewHelp;

	protected TextWidget m_TxtGroupCount;
	protected EditBoxWidget m_NewGroupInput;
	protected ButtonWidget m_BtnCreateGroup;
	protected GridSpacerWidget m_SpacerGroups;

	protected Widget m_DetailEmpty;
	protected Widget m_DetailContent;
	protected TextWidget m_TxtGroupName;
	protected TextWidget m_TxtChipRank;
	protected TextWidget m_TxtChipMembers;
	protected TextWidget m_TxtChipPerms;
	protected Widget m_ChipYourGroup;
	protected ButtonWidget m_BtnRankMinus;
	protected ButtonWidget m_BtnRankPlus;
	protected TextWidget m_TxtRankValue;
	protected TextWidget m_TxtRankDelta;
	protected Widget m_InfoStrip;
	protected ImageWidget m_ImgInfoStrip;
	protected TextWidget m_TxtInfoStrip;
	protected ButtonWidget m_BtnSubPerms;
	protected ButtonWidget m_BtnSubMembers;
	protected ButtonWidget m_BtnSubSettings;
	protected TextWidget m_TxtSubPerms;
	protected TextWidget m_TxtSubMembers;
	protected Widget m_SubPerms;
	protected Widget m_SubMembers;
	protected Widget m_SubSettings;

	protected EditBoxWidget m_PermSearchInput;
	protected ButtonWidget m_BtnFilterAll;
	protected ButtonWidget m_BtnFilterOn;
	protected ButtonWidget m_BtnFilterOff;
	protected ButtonWidget m_BtnGrantShown;
	protected ButtonWidget m_BtnRevokeShown;
	protected ScrollWidget m_ScrollPerms;
	protected GridSpacerWidget m_SpacerPerms;
	protected TextWidget m_TxtPermsEmpty;

	protected TextWidget m_TxtMembersInfo;
	protected ButtonWidget m_BtnAddPlayers;
	protected GridSpacerWidget m_SpacerMembers;
	protected TextWidget m_TxtMembersEmpty;
	protected Widget m_PickerPanel;
	protected TextWidget m_TxtPickerTitle;
	protected ButtonWidget m_BtnPickerClose;
	protected EditBoxWidget m_PickerSearchInput;
	protected GridSpacerWidget m_SpacerPicker;
	protected TextWidget m_TxtPickerEmpty;
	protected TextWidget m_TxtPickerCount;
	protected ButtonWidget m_BtnPickerAdd;

	protected CheckBoxWidget m_ChkForceName;
	protected ButtonWidget m_BtnDeleteGroup;
	protected TextWidget m_TxtDeleteGroup;

	protected Widget m_SaveBar;
	protected TextWidget m_TxtSaveState;
	protected ButtonWidget m_BtnSave;
	protected ButtonWidget m_BtnDiscard;

	protected ref array<ref UserGroup> m_Groups;
	protected ref array<string> m_AllPerms;
	protected ref VPPPermCatalog m_Catalog;
	protected ref array<ref VPPPermGroupRow> m_GroupRows;
	protected ref array<ref VPPPermCategoryRow> m_CategoryRows;
	protected ref array<ref VPPPermRow> m_PermRows;
	protected ref array<ref VPPPermMemberRow> m_MemberRows;
	protected ref array<ref VPPPermPickRow> m_PickRows;
	protected ref VPPPermHelpView m_Help;
	protected ref map<string, bool> m_Collapsed;
	protected ref array<string> m_EditPerms;
	protected ref VPPPermTextFit m_TextFit;
	protected float m_DragH;
	protected int m_FocusGuard;

	protected int m_Tab;
	protected int m_SubTab;
	protected int m_Filter;
	protected string m_SelectedName;
	protected string m_PendingSelect;
	protected int m_EditLevel;
	protected bool m_EditForce;
	protected bool m_PermsDirty;
	protected bool m_LevelDirty;
	protected bool m_ForceDirty;
	protected string m_MyId;
	protected string m_MyGroupName;
	protected int m_MyLevel;
	protected bool m_IsSuper;
	protected int m_DeleteArmedAt;
	protected int m_PickBuiltCount;
	protected float m_SearchPoll;
	protected string m_LastPermQuery;
	protected string m_LastPickQuery;

	void MenuPermissionsEditor()
	{
		m_Groups = new array<ref UserGroup>;
		m_AllPerms = new array<string>;
		m_GroupRows = new array<ref VPPPermGroupRow>;
		m_CategoryRows = new array<ref VPPPermCategoryRow>;
		m_PermRows = new array<ref VPPPermRow>;
		m_MemberRows = new array<ref VPPPermMemberRow>;
		m_PickRows = new array<ref VPPPermPickRow>;
		m_Collapsed = new map<string, bool>;
		m_EditPerms = new array<string>;
		m_TextFit = new VPPPermTextFit();
		m_MyLevel = int.MAX;
		GetRPCManager().VAddRPC("RPC_PermissionMenu", "HandleUserGroups", this, SingleplayerExecutionType.Client);
		GetRPCManager().VAddRPC("RPC_PermissionMenu", "HandlePermissions", this, SingleplayerExecutionType.Client);
	}

	override void OnCreate(Widget RootW)
	{
		super.OnCreate(RootW);
		M_SUB_WIDGET = CreateWidgets(VPPATUIConstants.MenuPermissionsEditor);
		m_TitlePanel = M_SUB_WIDGET.FindAnyWidget("Header");
		m_closeButton = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnClose"));

		m_HeaderTitle = M_SUB_WIDGET.FindAnyWidget("HeaderTitle");
		m_ScaleProbe = M_SUB_WIDGET.FindAnyWidget("ScaleProbe");
		m_TxtSubTitle = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("SubTitle"));
		m_BtnRefresh = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnRefresh"));
		m_BtnTabGroups = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnTabGroups"));
		m_BtnTabHelp = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnTabHelp"));
		m_AccessChip = M_SUB_WIDGET.FindAnyWidget("AccessChip");
		m_ImgAccess = ImageWidget.Cast(M_SUB_WIDGET.FindAnyWidget("ImgAccess"));
		m_TxtAccess = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtAccess"));
		m_ViewGroups = M_SUB_WIDGET.FindAnyWidget("ViewGroups");
		m_ViewHelp = M_SUB_WIDGET.FindAnyWidget("ViewHelp");

		m_TxtGroupCount = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtGroupCount"));
		m_NewGroupInput = EditBoxWidget.Cast(M_SUB_WIDGET.FindAnyWidget("NewGroupInput"));
		m_BtnCreateGroup = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnCreateGroup"));
		m_SpacerGroups = GridSpacerWidget.Cast(M_SUB_WIDGET.FindAnyWidget("SpacerGroups"));

		m_DetailEmpty = M_SUB_WIDGET.FindAnyWidget("DetailEmpty");
		m_DetailContent = M_SUB_WIDGET.FindAnyWidget("DetailContent");
		m_TxtGroupName = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtGroupName"));
		m_TxtChipRank = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtChipRank"));
		m_TxtChipMembers = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtChipMembers"));
		m_TxtChipPerms = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtChipPerms"));
		m_ChipYourGroup = M_SUB_WIDGET.FindAnyWidget("ChipYourGroup");
		m_BtnRankMinus = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnRankMinus"));
		m_BtnRankPlus = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnRankPlus"));
		m_TxtRankValue = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtRankValue"));
		m_TxtRankDelta = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtRankDelta"));
		m_InfoStrip = M_SUB_WIDGET.FindAnyWidget("InfoStrip");
		m_ImgInfoStrip = ImageWidget.Cast(M_SUB_WIDGET.FindAnyWidget("ImgInfoStrip"));
		m_TxtInfoStrip = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtInfoStrip"));
		m_BtnSubPerms = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnSubPerms"));
		m_BtnSubMembers = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnSubMembers"));
		m_BtnSubSettings = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnSubSettings"));
		m_TxtSubPerms = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtSubPerms"));
		m_TxtSubMembers = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtSubMembers"));
		m_SubPerms = M_SUB_WIDGET.FindAnyWidget("SubPerms");
		m_SubMembers = M_SUB_WIDGET.FindAnyWidget("SubMembers");
		m_SubSettings = M_SUB_WIDGET.FindAnyWidget("SubSettings");

		m_PermSearchInput = EditBoxWidget.Cast(M_SUB_WIDGET.FindAnyWidget("PermSearchInput"));
		m_BtnFilterAll = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnFilterAll"));
		m_BtnFilterOn = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnFilterOn"));
		m_BtnFilterOff = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnFilterOff"));
		m_BtnGrantShown = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnGrantShown"));
		m_BtnRevokeShown = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnRevokeShown"));
		m_ScrollPerms = ScrollWidget.Cast(M_SUB_WIDGET.FindAnyWidget("ScrollPerms"));
		m_SpacerPerms = GridSpacerWidget.Cast(M_SUB_WIDGET.FindAnyWidget("SpacerPerms"));
		m_TxtPermsEmpty = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtPermsEmpty"));

		m_TxtMembersInfo = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtMembersInfo"));
		m_BtnAddPlayers = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnAddPlayers"));
		m_SpacerMembers = GridSpacerWidget.Cast(M_SUB_WIDGET.FindAnyWidget("SpacerMembers"));
		m_TxtMembersEmpty = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtMembersEmpty"));
		m_PickerPanel = M_SUB_WIDGET.FindAnyWidget("PickerPanel");
		m_TxtPickerTitle = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtPickerTitle"));
		m_BtnPickerClose = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnPickerClose"));
		m_PickerSearchInput = EditBoxWidget.Cast(M_SUB_WIDGET.FindAnyWidget("PickerSearchInput"));
		m_SpacerPicker = GridSpacerWidget.Cast(M_SUB_WIDGET.FindAnyWidget("SpacerPicker"));
		m_TxtPickerEmpty = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtPickerEmpty"));
		m_TxtPickerCount = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtPickerCount"));
		m_BtnPickerAdd = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnPickerAdd"));

		m_ChkForceName = CheckBoxWidget.Cast(M_SUB_WIDGET.FindAnyWidget("ChkForceName"));
		m_BtnDeleteGroup = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnDeleteGroup"));
		m_TxtDeleteGroup = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtDeleteGroup"));

		m_SaveBar = M_SUB_WIDGET.FindAnyWidget("SaveBar");
		m_TxtSaveState = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtSaveState"));
		m_BtnSave = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnSave"));
		m_BtnDiscard = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnDiscard"));

		SetRichText("TxtRailFooter", "#VSTR_PE_RAIL_TIP");
		SetRichText("TxtForceDesc", "#VSTR_PE_FORCE_DESC");
		SetRichText("TxtDangerDesc", "#VSTR_PE_DANGER_DESC");

		m_Help = new VPPPermHelpView(m_ViewHelp);
		M_SUB_WIDGET.SetHandler(this);
		m_TextFit.AddTree(m_HeaderTitle);
		Widget tabBar = M_SUB_WIDGET.FindAnyWidget("TabBar");
		m_TextFit.AddTree(tabBar);
		m_TextFit.AddTree(m_ViewGroups);
		Widget helpNav = M_SUB_WIDGET.FindAnyWidget("HelpNav");
		m_TextFit.AddTree(helpNav);

		SetTab(TAB_GROUPS);
		SetSubTab(SUB_PERMS);
		SetFilter(FILTER_ALL);
		RefreshHeader();
		RefreshDetail();
		RequestAll();
	}

	//the drag strip lives outside the scaled panel, so it follows the title bar's real height
	protected void SyncDragHeader()
	{
		if (!m_TitlePanel || !m_HeaderTitle)
			return;

		float titleW = 0;
		float titleH = 0;
		m_HeaderTitle.GetScreenSize(titleW, titleH);
		if (titleH <= 1 || Math.AbsFloat(titleH - m_DragH) < 0.5)
			return;

		m_DragH = titleH;
		m_TitlePanel.SetSize(0.72, titleH);
	}

	override void OnMenuShow()
	{
		super.OnMenuShow();
		m_FocusGuard = 10;
		ReleaseInputFocus();
	}

	//nothing in this menu takes the keyboard until the admin clicks an input
	protected void GuardInputFocus()
	{
		if (m_FocusGuard <= 0)
			return;

		m_FocusGuard--;
		ReleaseInputFocus();
	}

	protected void ReleaseInputFocus()
	{
		Widget focused = GetFocus();
		if (!focused)
			return;

		if (focused == m_NewGroupInput || focused == m_PermSearchInput || focused == m_PickerSearchInput)
			SetFocus(null);
	}

	void TrackText(Widget root)
	{
		if (m_TextFit)
			m_TextFit.AddTree(root);
	}

	protected void SetRichText(string widgetName, string key)
	{
		RichTextWidget richWidget = RichTextWidget.Cast(M_SUB_WIDGET.FindAnyWidget(widgetName));
		if (!richWidget)
			return;

		string richText = VPPChangelogMarkup.ToRichText(key);
		richWidget.SetText(richText);
	}

	override void OnUpdate(float timeslice)
	{
		super.OnUpdate(timeslice);
		if (!IsSubMenuVisible())
			return;

		if (VPPXEScale.Measure(m_HeaderTitle, HEADER_H, m_ScaleProbe) && m_Help)
			m_Help.ForceRemeasure();

		SyncDragHeader();
		m_TextFit.Tick(timeslice);
		GuardInputFocus();

		if (m_Help && m_Tab == TAB_HELP)
			m_Help.Update();

		int now = GetGame().GetTime();
		if (m_DeleteArmedAt != 0 && now - m_DeleteArmedAt >= VPPPermStyle.CONFIRM_MS)
			DisarmDelete();

		foreach (VPPPermMemberRow memberRow : m_MemberRows)
		{
			memberRow.Tick(now);
		}

		if (m_PickerPanel && m_PickerPanel.IsVisible() && OnlineCount() != m_PickBuiltCount)
			BuildPicker();

		m_SearchPoll += timeslice;
		if (m_SearchPoll >= 0.2)
		{
			m_SearchPoll = 0;
			PollSearches();
		}
	}

	//----------------------------------------------------------------- data requests

	protected void RequestAll()
	{
		GetRPCManager().VSendRPC("RPC_PermissionManager", "SendToClient", new Param1<int>(0), true);
	}

	protected void RequestGroups()
	{
		GetRPCManager().VSendRPC("RPC_PermissionManager", "SendToClient", new Param1<int>(1), true);
	}

	//----------------------------------------------------------------- rank rules (mirror of the server)

	protected UserGroup FindGroup(string groupName)
	{
		if (groupName == "")
			return null;

		foreach (UserGroup group : m_Groups)
		{
			if (group && group.GetGroupName() == groupName)
				return group;
		}

		return null;
	}

	protected UserGroup FindGroupOf(string steamId)
	{
		foreach (UserGroup group : m_Groups)
		{
			if (group && group.HasMember(steamId))
				return group;
		}

		return null;
	}

	protected void ResolveMe()
	{
		m_MyId = "";
		Man player = GetGame().GetPlayer();
		if (player && player.GetIdentity())
			m_MyId = player.GetIdentity().GetPlainId();

		m_MyGroupName = "";
		m_MyLevel = int.MAX;
		UserGroup mine = null;
		if (m_MyId != "")
			mine = FindGroupOf(m_MyId);

		if (mine)
		{
			m_MyGroupName = mine.GetGroupName();
			m_MyLevel = mine.GetPermissionLevel();
		}

		m_IsSuper = m_MyGroupName == "";
	}

	protected bool HasOwnPerm(string perm)
	{
		if (m_IsSuper)
			return true;

		UserGroup mine = FindGroup(m_MyGroupName);
		if (!mine || !mine.GetPermissions())
			return false;

		return mine.GetPermissions().Find(perm) > -1;
	}

	protected bool CanManage(UserGroup group)
	{
		if (!group)
			return false;

		if (m_IsSuper)
			return true;

		if (group.GetGroupName() == m_MyGroupName)
			return false;

		return m_MyLevel < group.GetPermissionLevel();
	}

	protected bool CanMovePlayer(string steamId)
	{
		if (m_IsSuper)
			return true;

		if (steamId == m_MyId)
			return false;

		UserGroup current = FindGroupOf(steamId);
		if (!current)
			return true;

		return CanManage(current);
	}

	protected int RankMin()
	{
		if (m_IsSuper)
			return 0;

		return m_MyLevel + 1;
	}

	//lower-case search text without the placeholder
	protected string ReadQuery(EditBoxWidget input, string placeholderKey)
	{
		if (!input)
			return "";

		string text = input.GetText();
		string placeholder = Widget.TranslateString(placeholderKey);
		if (text == placeholder)
			return "";

		text = text.Trim();
		text.ToLower();
		return text;
	}

	protected void PollSearches()
	{
		string permQuery = ReadQuery(m_PermSearchInput, "#VSTR_SEARCH");
		if (permQuery != m_LastPermQuery)
		{
			m_LastPermQuery = permQuery;
			ApplyPermFilter();
		}

		if (!m_PickerPanel || !m_PickerPanel.IsVisible())
			return;

		string pickQuery = ReadQuery(m_PickerSearchInput, "#VSTR_SEARCH");
		if (pickQuery != m_LastPickQuery)
		{
			m_LastPickQuery = pickQuery;
			ApplyPickFilter();
		}
	}

	//----------------------------------------------------------------- tabs

	protected void SetTab(int tab)
	{
		m_Tab = tab;
		m_FocusGuard = 10;
		if (m_ViewGroups)
			m_ViewGroups.Show(tab == TAB_GROUPS);

		if (m_ViewHelp)
			m_ViewHelp.Show(tab == TAB_HELP);

		StyleTab("TxtTabGroups", "ImgTabGroups", "IndTabGroups", tab == TAB_GROUPS);
		StyleTab("TxtTabHelp", "ImgTabHelp", "IndTabHelp", tab == TAB_HELP);
		if (tab == TAB_HELP && m_Help)
			m_Help.EnsureTopic();
	}

	protected void SetSubTab(int sub)
	{
		m_SubTab = sub;
		m_FocusGuard = 10;
		if (m_SubPerms)
			m_SubPerms.Show(sub == SUB_PERMS);

		if (m_SubMembers)
			m_SubMembers.Show(sub == SUB_MEMBERS);

		if (m_SubSettings)
			m_SubSettings.Show(sub == SUB_SETTINGS);

		StyleTab("TxtSubPerms", "ImgSubPerms", "IndSubPerms", sub == SUB_PERMS);
		StyleTab("TxtSubMembers", "ImgSubMembers", "IndSubMembers", sub == SUB_MEMBERS);
		StyleTab("TxtSubSettings", "ImgSubSettings", "IndSubSettings", sub == SUB_SETTINGS);
		if (sub != SUB_MEMBERS)
			ClosePicker();
	}

	protected void StyleTab(string textName, string iconName, string indicatorName, bool active)
	{
		TextWidget label = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget(textName));
		ImageWidget icon = ImageWidget.Cast(M_SUB_WIDGET.FindAnyWidget(iconName));
		Widget indicator = M_SUB_WIDGET.FindAnyWidget(indicatorName);
		int textColor = VPPPermStyle.TextSecondary();
		int iconColor = VPPPermStyle.TextSecondary();
		if (active)
		{
			textColor = VPPPermStyle.TextPrimary();
			iconColor = VPPPermStyle.AccentOrange();
		}

		if (label)
			label.SetColor(textColor);

		if (icon)
			icon.SetColor(iconColor);

		if (indicator)
			indicator.Show(active);
	}

	protected void SetFilter(int filter)
	{
		m_Filter = filter;
		StyleFilter("TxtFilterAll", filter == FILTER_ALL);
		StyleFilter("TxtFilterOn", filter == FILTER_ON);
		StyleFilter("TxtFilterOff", filter == FILTER_OFF);
		ApplyPermFilter();
	}

	protected void StyleFilter(string textName, bool active)
	{
		TextWidget label = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget(textName));
		if (!label)
			return;

		if (active)
			label.SetColor(VPPPermStyle.AccentOrange());
		else
			label.SetColor(VPPPermStyle.TextSecondary());
	}

	//----------------------------------------------------------------- header

	protected void RefreshHeader()
	{
		int adminCount = 0;
		foreach (UserGroup group : m_Groups)
		{
			if (group && group.GetMembers())
				adminCount += group.GetMembers().Count();
		}

		string groupsStr = m_Groups.Count().ToString();
		string adminsStr = adminCount.ToString();
		string subFmt = Widget.TranslateString("#VSTR_PE_SUBTITLE_COUNTS");
		if (m_TxtSubTitle)
			m_TxtSubTitle.SetText(string.Format(subFmt, groupsStr, adminsStr));

		if (m_TxtGroupCount)
			m_TxtGroupCount.SetText(groupsStr);

		if (!m_AccessChip)
			return;

		m_AccessChip.Show(m_Groups.Count() > 0 || m_IsSuper);
		if (m_IsSuper)
		{
			m_AccessChip.SetColor(VPPPermStyle.TintOrange());
			VPPPermStyle.SetIcon(m_ImgAccess, "crown");
			if (m_ImgAccess)
				m_ImgAccess.SetColor(VPPPermStyle.AccentOrange());

			if (m_TxtAccess)
			{
				m_TxtAccess.SetColor(VPPPermStyle.AccentOrange());
				m_TxtAccess.SetText("#VSTR_PE_ACCESS_SUPER");
			}

			return;
		}

		string levelStr = m_MyLevel.ToString();
		string accessFmt = Widget.TranslateString("#VSTR_PE_ACCESS_RANK");
		m_AccessChip.SetColor(VPPPermStyle.TintBlue());
		VPPPermStyle.SetIcon(m_ImgAccess, "shield_check");
		if (m_ImgAccess)
			m_ImgAccess.SetColor(VPPPermStyle.Blue());

		if (m_TxtAccess)
		{
			m_TxtAccess.SetColor(VPPPermStyle.Blue());
			m_TxtAccess.SetText(string.Format(accessFmt, levelStr, m_MyGroupName));
		}
	}

	//----------------------------------------------------------------- group list

	protected void RebuildGroupRows()
	{
		m_GroupRows.Clear();
		array<int> order = new array<int>;
		for (int i = 0; i < m_Groups.Count(); i++)
		{
			UserGroup group = m_Groups.Get(i);
			if (!group)
				continue;

			int level = group.GetPermissionLevel();
			int insertAt = order.Count();
			for (int j = 0; j < order.Count(); j++)
			{
				UserGroup other = m_Groups.Get(order.Get(j));
				if (level < other.GetPermissionLevel())
				{
					insertAt = j;
					break;
				}
			}

			order.InsertAt(i, insertAt);
		}

		foreach (int index : order)
		{
			UserGroup rowGroup = m_Groups.Get(index);
			string rowName = rowGroup.GetGroupName();
			int members = 0;
			if (rowGroup.GetMembers())
				members = rowGroup.GetMembers().Count();

			int perms = 0;
			if (rowGroup.GetPermissions())
				perms = rowGroup.GetPermissions().Count();

			bool locked = !CanManage(rowGroup);
			bool mine = rowName == m_MyGroupName;
			int rowLevel = rowGroup.GetPermissionLevel();
			VPPPermGroupRow row = new VPPPermGroupRow(this, m_SpacerGroups, rowName, rowLevel, members, perms, locked, mine);
			row.SetSelected(rowName == m_SelectedName);
			m_GroupRows.Insert(row);
		}

		if (m_SpacerGroups)
			m_SpacerGroups.Update();
	}

	void OnGroupRowClicked(string groupName)
	{
		if (groupName == m_SelectedName)
			return;

		if (IsDirty())
		{
			GetVPPUIManager().DisplayNotification("#VSTR_PE_UNSAVED_BLOCK");
			return;
		}

		SelectGroup(groupName);
	}

	protected void SelectGroup(string groupName)
	{
		m_SelectedName = groupName;
		DisarmDelete();
		ClosePicker();
		foreach (VPPPermGroupRow row : m_GroupRows)
		{
			row.SetSelected(row.GetGroupName() == groupName);
		}

		LoadEditState();
		RefreshDetail();
	}

	//----------------------------------------------------------------- edit state

	protected void LoadEditState()
	{
		m_EditPerms.Clear();
		m_EditLevel = 0;
		m_EditForce = false;
		m_PermsDirty = false;
		m_LevelDirty = false;
		m_ForceDirty = false;
		UserGroup group = FindGroup(m_SelectedName);
		if (!group)
			return;

		if (group.GetPermissions())
			m_EditPerms.Copy(group.GetPermissions());

		m_EditLevel = group.GetPermissionLevel();
		m_EditForce = group.IsForceSavedName();
	}

	protected bool IsDirty()
	{
		return m_PermsDirty || m_LevelDirty || m_ForceDirty;
	}

	protected int CountPermChanges()
	{
		UserGroup group = FindGroup(m_SelectedName);
		if (!group)
			return 0;

		array<string> stored = group.GetPermissions();
		int changes = 0;
		foreach (string perm : m_EditPerms)
		{
			if (!stored || stored.Find(perm) < 0)
				changes++;
		}

		if (stored)
		{
			foreach (string storedPerm : stored)
			{
				if (m_EditPerms.Find(storedPerm) < 0)
					changes++;
			}
		}

		return changes;
	}

	protected void RecomputeDirty()
	{
		UserGroup group = FindGroup(m_SelectedName);
		if (!group)
		{
			m_PermsDirty = false;
			m_LevelDirty = false;
			m_ForceDirty = false;
			return;
		}

		m_PermsDirty = CountPermChanges() > 0;
		m_LevelDirty = m_EditLevel != group.GetPermissionLevel();
		m_ForceDirty = m_EditForce != group.IsForceSavedName();
	}

	//----------------------------------------------------------------- detail pane

	protected void RefreshDetail()
	{
		UserGroup group = FindGroup(m_SelectedName);
		if (m_DetailEmpty)
			m_DetailEmpty.Show(group == null);

		if (m_DetailContent)
			m_DetailContent.Show(group != null);

		if (!group)
		{
			if (m_SaveBar)
				m_SaveBar.Show(false);

			ApplyPermStates();
			return;
		}

		bool manage = CanManage(group);
		if (m_TxtGroupName)
			m_TxtGroupName.SetText(group.GetGroupName());

		if (m_ChipYourGroup)
			m_ChipYourGroup.Show(group.GetGroupName() == m_MyGroupName);

		int memberCount = 0;
		if (group.GetMembers())
			memberCount = group.GetMembers().Count();

		string memberStr = memberCount.ToString();
		string membersFmt = Widget.TranslateString("#VSTR_PE_CHIP_MEMBERS");
		if (m_TxtChipMembers)
			m_TxtChipMembers.SetText(string.Format(membersFmt, memberStr));

		string membersTabFmt = Widget.TranslateString("#VSTR_PE_SUB_MEMBERS_COUNT");
		if (m_TxtSubMembers)
			m_TxtSubMembers.SetText(string.Format(membersTabFmt, memberStr));

		RefreshInfoStrip(group, manage);
		RefreshRank(group, manage);
		RefreshPermCounts();
		ApplyPermStates();
		ApplyPermFilter();
		RebuildMembers(group, manage);

		if (m_ChkForceName)
		{
			m_ChkForceName.SetChecked(m_EditForce);
			m_ChkForceName.Enable(manage);
		}

		if (m_BtnDeleteGroup)
			m_BtnDeleteGroup.Enable(manage && HasOwnPerm("PermissionsEditor:DeleteUserGroup"));

		RefreshSaveBar();
	}

	protected void RefreshInfoStrip(UserGroup group, bool manage)
	{
		if (!m_InfoStrip)
			return;

		if (manage)
		{
			m_InfoStrip.SetColor(VPPPermStyle.TintBlue());
			VPPPermStyle.SetIcon(m_ImgInfoStrip, "info");
			if (m_ImgInfoStrip)
				m_ImgInfoStrip.SetColor(VPPPermStyle.Blue());

			if (m_TxtInfoStrip)
				m_TxtInfoStrip.SetText("#VSTR_PE_INFO_EDIT");

			return;
		}

		m_InfoStrip.SetColor(VPPPermStyle.TintOrange());
		VPPPermStyle.SetIcon(m_ImgInfoStrip, "shield");
		if (m_ImgInfoStrip)
			m_ImgInfoStrip.SetColor(VPPPermStyle.AccentOrange());

		if (!m_TxtInfoStrip)
			return;

		if (group.GetGroupName() == m_MyGroupName)
			m_TxtInfoStrip.SetText("#VSTR_PE_INFO_OWN");
		else
			m_TxtInfoStrip.SetText("#VSTR_PE_INFO_LOCKED");
	}

	protected void RefreshRank(UserGroup group, bool manage)
	{
		string levelStr = m_EditLevel.ToString();
		string storedStr = group.GetPermissionLevel().ToString();
		string rankFmt = Widget.TranslateString("#VSTR_PE_CHIP_RANK");
		if (m_TxtChipRank)
			m_TxtChipRank.SetText(string.Format(rankFmt, storedStr));

		if (m_TxtRankValue)
		{
			m_TxtRankValue.SetText(levelStr);
			if (m_LevelDirty)
				m_TxtRankValue.SetColor(VPPPermStyle.AccentOrange());
			else
				m_TxtRankValue.SetColor(VPPPermStyle.TextPrimary());
		}

		if (m_TxtRankDelta)
		{
			string wasFmt = Widget.TranslateString("#VSTR_PE_RANK_WAS");
			if (m_LevelDirty)
				m_TxtRankDelta.SetText(string.Format(wasFmt, storedStr));
			else
				m_TxtRankDelta.SetText("");
		}

		bool canRank = manage && HasOwnPerm("PermissionsEditor:ChangePermLevel");
		if (m_BtnRankMinus)
			m_BtnRankMinus.Enable(canRank && m_EditLevel > RankMin());

		if (m_BtnRankPlus)
			m_BtnRankPlus.Enable(canRank && m_EditLevel < RANK_MAX);
	}

	protected void RefreshPermCounts()
	{
		int granted = 0;
		foreach (VPPPermRow row : m_PermRows)
		{
			if (m_EditPerms.Find(row.GetKey()) > -1)
				granted++;
		}

		string grantedStr = granted.ToString();
		string totalStr = m_PermRows.Count().ToString();
		string tabFmt = Widget.TranslateString("#VSTR_PE_SUB_PERMS_COUNT");
		string chipFmt = Widget.TranslateString("#VSTR_PE_CHIP_PERMS");
		if (m_TxtSubPerms)
			m_TxtSubPerms.SetText(string.Format(tabFmt, grantedStr, totalStr));

		if (m_TxtChipPerms)
			m_TxtChipPerms.SetText(string.Format(chipFmt, grantedStr));
	}

	protected void RefreshSaveBar()
	{
		if (!m_SaveBar)
			return;

		UserGroup group = FindGroup(m_SelectedName);
		bool show = group != null && IsDirty() && CanManage(group);
		m_SaveBar.Show(show);
		if (!show || !m_TxtSaveState)
			return;

		string parts = "";
		if (m_LevelDirty)
			parts = Widget.TranslateString("#VSTR_PE_CHANGE_RANK");

		if (m_PermsDirty)
		{
			int permChanges = CountPermChanges();
			string permChangesStr = permChanges.ToString();
			string permFmt = Widget.TranslateString("#VSTR_PE_CHANGE_PERMS");
			string permPart = string.Format(permFmt, permChangesStr);
			if (parts != "")
				parts += ", ";

			parts += permPart;
		}

		if (m_ForceDirty)
		{
			if (parts != "")
				parts += ", ";

			parts += Widget.TranslateString("#VSTR_PE_CHANGE_SETTINGS");
		}

		string stateFmt = Widget.TranslateString("#VSTR_PE_UNSAVED");
		m_TxtSaveState.SetText(string.Format(stateFmt, parts));
	}

	protected void OnEditChanged()
	{
		RecomputeDirty();
		UserGroup group = FindGroup(m_SelectedName);
		if (group)
		{
			bool manage = CanManage(group);
			RefreshRank(group, manage);
		}

		RefreshPermCounts();
		RefreshSaveBar();
	}

	//----------------------------------------------------------------- permissions list

	protected void BuildPermRows()
	{
		m_PermRows.Clear();
		m_CategoryRows.Clear();
		m_Catalog = new VPPPermCatalog(m_AllPerms);
		array<ref VPPPermCategory> categories = m_Catalog.GetCategories();
		string query = ReadQuery(m_PermSearchInput, "#VSTR_SEARCH");
		VPPAdminHud hud = GetToolbarMenu();
		foreach (VPPPermCategory cat : categories)
		{
			if (hud)
				cat.HudImage = HudImageOf(hud, cat);

			VPPPermCategoryRow catRow = new VPPPermCategoryRow(this, m_SpacerPerms, cat);
			bool collapsed = IsCategoryCollapsed(cat.Key, query);
			catRow.SetCollapsed(collapsed);
			m_CategoryRows.Insert(catRow);
			string titleLower = catRow.GetTitleLower();
			foreach (VPPPermEntry entry : cat.Entries)
			{
				VPPPermRow permRow = new VPPPermRow(this, m_SpacerPerms, entry, titleLower);
				m_PermRows.Insert(permRow);
			}
		}

		if (m_SpacerPerms)
			m_SpacerPerms.Update();
	}

	protected bool IsPermEditable(string perm)
	{
		UserGroup group = FindGroup(m_SelectedName);
		if (!group || !CanManage(group))
			return false;

		if (m_EditPerms.Find(perm) > -1)
			return true;

		return HasOwnPerm(perm);
	}

	protected void ApplyPermStates()
	{
		foreach (VPPPermRow row : m_PermRows)
		{
			string key = row.GetKey();
			bool granted = m_EditPerms.Find(key) > -1;
			bool editable = IsPermEditable(key);
			bool notYours = !HasOwnPerm(key);
			row.SetState(granted, editable, notYours);
		}

		RefreshCategoryCounts();
	}

	protected void RefreshCategoryCounts()
	{
		UserGroup group = FindGroup(m_SelectedName);
		bool manage = group != null && CanManage(group);
		foreach (VPPPermCategoryRow catRow : m_CategoryRows)
		{
			string catKey = catRow.GetCategoryKey();
			int total = 0;
			int granted = 0;
			foreach (VPPPermRow row : m_PermRows)
			{
				if (row.GetCategoryKey() != catKey)
					continue;

				total++;
				if (m_EditPerms.Find(row.GetKey()) > -1)
					granted++;
			}

			catRow.SetCounts(granted, total, manage);
		}
	}

	protected bool PassesStateFilter(string perm)
	{
		if (m_Filter == FILTER_ALL)
			return true;

		bool granted = m_EditPerms.Find(perm) > -1;
		if (m_Filter == FILTER_ON)
			return granted;

		return !granted;
	}

	protected void ApplyPermFilter()
	{
		string query = ReadQuery(m_PermSearchInput, "#VSTR_SEARCH");
		int shownTotal = 0;
		foreach (VPPPermCategoryRow catRow : m_CategoryRows)
		{
			string catKey = catRow.GetCategoryKey();
			bool collapsed = IsCategoryCollapsed(catKey, query);
			catRow.SetCollapsed(collapsed);
			int matches = 0;
			foreach (VPPPermRow row : m_PermRows)
			{
				if (row.GetCategoryKey() != catKey)
					continue;

				bool match = row.Matches(query) && PassesStateFilter(row.GetKey());
				row.Show(match && !collapsed);
				if (match)
					matches++;
			}

			catRow.Show(matches > 0);
			shownTotal += matches;
		}

		if (m_TxtPermsEmpty)
			m_TxtPermsEmpty.Show(m_PermRows.Count() > 0 && shownTotal == 0);

		if (m_SpacerPerms)
			m_SpacerPerms.Update();

		if (m_ScrollPerms)
			m_ScrollPerms.Update();
	}

	void OnPermToggled(VPPPermRow row)
	{
		string key = row.GetKey();
		bool granted = row.IsChecked();
		int index = m_EditPerms.Find(key);
		if (granted && index < 0)
			m_EditPerms.Insert(key);
		else if (!granted && index > -1)
			m_EditPerms.Remove(index);

		RefreshCategoryCounts();
		OnEditChanged();
	}

	void OnCategoryToggled(string catKey, bool grant)
	{
		SetPermsWhere(catKey, false, grant);
	}

	void OnCategoryCollapseToggled(string catKey)
	{
		string query = ReadQuery(m_PermSearchInput, "#VSTR_SEARCH");
		bool collapsed = IsCategoryCollapsed(catKey, query);
		collapsed = !collapsed;
		m_Collapsed.Set(catKey, collapsed);
		ApplyPermFilter();
	}

	//categories start folded; while searching, the ones the user never folded or opened show their matches
	protected bool IsCategoryCollapsed(string catKey, string query)
	{
		if (m_Collapsed.Contains(catKey))
			return m_Collapsed.Get(catKey);

		return query == "";
	}

	protected string HudImageOf(VPPAdminHud hud, VPPPermCategory cat)
	{
		foreach (VPPPermEntry entry : cat.Entries)
		{
			if (!entry.MenuAccess)
				continue;

			string image = hud.GetButtonImage(entry.Key);
			if (image != "")
				return image;
		}

		return "";
	}

	//catKey "" with onlyShown: every row the search and filter currently show (collapsed categories included)
	protected void SetPermsWhere(string catKey, bool onlyShown, bool grant)
	{
		string query = ReadQuery(m_PermSearchInput, "#VSTR_SEARCH");
		foreach (VPPPermRow row : m_PermRows)
		{
			string key = row.GetKey();
			if (catKey != "" && row.GetCategoryKey() != catKey)
				continue;

			if (onlyShown && (!row.Matches(query) || !PassesStateFilter(key)))
				continue;

			if (!IsPermEditable(key))
				continue;

			int index = m_EditPerms.Find(key);
			if (grant && index < 0 && HasOwnPerm(key))
				m_EditPerms.Insert(key);
			else if (!grant && index > -1)
				m_EditPerms.Remove(index);
		}

		ApplyPermStates();
		OnEditChanged();
	}

	//----------------------------------------------------------------- members

	protected void RebuildMembers(UserGroup group, bool manage)
	{
		m_MemberRows.Clear();
		array<string> onlineIds = new array<string>;
		if (PlayerListManager.PLAYERS_CLIENT)
		{
			foreach (string onlineUid, VPPUser onlineUser : PlayerListManager.PLAYERS_CLIENT)
			{
				if (onlineUser)
					onlineIds.Insert(onlineUser.GetUserId());
			}
		}

		int count = 0;
		array<ref VPPUser> members = group.GetMembers();
		if (members)
		{
			foreach (VPPUser member : members)
			{
				string memberId = member.GetUserId();
				string memberName = member.GetUserName();
				bool online = onlineIds.Find(memberId) > -1;
				bool isMe = memberId == m_MyId;
				VPPPermMemberRow row = new VPPPermMemberRow(this, m_SpacerMembers, memberName, memberId, online, isMe, manage);
				m_MemberRows.Insert(row);
				count++;
			}
		}

		string countStr = count.ToString();
		string infoFmt = Widget.TranslateString("#VSTR_PE_MEMBERS_INFO");
		if (m_TxtMembersInfo)
			m_TxtMembersInfo.SetText(string.Format(infoFmt, countStr));

		if (m_TxtMembersEmpty)
			m_TxtMembersEmpty.Show(count == 0);

		if (m_BtnAddPlayers)
			m_BtnAddPlayers.Enable(manage && HasOwnPerm("PermissionsEditor:AddUser"));

		if (m_SpacerMembers)
			m_SpacerMembers.Update();
	}

	void OnCopyMemberId(string steamId)
	{
		GetGame().CopyToClipboard(steamId);
		GetVPPUIManager().DisplayNotification("#VSTR_PE_ID_COPIED");
	}

	void OnRemoveMember(string steamId, string memberName)
	{
		GetRPCManager().VSendRPC("RPC_PermissionManager", "RemoteRemoveUserFromGroup", new Param1<string>(steamId), true);
		string removingFmt = Widget.TranslateString("#VSTR_PE_REMOVING");
		GetVPPUIManager().DisplayNotification(string.Format(removingFmt, memberName));
		RequestGroups();
	}

	//----------------------------------------------------------------- player picker

	protected void OpenPicker()
	{
		UserGroup group = FindGroup(m_SelectedName);
		if (!group || !CanManage(group) || !m_PickerPanel)
			return;

		GetPlayerListManager().RequestForceSync();
		string titleFmt = Widget.TranslateString("#VSTR_PE_PICKER_TITLE");
		if (m_TxtPickerTitle)
			m_TxtPickerTitle.SetText(string.Format(titleFmt, m_SelectedName));

		m_PickerPanel.Show(true);
		BuildPicker();
	}

	protected void ClosePicker()
	{
		if (m_PickerPanel)
			m_PickerPanel.Show(false);

		m_PickRows.Clear();
		m_PickBuiltCount = -1;
	}

	protected void BuildPicker()
	{
		array<string> keepPicked = new array<string>;
		foreach (VPPPermPickRow oldRow : m_PickRows)
		{
			if (oldRow.IsPicked())
				keepPicked.Insert(oldRow.GetId());
		}

		m_PickRows.Clear();
		UserGroup group = FindGroup(m_SelectedName);
		m_PickBuiltCount = OnlineCount();
		if (group && PlayerListManager.PLAYERS_CLIENT)
		{
			foreach (string uid, VPPUser user : PlayerListManager.PLAYERS_CLIENT)
			{
				if (!user)
					continue;

				string steamId = user.GetUserId();
				if (steamId == "" || group.HasMember(steamId))
					continue;

				string playerName = user.GetUserName();
				bool blocked = !CanMovePlayer(steamId);
				string groupText = PickerGroupText(steamId, blocked);
				VPPPermPickRow row = new VPPPermPickRow(this, m_SpacerPicker, playerName, steamId, groupText, blocked);
				if (keepPicked.Find(steamId) > -1)
					row.SetPicked(true);

				m_PickRows.Insert(row);
			}
		}

		if (m_TxtPickerEmpty)
			m_TxtPickerEmpty.Show(m_PickRows.Count() == 0);

		ApplyPickFilter();
		OnPickToggled();
	}

	protected int OnlineCount()
	{
		if (!PlayerListManager.PLAYERS_CLIENT)
			return 0;

		return PlayerListManager.PLAYERS_CLIENT.Count();
	}

	protected string PickerGroupText(string steamId, bool blocked)
	{
		if (steamId == m_MyId)
			return Widget.TranslateString("#VSTR_PE_PICK_YOU");

		UserGroup current = FindGroupOf(steamId);
		if (!current)
			return Widget.TranslateString("#VSTR_PE_PICK_NO_GROUP");

		string currentName = current.GetGroupName();
		string fmt = Widget.TranslateString("#VSTR_PE_PICK_IN_GROUP");
		if (blocked)
			fmt = Widget.TranslateString("#VSTR_PE_PICK_LOCKED");

		return string.Format(fmt, currentName);
	}

	protected void ApplyPickFilter()
	{
		string query = ReadQuery(m_PickerSearchInput, "#VSTR_SEARCH");
		foreach (VPPPermPickRow row : m_PickRows)
		{
			row.ApplyQuery(query);
		}

		if (m_SpacerPicker)
			m_SpacerPicker.Update();
	}

	void OnPickToggled()
	{
		int picked = 0;
		foreach (VPPPermPickRow row : m_PickRows)
		{
			if (row.IsPicked())
				picked++;
		}

		string pickedStr = picked.ToString();
		string countFmt = Widget.TranslateString("#VSTR_PE_PICK_COUNT");
		if (m_TxtPickerCount)
			m_TxtPickerCount.SetText(string.Format(countFmt, pickedStr));

		if (m_BtnPickerAdd)
			m_BtnPickerAdd.Enable(picked > 0);
	}

	protected void AddPickedPlayers()
	{
		UserGroup group = FindGroup(m_SelectedName);
		if (!group)
			return;

		map<string, string> players = new map<string, string>;
		foreach (VPPPermPickRow row : m_PickRows)
		{
			if (!row.IsPicked())
				continue;

			string pickedId = row.GetId();
			string pickedName = row.GetName();
			players.Insert(pickedId, pickedName);
		}

		if (players.Count() == 0)
			return;

		string groupName = group.GetGroupName();
		string countStr = players.Count().ToString();
		GetRPCManager().VSendRPC("RPC_PermissionManager", "RemoteAddUsersToGroup", new Param2<ref map<string, string>, string>(players, groupName), true);
		string addingFmt = Widget.TranslateString("#VSTR_PE_ADDING");
		GetVPPUIManager().DisplayNotification(string.Format(addingFmt, countStr, groupName));
		ClosePicker();
		RequestGroups();
	}

	//compatibility: Player Manager's "add selected players to group" mode
	void AddMembersToSelectedGroup(array<ref VPPPlayerEntry> selectedPlayers)
	{
		UserGroup group = FindGroup(m_SelectedName);
		if (!group || !selectedPlayers || selectedPlayers.Count() == 0)
		{
			GetVPPUIManager().DisplayNotification("#VSTR_NOTIFY_ERR_ADD_PLAYERSPERMS");
			return;
		}

		map<string, string> players = new map<string, string>;
		foreach (VPPPlayerEntry entry : selectedPlayers)
		{
			string entryId = entry.GetID();
			string entryName = entry.GetPlayerName();
			players.Insert(entryId, entryName);
		}

		string groupName = group.GetGroupName();
		GetRPCManager().VSendRPC("RPC_PermissionManager", "RemoteAddUsersToGroup", new Param2<ref map<string, string>, string>(players, groupName), true);
		RequestGroups();
	}

	//----------------------------------------------------------------- group actions

	protected void CreateGroup()
	{
		if (!m_NewGroupInput)
			return;

		string groupName = m_NewGroupInput.GetText();
		string groupHint = Widget.TranslateString("#VSTR_PE_NEW_GROUP_HINT");
		if (groupName == groupHint)
			groupName = "";

		groupName = groupName.Trim();
		if (groupName.Length() < 2)
		{
			GetVPPUIManager().DisplayNotification("#VSTR_PE_NAME_SHORT");
			return;
		}

		if (FindGroup(groupName))
		{
			string takenFmt = Widget.TranslateString("#VSTR_PE_NAME_TAKEN");
			GetVPPUIManager().DisplayNotification(string.Format(takenFmt, groupName));
			return;
		}

		GetRPCManager().VSendRPC("RPC_PermissionManager", "RemoteCreateUserGroup", new Param1<string>(groupName), true);
		string creatingFmt = Widget.TranslateString("#VSTR_PE_CREATING");
		GetVPPUIManager().DisplayNotification(string.Format(creatingFmt, groupName));
		m_NewGroupInput.SetText("");
		SetFocus(null);
		if (!IsDirty())
			m_PendingSelect = groupName;

		RequestGroups();
	}

	protected void StepRank(int delta)
	{
		UserGroup group = FindGroup(m_SelectedName);
		if (!group || !CanManage(group))
			return;

		int next = m_EditLevel + delta;
		if (next < RankMin() || next > RANK_MAX)
			return;

		m_EditLevel = next;
		OnEditChanged();
	}

	protected void PressDelete()
	{
		UserGroup group = FindGroup(m_SelectedName);
		if (!group || !CanManage(group))
			return;

		int now = GetGame().GetTime();
		if (m_DeleteArmedAt == 0 || now - m_DeleteArmedAt >= VPPPermStyle.CONFIRM_MS)
		{
			m_DeleteArmedAt = now;
			if (m_TxtDeleteGroup)
				m_TxtDeleteGroup.SetText("#VSTR_PE_CONFIRM_CLICK");

			return;
		}

		DisarmDelete();
		string groupName = group.GetGroupName();
		GetRPCManager().VSendRPC("RPC_PermissionManager", "RemoteDeleteUserGroup", new Param1<string>(groupName), true);
		string deletingFmt = Widget.TranslateString("#VSTR_PE_DELETING");
		GetVPPUIManager().DisplayNotification(string.Format(deletingFmt, groupName));
		m_SelectedName = "";
		LoadEditState();
		RefreshDetail();
		RequestGroups();
	}

	protected void DisarmDelete()
	{
		m_DeleteArmedAt = 0;
		if (m_TxtDeleteGroup)
			m_TxtDeleteGroup.SetText("#VSTR_PE_DELETE_GROUP");
	}

	protected void SaveChanges()
	{
		UserGroup group = FindGroup(m_SelectedName);
		if (!group || !CanManage(group) || !IsDirty())
			return;

		string groupName = group.GetGroupName();
		if (m_PermsDirty)
		{
			array<string> permsCopy = new array<string>;
			permsCopy.Copy(m_EditPerms);
			GetRPCManager().VSendRPC("RPC_PermissionManager", "RemoteUpdateGroupPerms", new Param2<ref array<string>, string>(permsCopy, groupName), true);
		}

		if (m_ForceDirty)
		{
			bool force = m_EditForce;
			GetRPCManager().VSendRPC("RPC_PermissionManager", "UpdateUserGroupSettings", new Param2<bool, string>(force, groupName), true);
		}

		if (m_LevelDirty)
		{
			int level = m_EditLevel;
			GetRPCManager().VSendRPC("RPC_PermissionManager", "UpdateUserGroupPermLvl", new Param2<int, string>(level, groupName), true);
		}

		string savingFmt = Widget.TranslateString("#VSTR_PE_SAVING");
		GetVPPUIManager().DisplayNotification(string.Format(savingFmt, groupName));
		RequestGroups();
	}

	protected void DiscardChanges()
	{
		LoadEditState();
		RefreshDetail();
	}

	//----------------------------------------------------------------- input

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (m_Help && m_Help.HandleClick(w))
			return true;

		if (w == m_BtnTabGroups)
		{
			SetTab(TAB_GROUPS);
			return true;
		}

		if (w == m_BtnTabHelp)
		{
			SetTab(TAB_HELP);
			return true;
		}

		if (w == m_BtnRefresh)
		{
			RequestAll();
			return true;
		}

		if (w == m_BtnCreateGroup)
		{
			CreateGroup();
			return true;
		}

		if (w == m_BtnSubPerms)
		{
			SetSubTab(SUB_PERMS);
			return true;
		}

		if (w == m_BtnSubMembers)
		{
			SetSubTab(SUB_MEMBERS);
			return true;
		}

		if (w == m_BtnSubSettings)
		{
			SetSubTab(SUB_SETTINGS);
			return true;
		}

		if (w == m_BtnRankMinus)
		{
			StepRank(-1);
			return true;
		}

		if (w == m_BtnRankPlus)
		{
			StepRank(1);
			return true;
		}

		if (w == m_BtnFilterAll)
		{
			SetFilter(FILTER_ALL);
			return true;
		}

		if (w == m_BtnFilterOn)
		{
			SetFilter(FILTER_ON);
			return true;
		}

		if (w == m_BtnFilterOff)
		{
			SetFilter(FILTER_OFF);
			return true;
		}

		if (w == m_BtnGrantShown)
		{
			SetPermsWhere("", true, true);
			return true;
		}

		if (w == m_BtnRevokeShown)
		{
			SetPermsWhere("", true, false);
			return true;
		}

		if (w == m_BtnAddPlayers)
		{
			OpenPicker();
			return true;
		}

		if (w == m_BtnPickerClose)
		{
			ClosePicker();
			return true;
		}

		if (w == m_BtnPickerAdd)
		{
			AddPickedPlayers();
			return true;
		}

		if (w == m_ChkForceName)
		{
			m_EditForce = m_ChkForceName.IsChecked();
			OnEditChanged();
			return true;
		}

		if (w == m_BtnDeleteGroup)
		{
			PressDelete();
			return true;
		}

		if (w == m_BtnSave)
		{
			SaveChanges();
			return true;
		}

		if (w == m_BtnDiscard)
		{
			DiscardChanges();
			return true;
		}

		return super.OnClick(w, x, y, button);
	}

	override bool OnChange(Widget w, int x, int y, bool finished)
	{
		if (w == m_PermSearchInput)
		{
			ApplyPermFilter();
			return true;
		}

		if (w == m_PickerSearchInput)
		{
			ApplyPickFilter();
			return true;
		}

		if (w == m_NewGroupInput && finished)
		{
			CreateGroup();
			return true;
		}

		return false;
	}

	//----------------------------------------------------------------- RPCs

	void HandleUserGroups(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Client)
			return;

		Param1<ref array<ref UserGroup>> data;
		if (!ctx.Read(data) || !data.param1)
			return;

		m_Groups = data.param1;
		ResolveMe();

		bool keepEdits = IsDirty() && FindGroup(m_SelectedName) != null;
		if (m_PendingSelect != "" && FindGroup(m_PendingSelect) && !IsDirty())
			m_SelectedName = m_PendingSelect;

		m_PendingSelect = "";
		if (!FindGroup(m_SelectedName))
		{
			m_SelectedName = "";
			keepEdits = false;
		}

		if (keepEdits)
			RecomputeDirty();
		else
			LoadEditState();

		RebuildGroupRows();
		RefreshHeader();
		RefreshDetail();
		if (m_PickerPanel && m_PickerPanel.IsVisible())
			BuildPicker();
	}

	void HandlePermissions(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Client)
			return;

		Param1<ref array<string>> data;
		if (!ctx.Read(data) || !data.param1)
			return;

		m_AllPerms = data.param1;
		BuildPermRows();
		RefreshPermCounts();
		ApplyPermStates();
		ApplyPermFilter();
	}
};
