//natural weather values captured from the running server so NATURAL mode can be put back
class VPPWeatherBaseline : Managed
{
	bool Captured;
	ref array<ref VPPWeatherRange> Ranges;
	float WindMax;
	float GustMin;
	float GustMax;
	float GustSpeed;

	void VPPWeatherBaseline()
	{
		Ranges = new array<ref VPPWeatherRange>;
		WindMax = 20;
		GustMin = 0;
		GustMax = 1;
		GustSpeed = 1;
	}
};

//WeatherManager.json
class VPPWeatherSaved : Managed
{
	int Version;
	int Mode;
	ref VPPWeatherProfile Dynamic;
	ref VPPWeatherRules HoldRules;
	ref array<float> HoldValues;
	bool HoldVolFog;
	float HoldVolFogDistance;
	float HoldVolFogHeight;
	float HoldVolFogBias;
	ref VPPWeatherBaseline Baseline;
	ref array<ref VPPWeatherPreset> Presets;
	ref array<ref VPPWeatherScheduleEntry> Schedule;
	bool ScheduleEnabled;
	ref array<ref VPPTimePreset> TimePresets;
	float TimeSpeed;

	void VPPWeatherSaved()
	{
		Presets = new array<ref VPPWeatherPreset>;
		Schedule = new array<ref VPPWeatherScheduleEntry>;
		TimePresets = new array<ref VPPTimePreset>;
		TimeSpeed = -1;
		Version = 1;
		Mode = VPPWeatherIds.MODE_NATURAL;
		Dynamic = new VPPWeatherProfile();
		HoldRules = new VPPWeatherRules();
		HoldValues = new array<float>;
		Baseline = new VPPWeatherBaseline();
	}

	void Sanitize()
	{
		if (!VPPWeatherIds.IsValidMode(Mode))
		{
			Mode = VPPWeatherIds.MODE_NATURAL;
		}

		if (!Dynamic)
		{
			Dynamic = new VPPWeatherProfile();
		}

		Dynamic.Sanitize();
		if (!HoldRules)
		{
			HoldRules = new VPPWeatherRules();
		}

		HoldRules.Clamp();
		if (!HoldValues)
		{
			HoldValues = new array<float>;
		}

		if (!Baseline)
		{
			Baseline = new VPPWeatherBaseline();
		}

		if (!Baseline.Ranges)
		{
			Baseline.Ranges = new array<ref VPPWeatherRange>;
		}

		if (Baseline.Ranges.Count() != VPPWeatherIds.COUNT)
		{
			Baseline.Captured = false;
		}

		if (!Presets)
		{
			Presets = new array<ref VPPWeatherPreset>;
		}

		for (int presetIndex = Presets.Count() - 1; presetIndex >= 0; presetIndex--)
		{
			VPPWeatherPreset preset = Presets.Get(presetIndex);
			if (!preset || preset.Name == "")
			{
				Presets.Remove(presetIndex);
				continue;
			}

			preset.BuiltIn = false;
			preset.Sanitize();
		}

		if (!Schedule)
		{
			Schedule = new array<ref VPPWeatherScheduleEntry>;
		}

		for (int entryIndex = Schedule.Count() - 1; entryIndex >= 0; entryIndex--)
		{
			VPPWeatherScheduleEntry entry = Schedule.Get(entryIndex);
			if (!entry)
			{
				Schedule.Remove(entryIndex);
				continue;
			}

			entry.Sanitize();
		}

		if (!TimePresets)
		{
			TimePresets = new array<ref VPPTimePreset>;
		}

		for (int timeIndex = TimePresets.Count() - 1; timeIndex >= 0; timeIndex--)
		{
			VPPTimePreset timePreset = TimePresets.Get(timeIndex);
			if (!timePreset || timePreset.Name == "")
			{
				TimePresets.Remove(timeIndex);
				continue;
			}

			timePreset.Sanitize();
		}

		if (TimeSpeed >= 0)
		{
			TimeSpeed = Math.Clamp(TimeSpeed, 0.1, 64);
		}
	}
};

//an applied value the server keeps in place (limits widened, value re-set) until Until (weather time)
class VPPWeatherOverride : Managed
{
	int PhenSlot;
	float Value;
	float Until;

	void VPPWeatherOverride(int slot, float value, float until)
	{
		PhenSlot = slot;
		Value = value;
		Until = until;
	}
};

class WeatherManager : ConfigurablePlugin
{
	const static int BOOT_DELAY_MS = 3000;
	const static string SAVE_DIR = "$profile:VPPAdminTools/ConfigurablePlugins/WeatherManager";

	const static float RELEASE_DELAY_S = 45;

	const static int TICK_MS = 1000;
	const static float PRECIP_MARGIN = 0.05;
	const static int DEFER_MS = 1500;
	const static int SCHEDULE_MS = 15000;
	const static int MAX_PRESETS = 60;
	const static int MAX_SCHEDULE = 40;
	const static int MAX_TIME_PRESETS = 40;

	protected ref VPPWeatherSaved m_Saved;
	protected bool m_BootMissionWeather;
	protected ref array<ref VPPWeatherOverride> m_Overrides;
	protected ref VPPWeatherRules m_OverrideRules;
	protected float m_OverrideRulesUntil;
	protected ref array<string> m_Notes;
	protected ref VPPWeatherApply m_DeferredApply;
	protected string m_LastFiredKey;
	protected ref VPPWeatherDefaults m_CfgDefaults;
	protected int m_ScheduleActive;
	protected float m_ScheduleActiveEnd;

	void WeatherManager()
	{
		JSONPATH = SAVE_DIR + "/WeatherManager.json";
		m_Saved = new VPPWeatherSaved();
		m_Overrides = new array<ref VPPWeatherOverride>;
		m_Notes = new array<string>;
		m_ScheduleActive = -1;
		GetRPCManager().VAddRPC("RPC_WeatherManager", "RequestState", this, SingleplayerExecutionType.Server);
		GetRPCManager().VAddRPC("RPC_WeatherManager", "ApplyLive", this, SingleplayerExecutionType.Server);
		GetRPCManager().VAddRPC("RPC_WeatherManager", "SetMode", this, SingleplayerExecutionType.Server);
		GetRPCManager().VAddRPC("RPC_WeatherManager", "SaveDynamic", this, SingleplayerExecutionType.Server);
		GetRPCManager().VAddRPC("RPC_WeatherManager", "SaveHoldRules", this, SingleplayerExecutionType.Server);
		GetRPCManager().VAddRPC("RPC_WeatherManager", "SandstormControl", this, SingleplayerExecutionType.Server);
		GetRPCManager().VAddRPC("RPC_WeatherManager", "ApplyPreset", this, SingleplayerExecutionType.Server);
		GetRPCManager().VAddRPC("RPC_WeatherManager", "SavePreset", this, SingleplayerExecutionType.Server);
		GetRPCManager().VAddRPC("RPC_WeatherManager", "DeletePreset", this, SingleplayerExecutionType.Server);
		GetRPCManager().VAddRPC("RPC_WeatherManager", "SaveSchedule", this, SingleplayerExecutionType.Server);
		GetRPCManager().VAddRPC("RPC_WeatherManager", "ApplyTime", this, SingleplayerExecutionType.Server);
		GetRPCManager().VAddRPC("RPC_WeatherManager", "SaveTimePreset", this, SingleplayerExecutionType.Server);
		GetRPCManager().VAddRPC("RPC_WeatherManager", "ApplyTimePreset", this, SingleplayerExecutionType.Server);
		GetRPCManager().VAddRPC("RPC_WeatherManager", "DeleteTimePreset", this, SingleplayerExecutionType.Server);
		GetRPCManager().VAddRPC("RPC_WeatherManager", "SetTimeSpeed", this, SingleplayerExecutionType.Server);
		GetRPCManager().VAddRPC("RPC_WeatherManager", "RequestDefaults", this, SingleplayerExecutionType.Server);
		GetRPCManager().VAddRPC("RPC_WeatherManager", "SaveDefaults", this, SingleplayerExecutionType.Server);
	}

