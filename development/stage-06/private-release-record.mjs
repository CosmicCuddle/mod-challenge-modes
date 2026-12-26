// Private offline release record preparation. No storage writes, signing,
// activation or publication. The independently protected head is mandatory;
// never reconstruct trust from a submitted chain or proposed successor.
import {createHash} from "node:crypto";
import {reviewPrivateReleaseBridge} from "./private-release-bridge.mjs";
import {reviewHistory} from "../stage-05/catalogue-history-review.mjs";
const files=["index.html","builder.css","builder.mjs","catalogue.mjs"];
const keys=(o,names)=>o!==null&&typeof o==="object"&&!Array.isArray(o)&&
  Object.keys(o).length===names.length&&names.every(n=>Object.hasOwn(o,n));
const digest=s=>typeof s==="string"&&/^[a-f0-9]{64}$/.test(s)&&!/^0+$/.test(s);
const version=n=>Number.isInteger(n)&&n>0&&n<=0xffffffff;
const fail=m=>{throw new Error(m);};
const recordKeys=["version","nativeSha256","manifestSha256","canonicalSha256","assets","previousSha256"];
function valid(record){
  return keys(record,recordKeys)&&version(record.version)&&
    [record.nativeSha256,record.manifestSha256,record.canonicalSha256].every(digest)&&
    keys(record.assets,files)&&files.every(n=>digest(record.assets[n]))&&
    (record.previousSha256===null||digest(record.previousSha256));
}
// Domain-separated stable encoding, independent of JSON property order.
export function privateRecordDigest(record){
  if(!valid(record))fail("Invalid private release record");
  return createHash("sha256").update(JSON.stringify([
    "NXC-PRIVATE-RELEASE-RECORD-1",record.version,record.nativeSha256,
    record.manifestSha256,record.canonicalSha256,
    files.map(n=>[n,record.assets[n]]),record.previousSha256
  ]),"utf8").digest("hex");
}
export function verifyPrivateRecordChain(records,trustedHead){
  if(!keys(trustedHead,["version","sha256"])||!version(trustedHead.version)||
     !digest(trustedHead.sha256))fail("Independent protected release head required");
  if(!Array.isArray(records)||!records.length||records.length>4096)
    fail("Complete private release record chain required");
  let prior=null;
  for(let i=0;i<records.length;i++){
    const record=records[i];
    if(!Object.hasOwn(records,i)||!valid(record))fail("Invalid private release record");
    if(record.previousSha256!==(prior?.sha256??null)||
       (prior&&record.version!==prior.version+1))
      fail("Broken private release record chain");
    prior={version:record.version,sha256:privateRecordDigest(record)};
  }
  if(prior.version!==trustedHead.version||prior.sha256!==trustedHead.sha256)
    fail("Private release history differs from protected head");
  return prior;
}
// The native-bound history may start later than historical website manifests,
// but must cover an exact continuous suffix through the current website head.
// Every candidate still goes through the existing full website history review.
export function preparePrivateSuccessorRecord(records,trustedHead,history,manifestBytes,
    assets,trustedHistory,expectedWebsite,nativeBytes,expectedNative){
  const prior=verifyPrivateRecordChain(records,trustedHead);
  const websiteHistory=reviewHistory(history).entries;
  if(websiteHistory.length<records.length)fail("Missing matching website history");
  const suffix=websiteHistory.slice(-records.length);
  if(records.some((r,i)=>r.version!==suffix[i].version||r.canonicalSha256!==suffix[i].sha256))
    fail("Private release records do not match website history");
  const reviewed=reviewPrivateReleaseBridge(history,manifestBytes,assets,trustedHistory,
    expectedWebsite,nativeBytes,expectedNative);
  if(reviewed.version!==prior.version+1)fail("Private release version must advance once");
  const record={version:reviewed.version,nativeSha256:reviewed.nativeSha256,
    manifestSha256:reviewed.manifestSha256,canonicalSha256:reviewed.canonicalSha256,
    assets:Object.fromEntries(files.map(n=>[n,reviewed.assets[n]])),previousSha256:prior.sha256};
  return {status:"private-successor-record-prepared-only",record,
    proposedHead:{version:record.version,sha256:privateRecordDigest(record)}};
}

// Explicit first native-bound record proposal only. This MUST NOT be used
// to replace, recover or reset an existing protected head. The operator
// independently establishes that this is the first native-bound record.
// It still requires independently trusted pre-existing website history
// and expected candidate/native/artifact identities, not self-approval.
export function prepareFirstPrivateRecord(history,manifestBytes,assets,trustedHistory,
    expectedWebsite,nativeBytes,expectedNative){
  const reviewed=reviewPrivateReleaseBridge(history,manifestBytes,assets,trustedHistory,
    expectedWebsite,nativeBytes,expectedNative);
  const record={version:reviewed.version,nativeSha256:reviewed.nativeSha256,
    manifestSha256:reviewed.manifestSha256,canonicalSha256:reviewed.canonicalSha256,
    assets:Object.fromEntries(files.map(n=>[n,reviewed.assets[n]])),previousSha256:null};
  return {status:"private-first-record-prepared-only",record,
    proposedHead:{version:record.version,sha256:privateRecordDigest(record)}};
}
