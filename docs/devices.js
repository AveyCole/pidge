const repo='https://github.com/AveyCole/pidge',download=repo+'/releases/latest/download/',guide=repo+'#host-on-a-pi-or-pc';
const q=s=>document.querySelector(s);
const art={
 pc:'M3 4h18v12H3z M12 16v4m-4 0h8',
 phone:'M8 2h8q2 0 2 2v16q0 2-2 2H8q-2 0-2-2V4q0-2 2-2z M11 19h2',
 pad:'M4 5h16q2 0 2 3v8q0 3-2 3H4q-2 0-2-3V8q0-3 2-3z M8 8h8v8H8z M4 11h2m-1-1v2m13 1h.2m1.6-2h.2',
 wii:'M8 2h8v20H8z M10 7h4m-2-2v4m0 3h.1M12 17h.1m0 2h.1',
 ds:'M4 3h16v8H4z M3 13h18v8H3z M8 15h8v4H8z M5 17h1m12 0h.1',
 tv:'M2 5h20v13H2z M8 21l1-3m7 3-1-3',
 book:'M4 3h16v18H4z M7 7h10M7 10h10M7 13h7m-3 5h2',
 globe:'M22 12A10 10 0 1 1 2 12a10 10 0 1 1 20 0 M2 12h20M12 2q-9 10 0 20q9-10 0-20',
 server:'M3 4h18v7H3z M3 13h18v7H3z M6 7.5h1m-1 9h1'
};
const login='Submit once. Match the code with the host for your first sign-in, or with your signed-in device for another login. Leave Pidge open while it checks. If an approved name still has no signed-in device, choose Link an existing account once and have the host check the new code.';
const host='Enter the server hostname from your invitation. Leave out https:// and /pidge/.';
const kit='Pidge-Server.zip';
const data=[
 ['windows','Windows','pc','Pidge.exe','Windows desktop','Run Pidge.exe. When updating, close the previous copy first.',host,login],
 ['android','Android','phone','Pidge-Android.apk','Phone and tablet','Open the APK on your device. If prompted, allow your browser or file manager to install it.',host,login],
 ['retroid','Retroid Pocket G2','pad','Pidge-G2.apk','Landscape · Gamepad controls','Open the G2 APK on your handheld and install Pidge.',host,login,'Press X to write and Start to send. L and R scroll the chat.'],
 ['web','Web & iPad Home','globe',null,'Browser · No installation','Ask the host for the server hostname.','Visit https://YOUR_HOST/pidge/ in your browser. For the iPad home view use /pidge/home.html instead.',login],
 ['wii','Wii','wii','Pidge-Wii.zip','Homebrew Channel','Merge the apps folder from the Wii ZIP and the generated apps folder onto your SD card. Keep your existing friends.dat if updating.','Launch Pidge in the Homebrew Channel. Press + inside chat for Messenger tools.'],
 ['3ds','Nintendo 3DS','ds','Pidge-3DS.zip','Homebrew Launcher or CIA','Extract the ZIP at the SD root. Merge the generated 3ds folder into the same location.','Launch the 3DSX in Homebrew Launcher or install the included CIA.'],
 ['dsi','Nintendo DSi XL','ds','Pidge.nds','Homebrew · Text chat preview','Place Pidge.nds, pidge-host.txt and pidge-public.key at the SD root. Keep the key private.','Launch Pidge with your homebrew launcher. Use a compatible Wi-Fi network.'],
 ['vita','PS Vita','pad','Pidge.vpk','VitaShell · Text chat preview','Copy the generated PidgeCommunity folder into ux0:data/ on your Vita.','Install the VPK with VitaShell and open Pidge.'],
 ['roku','Roku','tv',kit,'Developer mode · Text chat preview','In Roku developer mode, sideload dist/roku/Pidge-Roku.zip.','Press OK to type and use Up and Down to change conversations.'],
 ['kindle','Kindle','book','Pidge-KOReader.zip','Pidge Paper · KOReader required','Copy the generated pidgepaper.koplugin folder into koreader/plugins.','Restart KOReader and open Pidge Paper. For a stock Kindle, try https://YOUR_HOST/pidge/paper in the browser instead.'],
 ['apple','Mac & iPad','pc',kit,'Apple Silicon and iPad · Source only','Open the generated Xcode project on your Mac. Choose your own signing team and bundle IDs.','Build and run on your Mac or connected iPad.'],
 ['server','Pi or PC server','server',kit,'Self-hosted · Python 3.11 or newer','Extract the server kit to its own folder. Follow the host guide to install dependencies and start the server.','Claim your first account on the host. Keep first.txt private.','Set up HTTPS before inviting friends. Use Invite a friend to share your public hostname and download instructions.']
];
const prepared=['wii','3ds','dsi','vita','roku','kindle','apple'];
function glyph(id){return '<svg aria-hidden="true" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linejoin="round" stroke-linecap="round"><path d="'+art[id]+'"/></svg>'}
for(const [i,[key,name,icon]] of data.entries()){
 if([0,4,11].includes(i))q('nav').insertAdjacentHTML('beforeend','<small>'+({0:'Computer & mobile',4:'More devices',11:'Host'})[i]+'</small>');
 const item=document.createElement('button');item.className='tab';item.id='tab-'+key;item.innerHTML=glyph(icon)+name;item.onclick=()=>location.hash=key;q('nav').append(item);
 q('#mobile').add(new Option(name,key))
}
q('#mobile').onchange=e=>location.hash=e.target.value;
function render(){
 const [key,name,icon,file,desc,...steps]=data.find(row=>row[0]===location.hash.slice(1))||data[/Android/.test(navigator.userAgent)?1:0];
 for(const b of document.querySelectorAll('.tab'))b.setAttribute('aria-current',String(b.id==='tab-'+key));
 q('#mobile').value=key;
 let actions=file?'<a class="pill" href="'+download+file+'">'+(file===kit?'Download server kit':'Download '+file)+' <span>↓</span></a>':'';
 if(prepared.includes(key)){
  const separate=file!==kit&&key!=='kindle';
  if(separate)actions+='<a class="plain" href="'+download+kit+'">Get setup kit ↓</a>';
  steps.unshift('On a computer with Python 3, '+(separate?'extract the setup kit':'extract the ZIP')+'. In that folder, replace chat.example.org with your server hostname and run <code>python prepare.py chat.example.org '+key+'</code>Use the files in dist/'+key+'. Prepare a separate folder for each device.');
  steps.push(login)
 }
 if(key==='server')actions+='<a class="plain" href="'+guide+'">Host guide →</a>';
 q('#detail').innerHTML='<div class="buddy"><div class="face">'+glyph(icon)+'</div><div><h2>'+name+'</h2><div class="meta">'+desc+'</div></div></div><div class="actions">'+actions+'</div><ol class="steps">'+steps.map((s,i)=>'<li><span>'+(i+1)+'</span><div>'+s+'</div></li>').join('')+'</ol>'+
 (key==='server'?'':'<details><summary>Where do I get a server address?</summary>Ask the person who invited you for the hostname. Each group runs its own Pidge server. You can also <a href="#server">host one yourself</a>.</details>');
}
window.onhashchange=render;render();
function compose(){
 const field=q('#hostname'),raw=field.value.trim();
 const domain=raw.toLowerCase().replace(/^https:\/\//,'').replace(/(?:\/pidge)?\/?$/,'');
 const valid=/^[\x21-\x7e]+$/.test(raw)&&!/(^|\.)xn--/.test(domain)&&domain.length<=120&&/^([a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?\.)+[a-z]{2,63}$/.test(domain);
 field.setCustomValidity(raw&&!valid?'Enter a hostname without a port, access code or custom path.':'');
 q('#serverNote').textContent=valid?'Included in email: '+domain:raw?'Use just the hostname or Pidge HTTPS address.':'Leave blank to send just the setup guide.';
 const text=valid?'Come chat with me on Pidge!\n\nChoose your device at https://aveycole.github.io/pidge/\n\nServer hostname: '+domain+'\n\nPick a display name and request access. Let me know when you see the approval code so we can check it together.':'';
 q('#preview').value=text;q('#copy').disabled=!valid;
 q('#feedback').textContent=valid?'Share this directly with your friend.':'Enter a server address above to copy instructions.';
 return valid?domain:'';
}
q('#hostname').oninput=compose;
{
const letter=q('#letter'),guide=q('#guide'),result=q('#result'),recipient=q('#recipient'),sendGuide=q('#sendGuide'),consent=q('#consent');
function openGuide(){
 if(letter.open)return;
 compose();letter.showModal();recipient.focus();
}
q('#invite').onclick=openGuide;
q('#copy').onclick=async()=>{try{await navigator.clipboard.writeText(q('#preview').value);q('#feedback').textContent='Instructions copied.'}catch{q('#preview').select();q('#feedback').textContent='Select Copy to copy the instructions.'}};
guide.oninput=()=>{result.textContent=''};
guide.onsubmit=async event=>{
 event.preventDefault();
 if(sendGuide.disabled||!guide.reportValidity())return;
 const email=recipient.value.trim(),server=compose();
 if(!guide.reportValidity())return;
 result.className='';result.textContent='Sending…';
 q('#hostname').disabled=recipient.disabled=consent.disabled=sendGuide.disabled=true;
 const timer=new AbortController(),limit=setTimeout(()=>timer.abort(),50000);
 try{
  const response=await fetch('https://pidge-invites.pages.dev/guide',{
   method:'POST',headers:{'Content-Type':'application/json'},credentials:'omit',
   redirect:'error',signal:timer.signal,body:JSON.stringify({email,server})
  });
  if(response.status===202&&(await response.json()).accepted===true){
   recipient.value='';consent.checked=false;result.className='ok';result.textContent=server?'Guide sent with '+server+'.':'Guide sent. Share your server address separately.';
  }else{
   result.textContent=({400:'Check the email and server address.',429:'Sending limit reached. Please wait or copy the instructions below.'})[response.status]||'Couldn’t confirm sending. Check before retrying or copy the instructions below.';
  }
 }catch{result.textContent='Couldn’t confirm sending. Check before retrying or copy the instructions below.'}
 finally{clearTimeout(limit);q('#hostname').disabled=recipient.disabled=consent.disabled=sendGuide.disabled=false;if(!letter.open){guide.reset();compose()}}
};
letter.addEventListener('close',()=>{if(!sendGuide.disabled){guide.reset();compose();result.textContent=''}});
window.addEventListener('hashchange',()=>{if(location.hash==='#invite')openGuide()});
if(location.hash==='#invite')openGuide();
}
