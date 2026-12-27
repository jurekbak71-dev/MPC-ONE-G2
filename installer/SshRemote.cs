using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
using System.Web.Script.Serialization;

namespace Jerzy {
 sealed class RemoteDrive {
   public string Path, Fs, Options;
   public bool Writable {get{return Options.Split(',').Contains("rw");}}
   public bool NoExec {get{return Options.Split(',').Contains("noexec");}}
   public override string ToString(){return Path+" ("+Fs+(Writable?"":", tylko odczyt")+(NoExec?", noexec":"")+")";}
 }
 sealed class RemoteInfo {
   public string Model, Architecture, Warning;
   public List<RemoteDrive> Drives=new List<RemoteDrive>();
 }
 static class SshDiscovery {
   static uint Number(byte[] b){return ((uint)b[0]<<24)|((uint)b[1]<<16)|((uint)b[2]<<8)|b[3];}
   static string Address(uint n){return new IPAddress(new[]{(byte)(n>>24),(byte)(n>>16),(byte)(n>>8),(byte)n}).ToString();}
   public static string[] Network(IPAddress ip,IPAddress mask) {
     uint a=Number(ip.GetAddressBytes()),m=Number(mask.GetAddressBytes());
     // Never leave the directly connected IPv4 subnet; cap large LANs at this /24.
     uint limited=m|0xffffff00U;
     uint first=a&limited,last=first|~limited;
     var list=new List<string>();
     if(last-first<=1)return list.ToArray();
     for(uint n=first+1;n<last;n++)if(n!=a){
       string s=Address(n);
       try{Shares.Server(s);list.Add(s);}catch(ArgumentException){}
     }
     return list.ToArray();
   }
   public static string[] Candidates() {
     var hosts=new HashSet<string>();
     foreach(var ni in NetworkInterface.GetAllNetworkInterfaces()){
       if(ni.OperationalStatus!=OperationalStatus.Up||(ni.NetworkInterfaceType!=NetworkInterfaceType.Ethernet&&ni.NetworkInterfaceType!=NetworkInterfaceType.Wireless80211&&ni.NetworkInterfaceType!=NetworkInterfaceType.GigabitEthernet))continue;
       foreach(var addr in ni.GetIPProperties().UnicastAddresses){
         if(addr.Address.AddressFamily!=AddressFamily.InterNetwork||addr.IPv4Mask==null)continue;
         try{Shares.Server(addr.Address.ToString());foreach(var h in Network(addr.Address,addr.IPv4Mask)){if(hosts.Count>=1024)break;hosts.Add(h);}}catch(ArgumentException){}
       }
     }
     return hosts.OrderBy(x=>x).ToArray();
   }
   public static string[] Find() {
     var hosts=Candidates();var found=new System.Collections.Concurrent.ConcurrentBag<string>();
     Parallel.ForEach(hosts,new ParallelOptions{MaxDegreeOfParallelism=48},h=>{
       try{using(var c=new TcpClient(AddressFamily.InterNetwork)){
         var ar=c.BeginConnect(h,22,null,null);
         using(var wait=ar.AsyncWaitHandle){if(!wait.WaitOne(450))return;c.EndConnect(ar);if(c.Connected)found.Add(h);}
       }}catch(SocketException){}catch(ObjectDisposedException){}
     });
     return found.OrderBy(x=>x).ToArray();
   }
 }
 sealed class SshRemote {
   readonly string host;
   static readonly DateTime Epoch=new DateTime(1970,1,1,0,0,0,DateTimeKind.Utc);
   static string Tool() {
     string p=Path.Combine(Environment.SystemDirectory,"OpenSSH","ssh.exe");
     if(!File.Exists(p))throw new IOException("Brak OpenSSH Client w Windows. Włącz go w Funkcjach opcjonalnych Windows.");
     return p;
   }
   public SshRemote(string ip){host=Shares.Server(ip).Substring(2);}
   public static string ShellQuote(string s){return "'"+s.Replace("'","'\"'\"'")+"'";}
   public static string WinArg(string s) {
     // CommandLineToArgvW / C runtime escaping; no cmd.exe.
     var b=new StringBuilder("\"");int slash=0;
     foreach(char c in s){
       if(c=='\\'){slash++;continue;}
       if(c=='"'){b.Append('\\',slash*2+1);b.Append('"');}
       else{b.Append('\\',slash);b.Append(c);}slash=0;
     }
     b.Append('\\',slash*2);b.Append('"');return b.ToString();
   }
   static string Script(){
     using(var stream=Assembly.GetExecutingAssembly().GetManifestResourceStream("Jerzy.Remote.sh"))
     using(var reader=new StreamReader(stream,Encoding.UTF8))return reader.ReadToEnd().Replace("\r\n","\n")+"\nmain \"$@\"\n";
   }
   public sealed class SshResponse {
     public string Output, Error;
   }
   public static string StreamCommand(string[] args) {
     return "sh -s -- "+String.Join(" ",args.Select(ShellQuote));
   }
   internal static SshResponse ExecuteProcess(ProcessStartInfo pi,Stream input,int timeout) {
     pi.UseShellExecute=false;pi.CreateNoWindow=true;pi.RedirectStandardInput=true;pi.RedirectStandardOutput=true;pi.RedirectStandardError=true;
     pi.StandardOutputEncoding=Encoding.UTF8;pi.StandardErrorEncoding=Encoding.UTF8;pi.StandardInputEncoding=new UTF8Encoding(false);
     pi.EnvironmentVariables.Remove("SSH_ASKPASS");
     using(var p=Process.Start(pi)){
       var stdout=p.StandardOutput.ReadToEndAsync();var stderr=p.StandardError.ReadToEndAsync();
       var write=Task.Run(()=>{try{if(input!=null)input.CopyTo(p.StandardInput.BaseStream);}finally{p.StandardInput.Close();}});
       if(!p.WaitForExit(timeout)){
         try{p.Kill();p.WaitForExit();}catch{};try{write.Wait(1000);}catch{}
         throw new IOException("Przekroczono czas SSH. Sprawdź połączenie z MPC.");
       }
       string output=stdout.GetAwaiter().GetResult(),err=stderr.GetAwaiter().GetResult().Trim();
       if(p.ExitCode!=0){try{write.Wait(1000);}catch{};throw new IOException("SSH ("+p.ExitCode+"): "+(err.Length>0?err:Preview(output))+"\nSprawdź Developer Mode, IP i dotychczasowe klucze SSH, jeśli połączenie zostało odrzucone.");}
       write.GetAwaiter().GetResult();return new SshResponse{Output=output,Error=err};
     }
   }
   static string Preview(string s){
     if(String.IsNullOrWhiteSpace(s))return "(pusta odpowiedź)";
     s=s.Trim();return s.Length>1000?s.Substring(0,1000)+"…":s;
   }
   SshResponse Exec(string command,Stream input,int timeout) {
     // Only private IPv4 addresses, SSH host key verification, no password prompt.
     string legacy=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"JerzyAudio","MPCInstaller","known_hosts");
     var options=new List<string>{"-T","-o","BatchMode=yes","-o","StrictHostKeyChecking=accept-new","-o","ConnectTimeout=5","-o","ServerAliveInterval=10","-o","ServerAliveCountMax=3","-o","PasswordAuthentication=no","-o","KbdInteractiveAuthentication=no","-o","LogLevel=ERROR"};
     if(File.Exists(legacy)){options.Add("-o");options.Add("UserKnownHostsFile="+legacy.Replace('\\','/'));}
     options.Add("root@"+host);options.Add(command);
     return ExecuteProcess(new ProcessStartInfo(Tool(),String.Join(" ",options.Select(WinArg))),input,timeout);
   }
   internal static byte[] ScriptBytes(){return new UTF8Encoding(false).GetBytes(Script());}
   SshResponse StreamScript(string[] args,int timeout) {
     using(var input=new MemoryStream(ScriptBytes(),false))return Exec(StreamCommand(args),input,timeout);
   }
   public string Run(string[] args,Stream input=null,int timeout=60000) {
     if(input==null)return StreamScript(args,timeout).Output;
     // Binary transfer: identify the target with read-only stdin first. Use a unique
     // private /tmp helper, verifying its bytes before running TAR through stdin.
     Identify();
     string id=Guid.NewGuid().ToString("N"),dir="/tmp/jerzy-installer-"+id,path=dir+"/remote.sh";
     byte[] script=ScriptBytes();string expected;
     using(var sha=SHA256.Create())expected=BitConverter.ToString(sha.ComputeHash(script)).Replace("-","").ToLowerInvariant();
     bool owned=false;
     try{
       string upload="umask 077; mkdir "+dir+" || exit 1; trap "+ShellQuote("rm -f "+path+"; rmdir "+dir)+" EXIT; cat > "+path+" || exit 1; sha256sum "+path+" || exit 1; trap - EXIT";
       SshResponse stage;
       using(var content=new MemoryStream(script,false))stage=Exec("sh -c "+ShellQuote(upload),content,20000);
       owned=true;
       if(!Lines(stage.Output).Any(x=>x.Trim().StartsWith(expected+" ",StringComparison.OrdinalIgnoreCase)))throw new IOException("Weryfikacja zdalnego pomocnika SHA-256 nie powiodła się: "+Preview(stage.Output)+" "+Preview(stage.Error));
       string remote="sh "+path+" "+String.Join(" ",args.Select(ShellQuote));
       return Exec(remote,input,timeout).Output;
     }finally{
       if(owned){
         try{Exec("rm -f "+path+"; rmdir "+dir,null,10000);}catch(Exception e){System.Diagnostics.Trace.WriteLine("Nie usunięto "+dir+": "+e.Message);}
       }
     }
   }
   static string Decode(string s){
     if(s.StartsWith("h:",StringComparison.Ordinal)){
       string hex=s.Substring(2);if(hex.Length%2!=0||!Regex.IsMatch(hex,"^[0-9a-fA-F]*$"))throw new FormatException("Nieprawidłowy HEX");
       var bytes=new byte[hex.Length/2];for(int n=0;n<bytes.Length;n++)bytes[n]=Convert.ToByte(hex.Substring(n*2,2),16);return Encoding.UTF8.GetString(bytes);
     }
     if(s.StartsWith("b:",StringComparison.Ordinal))s=s.Substring(2);
     return Encoding.UTF8.GetString(Convert.FromBase64String(s));
   }
   static string[] Lines(string s){return s.Split(new[]{'\r','\n'},StringSplitOptions.RemoveEmptyEntries);}
   static string MountPath(string s){return Regex.Replace(s,@"\\([0-7]{3})",m=>((char)Convert.ToInt32(m.Groups[1].Value,8)).ToString());}
   public static RemoteInfo ParseInfo(string s,string stderr="") {
     var i=new RemoteInfo{Warning=stderr};
     var lines=Lines(s);
     if(!lines.Contains("JERZY_MPC_PROBE_V2")||!lines.Contains("JERZY_MPC_PROBE_END"))throw new IOException("SSH połączone, ale nie otrzymano pełnej odpowiedzi MPC. Wyjście: "+Preview(s)+" | stderr: "+Preview(stderr));
     foreach(string line in lines){
       string[] f=line.Split('\t');
       if(f.Length==2&&f[0]=="MODEL_RAW")i.Model=f[1].Trim();
       if(f.Length==2&&f[0]=="ARCH")i.Architecture=f[1].Trim();
       if(f.Length==4&&f[0]=="MOUNT"){
         string path=MountPath(f[1]);
         if(path=="/storage"||path=="/nvme"||path.StartsWith("/media/",StringComparison.Ordinal))i.Drives.Add(new RemoteDrive{Path=path,Fs=f[2],Options=f[3]});
       }
     }
     if(String.IsNullOrWhiteSpace(i.Model)||!Regex.IsMatch(i.Model,"mpc|akai|inmusic",RegexOptions.IgnoreCase)||!(i.Architecture=="aarch64"||i.Architecture=="arm64"))
       throw new IOException("SSH odpowiada, lecz model/architektura nie potwierdzają MPC ARM64. Model: "+Preview(i.Model??"")+" | arch: "+Preview(i.Architecture??"")+" | stderr: "+Preview(stderr));
     i.Drives=i.Drives.OrderBy(x=>x.Path=="/storage"?0:x.Path=="/nvme"?1:x.Path.StartsWith("/media/az01-internal-sd")?2:3).ThenBy(x=>x.Path).ToList();
     return i;
   }
   public RemoteInfo Identify(){var r=StreamScript(new[]{"identify"},15000);return ParseInfo(r.Output,r.Error);}
   static string Field(Dictionary<string,object> d,string name){object o;return d.TryGetValue(name,out o)&&o is string?(string)o:"";}
   static bool Archive(string s,string original){Guid id;return s.Length>35&&s.Substring(32,3)==" - "&&Guid.TryParseExact(s.Substring(0,32),"N",out id)&&s.Substring(35)==original;}
   static bool ValidStage(string s){Guid id;return s.StartsWith("Jerzy-stage-",StringComparison.Ordinal)&&Guid.TryParseExact(s.Substring(12),"N",out id);}
   static string Normal(string s){return String.Join("/",s.Split('/').Select(Core.SafePart));}
   public static StorageReport ParseScan(string root,string s) {
     var r=new StorageReport{Root=root};long now=0;
     foreach(string line in Lines(s)){
       string[] f=line.Split('\t');
       ulong total,free;long epoch;
       if(f.Length==3&&f[0]=="CAP"&&UInt64.TryParse(f[1],out total)&&UInt64.TryParse(f[2],out free)&&total<=UInt64.MaxValue/1024&&free<=total){r.Total=total*1024;r.Free=free*1024;r.CapacityKnown=true;continue;}
       if(f.Length==2&&f[0]=="NOW"&&Int64.TryParse(f[1],out epoch)){now=epoch;continue;}
       if(f.Length==2&&f[0]=="WARN"){r.Warnings.Add(Decode(f[1]));continue;}
       if(f.Length<3||(f[0]!="ITEM"&&f[0]!="BAD"))continue;
       int a;if(!Int32.TryParse(f[1],out a)||a<0||a>3)continue;
       string folder=Decode(f[2]);
       var item=new StorageItem{Area=(Area)a,Folder=folder,Name=folder,Original=folder,Version="",Uid="",Kind="",Note="Nierozpoznany lub niebezpieczny katalog",Fingerprint=""};
       r.Items.Add(item);
       if(f[0]=="BAD"||f.Length!=9)continue;
       try{
         Core.SafePart(folder);item.Original=Core.SafePart(Decode(f[3]));
         long bytes,mt;
         if(!Int64.TryParse(f[4],out bytes)||bytes<0||!Int64.TryParse(f[5],out mt)||!Regex.IsMatch(f[6],"^[0-9a-f]{64}$"))throw new IOException("Nieprawidłowe metadane");
         item.Bytes=bytes;item.LatestUtc=Epoch.AddSeconds(mt);item.Fingerprint=f[6];
         if(item.Area==Area.Stage){
           if(!ValidStage(folder))throw new IOException("Nieznany katalog tymczasowy");
           item.Name="Przerwana instalacja";item.Allowed=now>0&&mt<now-86400;item.Note=item.Allowed?"Starszy niż 24 h":"Ochrona 24 h";continue;
         }
         if((item.Area==Area.Trash||item.Area==Area.Backup)&&!Archive(folder,item.Original))throw new IOException("Nieznana kopia");
         var d=new JavaScriptSerializer().Deserialize<Dictionary<string,object>>(Decode(f[7]));
         item.Name=Field(d,"name");item.Version=Field(d,"version");item.Uid=Field(d,"uid");item.Kind=Field(d,"kind");
         if(String.IsNullOrWhiteSpace(item.Name))throw new IOException("Brak nazwy wtyczki.");
         var files=new HashSet<string>(Lines(Decode(f[8])),StringComparer.Ordinal);
         foreach(string key in new[]{"file64","file32","file"}){
           string lib=Field(d,key);if(lib.Length==0)continue;
           try{lib=Normal(lib);if(files.Contains("./"+lib)){item.Library=lib;break;}}catch(InvalidDataException){}
         }
         if(String.IsNullOrEmpty(item.Library))throw new IOException("Brak biblioteki wskazanej w plugin.json");
         item.Allowed=true;item.Note="OK";
       }catch(Exception e){item.Allowed=false;item.Note=e.Message;}
     }
     return r;
   }
   public StorageReport Scan(string root) {return ParseScan(root,Run(new[]{"scan",root},null,180000));}
   public string Manage(string root,StorageItem item,int mode) {
     if(!item.Allowed)throw new IOException("Nierozpoznana pozycja.");
     string action=mode==0?"trash":mode==1?"restore":"purge";
     string id=Guid.NewGuid().ToString("N");
     var output=Run(new[]{"manage",root,action,((int)item.Area).ToString(CultureInfo.InvariantCulture),item.Folder,item.Fingerprint,item.Library??"",id},null,180000);
     if(!Lines(output).Contains("OK"))throw new IOException("Brak potwierdzenia operacji SSH.");
     return item.Folder;
   }
   public void Install(string root,Package pack,bool replace,Action<string> log) {
     string tmp=Path.Combine(Path.GetTempPath(),"Jerzy-"+Guid.NewGuid().ToString("N")+".tar");
     try{
       using(var file=new FileStream(tmp,FileMode.CreateNew,FileAccess.Write,FileShare.None))RemoteTar.Write(file,pack);
       log("Przesyłanie SSH, plików: "+pack.Files.Count+"; weryfikacja SHA-256 na MPC.");
       using(var file=File.OpenRead(tmp)){
         var output=Run(new[]{"install",root,pack.Folder,replace?"yes":"no",Guid.NewGuid().ToString("N"),pack.Files.Count.ToString(CultureInfo.InvariantCulture)},file,900000);
         if(!Lines(output).Contains("OK"))throw new IOException("Brak potwierdzenia instalacji na MPC.");
       }
       log("Zainstalowano i zweryfikowano: "+pack.Folder);
     }finally{if(File.Exists(tmp))File.Delete(tmp);}
   }
 }
 static class RemoteTar {
   static void Put(byte[] h,int start,int count,string s){
     byte[] bytes=Encoding.UTF8.GetBytes(s);if(bytes.Length>count)throw new IOException("Ścieżka za długa dla formatu TAR: "+s);
     Array.Copy(bytes,0,h,start,bytes.Length);
   }
   static string Oct(long n,int length){return Convert.ToString(n,8).PadLeft(length-1,'0')+"\0";}
   static void Header(Stream output,string path,long size){
     var h=new byte[512];string name=path,prefix="";
     if(Encoding.UTF8.GetByteCount(path)>100){
       int cut=path.LastIndexOf('/');
       while(cut>0&&(Encoding.UTF8.GetByteCount(path.Substring(cut+1))>100||Encoding.UTF8.GetByteCount(path.Substring(0,cut))>155))cut=path.LastIndexOf('/',cut-1);
       if(cut<=0)throw new IOException("Ścieżka za długa dla USTAR: "+path);
       prefix=path.Substring(0,cut);name=path.Substring(cut+1);
     }
     Put(h,0,100,name);Put(h,100,8,Oct(420,8));Put(h,108,8,Oct(0,8));Put(h,116,8,Oct(0,8));Put(h,124,12,Oct(size,12));Put(h,136,12,Oct(0,12));
     for(int j=148;j<156;j++)h[j]=32;h[156]=(byte)'0';Put(h,257,6,"ustar\0");Put(h,263,2,"00");Put(h,345,155,prefix);
     Put(h,148,8,Convert.ToString(h.Sum(b=>(int)b),8).PadLeft(6,'0')+"\0 ");output.Write(h,0,h.Length);
   }
   static void Padding(Stream s,long n){int p=(int)((512-n%512)%512);if(p>0)s.Write(new byte[p],0,p);}
   public static void Write(Stream output,Package p){
     var sums=new StringBuilder();
     byte[] buffer=new byte[65536];
     foreach(var kv in p.Files.OrderBy(x=>x.Key,StringComparer.Ordinal)){
       string path="payload/"+kv.Key;
       Header(output,path,kv.Value.Length);
       using(var hash=SHA256.Create())using(var input=kv.Value.Open()){
         long size=0;int n;while((n=input.Read(buffer,0,buffer.Length))>0){hash.TransformBlock(buffer,0,n,buffer,0);output.Write(buffer,0,n);size+=n;}
         hash.TransformFinalBlock(new byte[0],0,0);
         if(size!=kv.Value.Length)throw new IOException("ZIP length mismatch");
         sums.Append(BitConverter.ToString(hash.Hash).Replace("-","").ToLowerInvariant()).Append("  ").Append(path).Append('\n');Padding(output,size);
       }
     }
     byte[] bytes=Encoding.UTF8.GetBytes(sums.ToString());Header(output,"SHA256SUMS",bytes.Length);output.Write(bytes,0,bytes.Length);Padding(output,bytes.Length);output.Write(new byte[1024],0,1024);
   }
 }
}
