/*
	Weather Manager. LIVE tab: every weather phenomenon with live readouts, a mode rail (NATURAL / HOLD / DYNAMIC),
	transition and hold defaults, APPLY for values and SAVE RULES for rules and dynamic ranges.
*/
class MenuWeatherManager extends AdminHudSubMenu
{
	const static int TAB_LIVE = 0;
	const static int TAB_PRESETS = 1;
	const static int TAB_SCHEDULE = 2;
	const static int TAB_DEFAULTS = 3;
	const static int TAB_TIME = 4;
	const static int TAB_HELP = 5;
	const static float HEADER_H = 36.0;
	const static float POLL_S = 2.0;
	const static float DEFAULT_TRANSITION = 60;
	const static float DEFAULT_HOLD_MIN = 30;

	protected Widget m_HeaderTitle;
	protected Widget m_ScaleProbe;
	protected ButtonWidget m_BtnRefresh;
	protected ref array<ButtonWidget> m_TabButtons;
	protected ref array<Widget> m_Views;
	protected TextWidget m_TxtModeChip;
	protected TextWidget m_TxtListStatus;
	protected ButtonWidget m_BtnModeNatural;
	protected ButtonWidget m_BtnModeHold;
	protected ButtonWidget m_BtnModeDynamic;
	protected EditBoxWidget m_EditTransition;
	protected EditBoxWidget m_EditHold;
	protected Widget m_TxtHoldLabel;
	protected Widget m_HoldBox;
	protected Widget m_HoldChips;
	protected Widget m_TxtHoldNote;
	protected TextWidget m_TxtPending;
	protected ButtonWidget m_BtnApply;
	protected ButtonWidget m_BtnRevert;
	protected ButtonWidget m_BtnSaveRules;
	protected RichTextWidget m_TxtInfoCard;
	protected ref VPPWxLiveView m_Live;
	protected ref VPPWeatherState m_State;
	protected int m_Tab;
	protected float m_PollTimer;
	protected float m_StateAge;
	protected float m_DragH;
	protected int m_FocusGuard;
	protected ref VPPPermTextFit m_TextFit;
	protected ref VPPWxPresetsView m_PresetsView;
	protected ref VPPWxScheduleView m_ScheduleView;
	protected ref VPPWxTimeView m_TimeView;
	protected ref VPPWxDefaultsView m_DefaultsView;
	protected ref VPPPermHelpView m_Help;

	void MenuWeatherManager()
	{
		m_TabButtons = new array<ButtonWidget>;
		m_Views = new array<Widget>;
		GetRPCManager().VAddRPC("RPC_WeatherUI", "HandleState", this, SingleplayerExecutionType.Client);
		GetRPCManager().VAddRPC("RPC_WeatherUI", "HandleDefaults", this, SingleplayerExecutionType.Client);
		GetRPCManager().VAddRPC("RPC_WeatherUI", "HandleDefaultsResult", this, SingleplayerExecutionType.Client);
	}

