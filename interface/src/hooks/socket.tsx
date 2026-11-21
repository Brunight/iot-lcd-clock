import type { ComponentChildren } from 'preact'
import { createContext } from 'preact'
import { useCallback, useContext, useEffect, useMemo, useRef, useState } from 'preact/hooks'

/** Messages the firmware sends on /ws. */
export type SocketMessage =
	| { type: 'log'; message?: string; [key: string]: unknown }
	| { type: 'command'; command: string; response: string }
	| { type: 'state'; light: unknown; settings: unknown }
	| { type: 'ping' }

export interface LogEntry {
	id: number
	kind: 'log' | 'command' | 'system' | 'error'
	text: string
	time: string
}

interface SocketContextValue {
	connected: boolean
	logs: LogEntry[]
	clearLogs: () => void
	sendCommand: (command: string) => void
	/** Subscribes to every message; returns the unsubscribe function. */
	subscribe: (listener: (message: SocketMessage) => void) => () => void
}

const SocketContext = createContext<SocketContextValue | null>(null)

const MAX_LOGS = 500
const MAX_BACKOFF_MS = 10_000

let nextLogId = 0

export function SocketProvider({ children }: { children: ComponentChildren }) {
	const [connected, setConnected] = useState(false)
	const [logs, setLogs] = useState<LogEntry[]>([])
	const socketRef = useRef<WebSocket | null>(null)
	const listenersRef = useRef(new Set<(message: SocketMessage) => void>())

	const addLog = useCallback((kind: LogEntry['kind'], text: string) => {
		const entry = { id: nextLogId++, kind, text, time: new Date().toLocaleTimeString('pt-BR') }
		setLogs((current) => [...current.slice(-(MAX_LOGS - 1)), entry])
	}, [])

	useEffect(() => {
		let retryTimer: ReturnType<typeof setTimeout> | undefined
		let attempt = 0
		let disposed = false

		const connect = () => {
			const protocol = location.protocol === 'https:' ? 'wss:' : 'ws:'
			const socket = new WebSocket(`${protocol}//${location.host}/ws`)
			socketRef.current = socket

			socket.onopen = () => {
				attempt = 0
				setConnected(true)
				addLog('system', 'Conectado')
			}

			socket.onclose = () => {
				setConnected(false)
				if (disposed) return
				addLog('system', 'Desconectado, tentando novamente…')
				const delay = Math.min(1000 * 2 ** attempt++, MAX_BACKOFF_MS)
				retryTimer = setTimeout(connect, delay)
			}

			socket.onmessage = (event) => {
				let message: SocketMessage
				try {
					message = JSON.parse(String(event.data)) as SocketMessage
				} catch {
					addLog('log', String(event.data))
					return
				}

				if (message.type === 'log') {
					const { type: _, message: text, ...rest } = message
					addLog('log', text ?? JSON.stringify(rest))
				} else if (message.type === 'command') {
					addLog('command', `${message.command}: ${message.response}`)
				}

				for (const listener of listenersRef.current) listener(message)
			}
		}

		connect()

		return () => {
			disposed = true
			clearTimeout(retryTimer)
			socketRef.current?.close()
		}
	}, [addLog])

	const sendCommand = useCallback(
		(command: string) => {
			const socket = socketRef.current
			if (socket?.readyState !== WebSocket.OPEN) {
				addLog('error', 'Sem conexão com o relógio')
				return
			}
			socket.send(JSON.stringify({ command }))
			addLog('command', `> ${command}`)
		},
		[addLog],
	)

	const subscribe = useCallback((listener: (message: SocketMessage) => void) => {
		listenersRef.current.add(listener)
		return () => {
			listenersRef.current.delete(listener)
		}
	}, [])

	const clearLogs = useCallback(() => setLogs([]), [])

	const value = useMemo(
		() => ({ connected, logs, clearLogs, sendCommand, subscribe }),
		[connected, logs, clearLogs, sendCommand, subscribe],
	)

	return <SocketContext.Provider value={value}>{children}</SocketContext.Provider>
}

export function useSocket() {
	const context = useContext(SocketContext)
	if (!context) throw new Error('useSocket must be used within SocketProvider')
	return context
}
