/*
	Weather Manager PRESETS, SCHEDULE and TIME tabs. Every tab reads the shared VPPWeatherState the menu receives
	and sends its own RPCs; the server answers with a fresh state.
*/
class VPPWxTabUtil
{
	const static int CONFIRM_MS = 3000;

	static string Localize(string text)
	{
		return VPPChangelogMarkup.Localize(text);
	}

	static string Two(int value)
	{
		string text = value.ToString();
		if (value < 10)
		{
			return "0" + text;
		}

		return text;
	}

	static string ClockText(int hour, int minute)
	{
		string hourText = Two(hour);
		string minuteText = Two(minute);
		return hourText + ":" + minuteText;
	}

	static void SetText(Widget root, string widgetName, string text)
	{
		TextWidget widget = TextWidget.Cast(root.FindAnyWidget(widgetName));
		if (widget)
		{
			widget.SetText(text);
		}
	}

	static void SetBox(EditBoxWidget box, string text)
	{
		if (!box)
		{
			return;
		}

		Widget focused = GetFocus();
		if (focused == box)
		{
			return;
		}

		box.SetText(text);
	}

	//-1 when empty or not a number
	static float ReadNumber(EditBoxWidget box)
	{
		if (!box)
		{
			return -1;
		}

		string typed = box.GetText();
		string clean = typed.Trim();
		clean.Replace(",", ".");
		if (clean == "")
		{
			return -1;
		}

		return clean.ToFloat();
	}

	static string ReadName(EditBoxWidget box, string placeholderKey)
	{
		if (!box)
		{
			return "";
		}

		string typed = box.GetText();
		string clean = typed.Trim();
		string placeholder = Widget.TranslateString(placeholderKey);
		if (clean == placeholder)
		{
			return "";
		}

		return clean;
	}

	static string DayKey(int weekday)
	{
		array<string> keys = {"#VSTR_WX_DAY_MO", "#VSTR_WX_DAY_TU", "#VSTR_WX_DAY_WE", "#VSTR_WX_DAY_TH", "#VSTR_WX_DAY_FR", "#VSTR_WX_DAY_SA", "#VSTR_WX_DAY_SU"};
		int index = Math.Clamp(weekday, 0, 6);
		return keys.Get(index);
	}

	static string DaysText(int days)
	{
		if ((days & VPPWeatherScheduleEntry.EVERY_DAY) == VPPWeatherScheduleEntry.EVERY_DAY)
		{
			return Widget.TranslateString("#VSTR_WX_EVERY_DAY");
		}

		string result = "";
		for (int day = 0; day < 7; day++)
		{
			int bit = 1 << day;
			if ((days & bit) == 0)
			{
				continue;
			}

			string dayKey = DayKey(day);
			string dayName = Widget.TranslateString(dayKey);
			if (result != "")
			{
				result += " ";
			}

			result += dayName;
		}

		return result;
	}

	static string PresetSummary(VPPWeatherPreset preset)
	{
		string result = "";
		array<int> slots = {VPPWeatherIds.OVERCAST, VPPWeatherIds.FOG, VPPWeatherIds.RAIN, VPPWeatherIds.SNOWFALL, VPPWeatherIds.WIND_SPEED};
		array<string> names = {"#VSTR_WX_OVERCAST", "#VSTR_WX_FOG", "#VSTR_WX_RAIN", "#VSTR_WX_SNOWFALL", "#VSTR_WX_WIND_SPEED"};
		for (int index = 0; index < slots.Count(); index++)
		{
			int slot = slots.Get(index);
			if (!preset.Has(slot))
			{
				continue;
			}

			float value = preset.GetValue(slot);
			int format = VPPWxStyle.FMT_PERCENT;
			if (slot == VPPWeatherIds.WIND_SPEED)
			{
				format = VPPWxStyle.FMT_SPEED;
			}

			string nameKey = names.Get(index);
			string name = Widget.TranslateString(nameKey);
			string valueText = VPPWxStyle.WithUnit(value, format);
			if (result != "")
			{
				result += "  |  ";
			}

			result += name + " " + valueText;
		}

		if (preset.UseStorm)
		{
			string lightning = Widget.TranslateString("#VSTR_WX_SEC_LIGHTNING");
			result += "  |  " + lightning;
		}

		if (preset.WithSandstorm)
		{
			string sandstorm = Widget.TranslateString("#VSTR_WX_SANDSTORM");
			result += "  |  " + sandstorm;
		}

		return result;
	}
};

//a selectable list row; the views only differ in what they write into it
class VPPWxListRow : ScriptedWidgetEventHandler
{
	protected Managed m_View;
	protected Widget m_Root;
	protected Widget m_RowBg;
	protected Widget m_SelBar;
	protected int m_Index;
	protected bool m_Selected;
	protected bool m_Hover;

	void VPPWxListRow(Managed view, Widget parent, string layout, int index)
	{
		m_View = view;
		m_Index = index;
		m_Root = GetGame().GetWorkspace().CreateWidgets(layout, parent);
		if (!m_Root)
		{
			return;
		}

		m_RowBg = m_Root.FindAnyWidget("RowBg");
		m_SelBar = m_Root.FindAnyWidget("SelBar");
		UpdateLook();
		m_Root.SetHandler(this);
	}

	void ~VPPWxListRow()
	{
		if (m_Root)
		{
			m_Root.Unlink();
		}
	}

	Widget GetRoot()
	{
		return m_Root;
	}

	int GetIndex()
	{
		return m_Index;
	}

	void SetSelected(bool state)
	{
		m_Selected = state;
		UpdateLook();
	}

	protected void UpdateLook()
	{
		if (m_SelBar)
		{
			m_SelBar.Show(m_Selected);
		}

		if (!m_RowBg)
		{
			return;
		}

		if (m_Selected)
		{
			m_RowBg.SetColor(ARGB(255, 47, 54, 66));
		}
		else if (m_Hover)
		{
			m_RowBg.SetColor(VPPWxStyle.RowHover());
		}
		else
		{
			m_RowBg.SetColor(VPPWxStyle.RowBg());
		}
	}

