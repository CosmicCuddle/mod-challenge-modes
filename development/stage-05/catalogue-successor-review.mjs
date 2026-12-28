// Private, offline release preparation. No publication or runtime authority.
// The trusted checkpoint and expected candidate identity must be acquired
// independently; never construct them from an untrusted proposed history.
import {reviewHistory} from "./catalogue-history-review.mjs";
import {loadManifest} from "./builder/catalogue.mjs";

const keys=(x,names)=>x!==null&&typeof x==="object"&&!Array.isArray(x)&&
  Object.keys(x).length===names.length&&names.every(n=>Object.hasOwn(x,n));
const u32=n=>Number.isInteger(n)&&n>0&&n<=0xffffffff;
const digest=s=>typeof s==="string"&&/^[a-f0-9]{64}$/.test(s);
const fail=message=>{throw new Error(message);};
const validEntry=x=>keys(x,["version","sha256"])&&u32(x.version)&&digest(x.sha256);
const sameEntry=(a,b)=>a.version===b.version&&a.sha256===b.sha256;

// No implicit genesis: an initial release needs a separately reviewed anchor.
// This function covers a successor to an established trusted checkpoint only.
export function reviewSuccessor(history,candidate,trustedCheckpoint,expectedCandidate) {
  if(!Array.isArray(history)||!history.length||
     !Array.isArray(trustedCheckpoint)||trustedCheckpoint.length!==history.length||
     !Array.from({length:trustedCheckpoint.length},(_,i)=>Object.hasOwn(trustedCheckpoint,i)&&validEntry(trustedCheckpoint[i])).every(Boolean))
    fail("Complete trusted history checkpoint required");
  if(!validEntry(expectedCandidate))fail("Independently reviewed candidate identity required");
  // Only the current schema is eligible for a successor.
  const model=loadManifest(candidate);
  const previous=reviewHistory(history);
  if(!previous.entries.every((entry,i)=>sameEntry(entry,trustedCheckpoint[i])))
    fail("Historical catalogue differs from trusted checkpoint");
  const result=reviewHistory([...history,candidate]);
  const actual=result.entries.at(-1);
  if(!sameEntry(actual,expectedCandidate))fail("Candidate differs from reviewed identity");
  return {
    status:"development-successor-reviewed-only",
    catalogueVersion:model.describe().version,
    sha256:actual.sha256,
    history:result.entries,
    retiredPresetIds:result.retiredPresetIds
  };
}
