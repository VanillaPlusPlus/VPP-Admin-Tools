/*
	Weather Manager LIVE list rows. Rows only display and report edits; VPPWxLiveView owns the data.
*/
class VPPWxStyle
{
	const static int FMT_PERCENT = 0;
	const static int FMT_SPEED = 1;
	const static int FMT_DEGREES = 2;
	const static int FMT_SECONDS = 3;
	const static int FMT_METERS = 4;
	const static int FMT_MINUTES = 5;
	const static int FMT_PLAIN = 6;
	const static int FMT_DECIMAL = 7;

	static int Accent()
	{
		return ARGB(255, 232, 163, 61);
	}

	static int Muted()
	{
		return ARGB(255, 92, 97, 102);
	}

	static int TextPrimary()
	{
		return ARGB(255, 255, 255, 255);
	}

	static int TextSecondary()
	{
		return ARGB(255, 154, 160, 166);
	}

	static int Blue()
	{
		return ARGB(255, 96, 158, 235);
	}

	static int Green()
	{
		return ARGB(255, 102, 196, 106);
	}

	static int RowBg()
	{
		return ARGB(230, 27, 30, 34);
	}

	static int RowDirty()
	{
		return ARGB(240, 52, 44, 30);
	}

	static int RowHover()
	{
		return ARGB(240, 38, 43, 50);
	}

	static void SetIcon(ImageWidget image, string icon)
	{
		if (!image)
		{
			return;
		}

		image.LoadImageFile(0, "set:vpp_icons image:" + icon);
		image.SetImage(0);
	}

	static string Tr(string key)
	{
		return Widget.TranslateString(key);
	}

	//the number shown in a value box (no unit)
	static string Number(float value, int format)
	{
		if (format == FMT_PERCENT)
		{
			float percent = value * 100;
			int percentInt = Math.Round(percent);
			return percentInt.ToString();
		}

		if (format == FMT_SPEED)
		{
			float tenths = Math.Round(value * 10) / 10;
			return tenths.ToString();
		}

		if (format == FMT_PLAIN)
		{
			float plainTenths = Math.Round(value * 10) / 10;
			return plainTenths.ToString();
		}

		if (format == FMT_DECIMAL)
		{
			float thousandths = Math.Round(value * 1000) / 1000;
			return thousandths.ToString();
		}

		if (format == FMT_MINUTES)
		{
			float minutes = value / 60;
			float minutesRounded = Math.Round(minutes * 10) / 10;
			return minutesRounded.ToString();
		}

		int whole = Math.Round(value);
		return whole.ToString();
	}

	static string Unit(int format)
	{
		if (format == FMT_PLAIN || format == FMT_DECIMAL)
		{
			return "";
		}

		if (format == FMT_PERCENT)
		{
			return "%";
		}

		if (format == FMT_SPEED)
		{
			return "m/s";
		}

		if (format == FMT_DEGREES)
		{
			return "deg";
		}

		if (format == FMT_SECONDS)
		{
			return "s";
		}

		if (format == FMT_MINUTES)
		{
			return "min";
		}

		return "m";
	}

	static string WithUnit(float value, int format)
	{
		string number = Number(value, format);
		string unit = Unit(format);
		if (format == FMT_PERCENT || unit == "")
		{
			return number + unit;
		}

		return number + " " + unit;
	}

	//value box text back to the stored value (percent -> 0..1, minutes -> seconds)
	static float Parse(string text, int format, float fallback)
	{
		string clean = text.Trim();
		clean.Replace("%", "");
		clean.Replace(",", ".");
		if (clean == "")
		{
			return fallback;
		}

		float number = clean.ToFloat();
		if (format == FMT_PERCENT)
		{
			return number / 100;
		}

		if (format == FMT_MINUTES)
		{
			return number * 60;
		}

		return number;
	}

	static string Duration(float seconds)
	{
		int total = Math.Round(seconds);
		if (total < 0)
		{
			total = 0;
		}

		int hours = total / 3600;
		int minutes = (total % 3600) / 60;
		int secs = total % 60;
		string minutesText = minutes.ToString();
		string secsText = secs.ToString();
		if (hours > 0)
		{
			string hoursText = hours.ToString();
			return hoursText + "h " + minutesText + "m";
		}

		if (minutes > 0)
		{
			return minutesText + "m " + secsText + "s";
		}

		return secsText + "s";
	}