	override void OnCreate(Widget RootW)
	{
		super.OnCreate(RootW);
		M_SUB_WIDGET = CreateWidgets(VPPATUIConstants.MenuWeatherManager);
		m_TitlePanel = M_SUB_WIDGET.FindAnyWidget("Header");
		m_closeButton = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnClose"));
		m_HeaderTitle = M_SUB_WIDGET.FindAnyWidget("HeaderTitle");
		m_ScaleProbe = M_SUB_WIDGET.FindAnyWidget("ScaleProbe");
		m_BtnRefresh = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnRefresh"));
		m_TxtModeChip = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtModeChip"));
		m_TxtListStatus = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtListStatus"));

		AddTab("BtnTabLive", "ViewLive");
		AddTab("BtnTabPresets", "ViewPresets");
		AddTab("BtnTabSchedule", "ViewSchedule");
		AddTab("BtnTabDefaults", "ViewDefaults");
		AddTab("BtnTabTime", "ViewTime");
		AddTab("BtnTabHelp", "ViewHelp");

		m_BtnModeNatural = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnModeNatural"));
		m_BtnModeHold = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnModeHold"));
		m_BtnModeDynamic = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnModeDynamic"));
		m_EditTransition = EditBoxWidget.Cast(M_SUB_WIDGET.FindAnyWidget("EditTransition"));
		m_EditHold = EditBoxWidget.Cast(M_SUB_WIDGET.FindAnyWidget("EditHold"));
		m_TxtHoldLabel = M_SUB_WIDGET.FindAnyWidget("TxtHoldLabel");
		m_HoldBox = M_SUB_WIDGET.FindAnyWidget("HoldBox");
		m_HoldChips = M_SUB_WIDGET.FindAnyWidget("HoChips");
		m_TxtHoldNote = M_SUB_WIDGET.FindAnyWidget("TxtHoldNote");
		m_TxtPending = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtPending"));
		m_BtnApply = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnApply"));
		m_BtnRevert = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnRevert"));
		m_BtnSaveRules = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnSaveRules"));
		m_TxtInfoCard = RichTextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtInfoCard"));
		TextWidget transitionUnit = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtTransitionUnit"));
		TextWidget holdUnit = TextWidget.Cast(M_SUB_WIDGET.FindAnyWidget("TxtHoldUnit"));
		if (transitionUnit)
			transitionUnit.SetText("s");

		if (holdUnit)
			holdUnit.SetText("min");

		SetBoxNumber(m_EditTransition, DEFAULT_TRANSITION);
		SetBoxNumber(m_EditHold, DEFAULT_HOLD_MIN);

		RichTextWidget holdNote = RichTextWidget.Cast(m_TxtHoldNote);
		if (holdNote)
		{
			string holdNoteText = VPPChangelogMarkup.ToRichText("#VSTR_WX_HOLD_NOTE");
			holdNote.SetText(holdNoteText);
		}

		Widget spacer = M_SUB_WIDGET.FindAnyWidget("SpacerLive");
		m_Live = new VPPWxLiveView(this, spacer);
		m_PresetsView = new VPPWxPresetsView(this, M_SUB_WIDGET);
		m_ScheduleView = new VPPWxScheduleView(this, M_SUB_WIDGET);
		m_TimeView = new VPPWxTimeView(this, M_SUB_WIDGET);
		m_DefaultsView = new VPPWxDefaultsView(this, M_SUB_WIDGET);
		Widget helpRoot = M_SUB_WIDGET.FindAnyWidget("ViewHelp");
		m_Help = new VPPPermHelpView(helpRoot);
		array<string> helpIcons = VPPWxHelp.Icons();
		array<ref array<string>> helpSpecs = VPPWxHelp.Specs();
		m_Help.Configure("#VSTR_WX_HELP_T", helpIcons, helpSpecs);
		M_SUB_WIDGET.SetHandler(this);
		m_TextFit = new VPPPermTextFit();
		m_TextFit.AddTree(M_SUB_WIDGET);


		SetTab(TAB_LIVE);
		RefreshMode();
		OnPendingChanged();
	}

