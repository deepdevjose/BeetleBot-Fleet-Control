'use strict';
// Standard MIDI File 0/1, PPQN timing. Parsed locally; the original file stays on the phone.
(()=>{
const fail=()=>{throw Error('MIDI no válido o no compatible. Usa formato 0/1 con tiempo PPQN.');};
function parse(buffer){
    const bytes=new Uint8Array(buffer);if(bytes.length>1048576||bytes.length<14)fail();
    const view=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);
    let pos=0,events=0;const groups=new Map(),tempos=[{tick:0,tempo:500000,order:-1}];
    const text=(start,n)=>String.fromCharCode(...bytes.subarray(start,start+n));
    const u32=()=>{if(pos+4>bytes.length)fail();const n=view.getUint32(pos);pos+=4;return n;};
    if(text(0,4)!=='MThd')fail();pos=4;const header=u32();if(header<6||8+header>bytes.length)fail();
    const format=view.getUint16(8),tracks=view.getUint16(10),division=view.getUint16(12);
    if(format>1||!tracks||tracks>128||(format===0&&tracks!==1)||!division||(division&0x8000))fail();pos=8+header;
    for(let track=0;track<tracks;track++){
        if(text(pos,4)!=='MTrk')fail();pos+=4;const length=u32(),end=pos+length;if(end>bytes.length)fail();
        let tick=0,running=0,name='';const trackGroups=[];
        const read=()=>{if(pos>=end)fail();return bytes[pos++];};
        const vlq=()=>{let n=0;for(let i=0;i<4;i++){const b=read();n=n*128+(b&127);if(!(b&128))return n;}fail();};
        while(pos<end){
            if(++events>250000)fail();tick+=vlq();if(tick>0x7fffffff)fail();
            let status=read();if(status<128){if(!running)fail();pos--;status=running;}
            if(status===255){
                const type=read(),size=vlq();if(pos+size>end)fail();
                if(type===81&&size===3){const tempo=bytes[pos]*65536+bytes[pos+1]*256+bytes[pos+2];if(!tempo)fail();tempos.push({tick,tempo,order:events});}
                if(type===3)name=text(pos,Math.min(size,80)).replace(/[\x00-\x1f]/g,'');
                pos+=size;if(type===47)break;continue;
            }
            if(status===240||status===247){running=0;const size=vlq();if(pos+size>end)fail();pos+=size;continue;}
            if(status<128||status>=240)fail();running=status;
            const kind=status>>4,channel=status&15,a=read(),b=kind===12||kind===13?0:read();if(a>127||b>127)fail();
            if((kind===8||kind===9)&&channel!==9){
                const key=track+':'+channel;
                if(!groups.has(key)){const group={key,track:track+1,channel:channel+1,name:'',events:[],notes:0};groups.set(key,group);trackGroups.push(group);}
                const group=groups.get(key),on=kind===9&&b>0;group.events.push({tick,note:a,on,order:events});if(on)group.notes++;
            }
        }
        for(const group of trackGroups)group.name=name;pos=end;
    }
    tempos.sort((a,b)=>a.tick-b.tick||a.order-b.order);let tick=0,ms=0,tempo=500000;
    const map=[];for(const t of tempos){ms+=(t.tick-tick)*tempo/division/1000;tick=t.tick;tempo=t.tempo;map.push({tick,ms,tempo});}
    function time(at){let lo=0,hi=map.length;while(lo+1<hi){const mid=(lo+hi)>>1;if(map[mid].tick<=at)lo=mid;else hi=mid;}const t=map[lo];return t.ms+(at-t.tick)*t.tempo/division/1000;}
    const result=[...groups.values()].filter(g=>g.notes);if(!result.length)throw Error('El MIDI no contiene notas melódicas.');
    for(const group of result){for(const e of group.events)e.ms=time(e.tick);delete group.trackGroups;}
    return {format,tracks:result};
}
function convert(group){
    const active=new Map(),raw=[];let previous=0,hz=0;
    // Highest active note reduces chords to one buzzer voice.
    for(const event of group.events){
        const end=Math.min(300000,Math.round(event.ms/10)*10);
        if(end>previous)raw.push([hz,end-previous]);previous=end;if(event.ms>=300000)break;
        const n=active.get(event.note)||0;if(event.on)active.set(event.note,n+1);else if(n>1)active.set(event.note,n-1);else active.delete(event.note);
        let note=active.size?Math.max(...active.keys()):null;
        if(note!==null){while(note<44)note+=12;while(note>101)note-=12;hz=Math.round(440*2**((note-69)/12));}else hz=0;
    }
    const notes=[];let limited=group.events.some(e=>e.ms>300000);
    for(const [freq,duration] of raw){let left=duration;while(left>0){const last=notes[notes.length-1];if(last&&last[0]===freq&&last[1]<10000){const n=Math.min(10000-last[1],left);last[1]+=n;left-=n;}else{if(notes.length===4096){limited=true;left=0;break;}const n=Math.min(10000,left);notes.push([freq,n]);left-=n;}}if(limited&&notes.length===4096)break;}
    if(!notes.length)throw Error('El MIDI no contiene notas melódicas.');
    return {notes,durationMs:notes.reduce((sum,n)=>sum+n[1],0),limited};
}
function pack(notes){return notes.map(([hz,ms])=>hz.toString(16).padStart(4,'0')+ms.toString(16).padStart(4,'0')).join('');}
const api={parse,convert,pack};if(typeof module!=='undefined')module.exports=api;if(typeof window!=='undefined')window.BFCS_MIDI=api;
})();
