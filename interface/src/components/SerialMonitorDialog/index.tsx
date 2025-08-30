import { useEffect, useRef, useState } from 'preact/hooks'

interface LogMessage {
  type: string
  message: string
  timestamp: string
}

interface Props {
  isOpen: boolean
  onClose: () => void
  logs: LogMessage[]
  connected: boolean
  onSendCommand: (command: string) => void
}

export function SerialMonitorDialog({ isOpen, onClose, logs, connected, onSendCommand }: Props) {
  const logsEndRef = useRef<HTMLDivElement>(null)
  const [command, setCommand] = useState('')

  useEffect(() => {
    logsEndRef.current?.scrollIntoView({ behavior: 'smooth' })
  }, [logs])

  const handleSubmit = (e: Event) => {
    e.preventDefault()
    if (command.trim()) {
      onSendCommand(command.trim())
      setCommand('')
    }
  }

  return (
    <div 
      class={`fixed bottom-24 right-4 w-96 bg-base-100 rounded-xl shadow-xl transition-transform duration-300 transform ${
        isOpen ? 'translate-y-0' : 'translate-y-[calc(100%+5rem)]'
      }`}
    >
      <div class="flex justify-between items-center p-4 border-b border-base-300">
        <div class="flex items-center gap-2">
          <h3 class="text-lg font-bold">Serial Monitor</h3>
          <div class={`w-2 h-2 rounded-full ${connected ? 'bg-success' : 'bg-error'}`} />
        </div>
      </div>
      <div class="w-full bg-base-300 p-4 h-[40vh] overflow-y-auto font-mono text-sm">
        {logs.map((log, index) => (
          <div key={index} class="flex gap-2">
            <span class="opacity-50">[{log.timestamp}]</span>
            <span class={log.type === 'error' ? 'text-error' : log.type === 'system' ? 'text-info' : log.type === 'command' ? 'text-warning' : ''}>{log.message}</span>
          </div>
        ))}
        <div ref={logsEndRef} />
      </div>
      <form onSubmit={handleSubmit} class="p-4 border-t border-base-300">
        <div class="join w-full">
          <input
            type="text"
            placeholder="Type a command..."
            class="input input-bordered join-item w-full"
            value={command}
            onChange={(e) => setCommand((e.target as HTMLInputElement).value)}
          />
          <button type="submit" class="btn join-item" disabled={!connected || !command.trim()}>
            Send
          </button>
        </div>
      </form>
    </div>
  )
} 