import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {reviewHistory} from "../development/stage-05/catalogue-history-review.mjs";
import {reviewArtifacts} from "../development/stage-05/catalogue-artifact-review.mjs";
const base=JSON.parse(readFileSync(process.argv[2],"utf8")), candidate=structuredClone(base);
candidate.catalogueVersion++;
for(const p of candidate.presets)p.code=p.code.replace(/^NXC1:[0-9]+:/,"NXC1:"+candidate.catalogueVersion+":");
const raw=Buffer.from(JSON.stringify(candidate)+"\n");
const sha=bytes=>createHash("sha256").update(bytes).digest("hex");
const assets=Object.fromEntries(["index.html","builder.css","builder.mjs","catalogue.mjs"].map(n=>[n,readFileSync("development/stage-05/builder/"+n)]));
// Synthetic identities only; no owner approval or installed release evidence.
const checkpoint=reviewHistory([base]).entries;
const expected={candidate:reviewHistory([base,candidate]).entries.at(-1),manifestSha256:sha(raw),
  assets:Object.fromEntries(Object.entries(assets).map(([n,bytes])=>[n,sha(bytes)]))};
const ok=reviewArtifacts([base],raw,assets,checkpoint,expected);
assert.equal(ok.status,"development-artifacts-reviewed-only");
assert.equal(ok.catalogueVersion,candidate.catalogueVersion);
assert.deepEqual(ok.assets,expected.assets);
assert.equal(ok.canonicalSha256,expected.candidate.sha256);
assert.equal(ok.manifestSha256,expected.manifestSha256);
assert.throws(()=>reviewArtifacts([base],Buffer.from(JSON.stringify(candidate)),assets,checkpoint,expected),/Manifest bytes differ/);
for(const n of Object.keys(assets)){
  const changed={...assets,[n]:Buffer.concat([assets[n],Buffer.from(" " )])};
  assert.throws(()=>reviewArtifacts([base],raw,changed,checkpoint,expected),/Player asset differs/);
}
const missing={...assets};delete missing["builder.css"];
assert.throws(()=>reviewArtifacts([base],raw,missing,checkpoint,expected),/Exact four/);
assert.throws(()=>reviewArtifacts([base],raw,{...assets,"admin.html":Buffer.from("test")},checkpoint,expected),/Exact four/);
assert.throws(()=>reviewArtifacts([base],raw,{...assets,"index.html":"not bytes"},checkpoint,expected),/Invalid bytes/);
assert.throws(()=>reviewArtifacts([base],raw,assets,checkpoint,{...expected,approved:true}),/Independent artifact/);
assert.throws(()=>reviewArtifacts([base],raw,assets,checkpoint,{...expected,candidate:{...expected.candidate,sha256:"0".repeat(64)}}),/Candidate differs/);
const invalid=Buffer.from([0xff,0xfe]);
assert.throws(()=>reviewArtifacts([base],invalid,assets,checkpoint,{...expected,manifestSha256:sha(invalid)}),/not valid UTF-8 JSON/);
const bom=Buffer.concat([Buffer.from([0xef,0xbb,0xbf]),raw]);
assert.throws(()=>reviewArtifacts([base],bom,assets,checkpoint,{...expected,manifestSha256:sha(bom)}),/not valid UTF-8 JSON/);
assert.throws(()=>reviewArtifacts([base],Buffer.alloc(262145),assets,checkpoint,expected),/Invalid bytes/);
assert.throws(()=>reviewArtifacts([base],raw,{...assets,"index.html":Buffer.alloc(1048577)},checkpoint,expected),/Invalid bytes/);
assert.deepEqual(reviewArtifacts([base],raw,assets,checkpoint,expected),ok);
console.log("PASS: exact raw manifest and four player asset identities, changed bytes, extra/missing files, invalid encoding, bounds and independent candidate mismatch refusal");
