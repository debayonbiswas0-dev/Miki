const $=id=>document.getElementById(id);
const API=()=> $('espIp').value.trim().replace(/\/+$/,'');
const moodList=[['happy','😊'],['love','💙'],['sad','😢'],['angry','😠'],['surprised','😮'],['cool','😎'],['excited','🤩'],['shy','☺️'],['confused','😵'],['hungry','🍪'],['tired','🥱'],['cry','😭'],['laugh','😂'],['wink','😉'],['dance','💃'],['proud','😌'],['scared','😨'],['thinking','🤔'],['sick','🤒'],['playful','😜'],['bored','😑'],['wow','🤯'],['normal','🙂'],['sleep','😴']];
const fonts={
 en:[['Inter','Inter'],['Nunito','Nunito'],['Rajdhani','Rajdhani'],['Orbitron','Orbitron'],['Georgia','Georgia'],['Arial','Arial']],
 bn:[['Baloo Da 2','Baloo Da 2'],['Hind Siliguri','Hind Siliguri'],['Noto Sans Bengali','Noto Sans Bengali'],['SolaimanLipi','SolaimanLipi, sans-serif'],['Kalpurush','Kalpurush, sans-serif']]
};
let connected=false;
function setConnection(ok){connected=ok;$('connection').textContent=ok?'● CONNECTED':'● DISCONNECTED';$('connection').className='pill '+(ok?'on':'off');$('statusLine').textContent=ok?'MIKI is connected and ready':'Ready to play with you'}
async function api(path,method='GET',data=null){
 const opts={method,headers:{'Content-Type':'application/json'}};
 if(data)opts.body=JSON.stringify(data);
 const res=await fetch(API()+path,opts);if(!res.ok)throw new Error('HTTP '+res.status);return res.json().catch(()=>({ok:true}));
}
async function connect(){try{await api('/api/connect');const s=await api('/api/status');setConnection(true);if(s.name){$('petName').value=s.name;$('petTitle').textContent=s.name;} }catch(e){setConnection(false);alert('MIKI-এর সঙ্গে সংযোগ হয়নি। IP, Wi-Fi এবং ESP8266 চালু আছে কি না দেখো।')}}
function setTab(tab){document.querySelectorAll('.tab').forEach(b=>b.classList.toggle('active',b.dataset.tab===tab));document.querySelectorAll('.page').forEach(p=>p.classList.toggle('active',p.id===tab))}
document.querySelectorAll('.tab').forEach(b=>b.addEventListener('click',()=>setTab(b.dataset.tab)));
$('connectBtn').addEventListener('click',connect);
$('moods').innerHTML=moodList.map(([m,e])=>`<button class="mood" data-mood="${m}"><b>${e}</b>${m}</button>`).join('');
$('moods').addEventListener('click',async e=>{const b=e.target.closest('[data-mood]');if(!b)return;try{await api('/api/mood','POST',{mood:b.dataset.mood})}catch(err){alert('Connect MIKI first.')}});
document.querySelectorAll('[data-action]').forEach(b=>b.addEventListener('click',async()=>{let a=b.dataset.action;let route={wake:'/api/wake',sleep:'/api/sleep',goodboy:'/api/goodboy',stop:'/api/alarm/stop'}[a];try{await api(route,'POST',a==='goodboy'?{enabled:true}:{});}catch(e){alert('Connect MIKI first.')}}));
function loadFontOptions(){const lang=$('language').value;const sel=$('fontStyle');sel.innerHTML=fonts[lang].map(([label,f])=>`<option value="${f}">${label}</option>`).join('');updatePreview()}
function animationClass(){const map={fade:'anim-fade',type:'anim-type',slide:'anim-slide',bounce:'anim-bounce',blink:'anim-blink',marquee:'anim-marquee',zoom:'anim-zoom',wave:'anim-wave',glow:'anim-glow'};return map[$('animation').value]||''}
function updatePreview(){
 const el=$('textPreview');el.className='text-preview';el.textContent=$('customText').value||' ';el.style.fontFamily=$('fontStyle').value||'Inter';el.style.fontSize=({1:'17px',2:'24px',3:'32px'})[$('fontSize').value];el.style.textAlign=$('alignment').value;
 let cls=animationClass();
 if(!cls && $('scroll').value==='on')cls='anim-marquee';
 if(!cls && $('blink').value==='on')cls='anim-blink';
 if(cls)el.classList.add(cls);
 const duration=({slow:'3.5s',normal:'2s',fast:'1s'})[$('speed').value];el.style.animationDuration=duration;
}
$('language').addEventListener('change',loadFontOptions);
['customText','fontSize','alignment','animation','speed','scroll','blink'].forEach(id=>$(id).addEventListener('input',updatePreview));
$('fontStyle').addEventListener('change',updatePreview);
$('previewBtn').addEventListener('click',()=>{updatePreview();const el=$('textPreview');el.style.animation='none';void el.offsetWidth;el.style.animation='';});
$('sendText').addEventListener('click',async()=>{const text=$('customText').value.trim();if(!text)return alert('Text লিখো');try{await api('/api/text','POST',{text,size:$('fontSize').value==='1'?1:2,center:$('alignment').value==='center'});alert('Text MIKI-র OLED-এ পাঠানো হয়েছে।');}catch(e){alert('Connect MIKI first.')}});
$('saveName').addEventListener('click',async()=>{const name=$('petName').value.trim();if(!name)return alert('Pet name লিখো');try{await api('/api/name','POST',{name});$('petTitle').textContent=name;alert('Pet name saved!')}catch(e){alert('Connect MIKI first.')}});
$('saveAlarm').addEventListener('click',async()=>{const [h,m]=$('alarmTime').value.split(':').map(Number);try{await api('/api/alarm','POST',{enabled:$('alarmEnabled').checked,hour:h,minute:m});alert('Alarm saved!')}catch(e){alert('Connect MIKI first.')}});
loadFontOptions();
if('serviceWorker' in navigator)navigator.serviceWorker.register('./sw.js').catch(()=>{});

