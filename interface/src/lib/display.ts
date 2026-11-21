import type { DisplayFont } from 'virtual:display-fonts'
import { bitmaps, fonts } from 'virtual:display-fonts'
import { rgb565ToRgb } from '@/lib/color'

export const DISPLAY_WIDTH = 320
export const DISPLAY_HEIGHT = 240

const alphaMaps = Uint8Array.from(atob(bitmaps), (c) => c.charCodeAt(0))

/** TFT_eSPI::alphaBlend() against a black background, in RGB565. */
function alphaBlendOnBlack(alpha: number, color: number): number {
	const rb = (((color & 0xf81f) * (alpha >> 2)) >> 6) & 0xf81f
	const g = (((color & 0x07e0) * alpha) >> 8) & 0x07e0
	return rb | g
}

/**
 * The parts of TFT_eSPI the clock uses to draw text with smooth fonts, ported so the web
 * preview places every glyph on the same pixel as the display (see drawGlyph(), textWidth()
 * and drawString() in TFT_eSPI's Smooth_font.cpp and TFT_eSPI.cpp). Colours are RGB565.
 */
export class Display {
	private readonly image: ImageData
	private font: DisplayFont = fonts[1]
	private color = 0xffff
	private cursorX = 0
	private cursorY = 0

	constructor(private readonly context: CanvasRenderingContext2D) {
		this.image = context.createImageData(DISPLAY_WIDTH, DISPLAY_HEIGHT)
		this.clear()
	}

	clear() {
		const { data } = this.image
		data.fill(0)
		for (let i = 3; i < data.length; i += 4) data[i] = 255
	}

	setFontSize(size: number) {
		this.font = fonts[size] ?? this.font
	}

	setTextColor(color: number) {
		this.color = color
	}

	setCursor(x: number, y: number) {
		this.cursorX = x
		this.cursorY = y
	}

	getCursorX() {
		return this.cursorX
	}

	print(text: string) {
		for (const char of text) this.drawGlyph(char)
	}

	/** Top-left (TL_DATUM) or top-right (TR_DATUM) aligned, like tft.drawString(). */
	drawString(text: string, x: number, y: number, datum: 'TL' | 'TR' = 'TL') {
		this.setCursor(datum === 'TR' ? x - this.textWidth(text) : x, y)
		this.print(text)
	}

	textWidth(text: string): number {
		const chars = [...text]
		let width = 0
		chars.forEach((char, i) => {
			const glyph = this.font.glyphs[char]
			if (!glyph) return
			const [glyphWidth, , xAdvance, , dX] = glyph
			if (width === 0 && dX < 0) width -= dX
			// The last glyph counts its ink width instead of its advance.
			width += i < chars.length - 1 ? xAdvance : dX + glyphWidth
		})
		return width
	}

	private drawGlyph(char: string) {
		const glyph = this.font.glyphs[char]
		if (!glyph) return
		const [width, height, xAdvance, dY, dX, offset] = glyph

		// TFT_eSPI quirk: at x = 0 the glyph is shifted so its ink starts at the left edge.
		if (this.cursorX === 0) this.cursorX -= dX

		const left = this.cursorX + dX
		const top = this.cursorY + this.font.ascent - dY
		const { data } = this.image

		for (let y = 0; y < height; y++) {
			const py = top + y
			if (py < 0 || py >= DISPLAY_HEIGHT) continue
			for (let x = 0; x < width; x++) {
				const px = left + x
				const alpha = alphaMaps[offset + y * width + x] ?? 0
				if (!alpha || px < 0 || px >= DISPLAY_WIDTH) continue
				const [r, g, b] = rgb565ToRgb(
					alpha === 255 ? this.color : alphaBlendOnBlack(alpha, this.color),
				)
				const i = (py * DISPLAY_WIDTH + px) * 4
				data[i] = r
				data[i + 1] = g
				data[i + 2] = b
			}
		}

		this.cursorX += xAdvance
	}

	/** Puts the text drawn so far on the canvas. Images are drawn on top afterwards. */
	flush() {
		this.context.putImageData(this.image, 0, 0)
	}
}
