using System;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Text;
using JerzyTransfer;

public class Tests {
 static void Assert(bool c,string name){if(!c)throw new Exception("FAIL: "+name);}
 static void Reject(Action a,string name){try{a();}catch(IOException){return;}throw new Exception("Expected rejection: "+name);}
 static Entry Find(Remote r,string p,string n){return r.List(p).Single(e=>e.Name==n);}
 public static void Main(string[] args){
   Assert(Paths.Q("A'B")=="'A'\"'\"'B'","shell quote");
   Assert(Paths.Ip("192.168.100.32")=="192.168.100.32","LAN IP");
   Reject(()=>Paths.Ip("8.8.8.8"),"public IP");Reject(()=>Paths.Remote("/media/../etc"),"traversal");Reject(()=>Paths.LocalName("CON.txt"),"Windows reserved name");
   var parsed=Remote.ParseList(Encoding.UTF8.GetBytes("JERZY_LIST\0D\0USB dysk\0F\0Łódź.wav\0L\0link\0"));
   Assert(parsed.Count==3&&parsed.Any(x=>x.Name=="Łódź.wav")&&parsed.Any(x=>x.Link),"list Unicode and link");
   Reject(()=>Remote.ParseList(Encoding.UTF8.GetBytes("invalid")),"malformed response");
   Console.WriteLine("PASS input validation, byte-safe directory parsing");
   if(args.Length==0)return;
   string root=args[0],local=args[1],user=args[2],known=args[3],key=args[4],port=args[5];
   var r=new Remote("ssh","tar",user+"@127.0.0.1",int.Parse(port),known,key,new[]{root});
   Assert(r.Connect().Length>0,"real SSH");Assert(r.List(root).Count==0,"empty folder");
   const string name="Moja muzyka 'ą'.wav";var bytes=new byte[1048579];new Random(321).NextBytes(bytes);string file=Path.Combine(local,name);File.WriteAllBytes(file,bytes);
   r.Upload(root,file);Assert(File.ReadAllBytes(Path.Combine(root,name)).SequenceEqual(bytes),"binary upload");
   Reject(()=>r.Upload(root,file),"no overwrite");
   string folder=Path.Combine(local,"Folder z próbkami");Directory.CreateDirectory(folder);File.WriteAllBytes(Path.Combine(folder,"sample.wav"),bytes);Directory.CreateDirectory(Path.Combine(folder,"empty"));
   r.Upload(root,folder);Assert(r.List(Paths.Child(root,"Folder z próbkami")).Count==2,"folder upload, empty dir");
   r.MakeFolder(root,"New folder");r.Rename(root,Find(r,root,"New folder"),"Renamed");Assert(Find(r,root,"Renamed").Directory,"rename");
   var outDir=Path.Combine(local,"download");Directory.CreateDirectory(outDir);r.Download(root,Find(r,root,name),outDir);Assert(File.ReadAllBytes(Path.Combine(outDir,name)).SequenceEqual(bytes),"download bytes");
   r.Download(root,Find(r,root,"Folder z próbkami"),outDir);Assert(File.ReadAllBytes(Path.Combine(outDir,"Folder z próbkami","sample.wav")).SequenceEqual(bytes),"download folder");
   Reject(()=>r.Download(root,Find(r,root,name),outDir),"local no overwrite");
   string zip=Path.Combine(local,"test.zip");using(var z=ZipFile.Open(zip,ZipArchiveMode.Create)){var e=z.CreateEntry("VST2 Plugins/Test Plugin/plugin.json");using(var w=new StreamWriter(e.Open()))w.Write("{}");var b=z.CreateEntry("VST2 Plugins/Test Plugin/VST/sample.so");using(var f=b.Open())f.Write(bytes,0,bytes.Length);}
   r.InstallZip(root,zip);Assert(File.ReadAllBytes(Path.Combine(root,"VST2 Plugins","Test Plugin","VST","sample.so")).SequenceEqual(bytes),"ZIP upload");
   Reject(()=>r.InstallZip(root,zip),"plugin conflict");
   r.Delete(root,Find(r,root,"Renamed"));Assert(!Directory.Exists(Path.Combine(root,"Renamed")),"confirmed delete primitive");
   Reject(()=>r.MakeFolder("/tmp","blocked"),"out of root");
   Assert(!Directory.GetDirectories(root,".jerzy-upload.*").Any(),"cleanup");Console.WriteLine("PASS real OpenSSH connect, browse, byte-identical upload/download, nested folders, ZIP installation, no overwrite, rename, delete, write boundary");
 }
}
