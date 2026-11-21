import type { ComponentChildren } from 'preact'
import { useLocation } from 'preact-iso'
import { useEffect } from 'preact/hooks'
import { useAuth } from '@/hooks/auth'

/** Renders its children only when logged in; otherwise sends the user to /login and back. */
export function RequireAuth({ children }: { children: ComponentChildren }) {
	const { state } = useAuth()
	const { path, route } = useLocation()

	useEffect(() => {
		if (state.status === 'anonymous') {
			route(`/login?next=${encodeURIComponent(path)}`, true)
		}
	}, [state.status, path, route])

	if (state.status !== 'authenticated') {
		return <Spinner />
	}

	return <>{children}</>
}

export function Spinner() {
	return (
		<div class="grid place-items-center py-24">
			<span class="loading loading-spinner loading-lg text-primary" aria-label="Carregando" />
		</div>
	)
}
