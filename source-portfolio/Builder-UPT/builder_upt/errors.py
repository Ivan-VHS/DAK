from __future__ import annotations

class BuilderError(Exception):
    """Expected user-facing failure with a stable error code."""
    code = "BUILDER-E000"

    def __init__(self, message: str, *, details: object | None = None) -> None:
        super().__init__(message)
        self.message = message
        self.details = details

    def as_dict(self) -> dict[str, object]:
        return {"code": self.code, "message": self.message, "details": self.details}

class ProjectError(BuilderError):
    code = "BUILDER-E010"

class ManifestError(BuilderError):
    code = "BUILDER-E020"

class PlanError(BuilderError):
    code = "BUILDER-E030"

class BuildError(BuilderError):
    code = "BUILDER-E040"

class SafetyError(BuilderError):
    code = "BUILDER-E050"

class PackageError(BuilderError):
    code = "BUILDER-E060"
