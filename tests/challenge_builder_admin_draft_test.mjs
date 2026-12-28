import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {createEditor} from "../development/stage-05/builder/admin-draft.mjs";
import {loadManifest} from "../development/stage-05/builder/catalogue.mjs";
const [path,restricted,empty]=process.argv.slice(2);
const read=p=>JSON.parse(readFileSync(p,"utf8"));
const raw=read(path),editor=createEditor(raw);
let draft=editor.fresh();
assert.equal(editor.inspect(draft).targetVersion,43);
assert.equal(draft.presets.length,4);
assert.throws(()=>loadManifest(draft));
assert.deepEqual(editor.parse(editor.serialize(draft)),draft);
draft.pricingOptions[0]=[4,10,20];
draft=editor.proposal(draft,"high-riding","High Riding",["cost-of-living"],[20,10,12,8,6,8,8]);
assert.equal(editor.inspect(draft).presets.at(-1).code,"NXC1:43:cost-of-living:20,10,12,8,6,8,8");
assert.equal(draft.presets.at(-1).revision,1);
draft=editor.proposal(draft,"frugal-adventurer","Changed name",["cost-of-living"],[20,10,12,8,6,8,8]);
assert.equal(draft.presets[0].revision,2);
assert.throws(()=>editor.proposal(draft,"bad","Bad",["hardcore","slow-xp"],null));
assert.throws(()=>editor.proposal(draft,"bad","Bad",["hardcore","semi-hardcore"],null));
assert.throws(()=>editor.proposal(draft,"bad","Bad",["hardcore","iron-man"],null));
assert.throws(()=>editor.proposal(draft,"bad","Bad",["hardcore"],[4,4,4,4,4,4,4]));
assert.throws(()=>editor.proposal(draft,"bad","Bad",["unknown"],null));
assert.throws(()=>editor.proposal(draft,"bad","Long Road",["hardcore"],null));
assert.throws(()=>editor.proposal(draft,"bad","Bad",["cost-of-living"],[19,10,12,8,6,8,8]));
for(const change of [
 d=>d.targetVersion=42,d=>d.status="published",d=>d.baseCatalogue.rules[0].description="changed",
 d=>d.pricingOptions[0]=[],d=>d.pricingOptions[0]=[4,4],d=>d.pricingOptions[0]=[3,4],
 d=>d.pricingOptions[0]=[4,21],d=>d.pricingOptions[0]=[4],d=>d.presets[0].revision=1,
 d=>d.presets[0].ids=["hardcore","semi-hardcore"],d=>d.presets.push(d.presets[0])
]){
 const bad=structuredClone(draft);change(bad);assert.throws(()=>editor.inspect(bad));
}
const saved=editor.serialize(draft);
assert.throws(()=>createEditor(read(restricted)).parse(saved));
const narrow=createEditor(read(restricted));
assert.equal(narrow.fresh().pricingOptions,null);
assert.throws(()=>narrow.proposal(narrow.fresh(),"bad","Bad",["cost-of-living"],[4,4,4,4,4,4,4]));
assert.equal(createEditor(read(empty)).inspect(createEditor(read(empty)).fresh()).presets.length,0);
raw.rules.length=0;assert.equal(editor.describe().rules.length,9);
draft=editor.fresh();assert.equal(draft.targetVersion,43);assert.equal(draft.presets[0].revision,1);
console.log("PASS: administrator draft base/version binding, exact pricing, preset revisions, conflict/duplicate rejection, roundtrip, public manifest refusal and reset");
