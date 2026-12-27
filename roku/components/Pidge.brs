sub init()
 m.top.setFocus(true)
 for each k in ["heading","log","status","roster","clock"]
  m[k]=m.top.findNode(k)
 end for
 m.chats=[{id:"plaza",name:"Lobby"}]
 m.idx=0
 m.offset=0
 m.signup=false
 m.pending=false
 m.busy=false
 m.draft=""
 m.heading.text="Pidge   /   Lobby"
 m.status.text="Connecting..."
 m.clock.observeField("fire","tick")
 m.clock.control="start"
 tick()
end sub
sub tick()
 if not m.busy then post("sync","")
end sub
sub post(op as string, value as string)
 m.busy=true
 m.op=op
 m.job=CreateObject("roSGNode","Poll")
 m.job.body=FormatJson({op:op,to:m.chats[m.idx].id,text:value,name:value,typing:m.top.dialog<>invalid})
 m.job.observeField("reply","received")
 m.job.control="run"
end sub
sub received()
 r=m.job.reply
 m.busy=false
 if r.error<>invalid then
  m.status.text=r.error
  return
 end if
 if m.op="send" then m.draft=""
 m.signup=(r.signup=true)
 if m.signup then
  m.heading.text="Sign in to Pidge"
  m.log.text="Press OK and enter your display name."
  m.status.text="Your device needs approval."
  if r.code<>invalid then m.log.text="Approve this device in Pidge Requests: "+r.code
  return
 end if
 current=m.chats[m.idx].id
 m.chats=[{id:"plaza",name:"Lobby"}]
 m.idx=0
 for each p in r.friends
  if p.status<>"add" then
   if p.id=current then m.idx=m.chats.count()
   m.chats.push(p)
  end if
 end for
 m.messages=r.messages
 m.status.text=r.name
 if r.typing=true then m.status.text="Someone is typing..."
 paint()
end sub
sub paint()
 m.heading.text=m.chats[m.idx].name
 start=int(m.idx/9)*9
 rosterText=""
 for i=start to m.chats.count()-1
  if i>=start+9 then exit for
  marker="    "
  if m.idx=i then marker=">  "
  rosterText+=marker+left(m.chats[i].name,12)+chr(10)
 end for
 m.roster.text=rosterText
 if m.messages=invalid then return
 m.offset=minInt(m.offset,m.messages.count()-1)
 if m.offset<0 then m.offset=0
 body=""
 budget=10
 for i=m.messages.count()-1-m.offset to 0 step -1
  line=m.messages[i].text
  if m.messages[i].kind="photo" then line+=" [Photo]"
  lines=1+int(len(line)/43)
  if lines>budget then exit for
  budget-=lines
  body=line+chr(10)+body
 end for
 if body="" then body="No messages yet"
 m.log.text=body
end sub
function minInt(a as integer,b as integer) as integer
 if a<b then return a
 return b
end function
function onKeyEvent(key as string,press as boolean) as boolean
 if not press then return false
 if key="OK" then
  d=CreateObject("roSGNode","KeyboardDialog")
  d.title="Message "+m.chats[m.idx].name
  if m.signup then d.title="Display name"
  d.text=m.draft
  d.buttons=["Send","Cancel"]
  d.observeField("buttonSelected","finish")
  m.top.dialog=d
  return true
 end if
 if m.signup then return false
 if key="left" or key="right" then
  if key="left" then m.offset+=1 else m.offset-=1
  paint()
  return true
 end if
 if key="up" or key="down" then
  if m.busy or m.draft<>"" then return true
  delta=1
  if key="up" then delta=-1
  n=m.chats.count()
  m.idx=(m.idx+delta+n) mod n
  m.messages=invalid
  m.log.text=""
  m.offset=0
  paint()
  tick()
  return true
 end if
 return false
end function
sub finish()
 d=m.top.dialog
 if d=invalid then return
 if d.buttonSelected=0 then
  m.draft=d.text.trim()
  if m.draft="" then return
  if m.busy then
   m.status.text="Syncing. Press OK again."
   d.close=true
   return
  end if
  if m.signup then
   post("rename",m.draft)
   m.draft=""
  else
   post("send",m.draft)
  end if
 else
  m.draft=""
 end if
 d.close=true
end sub
