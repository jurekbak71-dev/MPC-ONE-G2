import sys,pathlib as pl,json,struct,subprocess,base64
sys.path.insert(0,'sdk/tools')
import presets as p
target=pl.Path(sys.argv[1]) if len(sys.argv)>1 else pl.Path('.')
lib=sys.argv[2] if len(sys.argv)>2 else './drum.so'
(target/'Presets').mkdir(exist_ok=True)
d=json.loads(subprocess.check_output(['./host',lib,'describe']));d['_library']=lib
p.host_sim_path=lambda:'./host'
m=json.load(open(target/'plugin.json' if len(sys.argv)>1 else 'plugin/plugin.json'));uid=p.plugin_uid(m)
lines=pl.Path('factory/list').read_text().splitlines()
assert len(lines)==30
for line in lines:
 index,bpm,steps,title=line.split(' ',3)
 i=int(index)
 code='ABC'[i//10]+f'{i%10+1:02}'
 raw=pl.Path(f'factory/{code}.jdb.chunk').read_bytes()
 n=code+' '+title+' '+bpm
 folder=['A Analog','B Acoustic','C Industrial Noise'][i//10]
 name=target/'Presets'/(p.file_stem(i+201,'Drumlog',folder,n,3)+'.xpl')
 name.write_text(p.xpl_text(m,uid,p.fingerprint(m,d),n,p.fxb_wrap(raw,uid,1100,1)))
 v=p.fxb_unwrap(p.read_xpl(str(name))['state'])[3];assert raw==v
 vals=subprocess.check_output(['./host',lib,'state'],input=b'READ '+base64.b64encode(v)+b'\n').decode().split()
 assert len(vals)==703 and float(vals[671])==1 and float(vals[697])==i//10 and float(vals[698])==i%10
 assert float(vals[702])==int(bpm)
rep=p.Report();p.check_folder(str(target),m,rep,d);assert not rep.errors
