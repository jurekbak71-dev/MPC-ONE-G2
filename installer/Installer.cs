using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Net;
using System.Runtime.InteropServices;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace Jerzy {
 static class Shares {
   [StructLayout(LayoutKind.Sequential)] struct Info { public IntPtr Name; public uint Type; public IntPtr Remark; }
   [DllImport("Netapi32.dll",CharSet=CharSet.Unicode)] static extern uint NetShareEnum(string server,uint level,out IntPtr buf,uint max,out uint read,out uint total,ref uint resume);
   [DllImport("Netapi32.dll")] static extern uint NetApiBufferFree(IntPtr buf);
   public static string Server(string text) {
     IPAddress ip; if(!IPAddress.TryParse(text.Trim(),out ip)||ip.AddressFamily!=System.Net.Sockets.AddressFamily.InterNetwork)throw new ArgumentException("Wpisz adres IPv4 z MPC.");
     byte[] b=ip.GetAddressBytes();
     if(!(b[0]==10||b[0]==192&&b[1]==168||b[0]==172&&b[1]>=16&&b[1]<=31||b[0]==169&&b[1]==254))throw new ArgumentException("Wpisz lokalny adres IP MPC.");
     return @"\\"+ip.ToString();
   }
   public static string[] Discover(string server) {
     var items=new List<string>();uint resume=0,rc,read,total;int loops=0;
     do {
       IntPtr buf=IntPtr.Zero;
       try {
         rc=NetShareEnum(server,1,out buf,0xffffffff,out read,out total,ref resume);
         if(rc!=0&&rc!=234)throw new IOException("Nie odczytano udziałów (Windows "+rc+"). Otwórz MPC w Eksploratorze i zaloguj się; możesz także wpisać ścieżkę ręcznie.");
         int size=Marshal.SizeOf(typeof(Info));
         for(int i=0;i<read;i++) {
           Info x=(Info)Marshal.PtrToStructure(IntPtr.Add(buf,i*size),typeof(Info));string n=Marshal.PtrToStringUni(x.Name);
           if((x.Type&0xff)==0&&!n.EndsWith("$"))items.Add(server+"\\"+n);
         }
       } finally {if(buf!=IntPtr.Zero)NetApiBufferFree(buf);}
     }while(rc==234&&++loops<20);
     return items.ToArray();
   }
 }
 class MainForm:Form {
   Color bg=Color.FromArgb(21,27,34),surface=Color.FromArgb(31,40,49),accent=Color.FromArgb(99,215,196),white=Color.FromArgb(235,241,245);
   TextBox ip=new TextBox(), zip=new TextBox(), log=new TextBox();
   ComboBox target=new ComboBox();
   Label status=new Label();
   List<Button> actions=new List<Button>();
   bool busy;
   public MainForm(){
     Text="Jerzy MPC Installer 0.2.0";ClientSize=new Size(880,650);MinimumSize=new Size(810,600);BackColor=bg;ForeColor=white;Font=new Font("Segoe UI",10);StartPosition=FormStartPosition.CenterScreen;
     var layout=new TableLayoutPanel{Dock=DockStyle.Fill,Padding=new Padding(24),ColumnCount=3,RowCount=10,BackColor=bg};
     layout.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,138));layout.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100));layout.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,155));
     foreach(int size in new[]{47,34,41,41,41,41,38,34})layout.RowStyles.Add(new RowStyle(SizeType.Absolute,size));
     layout.RowStyles.Add(new RowStyle(SizeType.Percent,100));layout.RowStyles.Add(new RowStyle(SizeType.Absolute,32));Controls.Add(layout);
     var heading=new Label{Text="Jerzy MPC Installer",Font=new Font("Segoe UI",23,FontStyle.Bold),ForeColor=accent,Dock=DockStyle.Fill};layout.Controls.Add(heading,0,0);layout.SetColumnSpan(heading,3);
     var intro=new Label{Text="0.2.0  •  Wi-Fi / SMB oraz karta SD / USB   •   MPC One G2 / OS 3.11",Dock=DockStyle.Fill,ForeColor=Color.LightGray};layout.Controls.Add(intro,0,1);layout.SetColumnSpan(intro,3);
     AddLabel(layout,"Adres IP MPC",2);Field(ip);layout.Controls.Add(ip,1,2);
     AddButton(layout,"Otwórz MPC",2,2,()=>OpenMpc());
     AddLabel(layout,"Nośnik MPC",3);target.DropDownStyle=ComboBoxStyle.DropDown;target.Dock=DockStyle.Fill;target.Margin=new Padding(0,6,8,6);target.Font=Font;layout.Controls.Add(target,1,3);
     AddButton(layout,"Znajdź udziały",2,3,()=>FindShares());
     AddLabel(layout,"Pakiet wtyczki",4);Field(zip);layout.Controls.Add(zip,1,4);
     AddButton(layout,"Wybierz ZIP",2,4,()=>PickZip());
     var bar=new FlowLayoutPanel{Dock=DockStyle.Fill,AutoSize=true,WrapContents=false,Margin=new Padding(0)};
     layout.Controls.Add(bar,0,5);layout.SetColumnSpan(bar,3);
     foreach(var pair in new[]{new KeyValuePair<string,Action>("Wybierz folder",PickFolder),new KeyValuePair<string,Action>("Sprawdź / lista",ListPlugins),new KeyValuePair<string,Action>("Zainstaluj",()=>Install(false)),new KeyValuePair<string,Action>("Aktualizuj",()=>Install(true))}) {
       Button b=MakeButton(pair.Key,pair.Value);b.AutoSize=true;b.MinimumSize=new Size(145,32);bar.Controls.Add(b);
     }
     var hint=new Label{Text="Włącz Network SMB File Share na MPC. Logowanie odbywa się w Eksploratorze Windows.",ForeColor=Color.LightGray,Dock=DockStyle.Fill};layout.Controls.Add(hint,0,6);layout.SetColumnSpan(hint,3);
     status.Text="Gotowy. Wpisz IP lub wybierz folder nośnika.";status.ForeColor=accent;status.Dock=DockStyle.Fill;layout.Controls.Add(status,0,7);layout.SetColumnSpan(status,3);
     log.Multiline=true;log.ReadOnly=true;log.ScrollBars=ScrollBars.Vertical;log.Dock=DockStyle.Fill;log.BackColor=Color.FromArgb(12,18,23);log.ForeColor=white;log.Font=new Font("Consolas",10);log.BorderStyle=BorderStyle.FixedSingle;layout.Controls.Add(log,0,8);layout.SetColumnSpan(log,3);
     var footer=new Label{Text="Po instalacji zapisz projekt i uruchom MPC ponownie. Nie jest wymagany SSH.",ForeColor=Color.LightGray,Dock=DockStyle.Fill,TextAlign=ContentAlignment.MiddleLeft};layout.Controls.Add(footer,0,9);layout.SetColumnSpan(footer,3);
     string bundled=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"Jerzy-FLstoodio-0.6.0-SD.zip");
     if(File.Exists(bundled))zip.Text=bundled;
     FormClosing+=(s,e)=>{if(busy){e.Cancel=true;MessageBox.Show("Trwa kopiowanie. Poczekaj na zakończenie.",Text);}};
   }
   void AddLabel(TableLayoutPanel p,string t,int row){p.Controls.Add(new Label{Text=t,Dock=DockStyle.Fill,TextAlign=ContentAlignment.MiddleLeft},0,row);}
   void Field(TextBox t){t.Dock=DockStyle.Fill;t.Margin=new Padding(0,6,8,6);t.Font=Font;}
   Button MakeButton(string t,Action a){var b=new Button{Text=t,FlatStyle=FlatStyle.Flat,BackColor=surface,ForeColor=white,Margin=new Padding(0,3,6,3),Cursor=Cursors.Hand};b.FlatAppearance.BorderColor=Color.FromArgb(75,100,104);b.Click+=(s,e)=>{try{a();}catch(Exception x){Error(x);}};actions.Add(b);return b;}
   void AddButton(TableLayoutPanel p,string t,int col,int row,Action a){var b=MakeButton(t,a);b.Dock=DockStyle.Fill;p.Controls.Add(b,col,row);}
   void Write(string t){if(InvokeRequired){BeginInvoke(new Action<string>(Write),t);return;}log.AppendText(t+Environment.NewLine);}
   void Error(Exception e){Write("BŁĄD: "+e.Message);status.Text="Operacja nieudana.";MessageBox.Show(this,e.Message,Text,MessageBoxButtons.OK,MessageBoxIcon.Error);}
   async void Run(string label,Action operation,Action done=null){
     if(busy)return;busy=true;foreach(var b in actions)b.Enabled=false;ip.Enabled=zip.Enabled=target.Enabled=false;status.Text=label;Write("\r\n"+label);
     try{await Task.Run(operation);if(done!=null)done();status.Text="Zakończono pomyślnie.";}
     catch(Exception e){Error(e);}
     finally{busy=false;ip.Enabled=zip.Enabled=target.Enabled=true;foreach(var b in actions)b.Enabled=true;}
   }
   void OpenMpc(){string server=Shares.Server(ip.Text);Process.Start("explorer.exe","\""+server+"\"");Write("Otwarty Eksplorator: "+server+". Wprowadź dane z MPC, jeśli Windows poprosi.");}
   void FindShares(){string server=Shares.Server(ip.Text);string[] result=null;Run("Odczyt udziałów "+server,()=>{result=Shares.Discover(server);foreach(string p in result)Write(p);},()=>{
     target.Items.Clear();target.Items.AddRange(result);if(result.Length==1)target.Text=result[0];
     if(result.Length==0)Write("Nie znaleziono udziałów. Otwórz MPC w Eksploratorze i wybierz właściwy folder.");
   });}
   void PickFolder(){using(var d=new FolderBrowserDialog()){d.Description="Wybierz katalog główny karty SD / USB albo folder udziału MPC";d.ShowNewFolderButton=false;if(d.ShowDialog(this)==DialogResult.OK)target.Text=d.SelectedPath;}}
   void PickZip(){using(var d=new OpenFileDialog()){d.Filter="Pakiet MPC (*.zip)|*.zip";if(d.ShowDialog(this)==DialogResult.OK)zip.Text=d.FileName;}}
   void ListPlugins(){string dst=target.Text.Trim();Run("Sprawdzam nośnik",()=>{Write("Nośnik: "+Core.Root(dst));var list=Core.List(dst);Write("Wtyczki: "+list.Length);foreach(var x in list)Write("  "+x);});}
   void Install(bool replace){
     string dst=target.Text.Trim(),path=zip.Text.Trim();
     if(!File.Exists(path))throw new IOException("Wybierz istniejący ZIP.");
     if(String.IsNullOrWhiteSpace(dst))throw new IOException("Wybierz nośnik docelowy.");
     if(MessageBox.Show(this,(replace?"Aktualizować z kopią poprzedniej wersji?":"Zainstalować bez nadpisywania?")+"\n\n"+Path.GetFileName(path)+"\n"+dst+"\n\nZatrzymaj transport i zamknij wtyczkę na MPC.",Text,MessageBoxButtons.YesNo,MessageBoxIcon.Question)!=DialogResult.Yes)return;
     Run("Walidacja i instalacja",()=>{using(var p=Core.Read(path)){Write(p.Name+" | "+p.Version+" | "+p.Uid);Core.Install(dst,p,replace,Write);Write("Gotowe. Uruchom ponownie MPC po zapisaniu projektu.");}});
   }
 }
 static class Program {
   [STAThread] static void Main(){Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);Application.Run(new MainForm());}
 }
}
