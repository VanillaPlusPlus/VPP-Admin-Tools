/*
	Permissions Editor list rows. Each row owns its prefab and reports clicks to MenuPermissionsEditor; the menu
	keeps all state. Checkboxes are toggled by the engine, rows only read IsChecked() afterwards.
*/
class VPPPermStyle
{
	const static int CONFIRM_MS = 3000;

	static int RowBg()
	{
		return ARGB(230, 27, 30, 34);
	}

	static int RowHover()
	{
		return ARGB(240, 38, 43, 50);
	}

	static int RowSelected()
	{
		return ARGB(255, 47, 54, 66);
	}

	static int PermRowBg()
	{
		return ARGB(140, 27, 30, 34);
	}

	static int PermRowHover()
	{
		return ARGB(210, 38, 43, 50);
	}

	static int CategoryBg()
	{
		return ARGB(242, 10, 11, 12);
	}

	static int CategoryHover()
	{
		return ARGB(255, 24, 27, 31);
	}

	static int TextPrimary()
	{
		return ARGB(255, 255, 255, 255);
	}

	static int TextSecondary()
	{
		return ARGB(255, 154, 160, 166);
	}

	static int TextMuted()
	{
		return ARGB(255, 92, 97, 102);
	}

	static int AccentOrange()
	{
		return ARGB(255, 232, 163, 61);
	}

	static int Blue()
	{
		return ARGB(255, 96, 158, 235);
	}

	static int Green()
	{
		return ARGB(255, 102, 196, 106);
	}

	static int Red()
	{
		return ARGB(255, 224, 96, 96);
	}

	static int TintOrange()
	{
		return ARGB(41, 232, 163, 61);
	}

	static int TintBlue()
	{
		return ARGB(41, 61, 125, 214);
	}

	static string Localize(string text)
	{
		if (text.IndexOf("#") == 0)
			return Widget.TranslateString(text);

		return text;
	}

	static string Lower(string text)
	{
		string lower = text;
		lower.ToLower();
		return lower;
	}

	static void SetIcon(ImageWidget image, string icon)
	{
		if (!image)
			return;

		image.LoadImageFile(0, "set:vpp_icons image:" + icon);
		image.SetImage(0);
	}
};

class VPPPermFitEntry : Managed
{
	TextWidget Target;
	int State;
	int MeasuredWidth;
	int BaseSize;
	int FitSize;
	int FitWidth;
	bool Shrunk;
	bool Fresh;

	void VPPPermFitEntry(TextWidget target)
	{
		Target = target;
		Fresh = true;
	}
};

/*
	Keeps single-line labels inside their box: a label whose text is wider than the widget is shrunk until it fits.
	Sizes are found by measuring (GetTextSize and GetScreenSize are both screen pixels), so the scaled panel ratio
	does not matter. When the text of a shrunk label changes, it goes back to its own size and is measured again.
*/
class VPPPermTextFit : Managed
{
	const static int STATE_IDLE = 0;
	const static int STATE_PROBE = 1;
	const static int STATE_VERIFY = 2;
	const static int PROBE_SIZE = 20;
	const static int MIN_SIZE = 9;
	const static float FIT = 0.94;
	const static float RECHECK_S = 0.25;

	protected ref array<ref VPPPermFitEntry> m_Entries;
	protected float m_Accum;

	void VPPPermTextFit()
	{
		m_Entries = new array<ref VPPPermFitEntry>;
	}

	void AddTree(Widget root)
	{
		if (!root)
		{
			return;
		}

		array<Widget> pending = new array<Widget>;
		pending.Insert(root);
		while (pending.Count() > 0)
		{
			int last = pending.Count() - 1;
			Widget current = pending.Get(last);
			pending.Remove(last);
			if (!current)
			{
				continue;
			}

			TextWidget label = TextWidget.Cast(current);
			RichTextWidget rich = RichTextWidget.Cast(current);
			if (label && !rich)
			{
				m_Entries.Insert(new VPPPermFitEntry(label));
			}

			Widget child = current.GetChildren();
			while (child)
			{
				pending.Insert(child);
				child = child.GetSibling();
			}
		}
	}

