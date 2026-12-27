const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const source = fs.readFileSync('web/ota.js', 'utf8');
async function scenario(role, status=200, result='UPDATE_ACCEPTED_REBOOTING') {
    let submit, sent=false;
    const input={files:[{name:'BFCS_Gateway.ino.bin',size:4096}]},button={},progress={},feedback={};
    const form={addEventListener:(_,fn)=>{submit=fn;}};
    const section={querySelector:selector=>({'form':form,'input':input,'button':button,'progress':progress,'[role="status"]':feedback}[selector])};
    const document={getElementById:()=>({appendChild:()=>{}}),createElement:()=>section};
    class Request {
        open(method,path){assert.equal(method,'POST');assert.equal(path,'/api/firmware');}
        upload={}; headers={};
        setRequestHeader(k,v){this.headers[k]=v;}
        send(file){sent=true;assert.equal(file,input.files[0]);assert.equal(this.headers['X-BFCS'],'1');this.status=status;this.responseText=JSON.stringify({result});this.onload();}
    }
    vm.runInNewContext(source,{document,XMLHttpRequest:Request,fetch:async()=>({json:async()=>({authenticated:true,role})})});
    await submit({preventDefault(){}});
    return {sent,button,feedback};
}
(async()=>{
    let s=await scenario('OPERATOR');assert.equal(s.sent,false);assert.match(s.feedback.textContent,/Administrator/);
    s=await scenario('ADMIN');assert.equal(s.sent,true);assert.equal(s.button.disabled,true);assert.match(s.feedback.textContent,/accepted/);
    s=await scenario('ADMIN',409,'DISCONNECT_ROBOTS');assert.equal(s.button.disabled,false);assert.equal(s.feedback.textContent,'DISCONNECT_ROBOTS');
    console.log('OTA UI: administrator preflight, binary upload, acceptance and server rejection passed');
})().catch(error=>{console.error(error);process.exitCode=1;});