	protected void Notify(bool fromCheckbox)
	{
		VPPWxPresetsView presets = VPPWxPresetsView.Cast(m_View);
		if (presets)
		{
			presets.OnRowClicked(m_Index);
			return;
		}

		VPPWxScheduleView schedule = VPPWxScheduleView.Cast(m_View);
		if (schedule)
		{
			schedule.OnRowClicked(m_Index, fromCheckbox);
			return;
		}

		VPPWxTimeView timeView = VPPWxTimeView.Cast(m_View);
		if (timeView)
		{
			timeView.OnRowClicked(m_Index);
		}
	}

	override bool OnMouseButtonDown(Widget w, int x, int y, int button)
	{
		if (button != MouseState.LEFT || w.IsInherited(CheckBoxWidget))
		{
			return false;
		}

		Notify(false);
		return true;
	}

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (!w.IsInherited(CheckBoxWidget))
		{
			return false;
		}

		Notify(true);
		return true;
	}

	override bool OnMouseEnter(Widget w, int x, int y)
	{
		m_Hover = true;
		UpdateLook();
		return false;
	}

	override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
	{
		m_Hover = false;
		UpdateLook();
		return false;
	}
};

//----------------------------------------------------------------------------------------------------- PRESETS
class VPPWxPresetsView : Managed
{
	protected MenuWeatherManager m_Menu;
	protected Widget m_Root;
	protected Widget m_Spacer;
	protected ref array<ref VPPWxListRow> m_Rows;
	protected ref array<ref VPPWeatherPreset> m_Presets;
	protected string m_Signature;
	protected string m_Selected;
	protected EditBoxWidget m_EditTransition;
	protected EditBoxWidget m_EditHold;
	protected EditBoxWidget m_EditName;
	protected ButtonWidget m_BtnApply;
	protected ButtonWidget m_BtnDelete;
	protected ButtonWidget m_BtnSave;
	protected Widget m_HoldLabel;
	protected Widget m_HoldBox;
	protected int m_DeleteArmedAt;
	protected int m_Mode;

	void VPPWxPresetsView(MenuWeatherManager menu, Widget root)
	{
		m_Menu = menu;
		m_Root = root;
		m_Rows = new array<ref VPPWxListRow>;
		m_Presets = new array<ref VPPWeatherPreset>;
		m_Spacer = root.FindAnyWidget("SpacerPresets");
		m_EditTransition = EditBoxWidget.Cast(root.FindAnyWidget("EditPresetTransition"));
		m_EditHold = EditBoxWidget.Cast(root.FindAnyWidget("EditPresetHold"));
		m_EditName = EditBoxWidget.Cast(root.FindAnyWidget("EditPresetName"));
		m_BtnApply = ButtonWidget.Cast(root.FindAnyWidget("BtnApplyPreset"));
		m_BtnDelete = ButtonWidget.Cast(root.FindAnyWidget("BtnDeletePreset"));
		m_BtnSave = ButtonWidget.Cast(root.FindAnyWidget("BtnSavePreset"));
		m_HoldLabel = root.FindAnyWidget("TxtPresetHoldLabel");
		m_HoldBox = root.FindAnyWidget("PresetHoldBox");
		VPPWxTabUtil.SetText(root, "TxtPresetTransitionUnit", "s");
		VPPWxTabUtil.SetText(root, "TxtPresetHoldUnit", "min");
		VPPWxTabUtil.SetBox(m_EditTransition, "60");
		VPPWxTabUtil.SetBox(m_EditHold, "30");
		RichTextWidget info = RichTextWidget.Cast(root.FindAnyWidget("TxtPresetInfo"));
		if (info)
		{
			string infoText = VPPChangelogMarkup.ToRichText("#VSTR_WX_PRESET_INFO");
			info.SetText(infoText);
		}

		RefreshDetail();
	}

	void ApplyState(VPPWeatherState state)
	{
		m_Mode = state.Mode;
		m_Presets = state.Presets;
		string signature = "";
		foreach (VPPWeatherPreset preset : m_Presets)
		{
			signature += preset.Name + "|";
		}

		if (signature != m_Signature)
		{
			m_Signature = signature;
			Rebuild();
		}

		string countText = m_Presets.Count().ToString();
		VPPWxTabUtil.SetText(m_Root, "TxtPresetCount", countText);
		bool hold = m_Mode == VPPWeatherIds.MODE_HOLD;
		if (m_HoldLabel)
		{
			m_HoldLabel.Show(!hold);
		}

		if (m_HoldBox)
		{
			m_HoldBox.Show(!hold);
		}

		RefreshDetail();
	}

	protected void Rebuild()
	{
		m_Rows.Clear();
		for (int index = 0; index < m_Presets.Count(); index++)
		{
			VPPWeatherPreset preset = m_Presets.Get(index);
			VPPWxListRow row = new VPPWxListRow(this, m_Spacer, VPPATUIConstants.WxPresetRow, index);
			Widget rowRoot = row.GetRoot();
			if (rowRoot)
			{
				string displayName = VPPWxTabUtil.Localize(preset.Name);
				string summary = VPPWxTabUtil.PresetSummary(preset);
				VPPWxTabUtil.SetText(rowRoot, "TxtPresetName", displayName);
				VPPWxTabUtil.SetText(rowRoot, "TxtPresetSummary", summary);
				ImageWidget icon = ImageWidget.Cast(rowRoot.FindAnyWidget("ImgPreset"));
				VPPWxStyle.SetIcon(icon, preset.IconName);
				Widget chip = rowRoot.FindAnyWidget("ChipBuiltIn");
				if (chip)
				{
					chip.Show(preset.BuiltIn);
				}
			}

			row.SetSelected(preset.Name == m_Selected);
			m_Rows.Insert(row);
		}

		if (m_Spacer)
		{
			m_Spacer.Update();
		}

		if (m_Menu)
		{
			m_Menu.TrackText(m_Spacer);
		}
	}

	protected VPPWeatherPreset Selected()
	{
		foreach (VPPWeatherPreset preset : m_Presets)
		{
			if (preset.Name == m_Selected)
			{
				return preset;
			}
		}

		return null;
	}

	void OnRowClicked(int index)
	{
		if (index < 0 || index >= m_Presets.Count())
		{
			return;
		}

		VPPWeatherPreset preset = m_Presets.Get(index);
		m_Selected = preset.Name;
		Disarm();
		foreach (VPPWxListRow row : m_Rows)
		{
			row.SetSelected(row.GetIndex() == index);
		}

		RefreshDetail();
	}