	override void OnInit()
	{
		if (!GetGame().IsServer())
		{
			return;
		}

		Load();
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(BootRestore, BOOT_DELAY_MS, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(TickOverrides, TICK_MS, true);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(TickSchedule, SCHEDULE_MS, true);
	}

	override void Load()
	{
		MakeDirectory(SAVE_DIR);
		if (FileExist(JSONPATH))
		{
			JsonFileLoader<VPPWeatherSaved>.JsonLoadFile(JSONPATH, m_Saved);
		}

		if (!m_Saved)
		{
			m_Saved = new VPPWeatherSaved();
		}

		m_Saved.Sanitize();
	}

	override void Save()
	{
		MakeDirectory(SAVE_DIR);
		JsonFileLoader<VPPWeatherSaved>.JsonSaveFile(JSONPATH, m_Saved);
	}

	int GetMode()
	{
		return m_Saved.Mode;
	}

	//----------------------------------------------------------------- boot

	protected void BootRestore()
	{
		m_BootMissionWeather = GetGame().GetWeather().GetMissionWeather();
		m_CfgDefaults = VPPWeatherCfgFile.Read();
		bool natural = m_Saved.Mode == VPPWeatherIds.MODE_NATURAL;
		if (natural || !m_Saved.Baseline.Captured)
		{
			CaptureBaseline();
		}

		ApplyMode(m_Saved.Mode, false);
		if (m_Saved.TimeSpeed >= 0)
		{
			GetGame().GetWorld().SetTimeMultiplier(m_Saved.TimeSpeed);
		}

		string modeText = m_Saved.Mode.ToString();
		GetSimpleLogger().Log("[WeatherManager] Started in mode " + modeText);
	}

	protected void CaptureBaseline()
	{
		Weather weather = GetGame().GetWeather();
		VPPWeatherBaseline baseline = m_Saved.Baseline;
		baseline.Ranges.Clear();
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			WeatherPhenomenon phen = PhenomenonOf(slot);
			VPPWeatherRange range = new VPPWeatherRange();
			if (phen)
			{
				float limitMin;
				float limitMax;
				float changeMin;
				float changeMax;
				float timeMin;
				float timeMax;
				phen.GetLimits(limitMin, limitMax);
				phen.GetForecastChangeLimits(changeMin, changeMax);
				phen.GetForecastTimeLimits(timeMin, timeMax);
				range.LimitMin = limitMin;
				range.LimitMax = limitMax;
				range.ChangeMin = changeMin;
				range.ChangeMax = changeMax;
				range.TimeMin = timeMin;
				range.TimeMax = timeMax;
			}

			baseline.Ranges.Insert(range);
		}

		float gustMin;
		float gustMax;
		float gustSpeed;
		weather.GetWindFunctionParams(gustMin, gustMax, gustSpeed);
		baseline.GustMin = gustMin;
		baseline.GustMax = gustMax;
		baseline.GustSpeed = gustSpeed;
		baseline.WindMax = weather.GetWindMaximumSpeed();
		baseline.Captured = true;
		Save();
	}

	//----------------------------------------------------------------- modes

	protected void ApplyMode(int mode, bool freezeCurrent)
	{
		Weather weather = GetGame().GetWeather();
		m_Overrides.Clear();
		m_OverrideRules = null;
		bool leavingHold = m_Saved.Mode == VPPWeatherIds.MODE_HOLD && mode != VPPWeatherIds.MODE_HOLD;
		if (mode == VPPWeatherIds.MODE_HOLD)
		{
			weather.MissionWeather(false);
			weather.SetWeatherUpdateFreeze(true);
			OpenLimits(m_Saved.HoldRules.WindMax);
			ApplyRules(m_Saved.HoldRules);
			if (freezeCurrent || m_Saved.HoldValues.Count() != VPPWeatherIds.COUNT)
			{
				StoreCurrentAsHold();
			}

			ApplyHoldValues(0);
		}
		else if (mode == VPPWeatherIds.MODE_DYNAMIC)
		{
			weather.SetWeatherUpdateFreeze(false);
			weather.MissionWeather(true);
			ApplyProfile(m_Saved.Dynamic);
		}
		else
		{
			mode = VPPWeatherIds.MODE_NATURAL;
			if (m_Saved.Mode != VPPWeatherIds.MODE_NATURAL)
			{
				RestoreBaseline();
			}

			weather.SetWeatherUpdateFreeze(false);
			bool cfgDriven = IsCfgWeatherEnabled();
			weather.MissionWeather(cfgDriven);
		}

		if (leavingHold)
		{
			ReleaseHeldValues();
		}

		m_Saved.Mode = mode;
	}

