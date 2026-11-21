import clsx from 'clsx'
import { Check, Palette, Power, Sun } from 'lucide-preact'
import { useEffect, useState } from 'preact/hooks'
import { ClockPreview } from '@/components/ClockPreview'
import { Spinner } from '@/components/RequireAuth'
import { useDevice } from '@/hooks/device'
import { sameDisplayColor } from '@/lib/color'
import { mockWeather } from '@/lib/settings'

const PRESETS = [
	{ name: 'Verde', color: '#00ff00' },
	{ name: 'Branco', color: '#ffffff' },
	{ name: 'Âmbar', color: '#ffb000' },
	{ name: 'Vermelho', color: '#ff2020' },
	{ name: 'Ciano', color: '#00e5ff' },
	{ name: 'Azul', color: '#3080ff' },
	{ name: 'Rosa', color: '#ff40c0' },
]

export function LightPage() {
	const { light, settings, updateLight } = useDevice()

	// Local values while dragging the slider or the colour picker; sent on release.
	const [brightness, setBrightness] = useState<number>()
	const [color, setColor] = useState<string>()

	useEffect(() => setBrightness(undefined), [light?.brightness])
	useEffect(() => setColor(undefined), [light?.color])

	if (!light) return <Spinner />

	const shownBrightness = brightness ?? light.brightness
	const shownColor = color ?? light.color
	const percent = Math.round((shownBrightness / 255) * 100)

	return (
		<div class="flex flex-col gap-4">
			{settings && (
				<ClockPreview
					light={{ ...light, brightness: shownBrightness, color: shownColor }}
					settings={settings}
					weather={mockWeather(settings.temperature, 'normal')}
				/>
			)}

			<section class="card bg-base-200">
				<div class="card-body gap-5">
					<label class="flex cursor-pointer items-center gap-3">
						<Power class="text-base-content/60 size-5" aria-hidden />
						<span class="flex-1 font-medium">{light.on ? 'Ligado' : 'Desligado'}</span>
						<input
							type="checkbox"
							class="toggle toggle-primary toggle-lg"
							checked={light.on}
							onChange={(e) => updateLight({ on: e.currentTarget.checked })}
						/>
					</label>

					<div class="flex flex-col gap-2">
						<div class="flex items-center gap-3">
							<Sun class="text-base-content/60 size-5" aria-hidden />
							<label for="brightness" class="flex-1 font-medium">
								Brilho
							</label>
							<span class="text-base-content/60 text-sm tabular-nums">{percent}%</span>
						</div>
						<input
							id="brightness"
							type="range"
							min={1}
							max={255}
							class="range range-primary range-sm w-full"
							value={shownBrightness}
							onInput={(e) => setBrightness(e.currentTarget.valueAsNumber)}
							onChange={(e) => updateLight({ brightness: e.currentTarget.valueAsNumber })}
						/>
					</div>
				</div>
			</section>

			<section class="card bg-base-200">
				<div class="card-body gap-4">
					<div class="flex items-center gap-3">
						<Palette class="text-base-content/60 size-5" aria-hidden />
						<h2 class="flex-1 font-medium">Cor das horas</h2>
					</div>

					<div class="grid grid-cols-4 gap-3 sm:grid-cols-8">
						{PRESETS.map((preset) => {
							const active = sameDisplayColor(preset.color, shownColor)
							return (
								<button
									key={preset.color}
									type="button"
									class={clsx(
										'grid aspect-square place-items-center rounded-full ring-offset-2 ring-offset-base-200 transition',
										active ? 'ring-primary ring-2' : 'hover:ring-base-content/30 hover:ring-2',
									)}
									style={{ backgroundColor: preset.color }}
									aria-label={preset.name}
									aria-pressed={active}
									title={preset.name}
									onClick={() => updateLight({ color: preset.color })}
								>
									{active && <Check class="size-5 text-black/70" aria-hidden />}
								</button>
							)
						})}
						<label
							class="border-base-content/30 relative grid aspect-square cursor-pointer place-items-center overflow-hidden rounded-full border-2 border-dashed"
							title="Outra cor"
						>
							<span class="sr-only">Outra cor</span>
							<Palette class="text-base-content/60 size-5" aria-hidden />
							<input
								type="color"
								class="absolute inset-0 cursor-pointer opacity-0"
								value={shownColor}
								onInput={(e) => setColor(e.currentTarget.value)}
								onChange={(e) => updateLight({ color: e.currentTarget.value })}
							/>
						</label>
					</div>
				</div>
			</section>
		</div>
	)
}
