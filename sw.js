self.addEventListener('fetch',e=>{if(e.request.mode==='navigate')e.respondWith(fetch(e.request).catch(()=>new Response('Pidge is offline. Reconnect and reload.',{headers:{'Content-Type':'text/plain'}})))})

