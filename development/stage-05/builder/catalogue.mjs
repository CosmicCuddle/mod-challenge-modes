// Development-only browser/Node model. The generated module manifest is
// the sole source of rule IDs, conflict metadata and allowed combinations.
// Nothing here grants enrollment or represents installed server authority.
const exactKeys = (o, keys) => o !== null && typeof o === "object" &&
  !Array.isArray(o) && Object.keys(o).length === keys.length &&
  keys.every(k => Object.hasOwn(o,k));
const uint32 = n => Number.isInteger(n) && n > 0 && n <= 0xffffffff;
const safeId = s => typeof s === "string" && /^[a-z][a-z0-9-]{0,63}$/.test(s);
// Wire category order is part of NXC1, not a freely reorderable label list.
const PRICE_CATEGORY_IDS = ["riding","mount","class-training","profession-training","vendor","flight","repair"];
const dense = a => Array.isArray(a) && Array.from({length:a.length},(_,i)=>Object.hasOwn(a,i)).every(Boolean);
const DIFFICULTY_REVISION = 2;
const SCORED_RULE_IDS = new Set(["hardcore","semi-hardcore","self-crafted","item-quality","slow-xp","very-slow-xp","quest-xp-only","iron-man","cost-of-living"]);
// Exact reviewed new-selection conflict pairs; native exporter is authoritative.
const CONFLICT_PAIRS=[
  ["hardcore","semi-hardcore"],["slow-xp","very-slow-xp"],
  ["iron-man","hardcore"],["iron-man","semi-hardcore"],
  ["iron-man","self-crafted"],["iron-man","item-quality"]
];
const MAX_RULES = 9;
const MAX_COMBINATIONS = 215;

