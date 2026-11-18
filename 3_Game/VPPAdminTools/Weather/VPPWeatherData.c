/*
	Weather Manager data shared by server and client. Phenomenon slots follow EWeatherPhenomenon (overcast, fog, rain,
	snowfall, wind direction, wind magnitude). Wind direction is radians, wind magnitude m/s, everything else 0..1.
*/
class VPPWeatherIds
{
	const static int OVERCAST = 0;
	const static int FOG = 1;
	const static int RAIN = 2;
	const static int SNOWFALL = 3;
	const static int WIND_DIR = 4;
	const static int WIND_SPEED = 5;
	const static int COUNT = 6;

	const static int MODE_NATURAL = 0;
	const static int MODE_HOLD = 1;
	const static int MODE_DYNAMIC = 2;

	const static float HOLD_FOREVER = 16000;
	const static float WIND_SPEED_CAP = 50;
	const static float WIND_SPEED_MIN = 0.1;
	const static float VOLFOG_BIAS_CAP = 1000;

	static bool IsValidMode(int mode)
	{
		return mode >= MODE_NATURAL && mode <= MODE_DYNAMIC;
	}

	static float MinOf(int slot)
	{
		if (slot == WIND_DIR)
		{
			return -Math.PI;
		}

		if (slot == WIND_SPEED)
		{
			return 0;
		}

		return 0;
	}

	static float MaxOf(int slot, float windMax)
	{
		if (slot == WIND_DIR)
		{
			return Math.PI;
		}

		if (slot == WIND_SPEED)
		{
			return windMax;
		}

		return 1;
	}
};

//dynamic-mode range of one phenomenon (limits, size of each change, seconds between changes)
class VPPWeatherRange : Managed
{
	float LimitMin;
	float LimitMax;
	float ChangeMin;
	float ChangeMax;
	float TimeMin;
	float TimeMax;

	void VPPWeatherRange(float limitMin = 0, float limitMax = 1, float changeMin = 0, float changeMax = 1, float timeMin = 300, float timeMax = 900)
	{
		LimitMin = limitMin;
		LimitMax = limitMax;
		ChangeMin = changeMin;
		ChangeMax = changeMax;
		TimeMin = timeMin;
		TimeMax = timeMax;
	}

	void CopyFrom(VPPWeatherRange other)
	{
		if (!other)
		{
			return;
		}

		LimitMin = other.LimitMin;
		LimitMax = other.LimitMax;
		ChangeMin = other.ChangeMin;
		ChangeMax = other.ChangeMax;
		TimeMin = other.TimeMin;
		TimeMax = other.TimeMax;
	}
};

//weather-wide rules: rain/snow need clouds, lightning, wind ceiling and gusts
class VPPWeatherRules : Managed
{
	float RainThrMin;
	float RainThrMax;
	float RainThrEnd;
	float SnowThrMin;
	float SnowThrMax;
	float SnowThrEnd;
	float StormDensity;
	float StormThreshold;
	float StormTimeout;
	float WindMax;
	bool UseGusts;
	float GustMin;
	float GustMax;
	float GustSpeed;

	void VPPWeatherRules()
	{
		RainThrMin = 0.6;
		RainThrMax = 1;
		RainThrEnd = 60;
		SnowThrMin = 0.6;
		SnowThrMax = 1;
		SnowThrEnd = 30;
		StormDensity = 1;
		StormThreshold = 0.9;
		StormTimeout = 45;
		WindMax = 20;
		UseGusts = false;
		GustMin = 0;
		GustMax = 1;
		GustSpeed = 1;
	}

	void CopyFrom(VPPWeatherRules other)
	{
		if (!other)
		{
			return;
		}

		RainThrMin = other.RainThrMin;
		RainThrMax = other.RainThrMax;
		RainThrEnd = other.RainThrEnd;
		SnowThrMin = other.SnowThrMin;
		SnowThrMax = other.SnowThrMax;
		SnowThrEnd = other.SnowThrEnd;
		StormDensity = other.StormDensity;
		StormThreshold = other.StormThreshold;
		StormTimeout = other.StormTimeout;
		WindMax = other.WindMax;
		UseGusts = other.UseGusts;
		GustMin = other.GustMin;
		GustMax = other.GustMax;
		GustSpeed = other.GustSpeed;
	}

