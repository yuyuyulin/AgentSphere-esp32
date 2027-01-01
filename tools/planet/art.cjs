// Original vector artwork for the round display. Coordinates are local to each sprite.
const path = (d, color, stroke="none", w=2) =>
    `<path d="${d}" fill="${color}" stroke="${stroke}" stroke-width="${w}" stroke-linecap="round" stroke-linejoin="round"/>`;
const circle = (x,y,r,c) => `<circle cx="${x}" cy="${y}" r="${r}" fill="${c}"/>`;
const oval = (x,y,w,h,c) => `<ellipse cx="${x}" cy="${y}" rx="${w}" ry="${h}" fill="${c}"/>`;
const box = (x,y,w,h,r,c)=>`<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${r}" fill="${c}"/>`;
const move = (x,y,s,body)=>`<g transform="translate(${x} ${y}) scale(${s})">${body}</g>`;
const pair = (w,body)=>body+`<g transform="translate(${w} 0) scale(-1 1)">${body}</g>`;
const star = (x,y,r,c)=>move(x,y,r/10,path("M0 -11 Q1 -2 10 0 Q1 1 0 11 Q-1 2 -10 0 Q-2 -2 0 -11",c));
const g=name=>'url(#'+name+')';
let defs='';
function grad(name,colors,radial=false){
    const t=radial?'radialGradient':'linearGradient';
    defs+=`<${t} id="${name}" ${radial?'cx="42%" cy="25%" r="78%"':'x2="0" y2="1"'}>`+
    colors.split(' ').map((c,i,a)=>`<stop offset="${i/(a.length-1)}" stop-color="#${c}"/>`).join('')+`</${t}>`;
}
grad('sky','142451 344988 6eb5c7 f8ca91');
grad('wood','b37057 713e45 412641');
grad('wall','144559 19606b 153550');
grad('deck','985250 d48552 6b3445');
grad('rim','ffefa1 eca057 a75436');
grad('fluff','ffffff fff9de f8d998 e69760',true);
grad('aqua','afffe3 53e4c4 139b99 136685',true);
grad('eye','1e1833 352549 915044');
grad('berry','ff9e79 f45250 af2241',true);
grad('blue','cdfcff 66cbff 4768ce',true);
grad('carpet','4eacac 248691 155472');
grad('ink','112c50 123253 153c54');
const ink='#44253a', white='#fffbe0', gold='#ffe69b';
const art={};
function sprite(id,w,h,svg){ art[id]={w,h,svg:`<svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${h}"><defs>${defs}</defs>${svg}</svg>`}; }
const stars=Array.from({length:75},(_,i)=>{
    const x=(i*81+13)%466,y=(i*i*11+i*101)%210;
    return i%8?circle(x,y,0.8+i%3*0.35,'#f5f7ed'):star(x,y,6,gold);
}).join('');
const leaf=path('M3 22Q-1 1 27 0Q25 27 3 22',g('aqua'),'#125567',1.8)+path('M1 26L17 10','none','#176e71');
const planet=circle(34,34,21,g('rim'))+path('M15 32Q32 37 54 29L53 37Q35 45 15 40','#ef9664')+
    '<ellipse cx="34" cy="35" rx="34" ry="7" transform="rotate(-19 34 35)" fill="none" stroke="#ffe8af" stroke-width="4"/>'+star(54,10,5,white);
const windowScene=box(0,0,466,466,0,g('sky'))+stars+move(299,83,1.04,planet)+
    path('M0 209 Q50 139 103 171Q140 142 167 185Q240 209 288 196Q330 150 352 171Q400 136 466 176V280H0','#97d7d0')+
    path('M0 224Q92 158 150 215Q300 242 366 184Q400 176 466 222V276H0','#4eabb1')+
    path('M0 222Q91 204 145 224Q288 259 350 210Q411 209 466 215V300H0','#206681');
const bough=path('M0 0H123Q83 85 106 256H0',g('wall'))+path('M146 -9Q77 114 104 256','none','#33233b',24)+
    path('M146 -9Q77 114 104 256','none',g('rim'),15)+path('M145 -3Q79 110 105 255','none','#ffe899',3)+
    path('M-10 113L85 85M0 132L79 110M0 175L78 159','none','#266973',3);
