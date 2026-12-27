using System;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Net;
using System.Diagnostics;
using System.Text;
using System.Windows.Forms;

namespace Jerzy {
 static class Tests {
  static int checks=0;
  static void Assert(bool b,string msg){if(!b)throw new Exception(msg);checks++;Console.WriteLine("PASS "+msg);}
  static void Reject(Action a,string msg){try{a();}catch(Exception){Assert(true,msg);return;}throw new Exception("Expected rejection: "+msg);}
  static void Entry(ZipArchive z,string n,byte[] content){using(var s=z.CreateEntry(n).Open())s.Write(content,0,content.Length);}
  static string Make(string folder,string stem,string prefix,string version,string extra=null,bool arm64=true){
    string p=Path.Combine(folder,stem+".zip");
    using(var z=ZipFile.Open(p,ZipArchiveMode.Create)){
      string json="{\"name\":\"Test\",\"version\":\""+version+"\",\"uid\":\"JTest\",\"file64\":\"VST/test.so\"}";
      Entry(z,prefix+"plugin.json",Encoding.UTF8.GetBytes(json));
      var b=new byte[32];b[0]=127;b[1]=69;b[2]=76;b[3]=70;b[4]=2;b[5]=1;b[16]=3;b[18]=(byte)(arm64?183:40);
      Entry(z,prefix+"VST/test.so",b);
      Entry(z,prefix+"Plugin Skins/TUI.json",Encoding.UTF8.GetBytes(version));
      if(extra!=null)Entry(z,extra,new byte[]{1,2});
    }return p;
  }
  static StorageItem Find(string dst,Area area,string folder=null) {
    return Core.Scan(dst).Items.Single(x=>x.Area==area&&(folder==null||x.Folder==folder));
  }
  static void Manage(string dst,bool local) {
    string projects=Path.Combine(dst,"Projects");Directory.CreateDirectory(projects);File.WriteAllText(Path.Combine(projects,"Do not delete.xpj"),"project");
    string samples=Path.Combine(dst,"Samples");Directory.CreateDirectory(samples);File.WriteAllText(Path.Combine(samples,"sample.wav"),"sample");
    string plugins=Path.Combine(dst,"VST2 Plugins"),installed=Path.Combine(plugins,"Test Plugin");
    string unknown=Path.Combine(plugins,"Unknown");Directory.CreateDirectory(unknown);File.WriteAllText(Path.Combine(unknown,"data.txt"),"unknown");
    var report=Core.Scan(dst);
    Assert(report.CapacityKnown&&report.Total>0&&report.Free<=report.Total,"disk capacity and free space");
    var first=report.Items.Single(x=>x.Area==Area.Installed&&x.Folder=="Test Plugin");
    Assert(first.Allowed&&first.Name=="Test"&&first.Version=="2"&&first.Uid=="JTest"&&first.Bytes>32,"manager reads name version UID and size");
    Assert(report.Items.All(x=>x.Folder!="Projects"&&x.Folder!="Samples"),"projects and samples outside cleanup scope");
    var un=report.Items.Single(x=>x.Folder=="Unknown");
    Assert(!un.Allowed,"unrecognized plugin directory is protected");
    Reject(()=>Core.Trash(dst,un),"unknown folder cannot be removed");
    Reject(()=>Core.Purge(dst,first),"installed plugin cannot be permanently deleted directly");
    var backup=Find(dst,Area.Backup);
    Reject(()=>Core.Restore(dst,backup),"restore never overwrites an installed plugin");
    string trash=Core.Trash(dst,first);
    Assert(!Directory.Exists(installed)&&Directory.Exists(trash),"move installed plugin to trash");
    var removed=Find(dst,Area.Trash);
    Assert(removed.Allowed&&removed.Version=="2"&&removed.Original=="Test Plugin"&&removed.Bytes==first.Bytes,"trash metadata and size");
    var restored=Core.Restore(dst,removed);
    Assert(restored==installed&&File.ReadAllText(Path.Combine(installed,"Plugin Skins","TUI.json"))=="2"&&!Directory.Exists(trash),"restore exact plugin content");
    var stale=Find(dst,Area.Installed,"Test Plugin");
    File.AppendAllText(Path.Combine(installed,"Plugin Skins","TUI.json"),"!");
    Reject(()=>Core.Trash(dst,stale),"stale selection rejected");
    File.WriteAllText(Path.Combine(installed,"Plugin Skins","TUI.json"),"2");
    Core.Trash(dst,Find(dst,Area.Installed,"Test Plugin"));
    removed=Find(dst,Area.Trash);
    Core.Purge(dst,removed);
    Assert(!Directory.Exists(Path.Combine(dst,"Jerzy Trash",removed.Folder)),"permanent trash cleanup");
    Core.Restore(dst,Find(dst,Area.Backup));
    Assert(File.ReadAllText(Path.Combine(installed,"Plugin Skins","TUI.json"))=="1","restore previous backup version");
    // Install and update again, so a backup can also be explicitly purged.
    string another=Path.Combine(dst,"Jerzy Backups",Guid.NewGuid().ToString("N")+" - Test Plugin");
    Directory.CreateDirectory(another);Directory.CreateDirectory(Path.Combine(another,"VST"));
    File.Copy(Path.Combine(installed,"plugin.json"),Path.Combine(another,"plugin.json"));
    File.Copy(Path.Combine(installed,"VST","test.so"),Path.Combine(another,"VST","test.so"));
    Core.Purge(dst,Find(dst,Area.Backup));
    Assert(!Directory.Exists(another)&&Directory.Exists(installed),"explicit backup cleanup leaves installed plugin");
    string old=Path.Combine(dst,"Jerzy-stage-"+Guid.NewGuid().ToString("N")),fresh=Path.Combine(dst,"Jerzy-stage-"+Guid.NewGuid().ToString("N"));
    Directory.CreateDirectory(old);Directory.CreateDirectory(fresh);
    File.WriteAllText(Path.Combine(old,"partial"),"old");
    File.WriteAllText(Path.Combine(fresh,"partial"),"fresh");
    File.SetLastWriteTimeUtc(Path.Combine(old,"partial"),DateTime.UtcNow.AddDays(-2));Directory.SetLastWriteTimeUtc(old,DateTime.UtcNow.AddDays(-2));
    var oldItem=Find(dst,Area.Stage,Path.GetFileName(old));var freshItem=Find(dst,Area.Stage,Path.GetFileName(fresh));
    Assert(oldItem.Allowed&&!freshItem.Allowed,"old stages eligible; fresh stages protected");
    Reject(()=>Core.Purge(dst,freshItem),"fresh stage cannot be purged");
    Core.Purge(dst,oldItem);
    Assert(!Directory.Exists(old)&&Directory.Exists(fresh),"cleanup only selected stale stage");
    // A fake item cannot escape managed roots or bypass the manifest check.
    Reject(()=>Core.Purge(dst,new StorageItem{Area=Area.Stage,Folder="../Projects",Allowed=true}),"reject crafted out-of-scope item");
    if(local) {
      string junction=Path.Combine(plugins,"Junction");
      var info=new System.Diagnostics.ProcessStartInfo("cmd.exe","/c mklink /J \""+junction+"\" \""+projects+"\""){UseShellExecute=false,CreateNoWindow=true};
      using(var proc=System.Diagnostics.Process.Start(info)){proc.WaitForExit();Assert(proc.ExitCode==0,"created junction regression fixture");}
      var ji=Find(dst,Area.Installed,"Junction");
      Assert(!ji.Allowed,"junction cannot be managed");
      Reject(()=>Core.Trash(dst,ji),"junction deletion rejected");
      Directory.Delete(junction);
    }
    Assert(File.ReadAllText(Path.Combine(projects,"Do not delete.xpj"))=="project"&&File.ReadAllText(Path.Combine(samples,"sample.wav"))=="sample"&&File.Exists(Path.Combine(unknown,"data.txt")),"user data unchanged");
    Console.WriteLine("MANAGER PASS "+(local?"local":"SMB"));
  }
  static string B64(string s){return Convert.ToBase64String(Encoding.UTF8.GetBytes(s));}
  static void RemoteChecks(string temp,string pkg){
    var hosts=SshDiscovery.Network(IPAddress.Parse("192.168.10.17"),IPAddress.Parse("255.255.255.240"));
    Assert(hosts.Length==13&&hosts.Contains("192.168.10.18")&&!hosts.Contains("192.168.10.17")&&!hosts.Contains("192.168.10.32"),"SSH discovery bounds /28");
    hosts=SshDiscovery.Network(IPAddress.Parse("10.2.3.15"),IPAddress.Parse("255.255.0.0"));
    Assert(hosts.Length==253&&hosts.All(x=>x.StartsWith("10.2.3.")),"SSH discovery caps large networks to local /24");
    var info=SshRemote.ParseInfo("JERZY_MPC_PROBE_V2\nMODEL_RAW\tAkai MPC One G2\nARCH\taarch64\nMOUNT\t/media/SD\\040Card\texfat\trw,noexec\nMOUNT\t/storage\texfat\trw\nJERZY_MPC_PROBE_END\n");
    Assert(info.Drives.Count==2&&info.Drives[0].Path=="/storage"&&info.Drives[1].NoExec&&info.Drives[1].Path=="/media/SD Card","SSH model and internal storage priority");
    Reject(()=>SshRemote.ParseInfo("JERZY_MPC_PROBE_V2\nMODEL_RAW\tGeneric server\nARCH\taarch64\nJERZY_MPC_PROBE_END\n"),"reject non-MPC model");
    Reject(()=>SshRemote.ParseInfo("JERZY_MPC_PROBE_V2\nMODEL_RAW\tAkai MPC\nARCH\tx86_64\nJERZY_MPC_PROBE_END\n"),"reject wrong architecture");
    Reject(()=>SshRemote.ParseInfo("JERZY_MPC_PROBE_V2\nMODEL_RAW\tAkai MPC\nARCH\taarch64\n"),"reject truncated reply");
    try{SshRemote.ParseInfo("","ssh diagnostic fixture");throw new Exception("expected rejection");}catch(IOException e){Assert(e.Message.Contains("ssh diagnostic fixture")&&e.Message.Contains("pusta odpowiedź"),"empty response explicitly reports stderr");}
    string gitSh=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles),"Git","bin","sh.exe");
    Assert(File.Exists(gitSh),"Windows Git shell available for stdin transport test");
    string command=SshRemote.StreamCommand(new[]{"identify","/media/O'Name With Space"});
    string script="printf '%s|%s\\n' \"$1\" \"$2\"\n";
    using(var stdin=new MemoryStream(new UTF8Encoding(false).GetBytes(script))){
      var res=SshRemote.ExecuteProcess(new ProcessStartInfo(gitSh,"-c "+SshRemote.WinArg("tail -c +4 | "+command)),stdin,30000);
      Assert(res.Output.Trim()=="identify|/media/O'Name With Space","Windows actual subprocess stdin and remote shell quoting");
    }
    using(var stdin=new MemoryStream(SshRemote.ScriptBytes(),false)){
      var res=SshRemote.ExecuteProcess(new ProcessStartInfo(gitSh,"-c "+SshRemote.WinArg("tail -c +4 | "+SshRemote.StreamCommand(new[]{"identify"}))),stdin,30000);
      Assert(res.Output.Contains("JERZY_MPC_PROBE_V2")&&res.Output.Contains("JERZY_MPC_PROBE_END"),"Windows actual embedded probe sent via stdin");
    }
    string manifest="{\"name\":\"Test\",\"version\":\"1\",\"uid\":\"JTest\",\"file64\":\"VST/test.so\"}";
    string fp=new string('a',64),stage="Jerzy-stage-"+new string('1',32);
    string row="ITEM\t0\t"+B64("Test Plugin")+"\t"+B64("Test Plugin")+"\t32\t100000\t"+fp+"\t"+B64(manifest)+"\t"+B64("./plugin.json\n./VST/test.so\n");
    string old="ITEM\t3\t"+B64(stage)+"\t"+B64(stage)+"\t2\t100000\t"+fp+"\t\t";
    var report=SshRemote.ParseScan("/storage","CAP\t1024\t512\nNOW\t200000\n"+row+"\n"+old+"\nBAD\t0\t"+B64("Unknown")+"\n");
    Assert(report.CapacityKnown&&report.Total==1048576&&report.Free==524288&&report.Items.Count==3,"SSH report capacity and items");
    Assert(report.Items[0].Allowed&&report.Items[0].Library=="VST/test.so"&&report.Items[1].Allowed&&!report.Items[2].Allowed,"SSH report safe plugin and old stage");
    var malformed=SshRemote.ParseScan("/storage",row.Replace(B64("./plugin.json\n./VST/test.so\n"),B64("./plugin.json\n")));
    Assert(!malformed.Items.Single().Allowed,"SSH report missing library protected");
    Func<string,string> hex=value=>"h:"+BitConverter.ToString(Encoding.UTF8.GetBytes(value)).Replace("-","").ToLowerInvariant();
    string hexRow="ITEM\t0\t"+hex("Test Plugin")+"\t"+hex("Test Plugin")+"\t32\t100000\t"+fp+"\t"+hex(manifest)+"\t"+hex("./plugin.json\n./VST/test.so\n");
    Assert(SshRemote.ParseScan("/storage",hexRow).Items.Single().Allowed,"SSH report HEX fallback without base64");
    Assert(SshRemote.ShellQuote("a'b")=="'a'\"'\"'b'","remote shell apostrophe quoting");
    string tar=Path.Combine(temp,"remote.tar"),outDir=Path.Combine(temp,"remote-unpacked");
    Directory.CreateDirectory(outDir);using(var p=Core.Read(pkg))using(var o=File.Create(tar))RemoteTar.Write(o,p);
    var pi=new ProcessStartInfo("tar.exe","-xf "+SshRemote.WinArg(tar)+" -C "+SshRemote.WinArg(outDir)){UseShellExecute=false,CreateNoWindow=true};
    using(var proc=Process.Start(pi)){proc.WaitForExit();Assert(proc.ExitCode==0,"SSH TAR readable by Windows tar");}
    Assert(File.ReadAllText(Path.Combine(outDir,"payload","Plugin Skins","TUI.json"))=="1"&&File.Exists(Path.Combine(outDir,"payload","VST","test.so")),"SSH TAR file content and paths");
    string[] lines=File.ReadAllLines(Path.Combine(outDir,"SHA256SUMS"));
    Assert(lines.Length==3&&lines.All(line=>{
      int cut=line.IndexOf("  ",StringComparison.Ordinal);if(cut<0)return false;
      using(var sha=System.Security.Cryptography.SHA256.Create())using(var file=File.OpenRead(Path.Combine(outDir,line.Substring(cut+2).Replace('/',Path.DirectorySeparatorChar))))return BitConverter.ToString(sha.ComputeHash(file)).Replace("-","").ToLowerInvariant()==line.Substring(0,cut);
    }),"SSH TAR hashes match all three files");
  }
  [STAThread] static void Main(string[] args){
    string temp=Path.Combine(Path.GetTempPath(),"JerzyTests-"+Guid.NewGuid().ToString("N"));Directory.CreateDirectory(temp);
    try {
      string dst=args.Length==0?Path.Combine(temp,"drive"):args[0];Directory.CreateDirectory(dst);
      string prefix="VST2 Plugins/Test Plugin/";
      string one=Make(temp,"one",prefix,"1"),two=Make(temp,"two",prefix,"2");
      using(var p=Core.Read(one)){
        Assert(p.Name=="Test"&&p.Folder=="Test Plugin","manifest and SD root");
        string path=Core.Install(dst,p,false,Console.WriteLine);
        Assert(File.ReadAllText(Path.Combine(path,"Plugin Skins","TUI.json"))=="1","install and readback");
        Reject(()=>Core.Install(dst,p,false,Console.WriteLine),"no silent overwrite");
      }
      using(var p=Core.Read(two)){
        Reject(()=>Core.Install(dst,p,true,Console.WriteLine,()=>{throw new IOException("injected failure");}),"failed transfer before commit");
        Assert(File.ReadAllText(Path.Combine(dst,"VST2 Plugins","Test Plugin","Plugin Skins","TUI.json"))=="1","existing version preserved");
        string path=Core.Install(dst,p,true,Console.WriteLine);
        Assert(File.ReadAllText(Path.Combine(path,"Plugin Skins","TUI.json"))=="2","update and readback");
        string bak=Directory.GetDirectories(Path.Combine(dst,"Jerzy Backups")).Single();
        Assert(File.ReadAllText(Path.Combine(bak,"Plugin Skins","TUI.json"))=="1","backup contains previous bytes");
        Assert(Core.List(dst).Single()=="Test Plugin","list installed only");
        Assert(Core.Root(Path.Combine(dst,"VST2 Plugins"))==Core.Root(dst),"direct plugin root");
      }
      using(var p=Core.Read(Make(temp,"plain","Test Other/","1")))Assert(p.Folder=="Test Other","SDK folder ZIP");
      using(var p=Core.Read(Make(temp,"flat","","1")))Assert(p.Folder=="Jerzy - VST - Test","flat ZIP");
      Reject(()=>{using(var p=Core.Read(Make(temp,"escape",prefix,"1","../outside"))){}}, "ZIP traversal");
      Reject(()=>{using(var p=Core.Read(Make(temp,"reserved",prefix,"1",prefix+"CON.txt"))){}}, "reserved Windows path");
      Reject(()=>{using(var p=Core.Read(Make(temp,"duplicate",prefix,"1",prefix+"PLUGIN.JSON"))){}}, "case insensitive duplication");
      Reject(()=>{using(var p=Core.Read(Make(temp,"badarch",prefix,"1",null,false))){}}, "non-ARM64 rejected");
      Assert(!Directory.GetDirectories(dst,"Jerzy-stage-*").Any(),"temporary directories cleaned");
      Assert(Shares.Server("192.168.1.50")==@"\\192.168.1.50","private IP");
      Reject(()=>Shares.Server("8.8.8.8"),"public IP rejected");
      Manage(dst,args.Length==0);
      if(args.Length==0)RemoteChecks(temp,one);
      if(args.Length==0){using(var form=new MainForm())Assert(form.Text.Contains("0.4.1"),"WinForms startup construction");using(var manager=new ManagerForm(dst))Assert(manager.Text.Contains("Menedżer"),"Manager WinForms construction");}
      Console.WriteLine("TOTAL "+checks+" PASS");
    } finally {Directory.Delete(temp,true);}
  }
 }
}
