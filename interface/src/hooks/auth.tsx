import type { ComponentChildren } from 'preact'
import { createContext } from 'preact'
import { useCallback, useContext, useEffect, useMemo, useState } from 'preact/hooks'
import { api } from '@/lib/api'
import type { User } from '@/lib/types'

type AuthState =
	{ status: 'loading' } | { status: 'anonymous' } | { status: 'authenticated'; user: User }

interface AuthContextValue {
	state: AuthState
	signIn: (username: string, password: string) => Promise<void>
	signOut: () => Promise<void>
	/** Call when an API request returns 401/403, e.g. after the session cookie expired. */
	expire: () => void
}

const AuthContext = createContext<AuthContextValue | null>(null)

export function AuthProvider({ children }: { children: ComponentChildren }) {
	const [state, setState] = useState<AuthState>({ status: 'loading' })

	useEffect(() => {
		api<User>('/api/profile')
			.then((user) => setState({ status: 'authenticated', user }))
			.catch(() => setState({ status: 'anonymous' }))
	}, [])

	const signIn = useCallback(async (username: string, password: string) => {
		const { user } = await api<{ user: User }>('/api/session', {
			method: 'POST',
			body: { username, password },
		})
		setState({ status: 'authenticated', user })
	}, [])

	const signOut = useCallback(async () => {
		await api('/api/logout').catch(() => {})
		setState({ status: 'anonymous' })
	}, [])

	const expire = useCallback(() => setState({ status: 'anonymous' }), [])

	const value = useMemo(
		() => ({ state, signIn, signOut, expire }),
		[state, signIn, signOut, expire],
	)

	return <AuthContext.Provider value={value}>{children}</AuthContext.Provider>
}

export function useAuth() {
	const context = useContext(AuthContext)
	if (!context) throw new Error('useAuth must be used within AuthProvider')
	return context
}