	//engine wind angle (radians) -> compass degrees the wind comes from (0 = north, 90 = east)
	static float FromDegrees(float angle)
	{
		vector toDir = Weather.AngleToWindDirection(angle);
		float toX = toDir[0];
		float toZ = toDir[2];
		float toDeg = Math.Atan2(toX, toZ) * Math.RAD2DEG;
		float fromDeg = toDeg + 180;
		return WrapDegrees(fromDeg);
	}

	static float AngleFromDegrees(float fromDeg)
	{
		float toDeg = fromDeg + 180;
		float toRad = toDeg * Math.DEG2RAD;
		float toX = Math.Sin(toRad);
		float toZ = Math.Cos(toRad);
		vector toDir = Vector(toX, 0, toZ);
		return Weather.WindDirectionToAngle(toDir);
	}

	static float WrapDegrees(float degrees)
	{
		float wrapped = degrees;
		while (wrapped < 0)
		{
			wrapped = wrapped + 360;
		}

		while (wrapped >= 360)
		{
			wrapped = wrapped - 360;
		}

		return wrapped;
	}

	static string CompassPoint(float fromDeg)
	{
		array<string> points = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
		float shifted = fromDeg + 22.5;
		float wrapped = WrapDegrees(shifted);
		int index = Math.Floor(wrapped / 45);
		index = Math.Clamp(index, 0, 7);
		return points.Get(index);
	}
};

class VPPWxSection : ScriptedWidgetEventHandler
{
	protected Managed m_View;
	protected Widget m_Root;
	protected ImageWidget m_Chevron;
	protected TextWidget m_Status;
	protected int m_SectionId;
	protected bool m_Collapsed;

	void VPPWxSection(Managed view, Widget parent, int sectionId, string titleKey, string icon)
	{
		m_View = view;
		m_SectionId = sectionId;
		m_Root = GetGame().GetWorkspace().CreateWidgets(VPPATUIConstants.WxSection, parent);
		if (!m_Root)
		{
			return;
		}

		TextWidget title = TextWidget.Cast(m_Root.FindAnyWidget("TxtSection"));
		ImageWidget sectionIcon = ImageWidget.Cast(m_Root.FindAnyWidget("ImgSection"));
		m_Status = TextWidget.Cast(m_Root.FindAnyWidget("TxtSectionStatus"));
		m_Chevron = ImageWidget.Cast(m_Root.FindAnyWidget("ImgSectionChevron"));
		if (title)
		{
			title.SetText(titleKey);
		}

		VPPWxStyle.SetIcon(sectionIcon, icon);
		SetCollapsed(true);
		m_Root.SetHandler(this);
	}

	void ~VPPWxSection()
	{
		if (m_Root)
		{
			m_Root.Unlink();
		}
	}

	int GetSectionId()
	{
		return m_SectionId;
	}

	bool IsCollapsed()
	{
		return m_Collapsed;
	}

	void SetCollapsed(bool state)
	{
		m_Collapsed = state;
		if (!m_Chevron)
		{
			return;
		}

		if (state)
		{
			m_Chevron.SetRotation(0, 0, -90, true);
		}
		else
		{
			m_Chevron.SetRotation(0, 0, 0, true);
		}
	}

	void SetStatus(string text)
	{
		if (m_Status)
		{
			m_Status.SetText(text);
		}
	}

	void Show(bool state)
	{
		if (m_Root)
		{
			m_Root.Show(state);
		}
	}

	override bool OnMouseButtonDown(Widget w, int x, int y, int button)
	{
		if (button != MouseState.LEFT)
		{
			return false;
		}

		VPPWxLiveView live = VPPWxLiveView.Cast(m_View);
		VPPWxDefaultsView defaults = VPPWxDefaultsView.Cast(m_View);
		if (live)
		{
			live.OnSectionClicked(m_SectionId);
		}
		else if (defaults)
		{
			defaults.OnSectionClicked(m_SectionId);
		}

		return true;
	}
};