const pot=pair(75,move(4,0,1.05,leaf)+move(0,23,.88,leaf))+move(21,-20,1.3,leaf)+
    path('M12 32H60L53 63Q36 71 19 63Z',g('rim'),ink,3)+box(8,29,56,12,6,white)+star(36,52,8,white);
const books=[0,1,2,3].map((i)=>box(i*16,i%2*10,15,54-i%2*10,4,['#db6061','#68ccbf','#ffc660','#5c77b6'][i])+box(i*16,18,15,4,1,gold)).join('');
const string=path('M115 78 Q234 105 355 78','none','#a87b5d')+
    [0,1,2,3,4,5,6].map(i=>circle(120+i*38,83+(3-Math.abs(3-i))*4,4,white)).join('');
const lamp=path('M144 22V113','none','#ffd181',3)+box(135,106,18,14,6,'#de9560')+
    circle(144,130,24,'#f6c36c')+circle(144,127,20,'#fff3b6')+star(144,127,12,'#ee9158');
const floor=box(0,259,466,207,0,g('deck'))+
    [0,1,2,3,4,5,6].map(i=>path('M'+(i*77)+' 265 L'+(i*135-170)+' 466','none','#91504b')).join('')+
    path('M0 305H466M0 353H466M0 418H466','none','#874446',3)+
    oval(233,331,191,55,'#662f40')+oval(233,326,192,52,'#edaf5c')+oval(233,325,183,47,g('carpet'))+
    '<ellipse cx="233" cy="325" rx="167" ry="40" fill="none" stroke="#87e4cc" stroke-width="2" stroke-dasharray="6 6"/>';
sprite('Room',466,466,windowScene+string+pair(466,bough)+lamp+box(0,236,466,43,0,g('wood'))+box(0,236,466,6,2,'#f8ba68')+floor+
    move(15,191,.9,pot)+move(390,196,.79,books)+box(8,245,86,11,4,g('rim'))+box(376,238,98,12,5,g('rim'))+
    star(59,285,9,gold)+star(402,280,7,gold));
sprite('Sky',466,466,windowScene+path('M0 303Q86 204 215 267Q388 199 466 301V466H0',g('carpet'))+
    [0,1,2,3,4,5,6,7].map(i=>move(20+i*57,284+i%3*29,.84,leaf)).join(''));
sprite('Panel',466,466,box(0,0,466,466,0,g('ink'))+stars+oval(233,550,340,177,'#214766')+move(46,123,.65,planet));
const ear=path('M48 92Q-8 65 10 18Q17 -1 37 15Q77 51 69 83Z',g('aqua'),'#153950',4)+
    path('M49 78Q14 59 22 27Q51 35 56 73',g('fluff'))+path('M22 17Q30 14 38 25','none',white,4);
const tuft=path('M92 67Q78 48 96 44Q103 42 111 53Q119 36 132 42Q146 47 132 63',g('fluff'),ink,3);
const head=path('M110 49C176 48 195 75 205 115Q220 170 154 178Q110 184 66 178Q0 170 15 115C25 75 44 48 110 49Z',g('fluff'),'#392d41',4)+
    path('M35 96Q51 57 91 59','none','#fff',7)+pair(220,oval(50,135,16,8,'#ffa78d')+oval(46,133,5,2,'#ffc7aa'))+
    path('M84 56Q109 79 138 55Q114 44 84 56',g('aqua'))+star(110,65,10,white);
const paw=oval(69,211,23,15,ink)+oval(69,210,21,13,g('fluff'))+oval(69,212,11,6,'#ffac83');
const arm=path('M56 155Q18 174 39 191Q58 201 76 166',g('fluff'),ink,3);
const tail=path('M140 200Q185 213 210 173Q164 151 140 200',g('aqua'),ink,3);
sprite('Body',220,228,tail+pair(220,arm)+oval(110,175,58,46,ink)+oval(110,175,55,44,g('aqua'))+
    oval(110,194,32,26,g('fluff'))+pair(220,paw)+path('M57 164Q110 182 163 164L147 185Q110 193 73 185Z',g('rim'),ink,3)+
    circle(110,188,10,ink)+circle(110,187,8,'#ffcb45')+star(110,185,5,white));
