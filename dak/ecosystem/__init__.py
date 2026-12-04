"""Cross-repository evidence intake and provenance services."""
from .evidence_gateway import EvidenceGateway, EvidenceGatewayError
__all__ = ["EvidenceGateway", "EvidenceGatewayError"]
