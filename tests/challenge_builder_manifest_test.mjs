import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {loadManifest} from "../development/stage-05/builder/catalogue.mjs";

const [syntheticPath,restrictedPath,emptyPath,vectorsPath]=process.argv.slice(2);
const read=p=>JSON.parse(readFileSync(p,"utf8"));
const raw=read(syntheticPath);
const catalogue=loadManifest(raw);
const restricted=loadManifest(read(restrictedPath));
const empty=loadManifest(read(emptyPath));
assert.equal(empty.encode(["hardcore"]),null);
assert.equal(restricted.encode(["hardcore"]),"NXC1:42:hardcore:-");
assert.equal(restricted.encode(["slow-xp"]),null);
assert.equal(restricted.describe().pricing,null);
assert.equal(catalogue.describe().rules.length,9);
assert.equal(catalogue.describe().difficultyRevision,2);
assert.equal(empty.estimate(["hardcore"]),null);
assert.equal(restricted.estimate(["hardcore"]).band,"Extreme");
const copy=new Map(catalogue.describe().rules.map(r=>[r.id,r.description]));
for(const [id,fragment] of [
  ["hardcore","recovery and permanent reward delivery are not active"],
  ["semi-hardcore","Being killed by a creature"],
  ["self-crafted","identify your character as its creator"],
  ["item-quality","poor (grey) or normal (white)"],
  ["slow-xp","reviewed configuration"],
  ["very-slow-xp","configured multiplier"],
  ["quest-xp-only","dungeon-finder quest XP sources"],
  ["iron-man","no group invitations or acceptance"],
  ["cost-of-living","Protected payments are not active"]
])assert.ok(copy.get(id).includes(fragment),id);
assert.equal(restricted.describe().rules[0].description,copy.get("hardcore"));
assert.equal(empty.describe().rules.length,0);
assert.equal(catalogue.describe().pricing.length,7);
assert.equal(catalogue.describe().presets.length,4);
assert.equal(restricted.describe().presets.length,0);
assert.equal(empty.describe().presets.length,0);
assert.equal(catalogue.describe().presets[0].code,"NXC1:42:slow-xp,cost-of-living:10,10,12,8,6,8,8");
for(const p of catalogue.describe().presets) assert.ok(catalogue.decode(p.code));

for(const id of ["hardcore","semi-hardcore","self-crafted","item-quality"]){
  assert.equal(catalogue.encode([id,"iron-man"]),null);
  assert.equal(catalogue.estimate([id,"iron-man"]),null);
  assert.ok(catalogue.describe().rules.find(r=>r.id===id).conflicts.includes("iron-man"));
}
const lines=readFileSync(vectorsPath,"utf8").trim().split("\n");
let compared=0, passed=0, refused=0, unknown=0;
for(const line of lines) {
  const row=JSON.parse(line);
  if(row.unknownBits) {
    // Reserved/internal bits cannot be expressed as public IDs.
    assert.equal(row.code,null);
    assert.equal(row.difficulty,null);
    unknown++;
    continue;
  }
  assert.equal(catalogue.encode(row.ids,row.pricing),row.code);
  assert.deepEqual(catalogue.estimate(row.ids,row.pricing),row.difficulty);
  assert.deepEqual(catalogue.estimate([...row.ids].reverse(),row.pricing),row.difficulty);
  if(row.code!==null) {
    const decoded=catalogue.decode(row.code);
    assert.deepEqual(decoded,{catalogueVersion:42,ids:row.ids,rates:row.pricing});
    assert.equal(catalogue.encode([...row.ids].reverse(),row.pricing),row.code);
    passed++;
  } else refused++;
  compared++;
}
assert.equal(lines.length,2816);
assert.equal(unknown,512);
assert.equal(compared,2304);
assert.ok(passed>0&&refused>0);
const invalid=["NXC1:41:hardcore:-","NXC1:42:hardcore,slow-xp:-","NXC1:42:hardcore,hardcore:-",
  "NXC1:42:unknown:-","NXC1:042:hardcore:-","NXC1:42:hardcore:- ","NXC1:42:hardcore:-\n",
  "NXC1:42:hardcore:-\0","NXC1:42:cost-of-living:4,4,4,4,4,4,256",
  "NXC1:42:cost-of-living:4,4,4,4,4,4,4,4","NXC2:42:hardcore:-","x".repeat(193)];
for(const code of invalid) assert.equal(catalogue.decode(code),null);
const mutations=[
  x=>x.status="published",
  x=>x.schemaVersion=1,
  x=>x.schemaVersion=2,
  x=>x.schemaVersion=3,
  x=>x.difficultyRevision=1,
  x=>delete x.difficultyRevision,
  x=>x.rules[0].handlerVersion=2,
  x=>delete x.presets,
  x=>x.presets.push(x.presets[0]),
  x=>x.presets[0].name=x.presets[1].name,
  x=>x.presets[0].revision=0,
  x=>x.presets[0].code="NXC1:41:hardcore:-",
  x=>x.presets[0].code="NXC1:42:hardcore,slow-xp:-",
  x=>x.presets[0].code="NXC1:42:cost-of-living:20,4,4,4,4,4,4",
  x=>x.catalogueVersion=0,
  x=>x.secrets="not-allowed",
  x=>x.rules.push(x.rules[0]),
  x=>x.rules[0].handlerVersion=0,
  x=>x.rules[0].conflicts=[],
  x=>{for(const r of x.rules)if(r.id==="iron-man")r.conflicts=r.conflicts.filter(id=>id!=="hardcore");else if(r.id==="hardcore")r.conflicts=r.conflicts.filter(id=>id!=="iron-man");},
  x=>x.reviewedSelections.push(["hardcore","iron-man"]),
  x=>x.reviewedSelections.push(["hardcore","semi-hardcore"]),
  x=>x.reviewedSelections.push(["unpublished"]),
  x=>x.pricing.guildRepairsAllowed=true,
  x=>x.pricing.categories[0].allowedQuarters=[3],
  x=>x.pricing.categories[0].allowedQuarters=[4,4],
  x=>x.pricing.categories.pop(),
  x=>x.pricing.categories.reverse(),
  x=>delete x.pricing.categories[0].allowedQuarters[0],
  x=>delete x.rules[0],
  x=>delete x.reviewedSelections[0]
];
for(const mutate of mutations) {
  const bad=structuredClone(raw);mutate(bad);
  assert.throws(()=>loadManifest(bad),/Invalid development catalogue/);
}
assert.equal(catalogue.encode(["cost-of-living"],Array(7)),null);
assert.equal(catalogue.encode(Array(1)),null);
raw.presets[0].name="changed";
raw.reviewedSelections.length=0;
raw.pricing.categories[0].allowedQuarters.push(20);
const view=catalogue.describe();
view.presets[0].name="changed again";
assert.equal(catalogue.describe().presets[0].name,"Frugal Adventurer");
view.rules.length=0;
view.pricing[0].allowedQuarters.push(20);
assert.equal(catalogue.encode(["hardcore"]),"NXC1:42:hardcore:-");
assert.equal(catalogue.encode(["cost-of-living"],[20,4,4,4,4,4,4]),null);
console.log("PASS: "+compared+" native/browser code and difficulty parity cases ("+passed+" candidates, "+refused+" refusals), "+unknown+" reserved-bit refusals, malformed manifest and immutable view checks");
