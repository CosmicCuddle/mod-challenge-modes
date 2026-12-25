// Offline operator review. Reads only explicit bounded local inputs;
// prints a proposal to stdout, never writes approval or changes a server.
import {openSync,closeSync,fstatSync,readSync,realpathSync,statSync,existsSync} from "node:fs";
import {resolve,join,relative,isAbsolute} from "node:path";
import {readPrivateCatalogueExport} from "./private-catalogue-export.mjs";
import {prepareFirstPrivateRecord,preparePrivateSuccessorRecord} from "./private-release-record.mjs";

const files=["index.html","builder.css","builder.mjs","catalogue.mjs"];
const fail=m=>{throw new Error(m);};
const contained=(root,p)=>{
  const rel=relative(root,p);
  return rel===""||(!isAbsolute(rel)&&rel!==".."&&!rel.startsWith("../")&&!rel.startsWith("..\\"));
};
function directory(p){
  const actual=realpathSync(resolve(p));
  if(!statSync(actual).isDirectory())fail("Review input must be a directory");
  return actual;
}
function bytes(root,name,limit){
  const p=realpathSync(join(root,name));
  if(!contained(root,p))fail("Review input leaves its assigned directory");
  // Only regular files; bounded read even if size changes during read.
  if(!statSync(p).isFile())fail("Review input must be a regular file");
  const fd=openSync(p,"r");
  try{
    const info=fstatSync(fd);
    if(!info.isFile()||info.size<=0||info.size>limit)fail("Invalid review input size: "+name);
    const buffer=Buffer.alloc(info.size+1);
    let offset=0;
    while(offset<buffer.length){
      const n=readSync(fd,buffer,offset,buffer.length-offset,null);
      if(n===0)break;
      offset+=n;
    }
    if(offset!==info.size)fail("Review input changed while reading: "+name);
    return buffer.subarray(0,offset);
  }finally{closeSync(fd);}
}
const decode=b=>new TextDecoder("utf-8",{fatal:true,ignoreBOM:true}).decode(b);
const json=(root,name,limit=4*1024*1024)=>JSON.parse(decode(bytes(root,name,limit)));
function review(mode,candidatePath,evidencePath){
  if(mode!=="first"&&mode!=="successor")fail("Mode must be first or successor");
  const candidate=directory(candidatePath), evidence=directory(evidencePath);
  // Physical separation reduces accidental self-approval; it is not a
  // cryptographic guarantee that operator evidence is actually independent.
  if(contained(candidate,evidence)||contained(evidence,candidate))
    fail("Candidate and protected evidence directories must be separate");
  if(mode==="first"&&(existsSync(join(evidence,"records.json"))||
     existsSync(join(evidence,"protected-head.json"))))
    fail("Existing native history: first-record mode refused");
  const log=readPrivateCatalogueExport(decode(bytes(candidate,"catalogue-export.log",16*1024*1024)));
  const manifest=bytes(candidate,"manifest.json",262144);
  const assets=Object.fromEntries(files.map(n=>[n,bytes(candidate,n,1048576)]));
  const history=json(evidence,"website-history.json",16*1024*1024);
  const trustedHistory=json(evidence,"website-checkpoint.json");
  const expectedWebsite=json(evidence,"expected-website.json",65536);
  const expectedNative=json(evidence,"expected-native.json",4096);
  if(!expectedNative||log.version!==expectedNative.version||log.sha256!==expectedNative.sha256)
    fail("Export does not match independent native checkpoint");
  const args=[history,manifest,assets,trustedHistory,expectedWebsite,log.bytes,expectedNative];
  const proposal=mode==="first"?prepareFirstPrivateRecord(...args):
    preparePrivateSuccessorRecord(json(evidence,"records.json"),
      json(evidence,"protected-head.json",4096),...args);
  return {...proposal,reviewOnly:true};
}
try{
  if(process.argv.length!==5)
    fail("Usage: node private-release-review-cli.mjs first|successor CANDIDATE_DIR PROTECTED_EVIDENCE_DIR");
  const result=review(...process.argv.slice(2));
  process.stdout.write(JSON.stringify(result,null,2)+"\n");
}catch(error){
  // No log data, JSON contents or credentials echoed on failure.
  const message=error instanceof SyntaxError?"Invalid review JSON":error?.code?
    "Unable to read required review input":error?.message||"Review failed";
  process.stderr.write("Private review refused: "+message+"\n");
  process.exitCode=1;
}
