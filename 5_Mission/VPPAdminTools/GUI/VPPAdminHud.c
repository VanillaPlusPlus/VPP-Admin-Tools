typedef Param4<string,string,string,string> VPPButtonProperties; //Permission type, display name, image, description

class VPPAdminHud extends VPPScriptedMenu
{
	private ref map<string,bool>   m_ButtonPerms;
	private ref array<ref VPPButtonProperties>  m_DefinedButtons;
	private bool m_Init;
	private ref array<ref AdminHudSubMenu> M_SUB_MENUS;
	private WrapSpacerWidget m_WrapSpacerWidget;
	private ref array<ref VPPButton> m_Buttons;
	private Widget m_IconsPanel;
	private ref VPPStatsHud m_StatsHud;
	private ref VPPSpectateOverlay m_SpectateOverlay;
	
	protected float   m_HoverProgress;
	protected bool    m_IsHovered;
	protected float   m_AnimSpeed = 5.0;  //progress units per second
	protected float   m_PosOffset = 0.110; //multiplier on pos offset
	
	//pixel positions for hover effect
	protected float   m_StartX, m_StartY;
	protected float   m_EndX,   m_EndY;

	protected int     m_BaseRows;
	protected int     m_MaxExtraRows      = 3;
	protected float   m_SafeScreenMargin  = 64.0;
	protected float   m_IconsBaseW, m_IconsBaseH;
	protected float   m_WrapBaseW,  m_WrapBaseH;
	protected bool    m_ChangelogAutoPending; //armed on every toolbar show (Init), consumed in Update

	static ref ScriptInvoker m_OnPermissionsChanged = new ScriptInvoker(); //invoker
	
	void VPPAdminHud()
	{
		GetRPCManager().VAddRPC( "RPC_VPPAdminHud", "VerifyButtonsPermission", this, SingleplayerExecutionType.Client );
		M_SUB_MENUS      = new array<ref AdminHudSubMenu>;
		m_ButtonPerms    = new map<string,bool>;
		m_DefinedButtons = {};
		
		/*Base actions: Keep here incase other external modules don't call super on DefineButtons()*/
		InsertButton("MenuPlayerManager", "Player Manager", "set:dayz_gui_vpp image:vpp_icon_players", "#VSTR_TOOLTIP_PLAYERMANAGER");
		InsertButton("MenuItemManager", "Items Spawner", "set:dayz_gui_vpp image:vpp_icon_item_manager", "#VSTR_TOOLTIP_ITEMMANAGER");
		InsertButton("MenuTeleportManager", "Teleport Tools", "set:dayz_gui_vpp image:vpp_icon_teleport_manager", "#VSTR_TOOLTIP_TELEPORTMANAGER");
		InsertButton("EspToolsMenu", "ESP Tools", "set:dayz_gui_vpp image:vpp_icon_esp", "ESP/XRay");
		InsertButton("MenuCommandsConsole", "Console", "set:dayz_gui_vpp image:vpp_icon_cmd_console", "#VSTR_TOOLTIP_COMMANDSMENU");
		InsertButton("MenuServerManager", "Server Settings", "set:dayz_gui_vpp image:vpp_icon_settings", "#VSTR_TOOLTIP_SERVERMANAGER");
		InsertButton("MenuWeatherManager", "Weather Editor", "set:dayz_gui_vpp image:vpp_icon_cloud", "#VSTR_TOOLTIP_WEATHERMANAGER");
		InsertButton("MenuObjectManager", "Object Builder", "set:dayz_gui_vpp image:vpp_icon_obj_editor", "#VSTR_TOOLTIP_OBJMANAGER");
		InsertButton("MenuBansManager", "Bans Manager", "set:dayz_gui_vpp image:vpp_icon_bans_editor", "#VSTR_TOOLTIP_BANSMANAGER");
		InsertButton("MenuPermissionsEditor", "Permission Editor", "set:dayz_gui_vpp image:vpp_icon_perms_editor", "#VSTR_TOOLTIP_PERMSEDITOR");
		InsertButton("MenuWebHooks", "Webhooks", "set:dayz_gui_vpp image:vpp_icon_webHooks", "#VSTR_TOOLTIP_WEBHOOKS");
		InsertButton("MenuXMLEditor", "XML Editor", "set:dayz_gui_vpp image:vpp_icon_xml_editor", "#VSTR_TOOLTIP_XMLEDITOR");
		InsertButton("MenuSpectateTools", "Spectate", "set:dayz_gui_vpp image:vpp_icon_esp", "#VSTR_TOOLTIP_SPECTATE");
		m_BaseRows = m_DefinedButtons.Count();
		DefineButtons();
		//----
		//Compile Permissions needed by buttons registered.
		array<string> perms = new array<string>;
		for(int i = 0; i < m_DefinedButtons.Count(); i++)
		{
			perms.Insert(m_DefinedButtons[i].param1);
		}
		GetRPCManager().VSendRPC("RPC_PermitManager", "VerifyButtonsPermission", new Param1<ref array<string>>(perms),true);
	}

