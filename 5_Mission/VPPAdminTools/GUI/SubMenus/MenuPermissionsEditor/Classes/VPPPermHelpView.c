/*
	Permissions Editor HELP & GUIDE tab: a topic list on the left and the selected topic on the right.
	A topic is a list of blocks (paragraph, bullet, numbered step, heading, callout) from one prefab; block heights
	come from the engine's own line count, re-measured for MEASURE_FRAMES frames after a topic is built because line
	breaks settle only after the first layout passes. Sizes go through VPPXEScale (the window's Main is scaled).
	Text uses the changelog colour markup: {orange} {blue} {green} {red} {muted} ... {/}.
*/
class VPPPermHelpBlock : Managed
{
	Widget Root;
	RichTextWidget Body;
	Widget CalloutBg;
	int Kind;
	float BodyWidth;
	float LastHeight;
};

class VPPPermHelpView : Managed
{
	const static int KIND_PARA = 0;
	const static int KIND_BULLET = 1;
	const static int KIND_STEP = 2;
	const static int KIND_HEADING = 3;
	const static int KIND_INFO = 4;
	const static int KIND_TIP = 5;
	const static int KIND_WARN = 6;

	const static int TOPICS = 8;
	const static int MEASURE_FRAMES = 60;
	const static float LINE_PITCH = 22.0;
	const static float HEADING_H = 40.0;
	const static float GAP_TEXT = 8.0;
	const static float GAP_CALLOUT = 20.0;

	protected Widget m_Root;
	protected ScrollWidget m_Scroll;
	protected GridSpacerWidget m_Spacer;
	protected ImageWidget m_TitleIcon;
	protected TextWidget m_TxtTitle;
	protected TextWidget m_TxtSummary;
	protected ref array<ButtonWidget> m_NavButtons;
	protected ref array<Widget> m_NavSel;
	protected ref array<TextWidget> m_NavText;
	protected ref array<ImageWidget> m_NavIcon;
	protected ref array<string> m_Icons;
	protected ref array<ref VPPPermHelpBlock> m_Blocks;
	protected int m_Topic = -1;
	protected int m_MeasureFrames;
	protected int m_TopicCount;
	protected string m_KeyPrefix;
	protected ref array<ref array<string>> m_Specs;

	void VPPPermHelpView(Widget root)
	{
		m_Root = root;
		m_NavButtons = new array<ButtonWidget>;
		m_NavSel = new array<Widget>;
		m_NavText = new array<TextWidget>;
		m_NavIcon = new array<ImageWidget>;
		m_Blocks = new array<ref VPPPermHelpBlock>;
		m_Icons = {"circle_help", "shield_check", "key_round", "users", "crown", "shield", "user", "info"};
		m_TopicCount = TOPICS;
		m_KeyPrefix = "#VSTR_PE_HELP_T";
		if (!m_Root)
			return;

		m_Scroll = ScrollWidget.Cast(m_Root.FindAnyWidget("ScrollHelp"));
		m_Spacer = GridSpacerWidget.Cast(m_Root.FindAnyWidget("SpacerHelp"));
		m_TitleIcon = ImageWidget.Cast(m_Root.FindAnyWidget("ImgHelpTitle"));
		m_TxtTitle = TextWidget.Cast(m_Root.FindAnyWidget("TxtHelpTitle"));
		m_TxtSummary = TextWidget.Cast(m_Root.FindAnyWidget("TxtHelpSummary"));
		FindNav();
	}

	//another menu reuses the view: its own key prefix, icons and topics ("KIND|#KEY" entries, see BuildFromSpec)
	void Configure(string keyPrefix, array<string> icons, array<ref array<string>> specs)
	{
		m_KeyPrefix = keyPrefix;
		m_Icons = icons;
		m_Specs = specs;
		m_TopicCount = specs.Count();
		m_Topic = -1;
		FindNav();
	}

