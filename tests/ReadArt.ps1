#Requires -Version 7.3
# Resolve the same local art by number as the renderer. All decoded files remain in memory.
param([string]$Game, [string]$Destination)
$ErrorActionPreference='Stop'
if (!(Test-Path -LiteralPath $Game) -or !$Destination) { throw 'Test-Visual calls this helper with private input/output paths.' }
if (!('RefitLocalArt' -as [type])) {
Add-Type -TypeDefinition @"
using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;
using System.Text;
public static class RefitLocalArt {
    sealed class Archive : IDisposable {
        private FileStream file;
        private BinaryReader reader;
        private Dictionary<string,int[]> files=new Dictionary<string,int[]>(StringComparer.OrdinalIgnoreCase);
        public Archive(string path) {
            file=File.OpenRead(path); reader=new BinaryReader(file);
            file.Position=file.Length-8;
            int length=reader.ReadInt32();
            if (length<=0 || length>file.Length-8) throw new InvalidDataException(path);
            file.Position=file.Length-length-8;
            int count=reader.ReadInt32();
            for(int n=0;n<count;n++) {
                int len=reader.ReadInt32();
                if (len<1 || len>512) throw new InvalidDataException("Invalid archive index");
                string key=Encoding.ASCII.GetString(reader.ReadBytes(len));
                files[key]=new int[]{reader.ReadByte(),reader.ReadInt32(),reader.ReadInt32(),reader.ReadInt32()};
            }
        }
        public byte[] Get(string name) {
            if(!files.TryGetValue(name,out var entry)) return null;
            if(entry[1]<0 || entry[1]>32*1024*1024 || entry[2]<0 || entry[2]>32*1024*1024)
                throw new InvalidDataException(name);
            file.Position=entry[3]; var bytes=reader.ReadBytes(entry[2]);
            if(entry[0]==1) {
                using(var z=new ZLibStream(new MemoryStream(bytes),CompressionMode.Decompress)) {
                    var raw=new byte[entry[1]];
                    z.ReadExactly(raw,0,raw.Length); return raw;
                }
            }
            return bytes;
        }
        public void Dispose() {reader.Dispose(); file.Dispose();}
    }
    public static void Run(string root,string output) {
        using (var master=new Archive(Path.Combine(root,"master.dat")))
        using (var actors=new Archive(Path.Combine(root,"critter.dat")))
        using (var stream=File.Create(output))
        using (var bw=new BinaryWriter(stream)) {
            byte[] resolve(string name) {
                var path=Path.Combine(root,"data",name);
                return File.Exists(path)?File.ReadAllBytes(path):(master.Get(name)??actors.Get(name));
            }
            void emit(int id,byte[] data) {
                if (data==null || data.Length<1) return;
                bw.Write(id);bw.Write(data.Length);bw.Write(data);
            }
            emit(-10,resolve("color.pal"));
            emit(-11,resolve(@"data\holodisk.txt"));
            var itemList=resolve(@"proto\items\items.lst");
            if(itemList!=null)foreach(var entry in Encoding.ASCII.GetString(itemList).Replace("\r","").Split('\n')){
                var name=entry.Trim().Split(' ','\t',',',';')[0];
                if(!name.EndsWith(".pro",StringComparison.OrdinalIgnoreCase) || Path.GetFileName(name)!=name)continue;
                var pro=resolve(@"proto\items\"+name);
                if(pro==null || pro.Length<12 || pro[0]!=0)continue;
                int index=(pro[1]<<16)+(pro[2]<<8)+pro[3];
                emit(-20000-index,pro);
            }
            var types=resolve(@"proto\critters\critters.lst");
            if(types!=null) {
                var entries=Encoding.ASCII.GetString(types).Replace("\r","").Split('\n');
                foreach(var row in entries) {
                    var file=row.Trim().Split(' ','\t',',',';')[0];
                    if(!file.EndsWith(".pro",StringComparison.OrdinalIgnoreCase) || Path.GetFileName(file)!=file)continue;
                    var bytes=resolve(@"proto\critters\"+file);
                    if(bytes==null || bytes.Length<388 || bytes[0]!=1)continue;
                    int id=(1<<24)+(bytes[1]<<16)+(bytes[2]<<8)+bytes[3];
                    emit(-id,bytes);
                }
            }
            for(int i=0;i<=4;i++) emit(-100-i,resolve("font"+i+".aaf"));
            foreach(var folder in new []{"intrface","inven","skilldex","heads","critters","tiles","walls","scenery","items"}) {
                var dir=@"art\"+folder+@"\";
                var raw=resolve(dir+folder+".lst"); if(raw==null) continue;
                var rows=Encoding.ASCII.GetString(raw).Replace("\r","").Split('\n');
                int kind=folder=="intrface"?6:(folder=="inven"?7:(folder=="skilldex"?10:(folder=="critters"?1:4)));
                if(folder=="walls")kind=3;
                if(folder=="scenery")kind=2;
                if(folder=="items")kind=0;
                for(int i=0;i<rows.Length;i++) {
                    var file=rows[i].Trim().Split(' ','\t',',',';')[0];
                    if (file.Length<2 || file.Contains("/") || file.Contains("\\") || file.Contains(":")) continue;
                    if (folder=="heads") {
                        if (i==1 || i==2 || i==8)
                            emit((8<<24)|(4<<16)|(1<<12)|i,resolve(dir+file+"nf1.frm"));
                        continue;
                    }
                    if (folder=="critters") {
                        emit((1<<24)|(64<<16)|i,resolve(dir+file+"na.frm"));
                        file+="aa.frm";
                    }
                    if (i>=4096) break;
                    if (!file.EndsWith(".frm",StringComparison.OrdinalIgnoreCase)) continue;
                    emit((kind<<24)|i,resolve(dir+file));
                }
            }
        }
    }
}
"@
}
[RefitLocalArt]::Run($Game,$Destination)