	void Clamp()
	{
		RainThrMin = Math.Clamp(RainThrMin, 0, 1);
		RainThrMax = Math.Clamp(RainThrMax, RainThrMin, 1);
		RainThrEnd = Math.Clamp(RainThrEnd, 0, 3600);
		SnowThrMin = Math.Clamp(SnowThrMin, 0, 1);
		SnowThrMax = Math.Clamp(SnowThrMax, SnowThrMin, 1);
		SnowThrEnd = Math.Clamp(SnowThrEnd, 0, 3600);
		StormDensity = Math.Clamp(StormDensity, 0, 1);
		StormThreshold = Math.Clamp(StormThreshold, 0, 1.1);
		StormTimeout = Math.Clamp(StormTimeout, 1, 3600);
		WindMax = Math.Clamp(WindMax, 1, VPPWeatherIds.WIND_SPEED_CAP);
		GustMin = Math.Clamp(GustMin, 0, 1);
		GustMax = Math.Clamp(GustMax, GustMin, 1);
		GustSpeed = Math.Clamp(GustSpeed, 0, 10);
	}
};

//dynamic mode: one range per phenomenon plus the rules
class VPPWeatherProfile : Managed
{
	ref array<ref VPPWeatherRange> Ranges;
	ref VPPWeatherRules Rules;

	void VPPWeatherProfile()
	{
		Ranges = new array<ref VPPWeatherRange>;
		Rules = new VPPWeatherRules();
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			Ranges.Insert(DefaultRange(slot));
		}
	}

	static VPPWeatherRange DefaultRange(int slot)
	{
		if (slot == VPPWeatherIds.FOG)
		{
			return new VPPWeatherRange(0, 0.2, 0, 0.2, 900, 1800);
		}

		if (slot == VPPWeatherIds.RAIN)
		{
			return new VPPWeatherRange(0, 1, 0, 1, 60, 300);
		}

		if (slot == VPPWeatherIds.SNOWFALL)
		{
			return new VPPWeatherRange(0, 0, 0, 0, 300, 900);
		}

		if (slot == VPPWeatherIds.WIND_DIR)
		{
			return new VPPWeatherRange(-Math.PI, Math.PI, -1, 1, 120, 600);
		}

		if (slot == VPPWeatherIds.WIND_SPEED)
		{
			return new VPPWeatherRange(0, 12, 0, 6, 120, 600);
		}

		return new VPPWeatherRange(0, 1, 0, 1, 600, 1200);
	}

	VPPWeatherRange Get(int slot)
	{
		if (!Ranges || slot < 0 || slot >= Ranges.Count())
		{
			return null;
		}

		return Ranges.Get(slot);
	}

	//repairs a profile read from disk or received from a client
	void Sanitize()
	{
		if (!Ranges)
		{
			Ranges = new array<ref VPPWeatherRange>;
		}

		while (Ranges.Count() < VPPWeatherIds.COUNT)
		{
			int missing = Ranges.Count();
			Ranges.Insert(DefaultRange(missing));
		}

		while (Ranges.Count() > VPPWeatherIds.COUNT)
		{
			int extra = Ranges.Count() - 1;
			Ranges.Remove(extra);
		}

		if (!Rules)
		{
			Rules = new VPPWeatherRules();
		}

		Rules.Clamp();
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			VPPWeatherRange range = Ranges.Get(slot);
			if (!range)
			{
				VPPWeatherRange fallback = DefaultRange(slot);
				Ranges.Set(slot, fallback);
				continue;
			}

			float lo = VPPWeatherIds.MinOf(slot);
			float hi = VPPWeatherIds.MaxOf(slot, Rules.WindMax);
			range.LimitMin = Math.Clamp(range.LimitMin, lo, hi);
			range.LimitMax = Math.Clamp(range.LimitMax, range.LimitMin, hi);
			float span = hi - lo;
			if (slot == VPPWeatherIds.WIND_DIR)
			{
				range.ChangeMin = Math.Clamp(range.ChangeMin, -span, span);
				range.ChangeMax = Math.Clamp(range.ChangeMax, range.ChangeMin, span);
			}
			else
			{
				range.ChangeMin = Math.Clamp(range.ChangeMin, 0, span);
				range.ChangeMax = Math.Clamp(range.ChangeMax, range.ChangeMin, span);
			}

			range.TimeMin = Math.Clamp(range.TimeMin, 10, 16000);
			range.TimeMax = Math.Clamp(range.TimeMax, range.TimeMin, 16000);
		}
	}
};

