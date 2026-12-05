const fs=require('fs'),assert=require('assert/strict');
const dir=process.argv[2];const m=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync(dir+'/preview.wasm')),{env:{sin:Math.sin,pow:Math.pow}}).exports;
let n=0;
for(let t=0;t<5;t++)for(let p=0;p<10;p++){m.preview_fixture(t,p);for(const [name,w,fn] of [['top',400,m.preview_top],['bottom',320,m.preview_bottom]]){const a=Buffer.from(new Uint8Array(m.memory.buffer,fn(),w*240*3));const b=fs.readFileSync(dir+'/host-'+t+'-'+p+'-'+name+'.rgb');assert(a.equals(b),'framebuffer '+t+'/'+p+'/'+name);n++;if(t===2)for(let i=0;i<a.length;i+=3)assert(a[i]===a[i+1]&&a[i]===a[i+2]);}}
m.preview_init();m.preview_play();let ptr=m.preview_pcm(4096);assert(new Int16Array(m.memory.buffer,ptr,8192).some(x=>x!==0));m.preview_stop();
m.preview_part(4);m.preview_tap(130,225);assert.equal(m.preview_page(),5);m.preview_tap(125,54);m.preview_begin(35,195);m.preview_move(89,195);m.preview_end(89,195);assert.equal(m.preview_note_count(4),1);m.preview_tap(48,12);assert.equal(m.preview_note_count(4),0);m.preview_tap(78,12);assert.equal(m.preview_note_count(4),1);
console.log('PASS '+n+' raw host/WASM framebuffers byte-for-byte, monochrome, native PCM, gesture and undo/redo');