//one controllable value: icon, name, live line, slider, typed value, optional compass, expand button
class VPPWxValueRow : VPPWxRowBase
{
	protected VPPWxLiveView m_View;
	protected Widget m_Root;
	protected Widget m_RowBg;
	protected TextWidget m_TxtSub;
	protected EditBoxWidget m_EditValue;
	protected TextWidget m_TxtUnit;
	protected ButtonWidget m_BtnMore;
	protected ImageWidget m_ImgMore;
	protected Widget m_Compass;
	protected ImageWidget m_CompassArrow;
	protected ref VPPWxSlider m_Slider;
	protected int m_Key;
	protected int m_SectionId;
	protected int m_Format;
	protected float m_Target;
	protected bool m_Dirty;
	protected bool m_Editable;
	protected bool m_Expanded;
	protected bool m_HasCompass;
	protected bool m_CompassDrag;
	protected bool m_Hover;
	protected bool m_Available;
	protected bool m_SkipCommit;

	void VPPWxValueRow(VPPWxLiveView view, Widget parent, int key, int sectionId, string labelKey, string icon, float minValue, float maxValue, float step, int format, bool compass = false)
	{
		m_View = view;
		m_Key = key;
		m_SectionId = sectionId;
		m_Format = format;
		m_Editable = true;
		m_Available = true;
		m_Root = GetGame().GetWorkspace().CreateWidgets(VPPATUIConstants.WxValueRow, parent);
		if (!m_Root)
		{
			return;
		}

		m_RowBg = m_Root.FindAnyWidget("RowBg");
		string subName = "TxtRowSub";
		string hostName = "SliderHost";
		if (compass)
		{
			subName = "TxtRowSubNarrow";
			hostName = "SliderHostNarrow";
			Widget wideSub = m_Root.FindAnyWidget("TxtRowSub");
			Widget wideHost = m_Root.FindAnyWidget("SliderHost");
			if (wideSub)
			{
				wideSub.Show(false);
			}

			if (wideHost)
			{
				wideHost.Show(false);
			}
		}

		m_TxtSub = TextWidget.Cast(m_Root.FindAnyWidget(subName));
		m_EditValue = EditBoxWidget.Cast(m_Root.FindAnyWidget("EditValue"));
		m_TxtUnit = TextWidget.Cast(m_Root.FindAnyWidget("TxtUnit"));
		m_BtnMore = ButtonWidget.Cast(m_Root.FindAnyWidget("BtnRowMore"));
		m_ImgMore = ImageWidget.Cast(m_Root.FindAnyWidget("ImgRowMore"));
		m_Compass = m_Root.FindAnyWidget("Compass");
		m_CompassArrow = ImageWidget.Cast(m_Root.FindAnyWidget("ImgCompassArrow"));
		TextWidget label = TextWidget.Cast(m_Root.FindAnyWidget("TxtRowLabel"));
		ImageWidget rowIcon = ImageWidget.Cast(m_Root.FindAnyWidget("ImgRow"));
		Widget host = m_Root.FindAnyWidget(hostName);
		if (host)
		{
			host.Show(true);
		}

		if (m_TxtSub)
		{
			m_TxtSub.Show(true);
		}

		if (label)
		{
			label.SetText(labelKey);
		}

		VPPWxStyle.SetIcon(rowIcon, icon);
		string unit = VPPWxStyle.Unit(format);
		if (m_TxtUnit)
		{
			m_TxtUnit.SetText(unit);
		}

		m_Slider = new VPPWxSlider(this, host, false, key);
		m_Slider.SetRange(minValue, maxValue, step);
		if (compass)
		{
			EnableCompass();
		}

		SetExpanded(false);
		UpdateLook();
		m_Root.SetHandler(this);
	}

	void ~VPPWxValueRow()
	{
		if (m_Root)
		{
			m_Root.Unlink();
		}
	}

	int GetKey()
	{
		return m_Key;
	}

	int GetSectionId()
	{
		return m_SectionId;
	}

	bool IsDirty()
	{
		return m_Dirty;
	}

	bool IsExpanded()
	{
		return m_Expanded;
	}

	float GetTarget()
	{
		return m_Target;
	}

