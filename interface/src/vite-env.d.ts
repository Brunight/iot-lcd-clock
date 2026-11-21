declare module 'virtual:display-fonts' {
	/** [width, height, xAdvance, dY, dX, offset into `bitmaps`] */
	export type Glyph = [number, number, number, number, number, number]

	export interface DisplayFont {
		ascent: number
		yAdvance: number
		glyphs: Record<string, Glyph>
	}

	/** The clock's fonts by setFontSize() number (1-4). See interface/plugins/display-fonts.ts. */
	export const fonts: Record<number, DisplayFont>
	/** Base64 of every glyph's 8-bit alpha bitmap. */
	export const bitmaps: string
}
