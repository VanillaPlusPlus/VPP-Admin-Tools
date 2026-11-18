/*
	cfgweather.xml for the Weather Manager SERVER DEFAULTS tab. Reading fills VPPWeatherDefaults; writing only
	rebuilds the tags whose values changed (comments, order and line endings stay), adds missing elements, checks
	that the result parses, then goes through the XML Editor backup + verified write.
*/
class VPPWeatherCfgOp : Managed
{
	int Line;
	int Col;
	int EndLine;
	int EndCol;
	bool Insert;
	ref array<string> NewLines;

	void VPPWeatherCfgOp(int line, int col, int endLine, int endCol, bool insert)
	{
		Line = line;
		Col = col;
		EndLine = endLine;
		EndCol = endCol;
		Insert = insert;
		NewLines = new array<string>;
	}
};

class VPPWeatherCfgFile
{
	const static string FILE_KEY = "cfgweather.xml";
	const static string DEFAULT_PATH = "$mission:cfgweather.xml";

	static string FilePath()
	{
		XMLEditor editor = GetXMLEditor();
		if (editor && editor.GetRegistry())
		{
			VPPXEFileEntry entry = editor.GetRegistry().Find(FILE_KEY);
			if (entry)
			{
				return entry.Path;
			}
		}

		return DEFAULT_PATH;
	}

	//----------------------------------------------------------------- read

	static VPPWeatherDefaults Read()
	{
		VPPWeatherDefaults defs = new VPPWeatherDefaults();
		XMLEditor editor = GetXMLEditor();
		defs.ReadOnly = true;
		if (editor)
		{
			defs.ReadOnly = editor.IsReadOnlyMode();
		}

		string path = FilePath();
		if (!FileExist(path))
		{
			return defs;
		}

		defs.Found = true;
		string content = "";
		if (!VPPXmlText.ReadAll(path, content))
		{
			return defs;
		}

		defs.BaseRevision = VPPXmlText.NormalizedHash(content);
		VPPXmlDocument doc = new VPPXmlDocument();
		VPPXmlNode root = ParseRoot(doc, content);
		if (!root)
		{
			return defs;
		}

		defs.ParseOk = true;
		defs.Enabled = ReadBool(root, "enable", true);
		defs.Reset = ReadBool(root, "reset", false);
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			string blockName = VPPWeatherDefaults.ElementName(slot);
			VPPXmlNode block = FindChild(root, blockName);
			VPPWeatherDefaultsPhen phen = defs.Get(slot);
			if (!block || !phen)
			{
				continue;
			}

			phen.Present = true;
			VPPXmlNode current = FindChild(block, "current");
			VPPXmlNode limits = FindChild(block, "limits");
			VPPXmlNode timeLimits = FindChild(block, "timelimits");
			VPPXmlNode changeLimits = FindChild(block, "changelimits");
			VPPXmlNode thresholds = FindChild(block, "thresholds");
			phen.Actual = ReadFloat(current, "actual", 0);
			phen.Time = ReadFloat(current, "time", 0);
			phen.Duration = ReadFloat(current, "duration", 0);
			phen.LimitMin = ReadFloat(limits, "min", 0);
			phen.LimitMax = ReadFloat(limits, "max", 1);
			phen.TimeMin = ReadFloat(timeLimits, "min", 300);
			phen.TimeMax = ReadFloat(timeLimits, "max", 3600);
			phen.ChangeMin = ReadFloat(changeLimits, "min", 0);
			phen.ChangeMax = ReadFloat(changeLimits, "max", 1);
			if (thresholds)
			{
				phen.HasThresholds = true;
				phen.ThrMin = ReadFloat(thresholds, "min", 0.6);
				phen.ThrMax = ReadFloat(thresholds, "max", 1);
				phen.ThrEnd = ReadFloat(thresholds, "end", 30);
			}
		}

		VPPXmlNode storm = FindChild(root, "storm");
		if (storm)
		{
			defs.StormPresent = true;
			defs.StormDensity = ReadFloat(storm, "density", 1);
			defs.StormThreshold = ReadFloat(storm, "threshold", 0.9);
			defs.StormTimeout = ReadFloat(storm, "timeout", 45);
		}

