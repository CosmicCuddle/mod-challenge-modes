# Private operator catalogue review — isolated development only

25 December 2026. Prior c9cf66b native51843048015/selection51843048238/policy51843047997 all passed. One offline command connects the existing native export parser, website history/artifact review and native-bound release record preparation. No production execution or approval.

## Inputs

Use two separately protected directories, with no nesting or links escaping either root. Candidate directory: catalogue-export.log (exact one isolated startup export), manifest.json, index.html, builder.css, builder.mjs, catalogue.mjs. Independently reviewed evidence directory: website-history.json (complete prior manifest array), website-checkpoint.json (independent expected history entries), expected-website.json (existing candidate canonical entry and raw manifest/four asset digests), expected-native.json (version and sha256 independently reviewed). For later releases also records.json and protected-head.json. No sample live values or self-generated trusted evidence. These file names are local review conventions, not runtime paths.

Run from the development repository with Node:
```sh
node development/stage-06/private-release-review-cli.mjs successor /path/to/candidate /path/to/protected-evidence
```
The explicit first mode prepares the first native-bound record with null predecessor only when operator has independently established no previous native-bound head exists; still requires independently trusted prior website history and candidate evidence. It must never be used as recovery/reset or as fallback for a failed successor. Refuses first mode if local records/head exist; cannot prove external absence. If no independently reviewed prior website anchor exists, stop for owner review; no automatic genesis. This is not signing or release approval.

Output is JSON proposed record and proposed head only, marked reviewOnly, never an update. Failure exits nonzero and does not print a proposal. Bounded reads, separate directories and regular-file checks; no writes/network/credentials, no publication, no runtime activation. Inputs should be immutable during review. Directory separation does not establish authority; protected evidence permissions, independent actual approval, independent source/build/installed asset verification and protected atomic storage/anti-rollback still need a real approved operator process. No actual production records created. Tests run real CLI on temporary synthetic directories, compare exact proposal, check first/successor refusal, missing head, changed identity, nested evidence, escaped symlink and unchanged history. No hosted workflow added, use existing tests. No production, stable merges, publication, extra expenditure, DBC changes or Stage7. Next prioritize actual disposable realm/client validation and shared writer integration rather than more record formats.
