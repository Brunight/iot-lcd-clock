import { createContext } from 'preact'
import { useContext, useState } from 'preact/hooks'
import type { ComponentChildren } from 'preact'
import { SerialMonitorDialog } from '@/components/SerialMonitorDialog'
import { useWebSocket } from '@/hooks/websocket'

interface SerialMonitorContextData {
  openSerialMonitor: () => void
  closeSerialMonitor: () => void
  toggleSerialMonitor: () => void
  isOpen: boolean
}

const SerialMonitorContext = createContext<SerialMonitorContextData>({} as SerialMonitorContextData)

export function SerialMonitorProvider({ children }: { children: ComponentChildren }) {
  const [isOpen, setIsOpen] = useState(false)
  const { logs, connected, sendCommand } = useWebSocket()

  // WebSocket connection is now handled by the WebSocketProvider

  const openSerialMonitor = () => setIsOpen(true)
  const closeSerialMonitor = () => setIsOpen(false)
  const toggleSerialMonitor = () => setIsOpen(prev => !prev)

  return (
    <SerialMonitorContext.Provider value={{ openSerialMonitor, closeSerialMonitor, toggleSerialMonitor, isOpen }}>
      {children}
      <SerialMonitorDialog isOpen={isOpen} onClose={closeSerialMonitor} logs={logs} connected={connected} onSendCommand={sendCommand} />
    </SerialMonitorContext.Provider>
  )
}

export function useSerialMonitor() {
  const context = useContext(SerialMonitorContext)

  if (!context) {
    throw new Error('useSerialMonitor must be used within a SerialMonitorProvider')
  }

  return context
} 