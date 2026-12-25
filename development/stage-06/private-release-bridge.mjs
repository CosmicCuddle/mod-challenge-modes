// Private offline bridge only. No IO, publishing, signing or enrollment.
// Native identity bytes must be produced from the independently reviewed
// server image, not reconstructed from website choices or player input.
import {createHash} from "node:crypto";
import {reviewArtifacts} from "../stage-05/catalogue-artifact-review.mjs";

const tag=Buffer.from("NXC-PRIVATE-IMAGE-1","ascii");
const ids=["hardcore","semi-hardcore","self-crafted","item-quality","slow-xp","very-slow-xp","quest-xp-only","iron-man",null,"cost-of-living"];
const known=767, economy=512, rateMask=131071;
const preset=[10,10,12,8,6,8,8];
const hash=bytes=>createHash("sha256").update(bytes).digest("hex");
const validDigest=s=>typeof s==="string"&&/^[a-f0-9]{64}$/.test(s)&&!/^0+$/.test(s);
const fail=message=>{throw new Error(message);};
const equal=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const maskIds=mask=>ids.filter((id,i)=>id!==null&&(mask&(1<<i)));
const popcount=mask=>maskIds(mask).length;

// Parse the exact bounded native identity wire format, not a second
// gameplay validator. The independent reviewed native digest is mandatory.
function inspectNative(bytes) {
  if(!Buffer.isBuffer(bytes)||bytes.length>16*1024*1024||
     !bytes.subarray(0,tag.length).equals(tag))fail("Invalid native image bytes");
  let at=tag.length;
  function read(){
    if(at+4>bytes.length)fail("Truncated native image");
    const n=bytes.readUInt32LE(at);at+=4;return n;
  }
  const version=read(),installed=read(),enabled=read(),approved=read(),published=read();
  if(!version||[installed,enabled,approved,published].some(m=>(m&~known)!==0)||
     (published&~(installed&enabled&approved))!==0)fail("Invalid native catalogue masks");
  const rates=Array.from({length:7},()=>read());
  if(rates.some((n,i)=>(n&~rateMask)!==0||
    ((published&economy)?!(n&(1<<(preset[i]-4))):n!==0)))fail("Invalid native pricing");
  if(read()!==1024)fail("Invalid native reviewed-mask count");
  const masks=[];
  for(let i=0;i<1024;i++){
    const bit=read();
    if(bit>1||(bit&&(!i||(i&~published))))fail("Invalid native reviewed mask");
    if(bit)masks.push(i);
  }
  if(!masks.length||masks.length>215||read()!==masks.length)
    fail("Incomplete native templates");
  const handlers=new Map();
  for(const mask of masks){
    if(read()!==mask||read()!==((mask&economy)?2:1)||read()!==popcount(mask))
      fail("Native template order/schema mismatch");
    for(let slot=0;slot<ids.length;slot++){
      if(!(mask&(1<<slot)))continue;
      const actualSlot=read(),handler=read();
      if(actualSlot!==slot||!handler||(handlers.has(slot)&&handlers.get(slot)!==handler))
        fail("Native rule identity mismatch");
      handlers.set(slot,handler);
      read();read();read(); // exact XP bits, disable level, item count are digest-bound
      for(let map=0;map<4;map++){
        const count=read();
        if(count>256)fail("Invalid native milestone count");
        let previous=-1;
        for(let i=0;i<count;i++){
          const level=read();read();
          if(level>255||level<=previous)fail("Invalid native milestone order");
          previous=level;
        }
      }
      if(read()!==(slot===9?1:0))fail("Native pricing presence mismatch");
      if(slot===9){
        if(!equal(Array.from({length:7},()=>read()),preset)||read()!==0||read()!==0)
          fail("Unsupported native classification template");
      }
    }
  }
  if(at!==bytes.length)fail("Unexpected trailing native data");
  return {version,published,rates,masks,handlers};
}

// The expected digest and expected website evidence must be obtained
// from independent protected review records. No automatic trust of inputs.
export function reviewPrivateReleaseBridge(history,manifestBytes,assets,trustedHistory,
    expectedWebsite,nativeBytes,expectedNative) {
  if(!expectedNative||Object.keys(expectedNative).length!==2||
     !Object.hasOwn(expectedNative,"version")||!Object.hasOwn(expectedNative,"sha256")||
     !Number.isInteger(expectedNative.version)||expectedNative.version<=0||
     expectedNative.version>0xffffffff||!validDigest(expectedNative.sha256))
    fail("Independent native checkpoint required");
  const native=inspectNative(nativeBytes);
  if(hash(nativeBytes)!==expectedNative.sha256||native.version!==expectedNative.version)
    fail("Native image differs from independent checkpoint");
  const website=reviewArtifacts(history,manifestBytes,assets,trustedHistory,expectedWebsite);
  const manifest=JSON.parse(manifestBytes.toString("utf8"));
  if(website.catalogueVersion!==native.version)fail("Native and website version mismatch");
  if(!equal(manifest.rules.map(r=>r.id),maskIds(native.published))||
     manifest.rules.some(r=>native.handlers.get(ids.indexOf(r.id))!==r.handlerVersion))
    fail("Native and website rule identity mismatch");
  if(!equal(manifest.reviewedSelections,native.masks.map(maskIds)))
    fail("Native and website reviewed combinations mismatch");
  const expectedRates=native.rates.map(bits=>Array.from({length:17},(_,i)=>i+4).filter(q=>bits&(1<<(q-4))));
  if(native.published&economy){
    if(!equal(manifest.pricing.categories.map(c=>c.allowedQuarters),expectedRates))
      fail("Native and website allowed pricing mismatch");
  }else if(manifest.pricing!==null)fail("Unexpected website pricing");
  return {status:"private-release-bridge-reviewed-only",version:native.version,
    nativeSha256:expectedNative.sha256,manifestSha256:website.manifestSha256,
    canonicalSha256:website.canonicalSha256,assets:website.assets,
    retiredPresetIds:website.retiredPresetIds};
}
