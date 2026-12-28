import {loadManifest} from "./catalogue.mjs";

// Local proposals only. No release serializer, authentication, publishing or
// runtime permission. The original validated development manifest is immutable.
const clone=x=>JSON.parse(JSON.stringify(x));
const keys=(o,k)=>o!==null&&typeof o==="object"&&!Array.isArray(o)&&
  Object.keys(o).length===k.length&&k.every(x=>Object.hasOwn(o,x));
const same=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const u32=n=>Number.isInteger(n)&&n>0&&n<=0xffffffff;
const dense=a=>Array.isArray(a)&&Array.from({length:a.length},(_,i)=>Object.hasOwn(a,i)).every(Boolean);
const validOptions=a=>Array.isArray(a)&&a.length>0&&a.length<=17&&dense(a)&&
  a.every((q,i)=>Number.isInteger(q)&&q>=4&&q<=20&&(!i||q>a[i-1]));
const fail=message=>{throw new Error(message);};

export function createEditor(raw) {
  const original=loadManifest(raw), base=clone(raw), view=original.describe();
  if(view.version===0xffffffff)fail("Catalogue version exhausted; review required.");
  const targetVersion=view.version+1;
  const baseline=view.presets.map(p=>{
    const {ids,rates}=original.decode(p.code);
    return {id:p.id,name:p.name,revision:p.revision,ids,rates};
  });
  const initial={
    schemaVersion:1,status:"admin-draft-only",baseCatalogue:base,targetVersion,
    pricingOptions:view.pricing?.map(c=>[...c.allowedQuarters])??null,
    presets:baseline
  };
  function inspect(draft) {
    if(!keys(draft,["schemaVersion","status","baseCatalogue","targetVersion","pricingOptions","presets"])||
       draft.schemaVersion!==1||draft.status!=="admin-draft-only"||
       draft.targetVersion!==targetVersion||!same(draft.baseCatalogue,base))
      fail("Draft does not match the loaded base catalogue and next version.");
    const options=draft.pricingOptions;
    if(view.pricing ? (!Array.isArray(options)||options.length!==7||!dense(options)||!options.every(validOptions)) : options!==null)
      fail("Each available price category requires sorted unique quarter values from 4 to 20.");
    if(!Array.isArray(draft.presets)||draft.presets.length>64||!dense(draft.presets))
      fail("Invalid preset list.");
    // A temporary, non-exportable preview of proposed choices. No expansion
    // of base rule IDs, handlers, reviewed combinations or conflict policy.
    const preview=clone(base);
    preview.catalogueVersion=targetVersion;
    preview.presets=[];
    if(preview.pricing)preview.pricing.categories.forEach((c,i)=>c.allowedQuarters=[...options[i]]);
    const model=loadManifest(preview);
    for(const p of draft.presets) {
      if(!keys(p,["id","name","revision","ids","rates"])||!u32(p.revision))
        fail("Invalid preset fields or revision.");
      const code=model.encode(p.ids,p.rates);
      if(!code)fail("Preset "+String(p.id)+" is not a valid reviewed selection with the proposed pricing.");
      const canonical=model.decode(code);
      if(!same(canonical.ids,p.ids))fail("Preset rule IDs must be in canonical order.");
      const old=baseline.find(x=>x.id===p.id);
      const changed=old&&(!same(old.ids,p.ids)||!same(old.rates,p.rates)||old.name!==p.name);
      const required=old?old.revision+(changed?1:0):1;
      if(p.revision!==required)fail("Preset revision must reflect its change from the base.");
      preview.presets.push({id:p.id,name:p.name,revision:p.revision,code});
    }
    // Reuse exact browser manifest checks for labels, IDs and uniqueness.
    loadManifest(preview);
    return {targetVersion,options:clone(options),presets:clone(preview.presets)};
  }
  function fresh(){return clone(initial);}
  function proposal(draft,id,name,ids,rates){
    const next=clone(draft);
    // Validate existing draft identity and options without requiring old
    // presets to still fit after an option edit; full inspect is mandatory
    // before export and before accepting a newly constructed preset.
    const probe={...next,presets:[]};
    inspect(probe);
    const preview=clone(base);
    preview.catalogueVersion=targetVersion;preview.presets=[];
    if(preview.pricing)preview.pricing.categories.forEach((c,i)=>c.allowedQuarters=[...next.pricingOptions[i]]);
    const model=loadManifest(preview),code=model.encode(ids,rates);
    if(!code)fail("Selection is not available under the proposed options.");
    const choice=model.decode(code),old=baseline.find(p=>p.id===id);
    const changed=old&&(!same(old.ids,choice.ids)||!same(old.rates,choice.rates)||old.name!==name);
    const item={id,name,revision:old?old.revision+(changed?1:0):1,ids:choice.ids,rates:choice.rates};
    const index=next.presets.findIndex(p=>p.id===id);
    if(index<0)next.presets.push(item);else next.presets[index]=item;
    inspect(next);
    return next;
  }
  function serialize(draft){inspect(draft);return JSON.stringify(draft,null,2);}
  function parse(text){
    if(typeof text!=="string"||text.length>262144)fail("Draft is too large.");
    const draft=JSON.parse(text);inspect(draft);return clone(draft);
  }
  return Object.freeze({fresh,inspect,proposal,serialize,parse,describe:()=>original.describe()});
}
