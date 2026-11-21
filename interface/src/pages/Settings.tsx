import clsx from 'clsx'
import { LogOut, RotateCw } from 'lucide-preact'
import type { ComponentChildren } from 'preact'
import { useEffect, useState } from 'preact/hooks'
import { ClockPreview } from '@/components/ClockPreview'
import { ColorField } from '@/components/ColorField'
import { ConfirmDialog } from '@/components/ConfirmDialog'
import { Spinner } from '@/components/RequireAuth'
import { useAuth } from '@/hooks/auth'
import { useDevice } from '@/hooks/device'
import { useToast } from '@/hooks/toast'
import type { TemperatureState } from '@/lib/settings'
import { mergeSettings, mockWeather } from '@/lib/settings'
import type { SettingsPatch } from '@/lib/types'

// Same range the firmware accepts (DisplaySettings.cpp).
// Wide enough for thresholds in °F as well as °C.
const MIN_TEMPERATURE = -60
const MAX_TEMPERATURE = 140

const PREVIEW_STATES: { state: TemperatureState; label: string }[] = [
	{ state: 'cold', label: 'Frio' },
	{ state: 'normal', label: 'Normal' },
	{ state: 'hot', label: 'Quente' },
]

const mergePatch = (a: SettingsPatch, b: SettingsPatch): SettingsPatch => ({
	...a,
	...b,
	temperature: { ...a.temperature, ...b.temperature },
})

export function SettingsPage() {
	const { info, light, settings, updateSettings, restart } = useDevice()
	const { state, signOut } = useAuth()
	const { toast } = useToast()
	const [confirmRestart, setConfirmRestart] = useState(false)
	const [restarting, setRestarting] = useState(false)
	const [previewState, setPreviewState] = useState<TemperatureState>('normal')

	// Colours being picked but not sent yet, so the preview follows the picker.
	const [draft, setDraft] = useState<SettingsPatch>({})
	useEffect(() => setDraft({}), [settings])

	if (!settings || !light) return <Spinner />

	const shown = mergeSettings(settings, draft)
	const { temperature } = shown

	const preview = (patch: SettingsPatch) => setDraft((current) => mergePatch(current, patch))
	const save = (patch: SettingsPatch) => void updateSettings(patch)

	const handleRestart = async () => {
		setRestarting(true)
		toast('Reiniciando o relógio…')
		try {
			await restart()
		} catch {
			toast('O relógio não voltou a responder', 'error')
			setRestarting(false)
		}
	}

	const canSignOut = state.status === 'authenticated' && !state.user.noAuth

	const temperatureColorField = (
		key: 'hotColor' | 'normalColor' | 'coldColor',
		label: ComponentChildren,
		state: TemperatureState,
	) => (
		<ColorField
			label={label}
			value={temperature[key]}
			onInput={(color) => {
				setPreviewState(state)
				preview({ temperature: { [key]: color } })
			}}
			onChange={(color) => save({ temperature: { [key]: color } })}
		/>
	)

	return (
		<div class="flex flex-col gap-6">
			<div class="bg-base-100 sticky top-16 z-10 -mx-4 flex flex-col items-center gap-2 px-4 pt-1 pb-3">
				<div class="w-2/3">
					<ClockPreview
						light={light}
						settings={shown}
						weather={mockWeather(temperature, temperature.useThresholds ? previewState : 'normal')}
					/>
				</div>
				{shown.showTemperature && temperature.useThresholds && (
					<div role="tablist" class="tabs tabs-box tabs-xs" aria-label="Temperatura da prévia">
						{PREVIEW_STATES.map(({ state, label }) => (
							<button
								key={state}
								type="button"
								role="tab"
								class={clsx('tab', previewState === state && 'tab-active')}
								aria-selected={previewState === state}
								onClick={() => setPreviewState(state)}
							>
								{label}
							</button>
						))}
					</div>
				)}
				<p class="text-base-content/50 text-xs">Temperatura e clima de exemplo</p>
			</div>

			<Section title="Tela">
				<ToggleField
					label="Piscar os dois-pontos"
					description="Pisca o “:” entre as horas e os minutos a cada segundo."
					checked={shown.blinkColon}
					onChange={(blinkColon) => save({ blinkColon })}
				/>
			</Section>

			<Section title="Mostrar na tela">
				<ToggleField
					label="Dia da semana"
					checked={shown.showWeekday}
					onChange={(showWeekday) => save({ showWeekday })}
				/>
				{shown.showWeekday && (
					<ColorField
						label={<span class="text-base-content/70 pl-4 font-normal">Cor</span>}
						value={shown.weekdayColor}
						onInput={(color) => preview({ weekdayColor: color })}
						onChange={(color) => save({ weekdayColor: color })}
					/>
				)}
				<ToggleField
					label="Data"
					checked={shown.showDate}
					onChange={(showDate) => save({ showDate })}
				/>
				{shown.showDate && (
					<ColorField
						label={<span class="text-base-content/70 pl-4 font-normal">Cor</span>}
						value={shown.dateColor}
						onInput={(color) => preview({ dateColor: color })}
						onChange={(color) => save({ dateColor: color })}
					/>
				)}
				<ToggleField
					label="Segundos"
					checked={shown.showSeconds}
					onChange={(showSeconds) => save({ showSeconds })}
				/>
				<ToggleField
					label="Temperatura"
					checked={shown.showTemperature}
					onChange={(showTemperature) => save({ showTemperature })}
				/>
				<ToggleField
					label="Ícone do clima"
					checked={shown.showWeatherIcon}
					onChange={(showWeatherIcon) => save({ showWeatherIcon })}
				/>
			</Section>

			{shown.showTemperature && (
				<Section title="Temperatura">
					<ToggleField
						label="Cor por faixa"
						description="Muda a cor da temperatura quando está quente ou frio."
						checked={temperature.useThresholds}
						onChange={(useThresholds) => save({ temperature: { useThresholds } })}
					/>

					{temperature.useThresholds ? (
						<>
							<ThresholdField
								label="Quente acima de"
								unit={temperature.unit}
								value={temperature.hotAbove}
								onChange={(hotAbove) => {
									if (hotAbove < temperature.coldBelow) {
										toast('“Quente” não pode começar abaixo de “Frio”', 'error')
										return false
									}
									setPreviewState('hot')
									save({ temperature: { hotAbove } })
									return true
								}}
							/>
							{temperatureColorField('hotColor', 'Quente', 'hot')}
							{temperatureColorField('normalColor', 'Normal', 'normal')}
							<ThresholdField
								label="Frio abaixo de"
								unit={temperature.unit}
								value={temperature.coldBelow}
								onChange={(coldBelow) => {
									if (coldBelow > temperature.hotAbove) {
										toast('“Frio” não pode começar acima de “Quente”', 'error')
										return false
									}
									setPreviewState('cold')
									save({ temperature: { coldBelow } })
									return true
								}}
							/>
							{temperatureColorField('coldColor', 'Frio', 'cold')}
						</>
					) : (
						temperatureColorField('normalColor', 'Cor', 'normal')
					)}
				</Section>
			)}

			<Section title="Dispositivo">
				<dl class="divide-base-300 divide-y text-sm">
					<Row label="Nome" value={info?.name ?? '—'} />
					<Row label="Endereço" value={location.host} />
					<Row label="Firmware" value={info?.version ?? '—'} />
				</dl>
			</Section>

			<div class="flex flex-col gap-2">
				<button
					type="button"
					class="btn btn-outline"
					disabled={restarting}
					onClick={() => setConfirmRestart(true)}
				>
					{restarting ? (
						<span class="loading loading-spinner loading-sm" />
					) : (
						<RotateCw class="size-4" aria-hidden />
					)}
					{restarting ? 'Reiniciando…' : 'Reiniciar relógio'}
				</button>
				{canSignOut && (
					<button type="button" class="btn btn-ghost" onClick={signOut}>
						<LogOut class="size-4" aria-hidden />
						Sair
					</button>
				)}
			</div>

			<ConfirmDialog
				open={confirmRestart}
				title="Reiniciar o relógio?"
				confirmLabel="Reiniciar"
				onConfirm={handleRestart}
				onClose={() => setConfirmRestart(false)}
			>
				A tela fica apagada por alguns segundos enquanto ele reconecta ao Wi-Fi.
			</ConfirmDialog>
		</div>
	)
}

