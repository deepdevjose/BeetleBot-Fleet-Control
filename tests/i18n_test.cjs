const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
const source=fs.readFileSync('web/i18n.js','utf8');
function boot(saved=new Map(),browser='es',dark=false,failStorage=false){
    const html={attributes:{},setAttribute(k,v){this.attributes[k]=v;}},meta={setAttribute(k,v){this[k]=v;}};
    const translated={textContent:'',getAttribute:()=> 'Estado de la flota'};
    const context={window:{matchMedia:()=>({matches:dark})},navigator:{language:browser},localStorage:{getItem:k=>{if(failStorage)throw Error('Storage blocked');return saved.get(k)||null;},setItem:(k,v)=>{if(failStorage)throw Error('Storage blocked');saved.set(k,v);}},document:{documentElement:html,querySelector:()=>meta,querySelectorAll:selector=>selector==='[data-i18n]'?[translated]:[],addEventListener(){}}};
    vm.runInNewContext(source,context,{filename:'web/i18n.js'});return {api:context.window.BFCS_I18N,html,meta,translated,saved};
}
const prefs=new Map(),a=boot(prefs,'es');assert.equal(a.api.language,'es');assert.equal(a.api.theme,'light');
for(const lang of a.api.locales){
    assert.ok(a.api.setLanguage(lang));
    for(const key of a.api.keys){assert.equal(typeof a.api.t(key),'string');assert.ok(a.api.t(key).length);}
    const greeting=a.api.t('Hola, {user}. Este es tu espacio.',{user:'operator01'});assert.ok(greeting.includes('operator01'));assert.ok(!greeting.includes('{user}'));
}
assert.equal(a.api.language,'zh-CN');assert.equal(a.translated.textContent,'集群概览');assert.equal(a.api.t('UNIDAD {n}',{n:'01'}),'设备 01');
assert.equal(a.api.translate('Fleet overview'),'集群概览');assert.equal(a.api.translate('Estado de la flota'),'集群概览');
assert.equal(a.api.t('FORWARD'),'前进');assert.ok(a.api.setTheme('dark'));assert.equal(a.html.attributes['data-theme'],'dark');assert.equal(a.meta.content,'#111c2c');
const b=boot(prefs,'en');assert.equal(b.api.language,'zh-CN');assert.equal(b.api.theme,'dark');
assert.equal(b.api.setLanguage('fr'),false);assert.equal(b.api.setTheme('invalid'),false);assert.equal(b.api.language,'zh-CN');
const c=boot(new Map(),'zh-TW',true,true);assert.equal(c.api.language,'zh-CN');assert.equal(c.api.theme,'dark');assert.doesNotThrow(()=>{c.api.setLanguage('en');c.api.setTheme('light');});
const html=fs.readFileSync('web/index.html','utf8');
for(const match of html.matchAll(/data-i18n(?:-(?:aria-label|title|placeholder|alt))?="([^"]+)"/g))assert.ok(a.api.has(match[1]),`Missing translation: ${match[1]}`);
assert.deepEqual([...prefs.keys()].sort(),['bfcs.language','bfcs.theme']);
console.log('I18n: 3 languages, static catalog coverage, dynamic placeholders, translated states, local preference persistence, OS defaults and blocked storage passed');