	void Tick(float timeslice)
	{
		m_Accum += timeslice;
		bool full = false;
		if (m_Accum >= RECHECK_S)
		{
			full = true;
			m_Accum = 0;
		}

		for (int i = m_Entries.Count() - 1; i >= 0; i--)
		{
			VPPPermFitEntry entry = m_Entries.Get(i);
			if (!entry || !entry.Target)
			{
				m_Entries.Remove(i);
				continue;
			}

			if (entry.State == STATE_IDLE && !full && !entry.Fresh)
			{
				continue;
			}

			if (!entry.Target.IsVisibleHierarchy())
			{
				continue;
			}

			MeasureEntry(entry);
		}
	}

	protected void MeasureEntry(VPPPermFitEntry entry)
	{
		int textW = 0;
		int textH = 0;
		float boxW = 0;
		float boxH = 0;
		entry.Target.GetTextSize(textW, textH);
		entry.Target.GetScreenSize(boxW, boxH);
		if (textW <= 0 || boxW <= 1)
		{
			return;
		}

		entry.Fresh = false;
		float limit = boxW * FIT;
		float textF = textW;
		if (entry.State == STATE_PROBE)
		{
			float probe = PROBE_SIZE;
			float measured = entry.MeasuredWidth;
			float baseF = probe * measured / textF;
			float fitF = probe * limit / textF;
			int baseSize = Math.Round(baseF);
			int fitSize = Math.Floor(fitF);
			if (fitSize >= baseSize)
			{
				fitSize = baseSize - 1;
			}

			if (fitSize < MIN_SIZE)
			{
				fitSize = MIN_SIZE;
			}

			entry.BaseSize = baseSize;
			entry.FitSize = fitSize;
			entry.Target.SetTextExactSize(fitSize);
			entry.Target.Update();
			entry.State = STATE_VERIFY;
			return;
		}

		if (entry.State == STATE_VERIFY)
		{
			if (textF > limit && entry.FitSize > MIN_SIZE)
			{
				entry.FitSize = entry.FitSize - 1;
				entry.Target.SetTextExactSize(entry.FitSize);
				entry.Target.Update();
				return;
			}

			entry.FitWidth = textW;
			entry.Shrunk = true;
			entry.State = STATE_IDLE;
			return;
		}

		if (entry.Shrunk)
		{
			int drift = textW - entry.FitWidth;
			if (drift > 1 || drift < -1)
			{
				entry.Target.SetTextExactSize(entry.BaseSize);
				entry.Target.Update();
				entry.Shrunk = false;
				entry.Fresh = true;
			}

			return;
		}

		if (textF <= limit)
		{
			return;
		}

		entry.MeasuredWidth = textW;
		entry.Target.SetTextExactSize(PROBE_SIZE);
		entry.Target.Update();
		entry.State = STATE_PROBE;
	}
};

class VPPPermGroupRow : ScriptedWidgetEventHandler
{
	protected MenuPermissionsEditor m_Owner;
	protected Widget m_Root;
	protected Widget m_RowBg;
	protected Widget m_SelBar;
	protected TextWidget m_TxtName;
	protected string m_GroupName;
	protected bool m_Selected;
	protected bool m_Hover;

