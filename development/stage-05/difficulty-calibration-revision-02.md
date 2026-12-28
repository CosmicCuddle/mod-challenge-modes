# Stage 5 — difficulty calibration proposal (revision 2)

Supersedes revision 1 for internal review only; the original proposal remains in difficulty-calibration-draft.md. No owner approval, public metadata, gameplay change, or additional reward is implied. Source references: ChallengeRuleRegistry.h, ChallengeBuilderRuleCopy.h, ChallengeCostOfLivingPolicy.h and v1.4 pp12,15. The exact live XP multipliers, configuration and gameplay burden remain unverified.

## Five burden axes

- Death: Semi-Hardcore 5; Hardcore or Iron Man 8. Use the strongest consequence rather than counting permanent death/no resurrection twice. Semi-Hardcore's equipment/money loss is still real; its additional risk is not separately scored when Iron Man is selected. This is a conservative scoring simplification, not a gameplay exemption.
- Equipment: Item Quality or Iron Man quality restriction 3; Self Crafted 4; Self Crafted plus Item Quality 5. Iron Man plus Self Crafted remains incompatible. Iron Man plus Item Quality adds no extra points because the quality restriction is already present.
- Experience: Slow XP 2, Very Slow XP 4, Quest XP Only 4. Quest XP Only with Slow XP scores 5, or with Very Slow XP scores 6, acknowledging joint restrictions without assuming exact live multipliers or quest availability.
- Economy: 1 + max(ceil(sum of seven quarter increments above 4 / 14), ceil(max individual quarter increment above 4 / 4)). All neutral rates 1 (guild repair restriction), approved Cost of Living pricing preset 4, any one category at 5x with others neutral 5, all 5x 9. No real spending weights assumed; a peak category can matter even with low average prices.
- Other: Iron Man 5 for its additional talent, grouping, consumable, enchantment and skill restrictions.

Total = strongest axis + ceil(sum of other axes / 3). Mild 1–2, Medium 3–4, Tough 5–7, Extreme 8+. Preserve the strongest individual burden while reducing cumulative overcounting. Additional compatible constraints can leave the estimate unchanged but cannot reduce it. Hardcore and Iron Man always Extreme. No empty selection receives a score; all catalogue validation is unchanged.

## Review examples (not approved combinations)

| Choice | Points | Label |
| --- | ---: | --- |
| Slow XP | 2 | Mild |
| Item Quality | 3 | Medium |
| Self Crafted | 4 | Medium |
| Very Slow XP | 4 | Medium |
| Quest XP Only | 4 | Medium |
| Cost of Living approved pricing preset | 4 | Medium |
| Slow XP + approved pricing preset | 5 | Tough |
| Quest XP Only + Very Slow XP | 6 | Tough |
| Semi-Hardcore | 5 | Tough |
| Semi-Hardcore + approved pricing preset | 7 | Tough |
| Hardcore | 8 | Extreme |
| Hardcore + approved pricing preset | 10 | Extreme |
| Iron Man | 11 | Extreme |
| Iron Man + Item Quality | 11 | Extreme |
| Cost of Living, all categories 5x | 9 | Extreme |

The label is an ordinal estimate, not a difficulty percentage, reward coefficient, character eligibility rule or prediction of success. No changes to pricing, selection codes, restrictions, run snapshots, rewards or catalogue publication. The weights, ceilings and axes are provisional engineering choices. This revision is not fitted to the number of available combinations or measured in real gameplay; class, bots, progression, expenses, death risk and actual XP rates may require adjustments. Require owner approval before exposing labels/filters, then validate native/browser parity and accessible UI. Keep filters disabled until approval. Mandatory Stage 4 return and #91/#93 remain unchanged.
