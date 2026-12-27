const assert=require('node:assert/strict'),m=require('../web/midi.js');
const u32=n=>[n>>>24,(n>>>16)&255,(n>>>8)&255,n&255];
const chunk=(name,data)=>[...Buffer.from(name),...u32(data.length),...data];
const file=(tracks,format=1)=>Uint8Array.from([...chunk('MThd',[0,format,0,tracks.length,0,96]),...tracks.flatMap(t=>chunk('MTrk',t))]).buffer;
const tempo=[0,255,81,3,7,161,32,96,255,81,3,15,66,64,0,255,47,0];
const melody=[0,144,69,100,96,69,0,96,144,81,100,96,128,81,0,0,255,47,0];
const parsed=m.parse(file([tempo,melody]));assert.equal(parsed.tracks.length,1);
const song=m.convert(parsed.tracks[0]);assert.deepEqual(song.notes,[[440,500],[0,1000],[880,1000]]);assert.equal(song.durationMs,2500);
assert.equal(m.pack([[440,100]]),'01b80064');
const chord=[0,144,60,100,0,72,100,96,128,72,0,96,128,60,0,0,255,47,0];
assert.deepEqual(m.convert(m.parse(file([chord],0)).tracks[0]).notes,[[523,500],[262,500]]);
assert.throws(()=>m.parse(file([[0,60,100]],0)));assert.throws(()=>m.parse(file([melody],2)));
assert.throws(()=>m.parse(new Uint8Array([1,2,3]).buffer));
assert.throws(()=>m.parse(file([[0,153,36,100,96,137,36,0]],0))); // Drums are excluded.
const limited=m.convert({events:[{ms:0,note:69,on:true},{ms:400000,note:69,on:false}]});assert.equal(limited.durationMs,300000);assert.equal(limited.limited,true);
for(const note of m.convert(m.parse(file([[0,144,0,100,96,128,0,0]],0)).tracks[0]).notes)assert.ok(note[0]===0||note[0]>=100&&note[0]<=3000);
if(process.argv[2]){
    const fs=require('node:fs'),b=fs.readFileSync(process.argv[2]),p=m.parse(b);
    for(const track of p.tracks){const c=m.convert(track);assert.ok(c.notes.length<=4096&&c.durationMs<=300000);for(const [hz,ms]of c.notes)assert.ok((hz===0||hz>=100&&hz<=3000)&&ms>=10&&ms<=10000);}
    console.log(`User MIDI: ${p.tracks.length} melodic track/channel choices converted within robot bounds`);
}
console.log('MIDI parser: tempo map, format 0/1, running status, rests, chords, malformed data and limits passed');