function Section({ title, children }: { title: string; children: ComponentChildren }) {
	return (
		<section>
			<h2 class="text-base-content/60 mb-2 px-1 text-xs font-semibold tracking-wider uppercase">
				{title}
			</h2>
			<div class="bg-base-200 divide-base-300 divide-y overflow-hidden rounded-box">{children}</div>
		</section>
	)
}

interface ToggleFieldProps {
	label: string
	description?: string
	checked: boolean
	onChange: (checked: boolean) => void
}

function ToggleField({ label, description, checked, onChange }: ToggleFieldProps) {
	return (
		<label class="flex cursor-pointer items-center gap-4 p-4">
			<div class="flex-1">
				<div class="font-medium">{label}</div>
				{description && <div class="text-base-content/60 text-sm">{description}</div>}
			</div>
			<input
				type="checkbox"
				class="toggle toggle-primary"
				checked={checked}
				onChange={(e) => onChange(e.currentTarget.checked)}
			/>
		</label>
	)
}

function Row({ label, value }: { label: string; value: string }) {
	return (
		<div class="flex justify-between gap-4 px-4 py-3">
			<dt class="text-base-content/60">{label}</dt>
			<dd class="truncate font-mono">{value}</dd>
		</div>
	)
}

interface ThresholdFieldProps {
	label: string
	/** The unit Home Assistant sends the temperature in. */
	unit: string
	value: number
	/** Returns false to reject the value, which puts the field back to `value`. */
	onChange: (value: number) => boolean
}

/** A whole-degree temperature input, sent when the field loses focus or Enter is pressed. */
function ThresholdField({ label, unit, value, onChange }: ThresholdFieldProps) {
	const [text, setText] = useState(String(value))
	useEffect(() => setText(String(value)), [value])

	const commit = () => {
		const parsed = Number(text)
		const valid =
			text.trim() !== '' &&
			Number.isInteger(parsed) &&
			parsed >= MIN_TEMPERATURE &&
			parsed <= MAX_TEMPERATURE
		if (!valid) {
			setText(String(value))
			return
		}
		if (parsed !== value && !onChange(parsed)) setText(String(value))
	}

	return (
		<label class="flex items-center gap-4 p-4">
			<span class="flex-1 font-medium">{label}</span>
			<span class="input input-sm w-24">
				<input
					type="number"
					inputMode="numeric"
					min={MIN_TEMPERATURE}
					max={MAX_TEMPERATURE}
					step={1}
					class="text-right tabular-nums"
					value={text}
					onInput={(e) => setText(e.currentTarget.value)}
					onBlur={commit}
					onKeyDown={(e) => e.key === 'Enter' && e.currentTarget.blur()}
				/>
				<span class="text-base-content/60">{unit}</span>
			</span>
		</label>
	)
}
