sub Main()
 screen = CreateObject("roSGScreen")
 port = CreateObject("roMessagePort")
 screen.setMessagePort(port)
 scene = screen.createScene("Pidge")
 screen.show()
 while true
  e = wait(0,port)
  if type(e)="roSGScreenEvent" then
   if e.isScreenClosed() then return
  end if
 end while
end sub
