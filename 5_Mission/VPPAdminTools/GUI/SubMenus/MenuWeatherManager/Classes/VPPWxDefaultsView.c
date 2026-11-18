/*
	SERVER DEFAULTS tab: edits cfgweather.xml. Every phenomenon block is a collapsible section of sub rows
	(start value, start transition and hold, range, change interval and size, rain/snow thresholds) plus lightning.
	Wind direction is shown in degrees, the file keeps radians.
*/
class VPPWxDefaultsView : Managed
{
	const static int SEC_BASE = 100;
	const static int SEC_STORM = 110;
	const static int KEY_STORM = 10;

	const static int D_START = 1;
	const static int D_START_TIME = 2;
	const static int D_START_HOLD = 3;
	const static int D_RANGE = 4;
	const static int D_EVERY = 5;
	const static int D_CHANGE = 6;
	const static int D_THR = 7;
	const static int D_THR_END = 8;
	const static int D_DENSITY = 1;
	const static int D_THRESHOLD = 2;
	const static int D_TIMEOUT = 3;

	protected MenuWeatherManager m_Menu;
	protected Widget m_Root;
	protected Widget m_Spacer;
	protected ref array<ref VPPWxSection> m_Sections;
	protected ref array<ref VPPWxSubRow> m_Rows;
	protected ref VPPWeatherDefaults m_Defaults;
	protected ref VPPWeatherState m_State;
	protected bool m_Dirty;
	protected CheckBoxWidget m_ChkEnabled;
	protected CheckBoxWidget m_ChkReset;
	protected ButtonWidget m_BtnSave;
	protected ButtonWidget m_BtnReload;
	protected ButtonWidget m_BtnFromDynamic;
	protected ButtonWidget m_BtnToDynamic;

	void VPPWxDefaultsView(MenuWeatherManager menu, Widget root)
	{
		m_Menu = menu;
		m_Root = root;
		m_Sections = new array<ref VPPWxSection>;
		m_Rows = new array<ref VPPWxSubRow>;
		m_Spacer = root.FindAnyWidget("SpacerDefaults");
		m_ChkEnabled = CheckBoxWidget.Cast(root.FindAnyWidget("ChkDefEnabled"));
		m_ChkReset = CheckBoxWidget.Cast(root.FindAnyWidget("ChkDefReset"));
		m_BtnSave = ButtonWidget.Cast(root.FindAnyWidget("BtnDefSave"));
		m_BtnReload = ButtonWidget.Cast(root.FindAnyWidget("BtnDefReload"));
		m_BtnFromDynamic = ButtonWidget.Cast(root.FindAnyWidget("BtnDefFromDynamic"));
		m_BtnToDynamic = ButtonWidget.Cast(root.FindAnyWidget("BtnDefToDynamic"));
		SetRich("TxtDefEnabledHint", "#VSTR_WX_DEF_ENABLED_HINT");
		SetRich("TxtDefResetHint", "#VSTR_WX_DEF_RESET_HINT");
		SetRich("TxtDefaultsInfo", "#VSTR_WX_DEF_INFO");
		Build();
		RefreshVisibility();
		RefreshPending();
	}

	protected void SetRich(string widgetName, string key)
	{
		RichTextWidget rich = RichTextWidget.Cast(m_Root.FindAnyWidget(widgetName));
		if (!rich)
		{
			return;
		}

		string text = VPPChangelogMarkup.ToRichText(key);
		rich.SetText(text);
	}

	//----------------------------------------------------------------- build

	protected void Build()
	{
		array<string> titles = {"#VSTR_WX_OVERCAST", "#VSTR_WX_FOG", "#VSTR_WX_RAIN", "#VSTR_WX_SNOWFALL", "#VSTR_WX_WIND_DIR", "#VSTR_WX_WIND_SPEED"};
		array<string> icons = {"cloud", "cloud_fog", "cloud_rain", "cloud_snow", "compass", "wind"};
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			string title = titles.Get(slot);
			string icon = icons.Get(slot);
			VPPWxSection section = new VPPWxSection(this, m_Spacer, SEC_BASE + slot, title, icon);
			m_Sections.Insert(section);
			BuildSlot(slot);
		}