	protected void RefreshDetail()
	{
		VPPWeatherPreset preset = Selected();
		string title = Widget.TranslateString("#VSTR_WX_PICK_PRESET");
		string details = "";
		string icon = "star";
		if (preset)
		{
			title = VPPWxTabUtil.Localize(preset.Name);
			details = VPPWxTabUtil.PresetSummary(preset);
			icon = preset.IconName;
		}

		VPPWxTabUtil.SetText(m_Root, "TxtPresetTitle", title);
		RichTextWidget detailWidget = RichTextWidget.Cast(m_Root.FindAnyWidget("TxtPresetDetails"));
		if (detailWidget)
		{
			detailWidget.SetText(details);
		}

		ImageWidget bigIcon = ImageWidget.Cast(m_Root.FindAnyWidget("ImgPresetBig"));
		VPPWxStyle.SetIcon(bigIcon, icon);
		if (m_BtnApply)
		{
			m_BtnApply.Enable(preset != null);
		}

		if (m_BtnDelete)
		{
			m_BtnDelete.Show(preset != null && !preset.BuiltIn);
		}
	}

	protected void Disarm()
	{
		m_DeleteArmedAt = 0;
		VPPWxTabUtil.SetText(m_Root, "TxtDeletePreset", "#VSTR_WX_DELETE_PRESET");
	}

	void Update()
	{
		if (m_DeleteArmedAt == 0)
		{
			return;
		}

		int now = GetGame().GetTime();
		if (now - m_DeleteArmedAt >= VPPWxTabUtil.CONFIRM_MS)
		{
			Disarm();
		}
	}

	protected string IconForCurrent(VPPWeatherState state)
	{
		if (!state || state.Actual.Count() < VPPWeatherIds.COUNT)
		{
			return "cloud";
		}

		if (state.Actual.Get(VPPWeatherIds.SNOWFALL) > 0.1)
		{
			return "cloud_snow";
		}

		if (state.Actual.Get(VPPWeatherIds.RAIN) > 0.1)
		{
			return "cloud_rain";
		}

		if (state.Actual.Get(VPPWeatherIds.FOG) > 0.3)
		{
			return "cloud_fog";
		}

		if (state.Actual.Get(VPPWeatherIds.OVERCAST) > 0.5)
		{
			return "cloud";
		}

		return "sun";
	}

	bool HandleClick(Widget w, VPPWeatherState state)
	{
		if (w == m_BtnApply)
		{
			VPPWeatherPreset preset = Selected();
			if (!preset)
			{
				return true;
			}

			float transition = VPPWxTabUtil.ReadNumber(m_EditTransition);
			if (transition < 0)
			{
				transition = 60;
			}

			float holdMinutes = VPPWxTabUtil.ReadNumber(m_EditHold);
			if (holdMinutes < 0)
			{
				holdMinutes = 30;
			}

			float holdSeconds = holdMinutes * 60;
			GetRPCManager().VSendRPC("RPC_WeatherManager", "ApplyPreset", new Param3<string, float, float>(preset.Name, transition, holdSeconds), true);
			GetVPPUIManager().DisplayNotification("#VSTR_WX_APPLIED");
			return true;
		}

		if (w == m_BtnDelete)
		{
			VPPWeatherPreset target = Selected();
			if (!target || target.BuiltIn)
			{
				return true;
			}

			int now = GetGame().GetTime();
			if (m_DeleteArmedAt != 0 && now - m_DeleteArmedAt < VPPWxTabUtil.CONFIRM_MS)
			{
				Disarm();
				GetRPCManager().VSendRPC("RPC_WeatherManager", "DeletePreset", new Param1<string>(target.Name), true);
				m_Selected = "";
				return true;
			}

			m_DeleteArmedAt = now;
			VPPWxTabUtil.SetText(m_Root, "TxtDeletePreset", "#VSTR_PE_CONFIRM_CLICK");
			return true;
		}

		if (w == m_BtnSave)
		{
			string name = VPPWxTabUtil.ReadName(m_EditName, "#VSTR_WX_PRESET_NAME_HINT");
			if (name.Length() < 2)
			{
				GetVPPUIManager().DisplayNotification("#VSTR_WX_NAME_SHORT");
				return true;
			}

			string icon = IconForCurrent(state);
			GetRPCManager().VSendRPC("RPC_WeatherManager", "SavePreset", new Param2<string, string>(name, icon), true);
			m_Selected = name;
			if (m_EditName)
			{
				m_EditName.SetText("");
			}

			GetVPPUIManager().DisplayNotification("#VSTR_WX_PRESET_SAVED");
			return true;
		}

		return false;
	}
};

//----------------------------------------------------------------------------------------------------- SCHEDULE
class VPPWxScheduleView : Managed
{
	protected MenuWeatherManager m_Menu;
	protected Widget m_Root;
	protected Widget m_Spacer;
	protected ref array<ref VPPWxListRow> m_Rows;
	protected ref array<ref VPPWeatherScheduleEntry> m_Entries;
	protected ref array<string> m_PresetNames;
	protected bool m_Enabled;
	protected int m_Selected;
	protected int m_PickIndex;
	protected int m_DraftDays;
	protected int m_DeleteArmedAt;
	protected bool m_Loaded;
	protected EditBoxWidget m_EditHour;
	protected EditBoxWidget m_EditMinute;
	protected EditBoxWidget m_EditDuration;
	protected EditBoxWidget m_EditTransition;
	protected ButtonWidget m_BtnToggle;
	protected ButtonWidget m_BtnEveryDay;
	protected ButtonWidget m_BtnPrev;
	protected ButtonWidget m_BtnNext;
	protected ButtonWidget m_BtnSave;
	protected ButtonWidget m_BtnNew;
	protected ButtonWidget m_BtnDelete;
	protected ref array<ButtonWidget> m_DayButtons;
	protected ref VPPWeatherState m_State;

