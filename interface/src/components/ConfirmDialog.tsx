import type { ComponentChildren } from 'preact'
import { useEffect, useRef } from 'preact/hooks'

interface Props {
	open: boolean
	title: string
	children: ComponentChildren
	confirmLabel: string
	onConfirm: () => void
	onClose: () => void
}

/** A native <dialog> modal, instead of window.confirm(). */
export function ConfirmDialog({ open, title, children, confirmLabel, onConfirm, onClose }: Props) {
	const ref = useRef<HTMLDialogElement>(null)

	useEffect(() => {
		const dialog = ref.current
		if (!dialog) return
		if (open && !dialog.open) dialog.showModal()
		if (!open && dialog.open) dialog.close()
	}, [open])

	return (
		<dialog ref={ref} class="modal modal-bottom sm:modal-middle" onClose={onClose}>
			<div class="modal-box">
				<h3 class="text-lg font-semibold">{title}</h3>
				<div class="text-base-content/70 py-3">{children}</div>
				<div class="modal-action">
					<button type="button" class="btn btn-ghost" onClick={onClose}>
						Cancelar
					</button>
					<button
						type="button"
						class="btn btn-primary"
						onClick={() => {
							onConfirm()
							onClose()
						}}
					>
						{confirmLabel}
					</button>
				</div>
			</div>
			<form method="dialog" class="modal-backdrop">
				<button type="submit">Fechar</button>
			</form>
		</dialog>
	)
}