		VPPWxSection storm = new VPPWxSection(this, m_Spacer, SEC_STORM, "#VSTR_WX_SEC_LIGHTNING", "cloud_lightning");
		m_Sections.Insert(storm);
		AddRow(KEY_STORM, D_DENSITY, "#VSTR_WX_STORM_DENSITY", false, 0, 1, 0.01, VPPWxStyle.FMT_PERCENT);
		AddRow(KEY_STORM, D_THRESHOLD, "#VSTR_WX_STORM_THRESHOLD", false, 0, 1, 0.01, VPPWxStyle.FMT_PERCENT);
		AddRow(KEY_STORM, D_TIMEOUT, "#VSTR_WX_STORM_TIMEOUT", false, 1, 600, 1, VPPWxStyle.FMT_SECONDS);
	}

	protected void BuildSlot(int slot)
	{
		float lo = 0;
		float hi = 1;
		float step = 0.01;
		int format = VPPWxStyle.FMT_PERCENT;
		float changeLo = 0;
		if (slot == VPPWeatherIds.WIND_SPEED)
		{
			hi = VPPWeatherIds.WIND_SPEED_CAP;
			step = 0.5;
			format = VPPWxStyle.FMT_SPEED;
		}
		else if (slot == VPPWeatherIds.WIND_DIR)
		{
			lo = -180;
			hi = 180;
			step = 1;
			format = VPPWxStyle.FMT_DEGREES;
			changeLo = -180;
		}

		AddRow(slot, D_START, "#VSTR_WX_DEF_START", false, lo, hi, step, format);
		AddRow(slot, D_START_TIME, "#VSTR_WX_DEF_START_TIME", false, 0, 3600, 10, VPPWxStyle.FMT_SECONDS);
		AddRow(slot, D_START_HOLD, "#VSTR_WX_DEF_START_HOLD", false, 0, 32760, 60, VPPWxStyle.FMT_MINUTES);
		AddRow(slot, D_RANGE, "#VSTR_WX_SUB_RANGE", true, lo, hi, step, format);
		AddRow(slot, D_EVERY, "#VSTR_WX_SUB_EVERY", true, 0, 14400, 60, VPPWxStyle.FMT_MINUTES);
		AddRow(slot, D_CHANGE, "#VSTR_WX_SUB_CHANGE", true, changeLo, hi, step, format);
		if (slot == VPPWeatherIds.RAIN || slot == VPPWeatherIds.SNOWFALL)
		{
			AddRow(slot, D_THR, "#VSTR_WX_SUB_THRESHOLD", true, 0, 1, 0.01, VPPWxStyle.FMT_PERCENT);
			AddRow(slot, D_THR_END, "#VSTR_WX_SUB_THRESHOLD_END", false, 0, 600, 5, VPPWxStyle.FMT_SECONDS);
		}
	}

	protected void AddRow(int parentKey, int sub, string labelKey, bool dual, float minValue, float maxValue, float step, int format)
	{
		int subKey = parentKey * 100 + sub;
		VPPWxSubRow row = new VPPWxSubRow(this, m_Spacer, parentKey, subKey, labelKey, dual, false, minValue, maxValue, step, format);
		m_Rows.Insert(row);
	}

	protected VPPWxSection FindSection(int sectionId)
	{
		foreach (VPPWxSection section : m_Sections)
		{
			if (section.GetSectionId() == sectionId)
			{
				return section;
			}
		}

		return null;
	}

	protected int SectionOf(int parentKey)
	{
		if (parentKey == KEY_STORM)
		{
			return SEC_STORM;
		}

		return SEC_BASE + parentKey;
	}

	//----------------------------------------------------------------- data

	bool IsDirty()
	{
		return m_Dirty;
	}

	bool IsLoaded()
	{
		return m_Defaults != null;
	}

	void SetState(VPPWeatherState state)
	{
		m_State = state;
	}

	void SetDefaults(VPPWeatherDefaults defaults)
	{
		m_Defaults = defaults;
		m_Dirty = false;
		if (!m_Defaults.IsWellFormed())
		{
			m_Defaults = new VPPWeatherDefaults();
		}

		if (m_ChkEnabled)
		{
			m_ChkEnabled.SetChecked(m_Defaults.Enabled);
		}

		if (m_ChkReset)
		{
			m_ChkReset.SetChecked(m_Defaults.Reset);
		}

		FillRows();
		RefreshStatus();
		RefreshVisibility();
		RefreshPending();
	}

	protected bool IsDegrees(int parentKey)
	{
		return parentKey == VPPWeatherIds.WIND_DIR;
	}

	protected float ToView(int parentKey, float value)
	{
		if (IsDegrees(parentKey))
		{
			return value * Math.RAD2DEG;
		}

		return value;
	}

	protected float FromView(int parentKey, float value)
	{
		if (IsDegrees(parentKey))
		{
			return value * Math.DEG2RAD;
		}

		return value;
	}

	protected void FillRows()
	{
		foreach (VPPWxSubRow row : m_Rows)
		{
			int parentKey = row.GetParentKey();
			int sub = row.GetSubKey() - parentKey * 100;
			if (parentKey == KEY_STORM)
			{
				float stormValue = m_Defaults.StormTimeout;
				if (sub == D_DENSITY)
				{
					stormValue = m_Defaults.StormDensity;
				}
				else if (sub == D_THRESHOLD)
				{
					stormValue = m_Defaults.StormThreshold;
				}

				row.SetValues(stormValue, 0, false);
				continue;
			}

			VPPWeatherDefaultsPhen phen = m_Defaults.Get(parentKey);
			if (!phen)
			{
				continue;
			}

			float low = 0;
			float high = 0;
			if (sub == D_START)
			{
				low = ToView(parentKey, phen.Actual);
			}
			else if (sub == D_START_TIME)
			{
				low = phen.Time;
			}
			else if (sub == D_START_HOLD)
			{
				low = phen.Duration;
			}
			else if (sub == D_RANGE)
			{
				low = ToView(parentKey, phen.LimitMin);
				high = ToView(parentKey, phen.LimitMax);
			}
			else if (sub == D_EVERY)
			{
				low = phen.TimeMin;
				high = phen.TimeMax;
			}
			else if (sub == D_CHANGE)
			{
				low = ToView(parentKey, phen.ChangeMin);
				high = ToView(parentKey, phen.ChangeMax);
			}
			else if (sub == D_THR)
			{
				low = phen.ThrMin;
				high = phen.ThrMax;
			}
			else if (sub == D_THR_END)
			{
				low = phen.ThrEnd;
			}

			row.SetValues(low, high, false);
		}
	}

	void OnSubRowEdited(VPPWxSubRow row)
	{
		if (!m_Defaults)
		{
			return;
		}

		int parentKey = row.GetParentKey();
		int sub = row.GetSubKey() - parentKey * 100;
		float low = row.GetLow();
		float high = row.GetHigh();
		if (parentKey == KEY_STORM)
		{
			if (sub == D_DENSITY)
			{
				m_Defaults.StormDensity = low;
			}
			else if (sub == D_THRESHOLD)
			{
				m_Defaults.StormThreshold = low;
			}
			else
			{
				m_Defaults.StormTimeout = low;
			}

			MarkDirty();
			return;
		}

		VPPWeatherDefaultsPhen phen = m_Defaults.Get(parentKey);
		if (!phen)
		{
			return;
		}

		if (sub == D_START)
		{
			phen.Actual = FromView(parentKey, low);
		}
		else if (sub == D_START_TIME)
		{
			phen.Time = low;
		}
		else if (sub == D_START_HOLD)
		{
			phen.Duration = low;
		}
		else if (sub == D_RANGE)
		{
			phen.LimitMin = FromView(parentKey, low);
			phen.LimitMax = FromView(parentKey, high);
		}
		else if (sub == D_EVERY)
		{
			phen.TimeMin = low;
			phen.TimeMax = high;
		}
		else if (sub == D_CHANGE)
		{
			phen.ChangeMin = FromView(parentKey, low);
			phen.ChangeMax = FromView(parentKey, high);
		}
		else if (sub == D_THR)
		{
			phen.HasThresholds = true;
			phen.ThrMin = low;
			phen.ThrMax = high;
		}
		else if (sub == D_THR_END)
		{
			phen.HasThresholds = true;
			phen.ThrEnd = low;
		}

		MarkDirty();
	}

	protected void MarkDirty()
	{
		m_Dirty = true;
		RefreshPending();
	}

	//----------------------------------------------------------------- dynamic mode bridge

	//the live DYNAMIC ranges and rules into this form
	protected void LoadFromDynamic()
	{
		if (!m_State || !m_State.Dynamic || !m_Defaults)
		{
			return;
		}

		VPPWeatherProfile profile = m_State.Dynamic;
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			VPPWeatherRange range = profile.Get(slot);
			VPPWeatherDefaultsPhen phen = m_Defaults.Get(slot);
			if (!range || !phen)
			{
				continue;
			}

			phen.LimitMin = range.LimitMin;
			phen.LimitMax = range.LimitMax;
			phen.ChangeMin = range.ChangeMin;
			phen.ChangeMax = range.ChangeMax;
			phen.TimeMin = range.TimeMin;
			phen.TimeMax = range.TimeMax;
		}

		VPPWeatherRules rules = profile.Rules;
		VPPWeatherDefaultsPhen rain = m_Defaults.Get(VPPWeatherIds.RAIN);
		VPPWeatherDefaultsPhen snow = m_Defaults.Get(VPPWeatherIds.SNOWFALL);
		rain.HasThresholds = true;
		rain.ThrMin = rules.RainThrMin;
		rain.ThrMax = rules.RainThrMax;
		rain.ThrEnd = rules.RainThrEnd;
		snow.HasThresholds = true;
		snow.ThrMin = rules.SnowThrMin;
		snow.ThrMax = rules.SnowThrMax;
		snow.ThrEnd = rules.SnowThrEnd;
		m_Defaults.StormDensity = rules.StormDensity;
		m_Defaults.StormThreshold = rules.StormThreshold;
		m_Defaults.StormTimeout = rules.StormTimeout;
		FillRows();
		MarkDirty();
	}

	//this form as the DYNAMIC mode ranges and rules
	protected VPPWeatherProfile ToProfile()
	{
		VPPWeatherProfile profile = new VPPWeatherProfile();
		if (m_State && m_State.Dynamic && m_State.Dynamic.Rules)
		{
			profile.Rules.CopyFrom(m_State.Dynamic.Rules);
		}

		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			VPPWeatherRange range = profile.Get(slot);
			VPPWeatherDefaultsPhen phen = m_Defaults.Get(slot);
			if (!range || !phen)
			{
				continue;
			}

			range.LimitMin = phen.LimitMin;
			range.LimitMax = phen.LimitMax;
			range.ChangeMin = phen.ChangeMin;
			range.ChangeMax = phen.ChangeMax;
			range.TimeMin = phen.TimeMin;
			range.TimeMax = phen.TimeMax;
		}

		VPPWeatherDefaultsPhen rain = m_Defaults.Get(VPPWeatherIds.RAIN);
		VPPWeatherDefaultsPhen snow = m_Defaults.Get(VPPWeatherIds.SNOWFALL);
		if (rain.HasThresholds)
		{
			profile.Rules.RainThrMin = rain.ThrMin;
			profile.Rules.RainThrMax = rain.ThrMax;
			profile.Rules.RainThrEnd = rain.ThrEnd;
		}

		if (snow.HasThresholds)
		{
			profile.Rules.SnowThrMin = snow.ThrMin;
			profile.Rules.SnowThrMax = snow.ThrMax;
			profile.Rules.SnowThrEnd = snow.ThrEnd;
		}

		profile.Rules.StormDensity = m_Defaults.StormDensity;
		profile.Rules.StormThreshold = m_Defaults.StormThreshold;
		profile.Rules.StormTimeout = m_Defaults.StormTimeout;
		VPPWeatherDefaultsPhen wind = m_Defaults.Get(VPPWeatherIds.WIND_SPEED);
		profile.Rules.WindMax = Math.Max(profile.Rules.WindMax, wind.LimitMax);
		return profile;
	}

	//----------------------------------------------------------------- look

	protected void RefreshStatus()
	{
		string statusKey = "#VSTR_WX_DEF_INACTIVE";
		string emptyKey = "";
		if (!m_Defaults.Found)
		{
			statusKey = "#VSTR_WX_DEF_NOT_FOUND";
		}
		else if (!m_Defaults.ParseOk)
		{
			statusKey = "#VSTR_WX_DEF_PARSE_ERROR";
			emptyKey = "#VSTR_WX_DEF_PARSE_ERROR";
		}
		else if (m_Defaults.BootEnabled)
		{
			statusKey = "#VSTR_WX_DEF_ACTIVE";
		}

		VPPWxTabUtil.SetText(m_Root, "TxtDefaultsStatus", statusKey);
		VPPWxTabUtil.SetText(m_Root, "TxtDefaultsEmpty", emptyKey);
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			VPPWxSection section = FindSection(SEC_BASE + slot);
			VPPWeatherDefaultsPhen phen = m_Defaults.Get(slot);
			if (!section || !phen)
			{
				continue;
			}

			if (phen.Present || !m_Defaults.Found)
			{
				section.SetStatus("");
			}
			else
			{
				section.SetStatus("#VSTR_WX_DEF_MISSING");
			}
		}
	}

	protected void RefreshPending()
	{
		string pending = "";
		if (m_Dirty)
		{
			pending = Widget.TranslateString("#VSTR_WX_DEF_UNSAVED");
		}

		VPPWxTabUtil.SetText(m_Root, "TxtDefPending", pending);
		bool canSave = false;
		if (m_Defaults && m_Dirty && !m_Defaults.ReadOnly)
		{
			canSave = Editable();
		}

		if (m_BtnSave)
		{
			m_BtnSave.Enable(canSave);
		}
	}

	protected bool Editable()
	{
		if (!m_Defaults)
		{
			return false;
		}

		return m_Defaults.ParseOk || !m_Defaults.Found;
	}

	void RefreshVisibility()
	{
		bool editable = Editable();
		foreach (VPPWxSection section : m_Sections)
		{
			section.Show(editable);
		}

		foreach (VPPWxSubRow row : m_Rows)
		{
			int parentKey = row.GetParentKey();
			VPPWxSection owner = FindSection(SectionOf(parentKey));
			bool shown = editable && owner && !owner.IsCollapsed();
			row.Show(shown);
		}

		if (m_Spacer)
		{
			m_Spacer.Update();
		}
	}

	void OnSectionClicked(int sectionId)
	{
		VPPWxSection section = FindSection(sectionId);
		if (!section)
		{
			return;
		}

		bool collapsed = !section.IsCollapsed();
		section.SetCollapsed(collapsed);
		RefreshVisibility();
	}

	void Update()
	{
		foreach (VPPWxSubRow row : m_Rows)
		{
			row.Update();
		}
	}

	void OnSaveResult(bool ok, string key)
	{
		if (ok)
		{
			GetVPPUIManager().DisplayNotification("#VSTR_WX_DEF_SAVED");
			return;
		}

		string message = Widget.TranslateString(key);
		GetVPPUIManager().DisplayNotification(message);
	}

	bool HandleClick(Widget w)
	{
		if (w == m_ChkEnabled && m_Defaults)
		{
			m_Defaults.Enabled = m_ChkEnabled.IsChecked();
			MarkDirty();
			return true;
		}

		if (w == m_ChkReset && m_Defaults)
		{
			m_Defaults.Reset = m_ChkReset.IsChecked();
			MarkDirty();
			return true;
		}

		if (w == m_BtnSave)
		{
			if (m_Defaults && m_Dirty)
			{
				GetRPCManager().VSendRPC("RPC_WeatherManager", "SaveDefaults", new Param1<ref VPPWeatherDefaults>(m_Defaults), true);
			}

			return true;
		}

		if (w == m_BtnReload)
		{
			Request();
			return true;
		}

		if (w == m_BtnFromDynamic)
		{
			LoadFromDynamic();
			return true;
		}

		if (w == m_BtnToDynamic)
		{
			if (!m_Defaults)
			{
				return true;
			}

			VPPWeatherProfile profile = ToProfile();
			GetRPCManager().VSendRPC("RPC_WeatherManager", "SaveDynamic", new Param1<ref VPPWeatherProfile>(profile), true);
			GetVPPUIManager().DisplayNotification("#VSTR_WX_DEF_TO_DYNAMIC_DONE");
			return true;
		}

		return false;
	}

	void Request()
	{
		GetRPCManager().VSendRPC("RPC_WeatherManager", "RequestDefaults", null, true);
	}
};