	//held values were set with a very long duration; let the next weather change come soon instead
	protected void ReleaseHeldValues()
	{
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			WeatherPhenomenon phen = PhenomenonOf(slot);
			if (!phen)
			{
				continue;
			}

			float delay = RELEASE_DELAY_S + slot * 10;
			phen.SetNextChange(delay);
		}
	}

	protected void OpenLimits(float windMax)
	{
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			WeatherPhenomenon phen = PhenomenonOf(slot);
			if (!phen)
			{
				continue;
			}

			float lo = VPPWeatherIds.MinOf(slot);
			float hi = VPPWeatherIds.MaxOf(slot, windMax);
			phen.SetLimits(lo, hi);
		}
	}

	protected void ApplyRules(VPPWeatherRules rules)
	{
		Weather weather = GetGame().GetWeather();
		weather.SetRainThresholds(rules.RainThrMin, rules.RainThrMax, rules.RainThrEnd);
		weather.SetSnowfallThresholds(rules.SnowThrMin, rules.SnowThrMax, rules.SnowThrEnd);
		weather.SetStorm(rules.StormDensity, rules.StormThreshold, rules.StormTimeout);
		weather.SetWindMaximumSpeed(rules.WindMax);
		if (rules.UseGusts)
		{
			weather.SetWindFunctionParams(rules.GustMin, rules.GustMax, rules.GustSpeed);
		}
	}

	protected void ApplyProfile(VPPWeatherProfile profile)
	{
		ApplyRules(profile.Rules);
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			WeatherPhenomenon phen = PhenomenonOf(slot);
			VPPWeatherRange range = profile.Get(slot);
			if (!phen || !range)
			{
				continue;
			}

			phen.SetLimits(range.LimitMin, range.LimitMax);
			phen.SetForecastChangeLimits(range.ChangeMin, range.ChangeMax);
			phen.SetForecastTimeLimits(range.TimeMin, range.TimeMax);
		}
	}

	protected void RestoreBaseline()
	{
		VPPWeatherBaseline baseline = m_Saved.Baseline;
		if (!baseline.Captured)
		{
			return;
		}

		Weather weather = GetGame().GetWeather();
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			WeatherPhenomenon phen = PhenomenonOf(slot);
			if (!phen || slot >= baseline.Ranges.Count())
			{
				continue;
			}

			VPPWeatherRange range = baseline.Ranges.Get(slot);
			phen.SetLimits(range.LimitMin, range.LimitMax);
			phen.SetForecastChangeLimits(range.ChangeMin, range.ChangeMax);
			phen.SetForecastTimeLimits(range.TimeMin, range.TimeMax);
		}

		weather.SetWindMaximumSpeed(baseline.WindMax);
		weather.SetWindFunctionParams(baseline.GustMin, baseline.GustMax, baseline.GustSpeed);
		VPPWeatherRules natural = NaturalRules();
		ApplyRules(natural);
	}

	//storm and threshold values the vanilla world scripts use (they set them again on every weather change)
	protected VPPWeatherRules NaturalRules()
	{
		VPPWeatherRules rules = new VPPWeatherRules();
		rules.WindMax = m_Saved.Baseline.WindMax;
		if (m_BootMissionWeather && m_CfgDefaults && m_CfgDefaults.ParseOk)
		{
			CfgRules(rules);
			rules.Clamp();
			return rules;
		}

		string world = GetGame().GetWorldName();
		world.ToLower();
		if (world == "chernarusplus")
		{
			rules.RainThrEnd = 60;
		}
		else if (world == "enoch")
		{
			rules.StormThreshold = 0.85;
			rules.StormTimeout = 20;
			rules.RainThrEnd = 60;
		}
		else if (world == "sakhal")
		{
			rules.StormThreshold = 0.98;
			rules.SnowThrMin = 0.3;
			rules.SnowThrEnd = 60;
		}
		else if (world == "nasdara")
		{
			rules.StormDensity = 0.1;
			rules.StormThreshold = 1.1;
			rules.StormTimeout = 120;
			rules.RainThrMin = 0.4;
		}

		rules.Clamp();
		return rules;
	}

	//cfgweather.xml drives the weather this session: its thresholds and storm are the natural rules
	protected void CfgRules(VPPWeatherRules rules)
	{
		VPPWeatherDefaultsPhen rain = m_CfgDefaults.Get(VPPWeatherIds.RAIN);
		VPPWeatherDefaultsPhen snow = m_CfgDefaults.Get(VPPWeatherIds.SNOWFALL);
		if (rain && rain.HasThresholds)
		{
			rules.RainThrMin = rain.ThrMin;
			rules.RainThrMax = rain.ThrMax;
			rules.RainThrEnd = rain.ThrEnd;
		}

		if (snow && snow.HasThresholds)
		{
			rules.SnowThrMin = snow.ThrMin;
			rules.SnowThrMax = snow.ThrMax;
			rules.SnowThrEnd = snow.ThrEnd;
		}

		if (m_CfgDefaults.StormPresent)
		{
			rules.StormDensity = m_CfgDefaults.StormDensity;
			rules.StormThreshold = m_CfgDefaults.StormThreshold;
			rules.StormTimeout = m_CfgDefaults.StormTimeout;
		}
	}

	//----------------------------------------------------------------- server defaults (cfgweather.xml)

	protected void SendDefaults(PlayerIdentity target)
	{
		VPPWeatherDefaults defaults = VPPWeatherCfgFile.Read();
		defaults.BootEnabled = m_BootMissionWeather;
		GetRPCManager().VSendRPC("RPC_WeatherUI", "HandleDefaults", new Param1<ref VPPWeatherDefaults>(defaults), true, target);
	}

	void RequestDefaults(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server || !sender)
		{
			return;
		}

		string senderId = sender.GetPlainId();
		if (!GetPermissionManager().VerifyPermission(senderId, "MenuWeatherManager", "", false))
		{
			return;
		}

		SendDefaults(sender);
	}

	void SaveDefaults(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server)
		{
			return;
		}

		Param1<ref VPPWeatherDefaults> data;
		if (!ctx.Read(data) || !data.param1)
		{
			return;
		}

		if (!CanUse(sender, "WeatherManager:EditServerDefaults"))
		{
			return;
		}

		VPPWeatherDefaults edited = data.param1;
		SanitizeDefaults(edited);
		string error = VPPWeatherCfgFile.Write(edited, sender);
		bool ok = error == "";
		if (ok)
		{
			LogAction(sender, "Saved cfgweather.xml");
		}

		GetRPCManager().VSendRPC("RPC_WeatherUI", "HandleDefaultsResult", new Param2<bool, string>(ok, error), true, sender);
		SendDefaults(sender);
	}

	protected void SanitizeDefaults(VPPWeatherDefaults edited)
	{
		if (!edited.IsWellFormed())
		{
			return;
		}

		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			VPPWeatherDefaultsPhen phen = edited.Get(slot);
			if (!phen)
			{
				continue;
			}

			float lo = VPPWeatherIds.MinOf(slot);
			float hi = VPPWeatherIds.MaxOf(slot, VPPWeatherIds.WIND_SPEED_CAP);
			float span = hi - lo;
			phen.Actual = Math.Clamp(phen.Actual, lo, hi);
			phen.Time = Math.Clamp(phen.Time, 0, 16384);
			phen.Duration = Math.Clamp(phen.Duration, 0, 32768);
			phen.LimitMin = Math.Clamp(phen.LimitMin, lo, hi);
			phen.LimitMax = Math.Clamp(phen.LimitMax, phen.LimitMin, hi);
			phen.TimeMin = Math.Clamp(phen.TimeMin, 0, 16384);
			phen.TimeMax = Math.Clamp(phen.TimeMax, phen.TimeMin, 16384);
			phen.ChangeMin = Math.Clamp(phen.ChangeMin, -span, span);
			phen.ChangeMax = Math.Clamp(phen.ChangeMax, phen.ChangeMin, span);
			phen.ThrMin = Math.Clamp(phen.ThrMin, 0, 1);
			phen.ThrMax = Math.Clamp(phen.ThrMax, phen.ThrMin, 1);
			phen.ThrEnd = Math.Clamp(phen.ThrEnd, 0, 3600);
		}

		edited.StormDensity = Math.Clamp(edited.StormDensity, 0, 1);
		edited.StormThreshold = Math.Clamp(edited.StormThreshold, 0, 1.1);
		edited.StormTimeout = Math.Clamp(edited.StormTimeout, 1, 3600);
	}

	protected void StoreCurrentAsHold()
	{
		m_Saved.HoldValues.Clear();
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			WeatherPhenomenon phen = PhenomenonOf(slot);
			float value = 0;
			if (phen)
			{
				value = phen.GetActual();
			}

			m_Saved.HoldValues.Insert(value);
		}
	}

	protected void ApplyHoldValues(float transition)
	{
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			WeatherPhenomenon phen = PhenomenonOf(slot);
			if (!phen || slot >= m_Saved.HoldValues.Count())
			{
				continue;
			}

			float value = m_Saved.HoldValues.Get(slot);
			phen.Set(value, transition, VPPWeatherIds.HOLD_FOREVER);
		}

		if (m_Saved.HoldVolFog)
		{
			Weather weather = GetGame().GetWeather();
			weather.SetDynVolFogDistanceDensity(m_Saved.HoldVolFogDistance, transition);
			weather.SetDynVolFogHeightDensity(m_Saved.HoldVolFogHeight, transition);
			weather.SetDynVolFogHeightBias(m_Saved.HoldVolFogBias, transition);
		}
	}

	//----------------------------------------------------------------- helpers

	protected WeatherPhenomenon PhenomenonOf(int slot)
	{
		Weather weather = GetGame().GetWeather();
		if (slot == VPPWeatherIds.OVERCAST)
		{
			return weather.GetOvercast();
		}

		if (slot == VPPWeatherIds.FOG)
		{
			return weather.GetFog();
		}

		if (slot == VPPWeatherIds.RAIN)
		{
			return weather.GetRain();
		}

		if (slot == VPPWeatherIds.SNOWFALL)
		{
			return weather.GetSnowfall();
		}

		if (slot == VPPWeatherIds.WIND_DIR)
		{
			return weather.GetWindDirection();
		}

		if (slot == VPPWeatherIds.WIND_SPEED)
		{
			return weather.GetWindMagnitude();
		}

		return null;
	}

	//cfgweather.xml with enable=1 turns MissionWeather on while the server loads
	protected bool IsCfgWeatherEnabled()
	{
		return m_BootMissionWeather;
	}

	static bool IsSandstormSupported()
	{
		string world = GetGame().GetWorldName();
		string path = "CfgWorlds " + world + " Weather Sandstorm startPosition";
		return GetGame().ConfigIsExisting(path);
	}

	protected bool CanUse(PlayerIdentity sender, string permission)
	{
		if (!sender)
		{
			return false;
		}

		string senderId = sender.GetPlainId();
		return GetPermissionManager().VerifyPermission(senderId, permission);
	}

	protected void LogAction(PlayerIdentity sender, string action)
	{
		string senderId = sender.GetPlainId();
		string senderName = sender.GetName();
		string message = "[WeatherManager] " + action;
		GetSimpleLogger().Log(message + " (" + senderName + ")");
		GetWebHooksManager().PostData(AdminActivityMessage, new AdminActivityMessage(senderId, senderName, message));
	}

	protected VPPWeatherState BuildState()
	{
		Weather weather = GetGame().GetWeather();
		VPPWeatherState state = new VPPWeatherState();
		state.Mode = m_Saved.Mode;
		state.WorldName = GetGame().GetWorldName();
		state.VolFogEnabled = weather.IsDynVolFogEnabled();
		state.SandstormSupported = IsSandstormSupported();
		state.WindMaxNow = weather.GetWindMaximumSpeed();
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			WeatherPhenomenon phen = PhenomenonOf(slot);
			float actual = 0;
			float forecast = 0;
			float nextChange = 0;
			float limitMin = 0;
			float limitMax = 1;
			if (phen)
			{
				actual = phen.GetActual();
				forecast = phen.GetForecast();
				nextChange = phen.GetNextChange();
				phen.GetLimits(limitMin, limitMax);
			}

			state.Actual.Insert(actual);
			state.Forecast.Insert(forecast);
			state.NextChange.Insert(nextChange);
			state.LimitMin.Insert(limitMin);
			state.LimitMax.Insert(limitMax);
		}

		state.VolFogDistance = weather.GetDynVolFogDistanceDensity();
		state.VolFogHeight = weather.GetDynVolFogHeightDensity();
		state.VolFogBias = weather.GetDynVolFogHeightBias();
		SandstormController sandstorm = weather.GetSandstorm();
		if (sandstorm && sandstorm.IsActive())
		{
			state.SandstormActive = true;
			state.SandstormMagnitude = sandstorm.GetMagnitude();
			state.SandstormRemaining = sandstorm.GetRemainingMovementDuration();
		}

		if (m_Saved.Mode == VPPWeatherIds.MODE_HOLD)
		{
			state.Rules.CopyFrom(m_Saved.HoldRules);
		}
		else if (m_Saved.Mode == VPPWeatherIds.MODE_DYNAMIC)
		{
			state.Rules.CopyFrom(m_Saved.Dynamic.Rules);
		}
		else
		{
			VPPWeatherRules natural = NaturalRules();
			state.Rules.CopyFrom(natural);
		}

		state.Dynamic = m_Saved.Dynamic;
		int year;
		int month;
		int day;
		int hour;
		int minute;
		GetGame().GetWorld().GetDate(year, month, day, hour, minute);
		state.GameYear = year;
		state.GameMonth = month;
		state.GameDay = day;
		state.GameHour = hour;
		state.GameMinute = minute;
		return state;
	}

	protected void SendState(PlayerIdentity target)
	{
		VPPWeatherState state = BuildState();
		state.Notes.InsertAll(m_Notes);
		m_Notes.Clear();
		FillPhase2State(state);
		GetRPCManager().VSendRPC("RPC_WeatherUI", "HandleState", new Param1<ref VPPWeatherState>(state), true, target);
	}

	//----------------------------------------------------------------- RPCs

	void RequestState(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server || !sender)
		{
			return;
		}

		string senderId = sender.GetPlainId();
		if (!GetPermissionManager().VerifyPermission(senderId, "MenuWeatherManager", "", false))
		{
			return;
		}

		SendState(sender);
	}

	void ApplyLive(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server)
		{
			return;
		}

		Param1<ref VPPWeatherApply> data;
		if (!ctx.Read(data) || !data.param1)
		{
			return;
		}

		if (!CanUse(sender, "WeatherManager:ApplyWeather"))
		{
			return;
		}

		VPPWeatherApply apply = data.param1;
		if (!apply.IsWellFormed())
		{
			return;
		}

		m_Notes.Clear();
		ApplyChange(apply, null);
		LogAction(sender, "Applied live weather");
		SendState(sender);
	}

	//shared by LIVE, presets and the scheduler: prerequisites, then the mode-specific apply
	protected void ApplyChange(VPPWeatherApply apply, VPPWeatherPreset stormFrom)
	{
		VPPWeatherRules rules = new VPPWeatherRules();
		VPPWeatherRules current = CurrentRules();
		rules.CopyFrom(current);
		bool stormChanged = false;
		if (stormFrom && stormFrom.UseStorm)
		{
			rules.StormDensity = stormFrom.StormDensity;
			rules.StormThreshold = stormFrom.StormThreshold;
			rules.StormTimeout = stormFrom.StormTimeout;
			stormChanged = true;
		}

		ClampApply(apply);
		array<float> targets = TargetsAfter(apply);
		bool windChanged = EnsureWindLimit(apply, rules);
		bool rainChanged = EnsurePrecipitation(apply, targets, rules, VPPWeatherIds.RAIN);
		bool snowChanged = EnsurePrecipitation(apply, targets, rules, VPPWeatherIds.SNOWFALL);
		bool rulesChanged = windChanged || rainChanged || snowChanged || stormChanged;
		float rulesUntil = LatestEnd(apply);
		bool skyTouched = apply.Has(VPPWeatherIds.OVERCAST) || rulesChanged;
		VPPWeatherApply deferred = null;
		if (skyTouched)
		{
			deferred = SplitPrecipitation(apply);
		}

		if (m_Saved.Mode == VPPWeatherIds.MODE_HOLD)
		{
			ApplyHeld(apply, rules, rulesChanged);
		}
		else
		{
			ApplyTimed(apply, rules, rulesChanged, rulesUntil);
		}

		//rain and snow go in a moment later, once the sky and the rules already allow them
		if (deferred)
		{
			m_DeferredApply = deferred;
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(ApplyDeferred);
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(ApplyDeferred, DEFER_MS, false);
		}

		if (apply.SetVolFog)
		{
			ApplyVolFog(apply);
		}
	}

	//keeps the values inside what the engine accepts
	protected void ClampApply(VPPWeatherApply apply)
	{
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			if (!apply.Has(slot))
			{
				continue;
			}

			float lo = VPPWeatherIds.MinOf(slot);
			float hi = VPPWeatherIds.MaxOf(slot, VPPWeatherIds.WIND_SPEED_CAP);
			if (slot == VPPWeatherIds.WIND_SPEED)
			{
				lo = VPPWeatherIds.WIND_SPEED_MIN;
			}

			float value = Math.Clamp(apply.Values.Get(slot), lo, hi);
			float time = Math.Clamp(apply.Times.Get(slot), 0, 3600);
			float hold = Math.Clamp(apply.Holds.Get(slot), 0, VPPWeatherIds.HOLD_FOREVER);
			apply.Values.Set(slot, value);
			apply.Times.Set(slot, time);
			apply.Holds.Set(slot, hold);
		}
	}

	//the value each phenomenon heads to once this apply is done
	protected array<float> TargetsAfter(VPPWeatherApply apply)
	{
		array<float> targets = new array<float>;
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			float value = 0;
			if (apply.Has(slot))
			{
				value = apply.Values.Get(slot);
			}
			else
			{
				WeatherPhenomenon phen = PhenomenonOf(slot);
				if (phen)
				{
					value = phen.GetForecast();
				}
			}

			targets.Insert(value);
		}

		return targets;
	}

	//a wind speed above the wind ceiling would be cut down by the engine
	protected bool EnsureWindLimit(VPPWeatherApply apply, VPPWeatherRules rules)
	{
		if (!apply.Has(VPPWeatherIds.WIND_SPEED))
		{
			return false;
		}

		float speed = apply.Values.Get(VPPWeatherIds.WIND_SPEED);
		float ceiling = GetGame().GetWeather().GetWindMaximumSpeed();
		if (speed <= rules.WindMax && speed <= ceiling)
		{
			return false;
		}

		float raised = Math.Ceil(speed);
		rules.WindMax = Math.Clamp(raised, speed, VPPWeatherIds.WIND_SPEED_CAP);
		AddNote("AUTO_WINDMAX", rules.WindMax, VPPWeatherIds.WIND_SPEED);
		return true;
	}

	//rain and snow only fall while the overcast is inside their thresholds
	protected bool EnsurePrecipitation(VPPWeatherApply apply, array<float> targets, VPPWeatherRules rules, int slot)
	{
		if (!apply.Has(slot) || apply.Values.Get(slot) <= 0.001)
		{
			return false;
		}

		bool rain = slot == VPPWeatherIds.RAIN;
		float thrMin = rules.SnowThrMin;
		float thrMax = rules.SnowThrMax;
		if (rain)
		{
			thrMin = rules.RainThrMin;
			thrMax = rules.RainThrMax;
		}

		//the engine checks the sky as it is right now, so the current overcast must qualify too
		float overcast = targets.Get(VPPWeatherIds.OVERCAST);
		float actual = PhenomenonOf(VPPWeatherIds.OVERCAST).GetActual();
		bool explicitSky = apply.Has(VPPWeatherIds.OVERCAST);
		float skyLow = Math.Min(overcast, actual);
		float skyHigh = Math.Max(overcast, actual);
		if (explicitSky && apply.Times.Get(VPPWeatherIds.OVERCAST) <= 0)
		{
			skyLow = overcast;
			skyHigh = overcast;
		}

		if (skyLow >= thrMin && skyHigh <= thrMax)
		{
			return false;
		}

		if (explicitSky)
		{
			float newMin = Math.Clamp(skyLow - 0.02, 0, 1);
			float newMax = Math.Max(thrMax, skyHigh);
			if (rain)
			{
				rules.RainThrMin = Math.Min(thrMin, newMin);
				rules.RainThrMax = newMax;
				AddNote("AUTO_THRESHOLD_RAIN", rules.RainThrMin, VPPWeatherIds.OVERCAST);
			}
			else
			{
				rules.SnowThrMin = Math.Min(thrMin, newMin);
				rules.SnowThrMax = newMax;
				AddNote("AUTO_THRESHOLD_SNOW", rules.SnowThrMin, VPPWeatherIds.OVERCAST);
			}

			return true;
		}

		//no transition: the sky has to qualify the moment the rain or snow is set
		float raised = Math.Clamp(thrMin + PRECIP_MARGIN, thrMin, thrMax);
		if (actual >= thrMin && actual <= thrMax)
		{
			raised = actual;
		}

		float hold = apply.Holds.Get(slot);
		float precipTime = apply.Times.Get(slot);
		hold = hold + precipTime;
		apply.Put(VPPWeatherIds.OVERCAST, raised, 0, hold);
		targets.Set(VPPWeatherIds.OVERCAST, raised);
		if (rain)
		{
			AddNote("AUTO_OVERCAST_RAIN", raised, VPPWeatherIds.OVERCAST);
		}
		else
		{
			AddNote("AUTO_OVERCAST_SNOW", raised, VPPWeatherIds.OVERCAST);
		}

		return false;
	}

	//HOLD: everything stays until changed, so rule changes are saved with the hold rules
	protected void ApplyHeld(VPPWeatherApply apply, VPPWeatherRules rules, bool rulesChanged)
	{
		if (rulesChanged)
		{
			m_Saved.HoldRules.CopyFrom(rules);
			OpenLimits(rules.WindMax);
			ApplyRules(rules);
		}

		if (m_Saved.HoldValues.Count() != VPPWeatherIds.COUNT)
		{
			StoreCurrentAsHold();
		}

		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			WeatherPhenomenon phen = PhenomenonOf(slot);
			if (!apply.Has(slot) || !phen)
			{
				continue;
			}

			float value = apply.Values.Get(slot);
			float time = apply.Times.Get(slot);
			m_Saved.HoldValues.Set(slot, value);
			phen.Set(value, time, VPPWeatherIds.HOLD_FOREVER);
		}

		Save();
	}

	//NATURAL / DYNAMIC: the value is kept in place for its transition + hold, then the weather moves on
	protected void ApplyTimed(VPPWeatherApply apply, VPPWeatherRules rules, bool rulesChanged, float rulesUntil)
	{
		float now = GetGame().GetWeather().GetTime();
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			WeatherPhenomenon phen = PhenomenonOf(slot);
			if (!apply.Has(slot) || !phen)
			{
				continue;
			}

			float value = apply.Values.Get(slot);
			float time = apply.Times.Get(slot);
			float hold = apply.Holds.Get(slot);
			float until = now + time + hold;
			if (WidenLimits(phen, value))
			{
				AddNote("AUTO_RANGE", slot, slot);
			}

			phen.Set(value, time, hold);
			RemoveOverride(slot);
			m_Overrides.Insert(new VPPWeatherOverride(slot, value, until));
		}

		if (rulesChanged)
		{
			m_OverrideRules = rules;
			m_OverrideRulesUntil = rulesUntil;
			ApplyRules(rules);
		}
	}

	//weather time at which the longest change of this apply ends
	protected float LatestEnd(VPPWeatherApply apply)
	{
		float now = GetGame().GetWeather().GetTime();
		float latest = now;
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			if (!apply.Has(slot))
			{
				continue;
			}

			float slotEnd = now + apply.Times.Get(slot) + apply.Holds.Get(slot);
			latest = Math.Max(latest, slotEnd);
		}

		return latest;
	}

	//moves rain and snow (when they are turned on) into their own apply
	protected VPPWeatherApply SplitPrecipitation(VPPWeatherApply apply)
	{
		VPPWeatherApply split = new VPPWeatherApply();
		bool any = false;
		array<int> precipitation = {VPPWeatherIds.RAIN, VPPWeatherIds.SNOWFALL};
		foreach (int slot : precipitation)
		{
			if (!apply.Has(slot) || apply.Values.Get(slot) <= 0.001)
			{
				continue;
			}

			float value = apply.Values.Get(slot);
			float time = apply.Times.Get(slot);
			float hold = apply.Holds.Get(slot);
			split.Put(slot, value, time, hold);
			int bit = 1 << slot;
			apply.Mask = apply.Mask - bit;
			any = true;
		}

		if (!any)
		{
			return null;
		}

		return split;
	}

	protected void ApplyDeferred()
	{
		VPPWeatherApply deferred = m_DeferredApply;
		m_DeferredApply = null;
		if (!deferred)
		{
			return;
		}

		if (m_Saved.Mode == VPPWeatherIds.MODE_HOLD)
		{
			ApplyHeld(deferred, null, false);
			return;
		}

		ApplyTimed(deferred, null, false, 0);
	}

	protected void ApplyVolFog(VPPWeatherApply apply)
	{
		Weather weather = GetGame().GetWeather();
		float distance = Math.Clamp(apply.VolFogDistance, 0, 1);
		float height = Math.Clamp(apply.VolFogHeight, 0, 1);
		float bias = Math.Clamp(apply.VolFogBias, -VPPWeatherIds.VOLFOG_BIAS_CAP, VPPWeatherIds.VOLFOG_BIAS_CAP);
		float fogTime = Math.Clamp(apply.VolFogTime, 0, 3600);
		weather.SetDynVolFogDistanceDensity(distance, fogTime);
		weather.SetDynVolFogHeightDensity(height, fogTime);
		weather.SetDynVolFogHeightBias(bias, fogTime);
		if (m_Saved.Mode != VPPWeatherIds.MODE_HOLD)
		{
			return;
		}

		m_Saved.HoldVolFog = true;
		m_Saved.HoldVolFogDistance = distance;
		m_Saved.HoldVolFogHeight = height;
		m_Saved.HoldVolFogBias = bias;
		Save();
	}

	//the engine keeps every phenomenon inside its limits; widen them so the value is not cut
	protected bool WidenLimits(WeatherPhenomenon phen, float value)
	{
		float limitMin;
		float limitMax;
		phen.GetLimits(limitMin, limitMax);
		if (value >= limitMin && value <= limitMax)
		{
			return false;
		}

		float newMin = Math.Min(limitMin, value);
		float newMax = Math.Max(limitMax, value);
		phen.SetLimits(newMin, newMax);
		return true;
	}

	protected void RemoveOverride(int slot)
	{
		for (int index = m_Overrides.Count() - 1; index >= 0; index--)
		{
			VPPWeatherOverride entry = m_Overrides.Get(index);
			if (entry.PhenSlot == slot)
			{
				m_Overrides.Remove(index);
			}
		}
	}

	//the map scripts put their own limits and rules back on every weather change; keep the admin's change in place
	protected void TickOverrides()
	{
		if (m_Saved.Mode == VPPWeatherIds.MODE_HOLD)
		{
			m_Overrides.Clear();
			m_OverrideRules = null;
			return;
		}

		float now = GetGame().GetWeather().GetTime();
		for (int index = m_Overrides.Count() - 1; index >= 0; index--)
		{
			VPPWeatherOverride entry = m_Overrides.Get(index);
			WeatherPhenomenon phen = PhenomenonOf(entry.PhenSlot);
			if (!phen)
			{
				m_Overrides.Remove(index);
				continue;
			}

			if (now >= entry.Until)
			{
				int expiredSlot = entry.PhenSlot;
				m_Overrides.Remove(index);
				RestoreSlotLimits(expiredSlot);
				continue;
			}

			WidenLimits(phen, entry.Value);
			float forecast = phen.GetForecast();
			if (Math.AbsFloat(forecast - entry.Value) > 0.005)
			{
				float remaining = entry.Until - now;
				phen.Set(entry.Value, 3, remaining);
			}
		}

		if (!m_OverrideRules)
		{
			return;
		}

		if (now >= m_OverrideRulesUntil)
		{
			m_OverrideRules = null;
			VPPWeatherRules baseRules = CurrentRules();
			ApplyRules(baseRules);
			return;
		}

		ApplyRules(m_OverrideRules);
	}

	protected void RestoreSlotLimits(int slot)
	{
		WeatherPhenomenon phen = PhenomenonOf(slot);
		if (!phen)
		{
			return;
		}

		VPPWeatherRange range = null;
		if (m_Saved.Mode == VPPWeatherIds.MODE_DYNAMIC)
		{
			range = m_Saved.Dynamic.Get(slot);
		}
		else if (m_Saved.Baseline.Captured && slot < m_Saved.Baseline.Ranges.Count())
		{
			range = m_Saved.Baseline.Ranges.Get(slot);
		}

		if (range)
		{
			phen.SetLimits(range.LimitMin, range.LimitMax);
		}
	}

	//rules in force for the current mode (before any timed override)
	protected VPPWeatherRules CurrentRules()
	{
		if (m_Saved.Mode == VPPWeatherIds.MODE_HOLD)
		{
			return m_Saved.HoldRules;
		}

		if (m_Saved.Mode == VPPWeatherIds.MODE_DYNAMIC)
		{
			return m_Saved.Dynamic.Rules;
		}

		return NaturalRules();
	}

	//"KEY;value;slot": the client turns it into a localized toast
	protected void AddNote(string key, float value, int slot)
	{
		string valueText = value.ToString();
		string slotText = slot.ToString();
		m_Notes.Insert(key + ";" + valueText + ";" + slotText);
	}

	//----------------------------------------------------------------- presets

	protected array<ref VPPWeatherPreset> AllPresets()
	{
		bool sandstorm = IsSandstormSupported();
		array<ref VPPWeatherPreset> list = VPPWeatherPreset.BuiltIns(sandstorm);
		foreach (VPPWeatherPreset custom : m_Saved.Presets)
		{
			list.Insert(custom);
		}

		return list;
	}

	protected VPPWeatherPreset FindPreset(string name)
	{
		array<ref VPPWeatherPreset> list = AllPresets();
		foreach (VPPWeatherPreset preset : list)
		{
			if (preset.Name == name)
			{
				return preset;
			}
		}

		return null;
	}

	protected int FindCustomPreset(string name)
	{
		for (int index = 0; index < m_Saved.Presets.Count(); index++)
		{
			VPPWeatherPreset preset = m_Saved.Presets.Get(index);
			if (preset.Name == name)
			{
				return index;
			}
		}

		return -1;
	}

	protected void ApplyPresetInternal(VPPWeatherPreset preset, float transition, float hold)
	{
		VPPWeatherApply apply = new VPPWeatherApply();
		for (int slot = 0; slot < VPPWeatherIds.COUNT; slot++)
		{
			if (!preset.Has(slot))
			{
				continue;
			}

			float value = preset.GetValue(slot);
			apply.Put(slot, value, transition, hold);
		}

		ApplyChange(apply, preset);
		if (!preset.WithSandstorm || !IsSandstormSupported())
		{
			return;
		}

		SandstormController sandstorm = GetGame().GetWeather().GetSandstorm();
		if (sandstorm && !sandstorm.IsActive())
		{
			float fade = Math.Clamp(transition, 10, 600);
			sandstorm.Start(fade, false);
		}
	}

	void ApplyPreset(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server)
		{
			return;
		}

		Param3<string, float, float> data;
		if (!ctx.Read(data))
		{
			return;
		}

		if (!CanUse(sender, "WeatherManager:ApplyPreset"))
		{
			return;
		}

		VPPWeatherPreset preset = FindPreset(data.param1);
		if (!preset)
		{
			return;
		}

		float transition = Math.Clamp(data.param2, 0, 3600);
		float hold = Math.Clamp(data.param3, 0, VPPWeatherIds.HOLD_FOREVER);
		m_Notes.Clear();
		ApplyPresetInternal(preset, transition, hold);
		string presetName = Widget.TranslateString(preset.Name);
		LogAction(sender, "Applied weather preset " + presetName);
		SendState(sender);
	}

	//saves the weather as it is right now under a name (same name = replaced)
	void SavePreset(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server)
		{
			return;
		}

		Param2<string, string> data;
		if (!ctx.Read(data))
		{
			return;
		}

		if (!CanUse(sender, "WeatherManager:SavePreset"))
		{
			return;
		}

		string name = data.param1;
		name = name.Trim();
		if (name == "" || name.Length() > 40 || name.IndexOf("#") == 0)
		{
			return;
		}

		VPPWeatherPreset preset = new VPPWeatherPreset();
		preset.Name = name;
		preset.IconName = data.param2;
		array<int> captured = {VPPWeatherIds.OVERCAST, VPPWeatherIds.FOG, VPPWeatherIds.RAIN, VPPWeatherIds.SNOWFALL, VPPWeatherIds.WIND_SPEED};
		foreach (int slot : captured)
		{
			WeatherPhenomenon phen = PhenomenonOf(slot);
			if (phen)
			{
				float actual = phen.GetActual();
				preset.SetValue(slot, actual);
			}
		}

		if (m_Saved.Mode != VPPWeatherIds.MODE_NATURAL)
		{
			VPPWeatherRules rules = CurrentRules();
			preset.UseStorm = true;
			preset.StormDensity = rules.StormDensity;
			preset.StormThreshold = rules.StormThreshold;
			preset.StormTimeout = rules.StormTimeout;
		}

		preset.Sanitize();
		int existing = FindCustomPreset(name);
		if (existing > -1)
		{
			m_Saved.Presets.Set(existing, preset);
		}
		else
		{
			if (m_Saved.Presets.Count() >= MAX_PRESETS)
			{
				return;
			}

			m_Saved.Presets.Insert(preset);
		}

		Save();
		LogAction(sender, "Saved weather preset " + name);
		SendState(sender);
	}

	void DeletePreset(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server)
		{
			return;
		}

		Param1<string> data;
		if (!ctx.Read(data))
		{
			return;
		}

		if (!CanUse(sender, "WeatherManager:DeletePreset"))
		{
			return;
		}

		int index = FindCustomPreset(data.param1);
		if (index < 0)
		{
			return;
		}

		m_Saved.Presets.Remove(index);
		Save();
		LogAction(sender, "Deleted weather preset " + data.param1);
		SendState(sender);
	}

	//----------------------------------------------------------------- scheduler (real server clock)

	void SaveSchedule(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server)
		{
			return;
		}

		Param2<ref array<ref VPPWeatherScheduleEntry>, bool> data;
		if (!ctx.Read(data) || !data.param1)
		{
			return;
		}

		if (!CanUse(sender, "WeatherManager:Schedule"))
		{
			return;
		}

		array<ref VPPWeatherScheduleEntry> entries = data.param1;
		m_Saved.Schedule.Clear();
		foreach (VPPWeatherScheduleEntry entry : entries)
		{
			if (!entry || m_Saved.Schedule.Count() >= MAX_SCHEDULE)
			{
				continue;
			}

			entry.Sanitize();
			m_Saved.Schedule.Insert(entry);
		}

		m_Saved.ScheduleEnabled = data.param2;
		m_LastFiredKey = "";
		Save();
		LogAction(sender, "Saved the weather schedule");
		TickSchedule();
		SendState(sender);
	}

	protected void TickSchedule()
	{
		m_ScheduleActive = -1;
		m_ScheduleActiveEnd = 0;
		if (!m_Saved.ScheduleEnabled || m_Saved.Mode == VPPWeatherIds.MODE_HOLD)
		{
			return;
		}

		int year;
		int month;
		int day;
		int hour;
		int minute;
		int second;
		GetYearMonthDay(year, month, day);
		GetHourMinuteSecond(hour, minute, second);
		int weekday = VPPWeatherClock.Weekday(year, month, day);
		int yesterday = (weekday + 6) % 7;
		int nowMinutes = hour * 60 + minute;
		string yearText = year.ToString();
		string monthText = month.ToString();
		string dayText = day.ToString();
		string today = yearText + "-" + monthText + "-" + dayText;
		int best = -1;
		int bestStart = -100000;
		int bestEnd = 0;
		string bestKey = "";
		for (int index = 0; index < m_Saved.Schedule.Count(); index++)
		{
			VPPWeatherScheduleEntry entry = m_Saved.Schedule.Get(index);
			if (!entry.Enabled)
			{
				continue;
			}

			int start = entry.Hour * 60 + entry.Minute;
			int stop = start + entry.DurationMin;
			string indexText = index.ToString();
			int startedAt = 0;
			string key = "";
			if (entry.OnDay(weekday) && nowMinutes >= start && nowMinutes < stop)
			{
				startedAt = start;
				key = today + "/" + indexText;
			}
			else if (stop > 1440 && entry.OnDay(yesterday) && nowMinutes < stop - 1440)
			{
				startedAt = start - 1440;
				key = "after " + today + "/" + indexText;
			}
			else
			{
				continue;
			}

			if (startedAt > bestStart)
			{
				best = index;
				bestStart = startedAt;
				bestEnd = startedAt + entry.DurationMin;
				bestKey = key;
			}
		}

		if (best < 0)
		{
			return;
		}

		m_ScheduleActive = best;
		int leftMinutes = bestEnd - nowMinutes;
		m_ScheduleActiveEnd = leftMinutes * 60 - second;
		if (bestKey == m_LastFiredKey)
		{
			return;
		}

		m_LastFiredKey = bestKey;
		VPPWeatherScheduleEntry fired = m_Saved.Schedule.Get(best);
		VPPWeatherPreset preset = FindPreset(fired.Preset);
		if (!preset)
		{
			GetSimpleLogger().Log("[WeatherManager] Schedule: preset not found: " + fired.Preset);
			return;
		}

		float hold = Math.Max(m_ScheduleActiveEnd - fired.Transition, 0);
		m_Notes.Clear();
		ApplyPresetInternal(preset, fired.Transition, hold);
		m_Notes.Clear();
		string presetName = Widget.TranslateString(preset.Name);
		GetSimpleLogger().Log("[WeatherManager] Schedule applied " + presetName);
	}

	//----------------------------------------------------------------- time

	void ApplyTime(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server)
		{
			return;
		}

		Param5<int, int, int, int, int> data;
		if (!ctx.Read(data))
		{
			return;
		}

		if (!CanUse(sender, "WeatherManager:ApplyTime"))
		{
			return;
		}

		VPPTimePreset when = new VPPTimePreset();
		when.Year = data.param1;
		when.Month = data.param2;
		when.Day = data.param3;
		when.Hour = data.param4;
		when.Minute = data.param5;
		SetGameDate(when);
		LogAction(sender, "Set the time");
		SendState(sender);
	}

	protected void SetGameDate(VPPTimePreset when)
	{
		when.Sanitize();
		GetGame().GetWorld().SetDate(when.Year, when.Month, when.Day, when.Hour, when.Minute);
	}

	void SaveTimePreset(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server)
		{
			return;
		}

		Param1<ref VPPTimePreset> data;
		if (!ctx.Read(data) || !data.param1)
		{
			return;
		}

		if (!CanUse(sender, "WeatherManager:SaveTimePreset"))
		{
			return;
		}

		VPPTimePreset preset = data.param1;
		string name = preset.Name;
		name = name.Trim();
		if (name == "" || name.Length() > 40)
		{
			return;
		}

		preset.Name = name;
		preset.Sanitize();
		int existing = FindTimePreset(name);
		if (existing > -1)
		{
			m_Saved.TimePresets.Set(existing, preset);
		}
		else if (m_Saved.TimePresets.Count() < MAX_TIME_PRESETS)
		{
			m_Saved.TimePresets.Insert(preset);
		}

		Save();
		LogAction(sender, "Saved time preset " + name);
		SendState(sender);
	}

	void ApplyTimePreset(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server)
		{
			return;
		}

		Param1<string> data;
		if (!ctx.Read(data))
		{
			return;
		}

		if (!CanUse(sender, "WeatherManager:ApplyTimePreset"))
		{
			return;
		}

		int index = FindTimePreset(data.param1);
		if (index < 0)
		{
			return;
		}

		VPPTimePreset preset = m_Saved.TimePresets.Get(index);
		SetGameDate(preset);
		LogAction(sender, "Applied time preset " + data.param1);
		SendState(sender);
	}

	void DeleteTimePreset(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server)
		{
			return;
		}

		Param1<string> data;
		if (!ctx.Read(data))
		{
			return;
		}

		if (!CanUse(sender, "WeatherManager:DeleteTimePreset"))
		{
			return;
		}

		int index = FindTimePreset(data.param1);
		if (index < 0)
		{
			return;
		}

		m_Saved.TimePresets.Remove(index);
		Save();
		LogAction(sender, "Deleted time preset " + data.param1);
		SendState(sender);
	}

	protected int FindTimePreset(string name)
	{
		for (int index = 0; index < m_Saved.TimePresets.Count(); index++)
		{
			VPPTimePreset preset = m_Saved.TimePresets.Get(index);
			if (preset.Name == name)
			{
				return index;
			}
		}

		return -1;
	}

	//below 0 = back to the server config (day and night acceleration from serverDZ.cfg)
	void SetTimeSpeed(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server)
		{
			return;
		}

		Param1<float> data;
		if (!ctx.Read(data))
		{
			return;
		}

		if (!CanUse(sender, "WeatherManager:ApplyTime"))
		{
			return;
		}

		float speed = data.param1;
		if (speed < 0)
		{
			speed = -1;
		}
		else
		{
			speed = Math.Clamp(speed, 0.1, 64);
		}

		m_Saved.TimeSpeed = speed;
		GetGame().GetWorld().SetTimeMultiplier(speed);
		Save();
		string speedText = speed.ToString();
		LogAction(sender, "Set the time speed to " + speedText);
		SendState(sender);
	}

	protected void FillPhase2State(VPPWeatherState state)
	{
		array<ref VPPWeatherPreset> presets = AllPresets();
		foreach (VPPWeatherPreset preset : presets)
		{
			state.Presets.Insert(preset);
		}

		foreach (VPPWeatherScheduleEntry entry : m_Saved.Schedule)
		{
			state.Schedule.Insert(entry);
		}

		foreach (VPPTimePreset timePreset : m_Saved.TimePresets)
		{
			state.TimePresets.Insert(timePreset);
		}

		state.ScheduleEnabled = m_Saved.ScheduleEnabled;
		state.ScheduleActive = m_ScheduleActive;
		state.ScheduleActiveLeft = m_ScheduleActiveEnd;
		state.TimeSpeed = m_Saved.TimeSpeed;
		int year;
		int month;
		int day;
		int hour;
		int minute;
		int second;
		GetYearMonthDay(year, month, day);
		GetHourMinuteSecond(hour, minute, second);
		state.ServerHour = hour;
		state.ServerMinute = minute;
		state.ServerWeekday = VPPWeatherClock.Weekday(year, month, day);
	}

	void SetMode(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server)
		{
			return;
		}

		Param1<int> data;
		if (!ctx.Read(data))
		{
			return;
		}

		if (!CanUse(sender, "WeatherManager:ChangeMode"))
		{
			return;
		}

		int mode = data.param1;
		if (!VPPWeatherIds.IsValidMode(mode))
		{
			return;
		}

		bool freeze = mode == VPPWeatherIds.MODE_HOLD;
		ApplyMode(mode, freeze);
		Save();
		string modeText = mode.ToString();
		LogAction(sender, "Weather mode set to " + modeText);
		SendState(sender);
	}

	void SaveDynamic(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server)
		{
			return;
		}

		Param1<ref VPPWeatherProfile> data;
		if (!ctx.Read(data) || !data.param1)
		{
			return;
		}

		if (!CanUse(sender, "WeatherManager:EditDynamic"))
		{
			return;
		}

		VPPWeatherProfile profile = data.param1;
		profile.Sanitize();
		m_Saved.Dynamic = profile;
		if (m_Saved.Mode == VPPWeatherIds.MODE_DYNAMIC)
		{
			ApplyProfile(profile);
		}

		Save();
		LogAction(sender, "Saved dynamic weather ranges");
		SendState(sender);
	}

	void SaveHoldRules(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server)
		{
			return;
		}

		Param1<ref VPPWeatherRules> data;
		if (!ctx.Read(data) || !data.param1)
		{
			return;
		}

		if (!CanUse(sender, "WeatherManager:EditDynamic"))
		{
			return;
		}

		VPPWeatherRules rules = data.param1;
		rules.Clamp();
		m_Saved.HoldRules = rules;
		if (m_Saved.Mode == VPPWeatherIds.MODE_HOLD)
		{
			OpenLimits(rules.WindMax);
			ApplyRules(rules);
		}

		Save();
		LogAction(sender, "Saved hold weather rules");
		SendState(sender);
	}

	void SandstormControl(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server)
		{
			return;
		}

		Param2<bool, float> data;
		if (!ctx.Read(data))
		{
			return;
		}

		if (!CanUse(sender, "WeatherManager:ApplyWeather"))
		{
			return;
		}

		SandstormController sandstorm = GetGame().GetWeather().GetSandstorm();
		if (!sandstorm || !IsSandstormSupported())
		{
			return;
		}

		float fade = Math.Clamp(data.param2, 1, 600);
		bool active = sandstorm.IsActive();
		if (data.param1 && !active)
		{
			sandstorm.Start(fade, false);
			LogAction(sender, "Started a sandstorm");
		}
		else if (!data.param1 && active)
		{
			sandstorm.Stop(fade, false);
			LogAction(sender, "Stopped the sandstorm");
		}

		SendState(sender);
	}
};