	void EnableCompass()
	{
		m_HasCompass = true;
		if (m_Compass)
		{
			m_Compass.Show(true);
		}
	}

	void Show(bool state)
	{
		if (m_Root)
		{
			m_Root.Show(state);
		}
	}

	void SetAvailable(bool state)
	{
		m_Available = state;
	}

	bool IsAvailable()
	{
		return m_Available;
	}

	void SetEditable(bool state)
	{
		m_Editable = state;
		m_Slider.SetEnabled(state);
		if (m_EditValue)
		{
			m_EditValue.Enable(state);
		}

		if (!state)
		{
			m_Dirty = false;
		}

		UpdateLook();
	}

	void SetRange(float minValue, float maxValue, float step)
	{
		m_Slider.SetRange(minValue, maxValue, step);
	}

	void SetExpanded(bool state)
	{
		m_Expanded = state;
		if (!m_ImgMore)
		{
			return;
		}

		if (state)
		{
			m_ImgMore.SetRotation(0, 0, 180, true);
		}
		else
		{
			m_ImgMore.SetRotation(0, 0, 0, true);
		}
	}

	void ShowMoreButton(bool state)
	{
		if (m_BtnMore)
		{
			m_BtnMore.Show(state);
		}
	}

	//server values; the target follows the server until the admin edits it
	void SetLive(float actual, float target, bool showActual, string subText)
	{
		m_Slider.SetActual(actual, showActual);
		if (!m_Dirty)
		{
			m_Target = target;
			m_Slider.SetValue(target);
			RefreshValueText();
		}

		if (m_TxtSub)
		{
			m_TxtSub.SetText(subText);
		}

		if (m_HasCompass)
		{
			UpdateCompass();
		}
	}

	void SetBand(float low, float high, bool show)
	{
		m_Slider.SetBand(low, high, show);
	}

	void ClearDirty()
	{
		m_Dirty = false;
		UpdateLook();
	}

	protected void SetTarget(float value, bool fromSlider)
	{
		if (!m_Editable)
		{
			return;
		}

		m_Target = value;
		if (!fromSlider)
		{
			m_Slider.SetValue(value);
			m_Target = m_Slider.GetValue();
		}

		m_Dirty = true;
		RefreshValueText();
		if (m_HasCompass)
		{
			UpdateCompass();
		}

		UpdateLook();
		if (m_View)
		{
			m_View.OnRowEdited(this);
		}
	}

	protected void RefreshValueText()
	{
		if (!m_EditValue)
		{
			return;
		}

		Widget focused = GetFocus();
		if (focused == m_EditValue)
		{
			return;
		}

		string number = VPPWxStyle.Number(m_Target, m_Format);
		m_EditValue.SetText(number);
	}

	protected void UpdateCompass()
	{
		if (!m_CompassArrow)
		{
			return;
		}

		float toDeg = m_Target + 180;
		float wrapped = VPPWxStyle.WrapDegrees(toDeg);
		m_CompassArrow.SetRotation(0, 0, wrapped, true);
	}

