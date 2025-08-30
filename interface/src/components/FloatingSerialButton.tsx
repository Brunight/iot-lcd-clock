import { useSerialMonitor } from '@/hooks/serialMonitor'
import { useWebSocket } from '@/hooks/websocket'

export function FloatingSerialButton() {
  const { toggleSerialMonitor, isOpen } = useSerialMonitor()
    const { connected } = useWebSocket()

  return (
    <button
      onClick={toggleSerialMonitor}
      class={`btn btn-circle btn-lg ${isOpen ? 'btn-primary' : 'btn-primary btn-outline'} fixed bottom-4 right-4 shadow-lg`}
      title="Toggle Serial Monitor"
    >
      <div class="relative">
        <svg xmlns="http://www.w3.org/2000/svg" class="h-6 w-6" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
          <path d="M4 17l6-6-6-6"/>
          <path d="M12 19h8"/>
        </svg>
        <div class={`absolute -top-1 -right-1 w-2 h-2 rounded-full ${connected ? 'bg-success' : 'bg-error'}`} />
      </div>
    </button>
  )
} 