const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
const source=fs.readFileSync('web/app.js','utf8'),fn=source.match(/function joystickMix\(x,y\)\{[\s\S]*?\n\}/);
assert.ok(fn);const context={};vm.runInNewContext(fn[0],context);const mix=context.joystickMix;
assert.equal(mix(0,0).percent,0);assert.equal(mix(.08,.08).left,0);
assert.equal(mix(0,-1).left,160);assert.equal(mix(0,-1).right,160);
assert.equal(mix(0,1).left,-160);assert.equal(mix(0,1).right,-160);
assert.equal(mix(1,0).left,160);assert.equal(mix(1,0).right,-160);
assert.equal(mix(-1,0).left,-160);assert.equal(mix(-1,0).right,160);
assert.equal(mix(1,-1).right,0);assert.equal(mix(1,-1).left,160);
let last=0;for(let distance=0;distance<=1.01;distance+=.02){const d=mix(0,-distance);assert.ok(d.percent>=last&&d.percent<=100);last=d.percent;}
for(let x=-2;x<=2;x+=.1)for(let y=-2;y<=2;y+=.1){const d=mix(x,y);assert.ok(Number.isInteger(d.left)&&Number.isInteger(d.right));assert.ok(Math.abs(d.left)<=160&&Math.abs(d.right)<=160);}
console.log('Joystick: dead zone, monotonic radial speed, forward/reverse, pivots, curved differential drive and clamped wheel effort passed');