	void VPPWxScheduleView(MenuWeatherManager menu, Widget root)
	{
		m_Menu = menu;
		m_Root = root;
		m_Rows = new array<ref VPPWxListRow>;
		m_Entries = new array<ref VPPWeatherScheduleEntry>;
		m_PresetNames = new array<string>;
		m_DayButtons = new array<ButtonWidget>;
		m_Selected = -1;
		m_DraftDays = VPPWeatherScheduleEntry.EVERY_DAY;
		m_Spacer = root.FindAnyWidget("SpacerSchedule");
		m_EditHour = EditBoxWidget.Cast(root.FindAnyWidget("EditEntryHour"));
		m_EditMinute = EditBoxWidget.Cast(root.FindAnyWidget("EditEntryMinute"));
		m_EditDuration = EditBoxWidget.Cast(root.FindAnyWidget("EditEntryDuration"));
		m_EditTransition = EditBoxWidget.Cast(root.FindAnyWidget("EditEntryTransition"));
		m_BtnToggle = ButtonWidget.Cast(root.FindAnyWidget("BtnScheduleToggle"));
		m_BtnEveryDay = ButtonWidget.Cast(root.FindAnyWidget("BtnEveryDay"));
		m_BtnPrev = ButtonWidget.Cast(root.FindAnyWidget("BtnPickerPrev"));
		m_BtnNext = ButtonWidget.Cast(root.FindAnyWidget("BtnPickerNext"));
		m_BtnSave = ButtonWidget.Cast(root.FindAnyWidget("BtnSaveEntry"));
		m_BtnNew = ButtonWidget.Cast(root.FindAnyWidget("BtnNewEntry"));
		m_BtnDelete = ButtonWidget.Cast(root.FindAnyWidget("BtnDeleteEntry"));
		for (int day = 0; day < 7; day++)
		{
			string dayText = day.ToString();
			ButtonWidget dayButton = ButtonWidget.Cast(root.FindAnyWidget("BtnDay" + dayText));
			m_DayButtons.Insert(dayButton);
		}

		ImageWidget prevIcon = ImageWidget.Cast(root.FindAnyWidget("ImgPickerPrev"));
		ImageWidget nextIcon = ImageWidget.Cast(root.FindAnyWidget("ImgPickerNext"));
		if (prevIcon)
		{
			prevIcon.SetRotation(0, 0, 90, true);
		}

		if (nextIcon)
		{
			nextIcon.SetRotation(0, 0, -90, true);
		}

		VPPWxTabUtil.SetText(root, "TxtDurationUnit", "min");
		VPPWxTabUtil.SetText(root, "TxtEntryTransitionUnit", "s");
		RichTextWidget info = RichTextWidget.Cast(root.FindAnyWidget("TxtScheduleInfo"));
		if (info)
		{
			string infoText = VPPChangelogMarkup.ToRichText("#VSTR_WX_SCHEDULE_INFO");
			info.SetText(infoText);
		}

		LoadDraft(null);
	}

	void ApplyState(VPPWeatherState state)
	{
		m_State = state;
		m_PresetNames.Clear();
		foreach (VPPWeatherPreset preset : state.Presets)
		{
			m_PresetNames.Insert(preset.Name);
		}

		m_Enabled = state.ScheduleEnabled;
		m_Entries.Clear();
		foreach (VPPWeatherScheduleEntry entry : state.Schedule)
		{
			m_Entries.Insert(entry);
		}

		if (m_Selected >= m_Entries.Count())
		{
			m_Selected = -1;
		}

		Rebuild();
		if (!m_Loaded)
		{
			m_Loaded = true;
			LoadDraft(null);
		}

		RefreshStatus();
	}

	protected void Rebuild()
	{
		m_Rows.Clear();
		for (int index = 0; index < m_Entries.Count(); index++)
		{
			VPPWeatherScheduleEntry entry = m_Entries.Get(index);
			VPPWxListRow row = new VPPWxListRow(this, m_Spacer, VPPATUIConstants.WxScheduleRow, index);
			Widget rowRoot = row.GetRoot();
			if (rowRoot)
			{
				string clock = VPPWxTabUtil.ClockText(entry.Hour, entry.Minute);
				string presetName = VPPWxTabUtil.Localize(entry.Preset);
				string daysText = VPPWxTabUtil.DaysText(entry.Days);
				string durationText = VPPWxStyle.Duration(entry.DurationMin * 60);
				VPPWxTabUtil.SetText(rowRoot, "TxtEntryTime", clock);
				VPPWxTabUtil.SetText(rowRoot, "TxtEntryPresetName", presetName);
				VPPWxTabUtil.SetText(rowRoot, "TxtEntryDays", daysText);
				VPPWxTabUtil.SetText(rowRoot, "TxtEntryDuration", durationText);
				CheckBoxWidget check = CheckBoxWidget.Cast(rowRoot.FindAnyWidget("ChkEntryOn"));
				if (check)
				{
					check.SetChecked(entry.Enabled);
				}

				Widget activeChip = rowRoot.FindAnyWidget("ChipEntryActive");
				if (activeChip && m_State)
				{
					activeChip.Show(m_State.ScheduleActive == index);
				}

				ImageWidget icon = ImageWidget.Cast(rowRoot.FindAnyWidget("ImgEntryPreset"));
				string iconName = IconOfPreset(entry.Preset);
				VPPWxStyle.SetIcon(icon, iconName);
			}

			row.SetSelected(index == m_Selected);
			m_Rows.Insert(row);
		}

		Widget empty = m_Root.FindAnyWidget("TxtScheduleEmpty");
		if (empty)
		{
			empty.Show(m_Entries.Count() == 0);
		}

		if (m_Spacer)
		{
			m_Spacer.Update();
		}

		if (m_Menu)
		{
			m_Menu.TrackText(m_Spacer);
		}
	}

	protected string IconOfPreset(string name)
	{
		if (!m_State)
		{
			return "cloud";
		}

		foreach (VPPWeatherPreset preset : m_State.Presets)
		{
			if (preset.Name == name)
			{
				return preset.IconName;
			}
		}

		return "cloud";
	}

