using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;
using System.Web.Script.Serialization;

namespace Jerzy {
 public enum Area { Installed, Trash, Backup, Stage }
 public sealed class StorageItem {
   public Area Area;
   public string Folder, Original, Name, Version, Uid, Kind, Note, Fingerprint, Library;
   public long Bytes=-1;
   public DateTime LatestUtc;
   public bool Allowed;
 }
 public sealed class StorageReport {
   public string Root;
   public List<StorageItem> Items=new List<StorageItem>();
   public List<string> Warnings=new List<string>();
   public ulong Free, Total;
   public bool CapacityKnown;
 }
 public static partial class Core {
   const string TrashName="Jerzy Trash", BackupName="Jerzy Backups", StagePrefix="Jerzy-stage-";
   [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)]
   [return:MarshalAs(UnmanagedType.Bool)]
   static extern bool GetDiskFreeSpaceEx(string path,out ulong available,out ulong total,out ulong free);
   static string StorageRoot(string target) {
     string root=Root(target);
     for(DirectoryInfo d=new DirectoryInfo(root);d!=null;d=d.Parent) {
       // A UNC share root is a valid stopping point, just as a local drive root.
       CheckDirectory(d.FullName);
     }
     return root;
   }
   static string ParentFor(string root,Area area) {
     switch(area) {
       case Area.Installed:return Path.Combine(root,"VST2 Plugins");
       case Area.Trash:return Path.Combine(root,TrashName);
       case Area.Backup:return Path.Combine(root,BackupName);
       case Area.Stage:return root;
       default:throw new InvalidDataException("Nieznany obszar nośnika.");
     }
   }
   static bool ArchiveFolder(string folder,out string original) {
     original=null;Guid id;
     if(folder.Length<36||folder.Substring(32,3)!=" - "||!Guid.TryParseExact(folder.Substring(0,32),"N",out id))return false;
     try { original=SafePart(folder.Substring(35));return true; } catch(InvalidDataException){return false;}
   }
   static bool StageFolder(string folder) {
     Guid id;return folder.StartsWith(StagePrefix,StringComparison.OrdinalIgnoreCase)&&Guid.TryParseExact(folder.Substring(StagePrefix.Length),"N",out id);
   }
   static string Field(Dictionary<string,object> d,string key) {
     object val;return d.TryGetValue(key,out val)&&val is string?(string)val:"";
   }
   // Inspect only this subtree, never follow a junction, symlink or reparse point.
   static long Measure(string path,out DateTime latest) {
     var dirs=new Stack<string>();dirs.Push(path);long bytes=0;int entries=0;
     latest=DateTime.MinValue;
     while(dirs.Count>0) {
       string dir=dirs.Pop();
       var a=File.GetAttributes(dir);
       if((a&FileAttributes.ReparsePoint)!=0||(a&FileAttributes.Directory)==0)throw new IOException("Niebezpieczny katalog: "+dir);
       var dt=Directory.GetLastWriteTimeUtc(dir);if(dt>latest)latest=dt;
       foreach(string e in Directory.EnumerateFileSystemEntries(dir)) {
         if(++entries>200000)throw new IOException("Zbyt wiele wpisów do bezpiecznej kontroli.");
         var ea=File.GetAttributes(e);
         if((ea&FileAttributes.ReparsePoint)!=0)throw new IOException("Dowiązanie: "+e);
         if((ea&FileAttributes.Directory)!=0)dirs.Push(e);
         else {
           var f=new FileInfo(e);checked{bytes+=f.Length;}
           if(f.LastWriteTimeUtc>latest)latest=f.LastWriteTimeUtc;
         }
       }
     }
     return bytes;
   }
   static bool PluginLibrary(string path,Dictionary<string,object> manifest) {
     foreach(string k in new[]{"file64","file32","file"}) {
       string n=Field(manifest,k);if(String.IsNullOrWhiteSpace(n))continue;
       try {
         string lib=Path.Combine(path,Normal(n).Replace('/',Path.DirectorySeparatorChar));
         if(File.Exists(lib)&&(File.GetAttributes(lib)&(FileAttributes.ReparsePoint|FileAttributes.Directory))==0)return true;
       } catch(InvalidDataException){}
     }
     return false;
   }
   static StorageItem Inspect(string root,Area area,string folder) {
     var i=new StorageItem{Area=area,Folder=folder,Name=folder,Version="",Uid="",Kind="",Note="",Original=folder,Fingerprint=""};
     try {
       if(area==Area.Installed||area==Area.Stage)SafePart(folder);
       if(area==Area.Stage&&!StageFolder(folder))throw new IOException("Nieznany katalog tymczasowy.");
       if((area==Area.Trash||area==Area.Backup)&&!ArchiveFolder(folder,out i.Original))throw new IOException("Nie jest kopią utworzoną przez instalator.");
       string parent=ParentFor(root,area);CheckDirectory(parent);
       string path=Path.Combine(parent,folder);
       i.Bytes=Measure(path,out i.LatestUtc);
       if(area==Area.Stage) {
         i.Name="Przerwana instalacja";
         i.Allowed=i.LatestUtc<DateTime.UtcNow.AddHours(-24);
         i.Note=i.Allowed?"Starszy niż 24 h":"Ochrona przez 24 h";
         i.Fingerprint="stage";
         return i;
       }
       string manifest=Path.Combine(path,"plugin.json");
       var f=new FileInfo(manifest);
       if(!f.Exists||f.Length>1024*1024)throw new IOException("Brak poprawnego plugin.json.");
       string body=File.ReadAllText(manifest,Encoding.UTF8);
       var d=new JavaScriptSerializer().Deserialize<Dictionary<string,object>>(body);
       i.Name=Str(d,"name");i.Version=Field(d,"version");i.Uid=Field(d,"uid");i.Kind=Field(d,"kind");
       if(!PluginLibrary(path,d))throw new IOException("Brak biblioteki wskazanej w manifeście.");
       using(var ms=new MemoryStream(Encoding.UTF8.GetBytes(body)))i.Fingerprint=Hash(ms);
       i.Allowed=true;i.Note="OK";
     }catch(Exception e){i.Allowed=false;i.Note=e.Message;}
     return i;
   }
   public static StorageReport Scan(string target) {
     var report=new StorageReport{Root=StorageRoot(target)};
     ulong unused;
     try{report.CapacityKnown=GetDiskFreeSpaceEx(report.Root.TrimEnd('\\')+"\\",out report.Free,out report.Total,out unused);}catch{report.CapacityKnown=false;}
     foreach(Area area in new[]{Area.Installed,Area.Trash,Area.Backup,Area.Stage}) {
       string parent=ParentFor(report.Root,area);
       try {
         CheckDirectory(parent);if(!Directory.Exists(parent))continue;
         foreach(string path in Directory.EnumerateDirectories(parent)) {
           string name=Path.GetFileName(path);
           if(area==Area.Stage&&!StageFolder(name))continue;
           report.Items.Add(Inspect(report.Root,area,name));
         }
       }catch(Exception e){report.Warnings.Add(parent+": "+e.Message);}
     }
     return report;
   }
   static StorageItem Recheck(string root,StorageItem chosen) {
     if(chosen==null||!chosen.Allowed)throw new IOException("Pozycja nie może być modyfikowana.");
     var actual=Inspect(root,chosen.Area,chosen.Folder);
     if(!actual.Allowed||actual.Fingerprint!=chosen.Fingerprint||actual.Bytes!=chosen.Bytes||actual.LatestUtc!=chosen.LatestUtc)
       throw new IOException("Zawartość zmieniła się. Odśwież listę: "+chosen.Folder);
     return actual;
   }
   public static string Trash(string target,StorageItem chosen) {
     if(chosen.Area!=Area.Installed)throw new IOException("Tylko zainstalowana wtyczka może trafić do kosza.");
     string root=StorageRoot(target);
     var x=Recheck(root,chosen);
     string from=Path.Combine(ParentFor(root,x.Area),x.Folder);
     string bin=ParentFor(root,Area.Trash);EnsureDirectory(bin);
     string to=Path.Combine(bin,Guid.NewGuid().ToString("N")+" - "+x.Folder);
     Directory.Move(from,to);
     return to;
   }
   public static string Restore(string target,StorageItem chosen) {
     if(chosen.Area!=Area.Trash&&chosen.Area!=Area.Backup)throw new IOException("Wybierz pozycję z kosza lub kopii.");
     string root=StorageRoot(target);var x=Recheck(root,chosen);
     string plugins=ParentFor(root,Area.Installed);EnsureDirectory(plugins);
     string dest=Path.Combine(plugins,SafePart(x.Original));
     if(Directory.Exists(dest)||File.Exists(dest))throw new IOException("Folder już istnieje. Nie nadpisano: "+dest);
     Directory.Move(Path.Combine(ParentFor(root,x.Area),x.Folder),dest);
     return dest;
   }
   public static void Purge(string target,StorageItem chosen) {
     if(chosen.Area!=Area.Trash&&chosen.Area!=Area.Backup&&chosen.Area!=Area.Stage)throw new IOException("Najpierw przenieś wtyczkę do kosza.");
     string root=StorageRoot(target);var x=Recheck(root,chosen);
     // No deletion from VST2 Plugins or from user project/sample directories.
     string path=Path.Combine(ParentFor(root,x.Area),x.Folder);
     Directory.Delete(path,true);
   }
 }
}