	void ~VPPAdminHud()
	{
		if (m_StatsHud)
			delete m_StatsHud;
		if (m_SpectateOverlay)
			delete m_SpectateOverlay;
	}
	
	/*
		This gets called even when you ShowMenu() init only happens once
	*/
   	override Widget Init()
   	{
		m_ChangelogAutoPending = true; //every toolbar open may auto-open the changelog (Init also runs on ShowMenu)

		if (!m_Init)
		{
			layoutRoot   	    = GetGame().GetWorkspace().CreateWidgets(VPPATUIConstants.VPPAdminHud);
			m_IconsPanel 		= layoutRoot.FindAnyWidget("IconsPanel");
	  	  	m_WrapSpacerWidget  = WrapSpacerWidget.Cast(layoutRoot.FindAnyWidget("WrapSpacerWidget"));
			m_Init = true;

			m_IconsPanel.GetSize(m_IconsBaseW, m_IconsBaseH);
			m_WrapSpacerWidget.GetSize(m_WrapBaseW, m_WrapBaseH);

	        m_IconsPanel.GetPos(m_StartX, m_StartY);

	        float parentW, parentH;
	        Widget parent = m_IconsPanel.GetParent();
	        parent.GetSize(parentW, parentH);

	        float offsetX = parentW * m_PosOffset;
	        m_EndX   = m_StartX + offsetX;
	        m_EndY   = m_StartY;

	        m_HoverProgress = 0.0;
	        m_IsHovered     = false;

			//Persistent admin Stats HUD (workspace-parented; survives toolbar close, self-gates visibility).
			m_StatsHud = new VPPStatsHud();

			//Spectate overlay (same persistence pattern; self-gates on IsSpectating).
			m_SpectateOverlay = new VPPSpectateOverlay();

			return layoutRoot;
		}
		//Call init within children
		foreach(AdminHudSubMenu m : M_SUB_MENUS)
		{
			m.OnAdminHudOpened();
		}
		return layoutRoot;
   	}
	
	/* 
		@DOC: external modules shall override this function to insert their custom buttons. Buttons' name will be the permission sent to server to check
		      meaning you should use the same name on server when you add your custom permission to the table using AddPermissionType();
	*/
	void DefineButtons(){}
	
	private void InsertButton(string permissionType, string displayName, string image, string desc)
	{
		m_DefinedButtons.Insert(new VPPButtonProperties(permissionType, displayName, image, desc));
	}

	string GetButtonImage(string permissionType)
	{
		if (!m_DefinedButtons)
		{
			return "";
		}

		foreach (VPPButtonProperties data : m_DefinedButtons)
		{
			if (data && data.param1 == permissionType)
			{
				return data.param3;
			}
		}

		return "";
	}

