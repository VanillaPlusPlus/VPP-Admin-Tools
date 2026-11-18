/*
	LIVE tab: sections of value rows built in one GridSpacer (rows show/hide, the spacer reflows). Holds the
	pending edits: value targets (APPLY) and a working copy of the rules + dynamic ranges (SAVE RULES).
*/
class VPPWxLiveView : Managed
{
	const static int SEC_SKY = 0;
	const static int SEC_PRECIP = 1;
	const static int SEC_WIND = 2;
	const static int SEC_LIGHTNING = 3;
	const static int SEC_VOLFOG = 4;
	const static int SEC_SANDSTORM = 5;

	const static int KEY_STORM_DENSITY = 10;
	const static int KEY_STORM_THRESHOLD = 11;
	const static int KEY_STORM_TIMEOUT = 12;
	const static int KEY_FOG_DISTANCE = 20;
	const static int KEY_FOG_HEIGHT = 21;
	const static int KEY_FOG_BIAS = 22;

	const static int SUB_RANGE = 1;
	const static int SUB_CHANGE = 2;
	const static int SUB_EVERY = 3;
	const static int SUB_THRESHOLD = 4;
	const static int SUB_THRESHOLD_END = 5;
	const static int SUB_WINDMAX = 6;
	const static int SUB_GUSTS = 7;
	const static int SUB_GUST_SPEED = 8;

	protected MenuWeatherManager m_Menu;
	protected Widget m_Spacer;
	protected ref array<ref VPPWxSection> m_Sections;
	protected ref array<ref VPPWxValueRow> m_Rows;
	protected ref array<ref VPPWxSubRow> m_SubRows;
	protected ref array<ref VPPWxTimingRow> m_TimingRows;
	protected ref VPPWxSandstormRow m_Sandstorm;
	protected ref VPPWeatherRules m_Rules;
	protected ref VPPWeatherProfile m_Profile;
	protected bool m_RulesDirty;
	protected int m_Mode;
	protected bool m_HasState;
	protected bool m_VolFogEnabled;
	protected bool m_SandstormSupported;

	void VPPWxLiveView(MenuWeatherManager menu, Widget spacer)
	{
		m_Menu = menu;
		m_Spacer = spacer;
		m_Sections = new array<ref VPPWxSection>;
		m_Rows = new array<ref VPPWxValueRow>;
		m_SubRows = new array<ref VPPWxSubRow>;
		m_TimingRows = new array<ref VPPWxTimingRow>;
		m_Rules = new VPPWeatherRules();
		m_Profile = new VPPWeatherProfile();
		Build();
		RefreshVisibility();
	}

	//----------------------------------------------------------------- build

	protected void Build()
	{
		AddSection(SEC_SKY, "#VSTR_WX_SEC_SKY", "cloud");
		AddPhenomenonRow(VPPWeatherIds.OVERCAST, SEC_SKY, "#VSTR_WX_OVERCAST", "cloud");
		AddPhenomenonRow(VPPWeatherIds.FOG, SEC_SKY, "#VSTR_WX_FOG", "cloud_fog");

		AddSection(SEC_PRECIP, "#VSTR_WX_SEC_PRECIP", "cloud_rain");
		AddPhenomenonRow(VPPWeatherIds.RAIN, SEC_PRECIP, "#VSTR_WX_RAIN", "cloud_rain");
		AddPhenomenonRow(VPPWeatherIds.SNOWFALL, SEC_PRECIP, "#VSTR_WX_SNOWFALL", "cloud_snow");

		AddSection(SEC_WIND, "#VSTR_WX_SEC_WIND", "wind");
		AddPhenomenonRow(VPPWeatherIds.WIND_SPEED, SEC_WIND, "#VSTR_WX_WIND_SPEED", "wind");
		AddPhenomenonRow(VPPWeatherIds.WIND_DIR, SEC_WIND, "#VSTR_WX_WIND_DIR", "compass");

		AddSection(SEC_LIGHTNING, "#VSTR_WX_SEC_LIGHTNING", "cloud_lightning");
		AddRuleRow(KEY_STORM_DENSITY, "#VSTR_WX_STORM_DENSITY", "zap", 0, 1, 0.01, VPPWxStyle.FMT_PERCENT);
		AddRuleRow(KEY_STORM_THRESHOLD, "#VSTR_WX_STORM_THRESHOLD", "cloud_lightning", 0, 1, 0.01, VPPWxStyle.FMT_PERCENT);
		AddRuleRow(KEY_STORM_TIMEOUT, "#VSTR_WX_STORM_TIMEOUT", "timer", 5, 600, 5, VPPWxStyle.FMT_SECONDS);

		AddSection(SEC_VOLFOG, "#VSTR_WX_SEC_VOLFOG", "waves");
		AddVolFogRow(KEY_FOG_DISTANCE, "#VSTR_WX_VOLFOG_DISTANCE", 0, 1, 0.001, VPPWxStyle.FMT_DECIMAL);
		AddVolFogRow(KEY_FOG_HEIGHT, "#VSTR_WX_VOLFOG_HEIGHT", 0, 1, 0.01, VPPWxStyle.FMT_PERCENT);
		AddVolFogRow(KEY_FOG_BIAS, "#VSTR_WX_VOLFOG_BIAS", -500, 500, 5, VPPWxStyle.FMT_METERS);

		AddSection(SEC_SANDSTORM, "#VSTR_WX_SEC_SANDSTORM", "tornado");
		m_Sandstorm = new VPPWxSandstormRow(this, m_Spacer);
	}

