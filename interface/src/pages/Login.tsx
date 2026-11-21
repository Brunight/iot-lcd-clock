import { LogIn } from 'lucide-preact'
import { useLocation } from 'preact-iso'
import { useEffect, useState } from 'preact/hooks'
import { useAuth } from '@/hooks/auth'
import { useToast } from '@/hooks/toast'

export function LoginPage() {
	const { state, signIn } = useAuth()
	const { toast } = useToast()
	const { query, route } = useLocation()
	const [loading, setLoading] = useState(false)

	// Only same-site paths, so ?next= cannot redirect elsewhere.
	const next = query.next?.startsWith('/') && !query.next.startsWith('//') ? query.next : '/'

	useEffect(() => {
		if (state.status === 'authenticated') route(next, true)
	}, [state.status, next, route])

	const handleSubmit = async (e: SubmitEvent) => {
		e.preventDefault()
		// Both fields are text inputs, so every entry is a string.
		const { username, password } = Object.fromEntries(
			new FormData(e.currentTarget as HTMLFormElement),
		) as Record<string, string>
		setLoading(true)
		try {
			await signIn(username ?? '', password ?? '')
		} catch {
			toast('Usuário ou senha inválidos', 'error')
			setLoading(false)
		}
	}

	return (
		<div class="flex flex-col items-center pt-12">
			<form onSubmit={handleSubmit} class="card bg-base-200 w-full">
				<div class="card-body gap-4">
					<div>
						<h2 class="text-xl font-semibold">Entrar</h2>
						<p class="text-base-content/60 text-sm">Use o usuário definido em secrets.ini.</p>
					</div>
					<label class="floating-label">
						<span>Usuário</span>
						<input
							name="username"
							type="text"
							class="input w-full"
							placeholder="Usuário"
							autocomplete="username"
							autocapitalize="off"
							required
						/>
					</label>
					<label class="floating-label">
						<span>Senha</span>
						<input
							name="password"
							type="password"
							class="input w-full"
							placeholder="Senha"
							autocomplete="current-password"
							required
						/>
					</label>
					<button type="submit" class="btn btn-primary mt-2" disabled={loading}>
						{loading ? (
							<span class="loading loading-spinner loading-sm" />
						) : (
							<LogIn class="size-4" aria-hidden />
						)}
						Entrar
					</button>
				</div>
			</form>
		</div>
	)
}