	private void CreateButtons()
	{
		if (!m_WrapSpacerWidget || !m_DefinedButtons)
			return;

		foreach(VPPButtonProperties data : m_DefinedButtons)
		{
			Widget w = GetGame().GetWorkspace().CreateWidgets(VPPATUIConstants.VPPButton, m_WrapSpacerWidget);
			m_Buttons.Insert(new VPPButton(w, data.param1, data.param2, data.param3, data.param4));
		}
	}
		
	private void UpdateToolbarCapacity()
	{
		if (!layoutRoot || !m_IconsPanel || !m_WrapSpacerWidget || m_BaseRows <= 0 || m_IconsBaseH <= 0 || m_WrapBaseH <= 0)
			return;

		float screenW, screenH;
		layoutRoot.GetScreenSize(screenW, screenH);
		if (screenH <= 0)
			return;
		float rowH = (m_IconsBaseH * screenH) / m_BaseRows;

		int visibleRows = 0;
		foreach(VPPButtonProperties data : m_DefinedButtons)
		{
			if (HasPermission(data.param1))
				visibleRows++;
		}

		int maxExtra  = Math.Clamp(Math.Floor((screenH - m_SafeScreenMargin) / rowH) - m_BaseRows, 0, m_MaxExtraRows);
		int extraRows = Math.Clamp(visibleRows - m_BaseRows, 0, maxExtra);

		float panelH = m_IconsBaseH + ((extraRows * rowH) / screenH);
		m_IconsPanel.SetSize(m_IconsBaseW, panelH);
		m_WrapSpacerWidget.SetSize(m_WrapBaseW, (m_WrapBaseH * m_IconsBaseH) / panelH);
		m_IconsPanel.Update();
	}

	void VerifyButtonsPermission(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		Param1<ref map<string,bool>> data;
		if (!ctx.Read(data)) return;
		
		if(type == CallType.Client)
        {
			m_ButtonPerms = data.param1;
			m_ButtonPerms.Copy(data.param1);
			if (!m_Buttons){
				m_Buttons = {};
				CreateButtons(); //Creates UI part of things regardless of permission(s)
			}
			VPPAdminHud.m_OnPermissionsChanged.Invoke(m_ButtonPerms);
			UpdateToolbarCapacity();
		}
	}

	/*
	* Checks if we have permission to open a submenu
	* uses cached data after server verification.
	*/
	bool HasPermission(string perm)
	{
		if (perm == string.Empty)
			return false;

		return m_ButtonPerms[perm];
	}

	override void HideMenu()
	{
		MenuObjectManager objEditor = MenuObjectManager.Cast(GetSubMenuByType(MenuObjectManager));
		if (objEditor && objEditor.IsSubMenuVisible())
		{
			objEditor.HideSubMenu();
			return;
		}
		super.HideMenu();
	}

	override void Update(float timeslice)
	{
		super.Update(timeslice);

		//changelog auto-open on every toolbar open unless Don't show again is ticked for this update.
		//Deferred to Update on purpose: during the first Init the toolbar is not registered in VPPUIManager yet (ShowSubMenu would null-deref).
		if (m_ChangelogAutoPending && IsShowing())
		{
			m_ChangelogAutoPending = false;
			if (VPPChangelogState.ShouldAutoOpen())
				OpenChangelog(false);
		}

		//advance or rewind the hover progress
        float delta = timeslice * m_AnimSpeed;
        if (m_IsHovered && m_HoverProgress < 1.0)
        {
            m_HoverProgress = Math.Min(1.0, m_HoverProgress + delta);
        }
   		else if (!m_IsHovered && m_HoverProgress > 0.0)
   		{
            m_HoverProgress = Math.Max(0.0, m_HoverProgress - delta);
        }

        //interpolate pos
        float curX = m_StartX + (m_EndX - m_StartX) * m_HoverProgress;
        float curY = m_StartY + (m_EndY - m_StartY) * m_HoverProgress;
        m_IconsPanel.SetPos(curX, curY);

        Widget w = GetWidgetUnderCursor();
        if (w == layoutRoot)
        {
        	m_IsHovered = false;
        }
        else
        {
        	if (w && (w.GetName() == "Button" || w == m_IconsPanel || w.GetName() == "ScrollWidget"))
        		m_IsHovered = true;
        }

		foreach(AdminHudSubMenu m : M_SUB_MENUS){
			m.OnUpdate(timeslice);
		}
	}