	protected void AddSection(int sectionId, string titleKey, string icon)
	{
		VPPWxSection section = new VPPWxSection(this, m_Spacer, sectionId, titleKey, icon);
		m_Sections.Insert(section);
	}

	protected void AddPhenomenonRow(int slot, int sectionId, string labelKey, string icon)
	{
		float maxValue = 1;
		float step = 0.01;
		int format = VPPWxStyle.FMT_PERCENT;
		if (slot == VPPWeatherIds.WIND_SPEED)
		{
			maxValue = 20;
			step = 0.5;
			format = VPPWxStyle.FMT_SPEED;
		}
		else if (slot == VPPWeatherIds.WIND_DIR)
		{
			maxValue = 359;
			step = 1;
			format = VPPWxStyle.FMT_DEGREES;
		}

		bool compass = slot == VPPWeatherIds.WIND_DIR;
		VPPWxValueRow row = new VPPWxValueRow(this, m_Spacer, slot, sectionId, labelKey, icon, 0, maxValue, step, format, compass);
		m_Rows.Insert(row);

		VPPWxTimingRow timing = new VPPWxTimingRow(m_Spacer, slot);
		m_TimingRows.Insert(timing);

		int every = VPPWxStyle.FMT_MINUTES;
		if (slot == VPPWeatherIds.WIND_SPEED)
		{
			AddSub(slot, SUB_RANGE, "#VSTR_WX_SUB_RANGE", true, false, 0, 50, 0.5, VPPWxStyle.FMT_SPEED);
			AddSub(slot, SUB_CHANGE, "#VSTR_WX_SUB_CHANGE", true, false, 0, 50, 0.5, VPPWxStyle.FMT_SPEED);
			AddSub(slot, SUB_EVERY, "#VSTR_WX_SUB_EVERY", true, false, 60, 7200, 60, every);
			AddSub(slot, SUB_WINDMAX, "#VSTR_WX_SUB_WINDMAX", false, false, 5, 50, 1, VPPWxStyle.FMT_SPEED);
			AddSub(slot, SUB_GUSTS, "#VSTR_WX_SUB_GUSTS", true, true, 0, 1, 0.01, VPPWxStyle.FMT_PERCENT);
			AddSub(slot, SUB_GUST_SPEED, "#VSTR_WX_SUB_GUST_SPEED", false, false, 0, 5, 0.1, VPPWxStyle.FMT_PLAIN);
			return;
		}

		if (slot == VPPWeatherIds.WIND_DIR)
		{
			AddSub(slot, SUB_EVERY, "#VSTR_WX_SUB_EVERY", true, false, 60, 7200, 60, every);
			return;
		}

		AddSub(slot, SUB_RANGE, "#VSTR_WX_SUB_RANGE", true, false, 0, 1, 0.01, VPPWxStyle.FMT_PERCENT);
		AddSub(slot, SUB_CHANGE, "#VSTR_WX_SUB_CHANGE", true, false, 0, 1, 0.01, VPPWxStyle.FMT_PERCENT);
		AddSub(slot, SUB_EVERY, "#VSTR_WX_SUB_EVERY", true, false, 60, 7200, 60, every);
		if (slot == VPPWeatherIds.RAIN || slot == VPPWeatherIds.SNOWFALL)
		{
			AddSub(slot, SUB_THRESHOLD, "#VSTR_WX_SUB_THRESHOLD", true, false, 0, 1, 0.01, VPPWxStyle.FMT_PERCENT);
			AddSub(slot, SUB_THRESHOLD_END, "#VSTR_WX_SUB_THRESHOLD_END", false, false, 0, 600, 5, VPPWxStyle.FMT_SECONDS);
		}
	}