	protected void UpdateLook()
	{
		if (!m_RowBg)
		{
			return;
		}

		if (m_Dirty)
		{
			m_RowBg.SetColor(VPPWxStyle.RowDirty());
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

	void Update()
	{
		if (!m_Root || !m_Root.IsVisibleHierarchy())
		{
			return;
		}

		m_Slider.Update();
		if (m_CompassDrag)
		{
			PollCompass();
		}
	}

	protected void PollCompass()
	{
		int mouseState = GetMouseState(MouseState.LEFT);
		if ((mouseState & MB_PRESSED_MASK) == 0)
		{
			m_CompassDrag = false;
			return;
		}

		float centerX;
		float centerY;
		float compassW;
		float compassH;
		m_Compass.GetScreenPos(centerX, centerY);
		m_Compass.GetScreenSize(compassW, compassH);
		centerX = centerX + compassW * 0.5;
		centerY = centerY + compassH * 0.5;
		int mouseX;
		int mouseY;
		GetMousePos(mouseX, mouseY);
		float dx = mouseX - centerX;
		float dy = centerY - mouseY;
		if (Math.AbsFloat(dx) < 2 && Math.AbsFloat(dy) < 2)
		{
			return;
		}

		float toDeg = Math.Atan2(dx, dy) * Math.RAD2DEG;
		float fromDeg = VPPWxStyle.WrapDegrees(toDeg + 180);
		float rounded = Math.Round(fromDeg);
		SetTarget(rounded, false);
	}

	override void OnSliderChanged(VPPWxSlider slider, bool finished)
	{
		ReleaseValueBox();
		float value = slider.GetValue();
		SetTarget(value, true);
	}

	//the slider wins over half-typed text: drop the box focus without committing it, so the box can refresh
	protected void ReleaseValueBox()
	{
		Widget focused = GetFocus();
		if (!m_EditValue || focused != m_EditValue)
		{
			return;
		}

		float sliderValue = m_Slider.GetValue();
		string number = VPPWxStyle.Number(sliderValue, m_Format);
		m_EditValue.SetText(number);
		m_SkipCommit = true;
		SetFocus(null);
		m_SkipCommit = false;
	}

	override bool OnMouseButtonDown(Widget w, int x, int y, int button)
	{
		if (button != MouseState.LEFT)
		{
			return false;
		}

		if (w == m_Compass && m_Editable)
		{
			m_CompassDrag = true;
			return true;
		}

		return false;
	}

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (w == m_BtnMore)
		{
			if (m_View)
			{
				m_View.OnRowExpandClicked(this);
			}

			return true;
		}

		return false;
	}

	override bool OnChange(Widget w, int x, int y, bool finished)
	{
		if (w != m_EditValue || !finished)
		{
			return false;
		}

		CommitText();
		return true;
	}

	override bool OnFocusLost(Widget w, int x, int y)
	{
		if (w == m_EditValue && !m_SkipCommit)
		{
			CommitText();
		}

		return false;
	}

	protected void CommitText()
	{
		if (!m_EditValue)
		{
			return;
		}

		string typed = m_EditValue.GetText();
		float parsed = VPPWxStyle.Parse(typed, m_Format, m_Target);
		if (m_Format == VPPWxStyle.FMT_DEGREES)
		{
			parsed = VPPWxStyle.WrapDegrees(parsed);
		}

		if (parsed != m_Target)
		{
			SetTarget(parsed, false);
		}

		SetFocus(null);
		RefreshValueText();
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

//advanced line under a value row: one or two handles, an optional checkbox, a value text
class VPPWxSubRow : VPPWxRowBase
{
	protected Managed m_View;
	protected Widget m_Root;
	protected TextWidget m_TxtValue;
	protected CheckBoxWidget m_Check;
	protected ref VPPWxSlider m_Slider;
	protected int m_SubKey;
	protected int m_ParentKey;
	protected int m_Format;
	protected bool m_Dual;
	protected bool m_HasCheck;
	protected bool m_Editable;

	void VPPWxSubRow(Managed view, Widget parent, int parentKey, int subKey, string labelKey, bool dual, bool hasCheck, float minValue, float maxValue, float step, int format)
	{
		m_View = view;
		m_ParentKey = parentKey;
		m_SubKey = subKey;
		m_Dual = dual;
		m_HasCheck = hasCheck;
		m_Format = format;
		m_Editable = true;
		m_Root = GetGame().GetWorkspace().CreateWidgets(VPPATUIConstants.WxSubRow, parent);
		if (!m_Root)
		{
			return;
		}

		TextWidget label = TextWidget.Cast(m_Root.FindAnyWidget("TxtSubLabel"));
		m_TxtValue = TextWidget.Cast(m_Root.FindAnyWidget("TxtSubValue"));
		m_Check = CheckBoxWidget.Cast(m_Root.FindAnyWidget("ChkSub"));
		Widget host = m_Root.FindAnyWidget("SliderHost");
		if (label)
		{
			label.SetText(labelKey);
		}

		if (m_Check)
		{
			m_Check.Show(hasCheck);
		}

		m_Slider = new VPPWxSlider(this, host, dual, subKey);
		m_Slider.SetRange(minValue, maxValue, step);
		m_Root.SetHandler(this);
		m_Root.Show(false);
	}

	void ~VPPWxSubRow()
	{
		if (m_Root)
		{
			m_Root.Unlink();
		}
	}

	int GetSubKey()
	{
		return m_SubKey;
	}

	int GetParentKey()
	{
		return m_ParentKey;
	}

	void Show(bool state)
	{
		if (m_Root)
		{
			m_Root.Show(state);
		}
	}

	void SetEditable(bool state)
	{
		m_Editable = state;
		m_Slider.SetEnabled(state);
		if (m_Check)
		{
			m_Check.Enable(state);
		}
	}

	void SetValues(float low, float high, bool checked)
	{
		if (m_Slider.IsDragging())
		{
			return;
		}

		if (m_Dual)
		{
			m_Slider.SetPair(low, high);
		}
		else
		{
			m_Slider.SetValue(low);
		}

		if (m_Check)
		{
			m_Check.SetChecked(checked);
		}

		RefreshText();
	}

	float GetLow()
	{
		return m_Slider.GetLow();
	}

	float GetHigh()
	{
		return m_Slider.GetHigh();
	}

	bool IsChecked()
	{
		if (!m_Check)
		{
			return false;
		}

		return m_Check.IsChecked();
	}

	protected void RefreshText()
	{
		if (!m_TxtValue)
		{
			return;
		}

		string lowText = VPPWxStyle.WithUnit(m_Slider.GetLow(), m_Format);
		if (!m_Dual)
		{
			m_TxtValue.SetText(lowText);
			return;
		}

		//one unit for the pair: "-180 .. 180 deg", "20 .. 60%"
		float low = m_Slider.GetLow();
		float high = m_Slider.GetHigh();
		string lowNumber = VPPWxStyle.Number(low, m_Format);
		string highText = VPPWxStyle.WithUnit(high, m_Format);
		m_TxtValue.SetText(lowNumber + " .. " + highText);
	}

	void Update()
	{
		if (!m_Root || !m_Root.IsVisibleHierarchy())
		{
			return;
		}

		m_Slider.Update();
	}

	protected void NotifyEdited()
	{
		VPPWxLiveView live = VPPWxLiveView.Cast(m_View);
		VPPWxDefaultsView defaults = VPPWxDefaultsView.Cast(m_View);
		if (live)
		{
			live.OnSubRowEdited(this);
		}
		else if (defaults)
		{
			defaults.OnSubRowEdited(this);
		}
	}

	override void OnSliderChanged(VPPWxSlider slider, bool finished)
	{
		RefreshText();
		NotifyEdited();
	}

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (w != m_Check || !m_Editable)
		{
			return false;
		}

		NotifyEdited();

		return true;
	}
};

//per-row transition and hold override under an expanded value row
class VPPWxTimingRow : ScriptedWidgetEventHandler
{
	protected Widget m_Root;
	protected EditBoxWidget m_EditTransition;
	protected EditBoxWidget m_EditHold;
	protected Widget m_HoldLabel;
	protected Widget m_HoldBox;
	protected int m_ParentKey;

	void VPPWxTimingRow(Widget parent, int parentKey)
	{
		m_ParentKey = parentKey;
		m_Root = GetGame().GetWorkspace().CreateWidgets(VPPATUIConstants.WxTimingRow, parent);
		if (!m_Root)
		{
			return;
		}

		m_EditTransition = EditBoxWidget.Cast(m_Root.FindAnyWidget("EditRowTransition"));
		m_EditHold = EditBoxWidget.Cast(m_Root.FindAnyWidget("EditRowHold"));
		m_HoldLabel = m_Root.FindAnyWidget("TxtTimingHold");
		m_HoldBox = m_Root.FindAnyWidget("TimingHoldBox");
		TextWidget transitionUnit = TextWidget.Cast(m_Root.FindAnyWidget("TxtRowTransitionUnit"));
		TextWidget holdUnit = TextWidget.Cast(m_Root.FindAnyWidget("TxtRowHoldUnit"));
		if (transitionUnit)
		{
			transitionUnit.SetText("s");
		}

		if (holdUnit)
		{
			holdUnit.SetText("min");
		}

		m_Root.SetHandler(this);
		m_Root.Show(false);
	}

	void ~VPPWxTimingRow()
	{
		if (m_Root)
		{
			m_Root.Unlink();
		}
	}

	int GetParentKey()
	{
		return m_ParentKey;
	}

	void Show(bool state)
	{
		if (m_Root)
		{
			m_Root.Show(state);
		}
	}

	void ShowHold(bool state)
	{
		if (m_HoldLabel)
		{
			m_HoldLabel.Show(state);
		}

		if (m_HoldBox)
		{
			m_HoldBox.Show(state);
		}
	}

	//-1 when the box is empty (use the rail default)
	float GetTransition()
	{
		return ReadBox(m_EditTransition, 1);
	}

	float GetHoldSeconds()
	{
		return ReadBox(m_EditHold, 60);
	}

	void Clear()
	{
		if (m_EditTransition)
		{
			m_EditTransition.SetText("");
		}

		if (m_EditHold)
		{
			m_EditHold.SetText("");
		}
	}

	protected float ReadBox(EditBoxWidget box, float multiplier)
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

		float value = clean.ToFloat();
		if (value < 0)
		{
			return -1;
		}

		return value * multiplier;
	}
};

class VPPWxSandstormRow : ScriptedWidgetEventHandler
{
	protected VPPWxLiveView m_View;
	protected Widget m_Root;
	protected TextWidget m_TxtStatus;
	protected TextWidget m_TxtButton;
	protected ButtonWidget m_BtnStorm;
	protected EditBoxWidget m_EditFade;
	protected bool m_Active;

