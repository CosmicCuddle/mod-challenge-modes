import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {reviewHistory} from "../development/stage-05/catalogue-history-review.mjs";
import {reviewSuccessor} from "../development/stage-05/catalogue-successor-review.mjs";
import {loadManifest} from "../development/stage-05/builder/catalogue.mjs";

const current=JSON.parse(readFileSync(process.argv[2],"utf8"));
const clone=structuredClone;
const next=old=>{
  const v=clone(old);v.catalogueVersion++;
  for(const p of v.presets)p.code=p.code.replace(/^NXC1:[0-9]+:/,"NXC1:"+v.catalogueVersion+":");
  return v;
};
const legacy=clone(current);legacy.schemaVersion=2;delete legacy.difficultyRevision;
const successor=next(current);
const middle=next(legacy);middle.schemaVersion=3;middle.difficultyRevision=2;
// Preserve the previous structural-only overlap metadata in historical fixtures.
for(const raw of [legacy,middle])for(const r of raw.rules){
  if(r.id==="iron-man")r.conflicts=r.conflicts.filter(id=>id==="self-crafted");
  if(["hardcore","semi-hardcore","item-quality"].includes(r.id))r.conflicts=r.conflicts.filter(id=>id!=="iron-man");
}
const upgraded=next(middle);upgraded.schemaVersion=4;
upgraded.rules=structuredClone(current.rules);
assert.throws(()=>loadManifest(legacy),/Invalid development catalogue/);
const oldReview=reviewHistory([legacy]);
assert.notEqual(oldReview.entries[0].sha256,reviewHistory([current]).entries[0].sha256);
const trusted=reviewHistory([legacy,middle,upgraded]).entries;
const third=next(upgraded);
const expected=reviewHistory([legacy,middle,upgraded,third]).entries.at(-1);
const result=reviewSuccessor([legacy,middle,upgraded],third,trusted,expected);
assert.equal(result.status,"development-successor-reviewed-only");
assert.equal(result.catalogueVersion,third.catalogueVersion);
assert.equal(result.sha256,expected.sha256);
assert.equal(result.history.length,4);
// These anchors are synthesized for test only, not actual authorization.
const singleAnchor=reviewHistory([current]).entries;
const singleExpected=reviewHistory([current,successor]).entries.at(-1);
assert.equal(reviewSuccessor([current],successor,singleAnchor,singleExpected).sha256,singleExpected.sha256);
const rewrite=clone(legacy);rewrite.rules[0].description+=" changed";
assert.throws(()=>reviewSuccessor([rewrite,middle,upgraded],third,trusted,expected),/Historical catalogue differs/);
assert.throws(()=>reviewSuccessor([upgraded],third,trusted,expected),/Complete trusted history/);
assert.throws(()=>reviewSuccessor([],third,[],expected),/Complete trusted history/);
assert.throws(()=>reviewSuccessor([legacy,middle,upgraded],third,[...trusted].reverse(),expected),/Historical catalogue differs/);
assert.throws(()=>reviewSuccessor([legacy,middle,upgraded],third,Array(3),expected),/Complete trusted history/);
const tampered=clone(third);tampered.rules[0].description+=" changed";
assert.throws(()=>reviewSuccessor([legacy,middle,upgraded],tampered,trusted,expected),/Candidate differs/);
assert.throws(()=>reviewSuccessor([legacy,middle,upgraded],third,trusted,null),/reviewed candidate identity/);
assert.throws(()=>reviewSuccessor([legacy,middle,upgraded],third,trusted,{...expected,approved:true}),/reviewed candidate identity/);
assert.throws(()=>reviewSuccessor([legacy,middle,upgraded],upgraded,trusted,expected),/versions/);
const downgrade=next(upgraded);downgrade.schemaVersion=2;delete downgrade.difficultyRevision;
assert.throws(()=>reviewHistory([legacy,middle,upgraded,downgrade]),/regressing historical/);
assert.throws(()=>reviewSuccessor([legacy,middle,upgraded],downgrade,trusted,expected),/Invalid development catalogue/);
const badLegacy=clone(legacy);badLegacy.presets[0].code="NXC1:41:hardcore:-";
assert.throws(()=>reviewHistory([badLegacy]),/Invalid development catalogue/);
const retired=next(legacy),old=retired.presets.shift();
const upgradeRetired=next(retired);upgradeRetired.schemaVersion=4;upgradeRetired.rules=structuredClone(current.rules);upgradeRetired.difficultyRevision=2;
const retirement=reviewHistory([legacy,retired,upgradeRetired]);
assert.deepEqual(retirement.retiredPresetIds,[old.id]);
const reuse=next(upgradeRetired);
reuse.presets.push({...old,code:old.code.replace(/^NXC1:[0-9]+:/,"NXC1:"+reuse.catalogueVersion+":")});
assert.throws(()=>reviewSuccessor([legacy,retired,upgradeRetired],reuse,retirement.entries,{version:reuse.catalogueVersion,sha256:"a".repeat(64)}),/Retired preset/);
console.log("PASS: exact schema 2/3/4 history, downgrade refusal, trusted checkpoint and successor identity, tampering/truncation and cross-schema retirement refusal");