	void VPPPermGroupRow(MenuPermissionsEditor owner, Widget parent, string groupName, int level, int members, int perms, bool locked, bool isMine)
	{
		m_Owner = owner;
		m_GroupName = groupName;
		m_Root = GetGame().GetWorkspace().CreateWidgets(VPPATUIConstants.PermGroupRow, parent);
		if (!m_Root)
			return;

		m_RowBg = m_Root.FindAnyWidget("RowBg");
		m_SelBar = m_Root.FindAnyWidget("SelBar");
		m_TxtName = TextWidget.Cast(m_Root.FindAnyWidget("TxtGroupRowName"));
		TextWidget metaText = TextWidget.Cast(m_Root.FindAnyWidget("TxtGroupRowMeta"));
		TextWidget rankText = TextWidget.Cast(m_Root.FindAnyWidget("TxtGroupRowRank"));
		Widget lockIcon = m_Root.FindAnyWidget("ImgGroupRowLock");
		Widget youChip = m_Root.FindAnyWidget("ChipGroupRowYou");

		string levelStr = level.ToString();
		string membersStr = members.ToString();
		string permsStr = perms.ToString();
		string rankFmt = Widget.TranslateString("#VSTR_PE_CHIP_RANK");
		string metaFmt = Widget.TranslateString("#VSTR_PE_GROUP_META");
		if (m_TxtName)
			m_TxtName.SetText(groupName);

		if (rankText)
			rankText.SetText(string.Format(rankFmt, levelStr));

		if (metaText)
			metaText.SetText(string.Format(metaFmt, membersStr, permsStr));

		if (lockIcon)
			lockIcon.Show(locked);

		if (youChip)
			youChip.Show(isMine);

		UpdateLook();
		if (m_Owner)
			m_Owner.TrackText(m_Root);

		m_Root.SetHandler(this);
	}

	void ~VPPPermGroupRow()
	{
		if (m_Root)
			m_Root.Unlink();
	}

	string GetGroupName()
	{
		return m_GroupName;
	}

	void SetSelected(bool state)
	{
		m_Selected = state;
		UpdateLook();
	}

	protected void UpdateLook()
	{
		if (m_RowBg)
		{
			if (m_Selected)
				m_RowBg.SetColor(VPPPermStyle.RowSelected());
			else if (m_Hover)
				m_RowBg.SetColor(VPPPermStyle.RowHover());
			else
				m_RowBg.SetColor(VPPPermStyle.RowBg());
		}

		if (m_SelBar)
			m_SelBar.Show(m_Selected);
	}