	//status line: off / paused in HOLD / running / next start
	protected void RefreshStatus()
	{
		string toggleKey = "#VSTR_WX_OFF";
		if (m_Enabled)
		{
			toggleKey = "#VSTR_WX_ON";
		}

		VPPWxTabUtil.SetText(m_Root, "TxtScheduleToggle", toggleKey);
		if (!m_State)
		{
			return;
		}

		string serverClock = VPPWxTabUtil.ClockText(m_State.ServerHour, m_State.ServerMinute);
		string status = "";
		if (!m_Enabled)
		{
			status = Widget.TranslateString("#VSTR_WX_SCHEDULE_OFF");
		}
		else if (m_State.Mode == VPPWeatherIds.MODE_HOLD)
		{
			status = Widget.TranslateString("#VSTR_WX_SCHEDULE_PAUSED");
		}
		else if (m_State.ScheduleActive >= 0 && m_State.ScheduleActive < m_Entries.Count())
		{
			VPPWeatherScheduleEntry running = m_Entries.Get(m_State.ScheduleActive);
			string runningName = VPPWxTabUtil.Localize(running.Preset);
			string left = VPPWxStyle.Duration(m_State.ScheduleActiveLeft);
			string runningFmt = Widget.TranslateString("#VSTR_WX_SCHEDULE_RUNNING");
			status = string.Format(runningFmt, runningName, left);
		}
		else
		{
			status = NextText();
		}

		string clockFmt = Widget.TranslateString("#VSTR_WX_SERVER_CLOCK");
		string clockText = string.Format(clockFmt, serverClock);
		VPPWxTabUtil.SetText(m_Root, "TxtScheduleStatus", clockText + "   " + status);
	}

	protected string NextText()
	{
		int nowMinutes = m_State.ServerHour * 60 + m_State.ServerMinute;
		int bestWait = 100000;
		int best = -1;
		for (int index = 0; index < m_Entries.Count(); index++)
		{
			VPPWeatherScheduleEntry entry = m_Entries.Get(index);
			if (!entry.Enabled)
			{
				continue;
			}

			int start = entry.Hour * 60 + entry.Minute;
			for (int ahead = 0; ahead < 8; ahead++)
			{
				int weekday = (m_State.ServerWeekday + ahead) % 7;
				int wait = ahead * 1440 + start - nowMinutes;
				if (wait <= 0 || !entry.OnDay(weekday))
				{
					continue;
				}

				if (wait < bestWait)
				{
					bestWait = wait;
					best = index;
				}

				break;
			}
		}

		if (best < 0)
		{
			return Widget.TranslateString("#VSTR_WX_SCHEDULE_NONE");
		}

		VPPWeatherScheduleEntry next = m_Entries.Get(best);
		string nextName = VPPWxTabUtil.Localize(next.Preset);
		string nextClock = VPPWxTabUtil.ClockText(next.Hour, next.Minute);
		string inText = VPPWxStyle.Duration(bestWait * 60);
		string nextFmt = Widget.TranslateString("#VSTR_WX_SCHEDULE_NEXT");
		return string.Format(nextFmt, nextName, nextClock, inText);
	}

	//fills the editor with an entry (or defaults for a new one)
	protected void LoadDraft(VPPWeatherScheduleEntry entry)
	{
		VPPWeatherScheduleEntry source = entry;
		if (!source)
		{
			source = new VPPWeatherScheduleEntry();
		}

		string hourText = VPPWxTabUtil.Two(source.Hour);
		string minuteText = VPPWxTabUtil.Two(source.Minute);
		string durationText = source.DurationMin.ToString();
		int transitionInt = Math.Round(source.Transition);
		string transitionText = transitionInt.ToString();
		if (m_EditHour)
		{
			m_EditHour.SetText(hourText);
		}

		if (m_EditMinute)
		{
			m_EditMinute.SetText(minuteText);
		}

		if (m_EditDuration)
		{
			m_EditDuration.SetText(durationText);
		}

		if (m_EditTransition)
		{
			m_EditTransition.SetText(transitionText);
		}

		m_DraftDays = source.Days;
		m_PickIndex = m_PresetNames.Find(source.Preset);
		if (m_PickIndex < 0)
		{
			m_PickIndex = 0;
		}

		RefreshDays();
		RefreshPicker();
		string deleteKey = "#VSTR_WX_DELETE_ENTRY";
		VPPWxTabUtil.SetText(m_Root, "TxtDeleteEntry", deleteKey);
		m_DeleteArmedAt = 0;
		if (m_BtnDelete)
		{
			m_BtnDelete.Show(entry != null);
		}
	}

	protected void RefreshDays()
	{
		for (int day = 0; day < m_DayButtons.Count(); day++)
		{
			ButtonWidget dayButton = m_DayButtons.Get(day);
			if (!dayButton)
			{
				continue;
			}

			int bit = 1 << day;
			bool on = (m_DraftDays & bit) != 0;
			string dayText = day.ToString();
			Widget indicator = dayButton.FindAnyWidget("IndDay" + dayText);
			TextWidget label = TextWidget.Cast(dayButton.FindAnyWidget("TxtDay" + dayText));
			if (indicator)
			{
				indicator.Show(on);
			}

			if (!label)
			{
				continue;
			}

			if (on)
			{
				label.SetColor(VPPWxStyle.Accent());
			}
			else
			{
				label.SetColor(VPPWxStyle.Muted());
			}
		}
	}

	protected void RefreshPicker()
	{
		string pickerText = "";
		if (m_PickIndex >= 0 && m_PickIndex < m_PresetNames.Count())
		{
			string pickedName = m_PresetNames.Get(m_PickIndex);
			pickerText = VPPWxTabUtil.Localize(pickedName);
		}

		VPPWxTabUtil.SetText(m_Root, "TxtPickerPreset", pickerText);
	}

	void OnRowClicked(int index, bool fromCheckbox)
	{
		if (index < 0 || index >= m_Entries.Count())
		{
			return;
		}

		VPPWeatherScheduleEntry entry = m_Entries.Get(index);
		if (fromCheckbox)
		{
			entry.Enabled = !entry.Enabled;
			SendSchedule();
			return;
		}

		m_Selected = index;
		foreach (VPPWxListRow row : m_Rows)
		{
			row.SetSelected(row.GetIndex() == index);
		}

		LoadDraft(entry);
	}

	protected void SendSchedule()
	{
		GetRPCManager().VSendRPC("RPC_WeatherManager", "SaveSchedule", new Param2<ref array<ref VPPWeatherScheduleEntry>, bool>(m_Entries, m_Enabled), true);
	}

