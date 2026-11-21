import type { ComponentChildren } from 'preact'

interface Props {
	label: ComponentChildren
	value: string
	/** While the picker is open, for a live preview. */
	onInput: (color: string) => void
	/** When a colour is picked; this is when it should be sent to the clock. */
	onChange: (color: string) => void
}

/** A settings row with a colour swatch that opens the native colour picker. */
export function ColorField({ label, value, onInput, onChange }: Props) {
	return (
		<label class="flex cursor-pointer items-center gap-4 p-4">
			<span class="flex-1 font-medium">{label}</span>
			<span class="text-base-content/60 font-mono text-xs uppercase">{value}</span>
			<span
				class="relative size-9 shrink-0 overflow-hidden rounded-full ring-1 ring-base-content/20"
				style={{ backgroundColor: value }}
			>
				<input
					type="color"
					class="absolute inset-0 size-full cursor-pointer opacity-0"
					value={value}
					onInput={(e) => onInput(e.currentTarget.value)}
					onChange={(e) => onChange(e.currentTarget.value)}
				/>
			</span>
		</label>
	)
}