	protected void AddRuleRow(int key, string labelKey, string icon, float minValue, float maxValue, float step, int format)
	{
		VPPWxValueRow row = new VPPWxValueRow(this, m_Spacer, key, SEC_LIGHTNING, labelKey, icon, minValue, maxValue, step, format);
		row.ShowMoreButton(false);
		m_Rows.Insert(row);
	}

	protected void AddVolFogRow(int key, string labelKey, float minValue, float maxValue, float step, int format)
	{
		VPPWxValueRow row = new VPPWxValueRow(this, m_Spacer, key, SEC_VOLFOG, labelKey, "waves", minValue, maxValue, step, format);
		row.ShowMoreButton(false);
		m_Rows.Insert(row);
	}

	protected void AddSub(int parentKey, int sub, string labelKey, bool dual, bool hasCheck, float minValue, float maxValue, float step, int format)
	{
		int subKey = parentKey * 100 + sub;
		VPPWxSubRow row = new VPPWxSubRow(this, m_Spacer, parentKey, subKey, labelKey, dual, hasCheck, minValue, maxValue, step, format);
		m_SubRows.Insert(row);
	}

	//----------------------------------------------------------------- lookups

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

	protected VPPWxValueRow FindRow(int key)
	{
		foreach (VPPWxValueRow row : m_Rows)
		{
			if (row.GetKey() == key)
			{
				return row;
			}
		}

		return null;
	}

	protected VPPWxSubRow FindSub(int parentKey, int sub)
	{
		int subKey = parentKey * 100 + sub;
		foreach (VPPWxSubRow row : m_SubRows)
		{
			if (row.GetSubKey() == subKey)
			{
				return row;
			}
		}

		return null;
	}

	protected bool IsPhenomenon(int key)
	{
		return key >= 0 && key < VPPWeatherIds.COUNT;
	}

	protected bool IsVolFog(int key)
	{
		return key >= KEY_FOG_DISTANCE && key <= KEY_FOG_BIAS;
	}

	protected bool IsStorm(int key)
	{
		return key >= KEY_STORM_DENSITY && key <= KEY_STORM_TIMEOUT;
	}

	//dynamic ranges only matter in DYNAMIC, the rules (thresholds, wind ceiling, gusts) in HOLD and DYNAMIC
	protected bool SubApplies(int sub)
	{
		if (sub == SUB_RANGE || sub == SUB_CHANGE || sub == SUB_EVERY)
		{
			return m_Mode == VPPWeatherIds.MODE_DYNAMIC;
		}

		return m_Mode != VPPWeatherIds.MODE_NATURAL;
	}

	//----------------------------------------------------------------- state from the server

	void ApplyState(VPPWeatherState state)
	{
		m_HasState = true;
		m_Mode = state.Mode;
		m_VolFogEnabled = state.VolFogEnabled;
		m_SandstormSupported = state.SandstormSupported;
		if (!m_RulesDirty)
		{
			m_Rules.CopyFrom(state.Rules);
			CopyProfile(state.Dynamic);
		}

		float windTop = Math.Max(state.WindMaxNow, m_Rules.WindMax);
		windTop = Math.Clamp(windTop, 5, VPPWeatherIds.WIND_SPEED_CAP);
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			ApplyPhenomenonState(state, slot, windTop);
		}

