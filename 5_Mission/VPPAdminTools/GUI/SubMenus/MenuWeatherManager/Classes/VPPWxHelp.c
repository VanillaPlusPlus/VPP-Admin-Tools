/*
	Weather Manager HELP topics for VPPPermHelpView.Configure. Each entry is "KIND|#KEY":
	P paragraph, B bullet, H heading, I info, T tip, W warning, S<n> numbered step.
	Titles and summaries are #VSTR_WX_HELP_T<n>_TITLE / _SUM.
*/
class VPPWxHelp
{
	static array<string> Icons()
	{
		array<string> icons = {"circle_help", "sliders_horizontal", "activity", "info", "sparkles", "star", "calendar_clock", "clock", "file_code", "key_round"};
		return icons;
	}

	static array<ref array<string>> Specs()
	{
		array<ref array<string>> specs = new array<ref array<string>>;

		array<string> overview = {"P|#VSTR_WX_HELP_T0_1", "H|#VSTR_WX_HELP_T0_QUICK", "S1|#VSTR_WX_HELP_T0_2", "S2|#VSTR_WX_HELP_T0_3", "S3|#VSTR_WX_HELP_T0_4", "S4|#VSTR_WX_HELP_T0_5", "I|#VSTR_WX_HELP_T0_6"};
		specs.Insert(overview);

		array<string> modes = {"P|#VSTR_WX_HELP_T1_1", "B|#VSTR_WX_HELP_T1_2", "B|#VSTR_WX_HELP_T1_3", "B|#VSTR_WX_HELP_T1_4", "T|#VSTR_WX_HELP_T1_5", "W|#VSTR_WX_HELP_T1_6"};
		specs.Insert(modes);

		array<string> applying = {"P|#VSTR_WX_HELP_T2_1", "B|#VSTR_WX_HELP_T2_2", "B|#VSTR_WX_HELP_T2_3", "B|#VSTR_WX_HELP_T2_4", "B|#VSTR_WX_HELP_T2_5", "I|#VSTR_WX_HELP_T2_6"};
		specs.Insert(applying);

		array<string> why = {"P|#VSTR_WX_HELP_T3_1", "B|#VSTR_WX_HELP_T3_2", "B|#VSTR_WX_HELP_T3_3", "B|#VSTR_WX_HELP_T3_4", "B|#VSTR_WX_HELP_T3_5", "B|#VSTR_WX_HELP_T3_6", "W|#VSTR_WX_HELP_T3_7"};
		specs.Insert(why);

		array<string> rules = {"P|#VSTR_WX_HELP_T4_1", "B|#VSTR_WX_HELP_T4_2", "B|#VSTR_WX_HELP_T4_3", "B|#VSTR_WX_HELP_T4_4", "B|#VSTR_WX_HELP_T4_5", "T|#VSTR_WX_HELP_T4_6"};
		specs.Insert(rules);

		array<string> presets = {"P|#VSTR_WX_HELP_T5_1", "B|#VSTR_WX_HELP_T5_2", "B|#VSTR_WX_HELP_T5_3", "B|#VSTR_WX_HELP_T5_4", "I|#VSTR_WX_HELP_T5_5"};
		specs.Insert(presets);

		array<string> schedule = {"P|#VSTR_WX_HELP_T6_1", "S1|#VSTR_WX_HELP_T6_2", "S2|#VSTR_WX_HELP_T6_3", "B|#VSTR_WX_HELP_T6_4", "B|#VSTR_WX_HELP_T6_5", "W|#VSTR_WX_HELP_T6_6"};
		specs.Insert(schedule);

		array<string> time = {"B|#VSTR_WX_HELP_T7_1", "B|#VSTR_WX_HELP_T7_2", "B|#VSTR_WX_HELP_T7_3", "W|#VSTR_WX_HELP_T7_4"};
		specs.Insert(time);

		array<string> defaults = {"P|#VSTR_WX_HELP_T8_1", "S1|#VSTR_WX_HELP_T8_2", "S2|#VSTR_WX_HELP_T8_3", "S3|#VSTR_WX_HELP_T8_4", "B|#VSTR_WX_HELP_T8_5", "I|#VSTR_WX_HELP_T8_6"};
		specs.Insert(defaults);

		array<string> tips = {"B|#VSTR_WX_HELP_T9_1", "B|#VSTR_WX_HELP_T9_2", "B|#VSTR_WX_HELP_T9_3", "B|#VSTR_WX_HELP_T9_4", "T|#VSTR_WX_HELP_T9_5"};
		specs.Insert(tips);

		return specs;
	}
};
