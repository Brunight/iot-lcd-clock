import { createContext } from 'preact'
import { useContext, useState, useEffect, useRef, useCallback } from 'preact/hooks'
import type { ComponentChildren } from 'preact'

interface LogMessage {
  type: string
  message: string
  timestamp: string
}

interface WebSocketMessage {
  type: string
  message?: string
  command?: string
  response?: string
  data?: any
  [key: string]: any
}

interface WebSocketContextData {
  // Connection state
  connected: boolean
  
  // Serial monitor functionality
  logs: LogMessage[]
  sendCommand: (command: string) => void
  
  // Raw message subscription for custom handling
  subscribe: (callback: (message: WebSocketMessage) => void) => () => void
  
  // Send raw messages
  sendMessage: (message: any) => void
}

const WebSocketContext = createContext<WebSocketContextData>({} as WebSocketContextData)

export function WebSocketProvider({ children }: { children: ComponentChildren }) {
  const [connected, setConnected] = useState(false)
  const [logs, setLogs] = useState<LogMessage[]>([])
  const wsRef = useRef<WebSocket | null>(null)
  const reconnectTimeoutRef = useRef<number>()
  const subscribersRef = useRef<Set<(message: WebSocketMessage) => void>>(new Set())

  const addLog = useCallback((type: string, message: string) => {
    setLogs(prev => [...prev, {
      type,
      message,
      timestamp: new Date().toLocaleTimeString()
    }])
  }, [])

  useEffect(() => {
    const connectWebSocket = () => {
      if (wsRef.current?.readyState === WebSocket.CONNECTING) {
        return
      }

      try {
        const protocol = location.protocol === 'https:' ? 'wss:' : 'ws:'
        const ws = new WebSocket(`${protocol}//${location.host}/ws`)
        wsRef.current = ws

        ws.onopen = () => {
          console.log('WebSocket connected')
          setConnected(true)
          addLog('system', 'Connected to WebSocket server')
        }

        ws.onclose = (event) => {
          console.log('WebSocket disconnected', event)
          setConnected(false)
          addLog('system', `Disconnected from WebSocket server (code: ${event.code})`)

          // Clear any existing reconnection timeout
          if (reconnectTimeoutRef.current) {
            window.clearTimeout(reconnectTimeoutRef.current)
          }

          // Try to reconnect with exponential backoff
          const backoff = Math.min(1000 * Math.pow(2, Math.floor(Math.random() * 5)), 10000)
          reconnectTimeoutRef.current = window.setTimeout(connectWebSocket, backoff)
        }

        ws.onmessage = (ev) => {
          try {
            const data = JSON.parse(ev.data) as WebSocketMessage

            // Notify all subscribers
            subscribersRef.current.forEach(callback => {
              try {
                callback(data)
              } catch (error) {
                console.error('Error in WebSocket subscriber:', error)
              }
            })

            // Handle built-in message types for serial monitoring
            if (data.type === 'log') {
              addLog('log', data.message || '')
            } else if (data.type === 'command') {
              addLog('command', `${data.command}: ${data.response}`)
            }
          } catch (error) {
            console.error('Failed to parse WebSocket message:', error)
            addLog('error', 'Failed to parse WebSocket message')
          }
        }

        ws.onerror = (error) => {
          console.error('WebSocket error:', error)
          addLog('error', 'WebSocket error occurred')
        }
      } catch (error) {
        console.error('Failed to create WebSocket connection:', error)
        addLog('error', 'Failed to create WebSocket connection')
        // Try to reconnect after a delay
        reconnectTimeoutRef.current = window.setTimeout(connectWebSocket, 5000)
      }
    }

    connectWebSocket()

    return () => {
      if (reconnectTimeoutRef.current) {
        window.clearTimeout(reconnectTimeoutRef.current)
      }
      if (wsRef.current) {
        wsRef.current.close()
      }
    }
  }, [addLog])

  const sendMessage = useCallback((message: any) => {
    if (wsRef.current?.readyState === WebSocket.OPEN) {
      wsRef.current.send(JSON.stringify(message))
    } else {
      console.warn('WebSocket not connected')
    }
  }, [])

  const sendCommand = useCallback((command: string) => {
    sendMessage({ command })
    addLog('command', `> ${command}`)
  }, [sendMessage, addLog])

  const subscribe = useCallback((callback: (message: WebSocketMessage) => void) => {
    subscribersRef.current.add(callback)
    return () => {
      subscribersRef.current.delete(callback)
    }
  }, [])

  return (
    <WebSocketContext.Provider 
      value={{ 
        connected, 
        logs, 
        sendCommand, 
        subscribe,
        sendMessage
      }}
    >
      {children}
    </WebSocketContext.Provider>
  )
}

export function useWebSocket() {
  const context = useContext(WebSocketContext)

  if (!context) {
    throw new Error('useWebSocket must be used within a WebSocketProvider')
  }

  return context
}