	protected VPPWeatherScheduleEntry DraftEntry()
	{
		VPPWeatherScheduleEntry entry = new VPPWeatherScheduleEntry();
		float hour = VPPWxTabUtil.ReadNumber(m_EditHour);
		float minute = VPPWxTabUtil.ReadNumber(m_EditMinute);
		float duration = VPPWxTabUtil.ReadNumber(m_EditDuration);
		float transition = VPPWxTabUtil.ReadNumber(m_EditTransition);
		entry.Hour = Math.Round(hour);
		entry.Minute = Math.Round(minute);
		entry.DurationMin = Math.Round(duration);
		entry.Transition = transition;
		entry.Days = m_DraftDays;
		if (m_PickIndex >= 0 && m_PickIndex < m_PresetNames.Count())
		{
			entry.Preset = m_PresetNames.Get(m_PickIndex);
		}

		if (m_Selected >= 0 && m_Selected < m_Entries.Count())
		{
			VPPWeatherScheduleEntry current = m_Entries.Get(m_Selected);
			entry.Enabled = current.Enabled;
		}

		entry.Sanitize();
		return entry;
	}

	void Update()
	{
		if (m_DeleteArmedAt == 0)
		{
			return;
		}

		int now = GetGame().GetTime();
		if (now - m_DeleteArmedAt >= VPPWxTabUtil.CONFIRM_MS)
		{
			m_DeleteArmedAt = 0;
			VPPWxTabUtil.SetText(m_Root, "TxtDeleteEntry", "#VSTR_WX_DELETE_ENTRY");
		}
	}

	bool HandleClick(Widget w)
	{
		if (w == m_BtnToggle)
		{
			m_Enabled = !m_Enabled;
			SendSchedule();
			RefreshStatus();
			return true;
		}

		int dayIndex = m_DayButtons.Find(ButtonWidget.Cast(w));
		if (dayIndex > -1)
		{
			int bit = 1 << dayIndex;
			if ((m_DraftDays & bit) != 0)
			{
				m_DraftDays = m_DraftDays - bit;
			}
			else
			{
				m_DraftDays = m_DraftDays | bit;
			}

			RefreshDays();
			return true;
		}

		if (w == m_BtnEveryDay)
		{
			m_DraftDays = VPPWeatherScheduleEntry.EVERY_DAY;
			RefreshDays();
			return true;
		}

		if (w == m_BtnPrev || w == m_BtnNext)
		{
			int count = m_PresetNames.Count();
			if (count == 0)
			{
				return true;
			}

			int step = 1;
			if (w == m_BtnPrev)
			{
				step = -1;
			}

			m_PickIndex = (m_PickIndex + step + count) % count;
			RefreshPicker();
			return true;
		}

		if (w == m_BtnSave)
		{
			if (m_PresetNames.Count() == 0)
			{
				return true;
			}

			VPPWeatherScheduleEntry draft = DraftEntry();
			if (m_Selected >= 0 && m_Selected < m_Entries.Count())
			{
				m_Entries.Set(m_Selected, draft);
			}
			else
			{
				m_Entries.Insert(draft);
				m_Selected = m_Entries.Count() - 1;
			}

			SendSchedule();
			GetVPPUIManager().DisplayNotification("#VSTR_WX_SCHEDULE_SAVED");
			return true;
		}

		if (w == m_BtnNew)
		{
			m_Selected = -1;
			foreach (VPPWxListRow row : m_Rows)
			{
				row.SetSelected(false);
			}

			LoadDraft(null);
			return true;
		}

		if (w == m_BtnDelete)
		{
			if (m_Selected < 0 || m_Selected >= m_Entries.Count())
			{
				return true;
			}

			int now = GetGame().GetTime();
			if (m_DeleteArmedAt != 0 && now - m_DeleteArmedAt < VPPWxTabUtil.CONFIRM_MS)
			{
				m_Entries.Remove(m_Selected);
				m_Selected = -1;
				SendSchedule();
				LoadDraft(null);
				return true;
			}

			m_DeleteArmedAt = now;
			VPPWxTabUtil.SetText(m_Root, "TxtDeleteEntry", "#VSTR_PE_CONFIRM_CLICK");
			return true;
		}

		return false;
	}
};

//----------------------------------------------------------------------------------------------------- TIME
class VPPWxTimeView : VPPWxRowBase
{
	protected MenuWeatherManager m_Menu;
	protected Widget m_Root;
	protected Widget m_Spacer;
	protected ref array<ref VPPWxListRow> m_Rows;
	protected ref array<ref VPPTimePreset> m_Presets;
	protected ref VPPWxSlider m_Speed;
	protected ref array<ButtonWidget> m_QuickButtons;
	protected ref array<int> m_QuickHours;
	protected ref array<int> m_QuickMinutes;
	protected EditBoxWidget m_EditDay;
	protected EditBoxWidget m_EditMonth;
	protected EditBoxWidget m_EditYear;
	protected EditBoxWidget m_EditHour;
	protected EditBoxWidget m_EditMinute;
	protected EditBoxWidget m_EditName;
	protected ButtonWidget m_BtnApplyTime;
	protected ButtonWidget m_BtnApplySpeed;
	protected ButtonWidget m_BtnResetSpeed;
	protected ButtonWidget m_BtnApplyPreset;
	protected ButtonWidget m_BtnDeletePreset;
	protected ButtonWidget m_BtnSavePreset;
	protected string m_Selected;
	protected string m_Signature;
	protected int m_DeleteArmedAt;
	protected bool m_FieldsFilled;
	protected bool m_SpeedTouched;
	protected ref VPPWeatherState m_State;

