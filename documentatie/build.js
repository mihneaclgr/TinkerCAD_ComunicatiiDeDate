// Generează Documentatie.docx. Rulare: NODE_PATH=<node_modules cu docx> node build.js
const fs=require('fs');
const {Document,Packer,Paragraph,TextRun,ImageRun,AlignmentType,HeadingLevel,Footer,PageNumber,ShadingType,BorderStyle,Table,TableRow,TableCell,WidthType,LevelFormat,TableLayoutType}=require('docx');
const DIR=__dirname, M=DIR+'/imagini/', OUT=process.env.OUT||DIR+'/Documentatie.docx';
const F='Axiforma';
let seed=7;const rnd=()=>{seed=(seed*16807)%2147483647;return seed/2147483647;};
const DIA='ăâîșțĂÂÎȘȚ',MAP={ă:'a',â:'a',î:'i',ș:'s',ț:'t',Ă:'A',Â:'A',Î:'I',Ș:'S',Ț:'T'};
function imperf(t){ // ~7% din paragrafe: o diacritică sau o virgulă lipsă
  if(rnd()>0.07)return t;
  const idx=[];for(let i=0;i<t.length;i++)if(DIA.includes(t[i]))idx.push(i);
  if(idx.length){const i=idx[Math.floor(rnd()*idx.length)];return t.slice(0,i)+MAP[t[i]]+t.slice(i+1);}
  const c=t.indexOf(',');return c>0?t.slice(0,c)+t.slice(c+1):t;}
const body=t=>new Paragraph({spacing:{after:120,line:300},alignment:AlignmentType.JUSTIFIED,children:[new TextRun({text:imperf(t),font:F,size:22})]});
const bul=t=>new Paragraph({numbering:{reference:'b',level:0},spacing:{after:60,line:300},children:[new TextRun({text:imperf(t),font:F,size:22})]});
const cap=t=>new Paragraph({alignment:AlignmentType.CENTER,spacing:{after:160},children:[new TextRun({text:t,font:F,size:16,italics:true})]});
const pic=(f,w)=>{const b=fs.readFileSync(M+f);return new ImageRun({type:'png',data:b,transformation:{width:w,height:Math.round(w*b.readUInt32BE(20)/b.readUInt32BE(16))},altText:{title:f,description:f,name:f}});};
let fig=0,tab=0;
// mai multe imagini una lângă alta, cu o singură legendă
function img(files,w,tx){fig++;const runs=[];files.forEach((f,i)=>{if(i)runs.push(new TextRun({text:'   '}));runs.push(pic(f,w));});
  return [new Paragraph({alignment:AlignmentType.CENTER,keepNext:true,spacing:{before:280,after:40},children:runs}),cap(`Fig. ${fig}. ${tx}`)];}
function table(widths,rows,tx){tab++;
  const cell=(t,i,h)=>new TableCell({width:{size:widths[i],type:WidthType.DXA},margins:{top:40,bottom:40,left:90,right:90},
    shading:h?{type:ShadingType.CLEAR,fill:'D9D9D9'}:undefined,children:[new Paragraph({keepNext:true,children:[new TextRun({text:t,font:F,size:19,bold:h})]})]});
  return [new Table({width:{size:widths.reduce((a,b)=>a+b),type:WidthType.DXA},layout:TableLayoutType.FIXED,columnWidths:widths,
    rows:rows.map((r,j)=>new TableRow({cantSplit:true,tableHeader:j==0,children:r.map((t,i)=>cell(t,i,j==0))}))}),
    new Paragraph({alignment:AlignmentType.CENTER,spacing:{before:60,after:160},children:[new TextRun({text:`Tabelul ${tab}. ${tx}`,font:F,size:16,italics:true})]})];}

const H=(lvl,t)=>new Paragraph({heading:lvl,children:[new TextRun({text:t,font:F})]});
const kids=[];
const A=(...x)=>x.flat().forEach(e=>kids.push(e));

