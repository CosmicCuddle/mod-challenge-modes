import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {readPrivateCatalogueExport} from "../development/stage-06/private-catalogue-export.mjs";
import {createHash} from "node:crypto";
import {reviewHistory} from "../development/stage-05/catalogue-history-review.mjs";
import {reviewPrivateReleaseBridge} from "../development/stage-06/private-release-bridge.mjs";
import {privateRecordDigest,verifyPrivateRecordChain,preparePrivateSuccessorRecord} from "../development/stage-06/private-release-record.mjs";
const base=JSON.parse(readFileSync(process.argv[2],"utf8"));
const raw=readFileSync(process.argv[3]), candidate=JSON.parse(raw);
const image=readFileSync(process.argv[4]);
const sha=b=>createHash("sha256").update(b).digest("hex");
const assets=Object.fromEntries(["index.html","builder.css","builder.mjs","catalogue.mjs"].map(n=>[n,readFileSync("development/stage-05/builder/"+n)]));
const history=[base], checkpoint=reviewHistory(history).entries;
// Synthetic fixture evidence ONLY. Actual independent protected review
// records must not be constructed from the submitted candidate.
const evidence=m=>({candidate:reviewHistory([...history,JSON.parse(m)]).entries.at(-1),
  manifestSha256:sha(m),assets:Object.fromEntries(Object.entries(assets).map(([n,b])=>[n,sha(b)]))});
const native={version:43,sha256:sha(image)}, website=evidence(raw);
const run=(m=raw,b=image,n=native,w=website)=>reviewPrivateReleaseBridge(history,m,assets,checkpoint,w,b,n);
const ok=run();
assert.equal(ok.status,"private-release-bridge-reviewed-only");
assert.equal(ok.version,43);assert.equal(ok.nativeSha256,sha(image));
assert.equal(ok.manifestSha256,sha(raw));
assert.throws(()=>run(raw,image,{...native,version:42}),/checkpoint/);
assert.throws(()=>run(raw,image,{...native,sha256:"0".repeat(64)}),/Independent/);
assert.throws(()=>run(raw,Buffer.concat([image,Buffer.from([0])])),/trailing/);
assert.throws(()=>run(raw,image.subarray(0,image.length-4)),/Truncated/);
const changed=Buffer.from(image);
changed[changed.length-5]^=1;
assert.throws(()=>run(raw,changed),/classification|checkpoint/);
const altered=structuredClone(candidate);
altered.pricing.categories[0].allowedQuarters=[10];
let bytes=Buffer.from(JSON.stringify(altered));
assert.throws(()=>run(bytes,image,native,evidence(bytes)),/allowed pricing mismatch/);
altered.pricing.categories[0].allowedQuarters=[10,11];
altered.reviewedSelections=altered.reviewedSelections.filter(x=>x.length!==2);
bytes=Buffer.from(JSON.stringify(altered));
assert.throws(()=>run(bytes,image,native,evidence(bytes)),/reviewed combinations mismatch/);
const wrongVersion=structuredClone(candidate);
wrongVersion.catalogueVersion=42;
bytes=Buffer.from(JSON.stringify(wrongVersion));
assert.throws(()=>run(bytes,image,native,{...website,manifestSha256:sha(bytes)}),/versions must advance/);
// A changed reward value is not visible in the website projection but
// must still fail the independently supplied native image hash.
const reward=Buffer.from(image), tagLength=Buffer.byteLength("NXC-PRIVATE-IMAGE-1");
// header 5+7+1+1024+1 u32, first template 3 u32, entry 5,
// empty title/talent maps, item map count, first item level, then ID.
const rewardOffset=tagLength+4*(5+7+1+1024+1+3+5+2+1+1);
assert.equal(reward.readUInt32LE(rewardOffset),123);
reward.writeUInt32LE(124,rewardOffset);
assert.throws(()=>run(raw,reward),/checkpoint/);
assert.deepEqual(run(),ok);
console.log("PASS native and website exact private release bridge, version, combinations, prices, independent image hash and history checks");