//one apply from the LIVE tab: Mask bit n = phenomenon slot n is set
class VPPWeatherApply : Managed
{
	int Mask;
	ref array<float> Values;
	ref array<float> Times;
	ref array<float> Holds;
	bool SetVolFog;
	float VolFogDistance;
	float VolFogHeight;
	float VolFogBias;
	float VolFogTime;

	void VPPWeatherApply()
	{
		Values = new array<float>;
		Times = new array<float>;
		Holds = new array<float>;
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			Values.Insert(0);
			Times.Insert(0);
			Holds.Insert(0);
		}
	}

	bool Has(int slot)
	{
		int bit = 1 << slot;
		return (Mask & bit) != 0;
	}

	void Put(int slot, float value, float time, float hold)
	{
		if (slot < 0 || slot >= VPPWeatherIds.COUNT)
		{
			return;
		}

		int bit = 1 << slot;
		Mask = Mask | bit;
		Values.Set(slot, value);
		Times.Set(slot, time);
		Holds.Set(slot, hold);
	}

	bool IsWellFormed()
	{
		if (!Values || !Times || !Holds)
		{
			return false;
		}

		return Values.Count() == VPPWeatherIds.COUNT && Times.Count() == VPPWeatherIds.COUNT && Holds.Count() == VPPWeatherIds.COUNT;
	}
};

//live snapshot the server sends to an open Weather menu
class VPPWeatherState : Managed
{
	int Mode;
	string WorldName;
	bool VolFogEnabled;
	bool SandstormSupported;
	bool SandstormActive;
	float SandstormMagnitude;
	float SandstormRemaining;
	ref array<float> Actual;
	ref array<float> Forecast;
	ref array<float> NextChange;
	ref array<float> LimitMin;
	ref array<float> LimitMax;
	float WindMaxNow;
	float VolFogDistance;
	float VolFogHeight;
	float VolFogBias;
	ref VPPWeatherRules Rules;
	ref VPPWeatherProfile Dynamic;
	int GameYear;
	int GameMonth;
	int GameDay;
	int GameHour;
	int GameMinute;
	ref array<string> Notes;
	ref array<ref VPPWeatherPreset> Presets;
	ref array<ref VPPWeatherScheduleEntry> Schedule;
	bool ScheduleEnabled;
	int ScheduleActive;
	float ScheduleActiveLeft;
	ref array<ref VPPTimePreset> TimePresets;
	float TimeSpeed;
	int ServerHour;
	int ServerMinute;
	int ServerWeekday;

	void VPPWeatherState()
	{
		Notes = new array<string>;
		Presets = new array<ref VPPWeatherPreset>;
		Schedule = new array<ref VPPWeatherScheduleEntry>;
		TimePresets = new array<ref VPPTimePreset>;
		ScheduleActive = -1;
		TimeSpeed = -1;
		Actual = new array<float>;
		Forecast = new array<float>;
		NextChange = new array<float>;
		LimitMin = new array<float>;
		LimitMax = new array<float>;
		Rules = new VPPWeatherRules();
		Dynamic = new VPPWeatherProfile();
	}
};

//a named weather setup (built-in or saved by an admin); Mask bit n = phenomenon slot n is part of it
class VPPWeatherPreset : Managed
{
	string Name;
	bool BuiltIn;
	string IconName;
	int Mask;
	ref array<float> Values;
	bool UseStorm;
	float StormDensity;
	float StormThreshold;
	float StormTimeout;
	bool WithSandstorm;

	void VPPWeatherPreset()
	{
		Values = new array<float>;
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			Values.Insert(0);
		}

