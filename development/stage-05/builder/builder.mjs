import {loadManifest} from "./catalogue.mjs";

const el=id=>document.getElementById(id);
const title=id=>id.split("-").map(x=>x==="xp"?"XP":x[0].toUpperCase()+x.slice(1)).join(" ");
let model=null, view=null, selected=new Set(), rates=[], generation=0, revision=0;
const ruleControls=new Map(), priceControls=[];
const node=(tag,text)=>{const n=document.createElement(tag);if(text!==undefined)n.textContent=text;return n;};
function clearMessages(){el("copy-status").textContent="";el("import-status").textContent="";}
function clearCatalogue(){
  model=null;view=null;selected=new Set();rates=[];ruleControls.clear();priceControls.length=0;
  el("rules").replaceChildren();el("price-controls").replaceChildren();
  el("category").replaceChildren(new Option("All categories",""));
  el("preset").replaceChildren(new Option("Custom selection",""));
  el("preset").disabled=true;el("apply-preset").disabled=true;
  el("preset-status").textContent="No preset selected.";
  el("difficulty").value="";el("difficulty").disabled=true;el("filter-status").textContent="";
  el("category").disabled=true;el("reset").disabled=true;el("import").disabled=true;
  el("import-code").disabled=true;el("import-code").value="";clearMessages();render();
}
function filter(){
  const band=el("difficulty").value,category=el("category").value;
  let visible=0;
  for(const {wrapper,rule,difficulty} of ruleControls.values()){
    const estimate=model.estimate([rule.id],rule.id==="cost-of-living"?rates:null);
    difficulty.textContent=estimate?"Individual estimate: "+estimate.band+" ("+estimate.points+" points)":"Individual estimate unavailable";
    wrapper.hidden=(!!category&&rule.category!==category)||
      (!!band&&estimate?.band!==band&&!selected.has(rule.id));
    if(!wrapper.hidden)visible++;
  }
  const picker=el("preset"),current=picker.value;
  for(const option of picker.options){
    if(!option.value)continue;
    const preset=view.presets.find(p=>p.id===option.value),choice=model.decode(preset.code);
    const estimate=model.estimate(choice.ids,choice.rates);
    option.hidden=!!band&&estimate?.band!==band&&option.value!==current;
    option.disabled=option.hidden;
  }
  el("filter-status").textContent=band||category?visible+" challenge(s) shown. Selection unchanged.":"";
}
function reset(){
  if(!view)return;
  selected.clear();rates=view.pricing?.map(c=>c.allowedQuarters[0])??[];
  el("preset").value="";el("preset-status").textContent="No preset selected.";el("apply-preset").disabled=true;
  el("category").value="";el("difficulty").value="";el("import-code").value="";filter();clearMessages();render();
}
function mount(){
  for(const p of view.presets){
    const choice=model.decode(p.code),estimate=model.estimate(choice.ids,choice.rates);
    el("preset").add(new Option(p.name+" (v"+p.revision+", "+estimate.band+")",p.id));
  }
  el("preset").disabled=!view.presets.length;
  const categories=[...new Set(view.rules.map(r=>r.category))];
  for(const c of categories)el("category").add(new Option(title(c),c));
  el("category").disabled=!categories.length;el("difficulty").disabled=!view.rules.length;
  el("reset").disabled=false;el("import").disabled=false;el("import-code").disabled=false;
  for(const rule of view.rules){
    const wrapper=node("div");wrapper.className="rule";
    const label=node("label"), box=node("input");box.type="checkbox";box.id="rule-"+rule.id;
    const description=node("p",rule.description);description.id="desc-"+rule.id;
    box.setAttribute("aria-describedby",description.id);
    label.append(box,node("span",title(rule.id)));
    const difficulty=node("p");difficulty.className="muted";
    difficulty.id="difficulty-"+rule.id;wrapper.append(label,description,difficulty);
    if(rule.conflicts.length){
      const conflict=node("p","Incompatible with: "+rule.conflicts.map(title).join(", "));
      conflict.className="muted";conflict.id="conflict-"+rule.id;
      box.setAttribute("aria-describedby",description.id+" "+conflict.id);wrapper.append(conflict);
    }
    box.addEventListener("change",()=>{
      if(box.checked)selected.add(rule.id);else selected.delete(rule.id);
      clearMessages();render();
    });
    ruleControls.set(rule.id,{wrapper,rule,box,difficulty});el("rules").append(wrapper);
  }
  if(!view.rules.length)el("rules").append(node("p","No selectable rules in this catalogue."));
  for(const [i,c] of (view.pricing??[]).entries()){
    // Range positions are indexes into the exact allowlist, not multipliers.
    // Sparse options therefore cannot accidentally expose intermediate rates.
    const id="price-"+c.id,label=node("label",title(c.id)),slider=node("input"),output=node("output");
    label.htmlFor=id;slider.id=id;slider.type="range";slider.min="0";
    slider.max=String(c.allowedQuarters.length-1);slider.step="1";
    slider.disabled=c.allowedQuarters.length===1;
    output.id=id+"-value";output.htmlFor=id;
    slider.setAttribute("aria-describedby",output.id);
    slider.addEventListener("input",()=>{
      const index=slider.valueAsNumber;
      if(Number.isInteger(index)&&Object.hasOwn(c.allowedQuarters,index))rates[i]=c.allowedQuarters[index];
      clearMessages();render();
    });
    const wrapper=node("div");wrapper.className="price-slider";
    wrapper.append(label,output,slider);
    priceControls.push({slider,output,allowed:c.allowedQuarters});el("price-controls").append(wrapper);
  }
  reset();
}
function render(){
  ++revision;
  const cost=selected.has("cost-of-living");
  for(const [id,{box}] of ruleControls)box.checked=selected.has(id);
  priceControls.forEach(({slider,output,allowed},i)=>{
    const index=allowed.indexOf(rates[i]);
    if(index<0)return; // Existing catalogue validation remains authoritative.
    slider.value=String(index);
    const value=(rates[i]/4).toFixed(2)+"× (+"+((rates[i]-4)*25)+"%)";
    output.textContent=value;
    slider.setAttribute("aria-valuetext",value+(allowed.length===1?" — fixed allowed value":""));
  });
  el("prices").hidden=!cost||!view?.pricing;
  el("summary").replaceChildren();
  for(const rule of view?.rules??[])if(selected.has(rule.id))el("summary").append(node("li",title(rule.id)+": "+rule.description));
  const code=model?.encode([...selected],cost?rates:null)??null;
  const estimate=model?.estimate([...selected],cost?rates:null)??null;
  el("difficulty-summary").textContent=estimate?"Estimated difficulty: "+estimate.band+" ("+estimate.points+" points). Revision 2.":"Difficulty: not available.";
  if(view)filter();
  const conflicts=[];
  for(const r of view?.rules??[])if(selected.has(r.id))
    for(const other of r.conflicts)if(selected.has(other)&&r.id<other)conflicts.push(title(r.id)+" and "+title(other));
  el("selection-status").textContent=!view?"Load a development catalogue to start.":
    !view.rules.length?"No selectable rules in this catalogue.":
    !selected.size?"Choose at least one challenge.":
    conflicts.length?"Conflicting rules: "+conflicts.join("; ")+". Remove one to continue.":
    !code?"This exact combination or pricing selection has not been reviewed for this catalogue.":
    "Valid development selection — not permission to enroll.";
  el("code").value=code??"";el("copy").disabled=!code;
  const p=view?.presets.find(p=>p.id===el("preset").value);
  el("apply-preset").disabled=!p;
  el("preset-status").textContent=p?(p.code===code?"Exact development preset: "+p.name:
    "Preset available: "+p.name+". Load to replace your selection."):"No preset selected.";
  el("price-preview").hidden=!cost||!view?.pricing;
  el("price-preview").textContent=cost&&view?.pricing?
    "Illustrative 10 gold discounted cost: "+view.pricing.map((c,i)=>title(c.id)+" "+(rates[i]*2.5).toFixed(2)+"g").join(" · "):"";
}
el("manifest-file").addEventListener("change",async()=>{
  const request=++generation,file=el("manifest-file").files[0];
  clearCatalogue();
  if(!file){el("load-status").textContent="No catalogue loaded.";return;}
  el("load-status").textContent="Reading local catalogue…";
  try{
    if(file.size>262144)throw new Error("Oversized catalogue");
    const candidate=loadManifest(JSON.parse(await file.text()));
    if(request!==generation)return;
    model=candidate;view=model.describe();mount();
    el("load-status").textContent="Development catalogue "+view.version+" loaded. No server connection.";
  }catch{
    if(request!==generation)return;
    clearCatalogue();el("load-status").textContent="Catalogue rejected. Choose a valid development JSON file.";
  }
});
el("category").addEventListener("change",filter);
el("difficulty").addEventListener("change",filter);
el("preset").addEventListener("change",render);
el("apply-preset").addEventListener("click",()=>{
  const p=view?.presets.find(p=>p.id===el("preset").value);
  const result=p&&model?.decode(p.code);
  if(!result)return;
  selected=new Set(result.ids);
  rates=result.rates??(view.pricing?.map(c=>c.allowedQuarters[0])??[]);
  el("category").value="";el("difficulty").value="";filter();clearMessages();render();
});
el("reset").addEventListener("click",reset);
el("import").addEventListener("click",()=>{
  const result=model?.decode(el("import-code").value);
  if(!result){el("import-status").textContent="Code rejected. Your existing selection is unchanged.";return;}
  selected=new Set(result.ids);rates=result.rates??(view.pricing?.map(c=>c.allowedQuarters[0])??[]);
  el("category").value="";el("difficulty").value="";filter();clearMessages();render();
  el("import-status").textContent="Development code reviewed. No character changes made.";
});
el("copy").addEventListener("click",async()=>{
  const value=el("code").value,current=revision;
  if(!value||el("copy").disabled)return;
  try{
    if(!navigator.clipboard?.writeText)throw new Error("Clipboard unavailable");
    await navigator.clipboard.writeText(value);
    if(current===revision)el("copy-status").textContent="Development code copied.";
  }catch{
    if(current!==revision)return;
    el("code").focus();el("code").select();
    el("copy-status").textContent="Clipboard unavailable. The code is selected; use your device's Copy command.";
  }
});
clearCatalogue();
