local Widget = require("ui/widget/container/widgetcontainer")
local UI = require("ui/uimanager")
local Buttons = require("ui/widget/buttondialog")
local Input = require("ui/widget/inputdialog")
local Info = require("ui/widget/infomessage")
local Viewer = require("ui/widget/textviewer")
local json = require("json")
local Paper = Widget:extend{name="pidgepaper",is_doc_only=false}
local endpoint="https://pidge.example.invalid/pidge/api"
local function info(text) UI:show(Info:new{text=text}) end
local function menu(title,items)
    local box
    local rows={}
    for _,item in ipairs(items) do
        local fn=item[2]
        rows[#rows+1]={{text=item[1],callback=function() UI:close(box);fn() end}}
    end
    box=Buttons:new{title=title,buttons=rows}
    UI:show(box)
end
local function ask(title,value,action)
    local box
    box=Input:new{title=title,input=value or "",buttons={{
        {text="Cancel",callback=function() UI:close(box) end},
        {text="Continue",callback=function()
            local s=box:getInputText()
            if s:match("%S") then UI:close(box);action(s) end
        end}
    }}}
    UI:show(box);box:onShowKeyboard()
end
local function save(key,value)
    if value~=nil then G_reader_settings:saveSetting(key,value) else G_reader_settings:delSetting(key) end
    G_reader_settings:flush()
end
local function quote(s)
    return '"'..s:gsub('\\','\\\\'):gsub('"','\\"'):gsub('\n','\\n'):gsub('\r','\\r')..'"'
end
function Paper:api(payload)
    payload.ink=true
    local token=G_reader_settings:readSetting("pidgecommunity_pidge.example.invalid_key")
    local tmp=os.tmpname()
    if not tmp or not tmp:match("^/tmp/[%w_.%-]+$") then info("Temporary storage unavailable.");return end
    -- URL is fixed. Credentials and JSON travel over stdin, never shell arguments.
    local p=io.popen("umask 077; curl -q -sS --proto '=https' --max-time 12 --connect-timeout 5 --config - 2>/dev/null","w")
    if not p then os.remove(tmp);info("curl unavailable.");return end
    p:write("url = "..quote(endpoint).."\noutput = "..quote(tmp).."\nheader = \"Content-Type: application/json\"\n")
    if token then p:write("header = "..quote("Authorization: Bearer "..token).."\n") end
    p:write("data-binary = "..quote(json.encode(payload)).."\n");p:close()
    local f=io.open(tmp,"rb")
    local raw=f and f:read("*a") or ""
    if f then f:close() end
    os.remove(tmp)
    local ok,r=pcall(json.decode,raw)
    if ok and type(r)=="table" then return r end
    info(raw=="" and "Check Wi-Fi, curl and trusted certificates." or "Request declined. Check your name or link this device again.")
end
function Paper:pair(name,fresh)
    local secret=G_reader_settings:readSetting("pidgecommunity_pidge.example.invalid_pending")
    if name then
        local f=io.open("/dev/urandom","rb")
        if not f then info("Cannot start secure pairing.");return end
        local bytes=f:read(32);f:close()
        if not bytes or #bytes~=32 then return end
        secret=bytes:gsub(".",function(c) return string.format("%02x",c:byte()) end)
    end
    local r=self:api{op=name and "request" or "poll",existing=not fresh,name=name,secret=secret}
    if not r then return end
    if r.approved then
        save("pidgecommunity_pidge.example.invalid_key",secret);save("pidgecommunity_pidge.example.invalid_pending",nil);self:home()
    elseif r.code then
        save("pidgecommunity_pidge.example.invalid_pending",secret)
        menu("Approve "..r.code.." in Pidge",{{"Check approval",function() self:pair() end},{"Later",function() end}})
    end
end

local Container=require("ui/widget/container/inputcontainer")

local Range=require("ui/gesturerange")
local Font=require("ui/font")
local Label=require("ui/widget/textwidget")
local Paragraph=require("ui/widget/textboxwidget")
local BB=require("ffi/blitbuffer")
local ffiUtil=require("ffi/util")
local Screen=require("device").screen
local Ink=Container:extend{covers_fullscreen=true,modal=false}
local function px(n) return math.floor(Screen:scaleBySize(n)) end
local function nameOf(state,id)
    if id=="plaza" then return "Lobby" end
    for _,p in ipairs(state.people or {}) do if p.id==id then return p.name end end
    return "Pidge"
end
local function fetch(path,token,payload,photo)
    local dest=endpoint
    if photo then
        if not photo:match("^[0-9a-f]+$") or #photo~=32 then return end
        dest=endpoint:gsub("/api$","/preview/"..photo)
    end
    local p=io.popen("umask 077; curl -q -fsS --proto '=https' --max-time 14 --connect-timeout 6 --max-filesize 4194304 --config - 2>/dev/null","w")
    if not p then return end
    p:write("url = "..quote(dest).."\noutput = "..quote(path).."\nheader = "..quote("Authorization: Bearer "..token).."\n")
    if not photo then p:write("header = \"Content-Type: application/json\"\ndata-binary = "..quote(json.encode(payload)).."\n") end
    p:close()
end
function Ink:init()
    self.dimen=Screen:getSize()
    self.ges_events={InkTap={Range:new{ges="tap",range=self.dimen}},InkSwipe={Range:new{ges="swipe",range=self.dimen}}}
    self.size=G_reader_settings:readSetting("paper_size") or 1
    self.auto=G_reader_settings:readSetting("paper_auto")~=false
    self.hits={};self.seen={};self.drafts={};self.state={};self.room="plaza"
    self.status="Opening Lobby…"
    self.refresh=function()
        if self.dead or not self.auto then return end
        if UI:getTopmostVisibleWidget()==self and not self.busy then self:request() else self:later() end
    end
end
function Ink:later()
    UI:unschedule(self.refresh)
    if not self.dead and self.auto then UI:scheduleIn(12,self.refresh) end
end
function Ink:redraw()
    if not self.dead then UI:setDirty(self,"ui",self.dimen) end
end
function Ink:request(text,photo)
    if self.busy or self.dead then return end
    local tmp=os.tmpname()
    if not tmp or not tmp:match("^/tmp/[%w_.%-]+$") then self.status="Temporary storage unavailable";self:redraw();return end
    UI:unschedule(self.refresh)
    local token=G_reader_settings:readSetting("pidgecommunity_pidge.example.invalid_key")
    local q={ink=true,op=text and "send" or "sync",to=self.room,text=text}
    local pid=ffiUtil.runInSubProcess(function() fetch(tmp,token,q,photo) end)
    if not pid then os.remove(tmp);self.status="Refresh unavailable";self:redraw();self:later();return end
    self.busy=true;self.sending=text~=nil
    if text or photo then self.status=text and "Sending…" or "Loading photo…";self:redraw() end
    local function poll()
        if not ffiUtil.isSubProcessDone(pid) then UI:scheduleIn(.2,poll);return end
        local f=io.open(tmp,"rb")
        local raw=f and f:read("*a") or ""
        if f then f:close() end
        os.remove(tmp)
        self.busy=false;self.sending=false
        if self.dead then return end
        local changed=false
        local status=""
        if photo then
            local ok,img=pcall(function() return require("ui/renderimage"):renderImageData(raw,#raw,false) end)
            if ok and img and UI:getTopmostVisibleWidget()==self then
                UI:show(require("ui/widget/imageviewer"):new{image=img,image_disposable=true})
            else
                if ok and img and img.free then img:free() end
                status="Photo unavailable. Tap to retry."
            end
        else
            local ok,r=pcall(json.decode,raw)
            if ok and type(r)=="table" and r.messages and r.people then
                local sig={self.room}
                for _,m in ipairs(r.messages) do sig[#sig+1]=tostring(m.seq) end
                local rev=table.concat(sig,":")
                changed=self.revision~=rev
                self.revision=rev
                self.state=r
                if text then self.drafts[self.room]=nil;self.anchor=nil end
                if not self.anchor then self.seen[self.room]=r.latest[self.room] or 0 end
                if r.typing and #r.typing>0 then status=table.concat(r.typing,", ").." typing…" end
                local unread=0
                for id,n in pairs(r.latest) do if id~=self.room and n>(self.seen[id] or 0) then unread=unread+1 end end
                changed=changed or self.unread~=unread;self.unread=unread
            else
                status=text and "Unconfirmed. Check before resending." or "Offline · tap Refresh to retry"
            end
        end
        if changed or status~=self.status then self.status=status;self:redraw() end
        if self.queued then local msg=self.queued;self.queued=nil;self:request(msg);return end
        if self.nextRoom then local id=self.nextRoom;self.nextRoom=nil;self:go(id);return end
        self:later()
    end
    UI:scheduleIn(.2,poll)
end
function Ink:onCloseWidget()
    self.dead=true;UI:unschedule(self.refresh)
end
function Ink:go(id)
    if self.busy then self.nextRoom=id;return end
    self.room=id;self.anchor=nil;self.revision=nil;self.state.messages={}
    self.status="Opening…";self:redraw();self:request()
end
function Ink:buddies(page)
    page=page or 0
    local items={}
    local function add(id,name,detail)
        local unread=((self.state.latest or {})[id] or 0)>(self.seen[id] or 0)
        table.insert(items,{name..(unread and "   • New" or "")..detail,function() self:go(id) end})
    end
    add("plaza","Lobby","")
    local count=0
    for _,p in ipairs(self.state.people or {}) do
        if p.buddy and not p.folded and p.id~=self.state.id then
            if math.floor(count/5)==page then add(p.id,p.name,"    "..p.status) end
            count=count+1
        end
    end
    if count>5 then table.insert(items,{"More buddies",function() self:buddies((page+1)%math.ceil(count/5)) end}) end
    menu("Pidge Paper   /   Buddies",items)
end
function Ink:settings()
    menu("Reading settings",{
        {"Text size   ·   "..({"Small","Medium","Large"})[self.size],function()
            self.size=self.size%3+1;save("paper_size",self.size);self:redraw()
        end},
        {self.auto and "Auto refresh   ·   On" or "Auto refresh   ·   Off",function()
            self.auto=not self.auto;save("paper_auto",self.auto);self:later();self:redraw()
        end},
        {"Sign out",function() menu("Forget this login?",{{"Sign out",function()
            save("pidgecommunity_pidge.example.invalid_key",nil);UI:close(self)
        end},{"Cancel",function()end}}) end}
    })
end
function Ink:compose()
    if self.sending or self.queued then info("Still sending your last message.");return end
    local box
    local id=self.room
    box=Input:new{title="Reply to "..nameOf(self.state,id),input_hint="Write a message…",input=self.drafts[id] or "",buttons={{
        {text="Keep draft",callback=function() self.drafts[id]=box:getInputText();UI:close(box);self:redraw() end},
        {text="Send",is_enter_default=true,callback=function()
            local s=box:getInputText()
            if not s:match("%S") then return end
            if select(2,s:gsub("[^\128-\191]",""))>800 then info("Please use 800 characters or fewer.");return end
            self.drafts[id]=s;UI:close(box)
            if self.busy then
                self.queued=s;self.status="Sending…";self:redraw()
            else self:request(s) end
        end}
    }}}
    UI:show(box);box:onShowKeyboard()
end
function Ink:older()
    if self.olderSeq then self.anchor=self.olderSeq;self:redraw() end
end
function Ink:latest()
    self.anchor=nil;self.seen[self.room]=(self.state.latest or {})[self.room] or 0;self:redraw()
end
function Ink:onInkSwipe(_,g)
    if g.direction=="south" or g.direction=="east" then self:older() else self:latest() end
    return true
end
function Ink:onInkTap(_,g)
    for _,a in ipairs(self.hits) do
        if g.pos.x>=a[1] and g.pos.x<a[1]+a[3] and g.pos.y>=a[2] and g.pos.y<a[2]+a[4] then
            a[5]();break
        end
    end
    return true
end

function Ink:paintTo(bb,x,y)
    local w,h=self.dimen.w,self.dimen.h
    local pad=px(9)
    local gap=px(6)
    local bar=px(41)
    local line=math.max(1,px(1))
    local black,white,shade=BB.COLOR_BLACK,BB.COLOR_WHITE,BB.COLOR_GRAY_E
    self.hits={}
    local function touch(l,t,width,height,fn)
        table.insert(self.hits,{l+x,t+y,width,height,fn})
    end
    local function label(s,l,t,width,height,size,bold,align,ink)
        local a=Label:new{text=s,face=Font:getFace("cfont",size),bold=bold or false,max_width=width,fgcolor=ink or black}
        local dim=a:getSize()
        local shift=align=="left" and 0 or align=="right" and width-dim.w or (width-dim.w)/2
        a:paintTo(bb,x+l+math.floor(shift),y+t+math.floor((height-dim.h)/2));a:free()
    end
    local function rect(l,t,width,height,color,r)
        bb:paintRoundedRect(x+l,y+t,width,height,color,r)
        bb:paintBorder(x+l,y+t,width,height,line,black,r)
    end
    local function control(s,l,t,width,fn,solid)
        rect(l,t,width,bar,solid and black or white,px(11))
        label(s,l+gap,t,width-2*gap,bar,16,true,nil,solid and white or black)
        touch(l,t,width,bar,fn)
    end
    bb:paintRect(x,y,w,h,white)
    local left=math.floor(.29*w)
    local right=math.floor(.17*w)
    local top=pad+bar+gap
    local bottom=h-pad-bar-gap
    control("Buddies"..((self.unread or 0)>0 and " •" or ""),pad,pad,left,function() self:buddies() end)
    label(nameOf(self.state,self.room),pad+left+gap,pad,w-left-right-2*(pad+gap),bar,21,true)
    control("Aa",w-pad-right,pad,right,function() self:settings() end)
    local col=math.floor((w-2*pad-2*gap)/3)
    control("Close",pad,h-pad-bar,col,function()
        if self.queued or self.sending then info("Finishing your send. Please wait.");return end
        UI:close(self)
        UI:broadcastEvent(require("ui/event"):new("Exit"))
    end)
    control("Refresh",pad+col+gap,h-pad-bar,col,function() self:request() end)
    control(self.anchor and "Latest" or "Older",pad+2*(col+gap),h-pad-bar,col,function()
        if self.anchor then self:latest() elseif self.olderSeq then self:older() else info("You’re at the first available message.") end
    end)
    local msgY=bottom-bar-gap
    local status=self.status~="" and self.status or (self.auto and "Auto · 12s" or "Manual").."   /   Pidge Paper"
    if self.anchor and self.status=="" then status="Reading earlier messages · swipe up for latest" end
    label(status,pad,msgY-px(23),w-2*pad,px(23),14,false)
    local draft=self.drafts[self.room]
    control(draft and draft~="" and "Continue draft" or "Write a message…",pad,msgY,w-2*pad,function() self:compose() end,true)
    local endY=msgY-px(26)
    rect(pad,top,w-2*pad,endY-top,white,px(12))
    local messages=self.state.messages or {}
    local last=#messages
    if self.anchor then
        for i,m in ipairs(messages) do if m.seq==self.anchor then last=i;break end end
        if last==#messages and (not messages[last] or messages[last].seq~=self.anchor) then self.anchor=nil end
    end
    self.olderSeq=nil
    if last==0 then label(self.revision and "No messages yet." or "Pidge Paper",pad,top+pad,w-2*pad,bar,18,true);return end
    local cursor=endY-pad
    local meta=px(21)
    local size=({16,19,23})[self.size]
    local maxw=math.floor((w-4*pad)*.86)
    for i=last,1,-1 do
        local m=messages[i]
        local own=m.author==self.state.id
        local text=m.body or ""
        local photo=m.kind=="photo" and m.file and m.file~=""
        if photo then text=(text~="" and text.."\n" or "").."View photo  ›"
        elseif m.file and m.file~="" then text=text.."  "..(m.filename or "File") end
        local face=Font:getFace("cfont",size)
        local probe=Label:new{text=text,face=face,max_width=maxw}
        local width=text:find("\n") and maxw or math.min(maxw,math.max(px(66),probe:getSize().w+2*pad+gap))
        probe:free()
        local p=Paragraph:new{text=text,face=face,width=width-2*pad,bgcolor=own and shade or white}
        local bh=p:getSize().h+2*gap
        local long=bh+meta>cursor-top-pad
        if long then
            p:free()
            if i<last then self.olderSeq=m.seq;break end
            width=maxw
            p=Paragraph:new{text=photo and "View photo  ›" or "Read full message  ›",width=width-2*pad,bgcolor=own and shade or white,face=Font:getFace("cfont",16)}
            bh=p:getSize().h+2*gap
        end
        local l=own and w-2*pad-width or 2*pad
        local t=cursor-bh
        local stamp=os.date("%I:%M %p",m.stamp):gsub("^0","")
        local sender=nameOf(self.state,m.author)
        label(sender.."   ·   "..stamp,2*pad,t-meta,w-4*pad,meta,14,true,own and "right" or "left")
        rect(l,t,width,bh,own and shade or white,px(11))
        p:paintTo(bb,x+l+pad,y+t+gap);p:free()
        touch(l,t,width,bh,function()
            if photo then self:request(nil,m.file)
            else UI:show(Viewer:new{title=sender.."   ·   "..stamp,text=text}) end
        end)
        cursor=t-meta-gap
    end
end
function Paper:home(directHost)
    if not G_reader_settings:readSetting("pidgecommunity_pidge.example.invalid_key") then
        local options={{"Link existing account",function() ask("Your Pidge name","",function(s) self:pair(s) end) end},
            {"Request new account",function() ask("Choose a name","",function(s) self:pair(s,true) end) end}}
        if G_reader_settings:readSetting("pidgecommunity_pidge.example.invalid_pending") then options[#options+1]={"Check approval",function() self:pair() end} end
        menu("Pidge Paper",options);return
    end
    local chat=Ink:new{directHost=directHost}
    UI:show(chat);chat:request()
end
local launchPaper = os.getenv("PIDGE_PAPER_DIRECT") == "1"
function Paper:init()
    self.ui.menu:registerToMainMenu(self)
    if launchPaper then
        launchPaper=false
        UI:nextTick(function()
            if require("apps/filemanager/filemanager").instance==self.ui then
                self:home(self.ui)
            end
        end)
    end
end
function Paper:addToMainMenu(t)
    t.pidgepaper={text="Pidge Paper",callback=function() self:home() end}
end
return Paper