		IconName = "cloud";
		StormDensity = 1;
		StormThreshold = 0.9;
		StormTimeout = 45;
	}

	bool Has(int slot)
	{
		int bit = 1 << slot;
		return (Mask & bit) != 0;
	}

	void SetValue(int slot, float value)
	{
		if (slot < 0 || slot >= VPPWeatherIds.COUNT)
		{
			return;
		}

		int bit = 1 << slot;
		Mask = Mask | bit;
		Values.Set(slot, value);
	}

	float GetValue(int slot)
	{
		if (!Values || slot < 0 || slot >= Values.Count())
		{
			return 0;
		}

		return Values.Get(slot);
	}

	void Sanitize()
	{
		if (!Values)
		{
			Values = new array<float>;
		}

		while (Values.Count() < VPPWeatherIds.COUNT)
		{
			Values.Insert(0);
		}

		while (Values.Count() > VPPWeatherIds.COUNT)
		{
			int extra = Values.Count() - 1;
			Values.Remove(extra);
		}

		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			float lo = VPPWeatherIds.MinOf(slot);
			float hi = VPPWeatherIds.MaxOf(slot, VPPWeatherIds.WIND_SPEED_CAP);
			float value = Values.Get(slot);
			float clamped = Math.Clamp(value, lo, hi);
			Values.Set(slot, clamped);
		}

		StormDensity = Math.Clamp(StormDensity, 0, 1);
		StormThreshold = Math.Clamp(StormThreshold, 0, 1.1);
		StormTimeout = Math.Clamp(StormTimeout, 1, 3600);
		if (IconName == "")
		{
			IconName = "cloud";
		}
	}

	static VPPWeatherPreset Make(string name, string icon, float overcast, float fog, float rain, float snow, float wind)
	{
		VPPWeatherPreset preset = new VPPWeatherPreset();
		preset.Name = name;
		preset.BuiltIn = true;
		preset.IconName = icon;
		preset.SetValue(VPPWeatherIds.OVERCAST, overcast);
		preset.SetValue(VPPWeatherIds.FOG, fog);
		preset.SetValue(VPPWeatherIds.RAIN, rain);
		preset.SetValue(VPPWeatherIds.SNOWFALL, snow);
		preset.SetValue(VPPWeatherIds.WIND_SPEED, wind);
		return preset;
	}

	//names are stringtable keys so every language sees its own; the sandstorm one only where the map supports it
	static array<ref VPPWeatherPreset> BuiltIns(bool sandstorm)
	{
		array<ref VPPWeatherPreset> list = new array<ref VPPWeatherPreset>;
		list.Insert(Make("#VSTR_WX_P_CLEAR", "sun", 0.05, 0, 0, 0, 2));
		list.Insert(Make("#VSTR_WX_P_PARTLY", "cloud", 0.4, 0.02, 0, 0, 4));
		list.Insert(Make("#VSTR_WX_P_OVERCAST", "cloud", 0.75, 0.05, 0, 0, 6));
		list.Insert(Make("#VSTR_WX_P_LIGHT_RAIN", "cloud_rain", 0.75, 0.05, 0.3, 0, 5));
		list.Insert(Make("#VSTR_WX_P_HEAVY_RAIN", "cloud_rain", 0.9, 0.1, 0.9, 0, 9));
		VPPWeatherPreset storm = Make("#VSTR_WX_P_THUNDERSTORM", "cloud_lightning", 1, 0.1, 1, 0, 14);
		storm.UseStorm = true;
		storm.StormDensity = 1;
		storm.StormThreshold = 0.85;
		storm.StormTimeout = 20;
		list.Insert(storm);
		list.Insert(Make("#VSTR_WX_P_FOG", "cloud_fog", 0.5, 0.6, 0, 0, 1));
		list.Insert(Make("#VSTR_WX_P_MIST", "cloud_fog", 0.3, 0.3, 0, 0, 1));
		list.Insert(Make("#VSTR_WX_P_LIGHT_SNOW", "cloud_snow", 0.75, 0.05, 0, 0.3, 4));
		VPPWeatherPreset blizzard = Make("#VSTR_WX_P_BLIZZARD", "snowflake", 1, 0.3, 0, 1, 19);
		blizzard.UseStorm = true;
		blizzard.StormDensity = 1;
		blizzard.StormThreshold = 0.98;
		blizzard.StormTimeout = 45;
		list.Insert(blizzard);
		if (sandstorm)
		{
			VPPWeatherPreset dust = Make("#VSTR_WX_P_SANDSTORM", "tornado", 0.85, 0, 0, 0, 19);
			dust.WithSandstorm = true;
			list.Insert(dust);
		}

		return list;
	}
};

