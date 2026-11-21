import { fileURLToPath } from 'node:url'
import tailwindcss from '@tailwindcss/vite'
import { defineConfig, loadEnv } from 'vite'
import { displayFonts } from './plugins/display-fonts.ts'
import { espStaticFiles } from './plugins/esp-static-files.ts'

export default defineConfig(({ mode }) => {
	// VITE_PROXY in interface/.env points the dev server at a real clock, e.g. http://192.168.0.185
	const { VITE_PROXY: proxyTarget } = loadEnv(mode, process.cwd(), '')

	return {
		plugins: [tailwindcss(), displayFonts(), espStaticFiles()],
		// Vite's built-in Oxc transform compiles Preact's JSX, so no Babel / @preact/preset-vite.
		// The trade-off: editing a file in `bun dev` reloads the page instead of hot-swapping it.
		oxc: { jsx: { runtime: 'automatic', importSource: 'preact' } },
		resolve: {
			alias: { '@': fileURLToPath(new URL('./src', import.meta.url)) },
		},
		build: {
			// The firmware serves every file from flash; fewer, smaller files are better.
			modulePreload: { polyfill: false },
			reportCompressedSize: false,
		},
		server: proxyTarget
			? {
					proxy: {
						'/api': { target: proxyTarget, changeOrigin: true },
						'/ws': { target: proxyTarget, ws: true },
						// Weather icons used by the preview, stored in the clock's LittleFS.
						'/assets/images': { target: proxyTarget, changeOrigin: true },
					},
				}
			: undefined,
	}
})