	protected void AddTab(string buttonName, string viewName)
	{
		ButtonWidget tabButton = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget(buttonName));
		Widget view = M_SUB_WIDGET.FindAnyWidget(viewName);
		m_TabButtons.Insert(tabButton);
		m_Views.Insert(view);
	}

	protected void SetTab(int tab)
	{
		m_Tab = tab;
		m_FocusGuard = 10;
		for (int index = 0; index < m_Views.Count(); index++)
		{
			bool active = index == tab;
			Widget view = m_Views.Get(index);
			if (view)
				view.Show(active);

			ButtonWidget tabButton = m_TabButtons.Get(index);
			if (!tabButton)
				continue;

			string buttonName = tabButton.GetName();
			int suffixLength = buttonName.Length() - 3;
			string suffix = buttonName.Substring(3, suffixLength);
			Widget indicator = tabButton.FindAnyWidget("Ind" + suffix);
			TextWidget label = TextWidget.Cast(tabButton.FindAnyWidget("Txt" + suffix));
			if (indicator)
				indicator.Show(active);

			if (!label)
				continue;

			if (active)
				label.SetColor(VPPWxStyle.TextPrimary());
			else
				label.SetColor(VPPWxStyle.TextSecondary());
		}

		if (tab == TAB_TIME && m_TimeView)
			m_TimeView.OnShow();

		if (tab == TAB_DEFAULTS && m_DefaultsView && !m_DefaultsView.IsDirty())
			m_DefaultsView.Request();

		if (tab == TAB_HELP && m_Help)
			m_Help.EnsureTopic();
	}

	void TrackText(Widget root)
	{
		if (m_TextFit)
			m_TextFit.AddTree(root);
	}

	override void OnMenuShow()
	{
		super.OnMenuShow();
		m_FocusGuard = 10;
		RequestState();
	}

	override void OnUpdate(float timeslice)
	{
		super.OnUpdate(timeslice);
		if (!IsSubMenuVisible())
			return;

		if (VPPXEScale.Measure(m_HeaderTitle, HEADER_H, m_ScaleProbe) && m_Help)
			m_Help.ForceRemeasure();

		if (m_Help && m_Tab == TAB_HELP)
			m_Help.Update();

		SyncDragHeader();
		GuardInputFocus();
		if (m_TextFit)
			m_TextFit.Tick(timeslice);

		m_StateAge += timeslice;
		m_PollTimer += timeslice;
		if (m_PollTimer >= POLL_S)
		{
			m_PollTimer = 0;
			RequestState();
		}

		if (m_Live && m_Tab == TAB_LIVE)
			m_Live.Update();

		if (m_PresetsView)
			m_PresetsView.Update();

		if (m_ScheduleView)
			m_ScheduleView.Update();

		if (m_TimeView && m_Tab == TAB_TIME)
			m_TimeView.Update();

		if (m_DefaultsView && m_Tab == TAB_DEFAULTS)
			m_DefaultsView.Update();
	}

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

	protected void GuardInputFocus()
	{
		if (m_FocusGuard <= 0)
			return;

		m_FocusGuard--;
		Widget focused = GetFocus();
		if (focused && focused.IsInherited(EditBoxWidget))
			SetFocus(null);
	}

	//----------------------------------------------------------------- server state

	protected void RequestState()
	{
		GetRPCManager().VSendRPC("RPC_WeatherManager", "RequestState", null, true);
	}

	void HandleState(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Client)
			return;

		Param1<ref VPPWeatherState> data;
		if (!ctx.Read(data) || !data.param1)
			return;

		m_State = data.param1;
		m_StateAge = 0;
		if (m_Live)
			m_Live.ApplyState(m_State);

		if (m_PresetsView)
			m_PresetsView.ApplyState(m_State);

		if (m_ScheduleView)
			m_ScheduleView.ApplyState(m_State);

		if (m_TimeView)
			m_TimeView.ApplyState(m_State);

		if (m_DefaultsView)
			m_DefaultsView.SetState(m_State);

		RefreshMode();
		RefreshInfo();
		OnPendingChanged();
		ShowNotes(m_State.Notes);
	}

	void HandleDefaults(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Client)
			return;

		Param1<ref VPPWeatherDefaults> data;
		if (!ctx.Read(data) || !data.param1)
			return;

		if (m_DefaultsView)
			m_DefaultsView.SetDefaults(data.param1);
	}

	void HandleDefaultsResult(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Client)
			return;

		Param2<bool, string> data;
		if (!ctx.Read(data))
			return;

		if (m_DefaultsView)
			m_DefaultsView.OnSaveResult(data.param1, data.param2);
	}

	//what the server changed so an apply could take effect ("KEY;value;slot")
	protected void ShowNotes(array<string> notes)
	{
		if (!notes)
			return;

		foreach (string note : notes)
		{
			array<string> parts = new array<string>;
			note.Split(";", parts);
			if (parts.Count() < 3)
				continue;

			string key = parts.Get(0);
			float value = parts.Get(1).ToFloat();
			int slot = parts.Get(2).ToInt();
			string argument = VPPWxStyle.WithUnit(value, VPPWxStyle.FMT_PERCENT);
			if (key == "AUTO_WINDMAX")
				argument = VPPWxStyle.WithUnit(value, VPPWxStyle.FMT_SPEED);
			else if (key == "AUTO_RANGE")
				argument = Widget.TranslateString(PhenomenonNameKey(slot));

			string format = Widget.TranslateString("#VSTR_WX_" + key);
			string message = string.Format(format, argument);
			GetVPPUIManager().DisplayNotification(message);
		}
	}

	protected string PhenomenonNameKey(int slot)
	{
		if (slot == VPPWeatherIds.OVERCAST)
			return "#VSTR_WX_OVERCAST";

		if (slot == VPPWeatherIds.FOG)
			return "#VSTR_WX_FOG";

		if (slot == VPPWeatherIds.RAIN)
			return "#VSTR_WX_RAIN";

		if (slot == VPPWeatherIds.SNOWFALL)
			return "#VSTR_WX_SNOWFALL";

		if (slot == VPPWeatherIds.WIND_DIR)
			return "#VSTR_WX_WIND_DIR";

		return "#VSTR_WX_WIND_SPEED";
	}

	//----------------------------------------------------------------- rail

	protected void RefreshMode()
	{
		int mode = VPPWeatherIds.MODE_NATURAL;
		if (m_State)
			mode = m_State.Mode;

		StyleModeButton(m_BtnModeNatural, "Natural", mode == VPPWeatherIds.MODE_NATURAL);
		StyleModeButton(m_BtnModeHold, "Hold", mode == VPPWeatherIds.MODE_HOLD);
		StyleModeButton(m_BtnModeDynamic, "Dynamic", mode == VPPWeatherIds.MODE_DYNAMIC);
		bool hold = mode == VPPWeatherIds.MODE_HOLD;
		if (m_TxtHoldLabel)
			m_TxtHoldLabel.Show(!hold);

		if (m_HoldBox)
			m_HoldBox.Show(!hold);

		if (m_HoldChips)
			m_HoldChips.Show(!hold);

		if (m_TxtHoldNote)
			m_TxtHoldNote.Show(hold);

		if (!m_TxtModeChip)
			return;

		string chipKey = "#VSTR_WX_MODE_NATURAL";
		if (mode == VPPWeatherIds.MODE_HOLD)
			chipKey = "#VSTR_WX_MODE_HOLD";
		else if (mode == VPPWeatherIds.MODE_DYNAMIC)
			chipKey = "#VSTR_WX_MODE_DYNAMIC";

		m_TxtModeChip.SetText(chipKey);
	}

	protected void StyleModeButton(ButtonWidget modeButton, string suffix, bool active)
	{
		if (!modeButton)
			return;

		Widget selection = modeButton.FindAnyWidget("SelMode" + suffix);
		ImageWidget icon = ImageWidget.Cast(modeButton.FindAnyWidget("ImgMode" + suffix));
		if (selection)
			selection.Show(active);

		if (!icon)
			return;

		if (active)
			icon.SetColor(VPPWxStyle.Accent());
		else
			icon.SetColor(VPPWxStyle.TextSecondary());
	}

	protected void RefreshInfo()
	{
		if (!m_State)
			return;

		if (m_TxtListStatus)
		{
			string worldFmt = Widget.TranslateString("#VSTR_WX_WORLD");
			m_TxtListStatus.SetText(string.Format(worldFmt, m_State.WorldName));
		}

		if (!m_TxtInfoCard)
			return;

		string infoKey = "#VSTR_WX_INFO_NATURAL";
		if (m_State.Mode == VPPWeatherIds.MODE_HOLD)
			infoKey = "#VSTR_WX_INFO_HOLD";
		else if (m_State.Mode == VPPWeatherIds.MODE_DYNAMIC)
			infoKey = "#VSTR_WX_INFO_DYNAMIC";

		string infoText = VPPChangelogMarkup.ToRichText(infoKey);
		m_TxtInfoCard.SetText(infoText);
	}

	void OnPendingChanged()
	{
		int edits = 0;
		bool ruleEdits = false;
		if (m_Live)
		{
			edits = m_Live.CountValueEdits();
			ruleEdits = m_Live.HasRuleEdits();
		}

		if (m_TxtPending)
		{
			string pending = "";
			if (edits > 0)
			{
				string pendingFmt = Widget.TranslateString("#VSTR_WX_PENDING");
				string editsText = edits.ToString();
				pending = string.Format(pendingFmt, editsText);
			}

			m_TxtPending.SetText(pending);
		}

		if (m_BtnApply)
			m_BtnApply.Enable(edits > 0);

		if (m_BtnRevert)
			m_BtnRevert.Enable(edits > 0 || ruleEdits);

		if (m_BtnSaveRules)
			m_BtnSaveRules.Show(ruleEdits);
	}

	protected void SetBoxNumber(EditBoxWidget box, float value)
	{
		if (!box)
			return;

		int whole = Math.Round(value);
		box.SetText(whole.ToString());
	}

	protected float ReadBox(EditBoxWidget box, float fallback)
	{
		if (!box)
			return fallback;

		string typed = box.GetText();
		string clean = typed.Trim();
		clean.Replace(",", ".");
		if (clean == "")
			return fallback;

		float value = clean.ToFloat();
		if (value < 0)
			return fallback;

		return value;
	}

	//----------------------------------------------------------------- actions

	protected void SendMode(int mode)
	{
		if (m_State && m_State.Mode == mode)
			return;

		GetRPCManager().VSendRPC("RPC_WeatherManager", "SetMode", new Param1<int>(mode), true);
	}

	protected void ApplyChanges()
	{
		if (!m_Live)
			return;

		float transition = ReadBox(m_EditTransition, DEFAULT_TRANSITION);
		float holdMinutes = ReadBox(m_EditHold, DEFAULT_HOLD_MIN);
		float holdSeconds = holdMinutes * 60;
		VPPWeatherApply apply = m_Live.BuildApply(transition, holdSeconds);
		if (!apply)
			return;

		GetRPCManager().VSendRPC("RPC_WeatherManager", "ApplyLive", new Param1<ref VPPWeatherApply>(apply), true);
		m_Live.ClearValueEdits();
		OnPendingChanged();
		GetVPPUIManager().DisplayNotification("#VSTR_WX_APPLIED");
	}

	protected void SaveRules()
	{
		if (!m_Live || !m_Live.HasRuleEdits())
			return;

		int mode = m_Live.GetMode();
		if (mode == VPPWeatherIds.MODE_DYNAMIC)
		{
			VPPWeatherProfile profile = m_Live.GetProfile();
			GetRPCManager().VSendRPC("RPC_WeatherManager", "SaveDynamic", new Param1<ref VPPWeatherProfile>(profile), true);
		}
		else if (mode == VPPWeatherIds.MODE_HOLD)
		{
			VPPWeatherRules rules = m_Live.GetHoldRules();
			GetRPCManager().VSendRPC("RPC_WeatherManager", "SaveHoldRules", new Param1<ref VPPWeatherRules>(rules), true);
		}

		m_Live.ClearRuleEdits();
		OnPendingChanged();
		GetVPPUIManager().DisplayNotification("#VSTR_WX_RULES_SAVED");
	}

	protected void Revert()
	{
		if (!m_Live)
			return;

		m_Live.ClearValueEdits();
		m_Live.ClearRuleEdits();
		if (m_State)
			m_Live.ApplyState(m_State);

		OnPendingChanged();
		RequestState();
	}

	void SendSandstorm(bool start, float fade)
	{
		GetRPCManager().VSendRPC("RPC_WeatherManager", "SandstormControl", new Param2<bool, float>(start, fade), true);
	}

	override bool OnClick(Widget w, int x, int y, int button)
	{
		int tabIndex = m_TabButtons.Find(ButtonWidget.Cast(w));
		if (tabIndex > -1)
		{
			SetTab(tabIndex);
			return true;
		}

		if (w == m_BtnRefresh)
		{
			RequestState();
			return true;
		}

		if (w == m_BtnModeNatural)
		{
			SendMode(VPPWeatherIds.MODE_NATURAL);
			return true;
		}

		if (w == m_BtnModeHold)
		{
			SendMode(VPPWeatherIds.MODE_HOLD);
			return true;
		}

		if (w == m_BtnModeDynamic)
		{
			SendMode(VPPWeatherIds.MODE_DYNAMIC);
			return true;
		}

		if (w == m_BtnApply)
		{
			ApplyChanges();
			return true;
		}

		if (w == m_BtnRevert)
		{
			Revert();
			return true;
		}

		if (w == m_BtnSaveRules)
		{
			SaveRules();
			return true;
		}

		if (HandleChip(w))
			return true;

		if (m_Tab == TAB_PRESETS && m_PresetsView && m_PresetsView.HandleClick(w, m_State))
			return true;

		if (m_Tab == TAB_SCHEDULE && m_ScheduleView && m_ScheduleView.HandleClick(w))
			return true;

		if (m_Tab == TAB_TIME && m_TimeView && m_TimeView.HandleClick(w))
			return true;

		if (m_Tab == TAB_DEFAULTS && m_DefaultsView && m_DefaultsView.HandleClick(w))
			return true;

		if (m_Tab == TAB_HELP && m_Help && m_Help.HandleClick(w))
			return true;

		return super.OnClick(w, x, y, button);
	}

	protected bool HandleChip(Widget w)
	{
		if (!w)
			return false;

		string chipName = w.GetName();
		if (chipName.IndexOf("BtnTr") == 0)
		{
			int trLength = chipName.Length() - 5;
			string trSeconds = chipName.Substring(5, trLength);
			float transition = trSeconds.ToFloat();
			SetBoxNumber(m_EditTransition, transition);
			return true;
		}

		if (chipName.IndexOf("BtnHo") == 0)
		{
			int hoLength = chipName.Length() - 5;
			string hoMinutes = chipName.Substring(5, hoLength);
			float hold = hoMinutes.ToFloat();
			SetBoxNumber(m_EditHold, hold);
			return true;
		}

		return false;
	}
};
