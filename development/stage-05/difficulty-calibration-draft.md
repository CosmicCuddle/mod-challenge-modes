# Stage 5 — difficulty calibration proposal (revision 1)

Development-only proposal for v1.4 pp12,15 (CM204–205). No difficulty scores or thresholds have been approved yet. Labels describe estimated burden, never authority, entitlement, gameplay modifiers, or bonus rewards.

## Proposed scoring

| Rule | Points | Rationale |
|---|---:|---|
| Slow XP | 2 | Reduced XP rate; longer progression. |
| Item Quality | 3 | Normal/poor equipment limitation. |
| Self Crafted | 4 | Equipment must meet crafted-item restriction. |
| Very Slow XP | 4 | Greater XP reduction than Slow XP. |
| Quest XP Only | 4 | Source restriction, potentially affected by content availability. |
| Semi-Hardcore | 5 | Loss of worn equipment and carried gold on death. |
| Hardcore | 8 | A single death ends the Hardcore run even if recovery is allowed. |
| Iron Man | 8 | Existing severe restrictions, including resurrection, talents, equipment, consumables and grouping. |
| Cost of Living | 1–9 | Base one point for guild-repair restriction plus an illustrative aggregate surcharge index. |

Mild 1–2; Medium 3–4; Tough 5–7; Extreme 8+. Sum selected rules only; reject invalid/unpublished/unreviewed combinations and invalid pricing before calculating. No score for an empty selection. Hardcore and Iron Man always Extreme. Cost of Living = 1 + ceil(sum of seven (quarter units - 4) / 14). All 1x = 1, approved preset = 4, all 5x = 9. Equal category weights are not measured gold expenditure; the score is an ordinal heuristic, not a percentage of difficulty. No automatic reduction for earned rewards or recovery.

## Review examples
Slow XP 2 Mild; normal approved Cost of Living preset 4 Medium; Slow XP + approved Cost of Living 6 Tough; Hardcore alone 8 Extreme; Hardcore + approved Cost of Living 12 Extreme. These are mathematical examples, not approvals of specific combinations. The named examples in v1.4 p3 are proposed, not published presets.

## Limitations and acceptance
Source audit confirms the existing equipment and XP restrictions and Iron Man hooks; installed behavior and real relative difficulty not established by this calculation. Equal price-category weights, additive burden and boundaries are engineering choices for owner review. XP and economic burden vary by class, progression tier and bot support; overlapping rules could exaggerate difficulty, so use only reviewed complete combinations. Do not tune thresholds merely to create an even distribution of synthetic combinations. Consider actual gameplay at Vanilla 60 and future tiers, review high single-category costs and severe restrictions, and obtain owner approval before integrating public-facing scoring. Keep display filters disabled until approved. Do not change gameplay, prices, rewards, selection codes or eligibility. Stage4 return and #91/#93 remain required.