		return defs;
	}

	static VPPXmlNode ParseRoot(VPPXmlDocument doc, string content)
	{
		doc.BeginString(content);
		doc.ParseAll();
		if (doc.HasError())
		{
			return null;
		}

		VPPXmlNode root = VPPXEFileRegistry.ResolveRoot(doc, "weather");
		if (!root || !VPPXmlText.EqualsNoCase(root.Name, "weather"))
		{
			return null;
		}

		return root;
	}

	static VPPXmlNode FindChild(VPPXmlNode parent, string name)
	{
		if (!parent)
		{
			return null;
		}

		int count = parent.ChildCount();
		for (int index = 0; index < count; index++)
		{
			VPPXmlNode child = parent.ChildAt(index);
			if (child && child.Kind == VPPXmlNodeKind.ELEMENT && VPPXmlText.EqualsNoCase(child.Name, name))
			{
				return child;
			}
		}

		return null;
	}

	static float ReadFloat(VPPXmlNode node, string attr, float fallback)
	{
		if (!node || node.FindAttr(attr) < 0)
		{
			return fallback;
		}

		string text = node.GetAttr(attr);
		string clean = text.Trim();
		if (clean == "")
		{
			return fallback;
		}

		return clean.ToFloat();
	}

	static bool ReadBool(VPPXmlNode node, string attr, bool fallback)
	{
		if (!node || node.FindAttr(attr) < 0)
		{
			return fallback;
		}

		string text = node.GetAttr(attr);
		string clean = text.Trim();
		clean.ToLower();
		if (clean == "1" || clean == "true" || clean == "yes")
		{
			return true;
		}

		if (clean == "0" || clean == "false" || clean == "no")
		{
			return false;
		}

		return fallback;
	}

	//----------------------------------------------------------------- write

	//returns "" on success, otherwise a stringtable key
	static string Write(VPPWeatherDefaults edited, PlayerIdentity sender)
	{
		XMLEditor editor = GetXMLEditor();
		if (!editor || !editor.GetRegistry() || !editor.GetBackups())
		{
			return "#VSTR_WX_DEF_ERR_EDITOR";
		}

		if (editor.IsReadOnlyMode())
		{
			return "#VSTR_XMLE_ERR_READONLY_FILE";
		}

		VPPXEFileEntry entry = editor.GetRegistry().Find(FILE_KEY);
		if (!entry)
		{
			return "#VSTR_XMLE_ERR_FILE_UNKNOWN";
		}

		if (!edited || !edited.IsWellFormed())
		{
			return "#VSTR_XMLE_ERR_VALIDATION";
		}

		string content = "";
		bool exists = FileExist(entry.Path);
		if (exists && !VPPXmlText.ReadAll(entry.Path, content))
		{
			return "#VSTR_XMLE_ERR_READ";
		}

		string newContent = "";
		if (!exists)
		{
			newContent = FullFile(edited);
		}
		else
		{
			if (VPPXmlText.NormalizedHash(content) != edited.BaseRevision)
			{
				return "#VSTR_XMLE_ERR_STALE";
			}

			newContent = Patch(content, edited);
			if (newContent == "")
			{
				return "#VSTR_XMLE_ERR_PARSE";
			}
		}

		if (exists && newContent == content)
		{
			return "#VSTR_WX_DEF_NO_CHANGES";
		}

		VPPXmlDocument check = new VPPXmlDocument();
		VPPXmlNode checkRoot = ParseRoot(check, newContent);
		if (!checkRoot)
		{
			VPPXELog.Warn("cfgweather.xml edit produced an unreadable document; nothing was written");
			return "#VSTR_XMLE_ERR_INTERNAL";
		}

		VPPXEBackupManager backups = editor.GetBackups();
		string backupId = backups.CreateBackup(entry, content, VPPXEBackupReason.EDIT, sender, "cfgweather: Weather Manager server defaults", 1, null, "");
		if (backupId == "")
		{
			return "#VSTR_XMLE_ERR_BACKUP";
		}

		string writeErr = "";
		string writeArg = "";
		string noticeKey = "";
		if (!VPPXESafeWrite.Write(entry, newContent, backupId, content, exists, writeErr, writeArg, noticeKey))
		{
			backups.ApplyRetention();
			return writeErr;
		}

		int resultHash = VPPXmlText.NormalizedHash(newContent);
		backups.SetResultHash(backupId, resultHash);
		backups.ApplyRetention();
		editor.OnFileWritten(FILE_KEY, sender);
		return "";
	}

	protected static string Patch(string content, VPPWeatherDefaults edited)
	{
		VPPXmlDocument doc = new VPPXmlDocument();
		VPPXmlNode root = ParseRoot(doc, content);
		if (!root || root.SelfClosing || root.CloseStartLine < 0)
		{
			return "";
		}

		array<string> lines = new array<string>();
		lines.Copy(doc.GetLines());
		array<bool> crFlags = new array<bool>();
		crFlags.Copy(doc.GetCRFlags());
		bool cr = doc.DominantIsCR();
		array<ref VPPWeatherCfgOp> ops = new array<ref VPPWeatherCfgOp>;

		array<string> rootNames = {"reset", "enable"};
		string resetText = BoolText(edited.Reset);
		string enableText = BoolText(edited.Enabled);
		array<string> rootValues = new array<string>;
		rootValues.Insert(resetText);
		rootValues.Insert(enableText);
		AddReplace(ops, root, rootNames, rootValues, true);

		string blockIndent = SiblingIndent(lines, root, "    ");
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			VPPWeatherDefaultsPhen phen = edited.Get(slot);
			string blockName = VPPWeatherDefaults.ElementName(slot);
			VPPXmlNode block = FindChild(root, blockName);
			bool thresholds = slot == VPPWeatherIds.RAIN || slot == VPPWeatherIds.SNOWFALL;
			if (!block)
			{
				VPPWeatherCfgOp addBlock = new VPPWeatherCfgOp(root.CloseStartLine, root.CloseStartCol, 0, 0, true);
				string childIndent = blockIndent + "    ";
				addBlock.NewLines.Insert(blockIndent + "<" + blockName + ">");
				array<string> childTags = ChildTags(phen, thresholds);
				foreach (string childTag : childTags)
				{
					addBlock.NewLines.Insert(childIndent + childTag);
				}

				addBlock.NewLines.Insert(blockIndent + "</" + blockName + ">");
				ops.Insert(addBlock);
				continue;
			}

			PatchBlock(ops, lines, block, phen, thresholds, blockIndent);
		}

		VPPXmlNode storm = FindChild(root, "storm");
		array<string> stormNames = {"density", "threshold", "timeout"};
		string densityText = Num(edited.StormDensity);
		string thresholdText = Num(edited.StormThreshold);
		string timeoutText = Num(edited.StormTimeout);
		array<string> stormValues = new array<string>;
		stormValues.Insert(densityText);
		stormValues.Insert(thresholdText);
		stormValues.Insert(timeoutText);
		if (storm)
		{
			AddReplace(ops, storm, stormNames, stormValues, false);
		}
		else
		{
			VPPWeatherCfgOp addStorm = new VPPWeatherCfgOp(root.CloseStartLine, root.CloseStartCol, 0, 0, true);
			string stormTag = Tag("storm", stormNames, stormValues);
			addStorm.NewLines.Insert(blockIndent + stormTag);
			ops.Insert(addStorm);
		}

		//bottom-up so every earlier position still points at the original text
		SortOps(ops);
		foreach (VPPWeatherCfgOp op : ops)
		{
			bool applied = false;
			if (op.Insert)
			{
				applied = VPPXEMessagesIO.InsertBeforeClose(lines, crFlags, op.Line, op.Col, op.NewLines, cr);
			}
			else
			{
				applied = VPPXEMessagesIO.ApplySpan(lines, crFlags, op.Line, op.Col, op.EndLine, op.EndCol, op.NewLines, cr);
			}

			if (!applied)
			{
				return "";
			}
		}

		string prefix = doc.GetPrefix();
		bool endsNl = doc.EndsWithNewline();
		return VPPXmlText.JoinLines(lines, crFlags, prefix, endsNl);
	}

	protected static void PatchBlock(array<ref VPPWeatherCfgOp> ops, array<string> lines, VPPXmlNode block, VPPWeatherDefaultsPhen phen, bool thresholds, string blockIndent)
	{
		array<string> childNames = {"current", "limits", "timelimits", "changelimits"};
		if (thresholds)
		{
			childNames.Insert("thresholds");
		}

		array<string> childTags = ChildTags(phen, thresholds);
		string childIndent = SiblingIndent(lines, block, blockIndent + "    ");
		for (int index = 0; index < childNames.Count(); index++)
		{
			string childName = childNames.Get(index);
			VPPXmlNode child = FindChild(block, childName);
			array<string> names = new array<string>;
			array<string> values = new array<string>;
			ChildValues(phen, childName, names, values);
			if (child)
			{
				AddReplace(ops, child, names, values, false);
				continue;
			}

			if (block.SelfClosing || block.CloseStartLine < 0)
			{
				continue;
			}

			VPPWeatherCfgOp addChild = new VPPWeatherCfgOp(block.CloseStartLine, block.CloseStartCol, 0, 0, true);
			string childTag = childTags.Get(index);
			addChild.NewLines.Insert(childIndent + childTag);
			ops.Insert(addChild);
		}
	}

	protected static array<string> ChildTags(VPPWeatherDefaultsPhen phen, bool thresholds)
	{
		array<string> tags = new array<string>;
		array<string> childNames = {"current", "limits", "timelimits", "changelimits"};
		if (thresholds)
		{
			childNames.Insert("thresholds");
		}

		foreach (string childName : childNames)
		{
			array<string> names = new array<string>;
			array<string> values = new array<string>;
			ChildValues(phen, childName, names, values);
			string tag = Tag(childName, names, values);
			tags.Insert(tag);
		}

		return tags;
	}

	protected static void ChildValues(VPPWeatherDefaultsPhen phen, string childName, array<string> names, array<string> values)
	{
		if (childName == "current")
		{
			names.Insert("actual");
			names.Insert("time");
			names.Insert("duration");
			values.Insert(Num(phen.Actual));
			values.Insert(Num(phen.Time));
			values.Insert(Num(phen.Duration));
			return;
		}

		names.Insert("min");
		names.Insert("max");
		if (childName == "limits")
		{
			values.Insert(Num(phen.LimitMin));
			values.Insert(Num(phen.LimitMax));
		}
		else if (childName == "timelimits")
		{
			values.Insert(Num(phen.TimeMin));
			values.Insert(Num(phen.TimeMax));
		}
		else if (childName == "changelimits")
		{
			values.Insert(Num(phen.ChangeMin));
			values.Insert(Num(phen.ChangeMax));
		}
		else
		{
			names.Insert("end");
			values.Insert(Num(phen.ThrMin));
			values.Insert(Num(phen.ThrMax));
			values.Insert(Num(phen.ThrEnd));
		}
	}

	//replaces the opening tag (or the whole self-closing element) when one of the values really changed
	protected static void AddReplace(array<ref VPPWeatherCfgOp> ops, VPPXmlNode node, array<string> names, array<string> values, bool keepOpen)
	{
		string tag = "<" + node.Name;
		bool changed = false;
		array<bool> used = new array<bool>;
		foreach (string unusedName : names)
		{
			used.Insert(false);
		}

		int attrCount = 0;
		if (node.AttrNames)
		{
			attrCount = node.AttrNames.Count();
		}

		for (int index = 0; index < attrCount; index++)
		{
			string attrName = node.AttrNames.Get(index);
			string attrValue = node.AttrValues.Get(index);
			int known = FindNoCase(names, attrName);
			if (known > -1)
			{
				used.Set(known, true);
				string wanted = values.Get(known);
				if (!SameValue(attrValue, wanted))
				{
					attrValue = wanted;
					changed = true;
				}
			}

			tag += " " + attrName + "=\"" + attrValue + "\"";
		}

		for (int extra = 0; extra < names.Count(); extra++)
		{
			if (used.Get(extra))
			{
				continue;
			}

			tag += " " + names.Get(extra) + "=\"" + values.Get(extra) + "\"";
			changed = true;
		}

		if (!changed)
		{
			return;
		}

		if (node.SelfClosing)
		{
			tag += " />";
		}
		else
		{
			tag += ">";
		}

		VPPWeatherCfgOp op = new VPPWeatherCfgOp(node.StartLine, node.StartCol, node.OpenEndLine, node.OpenEndCol, false);
		op.NewLines.Insert(tag);
		ops.Insert(op);
	}

	protected static void SortOps(array<ref VPPWeatherCfgOp> ops)
	{
		int count = ops.Count();
		for (int outer = 1; outer < count; outer++)
		{
			int inner = outer;
			while (inner > 0)
			{
				VPPWeatherCfgOp before = ops.Get(inner - 1);
				VPPWeatherCfgOp after = ops.Get(inner);
				bool later = after.Line > before.Line || (after.Line == before.Line && after.Col > before.Col);
				if (!later)
				{
					break;
				}

				ops.SwapItems(inner - 1, inner);
				inner--;
			}
		}
	}

	protected static string SiblingIndent(array<string> lines, VPPXmlNode parent, string fallback)
	{
		int count = parent.ChildCount();
		for (int index = 0; index < count; index++)
		{
			VPPXmlNode child = parent.ChildAt(index);
			if (child && child.Kind == VPPXmlNodeKind.ELEMENT && VPPXEMessagesIO.StartsLine(lines, child))
			{
				return VPPXEMessagesIO.IndentOf(lines, child);
			}
		}

		return fallback;
	}

	protected static int FindNoCase(array<string> names, string name)
	{
		for (int index = 0; index < names.Count(); index++)
		{
			if (VPPXmlText.EqualsNoCase(names.Get(index), name))
			{
				return index;
			}
		}

		return -1;
	}

	//numbers compare by value (0.45 == 0.450), booleans by meaning (1 == true)
	protected static bool SameValue(string original, string wanted)
	{
		string a = original.Trim();
		string b = wanted.Trim();
		a.ToLower();
		b.ToLower();
		if (a == b)
		{
			return true;
		}

		int boolA = BoolOf(a);
		int boolB = BoolOf(b);
		if (boolA > -1 && boolB > -1)
		{
			return boolA == boolB;
		}

		float numberA = a.ToFloat();
		float numberB = b.ToFloat();
		return Math.AbsFloat(numberA - numberB) < 0.00005;
	}

	protected static int BoolOf(string text)
	{
		if (text == "true" || text == "yes")
		{
			return 1;
		}

		if (text == "false" || text == "no")
		{
			return 0;
		}

		return -1;
	}

	static string BoolText(bool value)
	{
		if (value)
		{
			return "1";
		}

		return "0";
	}

	//up to 4 decimals, no trailing zeros
	static string Num(float value)
	{
		float scaledF = value * 10000;
		int scaled = Math.Round(scaledF);
		bool negative = scaled < 0;
		if (negative)
		{
			scaled = -scaled;
		}

		int whole = scaled / 10000;
		int fraction = scaled % 10000;
		string text = whole.ToString();
		if (fraction > 0)
		{
			string digits = fraction.ToString();
			while (digits.Length() < 4)
			{
				digits = "0" + digits;
			}

			int keep = digits.Length();
			while (keep > 0)
			{
				string lastDigit = digits.Substring(keep - 1, 1);
				if (lastDigit != "0")
				{
					break;
				}

				keep--;
			}

			digits = digits.Substring(0, keep);

			text = text + "." + digits;
		}

		if (negative && scaled != 0)
		{
			text = "-" + text;
		}

		return text;
	}

	protected static string Tag(string name, array<string> names, array<string> values)
	{
		string tag = "<" + name;
		for (int index = 0; index < names.Count(); index++)
		{
			tag += " " + names.Get(index) + "=\"" + values.Get(index) + "\"";
		}

		return tag + " />";
	}

	protected static string FullFile(VPPWeatherDefaults edited)
	{
		string nl = "\r\n";
		string resetText = BoolText(edited.Reset);
		string enableText = BoolText(edited.Enabled);
		string text = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\" ?>" + nl;
		text += "<weather reset=\"" + resetText + "\" enable=\"" + enableText + "\">" + nl;
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			VPPWeatherDefaultsPhen phen = edited.Get(slot);
			string blockName = VPPWeatherDefaults.ElementName(slot);
			bool thresholds = slot == VPPWeatherIds.RAIN || slot == VPPWeatherIds.SNOWFALL;
			text += "    <" + blockName + ">" + nl;
			array<string> childTags = ChildTags(phen, thresholds);
			foreach (string childTag : childTags)
			{
				text += "        " + childTag + nl;
			}

			text += "    </" + blockName + ">" + nl;
		}

		array<string> stormNames = {"density", "threshold", "timeout"};
		string densityText = Num(edited.StormDensity);
		string thresholdText = Num(edited.StormThreshold);
		string timeoutText = Num(edited.StormTimeout);
		array<string> stormValues = new array<string>;
		stormValues.Insert(densityText);
		stormValues.Insert(thresholdText);
		stormValues.Insert(timeoutText);
		string stormTag = Tag("storm", stormNames, stormValues);
		text += "    " + stormTag + nl;
		text += "</weather>" + nl;
		return text;
	}
};