	override bool OnMouseButtonDown(Widget w, int x, int y, int button)
	{
		if (button != MouseState.LEFT)
			return false;

		if (m_Owner)
			m_Owner.OnGroupRowClicked(m_GroupName);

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

class VPPPermCategoryRow : ScriptedWidgetEventHandler
{
	protected MenuPermissionsEditor m_Owner;
	protected Widget m_Root;
	protected Widget m_RowBg;
	protected CheckBoxWidget m_Check;
	protected ImageWidget m_Chevron;
	protected TextWidget m_TxtCount;
	protected string m_CategoryKey;
	protected string m_TitleLower;

	void VPPPermCategoryRow(MenuPermissionsEditor owner, Widget parent, VPPPermCategory cat)
	{
		m_Owner = owner;
		m_CategoryKey = cat.Key;
		m_Root = GetGame().GetWorkspace().CreateWidgets(VPPATUIConstants.PermCategoryRow, parent);
		if (!m_Root)
			return;

		m_RowBg = m_Root.FindAnyWidget("RowBg");
		m_Check = CheckBoxWidget.Cast(m_Root.FindAnyWidget("ChkCategory"));
		m_Chevron = ImageWidget.Cast(m_Root.FindAnyWidget("ImgCatChevron"));
		m_TxtCount = TextWidget.Cast(m_Root.FindAnyWidget("TxtCatCount"));
		TextWidget nameText = TextWidget.Cast(m_Root.FindAnyWidget("TxtCatName"));
		TextWidget descText = TextWidget.Cast(m_Root.FindAnyWidget("TxtCatDesc"));
		ImageWidget catIcon = ImageWidget.Cast(m_Root.FindAnyWidget("ImgCatIcon"));

		string title = VPPPermStyle.Localize(cat.Title);
		string desc = VPPPermStyle.Localize(cat.Desc);
		m_TitleLower = VPPPermStyle.Lower(title);
		if (nameText)
			nameText.SetText(title);

		if (descText)
			descText.SetText(desc);

		if (cat.HudImage != "" && catIcon)
		{
			catIcon.LoadImageFile(0, cat.HudImage);
			catIcon.SetImage(0);
		}
		else
		{
			VPPPermStyle.SetIcon(catIcon, cat.IconName);
		}

		if (m_RowBg)
			m_RowBg.SetColor(VPPPermStyle.CategoryBg());

		if (m_Owner)
			m_Owner.TrackText(m_Root);

		m_Root.SetHandler(this);
	}

	void ~VPPPermCategoryRow()
	{
		if (m_Root)
			m_Root.Unlink();
	}

	string GetCategoryKey()
	{
		return m_CategoryKey;
	}

	string GetTitleLower()
	{
		return m_TitleLower;
	}

	void Show(bool state)
	{
		if (m_Root)
			m_Root.Show(state);
	}

	void SetCollapsed(bool collapsed)
	{
		if (!m_Chevron)
			return;

		if (collapsed)
			m_Chevron.SetRotation(0, 0, -90, true);
		else
			m_Chevron.SetRotation(0, 0, 0, true);
	}

	void SetCounts(int granted, int total, bool editable)
	{
		if (m_Check)
		{
			m_Check.SetChecked(total > 0 && granted == total);
			m_Check.Enable(editable);
		}

		if (!m_TxtCount)
			return;

		string grantedStr = granted.ToString();
		string totalStr = total.ToString();
		m_TxtCount.SetText(grantedStr + " / " + totalStr);
		if (granted == 0)
			m_TxtCount.SetColor(VPPPermStyle.TextMuted());
		else if (granted == total)
			m_TxtCount.SetColor(VPPPermStyle.Green());
		else
			m_TxtCount.SetColor(VPPPermStyle.AccentOrange());
	}

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (w != m_Check)
			return false;

		bool state = m_Check.IsChecked();
		if (m_Owner)
			m_Owner.OnCategoryToggled(m_CategoryKey, state);

		return true;
	}

	override bool OnMouseButtonDown(Widget w, int x, int y, int button)
	{
		if (w == m_Check || button != MouseState.LEFT)
			return false;

		if (m_Owner)
			m_Owner.OnCategoryCollapseToggled(m_CategoryKey);

		return true;
	}

	override bool OnMouseEnter(Widget w, int x, int y)
	{
		if (m_RowBg)
			m_RowBg.SetColor(VPPPermStyle.CategoryHover());

		return false;
	}

	override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
	{
		if (m_RowBg)
			m_RowBg.SetColor(VPPPermStyle.CategoryBg());

		return false;
	}
};

class VPPPermRow : ScriptedWidgetEventHandler
{
	protected MenuPermissionsEditor m_Owner;
	protected Widget m_Root;
	protected Widget m_RowBg;
	protected CheckBoxWidget m_Check;
	protected TextWidget m_TxtLabel;
	protected Widget m_NotYours;
	protected string m_Key;
	protected string m_CategoryKey;
	protected string m_SearchText;

	void VPPPermRow(MenuPermissionsEditor owner, Widget parent, VPPPermEntry entry, string categoryTitleLower)
	{
		m_Owner = owner;
		m_Key = entry.Key;
		m_CategoryKey = entry.CategoryKey;
		m_Root = GetGame().GetWorkspace().CreateWidgets(VPPATUIConstants.PermRow, parent);
		if (!m_Root)
			return;

		m_RowBg = m_Root.FindAnyWidget("RowBg");
		m_Check = CheckBoxWidget.Cast(m_Root.FindAnyWidget("ChkPerm"));
		m_TxtLabel = TextWidget.Cast(m_Root.FindAnyWidget("TxtPermLabel"));
		m_NotYours = m_Root.FindAnyWidget("ImgNotYours");
		TextWidget keyText = TextWidget.Cast(m_Root.FindAnyWidget("TxtPermKey"));
		Widget sensitiveChip = m_Root.FindAnyWidget("ChipSensitive");
		Widget menuChip = m_Root.FindAnyWidget("ChipMenuAccess");

		string label = VPPPermStyle.Localize(entry.Label);
		if (m_TxtLabel)
			m_TxtLabel.SetText(label);

		if (keyText)
			keyText.SetText(entry.Key);

		if (sensitiveChip)
			sensitiveChip.Show(entry.Sensitive);

		if (menuChip)
			menuChip.Show(entry.MenuAccess);

		string combined = label + " " + entry.Key + " " + categoryTitleLower;
		m_SearchText = VPPPermStyle.Lower(combined);
		if (m_RowBg)
			m_RowBg.SetColor(VPPPermStyle.PermRowBg());

		if (m_Owner)
			m_Owner.TrackText(m_Root);

		m_Root.SetHandler(this);
	}