	void VPPWxSandstormRow(VPPWxLiveView view, Widget parent)
	{
		m_View = view;
		m_Root = GetGame().GetWorkspace().CreateWidgets(VPPATUIConstants.WxSandstormRow, parent);
		if (!m_Root)
		{
			return;
		}

		m_TxtStatus = TextWidget.Cast(m_Root.FindAnyWidget("TxtStormStatus"));
		m_TxtButton = TextWidget.Cast(m_Root.FindAnyWidget("TxtBtnStorm"));
		m_BtnStorm = ButtonWidget.Cast(m_Root.FindAnyWidget("BtnStorm"));
		m_EditFade = EditBoxWidget.Cast(m_Root.FindAnyWidget("EditFade"));
		TextWidget fadeUnit = TextWidget.Cast(m_Root.FindAnyWidget("TxtFadeUnit"));
		if (fadeUnit)
		{
			fadeUnit.SetText("s");
		}

		if (m_EditFade)
		{
			m_EditFade.SetText("60");
		}

		m_Root.SetHandler(this);
	}

	void ~VPPWxSandstormRow()
	{
		if (m_Root)
		{
			m_Root.Unlink();
		}
	}

	void Show(bool state)
	{
		if (m_Root)
		{
			m_Root.Show(state);
		}
	}

