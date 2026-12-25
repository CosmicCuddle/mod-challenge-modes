// Offline evidence verification only. No IO, credentials, approval or publication.
import {createHash} from "node:crypto";
import {reviewSuccessor} from "./catalogue-successor-review.mjs";
const files=Object.freeze(["index.html","builder.css","builder.mjs","catalogue.mjs"]);
const keys=(x,names)=>x!==null&&typeof x==="object"&&!Array.isArray(x)&&
  Object.keys(x).length===names.length&&names.every(n=>Object.hasOwn(x,n));
const digest=s=>typeof s==="string"&&/^[a-f0-9]{64}$/.test(s);
const hash=bytes=>createHash("sha256").update(bytes).digest("hex");
const fail=message=>{throw new Error(message);};
function checkedBytes(bytes,limit,label) {
  if(!Buffer.isBuffer(bytes)||!bytes.length||bytes.length>limit)
    fail("Invalid bytes: "+label);
  return bytes;
}
// expectedEvidence must come from a separately protected review record,
// NOT from the submitted files. No authentication of that record here.
export function reviewArtifacts(history,manifestBytes,assets,trustedCheckpoint,expectedEvidence) {
  if(!keys(expectedEvidence,["candidate","manifestSha256","assets"])||
     !digest(expectedEvidence.manifestSha256)||
     !keys(expectedEvidence.assets,files)||!files.every(n=>digest(expectedEvidence.assets[n])))
    fail("Independent artifact identities required");
  if(!keys(assets,files))fail("Exact four player assets required");
  const raw=checkedBytes(manifestBytes,262144,"manifest");
  if(hash(raw)!==expectedEvidence.manifestSha256)fail("Manifest bytes differ from reviewed artifact");
  // Fatal UTF-8 decoding; a byte order mark is not a valid native export.
  let manifest;
  try{manifest=JSON.parse(new TextDecoder("utf-8",{fatal:true,ignoreBOM:true}).decode(raw));}
  catch{fail("Manifest is not valid UTF-8 JSON");}
  const reviewed=reviewSuccessor(history,manifest,trustedCheckpoint,expectedEvidence.candidate);
  const verified={};
  for(const name of files){
    const bytes=checkedBytes(assets[name],1048576,name);
    const actual=hash(bytes);
    if(actual!==expectedEvidence.assets[name])fail("Player asset differs from reviewed artifact: "+name);
    verified[name]=actual;
  }
  return {status:"development-artifacts-reviewed-only",catalogueVersion:reviewed.catalogueVersion,
    manifestSha256:expectedEvidence.manifestSha256,canonicalSha256:reviewed.sha256,
    assets:verified,retiredPresetIds:reviewed.retiredPresetIds};
}