//one scheduler line: at Hour:Minute (real server clock) on the Days bits (bit 0 = Monday ... bit 6 = Sunday)
class VPPWeatherScheduleEntry : Managed
{
	const static int EVERY_DAY = 127;

	bool Enabled;
	int Hour;
	int Minute;
	int Days;
	string Preset;
	int DurationMin;
	float Transition;

	void VPPWeatherScheduleEntry()
	{
		Enabled = true;
		Hour = 20;
		Days = EVERY_DAY;
		DurationMin = 30;
		Transition = 120;
	}

	bool OnDay(int weekday)
	{
		int bit = 1 << weekday;
		return (Days & bit) != 0;
	}

	void Sanitize()
	{
		Hour = Math.Clamp(Hour, 0, 23);
		Minute = Math.Clamp(Minute, 0, 59);
		Days = Days & EVERY_DAY;
		if (Days == 0)
		{
			Days = EVERY_DAY;
		}

		DurationMin = Math.Clamp(DurationMin, 1, 1440);
		Transition = Math.Clamp(Transition, 0, 1800);
	}
};

class VPPTimePreset : Managed
{
	string Name;
	int Year;
	int Month;
	int Day;
	int Hour;
	int Minute;

	void Sanitize()
	{
		Year = Math.Clamp(Year, 1000, 3000);
		Month = Math.Clamp(Month, 1, 12);
		Day = Math.Clamp(Day, 1, 31);
		Hour = Math.Clamp(Hour, 0, 23);
		Minute = Math.Clamp(Minute, 0, 59);
	}
};

class VPPWeatherClock
{
	//0 = Monday ... 6 = Sunday (Sakamoto)
	static int Weekday(int year, int month, int day)
	{
		array<int> offsets = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
		int y = year;
		if (month < 3)
		{
			y = y - 1;
		}

		int monthOffset = offsets.Get(month - 1);
		int sundayBased = (y + y / 4 - y / 100 + y / 400 + monthOffset + day) % 7;
		return (sundayBased + 6) % 7;
	}
};

//one phenomenon block of cfgweather.xml (current / limits / timelimits / changelimits / thresholds)
class VPPWeatherDefaultsPhen : Managed
{
	bool Present;
	float Actual;
	float Time;
	float Duration;
	float LimitMin;
	float LimitMax;
	float TimeMin;
	float TimeMax;
	float ChangeMin;
	float ChangeMax;
	bool HasThresholds;
	float ThrMin;
	float ThrMax;
	float ThrEnd;
};

//cfgweather.xml as the SERVER DEFAULTS tab edits it; slots follow VPPWeatherIds
class VPPWeatherDefaults : Managed
{
	bool Found;
	bool ParseOk;
	bool ReadOnly;
	bool BootEnabled;
	int BaseRevision;
	bool Enabled;
	bool Reset;
	ref array<ref VPPWeatherDefaultsPhen> Phen;
	bool StormPresent;
	float StormDensity;
	float StormThreshold;
	float StormTimeout;

	void VPPWeatherDefaults()
	{
		Phen = new array<ref VPPWeatherDefaultsPhen>;
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			Phen.Insert(new VPPWeatherDefaultsPhen());
		}

		Enabled = true;
		StormDensity = 1;
		StormThreshold = 0.9;
		StormTimeout = 45;
	}

	VPPWeatherDefaultsPhen Get(int slot)
	{
		if (!Phen || slot < 0 || slot >= Phen.Count())
		{
			return null;
		}

		return Phen.Get(slot);
	}

	bool IsWellFormed()
	{
		return Phen && Phen.Count() == VPPWeatherIds.COUNT;
	}

	static string ElementName(int slot)
	{
		if (slot == VPPWeatherIds.OVERCAST)
		{
			return "overcast";
		}

		if (slot == VPPWeatherIds.FOG)
		{
			return "fog";
		}

		if (slot == VPPWeatherIds.RAIN)
		{
			return "rain";
		}

		if (slot == VPPWeatherIds.SNOWFALL)
		{
			return "snowfall";
		}

		if (slot == VPPWeatherIds.WIND_DIR)
		{
			return "windDirection";
		}

		return "windMagnitude";
	}
};