	void SetState(bool active, float magnitude, float remaining, bool canUse)
	{
		m_Active = active;
		if (m_TxtButton)
		{
			if (active)
			{
				m_TxtButton.SetText("#VSTR_WX_STOP");
			}
			else
			{
				m_TxtButton.SetText("#VSTR_WX_START");
			}
		}

		if (m_BtnStorm)
		{
			m_BtnStorm.Enable(canUse);
		}

		if (!m_TxtStatus)
		{
			return;
		}

		if (!active)
		{
			m_TxtStatus.SetText("#VSTR_WX_SANDSTORM_IDLE");
			return;
		}

		string strength = VPPWxStyle.WithUnit(magnitude, VPPWxStyle.FMT_PERCENT);
		string left = VPPWxStyle.Duration(remaining);
		string statusFmt = VPPWxStyle.Tr("#VSTR_WX_SANDSTORM_ACTIVE");
		m_TxtStatus.SetText(string.Format(statusFmt, strength, left));
	}

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (w != m_BtnStorm || !m_View)
		{
			return false;
		}

		float fade = 60;
		if (m_EditFade)
		{
			string typed = m_EditFade.GetText();
			fade = typed.ToFloat();
		}

		bool start = !m_Active;
		m_View.OnSandstormClicked(start, fade);
		return true;
	}
};
