# Consolidated private DBC review package — 25 December 2026

Owner supplied latest Spell.dbc, directly read from uploaded file. WDBC 50065 rows, 234 fields, 936-byte records, 6662151 string bytes, 53523011 total bytes. SHA256 a87f1f3cfabb9a13fcf4a4cf9e81c2d0c78503cf94874e6a9fba7db94e1bbc58 matches prior 23 Dec baseline exactly. Unique nonzero IDs; 90070–90073 absent; all 90100–90125 present. All localized string offsets resolve.

Private package delivered to owner: Challenge_Modes_Consolidated_DBC_2026-12-25_REVIEW_ONLY.zip, 10278611 bytes, SHA256 bc4e69a3c1adf521f27e3236e9dfff85c0dbbaa953ee8d718dfad367d41ca7a7. No raw binary in repository.

| File | Original -> candidate rows | Candidate SHA256 |
|---|---|---|
| Spell.dbc | 50065 -> 50069 | 8948978e5347385eeccbedd694526a5d4c55414ce731e01d6cc8c58720b2280a |
| Achievement.dbc | 1820 -> 1872 | 8241ede3f4257ac0cc89c8fc2328bb29edc157c8bac803c059480d97c5e268b0 |
| CharTitles.dbc | 142 -> 145 | 038454e8440eaf3e2f69998b62b0243c6d26f9e8d01fdcf60b692b796c8c6354 |

Reused exact verified achievement/title candidate bytes after matching all five source hashes and checking actual prior ZIP CRC. Locally transcribed pinned Soul recipe and append semantics at7829b998fec1f8467966b884992e5120a94f4a08; not execution of the repository composition helper. Result Spell candidate matches historical 23 Dec candidate hash exactly. Rechecked original row bytes and string prefixes, exact rollback reconstruction, identity and criteria reference checks, category order, icon references and title bits. Reopened resulting ZIP and verified all12 archive members, CRC, SHA256SUMS, all59 appended raw rows and 4271 raw field values plus manifest localized text against actual candidates. All five input files unchanged. Includes one DBC_RECORD_CHANGES.txt, manifest, three exact original backups, unchanged Achievement_Criteria/SpellIcon references and rollback instructions.

Review only, not installable. Preserves existing level-only Soul tooltip wording; approved raid repair benefit presentation still needs review. No final ID reservation, current effective overlays, actual candidate native loader execution, client patch precedence, shared writer integration or successful gameplay established. Reverify unchanged spell duration/cast/range dependencies before release. No further file uploads needed for this checkpoint; rebase on newer owner copies if any arrive. No production, stable merge, migration or reward grant authorized.
