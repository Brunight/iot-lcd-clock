import { readFileSync } from 'node:fs'
import { fileURLToPath } from 'node:url'
import type { Plugin } from 'vite'

const MODULE_ID = 'virtual:display-fonts'
const RESOLVED_ID = `\0${MODULE_ID}`

// The smooth fonts the firmware loads from LittleFS (see FONT_1..FONT_4 in src/TftManager/TftManager.h).
const FONTS_DIR = new URL('../../data/assets/fonts/', import.meta.url)
const FONT_FILES: Record<number, string> = {
	1: 'FiraCode_Medium12.vlw',
	2: 'FiraCode_Medium18.vlw',
	3: 'FiraCode_Medium36.vlw',
	4: 'FiraCode_Medium54.vlw',
}

// Weekday names as the firmware prints them (dow_matrix in src/ClockManager/ClockManager.cpp).
const WEEKDAYS = 'DomingoSegundaTercaQuartaQuintaSextaSabado'

// Only the glyphs each font draws on the clock screen, to keep the bundle small.
const CHARSETS: Record<number, string> = {
	1: 'o0123456789-?', // degree sign, unknown weather code
	2: `${WEEKDAYS}0123456789/`, // weekday and date
	3: '0123456789-', // seconds and temperature
	4: '0123456789:', // time
}

/**
 * Parses a TFT_eSPI .vlw font: a 24-byte header (glyph count, version, size, unused, ascent,
 * descent), 28 bytes of metrics per glyph, then the glyphs' 8-bit alpha bitmaps in order.
 * All values are big-endian int32. Glyph tuples are [width, height, xAdvance, dY, dX, offset],
 * with offset into the shared bitmap.
 */
function extractFont(file: Buffer, charset: string, bitmaps: number[]) {
	const read = (offset: number) => file.readInt32BE(offset)
	const count = read(0)
	const ascent = read(16)
	const descent = read(20)

	// Same as TFT_eSPI::loadMetrics(): maxAscent stays the header's ascent, maxDescent is the
	// largest descent among printable glyphs, and yAdvance is their sum.
	let maxDescent = descent
	let bitmapOffset = 24 + count * 28
	const glyphs: Record<string, number[]> = {}

	for (let i = 0; i < count; i++) {
		const base = 24 + i * 28
		const unicode = read(base)
		const height = read(base + 4)
		const width = read(base + 8)
		const xAdvance = read(base + 12)
		const dY = read(base + 16)
		const dX = read(base + 20)

		const printable = (unicode > 0x20 && unicode < 0xa0 && unicode !== 0x7f) || unicode > 0xff
		if (printable && height - dY > maxDescent) maxDescent = height - dY

		const char = String.fromCodePoint(unicode)
		if (charset.includes(char)) {
			glyphs[char] = [width, height, xAdvance, dY, dX, bitmaps.length]
			bitmaps.push(...file.subarray(bitmapOffset, bitmapOffset + width * height))
		}
		bitmapOffset += width * height
	}

	return { ascent, yAdvance: ascent + maxDescent, glyphs }
}

/**
 * Provides `virtual:display-fonts`: the clock's fonts subset to the characters it draws, so the
 * web preview can render text with exactly the display's glyphs and metrics.
 */
export function displayFonts(): Plugin {
	return {
		name: 'display-fonts',
		resolveId(id) {
			return id === MODULE_ID ? RESOLVED_ID : undefined
		},
		load(id) {
			if (id !== RESOLVED_ID) return undefined

			const bitmaps: number[] = []
			const fonts: Record<number, ReturnType<typeof extractFont>> = {}
			for (const [size, name] of Object.entries(FONT_FILES)) {
				const path = fileURLToPath(new URL(name, FONTS_DIR))
				this.addWatchFile(path)
				fonts[Number(size)] = extractFont(readFileSync(path), CHARSETS[Number(size)] ?? '', bitmaps)
			}

			return `export const fonts = ${JSON.stringify(fonts)}
export const bitmaps = ${JSON.stringify(Buffer.from(bitmaps).toString('base64'))}`
		},
	}
}