	void SetWindowPriorty(AdminHudSubMenu subMenu)
	{
		int index = M_SUB_MENUS.Find(subMenu);
		if (index > -1)
		{
			//swap this item to be at first index within array
			if (index != 0)
			{
				M_SUB_MENUS.SwapItems(index, 0);
				subMenu.HideBrokenWidgets(false);
				
				for(int x = 0; x < M_SUB_MENUS.Count(); x++)
				{
					//Call to hide any map widgets, they are stubborn on screen priority
					if (M_SUB_MENUS[x] != subMenu)
					{
						M_SUB_MENUS[x].HideBrokenWidgets(true);
					}
					M_SUB_MENUS[x].M_SUB_WIDGET.SetSort(M_SUB_MENUS.Count() - x);
				}
			}
		}
	}
		
	void CreateSubMenu(typename subMenuType)
	{
		if (GetSubMenuByType(subMenuType) == NULL)
		{
			AdminHudSubMenu menu = AdminHudSubMenu.Cast(subMenuType.Spawn());
			menu.OnCreate(layoutRoot);
			menu.ShowSubMenu();
			M_SUB_MENUS.Insert(menu);
		}
	}
	
	/*
		Client mission finish (MissionGameplay.OnMissionFinish -> VPPUIManager.ShutdownMenus): destroys every submenu
		layout while the world still exists. A submenu that is never freed keeps its layout until the workspace is
		destroyed, after the world, and a MapWidget or item/player preview destroyed that late reads freed world data
		and crashes the game on exit.
	*/
	void ShutdownSubMenus()
	{
		array<Widget> subRoots = new array<Widget>;
		foreach (AdminHudSubMenu subMenu : M_SUB_MENUS)
		{
			if (subMenu && subMenu.M_SUB_WIDGET)
			{
				subRoots.Insert(subMenu.M_SUB_WIDGET);
			}
		}

		//release the submenus first so their destructors still see their widgets
		M_SUB_MENUS.Clear();

		foreach (Widget subRoot : subRoots)
		{
			if (subRoot)
			{
				subRoot.Unlink();
			}
		}
	}

	AdminHudSubMenu GetSubMenuByType(typename subMenuType)
	{
		for(int i = 0; i < M_SUB_MENUS.Count(); i++)
		{
			AdminHudSubMenu SubMenu = M_SUB_MENUS[i];
			
			if (SubMenu.ClassName().ToType() == subMenuType)
			{
				return SubMenu;
			}
		}
		return NULL;
	}

	/*
		Opens the changelog window. toggle = true (Stats HUD button) hides it when it is already showing; toggle = false (auto-open) only brings a visible window to the front.
		Only valid while the toolbar is showing: submenus live inside the toolbar.
	*/
	void OpenChangelog(bool toggle)
	{
		MenuChangelog changelog = MenuChangelog.Cast(GetSubMenuByType(MenuChangelog));
		if (!changelog)
		{
			CreateSubMenu(MenuChangelog);
			changelog = MenuChangelog.Cast(GetSubMenuByType(MenuChangelog));
			//CreateSubMenu shows the menu before inserting it, so its own SetWindowPriorty call found nothing: raise it now
			if (changelog)
				SetWindowPriorty(changelog);

			return;
		}

		if (changelog.IsSubMenuVisible())
		{
			if (toggle)
				changelog.HideSubMenu();
			else
				SetWindowPriorty(changelog);

			return;
		}

		changelog.ShowSubMenu();
	}

	//toggle hide/show
	void HideIconsPanel(bool hide)
	{
		m_IconsPanel.Show(!hide);
	}
};
