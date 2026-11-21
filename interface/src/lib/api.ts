export class ApiError extends Error {
	constructor(
		readonly status: number,
		message: string,
	) {
		super(message)
	}
}

interface RequestOptions {
	method?: 'GET' | 'POST'
	body?: unknown
}

/** Fetches a firmware endpoint. Resolves to the parsed JSON body, or undefined when there is none. */
export async function api<T = undefined>(path: string, options: RequestOptions = {}): Promise<T> {
	const { method = 'GET', body } = options
	const response = await fetch(path, {
		method,
		headers: body === undefined ? undefined : { 'Content-Type': 'application/json' },
		body: body === undefined ? undefined : JSON.stringify(body),
	})

	if (!response.ok) {
		throw new ApiError(response.status, `${method} ${path} failed with ${response.status}`)
	}

	const text = await response.text()
	return (text ? JSON.parse(text) : undefined) as T
}

export const isUnauthorized = (error: unknown) =>
	error instanceof ApiError && (error.status === 401 || error.status === 403)