	protected void FindNav()
	{
		m_NavButtons.Clear();
		m_NavSel.Clear();
		m_NavText.Clear();
		m_NavIcon.Clear();
		if (!m_Root)
			return;

		for (int i = 0; i < m_TopicCount; i++)
		{
			string index = i.ToString();
			m_NavButtons.Insert(ButtonWidget.Cast(m_Root.FindAnyWidget("BtnHelpTopic" + index)));
			m_NavSel.Insert(m_Root.FindAnyWidget("HelpSel" + index));
			m_NavText.Insert(TextWidget.Cast(m_Root.FindAnyWidget("TxtHelpTopic" + index)));
			m_NavIcon.Insert(ImageWidget.Cast(m_Root.FindAnyWidget("ImgHelpTopic" + index)));
		}
	}

	void ~VPPPermHelpView()
	{
		ClearBlocks();
	}

	bool HandleClick(Widget w)
	{
		ButtonWidget button = ButtonWidget.Cast(w);
		if (!button)
			return false;

		int topic = m_NavButtons.Find(button);
		if (topic < 0)
			return false;

		ShowTopic(topic);
		return true;
	}

	void EnsureTopic()
	{
		if (m_Topic < 0)
			ShowTopic(0);
	}

	void ShowTopic(int topic)
	{
		m_Topic = topic;
		for (int i = 0; i < m_TopicCount; i++)
		{
			bool active = i == topic;
			Widget sel = m_NavSel.Get(i);
			TextWidget navText = m_NavText.Get(i);
			ImageWidget navIcon = m_NavIcon.Get(i);
			if (sel)
				sel.Show(active);

			int textColor = VPPPermStyle.TextSecondary();
			int iconColor = VPPPermStyle.TextSecondary();
			if (active)
			{
				textColor = VPPPermStyle.TextPrimary();
				iconColor = VPPPermStyle.AccentOrange();
			}

			if (navText)
				navText.SetColor(textColor);

			if (navIcon)
				navIcon.SetColor(iconColor);
		}

		string topicIndex = topic.ToString();
		if (m_TxtTitle)
			m_TxtTitle.SetText(m_KeyPrefix + topicIndex + "_TITLE");

		if (m_TxtSummary)
			m_TxtSummary.SetText(m_KeyPrefix + topicIndex + "_SUM");

		string icon = m_Icons.Get(topic);
		VPPPermStyle.SetIcon(m_TitleIcon, icon);

		ClearBlocks();
		BuildTopic(topic);
		m_MeasureFrames = MEASURE_FRAMES;
		if (m_Scroll)
			m_Scroll.VScrollToPos(0);
	}

	void ForceRemeasure()
	{
		foreach (VPPPermHelpBlock block : m_Blocks)
		{
			block.LastHeight = -1;
		}

		m_MeasureFrames = MEASURE_FRAMES;
	}

	void Update()
	{
		if (m_MeasureFrames <= 0)
			return;

		m_MeasureFrames--;
		Measure();
	}

	protected void ClearBlocks()
	{
		foreach (VPPPermHelpBlock block : m_Blocks)
		{
			if (block.Root)
				block.Root.Unlink();
		}

		m_Blocks.Clear();
	}

	//spec entries: P = paragraph, B = bullet, H = heading, I = info, T = tip, W = warning, S<n> = numbered step n
	protected void BuildFromSpec(array<string> spec)
	{
		foreach (string entry : spec)
		{
			int bar = entry.IndexOf("|");
			if (bar < 1)
				continue;

			string code = entry.Substring(0, bar);
			int keyLength = entry.Length() - bar - 1;
			string key = entry.Substring(bar + 1, keyLength);
			int kind = KIND_PARA;
			int step = 0;
			if (code == "B")
				kind = KIND_BULLET;
			else if (code == "H")
				kind = KIND_HEADING;
			else if (code == "I")
				kind = KIND_INFO;
			else if (code == "T")
				kind = KIND_TIP;
			else if (code == "W")
				kind = KIND_WARN;
			else if (code.IndexOf("S") == 0)
			{
				kind = KIND_STEP;
				int numberLength = code.Length() - 1;
				string number = code.Substring(1, numberLength);
				step = number.ToInt();
			}

			AddBlock(kind, key, step);
		}
	}

