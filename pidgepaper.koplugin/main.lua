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
local faces={"😀","😃","😄","😁","😆","😅","😂","🤣","😊","😇","🙂","😉","😍","🥰","😘","😋","😜","🤪","🤗","😎","🤓","🥳","🤩","😏","🤔","🤨","🤭","🤫","😐","😬","🙄","😴","🥺","😢","😭","😱","😳","😡","🤬","🤯","🤒","🤢","🤮","😵","😈","👻","💀","🤖","👍","👎","👋","👏","🙌","🙏","🤝","✌","❤","💔","💜","💕","💋","🌹","✨","🔥","🐦","🕊","🐱","🐶","🐸","🦆","🐧","🐣","🎂","🍕","☕","🍻","🎉","🎁","⭐","🌈"}
local captions={"Grin","Happy","Big smile","Beaming","Laughing","Phew","Tears of joy","Rolling with laughter","Blushing","Angel","Smile","Wink","Heart eyes","In love","Kiss","Delicious","Tongue out","Goofy","Hug","Cool","Nerd","Party","Starstruck","Smirk","Thinking","Really?","Giggle","Shhh","Neutral","Awkward","Eye roll","Sleepy","Please","Sad","Sobbing","Scream","Surprised","Angry","Swearing","Mind blown","Fever","Queasy","Sick","Dizzy","Devil","Ghost","Skull","Robot","Thumbs up","Thumbs down","Wave","Applause","Celebrate","Thanks","Handshake","Peace","Heart","Broken heart","Purple heart","Two hearts","Kiss mark","Rose","Sparkles","Fire","Bird","Dove","Cat","Dog","Frog","Duck","Penguin","Chick","Cake","Pizza","Coffee","Cheers","Confetti","Gift","Star","Rainbow"}
local tiles={"        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    ccccccccccccccccc   ccccccccccccccccc  ccccc44ccccb45ccccc ccccc44accc444ccccccccccc44bccc544ccccccccccc55ccccc48ccccccccccccccccccccccccccccca7accccccc96cccc ccc4644444444549ccc ccc64ffffffffc4accc cccc446dfffc444cccc  ccc7444444444cccc   cccca4444444cccc     cccccb667cccccc      cccccccccccc          ccccccccc     ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    cccc5bccccc78cccc   cccc44ccccc44cccc  cccc444ccccb44ccccc cccc444ccccb44cccccccccc744ccccb44ccccccccccc45ccccc44ccccccccccccccccccccccccccccccccccccccccccccc ccc544589a97444accc ccc48ea76668be49ccc ccc847fffffff44cccc  ccc44444444444ccc   cccc444444445ccc     cccc744444acccc      cccccccccccc          ccccccccc     ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    ccccccccccccccccc   ccccccccccccccccc  ccccccccccccccccccc ccccccccccccccccccccccccc66ccccc68cccccccccc4444cca4444cccccccc9cccc8c4ccc8cccccccccccccccccccccccc ccc544589a97444accc ccc48ea76668be49ccc ccc847fffffff44cccc  ccc44444444444ccc   cccc444444445ccc     cccc744444acccc      cccccccccccc          ccccccccc     ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    ccccccccccccccccc   ccccccccccccccccc  ccccccccccccccccccc ccccccbccccbbcccccccccccc444cc8444cccccccccc55c74c4cc4ccccccccccccccccccccccccccccccccccccccccccccc ccc544589a97444accc ccc4dea76668be49ccc ccc848bddddcb74cccc  ccc45744444844ccc   cccc44dfffa45ccc     cccc744444acccc      cccccccccccc          ccccccccc     ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    ccccccccccccccccc   ccccccccccccccccc  ccccccccccccccccccc ccc445bccccca444ccccccccb645ccc448bccccccccb4444cc84446ccccccc545ccccccccc449ccccc9ccccccccccccbbcc ccc544589a97444accc ccc48ea76668be49ccc ccc847fffffff44cccc  ccc44444444444ccc   cccc444444445ccc     cccc744444acccc      cccccccccccc          ccccccccc     ","        cccc              ccccccccc 99      cccccccccccc99     cccccccccccc9999   ccccccccccccc9999   cccccccccccca99999 ccccccccccccc999999 ccccccccccccca9999acccccc66ccccc689999cccccc4444cca4444cccccccc9cccc8c4ccc8cccccccccccccccccccccccc ccc544589a97444accc ccc48ea76668be49ccc ccc847fffffff44cccc  ccc44444444444ccc   cccc444444445ccc     cccc744444acccc      cccccccccccc          ccccccccc     ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    ccccccccccccccccc   ccc446ccccc446ccc  ccc45ccccccccb44ccc cc47ccccccccccc45cccca4cc66ccccc68cc4ccccccc4444cca4444cccccccc9bccc8c4ccc9acccccc999ccccccccc99acc c99994589a9745999bc b9999da76668ba9999c 999999fffffff999999 9999964444444999999 9999944444444799999  999ac744444ac9999     cccccccccccc          ccccccccc     ","        cccc              ccccccccc  9      cccccc94cb999999   ccccccc4b99999999  ccccccc46b69999999  ccccccc4445c999999 cccccccc45cccb6999c cccccccc9cccc44c45cccccccccccccc54fb44ccccc4449cccc84af844ccc94645cccc946ff444ccc4bb4cccc946ffc444c cc975ccc846fff4444c cb99ccc546fff4444ac c9999b44afff44444cc  999984fffc44444cc   99999cb84444449c   99999944444444ccc    99999544444acc      9999ccccccccc     ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    ccccccccccccccccc   ccccccccccccccccc  ccccc77cccca78ccccc ccc845547c44544bcccccaa59bcc5c4cca68aaccbaaaaacccccccaaaaaccbaaaaacccccccaaaaacccaaaaacccccccaaaaac caaa4ccccccccb4aacc ccccb45cccca44ccccc cccccb4444444cccccc  ccccccb446ccccccc   cccccccccccccccc     ccccccccccccccc      cccccccccccc          ccccccccc     ","       7bccca7        9999ccccccccc8999  999ccccccccccccc999999accccccccccccc999 999999aaaaaaa999999  b999999999999999b  cccbbbaaaaaaabbcccc ccccccccccccccccccccccccc745ccc44bccccccccccb4b48c4584cccccccccc48cb4c4cc4ccccccccccccccccccccccccc ccccccccccccccccccc cccc47ccccccc58cccc ccccc444786446ccccc  ccccc844444bccccc   cccccccccccccccc     ccccccccccccccc      cccccccccccc          ccccccccc     ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    ccccccccccccccccc   ccccccccccccccccc  ccccc44ccccb45ccccc ccccc44accc444ccccccccccc44bccc544ccccccccccc55ccccc48ccccccccccccccccccccccccccccccccccccccccccccc ccccccccccccccccccc ccccc4cccccc87ccccc cccccb4444444cccccc  cccccc44446cccccc   cccccccccccccccc     ccccccccccccccc      cccccccccccc          ccccccccc     ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    ccc844ccccccccccc   cc44ccccccacccccc  cc46cccccc84445cccc cccccbcccccccc44cccccccc944ccccc68c9cccccccc444ccca4444ccccccccc844ccc4ccc8cccccccccc9bcccccccccccc ccccccccccccccccccc cccccc6ccccbbcccccc cccccca44444ccccccc  cccccc5444acccccc   cccccccccccccccc     ccccccccccccccc      cccccccccccc          ccccccccc     ","      66cccc 6           6666bc86666     666666666c66666666  666666666c666666666 666666666c666666666 666666669c666666666 86666666cca6666666a c8666667ccc666666bccccc7666ccccc6668ccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc cccc5445777544ccccc cccc4444444444ccccc ccccc444444444ccccc  cccc84444444ccccc   cccccb44445ccccc     ccccccccccccccc      cccccccccccc          ccccccccc     ","        cccc  6  6        ccccccb666666     ccccccccb666666    cccccccccb666666   cccccccccccb6666c   ccccccccccccb66cc  ccccccccccccccccccc ccccc644ccc449cccccccccca4c46c46b4cccccccccc69cc5c4cc5ccccccccccccccccccccccccccccccccccccccccccccc cccc46ccccccb49cccc ccccc444565447cbccb 86a86a844444bcb66666666666bcccccccb66666666666bcccccccb7666 666666bccccccccb66  66666bccccccccc      666 ccccccccc     ","        cccc              ccccccccc         ccccccccccccc      ccb54cccccccccc    cc547bccccccccccc   c54cccccca448cccc  cc9cccccccb9844accc ccccc45ccccccca4cccccccc444ccccc68cccccccccc444ccca4444cccccccccc45ccc4ccc8cccccccccccccccccccccccc cccccccca5accb668cc cccccccccc94c766666 cccccccccc84b766666  ccccccca44cc966666  cccccccccc4cb6666    cccccccc55cba78      ccccccbccccc          ccccccccc     ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    ccccccccccccccccc   ccccccccccccccccc  ccccccccccccccccccc ccccbbbcccccbbccccccccc44444ccc44446ccccccc5ccc4cc87ccc4ccccccccccccccccccccccccccccccccccccccccccc ccc4ccccccccccc4ccc ccc4cccccccccc77ccc ccc84ccccccccb688cc  ccc44ccccccb58888   cccc7446664786788    ccccca667c888688     cccccccccc88888       ccccccccc888  ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    cccccccccceffdccc   cccccccccffffffcc  cccccccccdff89ffdcc cccc849ccffc22ffecccccc64446cffd22ffecccccc8ccc8ccffffffcccccccccccccceffffeccccccccccccccccddccccc ccc46abcccccb959ccc ccc844877577844cccc cccc44888688845cccc  cccc488868884cccc   ccccc8886888cccc     cccc8886888cccc      ccc888888bcc          cc88888cc     ","        cccc              ccccccccc         cccccccdeedcc      ccccccceffffecc    cccccccdff6bffdcc   cccccccffb22ffecc  ccccddccfff5bfffccc cccffffceffffffecccccccf33fccffffffccccccccf22fccceffecccccccccdffdccccccc49ccccccccccccccc84494ccc cccc87544446ef44ccc cccc499ceffff647ccc cccc46dfffea444cccc  cccc688788844bccc   cccca8878884bccc     ccca887888ccccc      ccc888888ccc          c98888ccc     ","        cccc              ccccccccc         cccccccccccc       cccccccccccccc      ccccccccccccccc    cccc444ccc444cccc   ccc49b96c88b94ccc   ccccccccccccccccc  cccccccccccccccccc  ccccc7ccccccc5cccc  ccccc748ccc64bcccc   bcccc744444accccc  9b9cc9cc768ca9cb9c9 99c9ba9ccccc9ca9c9 9999c9999ccc99aab9 9 99 99899bc99979999 99 9998999c9997999 9  99997999c99979999    9999999 9989999      99999   99999   ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    ccccccccccccccccc  4322247cccca522224  2222222222222222223 c22222228c32222222ccc2222222cc72222226ccc6222222ccc222222bcccc22222bccc622222cccccccccccccccccccccc ccccccccccccccccccc cccc6ccccccccc6cccc cccc948ccccb64ccccc  cccc94444444ccccc   cccccc8445accccc     ccccccccccccccc      cccccccccccc          ccccccccc     ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    ccccccccccccccccc   5222225ccc2222229  329cc7b3222499cc524 c2bcc4463c2c44cc82ccc2acb4446c2944cc35ccc63cc472bc6355cc2bcccc222223ccc222222cccccca89ccccccb88bccc ccccccccccccccccccc cccc6ccccccccc6cccc cccc948ccccb64ccccc  cccc94c546c4ccccc   ccccccff7ffccccc     cccccdf8fcccccc      cccccccccccc          ccccccccc     "," 6              9   666666666cc    999  6866666666ccc8  9   687666666cccbacc    68866666ccccccccc 996886666ccccccccccc99 78866cccccccccccc9  6887cccccccccccccc  689cccccccc545accc c6bccccabcc45a74ccc ccccc4444cccccccccc cccc54ccccccccccccb cccccccccccccaccb777 cccccbccc6ccaccba77 9ccccbac67789bb55a7 88ccccac777779b75b  89ccccbccccccbcba     ccccbccccccccc    99 cccccccccccc     9a   cccccccc      ","    7   cccc            88ccccccccc88       88cccccccca88      a888888c888888c  888888888cca88888888 8888888cccca8888888 cb88888bccc888888cc cc888888ccc888888ccccc88cc88bc989c988ccccc8bccccccccccc98cccccccccccccccccccccccccca7accccccc96cccc ccc4644444444549ccc ccc64ffffffffc4accc cccb446dfffc444cccc  ccc7444444444cccc   cccca4444444cccc     cccccb667cccccc      cccccccccccc          ccccccccc     ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    ccccccccccccccccc   ccccccccccccccccc  cccb446ccccc445cccc cc648ccccccccc54bcccca4cccccccccccc94ccccccc6444cca4444cccccccc44c44cc48c44cccccccccccb9ccccc9bcccc ccccccccccccccccccc cccccccccccc7cccccc cccccccccc746cccccc  ccccc444449cccccc   cccccccccccccccc     ccccccccccccccc      cccccccccccc          ccccccccc     ","        cccc              ccccccccc         ccbbbccccccc       cc44754cccccccc    cccccccccccccccc    ccccc48ccc44444cc  ccccc744cccc44cbcc  cccccb46cccb44ccccc cccccccccccc79ccccc ccccccccccccccccccc cccccaccccccccccccc cccccaa5445cccccccc cccccaaccca4ccccccc  cccaaacccaaaccccc   ccaaaaaaaaaaccccc    caaaaaaaccccccc     baaaaaaacccccc       aaaaaaaccccc        aaaaaaaccc           aaaaaa         ","        cccc              ccccccccc         cccccccccbccc      cccccccc84445cc    ccccccccc46c944cc   cccccccccccccc45c  ccc54446ccccccccccc ccc9ccc56cccbcccccccccccc44cccc844ccccccccccc44bccc444ccccccccccc44cccc744cccccccccccccccccc9cccccc ccccccccccccccccccc ccccccccccccccccccc ccccc444444445ccccc  ccccccccccccccccc   cccccccccccccccc     ccccccccccccccc      cccccccccccc          ccccccccc     ","        cccc              ccccccccc         cccccccccccc       ccccccccccccccc    cccccccccccccccc    ccccccccccccccccc  ccccc88ccccc79cccc  cccc4444ccb4444cccc ccc9acca8c4bcc7cccc cccccccccccbccccccc cccccc9acc99ccccccc cccccb9cc9ab9cccccc ccccc99c9ab9c9ccccc  ccca9a9aa9c9acccc   ccc999999c9abcccc    ca9999999aa9ccc      99999999a9ccc       999999999ccc         9999999cc            99999         ","        cccc              ccccccccc         ccc9ccccaacc       cc444bccc5445cc    cb46ccccccccc44c    c47ccccccccccc46c  ccccca6ccccc5ccccc  ccccc44bccc747ccccc ccccc54cccca49ccccc ccccccccccccccccccc cccccccccaacccccccc ccccccccbaacccccccc ccccccc88a7cccccccc  cccccc4aa59cccccc   cccccccaabccccccc    ccccccaaaaaaccc      ccccbaa95aacc        cccaa569acc           caa7a6c              aa779       ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    ccccccccccccccccc   ccccccccccccccccc  ccccccccccccccccccc cccccbccccccbbcccccccccc944ccccc44cccccccccc444ccccb44cccccccccc844ccccb44ccccccccccc9bcccccaaccccc ccccccccccccccccccc ccccccccccccccccccc ccccc444444445ccccc  ccccccccccccccccc   cccccccccccccccc     ccccccccccccccc      cccccccccccc          ccccccccc     ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    ccccccccccccccccc   ccccccccccccccccc  ccccc44ccccb45ccccc ccccc44accc444ccccccccccc44bccc544ccccccccccc55ccccc48cccccccccccccccccccccccccccccc9777777777ccccc ccc5466656464549ccc ccc4ffff8f4f6fe4ccc ccc4888868485774ccc  cc4bfff8f4f6f44cc   ccb44444444444cc     ccccccccccccccc      cccccccccccc          ccccccccc     ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    ccccccccccccccccc   ccd44bfccc446fccc  cccf447fecf444ffccc cccfb7fffcfe6fffcccccccffffffcffffffcccccccfffffdceffffeccccccccfffdccceffecccccccccccccccccccccccc ccccccccccccccccccc ccccccccb5446cccccc ccccccc444566cccccc  ccccc4bcccccccccc   cccccccccccccccc     ccccccccccccccc      cccccccccccc          ccccccccc     ","        ccc8555           ccccc995a         ccccbbbc56ca5555   ccccb75a859bbba55  cccccc86c7667cc55   cccccc555ccccc65c  ccccccbbbccccca5555 ccccccccccccccb9999ccccccccccccccccccccccccc9cccacbccc9ccccccccc54444c4444ccccccccccc847ccc54accccc ccccccccccccccccccc cccccccc549cccccccc cccccccc444cccccccc  ccccccc444ccccccc   cccccccb9ccccccc     ccccccccccccccc      cccccccccccc          ccccccccc     ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    ccccc89ccc89ccccc   ccc4444ac64447ccc  ccc4f7447c6f4448ccc cce944447c444449eccccdfb9448ac96459dfccccdffebadecfcabfffcccccffffffdceffffffccccccefffdcccefffdccc ccccccccccccccccccc ccccccccccccccccccc ccccccc44448ccccccc  ccccccccccccccccc   cccccccccccccccc     ccccccccccccccc      cccccccccccc          ccccccccc     ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    ccccb9ccccc9bcccc   ccb444ccccb444ccc  cc94accccccccc64ccc cc4bccccccccccc76cccccccc44ccccc44cccccccccc444ccccb44cccccccccc544ccccb44ccccccccccc48ccccc56ccccc ccccc9ccccccccccccc cccc999cccccccccccc cccc99954448ccccccc  cc999994444cccccc   cc99999ccccccccc     c99999ccccccccc      99999ccccccc        9999acccccc     ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    ccccccccccccccccc   cccca4ccccb4ccccc  cccc84accccc64bcccc cca44bccccccc944cccccc5accccccccccc78cccccc44444cc944444cccccccc99ccccccc99ccccccccc99ccccccc99cccc cccc99cc548cc99cccc cccc99c8444cc99cccc cccc99c47867c99cccc  ccc99c48886c99ccc   ccc99c7555bc99cc     cc99ccccccc99cc    99a99999999999999 99999999999999999999","        dddd              ddddddddd         ddddddddddddd      ddddddddddddddd    ddddeedddddfddddd   dddffffdddffffddd  ddddffffddeffffdddd dddfffffccdffffddddddddfffffcccffffddddddccefffdcccffffdcddd cccffec74acfffcccdbbbccccc44445cccc bbbbb cccb44444ccccbbb bbbcccb44444ccc bbb bbb ccb44444ccc bbb bbb ccb44444cccbbbb bbbbccb44444cccbbbb bbbbccb44444cccbbbb bbbbccc6444bcccbbbb bbbb ccccccccc bbbb","        cccc              ccccccccc         ccccccccccccc      ccb54ccccb45ccc    cc547bcccccb648cc   c54ccccccccccc48c  cc9cdeeccccceecbbcc ccceffffccdffffdcccccccfe24fecff33ffcccccccf222ffcfc22ffccccccaff23fecff22ffbccccaadffffccdffffbaac baaabeeccccceeaaaac baaaaacccccccaaaaac caaaaacccccccaaaaac  caaacccccccccaaac   cccccb44444ccccc     ccccccccccccccc      cccccccccccc          ccccccccc     ","        6666              666666666         6666666666666      666666666666666    66666666666666666   66666666666666666  6666666666666666666 666666666666666666666662236666665322666666654223666223556666666662226642226666666666622266622266666 6666622566632466666 6666666666666666666 6666666544566666666  66666222222366666   6666324555425666     666666666666666      666666666666          666666666     ","        6666              666666666         6666666666666      666666666666666    66666666666666666   66666666666666666  6666666666666666666 666223566666522266666665532366622455666666666222664222666666666662226662226666666666632566632466666 6666666666666666666 6522222222222222266 65224749692f2ef2266  52a992cf22f2fa226   52ddb24bd2ba2fc2     2ab22d4f2f2fcf2     222222222222222        666666666     ","       dc                dddddddddd        ddeeeeedddddedd    deeeeeeeeddddeedd   deeeeeeeeddddeddd   dddeeeeeddddbdd       78dddccdd777       cc77a8777788acc    ccaa888888888aacc  cccccbcc99c9acccccc ccccc77ccccc4bccccc ccccc44ccccb44ccccc ccccc44ccccb45ccccc ccccccccb7ccbcccccc  cccccc7444ccccccc   cccccc44445cccccc    ccccc44444ccccc     ccccc44447cccc        cccc445cccc          ccccccccc     ","        cccc              ccccccccc         ccccccccccccc      ccccccccccccccc    ccccc65ccc48ccccc   cccc54ccccc45cccc  ccc445ccccccc544ccc ccccccbcccccbcccccccccccc448ccc446ccccccccccc444ccc444cccddcccccc447ccc446cc7ddccccccc9ccccc9a9addb cccccccccccc7668dbb ccccccccccc7669cbcc cccccccccc866cbbccc  cccccc7d666dbcccc   ccccc658874bcccc     ccccccccccccccc      cccccccccccc          ccccccccc     ","        9999             9999999999         9999999999999      999999999999999    99999999999999999  999999999999999999  9999999999999999999 999932229992224999999999222699922239999999999579999966999999999999999999999999999999955999985799999 9999995599957999999 9999999522459999999 9999999545459999999  99999559995599999   9999569999957999     999999999999999      999999999999          999999999     ","        cccc              ccccccccc         cccccccccccc       ccccccccccccccc    cccccccccccccccc    ccccccccccccccccc  cccabcccccccccbccc  ccc5444cccca4447ccc ccccc944cc744bccccc ccc7459bcccb8449ccc cc84ccca445cccc4ccc ccccca4477644cccccc ccccb499899974ccccc  ccc48987999964ccc   ccb49999977984ccc    cc49999999984cc      cc999999899cc        c998998799c        9999779999999     99999989999999999 ","        cccc              ccccccccc         ccccccccccccc      ccb54ccccb45ccc    cc547bcccccb648cc   c54ccccccccccc48c  cc9ccccccccccccbbcc cccc45c4cc74c4ccccccccccc446ccc445ccccccccccc445ccc445cccccccccc46c4cc74c4ccccccccccccccccccccccccc cccccccc444cccccccc ccccccc44445ccccccc ccccccb44444ccccccc  cccccb44444cccccc   cccccb44444ccccc     ccccc44447ccccc      ccccc74acccc          ccccccccc     "," 9      9999       9999   999999999  99999999999999999999999 9999999999999999999 9999999999999999999 999999999999999999  9999999999999999999 999999999999999999999999999999999999999999944459999944449999999994449974469999999999944499944499999 9999944599944499999 9999984999984999999 9999799999999979999  99964899999649999   9999644444448999     999995444699999      999999999999          999999999     ","                            eeeee             eeeeeeeee          eeeeeeeeee          eeeeeeeeeee        eeeeeee7223e   e    ee925ee2462ee ee    ee824ee2aa2ee ee    eeeeeee6692eeeee   eeeeeeeeeeeeeeeee  eeeeeee629eeeeeeee eeeeeee42222deeeee  eeeeeee222222eeee  eeeeeeee422222eee   eee  eeee22222eeee  eee  eeeee2225eeee   e   eeeeeeeeeeeeee      eeeeeeeeeeeeee       eeeeeeeeeeeee          eeee   eee ","        dddd              ddddddddd         ddddddddddddd      ddddddddddddddd     ddddddddddddddd    ddd728ddddd52bddd   dd32223ddd22227dd  ddd22222dd722222dd  ddd22222dd622222dd  ddd22222dd822222dd  ddd52226ddd2222add  dddddddddddddddddd   dddddddcbdddddddd   ddddddd223ddddddd   ddddddd283dddddd     ddddddddddddddd       ddddddddddd         ddd ddd ddd         ddd ddd ddd         ddd ddd ddd    ","        ccccc             cb9999acc         5555555555555       5555555555555      999999999999999    b999999999999999b  ab99fffb999effe99b99ab9db66f99be66fa9b99ab9f666e99da66ac9b9 ab9cd66f99af66fa9b9 bb99fff9999cffb99b   a999999999999999b    999999999999999     9affdffdfedfd99     9dffdffdfedfda9     9affdffdfedfd99     999999999999999   7777777799977777777 7777777779777777777 7777777777777777777","       dd                  ddd                 ddd                 ddd                 ddd                dddd                dddd                ddddddddddd        dddddddbaaabdd    ddddddddaaccccddd  dddddddddadddddddd  dddddddddcaaaaaaa   dddddddddabddddddd  dddddddddabdddddbb  ddddddddddaaaaaaa   dddddddddbbdddddd   dddddddddbaccccca   ddddddddddaaaaaa    ddddddddddadddddd     ddddddddaaaaaa  ","     ddddddddaaaaa     dddddddddacccca    ddddddddddaddddd    ddddddddddaaaaaaa   dddddddddbbddddda   dddddddddbadddddd   dddddddddcaaaaaaa   dddddddddadddddddd  dddddddddbaccccccd  dddddddddbabbbbbaa  dddddddddadddddddd   ddddddddbaaaaaddd     dddddddddddddd       dddddddd            dddd                dddd                 ddd                 ddd                 ddd                 ddd          ","                99         dd    99 999      d ddd   9999 99    dddcdd      99 9    addcddd   dd 999   ddcddaddd  ddd 9   addcdddbdd  ddd 9    cddaddcddd ddd 9   dcdddbddaddd ddd    ddaddcdddddcdddd    dddbddaddddddddd     dddddddddadddddd    dddbdddddddddddd  99 ddddddddddddddd  99  dddddddddddddd   9   ddddddbdddddd 9999  ddddddbddddd  99 99  ddddddddddd   9  9999ddddddddd     999    ddddddd    ","               9          dd       9  99    baddd     99 99   aaddbddd add   9    aadddbdddbddd       adbdddbdddbddd  99 abddbdddbdddbddd    aadddbdddbdddbddd   aaadddcddddddddddd   ddcdddbdddddddddddaadddcdddddddddddddd aadddcddddddddddddd  aadddcdddddddddddd   aaddddddddddddddd  9 aadddddddddddddd999  aaddddddddddddd      aaddddddddddd   99   aacdddddddd   99  9  aaabcdddd    9   9      aabd    ","          9              99   9   99          9   9  99            9  9  9          d          dd     ddd d       ddddd  dddd d       ddddddddddd d       ddddddddddd d dd d  ddddddddddd d dd dd ddddddddddddd d  dd dddddddddddcddd   dddbddddddddcdddd   ddddbddd dddddddd   dddddddd ddddddd     ddddddd  ddddd      dddddd   dcddc       cddcd   ddddd       ddddd   ddddd       ddddd   ddddd       ddddd ","        cc c                ccccc               ddcdd               ddcdd               ddcdd              dddcdd              dddcdd              dddcddd             dddcddd            ddddcddd            ddddcddd            ddddcdddd          dddddcddddd      95ddddddcdddddc78  99cddddddcdddddda999999dddddd dddddd9999999ddddd  dddddb99999999ddc     cdd999999999a68     9a9999999999998     9999999","                                                                                                             cccc   cc     dddddccccccccccc   ddddccccccccccccc  dddddababdbcccccccc dddddddddddcbcccccc adcddddddddddaccccc  cccccddddddddccc    cccccddddddcddd      cccccdddcdddbd      abccccddddbdda        accccdcddaa           abcd aa                a                                                 ","                                                dd                  ddd   dd            ddd   dd             dd  ddd             dd  ddd             ddd ddd           ddddd dd          dadd ddddd         ddbdd aaaab         ddbddcdddddd        ddbddddddddd        bdacdbaaabddd       dddddddbddddd       ddddddcdddddd        dddddadddddd        dddddaddddd          ddddddddd            ddddddd      ","                         66       66       666666  6666666   666666666666666666  6666666666666666666 66666666666666666666666666666666666666666666666666666666666 6666666666666666666 6666666666666666666 6666666666666666666  66666666666666666   6666666666666666     666666666666666      6666666666666        66666666666          666666666            6666666               666                            ","                         66       66       666666  6666666   66666666  66666666  6666666  6666666666 6666666 666666666666666666  666666666666666666  66666666666 6666666  6666666666 66666666   66666666 666666666  66666666  66666666  6666666   6666666  6666666     66666  66666666      6666  6666666        666  666666          666  6666            66  666               6                              ","                         99       99       999999  9999999   999999999999999999  9999999999999999999 99999999999999999999999999999999999999999999999999999999999 9999999999999999999 9999999999999999999 9999999999999999999  99999999999999999   9999999999999999     999999999999999      9999999999999        99999999999          999999999            9999999               999                            ","                                666 666            666666666           666666666           666666666           666666666            6666666     6     6  66666    66666 66666 666    6666666666666 6    66666666666666      66666666666666       6666666666666       6666666666666       666666666666         66666666666          666666666            6666666              66666                66            ","                                                                       6666              666666666       666666666666666    6666666666666666   6666666666666666   66666666666    66  66666666666    6666 666666        6666666666         666666 66 66      6666666    6666666666666666    666666666666666     66666666666666       666666666666          666666666              66                             ","          3               44 333333           44443333            444443333          4444444333          44444444333        444444444333        4444444444333       444444444433         44444444333         44444444334         5444444434           555443455            555555             55555555              55555                 5                   5                   5                   5         ","                                b          c       bb         ccc      bb        ccccc     bbb         cc     bbbb         c      bbbb                bbbb              bbbbbbbb         bbbbbbbbbbbbbb     bbbbbbbbbbbbbbbb      bbbbbbbbbbbb           bbbbbb          cc   bbbb           cc   bbbb          cccc   bbb         cccccc  bb            cc    bb            cc    bb            cc             ","           9                    9             99    99            99    999           99    999           999999999       9   999999999      99   999999999      99   999999999    9 99999999a99999    9 999999999cb999   99 999999999cca999 999 9999b9999ccc9999999 999ac999cccc9999999 999cccbccccc999b99   99cccccccccb9cc99    9ccccccccccccc9     9ccccccccccccc        ccccccccccc          ccccccccc     ","                                              6666666            666666666          642666666      6   6622466666     66 bb6654666666   6666 bb66666666666666366  b7666666666666436     666666566664356      6666663333336        66666643356         66666666666666       666666666666         6666666666           6666666               b  bbb              bb  bb             bbb bbb               b       ","                          aaa        d         aaa      dd         aaaa     ddd         aaaa    ddd         aaaa    ddd         aaaa   dddd         aaaa  ddddd         aaaa ddddddd 7  ddddaacdddddddd    d9dddbaddddddddd      8cddddddddddd       7abdcbdddddd       77bb7777cdd         77dd8b9bddd            ddbdddddddddd         7bdddddddd          77   ddddd          77     dd            7         ","                     cc               c  bacc           cc9c b99ccc       cca99c c9abcccccccccccc99  c99cccccc9cccccc99   aaccccac9cacccc9c   ccccccac9cbcccccc   ccccccac9cccccccc   cccccccc9cccccccc   cccc65ccccc2acccc  ccccc22cccca22cccc  ccccc76ccccc4bcccc  cccccccccccccccccc  eddddecc888ccedddd   ccdeeeca8cceeedcc   edcccccc7ccccccde     ccc988c798ccc        cccccccccc             ccccc       ","                          3      33       3333336aaa433333   333123aaaaaa9312333 33321aaaaaaaaa13333 3333aaaaaaaaaaa3333 3333aaaaaaaaaaa3333 3333aa9aaaaa9aa3333 3333a622aaa22aa3333 3337a522aaa22aa433   36aa927aaa22aaa33    aaaaabccbbaaaaa     aaacccbbcccbaaa     aaccc9222cccbaa     aacbcc326caccaa      accacccccbaca        ccccc8ccccc          ccc94cccc              464                 666        ","                        99         99     99a99      99aa9    9fff99     9cfff9  9af2ec9999999f22f9  99fff99999999cfff9   99b9999999999bb99    999999999999999    99999999999999999  9999999999999999999 999999999999999999999999998799979999999999999999999999999999999999bcdddcb999999 aacdddddddddddddbab ddddddddddddddddddd  ddddddddddddddddd    ddddddddddddddd       dddddddddd                         ","                                             5555               532555              654555           cccc75555            cccc755                555                 555                555   aaaaaaaa      5dfeaaaaaaaaaaa     fe9aaaaaaaaa9655   777aaaaaabeeee622   777aaaadeeeeeeea2    7aaaceeeeeeeee9     7aaeeeeeeeeeee       aeeeeeeeeeee                                                               ","         22                 23222              2bdbbbbb           222239bbbb          23d426e22          22fffffff2         22dfffffff72        22fffffffff22      228fffffffff222    222ffffffffff422    222ffffffffff9222   222ffffffffffc222  2222ffffffffff9222  2222efffffffff3222  22 24fffffffff22 22 2  22ffffffffe22 2      29fffffff32         32efffffa23        bb72bfff62abb       bbbbbbbbbbbbb   ","                            cccc               ccccccc           cccccccccc          ccccccccccc        ccccccccccccc       cc35ccbcc33cc       cc5cc999c89cc       ccccc999ccccc      bccccccccccccca    acccccccccccccca   edcccccccccccccccc  eeccccccccccccccce  eeddecccccccccccce   eeeeccddcdccceeee   eeeedceeeeecdeeee    eeeeeeeeeedeeee     eeeeeeeeeeeeee        eeeeeeeeeee          eeeeeeeee     ","              b          bb      bbb         bbb  b  bbb         bb88bba8abb        8df88bbb88f8       88df88bb988f888    888df889f888f888    888cf889f888f8888   88888889f8888888    68888888f8888887    a668888888888866   dc666677888766667dc dbbb6666666666abbcddd9bbbbbb769bbbbbb9dcd7bbbbbbbbbbbbbbbcd9dd6bbbbbbbbbbbbb6dd bdd969bbbbbbb86bdd9 99dddc7666668dddc9    9addddddddddc99       9999aaa9999    ","        99999           9999999999999     999abcbbccccba99    9bccc6444cccccc99    cccc44449ccccc       4bc4444ac74cc       44cb445c5444b        4cccccc4444         bcccccc4444         c847cccc54           4446ccccc           4444ccccc           4447cb44             48cc444             cccc44               4cc54               44cca               44cc                 4cc                 ac         ","       a                   aa aa   dd          daddacdddddd     ddddaddbbdddd dd  ddc75a955a8559dddd dd6555a555a555559dd d65555a55a8555555ad d55555a65a65555555d d55555695a95555559e fd55555555a555557df efdc55555555555ddf  dfffddcaaaaacdefffd dffffffffffffffffdddddfffffffffffffffddcddefffffffffffffdddadddefffffffffffdddd addddffffffffedddda aadddddeeeedddddca    aacdddddddddbaa       aaaaaaaaaaa    ","               9       eeeeeeeeee  9  99   eeeeeeeeee 99 99  bbdeeeeeeeee    9  bbbceededdeee       bb ba9a9aa9b      99bb bbbbbcdddeeeee   bb baab9eeeeeeeee   bb baab9eeeeeeeeee  bb baab9eeeeeeeeecbbbb baab9eeebcebebbbbbbbbaab9bbcccccccc b   baab9bcaccbcacc b   bbbbbbc9cc9c9cc b    bbbbbc9cc9c9cc b         c9cc9c9cc b         c9cc9c9cbbb         c9cc9c9cbbb         c9cc9c9cc           cccccccc   ","                      99      999  c     99 9     999  cc    99 9    9     cc       9  33899      c     9 633799  7   c    99 633965  7 c      9966739933   cc     9 668333333       7  6688833333699999777 678886333994  7  7  688876633633  7    69887666633333      6c88666666533399   6888666666666   99  88866666666   999  6886666666     9999 88766666    7     9688666       7   999 866             999","                        666       666      66666 666 6666      666666666666666   ddddddd66667dddddd  ddddddd66667ddddddddddddddd66667ddddddd ddddddd66667ddddddd  dddddd66667dddddd   bbbbbb66667bbbbbb   dddddd66667dddddd   dddddd66667dddddd   dddddd66667dddddd   dddddd66667dddddd   dddddd66667dddddd   dddddd66667dddddd   dddddd66667dddddd   dddddd66667dddddd   dddddd66667dddddd    ddddd66667ddddd  ","                              b                  bbb                 bbb                bbbb                bbbbb               bbbbb              bbbbbb        bbbbbbbbbbbbbbbbbbb bbbbbbbbbbbbbbbbbbb   bbbbbbbbbbbbbbb      bbbbbbbbbbbbb        bbbbbbbbbb           bbbbbbbbb          bbbbbbbbbbb         bbbbbbbbbbb         bbbbb bbbbb        bbbbb   bbbb        bbb      bbbb        b         b    ","                 555             5555555           555568aaa         55559aaaaaa        5559aaabcccc       556aaaccccc97      558aaccca77777     559aaccb7776555    558aacc777555555   556aacc7765556777   55aacc77555777777  559acc77555777      55aacb765577       559acc775577        55aaca75577         56abc775577         58acc76567         55aacc75577         55aac975577         55aac775577         "}

