import http from 'node:http';
import {readFile} from 'node:fs/promises';
import path from 'node:path';
const root=path.resolve(process.argv[2]||'.');
const upstream=process.env.ESP32_URL||'http://192.168.4.1';
const types={'.html':'text/html','.js':'text/javascript','.css':'text/css','.json':'application/json'};
const routes={'/api/data':'GET','/api/toggle':'POST','/api/reset':'POST'};
http.createServer(async(req,res)=>{
 const u=new URL(req.url,'http://localhost');
 if(u.pathname.startsWith('/api/')){
  const method=routes[u.pathname];
  if(!method||req.method!==method){res.writeHead(method?405:404);return res.end('Unsupported route or method');}
  if(method==='POST'&&req.headers.origin&&req.headers.origin!==`http://${req.headers.host}`){res.writeHead(403);return res.end('Cross-origin control denied');}
  try{const r=await fetch(upstream.replace(/\/$/,'')+u.pathname.slice(4),{method,signal:AbortSignal.timeout(3500),redirect:'error'});const body=await r.text();res.writeHead(r.status,{'Content-Type':r.headers.get('content-type')||'text/plain','Cache-Control':'no-store'});return res.end(body);}catch(e){res.writeHead(502,{'Content-Type':'text/plain'});return res.end('ESP32 unreachable from Node server. Check laptop Wi-Fi and device power.');}
 }
 try{const f=path.resolve(root,'.'+(u.pathname==='/'?'/index.html':decodeURIComponent(u.pathname)));if(!f.startsWith(root+path.sep))throw Error();const b=await readFile(f);res.writeHead(200,{'Content-Type':types[path.extname(f)]||'application/octet-stream','Cache-Control':'no-store'});res.end(b)}catch{res.writeHead(404);res.end('Not found')}
}).listen(5173,'127.0.0.1',()=>console.log('http://localhost:5173 — ESP32 proxy: '+upstream));