sprite('Head',220,186,pair(220,ear)+head+tuft);
const skyEar=path('M70 80Q57 23 8 19Q-3 31 15 50Q9 64 33 70Q34 85 70 80',g('blue'),'#213763',4)+star(35,46,12,white);
sprite('SkyHead',220,186,pair(220,skyEar)+head.replace(g('aqua'),g('blue'))+tuft);
const bud=path('M67 80Q0 77 14 13Q79 16 67 80',g('aqua'),'#125567',4)+path('M61 73Q41 47 26 32M47 54L29 51M52 59L50 39','none','#dcffbf',3);
sprite('BudHead',220,186,pair(220,bud)+head+tuft);
const eye=oval(24,19,12,17,'#43293b')+oval(24,18,10,15,g('eye'))+circle(20,12,4.6,'white')+circle(28,21,2.5,'#ffe5cc');
const smile=path('M51 30Q57 37 64 30Q71 37 77 30','none',ink,3.5);
sprite('Face',128,42,pair(128,eye)+smile);
sprite('Joy',128,42,pair(128,path('M13 22Q24 4 35 22','none',ink,5))+path('M53 27Q64 31 75 27Q72 47 59 39Z','#d55461',ink,3));
sprite('Sleep',128,42,pair(128,path('M13 17Q24 28 35 17','none',ink,4))+smile);
sprite('Hat',104,64,path('M21 49Q15 2 50 4Q82 2 85 49',g('rim'),ink,3)+box(4,41,96,16,8,'#ffd565')+star(51,22,12,white));
sprite('Bow',78,46,pair(78,path('M41 22Q0 -21 4 28Q5 57 41 22',g('berry'),ink,3))+circle(39,22,11,g('rim')));
sprite('Wings',286,92,pair(286,path('M64 87Q17 87 17 61Q0 41 14 42Q-1 12 10 5Q63 8 75 78',g('blue'),'#274679',3)+star(31,35,12,white)));
sprite('Leaf',75,48,pair(75,move(3,0,1.3,leaf))+star(37,27,12,gold));
sprite('Pot',76,80,move(0,15,1,pot));
sprite('Spark',22,24,star(11,12,10,'#fff09a'));
sprite('Heart',36,34,path('M18 32Q-6 14 5 5Q12 0 18 10Q25 -1 33 7Q41 15 18 32',g('berry'),white,2));
sprite('Bubble',26,26,circle(13,13,12,white)+circle(13,13,10,g('blue'))+circle(9,9,3,'white'));
sprite('Coin',32,32,circle(16,16,15,'#e58232')+circle(16,15,14,'#ffdb54')+circle(16,15,10,'#f7ab2e')+star(16,15,9,white));
const apple=path('M24 14Q0 3 4 27Q10 51 24 43Q39 51 45 25Q47 6 24 14',g('berry'),ink,2)+
    move(23,1,.52,leaf)+oval(14,21,3,5,white);
const ball=circle(24,24,21,ink)+circle(24,24,19,g('blue'))+
    path('M8 34Q28 32 34 8Q38 10 41 15Q37 35 14 40',white)+star(16,15,7,white);
const bag=path('M15 22V14Q23 -3 33 14V22','none',ink,5)+path('M8 18H40L44 43H4Z',g('rim'),ink,3)+star(24,30,10,white);
const plant=move(20,1,1,leaf)+'<g transform="translate(23 6) scale(-.85 .85)">'+leaf+'</g>'+path('M7 26H41L36 43H13Z',g('rim'),ink,2);
const meal=path('M5 28Q9 -10 35 11Q41 17 43 29Z',g('fluff'),ink,2)+
    path('M3 24H45Q43 47 24 44Q5 45 3 24Z',g('berry'),ink,3)+star(24,33,7,gold);
for(const [name,icon] of Object.entries({Meal:meal,Ball:ball,Garden:plant,Bag:bag,Apple:apple}))sprite(name,48,48,icon);
sprite('Button',72,72,circle(36,38,33,'#542e43')+circle(36,35,33,g('rim'))+circle(36,34,29,g('fluff')));
sprite('Star',25,25,path('M12 1L16 8L24 9L18 15L19 23L12 19L5 23L6 15L1 9L9 8Z','#ffcf4a',white,1.3));
module.exports=art;
