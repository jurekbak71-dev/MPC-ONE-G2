using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Threading.Tasks;
using System.IO.Compression;

namespace JerzyTransfer {
 public sealed class Entry {
   public string Name,Kind;
   public bool Directory {get{return Kind=="D"||Kind=="L";}}
   public bool Link {get{return Kind=="L"||Kind=="S";}}
   public override string ToString(){return Name;}
 }
 public static class Paths {
   public static string Ip(string text){
     IPAddress ip; if(!IPAddress.TryParse(text.Trim(),out ip)||ip.AddressFamily!=AddressFamily.InterNetwork)throw new IOException("Wpisz adres IPv4 MPC.");
     var b=ip.GetAddressBytes();if(!(b[0]==10||b[0]==192&&b[1]==168||b[0]==172&&b[1]>=16&&b[1]<=31||b[0]==169&&b[1]==254))throw new IOException("Wpisz adres MPC z sieci lokalnej.");
     return ip.ToString();
   }
   public static string Part(string s){
     if(String.IsNullOrEmpty(s)||s=="."||s==".."||s.Contains("/")||s.IndexOf('\0')>=0||s.Any(c=>c<32))throw new IOException("Nieprawidłowa nazwa: "+s);
     return s;
   }
   public static string Remote(string p){
     if(String.IsNullOrWhiteSpace(p)||!p.StartsWith("/"))throw new IOException("Ścieżka MPC musi zaczynać się od /.");
     return "/"+String.Join("/",p.Split('/').Where(x=>x.Length>0).Select(Part));
   }
   public static string Child(string p,string n){return Remote(p).TrimEnd('/')+"/"+Part(n);}
   public static string Parent(string p){p=Remote(p);int i=p.LastIndexOf('/');return i<=0?"/":p.Substring(0,i);}
   public static string Name(string p){return Remote(p).Split('/').Last();}
   public static string LocalName(string n){
     Part(n); if(n.IndexOfAny(Path.GetInvalidFileNameChars())>=0||n.IndexOfAny(new[]{'\\',':','*','?','"','<','>','|'})>=0||n.EndsWith(".")||n.EndsWith(" ")||System.Text.RegularExpressions.Regex.IsMatch(n.Split('.')[0],@"^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])$",System.Text.RegularExpressions.RegexOptions.IgnoreCase))throw new IOException("Nazwa niedozwolona w Windows: "+n);
     return n;
   }
   public static string Q(string s){return "'"+s.Replace("'","'\"'\"'")+"'";}
   public static string Arg(string s){ // Windows / .NET process command-line quoting (no shell).
     var b=new StringBuilder("\"");int slash=0;
     foreach(char c in s){if(c=='\\'){slash++;continue;}if(c=='"'){b.Append('\\',slash*2+1);b.Append('"');}else{b.Append('\\',slash);b.Append(c);}slash=0;}
     return b.Append('\\',slash*2).Append('"').ToString();
   }
   public static void CheckLocalTree(string path){
     var a=File.GetAttributes(path);if((a&FileAttributes.ReparsePoint)!=0)throw new IOException("Dowiązanie lokalne: "+path);
     if((a&FileAttributes.Directory)!=0)foreach(string p in Directory.EnumerateFileSystemEntries(path))CheckLocalTree(p);
   }
   public static string Temp(){string p=Path.Combine(Path.GetTempPath(),"JerzyTransfer-"+Guid.NewGuid().ToString("N"));Directory.CreateDirectory(p);return p;}
 }
 public static class Transport {
   public static byte[] Run(string program,IEnumerable<string> args,Stream input=null,Stream output=null,int timeout=60000) {
     var pi=new ProcessStartInfo(program,String.Join(" ",args.Select(Paths.Arg))){UseShellExecute=false,CreateNoWindow=true,RedirectStandardInput=true,RedirectStandardOutput=true,RedirectStandardError=true,StandardErrorEncoding=Encoding.UTF8};
     pi.EnvironmentVariables.Remove("SSH_ASKPASS");
     using(var p=new Process{StartInfo=pi})using(var memory=new MemoryStream()){
       if(!p.Start())throw new IOException("Nie uruchomiono "+program);
       var rd=p.StandardError.ReadToEndAsync();
       var dst=output??memory;
       var receive=Task.Run(()=>p.StandardOutput.BaseStream.CopyTo(dst));
       var send=Task.Run(()=>{try{if(input!=null)input.CopyTo(p.StandardInput.BaseStream);}finally{p.StandardInput.Close();}});
       if(!p.WaitForExit(timeout)){try{p.Kill();p.WaitForExit();}catch{};try{Task.WaitAll(new[]{receive,send},5000);}catch{};throw new IOException("Przekroczono czas operacji: "+Path.GetFileName(program));}
       string err=rd.GetAwaiter().GetResult().Trim();
       if(p.ExitCode!=0){try{Task.WaitAll(new[]{receive,send},5000);}catch{};throw new IOException(Path.GetFileName(program)+" ("+p.ExitCode+"): "+(err.Length>0?err:Encoding.UTF8.GetString(memory.ToArray())));}
       receive.GetAwaiter().GetResult();send.GetAwaiter().GetResult();return memory.ToArray();
     }
   }
   public static string SystemTool(string name){
     if(Environment.OSVersion.Platform!=PlatformID.Win32NT)return name;
     string folder=Environment.SystemDirectory;
     string p=name=="ssh"?Path.Combine(folder,"OpenSSH","ssh.exe"):Path.Combine(folder,name+".exe");
     if(!File.Exists(p))throw new IOException(name=="ssh"?"Brak klienta OpenSSH w Windows. Włącz funkcję opcjonalną OpenSSH Client.":"Brak systemowego tar.exe (Windows 10/11).");
     return p;
   }
 }
 public sealed class Remote {
   readonly string ssh,tar,userHost,known,identity;readonly int port;readonly string[] roots;
   public Remote(string host):this(Transport.SystemTool("ssh"),null,"root@"+Paths.Ip(host),22,LegacyKnown(),null,new[]{"/storage","/media","/nvme","/mnt"}){}
   internal Remote(string sshPath,string tarPath,string endpoint,int p,string hosts,string key,string[] writeRoots){ssh=sshPath;tar=tarPath;userHost=endpoint;port=p;known=hosts;identity=key;roots=writeRoots;}
   static string LegacyKnown(){
     string p=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"JerzyAudio","MPCInstaller","known_hosts");
     return File.Exists(p)?p:null;
   }
   internal string[] Args(string script){
     var a=new List<string>{"-T","-p",port.ToString(),"-o","BatchMode=yes","-o","StrictHostKeyChecking=accept-new","-o","ConnectTimeout=8","-o","ServerAliveInterval=15","-o","ServerAliveCountMax=3","-o","LogLevel=ERROR"};
     if(known!=null){a.Add("-o");a.Add("UserKnownHostsFile="+known.Replace('\\','/'));}
     if(identity!=null){a.Add("-o");a.Add("IdentitiesOnly=yes");a.Add("-i");a.Add(identity);}
     a.Add(userHost);a.Add("sh -c "+Paths.Q(script));return a.ToArray();
   }
   byte[] Run(string script,Stream input=null,Stream output=null,int timeout=60000){return Transport.Run(ssh,Args(script),input,output,timeout);}
   string Text(string script){return Encoding.UTF8.GetString(Run(script));}
   public string Connect(){
     string x=Text("printf 'JERZY_CONNECTED\\n'; hostname 2>/dev/null || true; uname -m 2>/dev/null || true");
     if(!x.Contains("JERZY_CONNECTED\n"))throw new IOException("Brak odpowiedzi SSH: "+x.Trim());
     return x.Substring(x.IndexOf("JERZY_CONNECTED\n",StringComparison.Ordinal)+16).Trim().Replace("\n"," / ");
   }
   public static string ListScript(string path){
     return "cd "+Paths.Q(Paths.Remote(path))+" || exit 1; printf 'JERZY_LIST\\000'; "+
       "for f in .[!.]* ..?* *; do [ -e \"$f\" ] || [ -L \"$f\" ] || continue; "+
       "if [ -L \"$f\" ]; then if [ -d \"$f\" ]; then k=L; else k=S; fi; elif [ -d \"$f\" ]; then k=D; elif [ -f \"$f\" ]; then k=F; else k=X; fi; "+
       "printf '%s\\000%s\\000' \"$k\" \"$f\"; done";
   }
   public static List<Entry> ParseList(byte[] raw){
     string s=new UTF8Encoding(false,true).GetString(raw);string[] v=s.Split('\0');int i=Array.FindIndex(v,x=>x=="JERZY_LIST"||x.EndsWith("\nJERZY_LIST",StringComparison.Ordinal));
     if(i<0||((v.Length-i-2)%2)!=0||v.Last()!="")throw new IOException("Nieczytelna odpowiedź listy katalogu.");
     var list=new List<Entry>();
     for(i++;i+1<v.Length-1;i+=2){if(!new[]{"D","F","L","S","X"}.Contains(v[i]))throw new IOException("Nieznany typ elementu.");list.Add(new Entry{Kind=v[i],Name=Paths.Part(v[i+1])});}
     return list.OrderBy(x=>!x.Directory).ThenBy(x=>x.Name,StringComparer.CurrentCultureIgnoreCase).ToList();
   }
   public List<Entry> List(string path){return ParseList(Run(ListScript(path)));}
   // Browse all paths, but writes are restricted to explicit user storage, resolving symlinks.
   bool Writable(string p){return roots.Any(r=>p==r||p.StartsWith(r+"/",StringComparison.Ordinal));}
   string Guard(string p){
     p=Paths.Remote(p);
     if(!Writable(p)||p=="/media"||p=="/mnt")throw new IOException("Wybierz folder na dysku MPC (/storage, /nvme, /media/… lub /mnt/…).");
     string patterns=String.Join("|",roots.Select(x=>Paths.Q(x)+"|"+Paths.Q(x)+"/*"));
     return "cd "+Paths.Q(p)+" || exit 1; case \"$(pwd -P)\" in "+patterns+") ;; *) echo 'Folder poza pamięcią użytkownika.' >&2; exit 1;; esac; ";
   }
   static string NoExisting(string name){string n=Paths.Q("./"+Paths.Part(name));return "if [ -e "+n+" ] || [ -L "+n+" ]; then echo 'Element już istnieje. Nie nadpisano.' >&2; exit 1; fi; ";}
   public string UploadScript(string folder,string name){
     string n=Paths.Q("./"+Paths.Part(name));
     return Guard(folder)+NoExisting(name)+"d=$(mktemp -d .jerzy-upload.XXXXXX) || exit 1; trap 'rm -rf \"$d\"' EXIT; "+
       "tar -xf - -C \"$d\" || exit 1; [ -e \"$d\"/"+Paths.Q(name)+" ] && [ ! -L \"$d\"/"+Paths.Q(name)+" ] || exit 1; "+
       NoExisting(name)+"mv \"$d\"/"+Paths.Q(name)+" "+n+" || exit 1; printf 'JERZY_SENT\\n'";
   }
   public string UploadFileScript(string folder,string name,long size){
     string n=Paths.Q("./"+Paths.Part(name));
     return Guard(folder)+NoExisting(name)+"d=$(mktemp -d .jerzy-upload.XXXXXX) || exit 1; trap 'rm -rf \"$d\"' EXIT; "+
       "cat > \"$d/data\" || exit 1; [ \"$(wc -c < \"$d/data\")\" -eq "+size.ToString(System.Globalization.CultureInfo.InvariantCulture)+" ] || { echo 'Niepełny plik' >&2; exit 1; }; "+
       NoExisting(name)+"mv \"$d/data\" "+n+" || exit 1; printf 'JERZY_SENT\\n'";
   }
   public void Upload(string folder,string source){
     source=Path.GetFullPath(source).TrimEnd(Path.DirectorySeparatorChar,Path.AltDirectorySeparatorChar);
     string name=Paths.LocalName(Path.GetFileName(source));Paths.CheckLocalTree(source);
     if(File.Exists(source)){
       using(var f=new FileStream(source,FileMode.Open,FileAccess.Read,FileShare.Read)){
         string r=Encoding.UTF8.GetString(Run(UploadFileScript(folder,name,f.Length),f,null,3600000));
         if(!r.Contains("JERZY_SENT\n"))throw new IOException("Brak potwierdzenia zapisu na MPC.");
       }return;
     }
     if(!Directory.Exists(source))throw new IOException("Brak pliku lub folderu.");
     string tmp=Paths.Temp();
     try{
       string archive=Path.Combine(tmp,"data.tar");
       Transport.Run(tar??Transport.SystemTool("tar"),new[]{"-cf",archive,"-C",Path.GetDirectoryName(source),"--",name},timeout:3600000);
       using(var f=File.OpenRead(archive)){
         string r=Encoding.UTF8.GetString(Run(UploadScript(folder,name),f,null,3600000));
         if(!r.Contains("JERZY_SENT\n"))throw new IOException("Brak potwierdzenia zapisu na MPC.");
       }
     }finally{Directory.Delete(tmp,true);}
   }
   public void MakeFolder(string parent,string name){Run(Guard(parent)+NoExisting(name)+"mkdir "+Paths.Q("./"+Paths.Part(name)));}
   public void Delete(string folder,Entry e){
     if(e.Link||!(e.Kind=="D"||e.Kind=="F"))throw new IOException("Nie usuwamy dowiązań ani plików specjalnych.");
     string n=Paths.Q("./"+Paths.Part(e.Name));Run(Guard(folder)+"[ ! -L "+n+" ] || exit 1; "+(e.Kind=="D"?"[ -d "+n+" ] && rm -rf ":"[ -f "+n+" ] && rm -f ")+n);
   }
   public void Rename(string parent,Entry e,string name){
     if(e.Link||!(e.Kind=="D"||e.Kind=="F"))throw new IOException("Nie zmieniamy nazw dowiązań ani plików specjalnych.");
     string n=Paths.Q("./"+Paths.Part(e.Name));Run(Guard(parent)+NoExisting(name)+"[ ! -L "+n+" ] && [ -e "+n+" ] && mv "+n+" "+Paths.Q("./"+Paths.Part(name)));
   }
   void DownloadInner(string remote,Entry e,string dest){
     string target=Path.Combine(dest,Paths.LocalName(e.Name));
     if(e.Link||!(e.Kind=="D"||e.Kind=="F"))throw new IOException("Nie można pobrać dowiązania / pliku specjalnego: "+e.Name);
     string p=Paths.Child(remote,e.Name);
     if(e.Directory){
       Directory.CreateDirectory(target);
       foreach(var child in List(p))DownloadInner(p,child,target);
     }else using(var output=new FileStream(target,FileMode.CreateNew,FileAccess.Write,FileShare.None)){
       string n=Paths.Q(p);Run("[ ! -L "+n+" ] && [ -f "+n+" ] && cat "+n,null,output,3600000);
     }
   }
   public void Download(string folder,Entry e,string destination){
     string final=Path.Combine(destination,Paths.LocalName(e.Name));if(File.Exists(final)||Directory.Exists(final))throw new IOException("Istnieje lokalny plik lub folder: "+final);
     string stage=Path.Combine(destination,".jerzy-download-"+Guid.NewGuid().ToString("N"));Directory.CreateDirectory(stage);
     try{DownloadInner(folder,e,stage);string src=Path.Combine(stage,e.Name);if(e.Directory)Directory.Move(src,final);else File.Move(src,final);}
     finally{Directory.Delete(stage,true);}
   }
   // Explicitly selected ZIP extraction; normal transfer never interprets a file.
   public void InstallZip(string driveOrPlugins,string zip){
     driveOrPlugins=Paths.Remote(driveOrPlugins);
     string tmp=Paths.Temp();
     try{
       using(var z=ZipFile.OpenRead(zip)){
         var items=z.Entries.Where(x=>!x.FullName.EndsWith("/")).ToArray();
         if(items.Length>30000||items.Any(x=>x.Length>1024L*1024*1024)||items.Sum(x=>x.Length)>4L*1024*1024*1024)throw new IOException("Pakiet wtyczki przekracza limit rozpakowania 4 GB.");
         var manifests=items.Where(x=>x.FullName.Split('/').Last()=="plugin.json").ToArray();
         if(manifests.Length!=1)throw new IOException("Wybierz ZIP pojedynczej wtyczki MPC (plugin.json).");
         string manifest=manifests[0].FullName;int cut=manifest.LastIndexOf('/');string prefix=cut<0?"":manifest.Substring(0,cut+1);
         string name=prefix.Length==0?Paths.LocalName(Path.GetFileNameWithoutExtension(zip)):Paths.LocalName(prefix.TrimEnd('/').Split('/').Last());
         string payload=Path.Combine(tmp,name);Directory.CreateDirectory(payload);
         foreach(var item in items.Where(x=>x.FullName.StartsWith(prefix,StringComparison.Ordinal))){
           if(((item.ExternalAttributes>>16)&0xf000)==0xa000)throw new IOException("ZIP zawiera dowiązanie.");
           string tail=item.FullName.Substring(prefix.Length);string f=payload;foreach(string part in tail.Split('/'))f=Path.Combine(f,Paths.LocalName(part));
           Directory.CreateDirectory(Path.GetDirectoryName(f));using(var from=item.Open())using(var to=new FileStream(f,FileMode.CreateNew,FileAccess.Write))from.CopyTo(to);
         }
         string plugins=Paths.Name(driveOrPlugins)=="VST2 Plugins"?driveOrPlugins:Paths.Child(driveOrPlugins,"VST2 Plugins");
         if(plugins!=driveOrPlugins&&!List(driveOrPlugins).Any(e=>e.Name=="VST2 Plugins"&&e.Kind=="D"))MakeFolder(driveOrPlugins,"VST2 Plugins");
         Upload(plugins,payload);
       }
     }finally{Directory.Delete(tmp,true);}
   }
 }
}
