import clsx from 'clsx'
import { CircleAlert, CircleCheck, Info } from 'lucide-preact'
import type { ComponentChildren } from 'preact'
import { createContext } from 'preact'
import { useCallback, useContext, useMemo, useState } from 'preact/hooks'

type ToastType = 'success' | 'error' | 'info'

interface Toast {
	id: number
	type: ToastType
	message: string
}

interface ToastContextValue {
	toast: (message: string, type?: ToastType) => void
}

const ToastContext = createContext<ToastContextValue | null>(null)

const DURATION_MS = 3500

const STYLES: Record<ToastType, { alert: string; Icon: typeof Info }> = {
	success: { alert: 'alert-success', Icon: CircleCheck },
	error: { alert: 'alert-error', Icon: CircleAlert },
	info: { alert: 'alert-info', Icon: Info },
}

let nextId = 0

export function ToastProvider({ children }: { children: ComponentChildren }) {
	const [toasts, setToasts] = useState<Toast[]>([])

	const toast = useCallback((message: string, type: ToastType = 'info') => {
		const id = nextId++
		setToasts((current) => [...current, { id, type, message }])
		setTimeout(() => setToasts((current) => current.filter((t) => t.id !== id)), DURATION_MS)
	}, [])

	const value = useMemo(() => ({ toast }), [toast])

	return (
		<ToastContext.Provider value={value}>
			{children}
			<div class="toast toast-top toast-center z-50 w-full max-w-md px-4" aria-live="polite">
				{toasts.map(({ id, type, message }) => {
					const { alert, Icon } = STYLES[type]
					return (
						<div key={id} role="status" class={clsx('alert alert-soft shadow-lg', alert)}>
							<Icon class="size-5 shrink-0" aria-hidden />
							<span>{message}</span>
						</div>
					)
				})}
			</div>
		</ToastContext.Provider>
	)
}

export function useToast() {
	const context = useContext(ToastContext)
	if (!context) throw new Error('useToast must be used within ToastProvider')
	return context
}