	void VPPWxTimeView(MenuWeatherManager menu, Widget root)
	{
		m_Menu = menu;
		m_Root = root;
		m_Rows = new array<ref VPPWxListRow>;
		m_Presets = new array<ref VPPTimePreset>;
		m_QuickButtons = new array<ButtonWidget>;
		m_QuickHours = {5, 8, 12, 16, 19, 23};
		m_QuickMinutes = {0, 0, 0, 0, 30, 0};
		m_Spacer = root.FindAnyWidget("SpacerTimePresets");
		m_EditDay = EditBoxWidget.Cast(root.FindAnyWidget("EditTimeDay"));
		m_EditMonth = EditBoxWidget.Cast(root.FindAnyWidget("EditTimeMonth"));
		m_EditYear = EditBoxWidget.Cast(root.FindAnyWidget("EditTimeYear"));
		m_EditHour = EditBoxWidget.Cast(root.FindAnyWidget("EditTimeHour"));
		m_EditMinute = EditBoxWidget.Cast(root.FindAnyWidget("EditTimeMinute"));
		m_EditName = EditBoxWidget.Cast(root.FindAnyWidget("EditTimePresetName"));
		m_BtnApplyTime = ButtonWidget.Cast(root.FindAnyWidget("BtnApplyTime"));
		m_BtnApplySpeed = ButtonWidget.Cast(root.FindAnyWidget("BtnApplySpeed"));
		m_BtnResetSpeed = ButtonWidget.Cast(root.FindAnyWidget("BtnResetSpeed"));
		m_BtnApplyPreset = ButtonWidget.Cast(root.FindAnyWidget("BtnApplyTimePreset"));
		m_BtnDeletePreset = ButtonWidget.Cast(root.FindAnyWidget("BtnDeleteTimePreset"));
		m_BtnSavePreset = ButtonWidget.Cast(root.FindAnyWidget("BtnSaveTimePreset"));
		for (int quick = 0; quick < 6; quick++)
		{
			string quickText = quick.ToString();
			ButtonWidget quickButton = ButtonWidget.Cast(root.FindAnyWidget("BtnQuick" + quickText));
			m_QuickButtons.Insert(quickButton);
		}

		Widget host = root.FindAnyWidget("SpeedSliderHost");
		m_Speed = new VPPWxSlider(this, host, false, 0);
		m_Speed.SetRange(0.5, 64, 0.5);
		m_Speed.SetValue(1);
		RichTextWidget info = RichTextWidget.Cast(root.FindAnyWidget("TxtSpeedInfo"));
		if (info)
		{
			string infoText = VPPChangelogMarkup.ToRichText("#VSTR_WX_SPEED_NOTE");
			info.SetText(infoText);
		}

		RefreshPresetButtons();
	}

	void OnShow()
	{
		m_FieldsFilled = false;
		if (m_State)
		{
			FillFields();
		}
	}

	void ApplyState(VPPWeatherState state)
	{
		m_State = state;
		string clock = VPPWxTabUtil.ClockText(state.GameHour, state.GameMinute);
		VPPWxTabUtil.SetText(m_Root, "TxtClock", clock);
		string dayText = VPPWxTabUtil.Two(state.GameDay);
		string monthText = VPPWxTabUtil.Two(state.GameMonth);
		string yearText = state.GameYear.ToString();
		VPPWxTabUtil.SetText(m_Root, "TxtDate", dayText + " / " + monthText + " / " + yearText);
		string serverClock = VPPWxTabUtil.ClockText(state.ServerHour, state.ServerMinute);
		string weekdayKey = VPPWxTabUtil.DayKey(state.ServerWeekday);
		string weekday = Widget.TranslateString(weekdayKey);
		string clockFmt = Widget.TranslateString("#VSTR_WX_SERVER_CLOCK");
		string serverText = string.Format(clockFmt, serverClock);
		VPPWxTabUtil.SetText(m_Root, "TxtServerClock", serverText + " (" + weekday + ")");
		if (!m_FieldsFilled)
		{
			FillFields();
		}

		RefreshSpeed();
		m_Presets = state.TimePresets;
		string signature = "";
		foreach (VPPTimePreset preset : m_Presets)
		{
			string presetHour = preset.Hour.ToString();
			string presetMinute = preset.Minute.ToString();
			signature += preset.Name + presetHour + presetMinute + "|";
		}

		if (signature != m_Signature)
		{
			m_Signature = signature;
			Rebuild();
		}
	}

	protected void FillFields()
	{
		m_FieldsFilled = true;
		string dayText = m_State.GameDay.ToString();
		string monthText = m_State.GameMonth.ToString();
		string yearText = m_State.GameYear.ToString();
		string hourText = VPPWxTabUtil.Two(m_State.GameHour);
		string minuteText = VPPWxTabUtil.Two(m_State.GameMinute);
		VPPWxTabUtil.SetBox(m_EditDay, dayText);
		VPPWxTabUtil.SetBox(m_EditMonth, monthText);
		VPPWxTabUtil.SetBox(m_EditYear, yearText);
		VPPWxTabUtil.SetBox(m_EditHour, hourText);
		VPPWxTabUtil.SetBox(m_EditMinute, minuteText);
	}

	protected void RefreshSpeed()
	{
		float speed = m_State.TimeSpeed;
		if (!m_SpeedTouched)
		{
			if (speed > 0)
			{
				m_Speed.SetValue(speed);
			}
			else
			{
				m_Speed.SetValue(1);
			}
		}

		string valueText = Widget.TranslateString("#VSTR_WX_SPEED_CONFIG");
		if (m_SpeedTouched || speed > 0)
		{
			float shown = m_Speed.GetValue();
			string shownText = VPPWxStyle.Number(shown, VPPWxStyle.FMT_PLAIN);
			valueText = "x" + shownText;
		}

		VPPWxTabUtil.SetText(m_Root, "TxtSpeedValue", valueText);
	}

	protected void Rebuild()
	{
		m_Rows.Clear();
		for (int index = 0; index < m_Presets.Count(); index++)
		{
			VPPTimePreset preset = m_Presets.Get(index);
			VPPWxListRow row = new VPPWxListRow(this, m_Spacer, VPPATUIConstants.WxTimePresetRow, index);
			Widget rowRoot = row.GetRoot();
			if (rowRoot)
			{
				string clock = VPPWxTabUtil.ClockText(preset.Hour, preset.Minute);
				string dayText = VPPWxTabUtil.Two(preset.Day);
				string monthText = VPPWxTabUtil.Two(preset.Month);
				string yearText = preset.Year.ToString();
				VPPWxTabUtil.SetText(rowRoot, "TxtTimeName", preset.Name);
				VPPWxTabUtil.SetText(rowRoot, "TxtTimeValue", clock + "   " + dayText + " / " + monthText + " / " + yearText);
			}

			row.SetSelected(preset.Name == m_Selected);
			m_Rows.Insert(row);
		}

		Widget empty = m_Root.FindAnyWidget("TxtTimePresetsEmpty");
		if (empty)
		{
			empty.Show(m_Presets.Count() == 0);
		}

		if (m_Spacer)
		{
			m_Spacer.Update();
		}

		if (m_Menu)
		{
			m_Menu.TrackText(m_Spacer);
		}

		RefreshPresetButtons();
	}

