sub init()
 m.top.functionName="fetch"
end sub
sub fetch()
 host=ReadAsciiFile("pkg:/host.txt").trim()
 if host="" then
  m.top.reply={error:"Set host.txt before sideloading."}
  return
 end if
 reg=CreateObject("roRegistrySection","PidgeCommunity."+host)
 secret=reg.read("device")
 if len(secret)<>64 then
  di=CreateObject("roDeviceInfo")
  secret=LCase((di.getRandomUUID()+di.getRandomUUID()).replace("-",""))
  if len(secret)<>64 then return
  reg.write("device",secret)
  reg.flush()
 end if
 port=CreateObject("roMessagePort")
 u=CreateObject("roUrlTransfer")
 u.setMessagePort(port)
 u.setCertificatesFile("common:/certs/ca-bundle.crt")
 u.setUrl("https://"+host+"/pidge/console")
 u.addHeader("Authorization","Bearer "+secret)
 u.addHeader("Content-Type","application/json")
 u.retainBodyOnError(true)
 if u.asyncPostFromString(m.top.body) then
  e=wait(12000,port)
  if type(e)="roUrlEvent" then
   result=ParseJson(e.getString())
   if type(result)="roAssociativeArray" then
    m.top.reply=result
    return
   end if
  end if
  u.asyncCancel()
 end if
 m.top.reply={error:"Connection failed. Check Wi-Fi and date."}
end sub