// MIKI Menu, OLED mirror and mini games
function renderOled(s={}){
 const name=s.name||$('petName').value||'MIKI';$('oledName').textContent=name.toUpperCase();
 $('oledMood').textContent=(s.mood||'happy').toUpperCase();$('oledLive').textContent=s.connected?'LIVE SYNC':'PREVIEW';
 const face=$('oledFace');face.style.opacity=s.sleeping?'.65':'1';
 const bottom=$('oledBottom');
 if(s.alarmRinging)bottom.textContent='!!! ALARM !!!';
 else if(s.menuActive){$('oledScreen').classList.add('menu-mode');bottom.textContent=['BUTTON GUIDE','SET ALARM','GAME MODE','EXIT'][s.menuIndex||0]+'  >';}
 else {$('oledScreen').classList.remove('menu-mode');bottom.textContent=s.sleeping?'Z Z Z':(s.goodBoy?'GOOD BOY MODE':'HELLO DIPTO!');}
 face.querySelectorAll('i').forEach((eye,i)=>{eye.style.height=s.sleeping?'3px':(s.mood==='surprised'?'21px':'17px');eye.style.borderRadius=s.sleeping?'2px':'50%';});
 face.querySelector('b').style.borderBottomColor=(s.mood==='sad'||s.mood==='angry')?'#ff9c9c':'#8ffff0';
 if(s.menuActive){$('menuPreview').style.borderColor='#57dfff';$('menuPreview').querySelectorAll('span').forEach((el,i)=>el.style.color=i===(s.menuIndex||0)?'#ffffff':'#b9f7ff');}
}
async function syncStatus(){if(!connected)return;try{const s=await api('/api/status');renderOled(s);if(s.alarmEnabled!==undefined){$('alarmEnabled').checked=s.alarmEnabled;$('alarmTime').value=String(s.alarmHour).padStart(2,'0')+':'+String(s.alarmMinute).padStart(2,'0');}}catch(e){setConnection(false)}}
setInterval(syncStatus,2200);
$('openMikiMenu').addEventListener('click',async()=>{try{await api('/api/menu','POST',{action:'open'});await syncStatus()}catch(e){alert('MIKI-র সঙ্গে Connect করো।')}});
$('closeMikiMenu').addEventListener('click',async()=>{try{await api('/api/menu','POST',{action:'close'});await syncStatus()}catch(e){alert('MIKI-র সঙ্গে Connect করো।')}});

