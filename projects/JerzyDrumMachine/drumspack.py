import sys,pathlib as pl,json,struct,subprocess,base64
sys.path.insert(0,'sdk/tools')
import presets as p
target=pl.Path(sys.argv[1]) if len(sys.argv)>1 else pl.Path('.')
lib=sys.argv[2] if len(sys.argv)>2 else './drum.so'
(target/'Presets').mkdir(exist_ok=True)
d=json.loads(subprocess.check_output(['./host',lib,'describe']));d['_library']=lib
p.host_sim_path=lambda:'./host'
m=json.load(open(target/'plugin.json' if len(sys.argv)>1 else 'plugin/plugin.json'));uid=p.plugin_uid(m)
for i,n in enumerate(['Backbeat 108','Double Kick 148','Half Time 86','Seven 120']):
 raw=pl.Path('drums/beat%d'%i).read_bytes()
 name=target/'Presets'/(p.file_stem(i+101,'Drumlog','Acoustic',n,3)+'.xpl')
 name.write_text(p.xpl_text(m,uid,p.fingerprint(m,d),n,p.fxb_wrap(raw,uid,1001,1)))
 v=p.fxb_unwrap(p.read_xpl(str(name))['state'])[3];assert raw==v
 vals=subprocess.check_output(['./host',lib,'state'],input=b'READ '+base64.b64encode(v)+b'\n').decode().split()
 assert len(vals)==697 and float(vals[696])==1 and float(vals[671])==0 and float(vals[292])==i+1
 pl.Path('drums/song%d'%i).write_bytes(v)
rep=p.Report();p.check_folder(str(target),m,rep,d);assert not rep.errors
