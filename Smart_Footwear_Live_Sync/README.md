# Stride — Smart Footwear
Academic title: Design and Implementation of IoT-Based Smart Footwear with Bluetooth Communication for Real-Time Health Monitoring.

Standalone website first. Bluetooth and Android are not implemented. Existing firmware uses Wi-Fi, and its POST control endpoints are preserved. Original context and firmware are in reference/ unchanged.

## Run
Requires Node.js 18+; no external dependencies. `npm install`, `npm run dev`, then open http://localhost:5173. `npm run build` copies production assets to dist/. `npm run preview` serves dist/. `npm test` runs model tests. Deploy dist/ on any static HTTP server.

## Use
Starts disconnected. Try demo to see explicitly simulated readings. Start monitoring records samples, Stop & save persists them locally. Review sessions in Analytics. Export JSON or delete saved sessions in Settings. Demo sessions are labeled separately. Active sessions are in memory until saved; closing the page loses unsaved samples. Session limit 10,000 samples. Current charts retain 240 samples. Pressure is relative ADC response, not clinical force. Step count is an estimate from the firmware; the demo uses a simplified synthetic acceleration waveform and the same threshold/rearm concept. No additional sensors or medical metrics.

## Hardware integration
Join SMART_FOOTWEAR Wi-Fi, then Device > Connect ESP32. Default URL http://192.168.4.1. API uses GET /data, POST /toggle and POST /reset. Browser direct requests may fail because existing firmware has no CORS headers, or because HTTPS/local-network policy blocks HTTP. No firmware modifications are made. For future integration, serve the UI and forward API requests through a same-origin local reverse proxy on a computer connected to the ESP32, setting the base URL to that proxy; no proxy is included. Alternatively use the original ESP32-hosted dashboard directly. Hardware access has not been tested. FSR electrical connection is not independently reported by the firmware. Missing values are shown as unavailable. Local session history reflects received samples, not continuous medical monitoring. No cloud or Firebase.

## Architecture
src/model.js: validation and analytics; api.js: HTTP transport; storage.js: local persistence; demo.js: simulated source; charts.js: SVG charts; main.js: UI and session orchestration; style.css: responsive themes. No framework dependency because npm registry was unavailable during development.

## Live sync update
The included Node server now proxies `/api/data`, `/api/toggle`, `/api/reset` to the ESP32. Connect the laptop to SMART_FOOTWEAR, run npm run dev, open http://localhost:5173 and set Settings > Device base URL to http://localhost:5173/api (including /api). Existing saved settings may still contain the old address. Open http://localhost:5173/api/data to verify the proxy. This supersedes earlier README statements that no proxy is included. The server binds only to loopback; this update is for the laptop website, not remote mobile access.
