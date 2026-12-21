import {createEditor} from "./admin-draft.mjs";
const el=id=>document.getElementById(id);
const node=(tag,text)=>{const n=document.createElement(tag);if(text!==undefined)n.textContent=text;return n;};
const title=id=>id.split("-").map(s=>s==="xp"?"XP":s[0].toUpperCase()+s.slice(1)).join(" ");
let editor=null,draft=null,view=null,generation=0,importGeneration=0,revision=0;
const ruleInputs=new Map(),optionInputs=[],priceInputs=[];
function clear(){
  editor=null;draft=null;view=null;ruleInputs.clear();optionInputs.length=0;priceInputs.length=0;
  for(const id of ["options","draft-rules","draft-prices","presets","preview"])el(id).replaceChildren();
  el("editor").hidden=true;el("draft-prices").hidden=true;el("draft-json").value="";el("copy-draft").disabled=true;
  for(const id of ["preset-id","preset-name","import-draft"])el(id).value="";
  for(const id of ["preset-message","import-message","copy-message","review-status"])el(id).textContent="";
  ++revision;
}
function mount(){
  for(const [i,c] of (view.pricing??[]).entries()){
    const group=node("details"),summary=node("summary",title(c.id)+" — permitted multipliers");
    group.append(summary);
    const grid=node("div");grid.className="admin-options";group.append(grid);
    const controls=[];
    for(let q=4;q<=20;q++){
      const label=node("label"),input=node("input");
      input.type="checkbox";input.id="option-"+i+"-"+q;
      label.append(input,node("span",(q/4).toFixed(2)+"×"));grid.append(label);
      controls.push(input);
      input.addEventListener("change",()=>{
        draft.pricingOptions[i]=controls.flatMap((b,j)=>b.checked?[j+4]:[]);
        render();
      });
    }
    optionInputs.push(controls);el("options").append(group);
    const label=node("label",title(c.id)),slider=node("input"),output=node("output");
    slider.type="range";slider.min="0";slider.step="1";slider.id="draft-price-"+i;
    label.htmlFor=slider.id;output.id=slider.id+"-value";output.htmlFor=slider.id;
    slider.setAttribute("aria-describedby",output.id);
    const control={slider,output,allowed:[],value:null};
    slider.addEventListener("input",()=>{
      const index=slider.valueAsNumber;
      if(Number.isInteger(index)&&Object.hasOwn(control.allowed,index))
        control.value=control.allowed[index];
      showPrice(control);
    });
    const wrapper=node("div");wrapper.className="price-slider";wrapper.append(label,output,slider);
    priceInputs.push(control);el("draft-prices").append(wrapper);
  }
  if(!view.pricing)el("options").append(node("p","Cost of Living is not available in this base."));
  for(const r of view.rules){
    const label=node("label"),input=node("input");
    input.type="checkbox";input.id="draft-rule-"+r.id;
    label.className="admin-rule";label.append(input,node("span",title(r.id)));
    input.addEventListener("change",()=>{el("draft-prices").hidden=!ruleInputs.get("cost-of-living")?.checked;});
    ruleInputs.set(r.id,input);el("draft-rules").append(label);
  }
  el("editor").hidden=false;render();
}
function showPrice(control){
  const {slider,output,allowed,value}=control;
  const index=allowed.indexOf(value);
  slider.max=String(Math.max(0,allowed.length-1));
  slider.disabled=allowed.length<=1;
  slider.value=String(Math.max(0,index));
  const text=index<0?"No permitted value":(value/4).toFixed(2)+"× (+"+((value-4)*25)+"%)";
  output.textContent=text;slider.setAttribute("aria-valuetext",text);
}
function render(){
  ++revision;el("copy-message").textContent="";
  for(const [i,controls] of optionInputs.entries())
    controls.forEach((b,j)=>b.checked=draft.pricingOptions[i].includes(j+4));
  for(const [i,control] of priceInputs.entries()){
    control.allowed=[...draft.pricingOptions[i]];
    if(!control.allowed.includes(control.value))control.value=control.allowed[0]??null;
    showPrice(control);
  }
  el("presets").replaceChildren();
  for(const p of draft.presets){
    const row=node("div");row.className="rule";
    row.append(node("p",p.name+" (v"+p.revision+") — "+p.ids.map(title).join(", ")));
    const edit=node("button","Edit "+p.name);edit.type="button";
    edit.addEventListener("click",()=>{
      el("preset-id").value=p.id;el("preset-name").value=p.name;
      for(const [id,input] of ruleInputs)input.checked=p.ids.includes(id);
      el("draft-prices").hidden=!p.rates;
      let replaced=false;
      if(p.rates)priceInputs.forEach((control,i)=>{
        const valid=control.allowed.includes(p.rates[i]);
        control.value=valid?p.rates[i]:control.allowed[0]??null;
        replaced ||= !valid;
        showPrice(control);
      });
      el("preset-message").textContent="Editing "+p.name+". "+(replaced?
        "Some saved rates are no longer permitted. Review the proposed replacements before saving.":
        "Save to apply proposed changes.");
    });
    const remove=node("button","Remove "+p.name);remove.type="button";
    remove.addEventListener("click",()=>{draft.presets=draft.presets.filter(x=>x.id!==p.id);render();});
    row.append(edit,remove);el("presets").append(row);
  }
  el("preview").replaceChildren();el("draft-json").value="";el("copy-draft").disabled=true;
  try{
    const review=editor.inspect(draft);
    el("review-status").textContent="Valid local proposal for catalogue "+review.targetVersion+". Independent approval required.";
    for(const p of review.presets)el("preview").append(node("p",p.name+": "+p.code));
    el("draft-json").value=editor.serialize(draft);el("copy-draft").disabled=false;
  }catch(e){el("review-status").textContent="Draft blocked: "+e.message;}
}
el("base").addEventListener("change",async()=>{
  const request=++generation; ++importGeneration;clear();
  const file=el("base").files[0];
  if(!file){el("base-status").textContent="No base loaded.";return;}
  try{
    if(file.size>262144)throw new Error("Oversized base.");
    const candidate=createEditor(JSON.parse(await file.text()));
    if(request!==generation)return;
    editor=candidate;view=editor.describe();draft=editor.fresh();mount();
    el("base-status").textContent="Development base "+view.version+" loaded.";
  }catch(e){if(request===generation){clear();el("base-status").textContent="Base rejected: "+e.message;}}
});
el("save-preset").addEventListener("click",()=>{
  if(!editor)return;
  const ids=[...ruleInputs].filter(([,b])=>b.checked).map(([id])=>id);
  const rates=ids.includes("cost-of-living")?priceInputs.map(control=>control.value):null;
  try{
    draft=editor.proposal(draft,el("preset-id").value,el("preset-name").value,ids,rates);
    render();el("preset-message").textContent="Preset saved in local draft only.";
  }catch(e){el("preset-message").textContent="Preset rejected: "+e.message;}
});
el("reset-draft").addEventListener("click",()=>{
  if(!editor)return;
  ++importGeneration;draft=editor.fresh();
  for(const control of priceInputs)control.value=null;
  el("preset-id").value="";el("preset-name").value="";
  for(const b of ruleInputs.values())b.checked=false;
  el("draft-prices").hidden=true;el("preset-message").textContent="";el("import-message").textContent="";
  el("import-draft").value="";render();
});
el("import-draft").addEventListener("change",async()=>{
  const file=el("import-draft").files[0],request=++importGeneration,baseGeneration=generation,oldRevision=revision;
  if(!file||!editor)return;
  try{
    if(file.size>262144)throw new Error("Oversized draft.");
    const text=await file.text();
    if(request!==importGeneration||baseGeneration!==generation||oldRevision!==revision)return;
    const next=editor.parse(text);
    draft=next;
    for(const control of priceInputs)control.value=null;
    el("preset-id").value="";el("preset-name").value="";
    for(const b of ruleInputs.values())b.checked=false;
    el("draft-prices").hidden=true;el("preset-message").textContent="";
    render();el("import-message").textContent="Draft imported for the exact loaded base.";
  }catch(e){if(request===importGeneration&&baseGeneration===generation&&oldRevision===revision)
    el("import-message").textContent="Draft rejected; existing draft unchanged. "+e.message;}
});
el("copy-draft").addEventListener("click",async()=>{
  const value=el("draft-json").value,rev=revision;
  if(!value||el("copy-draft").disabled)return;
  try{await navigator.clipboard.writeText(value);if(rev===revision)el("copy-message").textContent="Local draft copied.";}
  catch{if(rev===revision){el("draft-json").focus();el("draft-json").select();el("copy-message").textContent="Copy the selected JSON manually.";}}
});
clear();