	protected void RefreshPresetButtons()
	{
		bool selected = m_Selected != "";
		if (m_BtnApplyPreset)
		{
			m_BtnApplyPreset.Enable(selected);
		}

		if (m_BtnDeletePreset)
		{
			m_BtnDeletePreset.Show(selected);
		}
	}

	void OnRowClicked(int index)
	{
		if (index < 0 || index >= m_Presets.Count())
		{
			return;
		}

		VPPTimePreset preset = m_Presets.Get(index);
		m_Selected = preset.Name;
		foreach (VPPWxListRow row : m_Rows)
		{
			row.SetSelected(row.GetIndex() == index);
		}

		m_DeleteArmedAt = 0;
		VPPWxTabUtil.SetText(m_Root, "TxtDeleteTimePreset", "#VSTR_WX_DELETE_TIME_PRESET");
		RefreshPresetButtons();
	}

	protected VPPTimePreset ReadFields()
	{
		VPPTimePreset when = new VPPTimePreset();
		float day = VPPWxTabUtil.ReadNumber(m_EditDay);
		float month = VPPWxTabUtil.ReadNumber(m_EditMonth);
		float year = VPPWxTabUtil.ReadNumber(m_EditYear);
		float hour = VPPWxTabUtil.ReadNumber(m_EditHour);
		float minute = VPPWxTabUtil.ReadNumber(m_EditMinute);
		when.Day = Math.Round(day);
		when.Month = Math.Round(month);
		when.Year = Math.Round(year);
		when.Hour = Math.Round(hour);
		when.Minute = Math.Round(minute);
		when.Sanitize();
		return when;
	}

	protected void SendTime(int year, int month, int day, int hour, int minute)
	{
		GetRPCManager().VSendRPC("RPC_WeatherManager", "ApplyTime", new Param5<int, int, int, int, int>(year, month, day, hour, minute), true);
		m_FieldsFilled = false;
	}

	void Update()
	{
		if (m_Speed)
		{
			m_Speed.Update();
		}

		if (m_DeleteArmedAt == 0)
		{
			return;
		}

		int now = GetGame().GetTime();
		if (now - m_DeleteArmedAt >= VPPWxTabUtil.CONFIRM_MS)
		{
			m_DeleteArmedAt = 0;
			VPPWxTabUtil.SetText(m_Root, "TxtDeleteTimePreset", "#VSTR_WX_DELETE_TIME_PRESET");
		}
	}

	override void OnSliderChanged(VPPWxSlider slider, bool finished)
	{
		m_SpeedTouched = true;
		if (m_State)
		{
			RefreshSpeed();
		}
	}

	bool HandleClick(Widget w)
	{
		int quickIndex = m_QuickButtons.Find(ButtonWidget.Cast(w));
		if (quickIndex > -1 && m_State)
		{
			int quickHour = m_QuickHours.Get(quickIndex);
			int quickMinute = m_QuickMinutes.Get(quickIndex);
			SendTime(m_State.GameYear, m_State.GameMonth, m_State.GameDay, quickHour, quickMinute);
			return true;
		}

		if (w == m_BtnApplyTime)
		{
			VPPTimePreset when = ReadFields();
			SendTime(when.Year, when.Month, when.Day, when.Hour, when.Minute);
			return true;
		}

		if (w == m_BtnApplySpeed)
		{
			float speed = m_Speed.GetValue();
			GetRPCManager().VSendRPC("RPC_WeatherManager", "SetTimeSpeed", new Param1<float>(speed), true);
			m_SpeedTouched = false;
			return true;
		}

		if (w == m_BtnResetSpeed)
		{
			GetRPCManager().VSendRPC("RPC_WeatherManager", "SetTimeSpeed", new Param1<float>(-1), true);
			m_SpeedTouched = false;
			return true;
		}

		if (w == m_BtnApplyPreset)
		{
			if (m_Selected != "")
			{
				GetRPCManager().VSendRPC("RPC_WeatherManager", "ApplyTimePreset", new Param1<string>(m_Selected), true);
			}

			return true;
		}

		if (w == m_BtnDeletePreset)
		{
			if (m_Selected == "")
			{
				return true;
			}

			int now = GetGame().GetTime();
			if (m_DeleteArmedAt != 0 && now - m_DeleteArmedAt < VPPWxTabUtil.CONFIRM_MS)
			{
				GetRPCManager().VSendRPC("RPC_WeatherManager", "DeleteTimePreset", new Param1<string>(m_Selected), true);
				m_Selected = "";
				m_DeleteArmedAt = 0;
				VPPWxTabUtil.SetText(m_Root, "TxtDeleteTimePreset", "#VSTR_WX_DELETE_TIME_PRESET");
				RefreshPresetButtons();
				return true;
			}

			m_DeleteArmedAt = now;
			VPPWxTabUtil.SetText(m_Root, "TxtDeleteTimePreset", "#VSTR_PE_CONFIRM_CLICK");
			return true;
		}

		if (w == m_BtnSavePreset)
		{
			string name = VPPWxTabUtil.ReadName(m_EditName, "#VSTR_WX_PRESET_NAME_HINT");
			if (name.Length() < 2)
			{
				GetVPPUIManager().DisplayNotification("#VSTR_WX_NAME_SHORT");
				return true;
			}

			VPPTimePreset preset = ReadFields();
			preset.Name = name;
			GetRPCManager().VSendRPC("RPC_WeatherManager", "SaveTimePreset", new Param1<ref VPPTimePreset>(preset), true);
			m_Selected = name;
			if (m_EditName)
			{
				m_EditName.SetText("");
			}

			return true;
		}

		return false;
	}
};
