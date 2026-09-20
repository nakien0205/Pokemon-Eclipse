# Unreal input contract

**Last verified:** 2026-09-20

Solarus targets Windows PC. Supported gameplay input is keyboard and compatible
controllers. Mouse and touch gameplay are not supported.

| Context | Move | Run | Confirm | Cancel | Battle Info |
| --- | --- | --- | --- | --- | --- |
| Overworld | Arrows, left stick, D-pad | LeftShift, right face button | Contextual | Contextual | — |
| Battle | Arrows | — | C | X | V |

Overworld movement permits normalized continuous diagonals. Battle navigation
uses the owner-approved Arrow/C/X/V mapping. Do not reopen those Battle keys
without explicit owner direction.

Use Enhanced Input for mappings. Keep input prompts and controller-specific
glyph policy scoped to an approved task; do not add CommonUI or another input
framework solely for that purpose.
