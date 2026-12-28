// Private offline development review, never imported by the player UI.
// Caller must supply the complete ordered, independently trusted history.
// Digests identify reviewed content; they do not authenticate or approve it.
import {createHash} from "node:crypto";
import {loadManifest} from "./builder/catalogue.mjs";
import {loadManifest as loadHistoricalSchema2} from "./catalogue-schema-02-history.mjs";
import {loadManifest as loadHistoricalSchema3} from "./catalogue-schema-03-history.mjs";

function canonical(value) {
  if (Array.isArray(value)) return "[" + value.map(canonical).join(",") + "]";
  if (value !== null && typeof value === "object")
    return "{" + Object.keys(value).sort().map(k=>JSON.stringify(k)+":"+canonical(value[k])).join(",") + "}";
  return JSON.stringify(value);
}

const equal=(a,b)=>canonical(a)===canonical(b);
const reject=message=>{throw new Error(message);};

// A chain of validated development manifests, not a storage or publication API.
// First entry is the caller's trusted starting point (possibly pre-existing).
export function reviewHistory(history) {
  if (!Array.isArray(history)||history.length===0) reject("Missing catalogue history");
  const retired=new Set(), entries=[];
  let prior=null, previousVersion=null, previousSchema=0;
  for (const raw of history) {
    // Do not normalize or relabel historical records before hashing them.
    // Reject schema regressions; preserve original historical validation.
    const schema=raw?.schemaVersion;
    if((schema!==2&&schema!==3&&schema!==4)||schema<previousSchema)
      reject("Unsupported or regressing historical catalogue schema");
    const model=(schema===2?loadHistoricalSchema2:schema===3?loadHistoricalSchema3:loadManifest)(raw), view=model.describe();
    previousSchema=schema;
    if (previousVersion!==null && view.version!==previousVersion+1)
      reject("Catalogue versions must advance exactly once; no reuse or gaps");
    const current=new Map(view.presets.map(p=>{
      const choice=model.decode(p.code);
      return [p.id,{name:p.name,revision:p.revision,ids:choice.ids,rates:choice.rates}];
    }));
    if (prior) {
      for (const id of prior.keys()) if (!current.has(id)) retired.add(id);
      for (const [id,preset] of current) {
        if (retired.has(id)) reject("Retired preset ID cannot be reused: "+id);
        const old=prior.get(id);
        if (!old) {
          if (preset.revision!==1) reject("New preset must start at revision 1: "+id);
          continue;
        }
        // Catalogue version changes the code, but not necessarily preset meaning.
        const changed=!equal([old.name,old.ids,old.rates],[preset.name,preset.ids,preset.rates]);
        if (preset.revision!==old.revision+(changed?1:0))
          reject("Preset revision does not match semantic change: "+id);
      }
    }
    entries.push({version:view.version,sha256:createHash("sha256").update(canonical(raw),"utf8").digest("hex")});
    prior=current;
    previousVersion=view.version;
  }
  return {status:"development-review-only",entries,retiredPresetIds:[...retired].sort()};
}
