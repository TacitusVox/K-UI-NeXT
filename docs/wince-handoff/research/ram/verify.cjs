const fs=require("fs"),vm=require("vm"),assert=require('assert');
let file='KUI-WinCE-Gameplay-RAM-31DEC2026.html', html=fs.readFileSync(file,'utf8');
const els={extra:{value:'80'},margin:{},snaps:{},samples:{}},doc={getElementById:id=>els[id],createElement:()=>({click(){fs.writeFileSync(this.download,this.href)},remove(){}}),body:{append(){}}};
const c={document:doc,URL:{createObjectURL:a=>a[0],revokeObjectURL(){}},Blob:class{constructor(a){return a}},setTimeout:f=>f()};
vm.runInNewContext(html.split('<script>')[1].split('</script>')[0],c);
for(const [a,b]of [[80,'2,624 KiB'],[128,'2,576 KiB'],[0,'2,704 KiB']]){els.extra.value=a;els.extra.onchange();assert.equal(els.margin.value,b)}
els.snaps.onclick();els.samples.onclick();