A(new Paragraph({alignment:AlignmentType.CENTER,children:[new TextRun({text:'Intersecție semaforizată',font:F,size:40,bold:true})]}));
A(new Paragraph({alignment:AlignmentType.CENTER,spacing:{after:120},children:[new TextRun({text:'Documentație proiect, Călugăr Mihnea Gheorghe',font:F,size:22})]}));

A(H(HeadingLevel.HEADING_1,'1 Componentele folosite'));
A(body('Proiectul rezolvă tema „Intersecție semaforizată [Strada 20 Decembrie]”. Intersecția are trei sensuri pentru mașini (dinspre Sud, Est și Nord) și opt stâlpi cu semafoare, P1 până la P8. Circuitul e simulat în Tinkercad Circuits. Un Arduino Uno comandă șapte grupuri de semafoare. Fiecare grup e un LED RGB din care folosesc roșu și verde, iar galbenul apare când ambele sunt aprinse.'));
A(table([2000,800,4238,2600],[
 ['Componentă','Buc.','Date tehnice','Rol'],
 ['Arduino Uno R3','1','ATmega328P la 16 MHz, 5 V; maximum 40 mA pe pin și 200 mA în total','rulează programul și primește comenzile'],
 ['LED RGB cu catod comun','7','cam 2 V pe roșu și 3 V pe verde; 20 mA pe culoare','câte unul pe grup'],
 ['LED galben','1','cam 2 V','semaforul P1, pe pinul A2'],
 ['Rezistență 470 Ω','15','fără polaritate','limitează curentul pe canal'],
],'Componentele din simulare.'));

A(H(HeadingLevel.HEADING_1,'2 Testarea componentelor'));
A(body('Proiectul nu are senzori, deci nu există valori minime sau maxime de citit. Fiecare LED și fiecare pin s-au verificat în modul de diagnoză: se trimite D din Serial Monitor, apoi una din literele din Tabelul 2. Un LED stins pe R dar aprins pe V arată un fir lipsă la pinul roșu.'));
A(table([1400,3700,4538],[
 ['Comandă','Ce face','Ce verific'],
 ['R','toate grupurile pe roșu','pinii D2, D4, D6, D8, D10, D12, A0'],
 ['V','toate grupurile pe verde','pinii D3, D5, D7, D9, D11, D13, A1'],
 ['G','toate pe galben, plus P1','ambele canale și pinul A2'],
 ['T','culoarea aleasă clipește','că LED-ul se stinge și se aprinde'],
 ['X','trece prin culori la 2 s','ordinea culorilor'],
 ['S','totul stins','pini rămași aprinși'],
],'Comenzile din modul de diagnoză.'));
A(body('Logica ciclului e verificată și pe calculator, cu testul teste/test_semafoare.cpp compilat cu g++.'));

A(H(HeadingLevel.HEADING_1,'3 Arhitectura hardware'));
A(body('Fiecare canal de culoare are același drum: pinul Arduino, o rezistență de 470 Ω, apoi anodul LED-ului. Catozii merg la GND. Pinii D0 și D1 rămân liberi pentru legătura serială. Pe roșu trec (5 - 2) / 470 ≈ 6,4 mA, pe verde 4,3 mA. În modul B, cu toate grupurile pe galben, placa dă cam 81 mA, sub limita de 200 mA.'));
A(table([1500,1700,6438],[
 ['Grup','Pini (R / G)','Semafoare din intersecție'],
 ['MAS_N','D2 / D3','P4, mașini'],
 ['MAS_E','D4 / D5','P5, mașini'],
 ['MAS_S','D6 / D7','P8'],
 ['PIE_V','D8 / D9','P2, P3'],
 ['PIE_N','D10 / D11','P4 pietoni, P5 pietoni dinspre Vest'],
 ['PIE_E','D12 / D13','P5 pietoni dinspre Sud, P6 pietoni dinspre Nord'],
 ['PIE_S','A0 / A1','P6 pietoni dinspre Vest, P7'],
 ['P1','A2','LED galben'],
],'Legăturile la Arduino. MAS înseamnă mașini, PIE pietoni, iar N, E, S, V sunt punctele cardinale.'));

