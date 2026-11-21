import type { ComponentChildren } from 'preact'
import { createContext } from 'preact'
import { useCallback, useContext, useEffect, useMemo, useRef, useState } from 'preact/hooks'
import { useAuth } from '@/hooks/auth'
import { useSocket } from '@/hooks/socket'
import { useToast } from '@/hooks/toast'
import { ApiError, api, isUnauthorized } from '@/lib/api'
import { mergeSettings } from '@/lib/settings'
import type { DeviceInfo, LightState, Settings, SettingsPatch } from '@/lib/types'

interface DeviceContextValue {
	info: DeviceInfo | undefined
	light: LightState | undefined
	settings: Settings | undefined
	updateLight: (patch: Partial<LightState>) => Promise<void>
	updateSettings: (patch: SettingsPatch) => Promise<void>
	restart: () => Promise<void>
}

const DeviceContext = createContext<DeviceContextValue | null>(null)

/**
 * Holds the clock's state. It is loaded once after login, then kept current by the
 * firmware's WebSocket `state` broadcasts, which also carry changes made from Home Assistant.
 * Updates are applied optimistically and rolled back if the request fails.
 */
export function DeviceProvider({ children }: { children: ComponentChildren }) {
	const { state: auth, expire } = useAuth()
	const { subscribe } = useSocket()
	const { toast } = useToast()
	const [info, setInfo] = useState<DeviceInfo>()
	const [light, setLight] = useState<LightState>()
	const [settings, setSettings] = useState<Settings>()

	// Latest values for rollback, without re-creating the update callbacks.
	const lightRef = useRef(light)
	lightRef.current = light
	const settingsRef = useRef(settings)
	settingsRef.current = settings

	useEffect(() => {
		api<DeviceInfo>('/api/info')
			.then(setInfo)
			.catch(() => {})
	}, [])

	const handleError = useCallback(
		(error: unknown) => {
			if (isUnauthorized(error)) {
				expire()
				return
			}
			if (error instanceof ApiError && error.status === 400) {
				toast('Valor inválido', 'error')
				return
			}
			toast('Não foi possível falar com o relógio', 'error')
		},
		[expire, toast],
	)

	const authenticated = auth.status === 'authenticated'

	useEffect(() => {
		if (!authenticated) return
		Promise.all([api<LightState>('/api/clock/light'), api<Settings>('/api/clock/settings')])
			.then(([light, settings]) => {
				setLight(light)
				setSettings(settings)
			})
			.catch(handleError)
	}, [authenticated, handleError])

	useEffect(
		() =>
			subscribe((message) => {
				if (message.type !== 'state') return
				setLight(message.light as LightState)
				setSettings(message.settings as Settings)
			}),
		[subscribe],
	)

	const updateLight = useCallback(
		async (patch: Partial<LightState>) => {
			const previous = lightRef.current
			if (previous) {
				// Changing brightness or colour also turns the light on, like the firmware does.
				setLight({ ...previous, ...(patch.on === undefined ? { on: true } : {}), ...patch })
			}
			try {
				await api('/api/clock/light', { method: 'POST', body: patch })
			} catch (error) {
				setLight(previous)
				handleError(error)
			}
		},
		[handleError],
	)

	const updateSettings = useCallback(
		async (patch: SettingsPatch) => {
			const previous = settingsRef.current
			if (previous) setSettings(mergeSettings(previous, patch))
			try {
				setSettings(await api<Settings>('/api/clock/settings', { method: 'POST', body: patch }))
			} catch (error) {
				setSettings(previous)
				handleError(error)
			}
		},
		[handleError],
	)

	const restart = useCallback(async () => {
		await api('/api/restart', { method: 'POST' })
		// Wait for the clock to come back, then reload so the page reconnects cleanly.
		const deadline = Date.now() + 60_000
		await new Promise((resolve) => setTimeout(resolve, 3000))
		while (Date.now() < deadline) {
			try {
				await api('/api/ping')
				location.reload()
				return
			} catch {
				await new Promise((resolve) => setTimeout(resolve, 1000))
			}
		}
		throw new Error('O relógio não voltou a responder')
	}, [])

	const value = useMemo(
		() => ({ info, light, settings, updateLight, updateSettings, restart }),
		[info, light, settings, updateLight, updateSettings, restart],
	)

	return <DeviceContext.Provider value={value}>{children}</DeviceContext.Provider>
}

export function useDevice() {
	const context = useContext(DeviceContext)
	if (!context) throw new Error('useDevice must be used within DeviceProvider')
	return context
}
