using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace Jerzy {
 sealed class ManagerForm:Form {
   readonly string target;
   readonly SshRemote remote;
   readonly Color bg=Color.FromArgb(21,27,34),surface=Color.FromArgb(31,40,49),accent=Color.FromArgb(99,215,196),white=Color.FromArgb(235,241,245);
   readonly ListView list=new ListView();
   readonly Label summary=new Label(),status=new Label(),selected=new Label();
   readonly TextBox filter=new TextBox(), log=new TextBox();
   readonly ComboBox area=new ComboBox();
   readonly Button refresh=new Button(),trash=new Button(),restore=new Button(),purge=new Button();
   StorageReport report;bool busy;int sortColumn=3;bool descending;
   public ManagerForm(string target,SshRemote remote=null) {
     this.target=target;this.remote=remote;
     Text="Jerzy MPC Installer 0.4.1 • Menedżer wtyczek i dysku";
     ClientSize=new Size(1110,740);MinimumSize=new Size(870,620);BackColor=bg;ForeColor=white;Font=new Font("Segoe UI",10);StartPosition=FormStartPosition.CenterParent;
     var lay=new TableLayoutPanel{Dock=DockStyle.Fill,Padding=new Padding(20),ColumnCount=1,RowCount=8};
     foreach(int n in new[]{40,30,45,43})lay.RowStyles.Add(new RowStyle(SizeType.Absolute,n));
     lay.RowStyles.Add(new RowStyle(SizeType.Percent,100));lay.RowStyles.Add(new RowStyle(SizeType.Absolute,42));lay.RowStyles.Add(new RowStyle(SizeType.Absolute,100));lay.RowStyles.Add(new RowStyle(SizeType.Absolute,35));
     Controls.Add(lay);
     lay.Controls.Add(new Label{Text="Wtyczki i dysk",Dock=DockStyle.Fill,Font=new Font("Segoe UI",22,FontStyle.Bold),ForeColor=accent},0,0);
     lay.Controls.Add(new Label{Text="Nośnik: "+target,AutoEllipsis=true,Dock=DockStyle.Fill,ForeColor=white},0,1);
     summary.Dock=DockStyle.Fill;summary.Text="Odczyt pojemności i katalogów instalatora…";summary.ForeColor=accent;lay.Controls.Add(summary,0,2);
     var filters=new FlowLayoutPanel{Dock=DockStyle.Fill,WrapContents=false,Margin=new Padding(0)};
     filters.Controls.Add(new Label{Text="Pokaż",AutoSize=true,Margin=new Padding(0,9,8,4)});
     area.DropDownStyle=ComboBoxStyle.DropDownList;area.Width=170;area.Items.AddRange(new object[]{"Wszystko","Zainstalowane","Kosz","Kopie zapasowe","Tymczasowe"});area.SelectedIndex=0;
     area.Margin=new Padding(0,5,12,4);filters.Controls.Add(area);
     filters.Controls.Add(new Label{Text="Szukaj",AutoSize=true,Margin=new Padding(0,9,8,4)});
     filter.Width=230;filter.Margin=new Padding(0,5,12,4);filters.Controls.Add(filter);
     Setup(refresh,"Odśwież",()=>RefreshDisk());filters.Controls.Add(refresh);lay.Controls.Add(filters,0,3);
     list.Dock=DockStyle.Fill;list.View=View.Details;list.FullRowSelect=true;list.GridLines=true;list.HideSelection=false;list.MultiSelect=true;
     list.BackColor=Color.FromArgb(12,18,23);list.ForeColor=white;
     list.Columns.Add("Nazwa",235);list.Columns.Add("Wersja",88);list.Columns.Add("UID / typ",100);list.Columns.Add("Miejsce",125);list.Columns.Add("Rozmiar",105,HorizontalAlignment.Right);list.Columns.Add("Stan / katalog",370);
     list.ShowItemToolTips=true;lay.Controls.Add(list,0,4);
     var bar=new FlowLayoutPanel{Dock=DockStyle.Fill,WrapContents=false,Margin=new Padding(0)};
     Setup(trash,"Usuń do kosza",()=>Act(0));Setup(restore,"Przywróć",()=>Act(1));Setup(purge,"Usuń trwale",()=>Act(2));
     purge.ForeColor=Color.FromArgb(255,154,145);
     bar.Controls.Add(trash);bar.Controls.Add(restore);bar.Controls.Add(purge);
     selected.AutoSize=true;selected.Margin=new Padding(8,10,0,0);bar.Controls.Add(selected);lay.Controls.Add(bar,0,5);
     log.Dock=DockStyle.Fill;log.Multiline=true;log.ReadOnly=true;log.ScrollBars=ScrollBars.Vertical;log.BackColor=surface;log.ForeColor=white;lay.Controls.Add(log,0,6);
     status.Dock=DockStyle.Fill;status.AutoEllipsis=true;status.ForeColor=accent;status.Text="Kosz nie zwalnia miejsca. Trwałe usunięcie wymaga potwierdzenia.";lay.Controls.Add(status,0,7);
     list.ColumnClick+=(s,e)=>{descending=sortColumn==e.Column?!descending:e.Column==4;sortColumn=e.Column;ShowRows();};
     list.SelectedIndexChanged+=(s,e)=>EnableActions();area.SelectedIndexChanged+=(s,e)=>ShowRows();filter.TextChanged+=(s,e)=>ShowRows();
     Shown+=(s,e)=>RefreshDisk();
     FormClosing+=(s,e)=>{if(busy){e.Cancel=true;MessageBox.Show(this,"Poczekaj na zakończenie operacji.",Text);}};
     EnableActions();
   }
   void Setup(Button b,string title,Action handler) {
     b.Text=title;b.AutoSize=true;b.MinimumSize=new Size(135,32);b.Margin=new Padding(0,4,8,4);b.FlatStyle=FlatStyle.Flat;b.BackColor=surface;b.ForeColor=white;
     b.Click+=(s,e)=>{try{handler();}catch(Exception x){MessageBox.Show(this,x.Message,Text,MessageBoxButtons.OK,MessageBoxIcon.Error);}};
   }
   static string SizeText(double b) {
     string[] unit={"B","KB","MB","GB","TB","PB"};int n=0;
     while(b>=1024&&n<unit.Length-1){b/=1024;n++;}
     return b.ToString(n==0?"0":"0.0")+" "+unit[n];
   }
   static string AreaText(Area a) {
     switch(a){case Area.Installed:return "Wtyczki";case Area.Trash:return "Kosz";case Area.Backup:return "Kopie";default:return "Tymczasowe";}
   }
   IEnumerable<StorageItem> Sorted() {
     var items=report.Items.AsEnumerable();
     IOrderedEnumerable<StorageItem> sorted;
     var cmp=StringComparer.CurrentCultureIgnoreCase;
     switch(sortColumn){
       case 0:sorted=descending?items.OrderByDescending(x=>x.Name,cmp):items.OrderBy(x=>x.Name,cmp);break;
       case 1:sorted=descending?items.OrderByDescending(x=>x.Version,cmp):items.OrderBy(x=>x.Version,cmp);break;
       case 2:sorted=descending?items.OrderByDescending(x=>x.Uid,cmp):items.OrderBy(x=>x.Uid,cmp);break;
       case 4:sorted=descending?items.OrderByDescending(x=>x.Bytes):items.OrderBy(x=>x.Bytes);break;
       case 5:sorted=descending?items.OrderByDescending(x=>x.Folder,cmp):items.OrderBy(x=>x.Folder,cmp);break;
       default:sorted=descending?items.OrderByDescending(x=>x.Area):items.OrderBy(x=>x.Area);break;
     }
     return sorted.ThenBy(x=>x.Name,cmp).ThenBy(x=>x.Folder,cmp);
   }
   void ShowRows() {
     list.BeginUpdate();list.Items.Clear();
     if(report!=null) {
       string q=filter.Text.Trim();
       foreach(var i in Sorted()) {
         if(area.SelectedIndex>0&&(int)i.Area!=area.SelectedIndex-1)continue;
         if(q.Length>0&&(i.Name+" "+i.Version+" "+i.Uid+" "+i.Folder).IndexOf(q,StringComparison.CurrentCultureIgnoreCase)<0)continue;
         var row=new ListViewItem(i.Name);row.Tag=i;row.SubItems.Add(i.Version);row.SubItems.Add(i.Uid+" "+i.Kind);row.SubItems.Add(AreaText(i.Area));
         row.SubItems.Add(i.Bytes<0?"—":SizeText(i.Bytes));row.SubItems.Add((i.Allowed?"":i.Note+" • ")+i.Folder);
         row.ToolTipText=i.Note+"\n"+i.Folder; if(!i.Allowed)row.ForeColor=Color.Silver;list.Items.Add(row);
       }
     }
     list.EndUpdate();EnableActions();
   }
   StorageItem[] Selected(){return list.SelectedItems.Cast<ListViewItem>().Select(row=>(StorageItem)row.Tag).ToArray();}
   void EnableActions() {
     var items=Selected();bool ok=!busy&&items.Length>0&&items.All(x=>x.Allowed);
     trash.Enabled=ok&&items.All(x=>x.Area==Area.Installed);
     restore.Enabled=ok&&items.All(x=>x.Area==Area.Trash||x.Area==Area.Backup);
     purge.Enabled=ok&&items.All(x=>x.Area!=Area.Installed);
     refresh.Enabled=area.Enabled=filter.Enabled=!busy;
     list.Enabled=!busy;
     selected.Text=items.Length+" zazn. / "+SizeText(items.Where(x=>x.Bytes>=0).Sum(x=>(double)x.Bytes));
   }
   void Write(string s){log.AppendText(s+Environment.NewLine);}
   void ShowReport(StorageReport r) {
     report=r;
     string capacity=r.CapacityKnown?SizeText(r.Free)+" wolne z "+SizeText(r.Total):"Pojemność niedostępna";
     double installed=r.Items.Where(x=>x.Area==Area.Installed&&x.Bytes>=0).Sum(x=>(double)x.Bytes);
     double cleanup=r.Items.Where(x=>x.Area!=Area.Installed&&x.Allowed).Sum(x=>(double)x.Bytes);
     summary.Text=capacity+"  |  Wtyczki: "+SizeText(installed)+"  |  Do odzyskania: "+SizeText(cleanup);
     foreach(string w in r.Warnings)Write("UWAGA: "+w);
     ShowRows();
   }
   async void RefreshDisk() {
     if(busy)return;busy=true;EnableActions();status.Text="Odczyt nośnika…";
     try{ShowReport(await Task.Run(()=>(remote==null?Core.Scan(target):remote.Scan(target))));status.Text="Zaznacz pozycje, aby nimi zarządzać.";}
     catch(Exception e){report=null;ShowRows();Write("BŁĄD: "+e.Message);status.Text="Nie udało się odczytać nośnika.";}
     finally{busy=false;EnableActions();}
   }
   async void Act(int mode) {
     if(busy||report==null)return;
     var items=Selected();if(items.Length==0)return;
     if(!items.All(x=>x.Allowed&&(mode==0?x.Area==Area.Installed:mode==1?x.Area==Area.Trash||x.Area==Area.Backup:x.Area!=Area.Installed)))return;
     string names=String.Join("\n",items.Take(12).Select(x=>x.Name+" "+x.Version+" ["+AreaText(x.Area)+"]"));
     if(items.Length>12)names+="\n… i "+(items.Length-12)+" kolejnych";
     string title=mode==0?"Przenieść do kosza?":mode==1?"Przywrócić wtyczki?":"Trwale usunąć zaznaczone dane?";
     string detail=mode==0?"Wtyczki przestaną być widoczne po restarcie MPC. Możesz je przywrócić. Miejsce nie zostanie jeszcze zwolnione.":mode==1?"Nie nadpiszemy istniejącej wtyczki.":"Ta operacja jest nieodwracalna. Usuwamy tylko zaznaczone kopie, kosz lub stare katalogi tymczasowe.";
     if(MessageBox.Show(this,title+"\n\n"+names+"\n\n"+detail+"\n\nNośnik: "+report.Root+"\nZapisz projekt i zamknij wtyczki na MPC.",Text,MessageBoxButtons.YesNo,MessageBoxIcon.Warning,MessageBoxDefaultButton.Button2)!=DialogResult.Yes)return;
     busy=true;EnableActions();status.Text="Operacja w toku…";
     string root=report.Root;var messages=new List<string>();int success=0,failed=0;
     try {
       await Task.Run(()=>{
         foreach(var item in items) {
           try {
             if(remote!=null)messages.Add("SSH OK: "+remote.Manage(root,item,mode));
             else if(mode==0)messages.Add("KOSZ: "+Core.Trash(root,item));
             else if(mode==1)messages.Add("PRZYWRÓCONO: "+Core.Restore(root,item));
             else {Core.Purge(root,item);messages.Add("USUNIĘTO: "+item.Folder);}
             success++;
           } catch(Exception e){failed++;messages.Add("BŁĄD: "+item.Folder+" — "+e.Message);}
         }
       });
       foreach(string m in messages)Write(m);
       ShowReport(await Task.Run(()=>(remote==null?Core.Scan(root):remote.Scan(root))));
       status.Text="Wykonano: "+success+" | błędy: "+failed+(mode==2?"":" | Uruchom MPC ponownie po zapisaniu projektu.");
     }catch(Exception e){report=null;ShowRows();Write("BŁĄD ODCZYTU: "+e.Message);status.Text="Wykonano: "+success+" | błędy: "+failed+" | odśwież listę.";}
     finally{busy=false;EnableActions();}
   }
 }
}