	protected void BuildTopic(int topic)
	{
		if (m_Specs)
		{
			if (topic >= 0 && topic < m_Specs.Count())
			{
				array<string> spec = m_Specs.Get(topic);
				BuildFromSpec(spec);
			}

			return;
		}

		switch (topic)
		{
			case 0:
			{
				AddBlock(KIND_PARA, "#VSTR_PE_HELP_T0_1", 0);
				AddBlock(KIND_HEADING, "#VSTR_PE_HELP_T0_QUICK", 0);
				AddBlock(KIND_STEP, "#VSTR_PE_HELP_T0_2", 1);
				AddBlock(KIND_STEP, "#VSTR_PE_HELP_T0_3", 2);
				AddBlock(KIND_STEP, "#VSTR_PE_HELP_T0_4", 3);
				AddBlock(KIND_STEP, "#VSTR_PE_HELP_T0_5", 4);
				AddBlock(KIND_INFO, "#VSTR_PE_HELP_T0_6", 0);
				break;
			}
			case 1:
			{
				AddBlock(KIND_PARA, "#VSTR_PE_HELP_T1_1", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T1_2", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T1_3", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T1_4", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T1_5", 0);
				AddBlock(KIND_TIP, "#VSTR_PE_HELP_T1_6", 0);
				break;
			}
			case 2:
			{
				AddBlock(KIND_PARA, "#VSTR_PE_HELP_T2_1", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T2_2", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T2_3", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T2_4", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T2_5", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T2_6", 0);
				break;
			}
			case 3:
			{
				AddBlock(KIND_PARA, "#VSTR_PE_HELP_T3_1", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T3_2", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T3_3", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T3_4", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T3_5", 0);
				break;
			}
			case 4:
			{
				AddBlock(KIND_PARA, "#VSTR_PE_HELP_T4_1", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T4_2", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T4_3", 0);
				AddBlock(KIND_WARN, "#VSTR_PE_HELP_T4_4", 0);
				break;
			}
			case 5:
			{
				AddBlock(KIND_PARA, "#VSTR_PE_HELP_T5_1", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T5_2", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T5_3", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T5_4", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T5_5", 0);
				AddBlock(KIND_INFO, "#VSTR_PE_HELP_T5_6", 0);
				break;
			}
			case 6:
			{
				AddBlock(KIND_PARA, "#VSTR_PE_HELP_T6_1", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T6_2", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T6_3", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T6_4", 0);
				break;
			}
			case 7:
			{
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T7_1", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T7_2", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T7_3", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T7_4", 0);
				AddBlock(KIND_BULLET, "#VSTR_PE_HELP_T7_5", 0);
				break;
			}
		}
	}

	protected void AddBlock(int kind, string textKey, int step)
	{
		if (!m_Spacer)
			return;

		Widget root = GetGame().GetWorkspace().CreateWidgets(VPPATUIConstants.PermHelpBlock, m_Spacer);
		if (!root)
			return;

		VPPPermHelpBlock block = new VPPPermHelpBlock();
		block.Root = root;
		block.Kind = kind;
		block.LastHeight = -1;

		if (kind == KIND_HEADING)
		{
			Widget bar = root.FindAnyWidget("HeadingBar");
			TextWidget heading = TextWidget.Cast(root.FindAnyWidget("TxtHeading"));
			if (bar)
				bar.Show(true);

			if (heading)
			{
				heading.Show(true);
				heading.SetText(textKey);
			}

			m_Blocks.Insert(block);
			return;
		}

		string bodyName = "BodyPara";
		block.BodyWidth = 0.98;
		if (kind == KIND_BULLET)
		{
			bodyName = "BodyIndent";
			block.BodyWidth = 0.94;
			Widget bullet = root.FindAnyWidget("ImgBullet");
			if (bullet)
				bullet.Show(true);
		}
		else if (kind == KIND_STEP)
		{
			bodyName = "BodyStep";
			block.BodyWidth = 0.93;
			Widget badge = root.FindAnyWidget("StepBadge");
			TextWidget stepText = TextWidget.Cast(root.FindAnyWidget("TxtStep"));
			if (badge)
				badge.Show(true);

			if (stepText)
			{
				string stepStr = step.ToString();
				stepText.SetText(stepStr);
			}
		}
		else if (kind == KIND_INFO || kind == KIND_TIP || kind == KIND_WARN)
		{
			bodyName = "BodyCallout";
			block.BodyWidth = 0.92;
			SetupCallout(root, block, kind);
		}

		block.Body = RichTextWidget.Cast(root.FindAnyWidget(bodyName));
		if (block.Body)
		{
			string richText = VPPChangelogMarkup.ToRichText(textKey);
			block.Body.Show(true);
			block.Body.SetText(richText);
		}

		m_Blocks.Insert(block);
	}

	protected void SetupCallout(Widget root, VPPPermHelpBlock block, int kind)
	{
		block.CalloutBg = root.FindAnyWidget("CalloutBg");
		ImageWidget calloutIcon = ImageWidget.Cast(root.FindAnyWidget("ImgCallout"));
		int tint = VPPPermStyle.TintBlue();
		int iconColor = VPPPermStyle.Blue();
		string icon = "info";
		if (kind == KIND_TIP)
		{
			tint = ARGB(41, 76, 175, 80);
			iconColor = VPPPermStyle.Green();
			icon = "star";
		}
		else if (kind == KIND_WARN)
		{
			tint = ARGB(36, 194, 69, 69);
			iconColor = VPPPermStyle.Red();
			icon = "shield";
		}

		if (block.CalloutBg)
		{
			block.CalloutBg.Show(true);
			block.CalloutBg.SetColor(tint);
		}

		if (calloutIcon)
		{
			calloutIcon.Show(true);
			calloutIcon.SetColor(iconColor);
			VPPPermStyle.SetIcon(calloutIcon, icon);
		}
	}

	protected void Measure()
	{
		bool changed = false;
		foreach (VPPPermHelpBlock block : m_Blocks)
		{
			if (!block.Root)
				continue;

			if (!block.Body)
			{
				if (block.LastHeight < 0)
				{
					block.LastHeight = HEADING_H;
					VPPXEScale.Size(block.Root, 1, HEADING_H);
					changed = true;
				}

				continue;
			}

			block.Body.Update();
			int lines = block.Body.GetNumLines();
			if (lines < 1)
				lines = 1;

			float bodyH = lines * LINE_PITCH;
			float gap = GAP_TEXT;
			if (block.Kind == KIND_INFO || block.Kind == KIND_TIP || block.Kind == KIND_WARN)
				gap = GAP_CALLOUT;

			float rowH = bodyH + gap;
			if (block.Kind == KIND_STEP && rowH < 34)
				rowH = 34;

			if (Math.AbsFloat(rowH - block.LastHeight) < 0.5)
				continue;

			block.LastHeight = rowH;
			VPPXEScale.Size(block.Body, block.BodyWidth, bodyH);
			VPPXEScale.Size(block.Root, 1, rowH);
			if (block.CalloutBg)
			{
				float bgH = rowH - 4;
				VPPXEScale.Size(block.CalloutBg, 1, bgH);
			}

			changed = true;
		}

		if (!changed)
			return;

		if (m_Spacer)
			m_Spacer.Update();

		if (m_Scroll)
			m_Scroll.Update();
	}
};
