import type {Hero,City} from '../contracts';
export const heroes:Hero[]=[
{id:'im',name:'Iron Man',cost:28,power:96,skills:['Vuelo','Tecnología','Energía']},
{id:'ca',name:'Captain America',cost:18,power:82,skills:['Combate','Defensa']},
{id:'th',name:'Thor',cost:30,power:98,skills:['Vuelo','Fuerza','Combate','Energía']},
{id:'hk',name:'Hulk',cost:26,power:94,skills:['Fuerza','Combate']},
{id:'bw',name:'Black Widow',cost:12,power:68,skills:['Tecnología','Sigilo','Combate']},
{id:'sm',name:'Spider-Man',cost:17,power:85,skills:['Fuerza','Sigilo']},
{id:'ds',name:'Doctor Strange',cost:29,power:97,skills:['Vuelo','Magia','Curación','Energía']},
{id:'bp',name:'Black Panther',cost:16,power:80,skills:['Tecnología','Sigilo','Defensa']}];
export const cities:City[]=[{id:'ny',name:'Nueva York',x:150,y:125},{id:'lo',name:'Londres',x:330,y:85},{id:'ca',name:'El Cairo',x:395,y:170},{id:'mu',name:'Mumbai',x:510,y:190},{id:'to',name:'Tokio',x:650,y:125},{id:'sy',name:'Sídney',x:650,y:320},{id:'ri',name:'Río',x:240,y:290}];
export const skills=['Vuelo','Fuerza','Tecnología','Magia','Sigilo','Combate','Curación','Energía','Defensa'];