const baseRaw=readFileSync(process.argv[2]), baseImage=readFileSync(process.argv[5]);
// Synthetic independently held initial record and head for tests only.
// No production genesis or trust creation is implemented.
const initial={version:42,nativeSha256:sha(baseImage),manifestSha256:sha(baseRaw),
  canonicalSha256:checkpoint[0].sha256,assets:website.assets,previousSha256:null};
const head={version:42,sha256:privateRecordDigest(initial)};
assert.deepEqual(verifyPrivateRecordChain([initial],head),head);
const prepare=(records=[initial],trusted=head,priorHistory=history)=>
  preparePrivateSuccessorRecord(records,trusted,priorHistory,raw,assets,checkpoint,website,image,native);
const proposed=prepare();
assert.equal(proposed.status,"private-successor-record-prepared-only");
assert.equal(proposed.record.previousSha256,head.sha256);
assert.equal(proposed.record.nativeSha256,native.sha256);
assert.equal(proposed.record.canonicalSha256,website.candidate.sha256);
assert.equal(proposed.proposedHead.version,43);
const chain=[initial,proposed.record];
assert.deepEqual(verifyPrivateRecordChain(chain,proposed.proposedHead),proposed.proposedHead);
assert.throws(()=>verifyPrivateRecordChain([initial],proposed.proposedHead),/protected head/);
assert.throws(()=>verifyPrivateRecordChain(chain,head),/protected head/);
assert.throws(()=>verifyPrivateRecordChain([proposed.record],proposed.proposedHead),/Broken/);
assert.throws(()=>verifyPrivateRecordChain([initial,{...proposed.record,version:44}],proposed.proposedHead),/Broken/);
assert.throws(()=>verifyPrivateRecordChain([{...initial,nativeSha256:"1".repeat(64)},proposed.record],proposed.proposedHead),/Broken/);
assert.throws(()=>verifyPrivateRecordChain([initial,{...proposed.record,assets:{...proposed.record.assets,"index.html":"1".repeat(64)}}],proposed.proposedHead),/protected head/);
assert.throws(()=>verifyPrivateRecordChain(chain,null),/Independent/);
const unrelated={...initial,canonicalSha256:"2".repeat(64)};
assert.throws(()=>prepare([unrelated],{version:42,sha256:privateRecordDigest(unrelated)}),/do not match/);
assert.equal(privateRecordDigest(Object.fromEntries(Object.entries(initial).reverse())),head.sha256);
assert.deepEqual(prepare(),proposed);
console.log("PASS private release record chain, exact protected head, website history binding and rollback/tamper refusal");

const exportLog=readFileSync(process.argv[6],"utf8");
const extracted=readPrivateCatalogueExport(exportLog);
assert.equal(extracted.version,43);
assert.equal(extracted.sha256,native.sha256);
assert.deepEqual(extracted.bytes,image);
assert.deepEqual(readPrivateCatalogueExport(exportLog.trimEnd().split("\n").map(l=>"private startup logger: "+l).join("\r\n")),extracted);
assert.throws(()=>readPrivateCatalogueExport(exportLog+exportLog));
const rows=exportLog.trimEnd().split("\n");
assert.throws(()=>readPrivateCatalogueExport(rows.slice(0,-1).join("\n")));
assert.throws(()=>readPrivateCatalogueExport([rows[0],rows[2],rows[1],...rows.slice(3)].join("\n")));
const damaged=rows.slice();damaged[1]=damaged[1].slice(0,-1)+(damaged[1].endsWith("0")?"1":"0");
assert.throws(()=>readPrivateCatalogueExport(damaged.join("\n")),/digest mismatch/);
assert.throws(()=>readPrivateCatalogueExport(exportLog.replaceAll(" 43 "," 44 ")),/native version mismatch/);
assert.deepEqual(run(raw,extracted.bytes),ok);
console.log("PASS bounded native export transport, independent digest, complete chunk order and release bridge");