		bool rulesEditable = m_Mode != VPPWeatherIds.MODE_NATURAL;
		VPPWeatherRules stormRules = ActiveRules();
		ApplyRuleRow(KEY_STORM_DENSITY, stormRules.StormDensity, rulesEditable);
		ApplyRuleRow(KEY_STORM_THRESHOLD, stormRules.StormThreshold, rulesEditable);
		ApplyRuleRow(KEY_STORM_TIMEOUT, stormRules.StormTimeout, rulesEditable);
		ApplyVolFogRow(KEY_FOG_DISTANCE, state.VolFogDistance);
		ApplyVolFogRow(KEY_FOG_HEIGHT, state.VolFogHeight);
		ApplyVolFogRow(KEY_FOG_BIAS, state.VolFogBias);
		ApplySubValues();
		if (m_Sandstorm)
		{
			m_Sandstorm.SetState(state.SandstormActive, state.SandstormMagnitude, state.SandstormRemaining, true);
		}

		UpdateSectionStatus(state);
		RefreshVisibility();
	}

	protected void CopyProfile(VPPWeatherProfile source)
	{
		if (!source)
		{
			return;
		}

		m_Profile.Rules.CopyFrom(source.Rules);
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			VPPWeatherRange sourceRange = source.Get(slot);
			VPPWeatherRange ownRange = m_Profile.Get(slot);
			if (sourceRange && ownRange)
			{
				ownRange.CopyFrom(sourceRange);
			}
		}
	}

	protected void ApplyPhenomenonState(VPPWeatherState state, int slot, float windTop)
	{
		VPPWxValueRow row = FindRow(slot);
		if (!row || slot >= state.Actual.Count())
		{
			return;
		}

		float actual = state.Actual.Get(slot);
		float forecast = state.Forecast.Get(slot);
		float nextChange = state.NextChange.Get(slot);
		float limitMin = state.LimitMin.Get(slot);
		float limitMax = state.LimitMax.Get(slot);
		int format = VPPWxStyle.FMT_PERCENT;
		if (slot == VPPWeatherIds.WIND_SPEED)
		{
			row.SetRange(0, windTop, 0.5);
			format = VPPWxStyle.FMT_SPEED;
		}

		bool showBand = m_Mode != VPPWeatherIds.MODE_HOLD;
		if (slot == VPPWeatherIds.WIND_DIR)
		{
			actual = VPPWxStyle.FromDegrees(actual);
			forecast = VPPWxStyle.FromDegrees(forecast);
			format = VPPWxStyle.FMT_DEGREES;
			showBand = false;
		}

		string nowText = VPPWxStyle.WithUnit(actual, format);
		string targetText = VPPWxStyle.WithUnit(forecast, format);
		if (slot == VPPWeatherIds.WIND_DIR)
		{
			string nowPoint = VPPWxStyle.CompassPoint(actual);
			string targetPoint = VPPWxStyle.CompassPoint(forecast);
			nowText = nowPoint + " " + nowText;
			targetText = targetPoint + " " + targetText;
		}

		string sub;
		if (m_Mode == VPPWeatherIds.MODE_HOLD)
		{
			string heldFmt = VPPWxStyle.Tr("#VSTR_WX_SUB_HELD");
			sub = string.Format(heldFmt, nowText, targetText);
		}
		else
		{
			string nextText = VPPWxStyle.Duration(nextChange);
			string liveFmt = VPPWxStyle.Tr("#VSTR_WX_SUB_LIVE");
			sub = string.Format(liveFmt, nowText, targetText, nextText);
		}

		row.SetLive(actual, forecast, true, sub);
		row.SetBand(limitMin, limitMax, showBand);
	}

	protected void ApplyRuleRow(int key, float value, bool editable)
	{
		VPPWxValueRow row = FindRow(key);
		if (!row)
		{
			return;
		}

		row.SetEditable(editable);
		string sub = VPPWxStyle.Tr("#VSTR_WX_SUB_MAP_RULE");
		if (editable)
		{
			sub = VPPWxStyle.Tr("#VSTR_WX_SUB_RULE");
		}

		row.SetLive(value, value, false, sub);
	}

	protected void ApplyVolFogRow(int key, float value)
	{
		VPPWxValueRow row = FindRow(key);
		if (!row)
		{
			return;
		}

		int format = VPPWxStyle.FMT_DECIMAL;
		if (key == KEY_FOG_HEIGHT)
		{
			format = VPPWxStyle.FMT_PERCENT;
		}
		else if (key == KEY_FOG_BIAS)
		{
			format = VPPWxStyle.FMT_METERS;
		}

		string nowText = VPPWxStyle.WithUnit(value, format);
		string nowFmt = VPPWxStyle.Tr("#VSTR_WX_SUB_NOW");
		string sub = string.Format(nowFmt, nowText);
		row.SetLive(value, value, true, sub);
	}

	protected void ApplySubValues()
	{
		bool editable = m_Mode != VPPWeatherIds.MODE_NATURAL;
		VPPWeatherRules rules = ActiveRules();
		foreach (VPPWxSubRow subRow : m_SubRows)
		{
			int parentKey = subRow.GetParentKey();
			int sub = subRow.GetSubKey() - parentKey * 100;
			VPPWeatherRange range = m_Profile.Get(parentKey);
			subRow.SetEditable(editable);
			if (sub == SUB_RANGE && range)
			{
				subRow.SetValues(range.LimitMin, range.LimitMax, false);
			}
			else if (sub == SUB_CHANGE && range)
			{
				subRow.SetValues(range.ChangeMin, range.ChangeMax, false);
			}
			else if (sub == SUB_EVERY && range)
			{
				subRow.SetValues(range.TimeMin, range.TimeMax, false);
			}
			else if (sub == SUB_THRESHOLD)
			{
				if (parentKey == VPPWeatherIds.RAIN)
				{
					subRow.SetValues(rules.RainThrMin, rules.RainThrMax, false);
				}
				else
				{
					subRow.SetValues(rules.SnowThrMin, rules.SnowThrMax, false);
				}
			}
			else if (sub == SUB_THRESHOLD_END)
			{
				if (parentKey == VPPWeatherIds.RAIN)
				{
					subRow.SetValues(rules.RainThrEnd, 0, false);
				}
				else
				{
					subRow.SetValues(rules.SnowThrEnd, 0, false);
				}
			}
			else if (sub == SUB_WINDMAX)
			{
				subRow.SetValues(rules.WindMax, 0, false);
			}
			else if (sub == SUB_GUSTS)
			{
				subRow.SetValues(rules.GustMin, rules.GustMax, rules.UseGusts);
			}
			else if (sub == SUB_GUST_SPEED)
			{
				subRow.SetValues(rules.GustSpeed, 0, false);
			}
		}
	}

	//in DYNAMIC the rules live inside the profile, in HOLD they are the hold rules
	protected VPPWeatherRules ActiveRules()
	{
		if (m_Mode == VPPWeatherIds.MODE_DYNAMIC)
		{
			return m_Profile.Rules;
		}

		return m_Rules;
	}

	protected void UpdateSectionStatus(VPPWeatherState state)
	{
		VPPWxSection volFog = FindSection(SEC_VOLFOG);
		if (volFog && !state.VolFogEnabled)
		{
			volFog.SetStatus("#VSTR_WX_VOLFOG_OFF");
		}

		VPPWxSection lightning = FindSection(SEC_LIGHTNING);
		if (lightning)
		{
			if (m_Mode == VPPWeatherIds.MODE_NATURAL)
			{
				lightning.SetStatus("#VSTR_WX_SET_BY_MAP");
			}
			else
			{
				lightning.SetStatus("");
			}
		}

		VPPWxSection sandstorm = FindSection(SEC_SANDSTORM);
		if (sandstorm)
		{
			if (state.SandstormActive)
			{
				sandstorm.SetStatus("#VSTR_WX_SANDSTORM_ON");
			}
			else
			{
				sandstorm.SetStatus("");
			}
		}
	}

	//----------------------------------------------------------------- visibility

	void RefreshVisibility()
	{
		foreach (VPPWxSection section : m_Sections)
		{
			bool sectionShown = IsSectionAvailable(section.GetSectionId());
			section.Show(sectionShown);
		}

		foreach (VPPWxValueRow row : m_Rows)
		{
			bool rowShown = IsRowShown(row);
			row.Show(rowShown);
		}

		foreach (VPPWxTimingRow timing : m_TimingRows)
		{
			VPPWxValueRow owner = FindRow(timing.GetParentKey());
			bool timingShown = owner && IsRowShown(owner) && owner.IsExpanded();
			timing.Show(timingShown);
			timing.ShowHold(m_Mode != VPPWeatherIds.MODE_HOLD);
		}

		foreach (VPPWxSubRow subRow : m_SubRows)
		{
			int parentKey = subRow.GetParentKey();
			int sub = subRow.GetSubKey() - parentKey * 100;
			VPPWxValueRow parent = FindRow(parentKey);
			bool subShown = parent && IsRowShown(parent) && parent.IsExpanded() && SubApplies(sub);
			subRow.Show(subShown);
		}

		if (m_Sandstorm)
		{
			VPPWxSection stormSection = FindSection(SEC_SANDSTORM);
			bool stormShown = IsSectionAvailable(SEC_SANDSTORM) && stormSection && !stormSection.IsCollapsed();
			m_Sandstorm.Show(stormShown);
		}

		if (m_Spacer)
		{
			m_Spacer.Update();
		}

		KeepScrollVertical();
	}

	//the list only scrolls up and down; snap back any sideways offset
	void KeepScrollVertical()
	{
		if (!m_Spacer)
		{
			return;
		}

		ScrollWidget scroll = ScrollWidget.Cast(m_Spacer.GetParent());
		if (scroll && scroll.GetHScrollPos() != 0)
		{
			scroll.HScrollToPos(0);
		}
	}

	protected bool IsSectionAvailable(int sectionId)
	{
		if (sectionId == SEC_VOLFOG)
		{
			return m_VolFogEnabled;
		}

		if (sectionId == SEC_SANDSTORM)
		{
			return m_SandstormSupported;
		}

		return true;
	}

	protected bool IsRowShown(VPPWxValueRow row)
	{
		int sectionId = row.GetSectionId();
		VPPWxSection section = FindSection(sectionId);
		if (!section || section.IsCollapsed())
		{
			return false;
		}

		return IsSectionAvailable(sectionId);
	}

	//----------------------------------------------------------------- events from rows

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

	void OnRowExpandClicked(VPPWxValueRow row)
	{
		bool expanded = !row.IsExpanded();
		row.SetExpanded(expanded);
		RefreshVisibility();
	}

	void OnRowEdited(VPPWxValueRow row)
	{
		int key = row.GetKey();
		float value = row.GetTarget();
		if (IsStorm(key))
		{
			VPPWeatherRules rules = ActiveRules();
			if (key == KEY_STORM_DENSITY)
			{
				rules.StormDensity = value;
			}
			else if (key == KEY_STORM_THRESHOLD)
			{
				rules.StormThreshold = value;
			}
			else
			{
				rules.StormTimeout = value;
			}

			MarkRulesDirty();
			return;
		}

		if (m_Menu)
		{
			m_Menu.OnPendingChanged();
		}
	}

	void OnSubRowEdited(VPPWxSubRow subRow)
	{
		int parentKey = subRow.GetParentKey();
		int sub = subRow.GetSubKey() - parentKey * 100;
		float low = subRow.GetLow();
		float high = subRow.GetHigh();
		VPPWeatherRange range = m_Profile.Get(parentKey);
		VPPWeatherRules rules = ActiveRules();
		if (sub == SUB_RANGE && range)
		{
			range.LimitMin = low;
			range.LimitMax = high;
		}
		else if (sub == SUB_CHANGE && range)
		{
			range.ChangeMin = low;
			range.ChangeMax = high;
		}
		else if (sub == SUB_EVERY && range)
		{
			range.TimeMin = low;
			range.TimeMax = high;
		}
		else if (sub == SUB_THRESHOLD && parentKey == VPPWeatherIds.RAIN)
		{
			rules.RainThrMin = low;
			rules.RainThrMax = high;
		}
		else if (sub == SUB_THRESHOLD)
		{
			rules.SnowThrMin = low;
			rules.SnowThrMax = high;
		}
		else if (sub == SUB_THRESHOLD_END && parentKey == VPPWeatherIds.RAIN)
		{
			rules.RainThrEnd = low;
		}
		else if (sub == SUB_THRESHOLD_END)
		{
			rules.SnowThrEnd = low;
		}
		else if (sub == SUB_WINDMAX)
		{
			rules.WindMax = low;
		}
		else if (sub == SUB_GUSTS)
		{
			rules.UseGusts = subRow.IsChecked();
			rules.GustMin = low;
			rules.GustMax = high;
		}
		else if (sub == SUB_GUST_SPEED)
		{
			rules.GustSpeed = low;
		}

		MarkRulesDirty();
	}

	void OnSandstormClicked(bool start, float fade)
	{
		if (m_Menu)
		{
			m_Menu.SendSandstorm(start, fade);
		}
	}

	protected void MarkRulesDirty()
	{
		m_RulesDirty = true;
		if (m_Menu)
		{
			m_Menu.OnPendingChanged();
		}
	}

	//----------------------------------------------------------------- pending edits

	int CountValueEdits()
	{
		int count = 0;
		foreach (VPPWxValueRow row : m_Rows)
		{
			int key = row.GetKey();
			if (row.IsDirty() && !IsStorm(key))
			{
				count++;
			}
		}

		return count;
	}

	bool HasRuleEdits()
	{
		return m_RulesDirty;
	}

	int GetMode()
	{
		return m_Mode;
	}

	bool HasState()
	{
		return m_HasState;
	}

	VPPWeatherApply BuildApply(float railTransition, float railHold)
	{
		VPPWeatherApply apply = new VPPWeatherApply();
		bool any = false;
		foreach (VPPWxTimingRow timing : m_TimingRows)
		{
			int slot = timing.GetParentKey();
			VPPWxValueRow row = FindRow(slot);
			if (!row || !row.IsDirty())
			{
				continue;
			}

			float value = row.GetTarget();
			if (slot == VPPWeatherIds.WIND_DIR)
			{
				value = VPPWxStyle.AngleFromDegrees(value);
			}

			float transition = timing.GetTransition();
			if (transition < 0)
			{
				transition = railTransition;
			}

			float hold = timing.GetHoldSeconds();
			if (hold < 0)
			{
				hold = railHold;
			}

			apply.Put(slot, value, transition, hold);
			any = true;
		}

		VPPWxValueRow distanceRow = FindRow(KEY_FOG_DISTANCE);
		VPPWxValueRow heightRow = FindRow(KEY_FOG_HEIGHT);
		VPPWxValueRow biasRow = FindRow(KEY_FOG_BIAS);
		if (distanceRow.IsDirty() || heightRow.IsDirty() || biasRow.IsDirty())
		{
			apply.SetVolFog = true;
			apply.VolFogDistance = distanceRow.GetTarget();
			apply.VolFogHeight = heightRow.GetTarget();
			apply.VolFogBias = biasRow.GetTarget();
			apply.VolFogTime = railTransition;
			any = true;
		}

		if (!any)
		{
			return null;
		}

		return apply;
	}

	VPPWeatherRules GetHoldRules()
	{
		return m_Rules;
	}

	VPPWeatherProfile GetProfile()
	{
		return m_Profile;
	}

	//after APPLY / SAVE or REVERT: the next state from the server fills everything again
	void ClearValueEdits()
	{
		foreach (VPPWxValueRow row : m_Rows)
		{
			int key = row.GetKey();
			if (!IsStorm(key))
			{
				row.ClearDirty();
			}
		}

		foreach (VPPWxTimingRow timing : m_TimingRows)
		{
			timing.Clear();
		}
	}

	void ClearRuleEdits()
	{
		m_RulesDirty = false;
		foreach (VPPWxValueRow row : m_Rows)
		{
			int key = row.GetKey();
			if (IsStorm(key))
			{
				row.ClearDirty();
			}
		}
	}

	void Update()
	{
		KeepScrollVertical();
		foreach (VPPWxValueRow row : m_Rows)
		{
			row.Update();
		}

		foreach (VPPWxSubRow subRow : m_SubRows)
		{
			subRow.Update();
		}
	}
};
