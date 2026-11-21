/** GET /api/info (public). */
export interface DeviceInfo {
	name: string
	version: string
}

/** GET/POST /api/clock/light. */
export interface LightState {
	on: boolean
	/** 0-255 */
	brightness: number
	/** #rrggbb */
	color: string
}

/** Temperature colours. See src/ClockManager/DisplaySettings.h in the firmware. */
export interface TemperatureSettings {
	/**
	 * Read-only: the unit Home Assistant sends the temperature in (°C or °F). The clock shows
	 * the temperature as received, and the thresholds are in this unit.
	 */
	readonly unit: string
	/** Off: the temperature always uses normalColor. */
	useThresholds: boolean
	/** Hot when temperature > hotAbove (°C). */
	hotAbove: number
	/** Cold when temperature < coldBelow (°C). */
	coldBelow: number
	hotColor: string
	normalColor: string
	coldColor: string
}

/** GET/POST /api/clock/settings. Colours are #rrggbb. */
export interface Settings {
	blinkColon: boolean
	/** Which parts of the screen are drawn. The time is always shown. */
	showWeekday: boolean
	showDate: boolean
	showSeconds: boolean
	showTemperature: boolean
	showWeatherIcon: boolean
	weekdayColor: string
	dateColor: string
	temperature: TemperatureSettings
}

/** POST /api/clock/settings accepts any subset, including a subset of `temperature`. */
export type SettingsPatch = Partial<Omit<Settings, 'temperature'>> & {
	temperature?: Partial<TemperatureSettings>
}

/** GET /api/profile. `noAuth` is set when the firmware was built without SECRET_JWT. */
export interface User {
	username: string
	noAuth?: boolean
}
