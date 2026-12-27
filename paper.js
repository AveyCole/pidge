(function(){
'use strict';
function el(id){return document.getElementById(id)}
function put(parent,tag,text){var x=document.createElement(tag);x.textContent=text||'';parent.appendChild(x);return x}
function note(s){el('note').textContent=s}
var store={};try{store=window.localStorage;store.paperCheck='1'}catch(e){store={}}
var key=store.paperKey,room='plaza',busy=false,state,signature='',auto=store.paperAuto!=='off',size=Number(store.paperSize)||0,seen={},draft={},log=el('log'),timer;
function api(data,cb){
 var x=new XMLHttpRequest(),done=false;data.ink=true;
 function finish(err,r){if(!done){done=true;cb(err,r)}}
 x.open('POST','api',true);x.timeout=18000;x.setRequestHeader('Content-Type','application/json');
 if(key)x.setRequestHeader('Authorization','Bearer '+key);
 x.onload=function(){if(x.status!==200)return finish(x.status||503);var r;try{r=JSON.parse(x.responseText)}catch(e){return finish(503)}finish(null,r)};
 x.onerror=x.ontimeout=function(){finish(503)};x.send(JSON.stringify(data))
}
function pair(start){
 var secret=store.paperPending;
 if(start){
 if(!window.crypto||!crypto.getRandomValues){note('Secure pairing unavailable in this browser.');return}
 var a=crypto.getRandomValues(new Uint8Array(32));secret='';
 for(var i=0;i<a.length;i++)secret+=('0'+a[i].toString(16)).slice(-2);
 store.paperPending=secret
 }
 el('connect').disabled=true;
 api({op:start?'request':'poll',secret:secret,name:el('name').value.trim(),existing:el('existing').checked},function(err,r){
 if(err){el('connect').disabled=false;note(({404:'No account with that name.',409:'That name is taken.',410:'Request expired.',400:'Check your name.'})[err]||'Check Wi-Fi and try again.');return}
 if(r.approved){key=store.paperKey=secret;delete store.paperPending;open('plaza');return}
 el('help').textContent='Approve code '+r.code+' in Pidge on your other device within 10 minutes.';note('Waiting for approval');setTimeout(function(){pair(false)},4000)
 })
}
el('pair').onsubmit=function(e){e.preventDefault();pair(true)};
function person(id){if(id==='plaza')return 'Lobby';var p=state.people;for(var i=0;i<p.length;i++)if(p[i].id===id)return p[i].name;return 'Unknown'}
function roster(){
 var list=el('list');list.textContent='';
 function add(id,status){var b=put(list,'button',person(id)+(state.latest[id]>(seen[id]||0)?'   • New':'')+'   '+status);b.onclick=function(){if(!busy)open(id)}}
 add('plaza','');state.people.forEach(function(p){if(p.buddy&&p.id!==state.id&&!p.folded)add(p.id,p.status||'')})
}
function open(id){
 draft[room]=el('text').value;room=id;el('text').value=draft[id]||'';signature='';log.textContent='';el('gate').hidden=true;el('refresh').hidden=false;el('app').hidden=false;el('settings').hidden=el('list').hidden=el('new').hidden=true;el('thread').hidden=false;el('people').textContent='Buddies';el('room').textContent=state?person(id):'Lobby';sync(false)
}
function photo(b,id){
 var btn=put(b,'button','View photo');btn.onclick=function(){
 var x=new XMLHttpRequest();btn.disabled=true;x.open('GET','preview/'+encodeURIComponent(id));x.responseType='blob';x.timeout=18000;x.setRequestHeader('Authorization','Bearer '+key);
 x.onerror=x.ontimeout=function(){btn.disabled=false;btn.textContent='Retry photo'};
 x.onload=function(){if(x.status!==200)return x.onerror();var img=put(b,'img');img.alt='Shared photo';var u=URL.createObjectURL(x.response);img.onload=img.onerror=function(){URL.revokeObjectURL(u)};img.src=u;btn.hidden=true};x.send()
 }}
function draw(r,sent){
 state=r;el('room').textContent=person(room);
 if(!el('list').hidden)roster();
 var sig=room+'/'+r.messages.map(function(m){return m.seq}).join(',');
 if(signature===sig)return;
 var bottom=sent||!signature||log.scrollHeight-log.clientHeight-log.scrollTop<32,top=log.scrollTop;
 signature=sig;log.textContent='';
 if(!r.messages.length)put(log,'p','No messages yet.');
 r.messages.forEach(function(m){
 var a=put(log,'article');if(m.author===r.id)a.className='mine';
 var t=new Date(m.stamp*1000);put(a,'small',person(m.author)+'  ·  '+t.toLocaleTimeString([],{hour:'numeric',minute:'2-digit'}));
 var b=put(a,'div',m.body);if(m.kind==='photo')photo(b,m.file);else if(m.file)put(b,'small',m.filename)
 });
 log.scrollTop=bottom?log.scrollHeight:top;el('new').hidden=bottom;if(bottom&&!el('thread').hidden)seen[room]=r.latest[room]||0
}
function schedule(){clearTimeout(timer);if(auto)timer=setTimeout(function(){if(!document.hidden)sync(false);else schedule()},12000)}
function sync(send){
 if(busy||!key)return;var text=el('text').value.trim();if(send&&!text)return;
 busy=true;el('send').disabled=true;
 api({op:send?'send':'sync',to:room,text:send?text:''},function(err,r){
 busy=false;el('send').disabled=false;
 if(err===401){delete store.paperKey;location.reload();return}
 if(err){note(send?'Delivery unconfirmed. Refresh before retrying.':'Offline. Tap Refresh to retry.');schedule();return}
 if(send&&text===el('text').value.trim())el('text').value='';
 draw(r,send);note(r.typing.length?r.typing.join(', ')+' typing…':(auto?'Auto refresh':'Manual refresh')+'   ·   '+person(r.id));schedule()
 })
}
el('write').onsubmit=function(e){e.preventDefault();sync(true)};
el('new').onclick=function(){log.scrollTop=log.scrollHeight;this.hidden=true;seen[room]=state.latest[room]};
el('refresh').onclick=function(){sync(false)};
el('people').onclick=function(){if(!state||busy)return;var show=el('list').hidden;el('list').hidden=!show;el('thread').hidden=show;this.textContent=show?'Back':'Buddies';if(show)roster()};
el('prefs').onclick=function(){el('settings').hidden=!el('settings').hidden};
function style(){log.style.fontSize=[100,115,130][size]+'%';el('auto').textContent=auto?'Auto on':'Auto off'}
el('size').onclick=function(){store.paperSize=size=(size+1)%3;style()};
el('auto').onclick=function(){auto=!auto;store.paperAuto=auto?'on':'off';style();sync(false)};
el('logout').onclick=function(){if(confirm('Sign out on this Kindle?')){delete store.paperKey;location.reload()}};
document.addEventListener('visibilitychange',function(){if(!document.hidden&&auto)sync(false)});
style();note('');if(key)open('plaza');else if(store.paperPending)pair(false);
})();
