using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Web.Script.Serialization;

namespace Jerzy {
 public class Package : IDisposable {
   public string Name, Version, Folder, Uid;
   public ZipArchive Zip;
   public Dictionary<string,ZipArchiveEntry> Files = new Dictionary<string,ZipArchiveEntry>(StringComparer.OrdinalIgnoreCase);
   public void Dispose(){ if(Zip!=null) Zip.Dispose(); }
 }
 public static partial class Core {
   const long MaxBytes=1024L*1024*1024;
   public static string SafePart(string s) {
     if(String.IsNullOrWhiteSpace(s)||s=="."||s==".."||s.Length>180||s.EndsWith(".")||s.EndsWith(" ")||
        s.Any(c=>c<32||"<>:\"/\\|?*".IndexOf(c)>=0)||
        Regex.IsMatch(s.Split('.')[0],@"^(CON|PRN|AUX|NUL|COM[1-9¹²³]|LPT[1-9¹²³])$",RegexOptions.IgnoreCase))
        throw new InvalidDataException("Niedozwolona nazwa: "+s);
     return s;
   }
   static string Normal(string s) {
     if(s.IndexOf('\\')>=0||s.StartsWith("/"))throw new InvalidDataException("Niedozwolona ścieżka ZIP.");
     return String.Join("/",s.TrimEnd('/').Split('/').Select(SafePart));
   }
   static string Str(Dictionary<string,object> d,string key) {
     object val; if(!d.TryGetValue(key,out val)||!(val is string)||String.IsNullOrWhiteSpace((string)val))throw new InvalidDataException("Brak pola "+key+" w plugin.json.");
     return (string)val;
   }
   public static Package Read(string path) {
     var p=new Package();
     try {
       p.Zip=ZipFile.OpenRead(path);
       var all=new Dictionary<string,ZipArchiveEntry>(StringComparer.OrdinalIgnoreCase);
       long total=0; int count=0;
       foreach(var e in p.Zip.Entries) {
         if(++count>20000||e.Length>MaxBytes-total)throw new InvalidDataException("Archiwum przekracza limit 1 GB / 20 000 wpisów.");
         total+=e.Length;
         string n=Normal(e.FullName);
         if(((e.ExternalAttributes>>16)&0xf000)==0xa000)throw new InvalidDataException("Dowiązanie w archiwum.");
         if(e.FullName.EndsWith("/"))continue;
         if(all.ContainsKey(n))throw new InvalidDataException("Powtórzona ścieżka w ZIP: "+n);
         all.Add(n,e);
       }
       var manifests=all.Keys.Where(k=>String.Equals(k.Split('/').Last(),"plugin.json",StringComparison.OrdinalIgnoreCase)).ToArray();
       if(manifests.Length!=1)throw new InvalidDataException("ZIP musi zawierać dokładnie jeden plugin.json (jeden plugin).");
       string m=manifests[0];
       if(all[m].Length>1024*1024)throw new InvalidDataException("Manifest jest za duży.");
       Dictionary<string,object> d;
       using(var r=new StreamReader(all[m].Open(),Encoding.UTF8,true)) d=new JavaScriptSerializer().Deserialize<Dictionary<string,object>>(r.ReadToEnd());
       p.Name=Str(d,"name");p.Version=Str(d,"version");p.Uid=Str(d,"uid");
       int cut=m.LastIndexOf('/');
       string prefix=cut<0?"":m.Substring(0,cut+1);
       string[] parts=prefix.TrimEnd('/').Split('/');
       p.Folder=prefix.Length==0?SafePart("Jerzy - VST - "+p.Name):SafePart(parts.Last());
       foreach(var kv in all)if(kv.Key.StartsWith(prefix,StringComparison.OrdinalIgnoreCase)) {
         string key=kv.Key.Substring(prefix.Length);p.Files.Add(key,kv.Value);
       }
       // Do not install arbitrary sibling content outside the manifest's folder.
       string so=Normal(Str(d,"file64"));
       ZipArchiveEntry elf;
       if(!p.Files.TryGetValue(so,out elf))throw new InvalidDataException("Brak biblioteki ARM64: "+so);
       using(var r=new BinaryReader(elf.Open())) {
         byte[] b=r.ReadBytes(20);
         if(b.Length!=20||b[0]!=127||b[1]!=69||b[2]!=76||b[3]!=70||b[4]!=2||b[5]!=1||b[16]!=3||b[17]!=0||b[18]!=183||b[19]!=0)
             throw new InvalidDataException("Biblioteka nie jest ELF64 AArch64 (MPC G2).");
       }
       foreach(string n in p.Files.Keys) {
         string parent=n;
         while(parent.Contains("/")){parent=parent.Substring(0,parent.LastIndexOf('/'));if(p.Files.ContainsKey(parent))throw new InvalidDataException("Konflikt plik/katalog.");}
       }
       return p;
     } catch {p.Dispose();throw;}
   }
   public static string Root(string target) {
     if(String.IsNullOrWhiteSpace(target)||!Path.IsPathRooted(target))throw new IOException("Wybierz bezwzględną ścieżkę nośnika.");
     string path=Path.GetFullPath(target);
     if(!Directory.Exists(path))throw new IOException("Nośnik jest niedostępny: "+path);
     if((File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0)throw new IOException("Nośnik jest dowiązaniem.");
     // Accept a directly selected VST2 Plugins directory as well.
     if(String.Equals(new DirectoryInfo(path).Name,"VST2 Plugins",StringComparison.OrdinalIgnoreCase))path=Directory.GetParent(path).FullName;
     CheckDirectory(path);
     return path;
   }
   static void CheckDirectory(string path){ if(Directory.Exists(path)&&(File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0)throw new IOException("Dowiązanie: "+path); }
   static void EnsureDirectory(string path){ CheckDirectory(path);Directory.CreateDirectory(path);CheckDirectory(path); }
   static string Hash(Stream stream){using(var sha=SHA256.Create())return Convert.ToBase64String(sha.ComputeHash(stream));}
   static void Verify(string file,ZipArchiveEntry e) {
     using(var a=e.Open())using(var b=File.OpenRead(file))if(Hash(a)!=Hash(b))throw new IOException("Błąd weryfikacji: "+file);
   }
   public static string[] List(string target) {
     string p=Path.Combine(Root(target),"VST2 Plugins");CheckDirectory(p);
     if(!Directory.Exists(p))return new string[0];
     return Directory.GetDirectories(p).Where(x=>(File.GetAttributes(x)&FileAttributes.ReparsePoint)==0&&File.Exists(Path.Combine(x,"plugin.json"))).Select(Path.GetFileName).OrderBy(x=>x).ToArray();
   }
   public static string Install(string target,Package p,bool replace,Action<string> log,Action beforeCommit=null) {
     string root=Root(target), plugins=Path.Combine(root,"VST2 Plugins"), dest=Path.Combine(plugins,p.Folder);
     CheckDirectory(plugins);CheckDirectory(dest);
     bool exists=Directory.Exists(dest);
     if(File.Exists(dest)||exists&&!replace)throw new IOException("Folder już istnieje. Użyj Aktualizuj, aby zachować kopię zapasową.");
     if(exists&&!File.Exists(Path.Combine(dest,"plugin.json")))throw new IOException("Istniejący folder nie jest rozpoznanym pluginem. Nie zmieniono go.");
     string stage=Path.Combine(root,"Jerzy-stage-"+Guid.NewGuid().ToString("N"));
     string backup=null;bool moved=false,committed=false;
     try {
       EnsureDirectory(stage);
       foreach(var kv in p.Files) {
         string outFile=Path.Combine(stage,kv.Key.Replace('/',Path.DirectorySeparatorChar));
         EnsureDirectory(Path.GetDirectoryName(outFile));
         using(var input=kv.Value.Open())using(var output=new FileStream(outFile,FileMode.CreateNew,FileAccess.Write,FileShare.None))input.CopyTo(output);
         Verify(outFile,kv.Value);
         log("OK  "+kv.Key);
       }
       if(beforeCommit!=null)beforeCommit();
       EnsureDirectory(plugins);
       if(Directory.Exists(dest)!=exists)throw new IOException("Folder docelowy zmienił się podczas instalacji.");
       if(exists) {
         CheckDirectory(dest);
         string bak=Path.Combine(root,"Jerzy Backups");EnsureDirectory(bak);
         backup=Path.Combine(bak,Guid.NewGuid().ToString("N")+" - "+p.Folder);
         Directory.Move(dest,backup);moved=true;log("Kopia: "+backup);
       }
       Directory.Move(stage,dest);committed=true;
       log("Zainstalowano: "+dest);return dest;
     } catch {
       if(moved&&!committed&&!Directory.Exists(dest)) {
         try {Directory.Move(backup,dest);log("Przywrócono poprzednią wersję.");}
         catch(Exception e){log("UWAGA: Przywróć ręcznie kopię "+backup+" — "+e.Message);}
       }
       throw;
     } finally {
       if(Directory.Exists(stage))try{Directory.Delete(stage,true);}catch(Exception e){log("Pozostał katalog tymczasowy "+stage+" — "+e.Message);}
     }
   }
 }
}