	void ~VPPPermRow()
	{
		if (m_Root)
			m_Root.Unlink();
	}

	string GetKey()
	{
		return m_Key;
	}

	string GetCategoryKey()
	{
		return m_CategoryKey;
	}

	bool Matches(string queryLower)
	{
		if (queryLower == "")
			return true;

		return m_SearchText.IndexOf(queryLower) > -1;
	}

	bool IsChecked()
	{
		if (!m_Check)
			return false;

		return m_Check.IsChecked();
	}

	void SetState(bool checked, bool enabled, bool notYours)
	{
		if (m_Check)
		{
			m_Check.SetChecked(checked);
			m_Check.Enable(enabled);
		}

		if (m_TxtLabel)
		{
			if (enabled)
				m_TxtLabel.SetColor(VPPPermStyle.TextPrimary());
			else
				m_TxtLabel.SetColor(VPPPermStyle.TextMuted());
		}

		if (m_NotYours)
			m_NotYours.Show(notYours);
	}

	void Show(bool state)
	{
		if (m_Root)
			m_Root.Show(state);
	}

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (w != m_Check)
			return false;

		if (m_Owner)
			m_Owner.OnPermToggled(this);

		return true;
	}

	override bool OnMouseEnter(Widget w, int x, int y)
	{
		if (m_RowBg)
			m_RowBg.SetColor(VPPPermStyle.PermRowHover());

		return false;
	}

	override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
	{
		if (m_RowBg)
			m_RowBg.SetColor(VPPPermStyle.PermRowBg());

		return false;
	}
};

class VPPPermMemberRow : ScriptedWidgetEventHandler
{
	protected MenuPermissionsEditor m_Owner;
	protected Widget m_Root;
	protected Widget m_RowBg;
	protected ButtonWidget m_BtnCopy;
	protected ButtonWidget m_BtnRemove;
	protected TextWidget m_TxtRemove;
	protected string m_Name;
	protected string m_Id;
	protected int m_ArmedAt;

	void VPPPermMemberRow(MenuPermissionsEditor owner, Widget parent, string name, string id, bool online, bool isMe, bool canRemove)
	{
		m_Owner = owner;
		m_Name = name;
		m_Id = id;
		m_Root = GetGame().GetWorkspace().CreateWidgets(VPPATUIConstants.PermMemberRow, parent);
		if (!m_Root)
			return;

		m_RowBg = m_Root.FindAnyWidget("RowBg");
		m_BtnCopy = ButtonWidget.Cast(m_Root.FindAnyWidget("BtnCopyId"));
		m_BtnRemove = ButtonWidget.Cast(m_Root.FindAnyWidget("BtnRemoveMember"));
		m_TxtRemove = TextWidget.Cast(m_Root.FindAnyWidget("TxtRemoveMember"));
		TextWidget nameText = TextWidget.Cast(m_Root.FindAnyWidget("TxtMemberName"));
		TextWidget idText = TextWidget.Cast(m_Root.FindAnyWidget("TxtMemberId"));
		Widget onlineDot = m_Root.FindAnyWidget("ImgOnline");
		Widget youChip = m_Root.FindAnyWidget("ChipMemberYou");

		if (nameText)
			nameText.SetText(name);

		if (idText)
			idText.SetText(id);

		if (onlineDot)
			onlineDot.Show(online);

		if (youChip)
			youChip.Show(isMe);

		if (m_BtnRemove)
			m_BtnRemove.Enable(canRemove);

		if (m_RowBg)
			m_RowBg.SetColor(VPPPermStyle.RowBg());

		if (m_Owner)
			m_Owner.TrackText(m_Root);

		m_Root.SetHandler(this);
	}

