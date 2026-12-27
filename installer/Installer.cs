using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Linq;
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
   TextBox zip=new TextBox(), log=new TextBox();
   ComboBox ip=new ComboBox(), mode=new ComboBox();
   Button discover,connect,driveButton;
   string connectedHost;
   bool IsSsh {get{return mode.SelectedIndex==0;}}
   ComboBox target=new ComboBox();
   Label status=new Label();
   List<Button> actions=new List<Button>();
   bool busy;
   public MainForm(){
     Text="Jerzy MPC Installer 0.4.1";ClientSize=new Size(960,710);MinimumSize=new Size(850,650);BackColor=bg;ForeColor=white;Font=new Font("Segoe UI",10);StartPosition=FormStartPosition.CenterScreen;
     var layout=new TableLayoutPanel{Dock=DockStyle.Fill,Padding=new Padding(24),ColumnCount=3,RowCount=11,BackColor=bg};
     layout.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,138));layout.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100));layout.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,155));
     foreach(int size in new[]{47,34,41,41,41,41,41,38,34})layout.RowStyles.Add(new RowStyle(SizeType.Absolute,size));
     layout.RowStyles.Add(new RowStyle(SizeType.Percent,100));layout.RowStyles.Add(new RowStyle(SizeType.Absolute,32));Controls.Add(layout);
     var heading=new Label{Text="Jerzy MPC Installer",Font=new Font("Segoe UI",23,FontStyle.Bold),ForeColor=accent,Dock=DockStyle.Fill};layout.Controls.Add(heading,0,0);layout.SetColumnSpan(heading,3);
     var intro=new Label{Text="0.4.1  •  SSH bez wpisywania hasła / SMB / SD-USB   •   MPC One G2",Dock=DockStyle.Fill,ForeColor=Color.LightGray};layout.Controls.Add(intro,0,1);layout.SetColumnSpan(intro,3);
     AddLabel(layout,"Połączenie",2);mode.DropDownStyle=ComboBoxStyle.DropDownList;Field(mode);
     mode.Items.AddRange(new object[]{"SSH (domyślne)","SMB (opcjonalne)","Karta SD / USB"});mode.SelectedIndex=0;
     layout.Controls.Add(mode,1,2);
     discover=AddButton(layout,"Szukaj SSH",2,2,()=>SearchSsh());
     AddLabel(layout,"Adres IP MPC",3);ip.DropDownStyle=ComboBoxStyle.DropDown;Field(ip);layout.Controls.Add(ip,1,3);
     connect=AddButton(layout,"Połącz SSH",2,3,()=>ConnectMpc());
     AddLabel(layout,"Nośnik MPC",4);target.DropDownStyle=ComboBoxStyle.DropDown;Field(target);layout.Controls.Add(target,1,4);
     driveButton=AddButton(layout,"Odczytaj dyski",2,4,()=>FindDrives());
     AddLabel(layout,"Pakiet wtyczki",5);Field(zip);layout.Controls.Add(zip,1,5);
     AddButton(layout,"Wybierz ZIP",2,5,()=>PickZip());
     var bar=new FlowLayoutPanel{Dock=DockStyle.Fill,AutoSize=true,WrapContents=false,Margin=new Padding(0)};
     layout.Controls.Add(bar,0,6);layout.SetColumnSpan(bar,3);
     foreach(var pair in new[]{new KeyValuePair<string,Action>("Wybierz folder",PickFolder),new KeyValuePair<string,Action>("Wtyczki i dysk",OpenManager),new KeyValuePair<string,Action>("Zainstaluj",()=>Install(false)),new KeyValuePair<string,Action>("Aktualizuj",()=>Install(true))}) {
       Button b=MakeButton(pair.Key,pair.Value);b.AutoSize=true;b.MinimumSize=new Size(145,32);bar.Controls.Add(b);
     }
     var hint=new Label{Text="SSH: włącz Developer Mode na MPC. SMB jest opcjonalne. Nie zapisujemy haseł.",ForeColor=Color.LightGray,Dock=DockStyle.Fill};layout.Controls.Add(hint,0,7);layout.SetColumnSpan(hint,3);
     status.Text="Gotowy. Kliknij Szukaj SSH lub wpisz IP i Połącz SSH.";status.ForeColor=accent;status.Dock=DockStyle.Fill;layout.Controls.Add(status,0,8);layout.SetColumnSpan(status,3);
     log.Multiline=true;log.ReadOnly=true;log.ScrollBars=ScrollBars.Vertical;log.Dock=DockStyle.Fill;log.BackColor=Color.FromArgb(12,18,23);log.ForeColor=white;log.Font=new Font("Consolas",10);log.BorderStyle=BorderStyle.FixedSingle;layout.Controls.Add(log,0,9);layout.SetColumnSpan(log,3);
     var footer=new Label{Text="Po instalacji zapisz projekt i uruchom MPC ponownie.",ForeColor=Color.LightGray,Dock=DockStyle.Fill,TextAlign=ContentAlignment.MiddleLeft};layout.Controls.Add(footer,0,10);layout.SetColumnSpan(footer,3);
     string bundled=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"Jerzy-FLstoodio-0.14.0-SD.zip");
     if(File.Exists(bundled))zip.Text=bundled;else Write("Pakiet domyślny nie jest obok EXE. Rozpakuj cały ZIP instalatora lub użyj Wybierz ZIP.");
     mode.SelectedIndexChanged+=(s,e)=>{connectedHost=null;target.Items.Clear();target.Text="";ApplyMode();};
     ip.TextChanged+=(s,e)=>{if(connectedHost!=null&&ip.Text.Trim()!=connectedHost){connectedHost=null;if(IsSsh){target.Items.Clear();target.Text="";}}};
     ApplyMode();
     FormClosing+=(s,e)=>{if(busy){e.Cancel=true;MessageBox.Show("Trwa kopiowanie. Poczekaj na zakończenie.",Text);}};
   }
   void AddLabel(TableLayoutPanel p,string t,int row){p.Controls.Add(new Label{Text=t,Dock=DockStyle.Fill,TextAlign=ContentAlignment.MiddleLeft},0,row);}
   void Field(Control t){t.Dock=DockStyle.Fill;t.Margin=new Padding(0,6,8,6);t.Font=Font;}
   Button MakeButton(string t,Action a){var b=new Button{Text=t,FlatStyle=FlatStyle.Flat,BackColor=surface,ForeColor=white,Margin=new Padding(0,3,6,3),Cursor=Cursors.Hand};b.FlatAppearance.BorderColor=Color.FromArgb(75,100,104);b.Click+=(s,e)=>{try{a();}catch(Exception x){Error(x);}};actions.Add(b);return b;}
   Button AddButton(TableLayoutPanel p,string t,int col,int row,Action a){var b=MakeButton(t,a);b.Dock=DockStyle.Fill;p.Controls.Add(b,col,row);return b;}
   void Write(string t){if(InvokeRequired){BeginInvoke(new Action<string>(Write),t);return;}log.AppendText(t+Environment.NewLine);}
   void Error(Exception e){Write("BŁĄD: "+e.Message);status.Text="Operacja nieudana.";MessageBox.Show(this,e.Message,Text,MessageBoxButtons.OK,MessageBoxIcon.Error);}
   async void Run(string label,Action operation,Action done=null){
     if(busy)return;busy=true;foreach(var b in actions)b.Enabled=false;ip.Enabled=zip.Enabled=target.Enabled=mode.Enabled=false;status.Text=label;Write("\r\n"+label);
     try{await Task.Run(operation);if(done!=null)done();status.Text="Zakończono pomyślnie.";}
     catch(Exception e){Error(e);}
     finally{busy=false;ip.Enabled=zip.Enabled=target.Enabled=mode.Enabled=true;foreach(var b in actions)b.Enabled=true;ApplyMode();}
   }
   void ApplyMode(){
     discover.Enabled=!busy&&IsSsh;connect.Enabled=!busy&&mode.SelectedIndex!=2;driveButton.Enabled=!busy&&mode.SelectedIndex!=2;
     ip.Enabled=!busy&&mode.SelectedIndex!=2;
     connect.Text=IsSsh?"Połącz SSH":"Otwórz MPC";
     driveButton.Text=IsSsh?"Odczytaj dyski":"Znajdź udziały";
     target.DropDownStyle=IsSsh?ComboBoxStyle.DropDownList:ComboBoxStyle.DropDown;
     
   }
   void SearchSsh(){
     string[] hosts=null;
     Run("Wyszukiwanie SSH w lokalnej sieci (port 22, maks. 1024 adresy, zakres /24)",()=>{hosts=SshDiscovery.Find();foreach(string h in hosts)Write("SSH: "+h);},()=>{
       ip.Items.Clear();ip.Items.AddRange(hosts);
       if(hosts.Length>0){string old=ip.Text.Trim();ip.SelectedIndex=Array.IndexOf(hosts,old)>=0?Array.IndexOf(hosts,old):0;}
       if(hosts.Length==0)Write("Nie znaleziono SSH. Sprawdź Developer Mode, sieć lub wpisz IP ręcznie.");
       else Write("Znaleziono "+hosts.Length+" adresów z otwartym portem 22. Wybierz IP MPC i kliknij Połącz SSH, aby potwierdzić model.");
     });
   }
   void ConnectSsh(){
     string host=Shares.Server(ip.Text).Substring(2);
     RemoteInfo result=null;connectedHost=null;target.Items.Clear();target.Text="";
     Run("Połączenie SSH "+host,()=>{result=new SshRemote(host).Identify();Write("Potwierdzono: "+result.Model+" | "+result.Architecture);if(!String.IsNullOrWhiteSpace(result.Warning))Write("SSH: "+result.Warning);foreach(var d in result.Drives)Write(d.ToString());},()=>{
       connectedHost=host;
       foreach(var d in result.Drives)if(d.Writable)target.Items.Add(d.Path);
       var preferred=result.Drives.FirstOrDefault(d=>d.Writable&&!d.NoExec);
       if(preferred!=null)target.SelectedItem=preferred.Path;
       else if(target.Items.Count>0)target.SelectedIndex=0;
       else Write("Brak zapisywalnego nośnika.");
     });
   }
   void ConnectMpc(){if(IsSsh){ConnectSsh();return;}string server=Shares.Server(ip.Text);Process.Start("explorer.exe","\""+server+"\"");Write("Otwarty Eksplorator: "+server+". Wprowadź dane z MPC, jeśli Windows poprosi.");}
   void FindDrives(){
     if(IsSsh){ConnectSsh();return;}
     string server=Shares.Server(ip.Text);string[] result=null;Run("Odczyt udziałów "+server,()=>{result=Shares.Discover(server);foreach(string p in result)Write(p);},()=>{
       target.Items.Clear();target.Items.AddRange(result);if(result.Length==1)target.Text=result[0];
       if(result.Length==0)Write("Nie znaleziono udziałów. Otwórz MPC w Eksploratorze i wybierz właściwy folder.");
     });
   }
   void PickFolder(){using(var d=new FolderBrowserDialog()){d.Description="Wybierz katalog główny karty SD / USB albo folder udziału MPC";d.ShowNewFolderButton=false;if(d.ShowDialog(this)==DialogResult.OK){if(IsSsh)mode.SelectedIndex=2;target.Text=d.SelectedPath;}}}
   SshRemote SelectedRemote(){
     if(!IsSsh)return null;
     if(connectedHost==null||connectedHost!=ip.Text.Trim())throw new IOException("Najpierw Połącz SSH z MPC.");
     if(target.SelectedIndex<0)throw new IOException("Wybierz zamontowany dysk MPC.");
     return new SshRemote(connectedHost);
   }
   void PickZip(){using(var d=new OpenFileDialog()){d.Filter="Pakiet MPC (*.zip)|*.zip";if(d.ShowDialog(this)==DialogResult.OK)zip.Text=d.FileName;}}
   void OpenManager(){string dst=target.Text.Trim();if(String.IsNullOrWhiteSpace(dst))throw new IOException("Wybierz nośnik MPC.");var remote=SelectedRemote();using(var manager=new ManagerForm(dst,remote))manager.ShowDialog(this);}
   void Install(bool replace){
     string dst=target.Text.Trim(),path=zip.Text.Trim();
     var remote=SelectedRemote();
     if(!File.Exists(path))throw new IOException("Wybierz istniejący ZIP.");
     if(String.IsNullOrWhiteSpace(dst))throw new IOException("Wybierz nośnik docelowy.");
     if(MessageBox.Show(this,(replace?"Aktualizować z kopią poprzedniej wersji?":"Zainstalować bez nadpisywania?")+"\n\n"+Path.GetFileName(path)+"\n"+dst+"\n\nZatrzymaj transport i zamknij wtyczkę na MPC.",Text,MessageBoxButtons.YesNo,MessageBoxIcon.Question)!=DialogResult.Yes)return;
     Run("Walidacja i instalacja",()=>{using(var p=Core.Read(path)){Write(p.Name+" | "+p.Version+" | "+p.Uid);if(remote!=null)remote.Install(dst,p,replace,Write);else Core.Install(dst,p,replace,Write);Write("Gotowe. Uruchom ponownie MPC po zapisaniu projektu.");}});
   }
 }
 static class Program {
   [STAThread] static void Main(){Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);Application.Run(new MainForm());}
 }
}
