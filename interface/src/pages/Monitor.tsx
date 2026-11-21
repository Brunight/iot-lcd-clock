import clsx from 'clsx'
import { SendHorizontal, Trash2 } from 'lucide-preact'
import { useLayoutEffect, useRef, useState } from 'preact/hooks'
import type { LogEntry } from '@/hooks/socket'
import { useSocket } from '@/hooks/socket'

const KIND_STYLES: Record<LogEntry['kind'], string> = {
	log: '',
	command: 'text-warning',
	system: 'text-info',
	error: 'text-error',
}

export function MonitorPage() {
	const { connected, logs, clearLogs, sendCommand } = useSocket()
	const [command, setCommand] = useState('')
	const scrollRef = useRef<HTMLDivElement>(null)
	const stickToBottom = useRef(true)

	// Follow new lines only while the user is already at the bottom.
	useLayoutEffect(() => {
		const el = scrollRef.current
		if (el && stickToBottom.current) el.scrollTop = el.scrollHeight
	}, [logs])

	const handleSubmit = (e: SubmitEvent) => {
		e.preventDefault()
		const value = command.trim()
		if (!value) return
		sendCommand(value)
		setCommand('')
	}

	return (
		<div class="flex flex-col gap-3">
			<div class="flex items-center gap-2">
				<h2 class="flex-1 font-medium">Monitor serial</h2>
				<span class={clsx('badge badge-soft', connected ? 'badge-success' : 'badge-error')}>
					{connected ? 'Conectado' : 'Desconectado'}
				</span>
				<button
					type="button"
					class="btn btn-ghost btn-sm btn-square"
					onClick={clearLogs}
					aria-label="Limpar"
					title="Limpar"
				>
					<Trash2 class="size-4" aria-hidden />
				</button>
			</div>

			<div
				ref={scrollRef}
				onScroll={(e) => {
					const el = e.currentTarget
					stickToBottom.current = el.scrollHeight - el.scrollTop - el.clientHeight < 24
				}}
				class="bg-base-300 h-[calc(100dvh-16rem)] min-h-64 overflow-y-auto rounded-box p-3 font-mono text-xs leading-relaxed"
				role="log"
			>
				{logs.length === 0 ? (
					<p class="text-base-content/40">
						Nenhuma mensagem ainda. Compile com <code>-D DEBUG_LOG</code> para ver os logs do
						firmware.
					</p>
				) : (
					logs.map((log) => (
						<div key={log.id} class="flex gap-2">
							<span class="text-base-content/40 shrink-0">{log.time}</span>
							<span class={clsx('break-all whitespace-pre-wrap', KIND_STYLES[log.kind])}>
								{log.text}
							</span>
						</div>
					))
				)}
			</div>

			<form onSubmit={handleSubmit} class="join w-full">
				<input
					type="text"
					class="input join-item w-full font-mono"
					placeholder="Comando, ex.: ping"
					aria-label="Comando"
					autocomplete="off"
					autocapitalize="off"
					value={command}
					onInput={(e) => setCommand(e.currentTarget.value)}
				/>
				<button
					type="submit"
					class="btn btn-primary join-item"
					disabled={!connected || !command.trim()}
					aria-label="Enviar"
				>
					<SendHorizontal class="size-4" aria-hidden />
				</button>
			</form>
		</div>
	)
}
