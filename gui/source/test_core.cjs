const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict'),path=require('node:path');
const src=fs.readFileSync(path.join(__dirname,'../Magnetic_GUI.html'),'utf8').split('<script>')[1].split('</script>')[0];
const startup=src.indexOf("$('shell').style.setProperty");
const context=vm.createContext({console,performance:{now:()=>1000},document:{getElementById:()=>null},window:{addEventListener:()=>{}}});
vm.runInContext(src.slice(0,startup)+`
render=()=>{};syncKnobs=()=>{};syncXY=()=>{};
if(DATA.parameters.length!==116)throw Error('parameter count');
set('e_fb',999);if(s.e_fb!==120)throw Error('upper clamp');
set('e_fb',-999);if(s.e_fb!==0)throw Error('lower clamp');
page='ECHO';setXY(.5,.75);if(s.e_time!==610||s.e_fb!==90)throw Error('XY map');
toggle('e_h2_on');if(s.e_h2_on!==1)throw Error('head toggle');
const saved=snap();set('e_fb',42);restore(saved);if(s.e_fb!==90)throw Error('preset restore');
factory('Wide Doubler');if(s.d_lag!==24||s.e_enabled!==0)throw Error('factory preset');
page='PERFORMANCE';setXY(.5,.5);if(s.t_drive!==12||s.e_fb!==60||s.l_age!==50)throw Error('macro mapping');
scenes.scene1=snap();set('t_drive',24);scenes.scene2=snap();s.m_xy=2;setXY(.25,.5);if(s.t_drive!==15)throw Error('morph');
console.log('PASS: JS data clamp, XY→parameter, head toggle, preset restore, factory preset, macro mapping, scene morph (DOM stub; NOT a browser test).');
`,context);
