using System;
using System.IO;
using System.IO.Compression;
using System.Linq;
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
      if(args.Length==0){using(var form=new MainForm())Assert(form.Text.Contains("0.2.0"),"WinForms startup construction");}
      Console.WriteLine("TOTAL "+checks+" PASS");
    } finally {Directory.Delete(temp,true);}
  }
 }
}
