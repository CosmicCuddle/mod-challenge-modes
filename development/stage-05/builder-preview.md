# Stage 5 — local-only Challenge Builder interface

This is an isolated development preview of v1.4 pp7,9,12–14, not the released public website. It is intentionally unavailable to the live server and has no approved production catalogue.

## Implementation
- index.html: clearly marked development preview, labelled local JSON file picker, gameplay category filter, catalogue-derived rule checkboxes, live summary/conflict reason, seven numeric option controls, example cost, reset, read-only copyable NXC1 code and code review.
- builder.css: provisional forest-green/gold theme from v1.4 p9, responsive 60/40 desktop layout and one column at 760px, visible focus, labelled native controls, readable status not based solely on colour.
- builder.mjs: uses tested catalogue.mjs; renders text only (not HTML injection); bounded 256 KiB file load, generation fence against stale asynchronous reads, failure clears old selectable catalogue/code. Select only manifest-approved numeric options, retain rates while deselected within session, reset to lowest listed option. Conflict and unreviewed selections remain visible for correction, no code until valid. Imported invalid code leaves selection unchanged. Clipboard API with manual-copy fallback. No remote requests, storage, SQL, credentials, auth, server writes, or character access. CSP blocks connections and form submission.
- No manual list of selectable challenge definitions. Current descriptions are internal source labels, not complete approved effect/reward copy; difficulty filter displays required four labels disabled until balancing. Named presets and complete public eligibility/dependency/description metadata still need development. Admin authoring and publishing are separate.
- Browser test uses actual Chromium via pinned Playwright test driver in disposable runner, native-generated synthetic/restricted/empty manifests, loopback HTTP only. Tests desktop/mobile, keyboard, copy, conflict, unreviewed selection, all seven price controls, retained rates, category filter, reset, invalid/valid code review, restricted/empty and rejected/oversized file, no uncaught errors or external requests. No public site or release.

## Local preview procedure (developer only)
From module root:
```sh
g++ -std=c++20 -Wall -Wextra -Werror -Isrc tests/challenge_builder_manifest_fixture.cpp -o /tmp/challenge_builder_manifest
/tmp/challenge_builder_manifest synthetic > /tmp/challenge-manifest-synthetic.json
python3 -m http.server 8765 --bind 127.0.0.1 --directory development/stage-05/builder
```
Open http://127.0.0.1:8765/ on the same development machine and choose the generated JSON file. Do not expose port 8765 externally or deploy these assets. Stop server when finished. Real catalogue export/publishing requires exact release approval, verified installed/enabled rules, no synthetic data. Browser tests are separate from native gameplay and real 3.3.5a Shrine input testing.

## Remaining
Complete developer preview tests, approved rule summaries and difficulty scoring, presets, separate administrator editor, catalogue release identity, final Stage5 acceptance. Stage6 native code entry and protected publishing and all Stage4/earlier outstanding gates remain open. No live activation or publication.