local function readable(text)
    local ids={}
    local result=text:gsub("️",""):gsub("[%z\1-\127\194-\244][\128-\191]*",function(s)
        for i,v in ipairs(faces) do
            if s==v then ids[#ids+1]=i;return "["..captions[i].."]" end
        end
        return s
    end)
    return result,ids
end
local function composeText(s)
    for i,name in ipairs(captions) do s=s:gsub("%["..name:gsub("(%W)","%%%1").."%]",faces[i]) end
    return s
end
local function tile(bb,i,x,y,side)
    local row=tiles[i]
    for j=0,19 do
        local y0=math.floor(j*side/20)
        for k=0,19 do
            local n=tonumber(row:sub(j*20+k+1,j*20+k+1),16)
            if n then
                local x0=math.floor(k*side/20)
                bb:paintRect(x+x0,y+y0,math.floor((k+1)*side/20)-x0,math.floor((j+1)*side/20)-y0,BB.Color8(n*17))
            end
        end
    end
end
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
    self.ges_events={InkPan={Range:new{ges="pan",range=self.dimen}},InkUp={Range:new{ges="pan_release",range=self.dimen}},InkTap={Range:new{ges="tap",range=self.dimen}},InkSwipe={Range:new{ges="swipe",range=self.dimen}}}
    self.size=G_reader_settings:readSetting("paper_size") or 1
    self.auto=G_reader_settings:readSetting("paper_auto")~=false
    self.hits={};self.seen={};self.drafts={};self.state={};self.room="plaza"
    self.status="Opening Lobby…"
    self.refresh=function()
        if self.picking or self.sketch then self:later();return end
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
function Ink:request(text,photo,action)
    if self.busy or self.dead then return end
    local tmp=os.tmpname()
    if not tmp or not tmp:match("^/tmp/[%w_.%-]+$") then self.status="Temporary storage unavailable";self:redraw();return end
    UI:unschedule(self.refresh)
    local token=G_reader_settings:readSetting("pidgecommunity_pidge.example.invalid_key")
    local q=action or {ink=true,op=text and "send" or "sync",to=self.room,text=text}
    q.ink=true;q.to=q.to or self.room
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
                if action then
                    changed=true
                    if action.to~=self.room then self.state.messages={};return self:go(self.room) end
                end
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
function Ink:act(q)
    if self.busy or self.queued then info("Please wait for refresh to finish.");return end
    self.status="Updating…";self:redraw();self:request(nil,nil,q)
end
function Ink:directory(query,page)
    local items={}
    local count=0
    for _,p in ipairs(self.state.people or {}) do
        if p.id~=self.state.id and p.name:lower():find(query:lower(),1,true) then
            local id=p.id
            if math.floor(count/5)==page then
                items[#items+1]={p.name.."   ·   "..(p.buddy and "Chat" or "Add buddy"),function()
                    if p.buddy then self:go(id)
                    else self:act{op="buddy",to=id} end
                end}
            end
            count=count+1
        end
    end
    if count==0 then info("No matches.");return end
    if count>5 then items[#items+1]={"More",function() self:directory(query,(page+1)%math.ceil(count/5)) end} end
    menu("Find a buddy",items)
end
function Ink:profile()
    for _,p in ipairs(self.state.people or {}) do
        if p.id==self.state.id then
            local function update(name,away,color) self:act{op="profile",name=name,away=away,color=color} end
            menu(p.name,{
                {"Change name",function() ask("Name",p.name,function(v) update(v,p.away,p.color) end) end},
                {"Away message",function() ask("Away message",p.away,function(v) update(p.name,v,p.color) end) end},
                {"Back online",function() update(p.name,"",p.color) end},
                {"Bubble color",function()
                    local choices={}
                    for i,n in ipairs({"Pink","Peach","Gold","Mint","Sky","Lilac"}) do
                        local index=i-1
                        choices[i]={n..(p.color==index and "   •" or ""),function() update(p.name,p.away,index) end}
                    end
                    menu("Bubble color",choices)
                end}
            })
            return
        end
    end
end
local function exportInk(strokes)
    local bit=require("bit")
    local function be(n) return string.char(bit.band(bit.rshift(n,24),255),bit.band(bit.rshift(n,16),255),bit.band(bit.rshift(n,8),255),bit.band(n,255)) end
    local function chunk(tag,s)
        local t=tag..s
        local crc=-1
        for i=1,#t do
            crc=bit.bxor(crc,t:byte(i))
            for k=1,8 do crc=bit.bxor(bit.rshift(crc,1),bit.band(crc,1)==1 and 0xedb88320 or 0) end
        end
        return be(#s)..t..be(bit.bnot(crc))
    end
    local bytes={}
    for j=0,127 do
        bytes[#bytes+1]=0
        for col=0,31 do bytes[#bytes+1]=255 end
    end
    for _,stroke in ipairs(strokes) do
        for _,pt in ipairs(stroke) do
            for j=math.max(0,pt[2]-1),math.min(127,pt[2]+1) do
                for k=math.max(0,pt[1]-1),math.min(255,pt[1]+1) do
                    local pos=2+j*33+math.floor(k/8)
                    bytes[pos]=bit.band(bytes[pos],bit.bnot(128/2^(k%8)))
                end
            end
        end
    end
    local a,b=1,0
    for i,v in ipairs(bytes) do a=(a+v)%65521;b=(b+a)%65521;bytes[i]=string.char(v) end
    local raw=string.char(137,80,78,71,13,10,26,10)..chunk("IHDR",be(256)..be(128)..string.char(1,0,0,0,0))..chunk("IDAT",string.char(120,1,1,128,16,127,239)..table.concat(bytes)..be(b*65536+a))..chunk("IEND","")
    local alpha="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
    local out={}
    for i=1,#raw,3 do
        local n=raw:byte(i)*65536+(raw:byte(i+1) or 0)*256+(raw:byte(i+2) or 0)
        for j=0,3 do local k=math.floor(n/64^(3-j))%64+1;out[#out+1]=i+j-1>#raw and "=" or alpha:sub(k,k) end
    end
    return table.concat(out)
end
function Ink:onInkPan(_,g)
    if not self.sketch or not self.rectInk or not g.pos then return false end
    local l,t,z=unpack(self.rectInk)
    local x,y=math.floor((g.pos.x-l)/z),math.floor((g.pos.y-t)/z)
    if x<0 or y<0 or x>=256 or y>=128 then self.stroke=nil;return true end
    if not self.stroke then self.stroke={};table.insert(self.sketch,self.stroke) end
    local prev=self.stroke[#self.stroke] or {x,y}
    local steps=math.max(1,math.abs(prev[1]-x),math.abs(prev[2]-y))
    for i=1,steps do table.insert(self.stroke,{math.floor(prev[1]+(x-prev[1])*i/steps),math.floor(prev[2]+(y-prev[2])*i/steps)}) end
    self:redraw();return true
end
function Ink:onInkUp() self.stroke=nil;return self.sketch~=nil end
function Ink:extras()
    local function command(cmd) self:act{op="send",text="/"..cmd} end
    menu("Pidge",{
        {"Draw a note",function() self.sketch={};self:redraw() end},
        {"The Roost",function() self.wire=0;self:redraw() end},
        {"Household board",function()
            local list={{"Create board",function() command("board") end},{"View notes",function() command("pins") end}}
            for _,v in ipairs({{"Pin note","pin"},{"Done","done"},{"Reopen","reopen"},{"Unpin","unpin"},{"Invite buddy with history","invitebuddy"}}) do
                local label,cmd=v[1],v[2]
                list[#list+1]={label,function() ask(label,"",function(s) command(cmd.." "..s) end) end}
            end
            menu("Household board",list)
        end},
        {"Settings and profile",function() self:settings() end}
    })
end
function Ink:settings()
    menu("Pidge Paper",{
        {"Profile",function() self:profile() end},
        {"Requests",function()
            local list={}
            for _,v in ipairs(self.state.pending or {}) do
                local code=v.code
                list[#list+1]={v.name.."   ·   "..code,function()
                    menu("Request "..code,{
                        {"Approve",function() self:act{op="approve",code=code} end},
                        {"Deny",function() self:act{op="deny",code=code} end},
                        {"Cancel",function() end}
                    })
                end}
                if #list>=5 then break end
            end
            if #list==0 then info("No pending requests.") else menu("Requests",list) end
        end},
        {"Find a buddy",function() ask("Search by name","",function(s) self:directory(s,0) end) end},
        {"Nudge",function() self:act{op="nudge"} end},
        {"Search recent messages",function()
            ask("Search this conversation","",function(q)
                local hits={}
                for _,m in ipairs(self.state.messages or {}) do
                    if (m.body or ""):lower():find(q:lower(),1,true) then hits[#hits+1]=nameOf(self.state,m.author)..": "..readable(m.body or "") end
                end
                UI:show(Viewer:new{title="Search results",text=#hits>0 and table.concat(hits,"\n\n") or "No matches."})
            end)
        end},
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
    box=Input:new{title="Reply to "..nameOf(self.state,id),input_hint="Write a message…",input=(readable(self.drafts[id] or "")),buttons={{
        {text="Smileys",callback=function() self.drafts[id]=composeText(box:getInputText());UI:close(box);self.picking=true;self:redraw() end},
        {text="Keep draft",callback=function() self.drafts[id]=composeText(box:getInputText());UI:close(box);self:redraw() end},
        {text="Send",is_enter_default=true,callback=function()
            local s=composeText(box:getInputText())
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
    if self.picking or self.sketch or self.wire then self.stroke=nil;return true end
    if g.direction=="south" or g.direction=="east" then self:older() else self:latest() end
    return true
end
function Ink:onInkTap(_,g)
    if self.sketch then self.stroke=nil;self:onInkPan(nil,g);self.stroke=nil end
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
    if self.sketch then
        local z=math.min((w-4*pad)/256,(h-4*bar)/128)
        local l=math.floor((w-256*z)/2)
        local t=math.floor((h-128*z)/2)
        self.rectInk={x+l,y+t,z}
        rect(l-2,t-2,math.floor(256*z)+4,math.floor(128*z)+4,white,0)
        label("Draw a note   ·   "..nameOf(self.state,self.room),pad,pad,w-2*pad,bar,19,true)
        for _,stroke in ipairs(self.sketch) do for _,pt in ipairs(stroke) do
            bb:paintRect(x+l+math.floor(z*pt[1]),y+t+math.floor(z*pt[2]),math.ceil(z*2),math.ceil(z*2),black)
        end end
        local col=math.floor((w-5*pad)/4)
        local function done() self.sketch=nil;self.stroke=nil;self.rectInk=nil;self:redraw() end
        control("Back",pad,h-bar-pad,col,done)
        control("Undo",2*pad+col,h-bar-pad,col,function() table.remove(self.sketch);self.stroke=nil;self:redraw() end)
        control("Clear",3*pad+2*col,h-bar-pad,col,function() self.sketch={};self.stroke=nil;self:redraw() end)
        control("Send",4*pad+3*col,h-bar-pad,col,function()
            if #self.sketch==0 or self.busy or self.queued then info("Draw a note and wait for refresh to finish.");return end
            local file=exportInk(self.sketch);done();self:act{op="send",filename="Drawing.png",file=file}
        end,true)
        return
    end
    if self.wire then
        local art={"............dddd......","...........dssssdd....","..........dsssgggsd...","..........dsssodod....","..........dsssoosswwbb","..........dssssssdbb..",".........dtttttttd....","........dggttppptd....",".......dllllgtttggd...","......dlgggllgggggd...",".....dglddggglggggd...","....dgldggddgglggd....","...dgldggdggggggsd....","..dssggddggggsssd.....","ddssssssssssdddsd.....","dddddddddssddd........",".........b...b........","........bbb.bbb......."}
        local birds={}
        for _,u in ipairs(self.state.people or {}) do if u.buddy and u.id~=self.state.id and u.status~="room" then birds[#birds+1]=u end end
        local cols=3
        local size=math.floor((w-4*pad)/cols)
        local rows=math.max(1,math.floor((h-2*bar-4*pad)/(px(112))))
        local per=rows*cols
        label("The Roost",pad,pad,w-2*pad,bar,22,true)
        for _,i in ipairs({1,w-2*pad}) do bb:paintRect(x+i+pad,y+bar+pad,line*3,h-2*bar-4*pad,black) end
        for r=0,rows-1 do
            local base=bar+2*pad+r*px(112)+px(55)
            for a=pad,w-pad do bb:paintRect(x+a,y+base+math.floor(px(28)*a/w*(1-a/w)),1,line,black) end
        end
        if #birds==0 then label("Add buddies to see them here.",pad,bar+pad,w-2*pad,bar,15) end
        for i=0,per-1 do
            local u=birds[self.wire*per+i+1]
            if not u then break end
            local l=2*pad+i%cols*size
            local t=bar+2*pad+math.floor(i/cols)*px(112)
            local z=math.max(1,math.floor(math.min(size/24,px(3))))
            local perch=t+px(i%3==1 and 62 or 59)
            for j,s in ipairs(art) do for k=1,#s do
                local v=s:sub(k,k)
                if v~="." then
                    local col=v=="d" and black or v=="w" and white or BB.Color8(u.status=="offline" and 190 or v=="g" and 160 or 92)
                    bb:paintRect(x+l+math.floor(size/2)+(k-12)*z,y+perch+(j-19)*z,z,z,col)
                end
            end end
            label(u.name,l,perch+line,size,px(21),15,true);label(u.status,l,perch+px(22),size,px(19),13)
            touch(l,t,size,px(108),function() self.wire=nil;self:go(u.id) end)
        end
        control("Back",pad,h-bar-pad,math.floor(w/2)-2*pad,function() self.wire=nil;self:redraw() end)
        if #birds>per then control("More",math.floor(w/2),h-bar-pad,math.floor(w/2)-2*pad,function() self.wire=(self.wire+1)%math.ceil(#birds/per);self:redraw() end) end
        return
    end
    if self.picking then
        local cols=w>h and 10 or 8
        local step=math.floor(math.min((w-2*pad)/cols,(h-bar-3*pad)/(80/cols)))
        local left=math.floor((w-step*cols)/2)
        control("Back to reply",pad,pad,w-2*pad,function() self.picking=nil;self:compose() end)
        for i=1,80 do
            local id=i
            local l=left+((i-1)%cols)*step
            local t=bar+2*pad+math.floor((i-1)/cols)*step
            tile(bb,id,x+l+gap,y+t+gap,step-2*gap)
            touch(l,t,step,step,function()
                self.picking=nil
                self.drafts[self.room]=(self.drafts[self.room] or "")..faces[id]
                self:redraw();self:compose()
            end)
        end
        return
    end
    local left=math.floor(.29*w)
    local right=math.floor(.17*w)
    local top=pad+bar+gap
    local bottom=h-pad-bar-gap
    control("Buddies"..((self.unread or 0)>0 and " •" or ""),pad,pad,left,function() self:buddies() end)
    label(nameOf(self.state,self.room),pad+left+gap,pad,w-left-right-2*(pad+gap),bar,21,true)
    control("Menu",w-pad-right,pad,right,function() self:extras() end)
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
        local text,icons=readable(m.body or "")
        local photo=m.kind=="photo" and m.file and m.file~=""
        if photo then text=(text~="" and text.."\n" or "").."View photo  ›"
        elseif m.file and m.file~="" then text=text.."  "..(m.filename or "File") end
        local face=Font:getFace("cfont",size)
        local probe=Label:new{text=text,face=face,max_width=maxw}
        local width=text:find("\n") and maxw or math.min(maxw,math.max(px(66),probe:getSize().w+2*pad+gap))
        probe:free()
        local p=Paragraph:new{text=text,face=face,width=width-2*pad,bgcolor=own and shade or white}
        local side=px(26)
        local num=math.min(#icons,math.floor((maxw-2*pad)/side))
        if num>0 then width=math.max(width,num*side+2*pad) end
        local bh=p:getSize().h+2*gap+(num>0 and side or 0)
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
        if not long then for j=1,num do tile(bb,icons[j],x+l+pad+(j-1)*side,y+t+bh-gap-side,side) end end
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
