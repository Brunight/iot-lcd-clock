import type { Settings, SettingsPatch, TemperatureSettings } from '@/lib/types'

export function mergeSettings(settings: Settings, patch: SettingsPatch): Settings {
	return {
		...settings,
		...patch,
		temperature: { ...settings.temperature, ...patch.temperature },
	}
}

export type TemperatureState = 'hot' | 'normal' | 'cold'

/** Same rule as DisplaySettings::temperatureColor() in the firmware. */
export function temperatureState(
	settings: TemperatureSettings,
	temperature: number,
): TemperatureState {
	if (!settings.useThresholds) return 'normal'
	if (temperature > settings.hotAbove) return 'hot'
	if (temperature < settings.coldBelow) return 'cold'
	return 'normal'
}

export function temperatureColor(settings: TemperatureSettings, temperature: number): string {
	const state = temperatureState(settings, temperature)
	return state === 'hot'
		? settings.hotColor
		: state === 'cold'
			? settings.coldColor
			: settings.normalColor
}

/** Weather shown by the preview, which uses mock data rather than the clock's live weather. */
export interface MockWeather {
	temperature: number
	/** A file in the clock's LittleFS: /assets/images/<icon>.bmp */
	icon: string
}

/** A mock temperature inside each range of the current thresholds. */
export function mockWeather(settings: TemperatureSettings, state: TemperatureState): MockWeather {
	const { hotAbove, coldBelow } = settings
	switch (state) {
		case 'hot':
			return { temperature: hotAbove + 3, icon: '01d' }
		case 'cold':
			return { temperature: coldBelow - 4, icon: '10d' }
		case 'normal':
			return { temperature: Math.round((hotAbove + coldBelow) / 2), icon: '02d' }
	}
}
