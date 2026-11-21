import './index.css'
import type { FunctionComponent } from 'preact'
import { render } from 'preact'
import { LocationProvider, Route, Router } from 'preact-iso'
import { Layout } from '@/components/Layout'
import { RequireAuth } from '@/components/RequireAuth'
import { AuthProvider } from '@/hooks/auth'
import { DeviceProvider } from '@/hooks/device'
import { SocketProvider } from '@/hooks/socket'
import { ToastProvider } from '@/hooks/toast'
import { LightPage } from '@/pages/Light'
import { LoginPage } from '@/pages/Login'
import { MonitorPage } from '@/pages/Monitor'
import { NotFoundPage } from '@/pages/NotFound'
import { SettingsPage } from '@/pages/Settings'

if (import.meta.env.DEV) {
	// Warnings and Preact DevTools support in `bun dev` only.
	await import('preact/debug')
}

const protect = (Page: FunctionComponent) => () => (
	<RequireAuth>
		<Page />
	</RequireAuth>
)

const Light = protect(LightPage)
const Settings = protect(SettingsPage)
const Monitor = protect(MonitorPage)

function App() {
	return (
		<LocationProvider>
			<ToastProvider>
				<AuthProvider>
					<SocketProvider>
						<DeviceProvider>
							<Layout>
								<Router>
									<Route path="/" component={Light} />
									<Route path="/settings" component={Settings} />
									<Route path="/monitor" component={Monitor} />
									<Route path="/login" component={LoginPage} />
									<Route default component={NotFoundPage} />
								</Router>
							</Layout>
						</DeviceProvider>
					</SocketProvider>
				</AuthProvider>
			</ToastProvider>
		</LocationProvider>
	)
}

render(<App />, document.getElementById('app')!)
