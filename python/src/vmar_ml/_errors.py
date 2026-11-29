"""Stable native status mapping for the development FFI (English canonical)."""


class VmarMLError(RuntimeError):
    """A C23 FFI operation failed; `status` retains its numeric source code."""

    def __init__(self, status: int, message: str):
        self.status = status
        super().__init__(f"vMAR.ML status {status}: {message}")


class LibraryNotFoundError(VmarMLError):
    """The explicitly requested native binary cannot be loaded."""


class ABIMismatchError(VmarMLError):
    """Native header/consumer layouts or ABI versions do not match."""


class ClosedResourceError(VmarMLError):
    """The Python owner has been explicitly closed."""


class InvalidHandleError(VmarMLError):
    """The C23 registry reports an invalid, wrong-kind or stale token."""