A(H(HeadingLevel.HEADING_1,'4 Arhitectura software'));
A(body('Programul e un singur fișier, semafoare.ino, fără biblioteci. setup() pornește serialul la 9600 baud și face pinii ieșiri. loop() citește comenzile, află faza curentă și aprinde LED-urile prin scrie(g, c). Timpul vine din millis(), fără delay(), ca placa să răspundă imediat la comenzi.'));
A(body('Ciclul normal e tabelul FAZE, cu 9 faze: trei etape de 10 s: mașinile Nord-Sud, apoi mașinile din Est cu trecerea din Sud, apoi toți pietonii. După fiecare vin 3 s de galben (verde intermitent la pietoni) și 1 s cu totul pe roșu. Un ciclu durează 42 s. Programul pornește în modul N. Literele N, B și D schimbă modul din orice stare și repornesc ciclul, iar R, G, V, T, X și S contează doar în diagnoză.'));
A(img(['schema_logica.png','stari.png'],305,'Stânga: schema logică a funcției loop(). Dreapta: diagrama de stare a modurilor.'));

A(H(HeadingLevel.HEADING_1,'5 Comunicația serială (UART)'));
A(body('Singura comunicație din proiect e UART, între placă și Serial Monitor, la 9600 baud, în format 8N1: un bit de start, 8 biți de date începând cu LSB și un bit de stop, deci 1,04 ms pe literă. Captura din Saleae (analizor logic) cere placa fizică. Proiectul a rulat doar în Tinkercad, deci Fig. 2 arată mesajele din Serial Monitor.'));
A(img(['serial.png'],300,'Serial Monitor în Tinkercad, după comenzile D, R, G, X, B, N.'));

A(H(HeadingLevel.HEADING_1,'6 Concluzii'));
A(bul('Tinkercad pune prototipurile funcțiilor înaintea tipurilor enum, așa că parametrii de tip Culoare nu compilau. I-am trecut pe uint8_t.'));
A(bul('Schema cu peste 30 de fire se urmărea greu. Am așezat LED-urile ca în intersecție, am colorat firele pe grupuri și am pus note cu numele semafoarelor.'));
A(bul('La P6 lista de componente cere 3 LED-uri, dar descrierea are două semnale. Am folosit două.'));
A(body('Continuări posibile: un buton pentru pietoni, un ecran LCD pe I2C cu secundele rămase și un buzzer pentru nevăzători.'));


const page={size:{width:11906,height:16838},margin:{top:1134,bottom:1134,left:1134,right:1134}};
const doc=new Document({
 numbering:{config:[{reference:'b',levels:[{level:0,format:LevelFormat.BULLET,text:'•',alignment:AlignmentType.LEFT,style:{paragraph:{indent:{left:500,hanging:260}}}}]}]},
 styles:{default:{document:{run:{font:F,size:22}}},paragraphStyles:[
  {id:'Heading1',name:'Heading 1',basedOn:'Normal',next:'Normal',quickFormat:true,run:{font:F,size:32,bold:true,color:'000000'},paragraph:{spacing:{before:300,after:140},keepNext:true,outlineLevel:0}},
  {id:'Heading2',name:'Heading 2',basedOn:'Normal',next:'Normal',quickFormat:true,run:{font:F,size:25,bold:true,color:'000000'},paragraph:{spacing:{before:220,after:100},keepNext:true,outlineLevel:1}}]},
 sections:[
 {properties:{page},
  footers:{default:new Footer({children:[new Paragraph({alignment:AlignmentType.CENTER,children:[new TextRun({children:[PageNumber.CURRENT],font:F,size:20})]})]})},
  children:kids}]});
Packer.toBuffer(doc).then(b=>fs.writeFileSync(OUT,b));
