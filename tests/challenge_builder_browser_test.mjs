import assert from "node:assert/strict";
import {chromium} from "playwright";
import {readFile} from "node:fs/promises";

const [url,synthetic,restricted,empty]=process.argv.slice(2);
const browser=await chromium.launch({headless:true,executablePath:process.env.BUILDER_CHROME});
try{
  const context=await browser.newContext({viewport:{width:1280,height:900},permissions:["clipboard-read","clipboard-write"]});
  const page=await context.newPage();
  const errors=[],external=[];
  page.on("pageerror",e=>errors.push(e.message));
  page.on("request",req=>{if(!req.url().startsWith(url))external.push(req.url());});
  await page.goto(url+"index.html");
  const code=page.locator("#code"),copy=page.getByRole("button",{name:"Copy selection code"});
  const load=async path=>{
    await page.locator("#manifest-file").setInputFiles(path);
    await page.waitForFunction(()=>document.getElementById("load-status").textContent.includes("loaded. No server connection."));
  };
  const choose=id=>page.locator("#rule-"+id).check();
  const expectCode=async expected=>assert.equal(await code.inputValue(),expected);
  assert.equal(await copy.isDisabled(),true);
  await load(synthetic);
  assert.equal(await page.locator("#rules input").count(),9);
  assert.equal(await page.locator("#difficulty").isDisabled(),true);
  await choose("hardcore");
  await expectCode("NXC1:42:hardcore:-");
  await copy.click();
  await page.waitForFunction(()=>document.getElementById("copy-status").textContent==="Development code copied.");
  assert.equal(await page.evaluate(()=>navigator.clipboard.readText()),"NXC1:42:hardcore:-");

  await choose("semi-hardcore");
  await expectCode("");
  assert.match(await page.locator("#selection-status").innerText(),/Conflicting rules/);
  assert.equal(await copy.isDisabled(),true);
  await page.locator("#rule-semi-hardcore").uncheck();
  await choose("slow-xp");
  assert.match(await page.locator("#selection-status").innerText(),/not been reviewed/);
  await expectCode("");
  await page.getByRole("button",{name:"Reset selection"}).click();
  await choose("cost-of-living");
  assert.equal(await page.locator("#price-controls select").count(),7);
  await expectCode("NXC1:42:cost-of-living:4,4,4,4,4,4,4");
  await page.locator("#price-riding").selectOption("10");
  await expectCode("NXC1:42:cost-of-living:10,4,4,4,4,4,4");
  assert.match(await page.locator("#price-preview").innerText(),/Riding 25.00g/);
  await page.locator("#rule-cost-of-living").uncheck();
  assert.equal(await page.locator("#prices").isHidden(),true);
  await choose("cost-of-living");
  assert.equal(await page.locator("#price-riding").inputValue(),"10");

  await page.locator("#category").selectOption("death");
  assert.equal(await page.locator("#rules .rule:visible").count(),2);
  await expectCode("NXC1:42:cost-of-living:10,4,4,4,4,4,4");
  await page.locator("#import-code").fill("NXC1:41:hardcore:-");
  await page.getByRole("button",{name:"Review pasted code"}).click();
  assert.match(await page.locator("#import-status").innerText(),/unchanged/);
  await expectCode("NXC1:42:cost-of-living:10,4,4,4,4,4,4");
  await page.locator("#import-code").fill("NXC1:42:hardcore:-");
  await page.getByRole("button",{name:"Review pasted code"}).click();
  await expectCode("NXC1:42:hardcore:-");
  assert.equal(await page.locator("#rule-hardcore").isChecked(),true);
  assert.equal(await page.locator("#prices").isHidden(),true);

  // Keyboard interaction on labelled control and responsive layout.
  await page.setViewportSize({width:375,height:812});
  await page.locator("#rule-hardcore").focus();
  await page.keyboard.press("Space");
  await expectCode("");
  assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth<=window.innerWidth),true);
  await choose("hardcore");
  assert.equal(await page.locator("#summary li").count(),1);
  await load(restricted);
  assert.equal(await page.locator("#rules input").count(),1);
  await expectCode("");
  await choose("hardcore");
  await expectCode("NXC1:42:hardcore:-");
  await load(empty);
  assert.match(await page.locator("#selection-status").innerText(),/No selectable rules/);
  assert.equal(await copy.isDisabled(),true);
  assert.equal(await page.locator("#rules input").count(),0);
  await page.locator("#manifest-file").setInputFiles({name:"bad.json",mimeType:"application/json",buffer:Buffer.from('{"status":"published"}')});
  await page.waitForFunction(()=>document.getElementById("load-status").textContent.includes("Catalogue rejected"));
  assert.equal(await copy.isDisabled(),true);
  await expectCode("");
  // Reject oversize before parsing. No old catalogue survives a failed load.
  await load(synthetic);await choose("hardcore");
  await page.locator("#manifest-file").setInputFiles({name:"large.json",mimeType:"application/json",buffer:Buffer.alloc(262145,32)});
  await page.waitForFunction(()=>document.getElementById("load-status").textContent.includes("Catalogue rejected"));
  await expectCode("");
  assert.equal(await page.locator("#rules input").count(),0);
  assert.deepEqual(errors,[]);
  assert.deepEqual(external,[]);
  console.log("PASS: desktop/mobile Chromium, clipboard, keyboard, conflict/price/filter/reset/import, restricted/empty/invalid catalogue, no external requests");
  await context.close();
}finally{await browser.close();}
