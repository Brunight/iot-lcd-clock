import clsx from 'clsx'
import { Clock, Lightbulb, Settings, Terminal } from 'lucide-preact'
import type { ComponentChildren } from 'preact'
import { useLocation } from 'preact-iso'
import { useDevice } from '@/hooks/device'
import { useSocket } from '@/hooks/socket'

const NAV_ITEMS = [
	{ href: '/', label: 'Luz', Icon: Lightbulb },
	{ href: '/settings', label: 'Ajustes', Icon: Settings },
	{ href: '/monitor', label: 'Monitor', Icon: Terminal },
]

export function Layout({ children }: { children: ComponentChildren }) {
	const { path } = useLocation()
	const { info } = useDevice()
	const { connected } = useSocket()
	const showNav = path !== '/login'

	return (
		<div class="flex min-h-dvh flex-col">
			<header class="navbar bg-base-100/80 sticky top-0 z-40 px-4 backdrop-blur">
				<div class="mx-auto flex w-full max-w-md items-center gap-3">
					<div class="bg-primary/15 text-primary grid size-9 place-items-center rounded-xl">
						<Clock class="size-5" aria-hidden />
					</div>
					<div class="min-w-0 flex-1">
						<h1 class="truncate font-semibold leading-tight">{info?.name ?? 'Relógio'}</h1>
						<p class="text-base-content/60 text-xs">{location.host}</p>
					</div>
					<div
						class="tooltip tooltip-left"
						data-tip={connected ? 'Conectado em tempo real' : 'Sem conexão em tempo real'}
					>
						<span
							class={clsx('status status-lg', connected ? 'status-success' : 'status-error')}
							aria-label={connected ? 'Conectado' : 'Desconectado'}
						/>
					</div>
				</div>
			</header>

			<main class={clsx('mx-auto w-full max-w-md flex-1 px-4 pt-2', showNav ? 'pb-28' : 'pb-8')}>
				{children}
			</main>

			{showNav && (
				<nav class="dock dock-md bg-base-200/90 backdrop-blur" aria-label="Navegação">
					{NAV_ITEMS.map(({ href, label, Icon }) => (
						<a
							key={href}
							href={href}
							class={clsx(path === href && 'dock-active text-primary')}
							aria-current={path === href ? 'page' : undefined}
						>
							<Icon class="size-5" aria-hidden />
							<span class="dock-label">{label}</span>
						</a>
					))}
				</nav>
			)}
		</div>
	)
}
