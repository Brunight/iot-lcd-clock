/** #rrggbb to RGB565, the display's colour format (same as the firmware's rgb24bitTo16bit). */
export function hexTo565(hex: string): number {
	const value = Number.parseInt(hex.slice(1), 16)
	return ((value >> 8) & 0xf800) | ((value >> 5) & 0x07e0) | ((value >> 3) & 0x1f)
}

/** RGB565 to [r, g, b], replicating the high bits (same as the firmware's formatHexColor). */
export function rgb565ToRgb(color: number): [number, number, number] {
	const r5 = (color >> 11) & 0x1f
	const g6 = (color >> 5) & 0x3f
	const b5 = color & 0x1f
	return [(r5 << 3) | (r5 >> 2), (g6 << 2) | (g6 >> 4), (b5 << 3) | (b5 >> 2)]
}

/** Same as the firmware's darkenColor(): scales each RGB565 channel down by `percentage`. */
export function darken565(color: number, percentage: number): number {
	const channel = (value: number) => value - Math.trunc((value * percentage) / 100)
	const r = channel((color >> 11) & 0x1f)
	const g = channel((color >> 5) & 0x3f)
	const b = channel(color & 0x1f)
	return (r << 11) | (g << 5) | b
}

/**
 * The display stores colours as RGB565, so the clock reports back a slightly different
 * colour than the one sent. Compare colours after the same round trip the firmware does.
 */
export function toDisplayColor(hex: string): string {
	const [r, g, b] = rgb565ToRgb(hexTo565(hex))
	return `#${((r << 16) | (g << 8) | b).toString(16).padStart(6, '0')}`
}

export const sameDisplayColor = (a: string, b: string) => toDisplayColor(a) === toDisplayColor(b)