export function loadManifest(raw) {
  const reject = () => { throw new Error("Invalid development catalogue"); };
  if (!exactKeys(raw,["schemaVersion","status","catalogueVersion","codeFormat","maxCodeLength","difficultyRevision","rules","reviewedSelections","pricing","presets"]) ||
      raw.schemaVersion !== 4 || raw.difficultyRevision !== DIFFICULTY_REVISION || raw.status !== "development-only" ||
      !uint32(raw.catalogueVersion) || raw.codeFormat !== "NXC1" ||
      raw.maxCodeLength !== 192 || !Array.isArray(raw.rules) || raw.rules.length > MAX_RULES || !dense(raw.rules) ||
      !Array.isArray(raw.reviewedSelections) || raw.reviewedSelections.length > MAX_COMBINATIONS || !dense(raw.reviewedSelections)) reject();
  const rules = raw.rules.map(r => {
    if (!exactKeys(r,["id","category","description","handlerVersion","conflicts"]) ||
        !SCORED_RULE_IDS.has(r.id) || !safeId(r.category) || typeof r.description !== "string" ||
        !r.description.length || r.description.length > 512 || r.handlerVersion !== 1 ||
        !Array.isArray(r.conflicts) || r.conflicts.length >= MAX_RULES || !dense(r.conflicts) ||
        new Set(r.conflicts).size !== r.conflicts.length ||
        r.conflicts.some(id => !safeId(id) || id === r.id)) reject();
    return {...r, conflicts:[...r.conflicts]};
  });
  const positions = new Map(rules.map((r,i)=>[r.id,i]));
  if (positions.size !== rules.length) reject();
  for (const r of rules) {
    const expected=CONFLICT_PAIRS.flatMap(pair=>pair.includes(r.id)?pair.filter(id=>id!==r.id&&positions.has(id)):[]);
    if(r.conflicts.length!==expected.length||expected.some(id=>!r.conflicts.includes(id)))reject();
  }

  const reviewed = new Set();
  const normalize = ids => {
    if (!Array.isArray(ids) || !ids.length || ids.length > MAX_RULES || !dense(ids) ||
        new Set(ids).size !== ids.length || ids.some(id=>!positions.has(id))) return null;
    return [...ids].sort((a,b)=>positions.get(a)-positions.get(b));
  };
  for (const ids of raw.reviewedSelections) {
    const sorted = normalize(ids);
    if (!sorted || sorted.join(",") !== ids.join(",") ||
        ids.some(id=>rules[positions.get(id)].conflicts.some(other=>ids.includes(other))) ||
        reviewed.has(ids.join(","))) reject();
    reviewed.add(ids.join(","));
  }
  let pricing = null;
  if (positions.has("cost-of-living")) {
    const p=raw.pricing;
    if (!exactKeys(p,["unit","guildRepairsAllowed","categories"]) || p.unit !== "quarter-multiplier" ||
        p.guildRepairsAllowed !== false || !Array.isArray(p.categories) || p.categories.length !== 7 || !dense(p.categories)) reject();
    pricing = p.categories.map((cat,i)=>{
      if (!exactKeys(cat,["id","allowedQuarters"]) || cat.id !== PRICE_CATEGORY_IDS[i] ||
          !Array.isArray(cat.allowedQuarters) || !cat.allowedQuarters.length || cat.allowedQuarters.length>17 || !dense(cat.allowedQuarters) ||
          cat.allowedQuarters.some((q,i,a)=>!Number.isInteger(q)||q<4||q>20||(i>0&&q<=a[i-1]))) reject();
      return {id:cat.id,allowedQuarters:[...cat.allowedQuarters]};
    });
    if(new Set(pricing.map(c=>c.id)).size!==pricing.length) reject();
  } else if(raw.pricing!==null) reject();

  // Capture independent immutable state; callers cannot edit the validated
  // manifest or mutate a returned preview to expand available choices.
  const version=raw.catalogueVersion;
  function encode(ids, rates=null, catalogueVersion=version) {
    if(catalogueVersion!==version) return null;
    const sorted=normalize(ids);
    if(!sorted || !reviewed.has(sorted.join(","))) return null;
    const cost=sorted.includes("cost-of-living");
    if(cost) {
      if(!Array.isArray(rates)||rates.length!==7||!dense(rates)||
         rates.some((q,i)=>!Number.isInteger(q)||!pricing[i].allowedQuarters.includes(q))) return null;
    } else if(rates!==null) return null;
    const code="NXC1:"+version+":"+sorted.join(",")+":"+(cost?rates.join(","):"-");
    return code.length<=192?code:null;
  }
  function decode(code) {
    if(typeof code!=="string" || code.length>192 || !/^[\x21-\x7e]+$/.test(code)) return null;
    const parts=code.split(":");
    if(parts.length!==4||parts[0]!=="NXC1"||!/^([1-9][0-9]{0,9})$/.test(parts[1])) return null;
    const v=Number(parts[1]);
    if(!uint32(v)) return null;
    const ids=parts[2].split(",");
    let rates=null;
    if(parts[3]!=="-") {
      const items=parts[3].split(",");
      if(items.length!==7||items.some(x=>! /^(0|[1-9][0-9]{0,2})$/.test(x))) return null;
      rates=items.map(Number);
    }
    if(encode(ids,rates,v)!==code) return null;
    return {catalogueVersion:v,ids,rates};
  }
  // Isolated display mirror of native revision 2. The native parity vectors
  // verify exact results; a browser estimate can never authorize enrollment.
  function estimate(ids,rates=null,catalogueVersion=version) {
    if(!encode(ids,rates,catalogueVersion))return null;
    const has=id=>ids.includes(id), iron=has("iron-man");
    const death=has("hardcore")||iron?8:has("semi-hardcore")?5:0;
    const quality=has("item-quality")||iron, crafted=has("self-crafted");
    const equipment=crafted?(quality?5:4):(quality?3:0);
    const rate=has("very-slow-xp")?4:has("slow-xp")?2:0;
    const experience=has("quest-xp-only")?4+rate/2:rate;
    const economy=has("cost-of-living")?1+Math.max(
      Math.ceil(rates.reduce((sum,q)=>sum+q-4,0)/14),
      Math.ceil((Math.max(...rates)-4)/4)):0;
    const other=iron?5:0;
    const axes=[death,equipment,experience,economy,other];
    const strongest=Math.max(...axes);
    const points=strongest+Math.ceil((axes.reduce((a,b)=>a+b,0)-strongest)/3);
    return {points,band:points>=8?"Extreme":points>=5?"Tough":points>=3?"Medium":"Mild",
      burden:{death,equipment,experience,economy,other}};
  }
  const presets=[];
  if(!Array.isArray(raw.presets)||raw.presets.length>64||!dense(raw.presets))reject();
  for(const p of raw.presets){
    if(!exactKeys(p,["id","name","revision","code"])||!safeId(p.id)||
      typeof p.name!=="string"||p.name.length<1||p.name.length>80||
      p.name.trim()!==p.name||!/^[\x20-\x7e]+$/.test(p.name)||
      !uint32(p.revision)||!decode(p.code)||
      presets.some(old=>old.id===p.id||old.name===p.name))reject();
    presets.push({id:p.id,name:p.name,revision:p.revision,code:p.code});
  }
  function describe() {
    return {version,difficultyRevision:DIFFICULTY_REVISION,rules:rules.map(r=>({...r,conflicts:[...r.conflicts]})),
      pricing:pricing?.map(c=>({id:c.id,allowedQuarters:[...c.allowedQuarters]}))??null,
      presets:presets.map(p=>({...p}))};
  }
  return Object.freeze({encode,decode,estimate,describe});
}