let gameTimer=null, gameScore=0;
function gameBox(html){$('gameBox').innerHTML=html;}
function launchGame(game){clearTimeout(gameTimer);gameScore=0;
 if(game==='memory'){
  const vals=['🐾','⭐','💙','🍀','🎈','🌙','🎵','🧸'];let deck=[...vals,...vals].sort(()=>Math.random()-.5),open=[],done=[];
  gameBox('<b>Memory Match</b><p>একই দুইটি ছবি খুঁজে বের করো।</p><div class="game-board" id="memoryBoard">'+deck.map((v,i)=>`<button data-i="${i}">❔</button>`).join('')+'</div><p id="gameScore">Matched: 0 / 8</p>');
  $('memoryBoard').addEventListener('click',e=>{let b=e.target.closest('button');if(!b)return;let i=+b.dataset.i;if(done.includes(i)||open.includes(i)||open.length===2)return;b.textContent=deck[i];open.push(i);if(open.length===2){if(deck[open[0]]===deck[open[1]]){done.push(...open);open=[];$('gameScore').textContent=`Matched: ${done.length/2} / 8`;if(done.length===16)$('gameScore').textContent='You win! 🎉';}else setTimeout(()=>{open.forEach(n=>$('memoryBoard').querySelector(`[data-i="${n}"]`).textContent='❔');open=[]},650)}});
 }else if(game==='tictactoe'){
  let board=Array(9).fill(''),turn='X';gameBox('<b>Tic Tac Toe</b><p>তুমি X, MIKI O।</p><div class="game-board ttt" id="tttBoard">'+board.map((_,i)=>`<button data-i="${i}"></button>`).join('')+'</div><p id="tttStatus">তোমার চাল</p><button class="game-action" id="tttReset">নতুন খেলা</button>');
  const win=b=>[[0,1,2],[3,4,5],[6,7,8],[0,3,6],[1,4,7],[2,5,8],[0,4,8],[2,4,6]].some(a=>a.every(i=>b[i]&&b[i]===b[a[0]]));
  const reset=()=>{board=Array(9).fill('');turn='X';$('tttBoard').querySelectorAll('button').forEach(b=>b.textContent='');$('tttStatus').textContent='তোমার চাল'};
  $('tttReset').onclick=reset;$('tttBoard').onclick=e=>{let b=e.target.closest('button');if(!b||turn!=='X'||board[b.dataset.i])return;let i=+b.dataset.i;board[i]='X';b.textContent='X';if(win(board))return $('tttStatus').textContent='তুমি জিতেছ!';if(board.every(Boolean))return $('tttStatus').textContent='Draw!';turn='O';let opts=board.map((v,i)=>v?null:i).filter(v=>v!==null),j=opts[Math.floor(Math.random()*opts.length)];board[j]='O';$('tttBoard').querySelector(`[data-i="${j}"]`).textContent='O';if(win(board))$('tttStatus').textContent='MIKI জিতেছে!';else if(board.every(Boolean))$('tttStatus').textContent='Draw!';};
 }else if(game==='reaction'){
  gameBox('<b>Reaction Test ⚡</b><p id="reactionText">START চাপো, তারপর সবুজ হলে TAP করো!</p><button id="reactionStart">START</button><button id="reactionTap" disabled>TAP!</button>');let ready=false,started=0;
  $('reactionStart').onclick=()=>{ready=false;$('reactionText').textContent='অপেক্ষা করো...';$('reactionTap').disabled=true;gameTimer=setTimeout(()=>{ready=true;started=performance.now();$('reactionText').textContent='এখনই TAP!';$('reactionTap').disabled=false},1200+Math.random()*2500)};
  $('reactionTap').onclick=()=>{if(!ready){$('reactionText').textContent='খুব তাড়াতাড়ি! আবার চেষ্টা করো।';clearTimeout(gameTimer);return}ready=false;$('reactionText').textContent='সময়: '+Math.round(performance.now()-started)+' ms';$('reactionTap').disabled=true};
 }else if(game==='coin'){
  let score=0;gameBox('<b>Coin Catcher 🪙</b><p>যতবার পারো কয়েন ধরো!</p><button id="coinTap" style="font-size:30px">🪙</button><p id="coinScore">Score: 0</p>');$('coinTap').onclick=()=>{$('coinTap').textContent=['🪙','💰','⭐'][Math.floor(Math.random()*3)];$('coinScore').textContent='Score: '+(++score)};
 }else if(game==='snake'){
  let pos=5,dir=1,food=10,score=0;const draw=()=>{let a=Array(25).fill('·');a[pos]='🟢';a[food]='🍎';$('snakeBoard').innerHTML=a.map((v,i)=>`<button data-i="${i}">${v}</button>`).join('')};gameBox('<b>Snake Mini 🐍</b><p>তীর চিহ্ন চাপো।</p><div class="game-board" id="snakeBoard"></div><div class="actions"><button data-dir="-5">↑</button><button data-dir="-1">←</button><button data-dir="5">↓</button><button data-dir="1">→</button></div><p id="snakeScore">Score: 0</p>');draw();$('gameBox').querySelectorAll('[data-dir]').forEach(b=>b.onclick=()=>{dir=+b.dataset.dir;let n=pos+dir;if(n<0||n>24||(Math.abs(dir)===1&&Math.floor(n/5)!==Math.floor(pos/5)))return;pos=n;if(pos===food){score++;food=Math.floor(Math.random()*25);$('snakeScore').textContent='Score: '+score}draw()});
 }else if(game==='space'){
  let score=0;gameBox('<b>Space Shooter 🚀</b><p>আক্রমণকারীকে ট্যাপ করে ধরো!</p><button id="spaceTarget" style="font-size:32px">👾</button><p id="spaceScore">Score: 0</p>');$('spaceTarget').onclick=()=>{$('spaceTarget').textContent=['👾','🛸','☄️'][Math.floor(Math.random()*3)];$('spaceScore').textContent='Score: '+(++score)};
 }
}
$('gameGrid').addEventListener('click',e=>{let b=e.target.closest('[data-game]');if(b)launchGame(b.dataset.game)});
renderOled();
