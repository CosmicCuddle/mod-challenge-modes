# Stage 4 — Owner DBC editing permission and overlay reconciliation

21 December 2026. CosmicCuddle clarified that DBC files may be edited provided backups of edited records are taken. Interpret within existing isolated-development-only authority; no production installation, deployment, stable merge, or public publishing. No new ID allocation authorized by this clarification alone. Prefer additive new records over repurposing existing records.

## Backup and change protocol (mandatory)
Before any isolated mutation preserve an immutable full original DBC file and SHA256, complete original record bytes and decoded original values (including referenced strings/locale fields) for each edited ID, and relevant SQL override preimages if applicable. Record source identity, schema/layout, original and resulting hashes, field-level diffs, new record IDs, dependencies and required matched server/client patch changes. New records have an absent preimage; record that explicitly and enumerate them for removal. Preserve the original string block/untouched record bytes wherever possible. Never overwrite originals or an existing backup. Reparse output, compare every unrelated record and referenced string, validate references and native loader/client behavior, and test restoration on copies to original hashes. Later deployment requires separate approval and verified live backup/rollback of matched assets, SQL and affected persisted state. Full-file rollback must not silently erase newer unrelated changes. No raw game asset publication; retain private backups and derived register. No actual DBC edits or backup files created at this checkpoint.

## Actual supplied SQL occupancy evidence
Read entire owner export Pasted text.txt from mounted file; SHA256 7854eebc80e43b5a1111289ed5e2a850f05ff08a4fa640b2dec63141c34b961c. 4692 data lines (five count markers and 4687 row records); counts reconcile exactly, no duplicate row IDs within each table. Independently parsed actual previously supplied DBC records.

| Table | Raw DBC IDs | SQL IDs | Shared IDs | SQL-only IDs | Numeric union |
|---|---:|---:|---:|---:|---:|
| spell_dbc | 50039 | 4683 | 19 | 4664 | 54703 |
| spellduration_dbc | 130 | 0 | 0 | 0 | 130 |
| chartitles_dbc | 142 | 0 | 0 | 0 | 142 |
| achievement_dbc | 1820 | 4 | 1 | 3 | 1823 |
| achievement_criteria_dbc | 7657 | 0 | 0 | 0 | 7657 |

Achievement SQL IDs 533,3696,4788,4789; latter three SQL-only. Raw missing parent criteria rows 196 reduce to 161 (144 distinct absent parent IDs) after numeric union. This is an observation, not a diagnosis or authorization to repair legacy rows. All existing records preserved. Spell SQL maximum664493, 173 SQL IDs >=90000 including IP90001–90008 and91003; never allocate by raw maximum alone. IDs90070–90099 absent from both supplied Spell.dbc and spell_dbc IDs, but only provisional numeric candidates, not reserved or allocated: outstanding references, other workstream reservations, client patch contents, native loader behavior and approved exact ID assignment. Zero chartitles overrides supports prior 49 raw unoccupied bits143–191, not approval to use them. No full SQL field values, native load or live provenance established. The count markers prove completeness relative to export, not database snapshot consistency. No need to repeat this export.

Next: targeted cross-module reference and reservation review for candidate IDs, matching effective client assets, approved reward definitions and native validation. #91 shared writer remains blocked. #93 has received raw and numeric overlay evidence; keep open for remaining checks. 
