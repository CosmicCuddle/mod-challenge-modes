// Offline extraction of exactly one private startup export. No writes or
// automatic checkpoint creation. A digest in a log is NOT a trusted head.
import {createHash} from "node:crypto";
const prefix="NXC-PRIVATE-EXPORT-1 ";
const fail=m=>{throw new Error(m);};
const limit=128*1024,chunk=256;
export function readPrivateCatalogueExport(log){
  if(typeof log!=="string"||log.length>16*1024*1024)fail("Invalid export log");
  const records=log.split(/\r?\n/).filter(l=>l.includes(prefix)).map(l=>l.slice(l.indexOf(prefix)));
  if(records.length<3||records.length>limit/chunk+2)fail("Missing or multiple export records");
  const start=/^NXC-PRIVATE-EXPORT-1 BEGIN ([1-9][0-9]{0,9}) ([0-9a-f]{64}) ([1-9][0-9]{0,5}) ([1-9][0-9]{0,2})$/.exec(records[0]);
  if(!start)fail("Invalid export header");
  const version=Number(start[1]),digest=start[2],length=Number(start[3]),count=Number(start[4]);
  if(version>0xffffffff||/^0+$/.test(digest)||length>limit||count!==Math.ceil(length/chunk)||
     records.length!==count+2)fail("Invalid export bounds");
  const identity=start[1]+" "+digest;
  const pieces=[];
  for(let i=0;i<count;i++){
    const expected=prefix+"DATA "+identity+" "+i+" ";
    const line=records[i+1];
    if(!line.startsWith(expected))fail("Export chunk identity or order mismatch");
    const hex=line.slice(expected.length);
    if(hex.length!==2*Math.min(chunk,length-i*chunk)||!/^[0-9a-f]+$/.test(hex))
      fail("Malformed export chunk");
    pieces.push(Buffer.from(hex,"hex"));
  }
  if(records.at(-1)!==prefix+"END "+identity)fail("Missing export completion");
  const bytes=Buffer.concat(pieces);
  if(createHash("sha256").update(bytes).digest("hex")!==digest)fail("Export digest mismatch");
  const tag=Buffer.from("NXC-PRIVATE-IMAGE-1","ascii");
  if(bytes.length<tag.length+4||!bytes.subarray(0,tag.length).equals(tag)||
     bytes.readUInt32LE(tag.length)!==version)fail("Export native version mismatch");
  return {status:"private-export-read-only",version,sha256:digest,bytes};
}