	void ~VPPPermMemberRow()
	{
		if (m_Root)
			m_Root.Unlink();
	}

	void Tick(int now)
	{
		if (m_ArmedAt == 0 || now - m_ArmedAt < VPPPermStyle.CONFIRM_MS)
			return;

		Disarm();
	}

	protected void Disarm()
	{
		m_ArmedAt = 0;
		if (m_TxtRemove)
			m_TxtRemove.SetText("#VSTR_PE_REMOVE");
	}

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (w == m_BtnCopy)
		{
			if (m_Owner)
				m_Owner.OnCopyMemberId(m_Id);

			return true;
		}

		if (w != m_BtnRemove)
			return false;

		int now = GetGame().GetTime();
		if (m_ArmedAt != 0 && now - m_ArmedAt < VPPPermStyle.CONFIRM_MS)
		{
			Disarm();
			if (m_Owner)
				m_Owner.OnRemoveMember(m_Id, m_Name);

			return true;
		}

		m_ArmedAt = now;
		if (m_TxtRemove)
			m_TxtRemove.SetText("#VSTR_PE_CONFIRM_CLICK");

		return true;
	}

	override bool OnMouseEnter(Widget w, int x, int y)
	{
		if (m_RowBg)
			m_RowBg.SetColor(VPPPermStyle.RowHover());

		return false;
	}

	override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
	{
		if (m_RowBg)
			m_RowBg.SetColor(VPPPermStyle.RowBg());

		return false;
	}
};

class VPPPermPickRow : ScriptedWidgetEventHandler
{
	protected MenuPermissionsEditor m_Owner;
	protected Widget m_Root;
	protected CheckBoxWidget m_Check;
	protected string m_Name;
	protected string m_Id;
	protected string m_NameLower;
	protected bool m_Blocked;

	void VPPPermPickRow(MenuPermissionsEditor owner, Widget parent, string name, string id, string groupText, bool blocked)
	{
		m_Owner = owner;
		m_Name = name;
		m_Id = id;
		m_Blocked = blocked;
		m_NameLower = VPPPermStyle.Lower(name);
		m_Root = GetGame().GetWorkspace().CreateWidgets(VPPATUIConstants.PermPickRow, parent);
		if (!m_Root)
			return;

		m_Check = CheckBoxWidget.Cast(m_Root.FindAnyWidget("ChkPick"));
		TextWidget nameText = TextWidget.Cast(m_Root.FindAnyWidget("TxtPickName"));
		TextWidget groupLabel = TextWidget.Cast(m_Root.FindAnyWidget("TxtPickGroup"));
		Widget lockIcon = m_Root.FindAnyWidget("ImgPickLock");
		Widget rowBg = m_Root.FindAnyWidget("RowBg");

		if (nameText)
		{
			nameText.SetText(name);
			if (blocked)
				nameText.SetColor(VPPPermStyle.TextMuted());
		}

		if (groupLabel)
			groupLabel.SetText(groupText);

		if (lockIcon)
			lockIcon.Show(blocked);

		if (m_Check)
			m_Check.Enable(!blocked);

		if (rowBg)
			rowBg.SetColor(VPPPermStyle.RowBg());

		if (m_Owner)
			m_Owner.TrackText(m_Root);

		m_Root.SetHandler(this);
	}

	void ~VPPPermPickRow()
	{
		if (m_Root)
			m_Root.Unlink();
	}

	string GetId()
	{
		return m_Id;
	}

	string GetName()
	{
		return m_Name;
	}

	bool IsPicked()
	{
		if (m_Blocked || !m_Check)
			return false;

		return m_Check.IsChecked();
	}

	void SetPicked(bool state)
	{
		if (m_Check && !m_Blocked)
			m_Check.SetChecked(state);
	}

	void ApplyQuery(string queryLower)
	{
		if (!m_Root)
			return;

		bool match = queryLower == "" || m_NameLower.IndexOf(queryLower) > -1;
		m_Root.Show(match);
	}

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (w != m_Check)
			return false;

		if (m_Owner)
			m_Owner.OnPickToggled();

		return true;
	}
};
