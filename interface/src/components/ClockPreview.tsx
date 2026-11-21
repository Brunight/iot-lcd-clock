import { useEffect, useRef, useState } from 'preact/hooks'
import { darken565, hexTo565 } from '@/lib/color'
import { DISPLAY_HEIGHT, DISPLAY_WIDTH, Display } from '@/lib/display'
import type { MockWeather } from '@/lib/settings'
import { temperatureColor } from '@/lib/settings'
import type { LightState, Settings } from '@/lib/types'

// Layout from src/ClockManager/ClockManager.cpp (timeY, secondsY, colonX, dow_matrix, ...).
const TIME_Y = 72
const SECONDS_Y = 180
const SECONDS_X = 230
const COLON_X = 123
const MINUTES_X_WHEN_BLINKING = 186
const ICON_GAP = 10
const ICON_SIZE = 60
const WEEKDAYS = ['Domingo', 'Segunda', 'Terca', 'Quarta', 'Quinta', 'Sexta', 'Sabado']

const pad = (n: number) => String(n).padStart(2, '0')

interface Props {
	light: LightState
	settings: Settings
	/** Mock data: the preview doesn't show the clock's live weather. */
	weather: MockWeather
}

/** Draws one frame like the firmware's printAllInfo(). Returns where the weather icon goes, if shown. */
function drawScreen(
	display: Display,
	now: Date,
	{ color }: LightState,
	settings: Settings,
	weather: MockWeather,
) {
	const timeColor = hexTo565(color)
	display.clear()

	// printTime()
	display.setFontSize(4)
	display.setTextColor(timeColor)
	display.setCursor(0, TIME_Y)
	display.print(pad(now.getHours()))
	if (settings.blinkColon) display.setCursor(MINUTES_X_WHEN_BLINKING, TIME_Y)
	else display.print(':')
	display.print(pad(now.getMinutes()))

	// printSeconds(): the blinking colon is dimmed on even seconds.
	if (settings.showSeconds) {
		display.setFontSize(3)
		display.setCursor(SECONDS_X, SECONDS_Y)
		display.print(pad(now.getSeconds()))
	}
	if (settings.blinkColon) {
		display.setFontSize(4)
		display.setTextColor(now.getSeconds() % 2 === 0 ? darken565(timeColor, 60) : timeColor)
		display.setCursor(COLON_X, TIME_Y)
		display.print(':')
	}

	// printDate()
	display.setFontSize(2)
	if (settings.showWeekday) {
		display.setTextColor(hexTo565(settings.weekdayColor))
		display.drawString(WEEKDAYS[now.getDay()] ?? '', 0, 0)
	}
	if (settings.showDate) {
		display.setTextColor(hexTo565(settings.dateColor))
		display.drawString(`${pad(now.getDate())}/${pad(now.getMonth() + 1)}`, DISPLAY_WIDTH, 0, 'TR')
	}

	// printWeather(): temperature, a small "o" as the degree sign, then the icon, which starts
	// at the left edge when the temperature is hidden.
	let iconX = 0
	if (settings.showTemperature) {
		display.setFontSize(3)
		display.setTextColor(hexTo565(temperatureColor(settings.temperature, weather.temperature)))
		display.setCursor(0, SECONDS_Y)
		display.print(String(weather.temperature))
		display.setFontSize(1)
		display.print('o')
		iconX = display.getCursorX() + ICON_GAP
	}

	display.flush()
	return settings.showWeatherIcon ? { x: iconX, y: SECONDS_Y } : null
}

/** The 320x240 display, drawn with the clock's own fonts and layout. */
export function ClockPreview({ light, settings, weather }: Props) {
	const canvasRef = useRef<HTMLCanvasElement>(null)
	const displayRef = useRef<Display | null>(null)
	const [now, setNow] = useState(() => new Date())
	const [icon, setIcon] = useState<HTMLImageElement | null>(null)

	// Tick on each wall-clock second boundary, like the clock.
	useEffect(() => {
		let timer: ReturnType<typeof setTimeout>
		const schedule = () => {
			timer = setTimeout(
				() => {
					setNow(new Date())
					schedule()
				},
				1000 - (Date.now() % 1000),
			)
		}
		schedule()
		return () => clearTimeout(timer)
	}, [])

	// The icons are the BMPs the firmware draws, served from the clock's LittleFS.
	useEffect(() => {
		const image = new Image()
		image.onload = () => setIcon(image)
		image.onerror = () => setIcon(null)
		image.src = `/assets/images/${weather.icon}.bmp`
		return () => {
			image.onload = null
			image.onerror = null
		}
	}, [weather.icon])

	useEffect(() => {
		const context = canvasRef.current?.getContext('2d')
		if (!context) return
		displayRef.current ??= new Display(context)
		const iconPosition = drawScreen(displayRef.current, now, light, settings, weather)
		if (icon && iconPosition) {
			context.drawImage(icon, iconPosition.x, iconPosition.y, ICON_SIZE, ICON_SIZE)
		}
	}, [now, light, settings, weather, icon])

	// Keep low brightness visible in the preview; the real backlight goes much darker.
	const opacity = light.on ? 0.25 + (light.brightness / 255) * 0.75 : 0

	return (
		<div
			class="relative aspect-[4/3] w-full overflow-hidden rounded-2xl bg-black shadow-inner ring-1 ring-white/10"
			aria-label={light.on ? 'Prévia da tela' : 'Tela desligada'}
			role="img"
		>
			<canvas
				ref={canvasRef}
				width={DISPLAY_WIDTH}
				height={DISPLAY_HEIGHT}
				class="size-full transition-opacity duration-300"
				style={{ opacity }}
			/>
			{!light.on && (
				<div class="absolute inset-0 grid place-items-center text-sm text-white/40">Desligado</div>
			)}
		</div>
	)
}
