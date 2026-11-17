"""Byte-level history helpers for batch provenance checks.

Each move batch pins the exact source bytes it produced. Batch 13 corrected Discharge in
place (Batch 6 authored it single-target; Gen VII hits all adjacent battlers), so checks of
earlier batches undo that one correction before slicing and hashing their historical bytes.
"""

from __future__ import annotations

_DISCHARGE = b'    "Name": "Move.Discharge",'
_NEXT_ROW = b'    "Name": '


def before_discharge_correction(raw: bytes) -> bytes:
    """Return source bytes with Discharge restored to its Batch 6 single-target shape.

    Bytes without a corrected Discharge row (move_presentations, conditions) are returned
    unchanged.
    """
    start = raw.find(_DISCHARGE)
    if start < 0:
        return raw
    end = raw.find(_NEXT_ROW, start + len(_DISCHARGE))
    end = len(raw) if end < 0 else end
    row = raw[start:end]
    if b'"TargetClass": "FixedSpreadSet"' not in row:
        return raw
    row = row.replace(b'"TargetClass": "FixedSpreadSet"', b'"TargetClass": "SelectedOpponent"', 1)
    row = row.replace(b'"Target": "AllResolvedTargets"', b'"Target": "ResolvedTarget"')
    return raw[:start] + row + raw[end:]
