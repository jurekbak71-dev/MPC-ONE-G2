using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace JerzyTransfer {
 public sealed class FileManager:Form {
   readonly Color bg=Color.FromArgb(21,27,34),surface=Color.FromArgb(29,40,47),ink=Color.FromArgb(235,245,248),accent=Color.FromArgb(94,219,190);
   readonly TextBox ip=new TextBox(),address=new TextBox();
   readonly ListView files=new ListView();
   readonly Label status=new Label(),device=new Label();
   readonly ProgressBar progress=new ProgressBar();
   readonly List<Button> actions=new List<Button>();
   Button connect,up,home,refresh,media,storage,nvme;
   Remote remote; bool busy;string current="/";
   public FileManager(){
     Text="Jerzy MPC Transfer 0.5.0";ClientSize=new Size(850,590);MinimumSize=new Size(760,495);BackColor=bg;ForeColor=ink;Font=new Font("Segoe UI",11);StartPosition=FormStartPosition.CenterScreen;
     var layout=new TableLayoutPanel{Dock=DockStyle.Fill,Padding=new Padding(16),ColumnCount=1,RowCount=7,BackColor=bg};
     foreach(int height in new[]{46,44,43,42})layout.RowStyles.Add(new RowStyle(SizeType.Absolute,height));
     layout.RowStyles.Add(new RowStyle(SizeType.Percent,100));layout.RowStyles.Add(new RowStyle(SizeType.Absolute,49));layout.RowStyles.Add(new RowStyle(SizeType.Absolute,43));
     Controls.Add(layout);
     var top=new TableLayoutPanel{ColumnCount=2,Dock=DockStyle.Fill,Margin=new Padding(0)};top.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,55));top.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,45));
     top.Controls.Add(new Label{Text="Jerzy MPC Transfer",Font=new Font("Segoe UI",23,FontStyle.Bold),ForeColor=accent,Dock=DockStyle.Fill,TextAlign=ContentAlignment.MiddleLeft},0,0);
     device.Text="Niepołączony";device.ForeColor=Color.LightGray;device.TextAlign=ContentAlignment.MiddleRight;device.Dock=DockStyle.Fill;top.Controls.Add(device,1,0);layout.Controls.Add(top,0,0);
     var row=new TableLayoutPanel{Dock=DockStyle.Fill,ColumnCount=3,Margin=new Padding(0)};row.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,92));row.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100));row.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,146));
     row.Controls.Add(new Label{Text="Adres MPC",TextAlign=ContentAlignment.MiddleLeft,Dock=DockStyle.Fill},0,0);ip.Dock=DockStyle.Fill;ip.Font=new Font("Segoe UI",13);ip.Text="192.168.100.32";ip.Margin=new Padding(0,5,8,5);row.Controls.Add(ip,1,0);
     connect=Button("Połącz",Connect,false);connect.Dock=DockStyle.Fill;row.Controls.Add(connect,2,0);layout.Controls.Add(row,0,1);
     var nav=new TableLayoutPanel{ColumnCount=5,Dock=DockStyle.Fill,Margin=new Padding(0)};foreach(int width in new[]{58,58})nav.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,width));nav.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100));nav.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,105));nav.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,115));
     home=Button("/",()=>Browse("/"));nav.Controls.Add(home,0,0);up=Button("↑",()=>Browse(Paths.Parent(current)));nav.Controls.Add(up,1,0);
     address.Text="/";address.Dock=DockStyle.Fill;address.Font=new Font("Segoe UI",12);address.Margin=new Padding(0,5,6,5);nav.Controls.Add(address,2,0);
     var go=Button("Przejdź",()=>Browse(address.Text));nav.Controls.Add(go,3,0);refresh=Button("Odśwież",()=>Browse(current));nav.Controls.Add(refresh,4,0);layout.Controls.Add(nav,0,2);
     var quick=new FlowLayoutPanel{Dock=DockStyle.Fill,Margin=new Padding(0),WrapContents=false};
     storage=Button("Pamięć MPC",()=>Browse("/storage"));media=Button("SD / USB",()=>Browse("/media"));nvme=Button("NVMe",()=>Browse("/nvme"));
     foreach(var b in new[]{storage,media,nvme}){b.Width=140;quick.Controls.Add(b);}
     layout.Controls.Add(quick,0,3);
     files.Dock=DockStyle.Fill;files.View=View.Details;files.FullRowSelect=true;files.MultiSelect=false;files.HideSelection=false;files.AllowDrop=true;files.BackColor=surface;files.ForeColor=ink;files.BorderStyle=BorderStyle.FixedSingle;files.Columns.Add("Nazwa",550);files.Columns.Add("Typ",150);layout.Controls.Add(files,0,4);
     var bar=new FlowLayoutPanel{Dock=DockStyle.Fill,Margin=new Padding(0),WrapContents=false};
     foreach(var pair in new[]{new KeyValuePair<string,Action>("Wyślij pliki",PickFiles),new KeyValuePair<string,Action>("Wyślij folder",PickFolder),new KeyValuePair<string,Action>("Pobierz",Download),new KeyValuePair<string,Action>("Wtyczka ZIP",Install),new KeyValuePair<string,Action>("Nowy folder",NewFolder),new KeyValuePair<string,Action>("Usuń",Delete)}){
       var b=Button(pair.Key,pair.Value);b.AutoSize=true;b.MinimumSize=new Size(108,40);bar.Controls.Add(b);
     }
     layout.Controls.Add(bar,0,5);
     var foot=new TableLayoutPanel{Dock=DockStyle.Fill,ColumnCount=2,Margin=new Padding(0)};foot.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100));foot.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,100));status.Text="Wpisz adres IP i kliknij Połącz.";status.Dock=DockStyle.Fill;status.TextAlign=ContentAlignment.MiddleLeft;status.ForeColor=accent;foot.Controls.Add(status,0,0);
     progress.Dock=DockStyle.Fill;progress.Style=ProgressBarStyle.Marquee;progress.MarqueeAnimationSpeed=25;progress.Visible=false;foot.Controls.Add(progress,1,0);layout.Controls.Add(foot,0,6);
     files.DoubleClick+=(s,e)=>Open();files.KeyDown+=(s,e)=>{if(e.KeyCode==Keys.Enter)Open();if(e.KeyCode==Keys.Back)Browse(Paths.Parent(current));if(e.KeyCode==Keys.F2)Rename();if(e.KeyCode==Keys.Delete)Delete();};address.KeyDown+=(s,e)=>{if(e.KeyCode==Keys.Enter){e.SuppressKeyPress=true;Browse(address.Text);}};ip.KeyDown+=(s,e)=>{if(e.KeyCode==Keys.Enter){e.SuppressKeyPress=true;Connect();}};
     files.DragEnter+=(s,e)=>{e.Effect=!busy&&remote!=null&&e.Data.GetDataPresent(DataFormats.FileDrop)?DragDropEffects.Copy:DragDropEffects.None;};files.DragDrop+=(s,e)=>{if(!busy&&remote!=null){var a=e.Data.GetData(DataFormats.FileDrop) as string[];if(a!=null)Send(a);}};
     ip.TextChanged+=(s,e)=>{if(remote!=null){remote=null;files.Items.Clear();device.Text="Niepołączony";UpdateButtons();}};
     FormClosing+=(s,e)=>{if(busy){e.Cancel=true;MessageBox.Show(this,"Poczekaj na zakończenie kopiowania.");}};UpdateButtons();
   }
   Button Button(string name,Action act,bool needs=true){
     var b=new Button{Text=name,AutoSize=false,Height=37,FlatStyle=FlatStyle.Flat,BackColor=surface,ForeColor=ink,Margin=new Padding(0,3,6,3),Cursor=Cursors.Hand};
     b.FlatAppearance.BorderColor=Color.FromArgb(71,112,113);b.Click+=(s,e)=>{try{act();}catch(Exception x){Error(x);}};if(needs)actions.Add(b);return b;
   }
   void UpdateButtons(){bool ok=!busy&&remote!=null;foreach(var b in actions)b.Enabled=ok;connect.Enabled=!busy;ip.Enabled=!busy;address.Enabled=ok;files.Enabled=ok;progress.Visible=busy;}
   void Error(Exception e){status.Text="Operacja nieudana — "+e.Message.Split('\n')[0];MessageBox.Show(this,e.Message,Text,MessageBoxButtons.OK,MessageBoxIcon.Error);}
   async void Run(string label,Action work,Action completed){
     if(busy)return;busy=true;status.Text=label;UpdateButtons();
     try{await Task.Run(work);if(completed!=null)completed();}
     catch(Exception e){Error(e);}
     finally{busy=false;UpdateButtons();}
   }
   void ShowList(string path,List<Entry> items){
     current=path;address.Text=path;files.BeginUpdate();try{files.Items.Clear();foreach(var e in items){var item=new ListViewItem(e.Name);item.SubItems.Add(e.Directory?(e.Link?"Folder (link)":"Folder"):e.Kind=="F"?"Plik":"Inny");item.Tag=e;files.Items.Add(item);}}finally{files.EndUpdate();}status.Text=items.Count+" elementów | Przeciągnij pliki tutaj, aby wysłać.";
   }
   void Connect(){
     string host=Paths.Ip(ip.Text);var r=new Remote(host);string info=null;List<Entry> list=null;remote=null;device.Text="Łączenie…";files.Items.Clear();
     Run("Łączenie z "+host+"…",()=>{info=r.Connect();list=r.List("/");},()=>{remote=r;device.Text="SSH • "+host+(String.IsNullOrEmpty(info)?"":" • "+info);ShowList("/",list);});
   }
   void Browse(string p){
     if(remote==null||busy)return;p=Paths.Remote(p);List<Entry> list=null;var r=remote;
     Run("Odczyt "+p+"…",()=>list=r.List(p),()=>ShowList(p,list));
   }
   Entry Selection(){return files.SelectedItems.Count==1?(Entry)files.SelectedItems[0].Tag:null;}
   void Open(){var e=Selection();if(e!=null&&e.Directory)Browse(Paths.Child(current,e.Name));}
   void Send(string[] paths){
     if(remote==null||busy||paths.Length==0)return;var r=remote;string target=current;
     if(MessageBox.Show(this,"Wyślij "+paths.Length+" elementów do:\n"+ip.Text+" : "+target+"\n\nBez nadpisywania istniejących plików.",Text,MessageBoxButtons.OKCancel)!=DialogResult.OK)return;
     List<Entry> list=null;Run("Wysyłanie do "+target+"…",()=>{foreach(var p in paths){r.Upload(target,p);}list=r.List(target);},()=>{ShowList(target,list);status.Text="Wysłano "+paths.Length+" elementów.";} );
   }
   void PickFiles(){using(var d=new OpenFileDialog{Multiselect=true,Title="Wybierz pliki do MPC"})if(d.ShowDialog(this)==DialogResult.OK)Send(d.FileNames);}
   void PickFolder(){using(var d=new FolderBrowserDialog{Description="Wybierz folder do MPC"})if(d.ShowDialog(this)==DialogResult.OK)Send(new[]{d.SelectedPath});}
   void Download(){var e=Selection();if(remote==null||e==null||busy)return;using(var d=new FolderBrowserDialog{Description="Gdzie zapisać na komputerze?"})if(d.ShowDialog(this)==DialogResult.OK){string dest=d.SelectedPath;var r=remote;string folder=current;Run("Pobieranie "+e.Name+"…",()=>r.Download(folder,e,dest),()=>status.Text="Pobrano: "+e.Name);}}
   void Install(){if(remote==null||busy)return;using(var d=new OpenFileDialog{Filter="Pakiet ZIP|*.zip",Title="Wybierz ZIP wtyczki"})if(d.ShowDialog(this)==DialogResult.OK){
     string path=d.FileName,target=current;var r=remote;List<Entry> list=null;
     if(MessageBox.Show(this,"Rozpakuj wtyczkę do VST2 Plugins w:\n"+target+"\n\nZatrzymaj MPC. Istniejące wtyczki nie zostaną nadpisane.",Text,MessageBoxButtons.OKCancel)!=DialogResult.OK)return;
     Run("Instalowanie "+Path.GetFileName(path)+"…",()=>{r.InstallZip(target,path);list=r.List(target);},()=>{ShowList(target,list);status.Text="Wysłano wtyczkę. Uruchom ponownie MPC po zapisaniu projektu.";});
   }}
   string Ask(string title,string initial=""){using(var f=new Form{Text=title,ClientSize=new Size(400,110),StartPosition=FormStartPosition.CenterParent,FormBorderStyle=FormBorderStyle.FixedDialog,MaximizeBox=false,MinimizeBox=false}){
     var field=new TextBox{Text=initial,Left=12,Top=12,Width=375};f.Controls.Add(field);var yes=new Button{Text="OK",DialogResult=DialogResult.OK,Left=220,Top=58,Width=80};var no=new Button{Text="Anuluj",DialogResult=DialogResult.Cancel,Left=307,Top=58,Width=80};f.Controls.Add(yes);f.Controls.Add(no);f.AcceptButton=yes;f.CancelButton=no;return f.ShowDialog(this)==DialogResult.OK?field.Text:null;
   }}
   void NewFolder(){if(remote==null||busy)return;string name=Ask("Nazwa nowego folderu");if(name==null)return;var r=remote;string target=current;List<Entry> list=null;Run("Tworzenie folderu…",()=>{r.MakeFolder(target,name);list=r.List(target);},()=>ShowList(target,list));}
   void Rename(){var e=Selection();if(remote==null||busy||e==null)return;string name=Ask("Nowa nazwa",e.Name);if(name==null||name==e.Name)return;var r=remote;string target=current;List<Entry> list=null;Run("Zmiana nazwy…",()=>{r.Rename(target,e,name);list=r.List(target);},()=>ShowList(target,list));}
   void Delete(){var e=Selection();if(remote==null||busy||e==null)return;if(MessageBox.Show(this,"Trwale usunąć "+(e.Directory?"folder i jego zawartość":"plik")+"?\n"+Paths.Child(current,e.Name),Text,MessageBoxButtons.YesNo,MessageBoxIcon.Warning,MessageBoxDefaultButton.Button2)!=DialogResult.Yes)return;
     var r=remote;string target=current;List<Entry> list=null;Run("Usuwanie…",()=>{r.Delete(target,e);list=r.List(target);},()=>ShowList(target,list));}
   [STAThread] public static void Main(){Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);Application.Run(new FileManager());}
 }
}
