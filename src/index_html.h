#pragma once

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Water Station 一体机控制台</title>
<style>
  :root{--bg:#0f172a;--card:#1e293b;--line:#334155;--text:#f1f5f9;--muted:#94a3b8;--pri:#38bdf8;--ok:#22c55e;--warn:#f59e0b;--err:#ef4444;}
  *{box-sizing:border-box;margin:0;padding:0;font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif;}
  body{background:var(--bg);color:var(--text);padding:16px;max-width:960px;margin:0 auto;}
  header{display:flex;flex-wrap:wrap;justify-content:space-between;align-items:center;gap:10px;margin-bottom:14px;padding-bottom:10px;border-bottom:1px solid var(--line);}
  h1{font-size:1.25rem;color:var(--pri);}
  .badges{display:flex;flex-wrap:wrap;gap:8px;font-size:0.8rem;}
  .badge{padding:4px 10px;border-radius:999px;background:var(--card);border:1px solid var(--line);}
  .ok{color:var(--ok);border-color:var(--ok);} .err{color:var(--err);border-color:var(--err);} .warn{color:var(--warn);border-color:var(--warn);}
  .tabs{display:flex;gap:8px;margin-bottom:14px;}
  .tab{padding:8px 16px;border-radius:8px;border:1px solid var(--line);background:var(--card);color:var(--muted);cursor:pointer;font-size:0.9rem;}
  .tab.active{background:var(--pri);color:#0f172a;font-weight:600;border-color:var(--pri);}
  .panel{display:none;} .panel.active{display:block;}
  .grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(280px,1fr));gap:12px;}
  .card{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:14px;}
  .card h2{font-size:1rem;margin-bottom:10px;display:flex;justify-content:space-between;align-items:center;}
  .row{display:flex;justify-content:space-between;margin:6px 0;font-size:0.88rem;color:var(--muted);}
  .row b{color:var(--text);}
  label{display:block;font-size:0.82rem;color:var(--muted);margin:8px 0 4px;}
  input,select{width:100%;padding:8px;border-radius:6px;border:1px solid var(--line);background:#0f172a;color:var(--text);font-size:0.9rem;}
  .btn{padding:8px 14px;border-radius:6px;border:none;background:var(--pri);color:#0f172a;font-weight:600;cursor:pointer;font-size:0.85rem;margin-top:8px;}
  .btn-warn{background:var(--warn);} .btn-err{background:var(--err);color:#fff;} .btn-sec{background:#334155;color:var(--text);}
  .actions{display:flex;flex-wrap:wrap;gap:8px;margin-top:8px;}
</style>
</head>
<body>
<header>
  <h1>Water Station 一体机</h1>
  <div class="badges">
    <span class="badge" id="b-station">站点: --</span>
    <span class="badge" id="b-wifi">WiFi: --</span>
    <span class="badge" id="b-mqtt">MQTT: --</span>
    <span class="badge" id="b-v5">5V母线: --</span>
  </div>
</header>

<div class="tabs">
  <button class="tab active" onclick="showTab(0)">实时状态 &amp; 泵控</button>
  <button class="tab" onclick="showTab(1)">热脉冲探头 &amp; 校准</button>
  <button class="tab" onclick="showTab(2)">采样参数 &amp; 网络</button>
</div>

<div class="panel active" id="p0">
  <div class="grid" id="relay-cards"></div>
</div>

<div class="panel" id="p1">
  <div class="actions" style="margin-bottom:12px;">
    <button class="btn" onclick="calAll('start')">全部通道空管校准</button>
    <button class="btn btn-sec" onclick="calAll('reset')">全部恢复默认阈值</button>
  </div>
  <div class="grid" id="thermal-cards"></div>
</div>

<div class="panel" id="p2">
  <div class="grid">
    <div class="card">
      <h2>采样周期参数</h2>
      <div id="param-inputs"></div>
      <button class="btn" onclick="saveParams()">保存采样参数</button>
    </div>
    <div class="card">
      <h2>WiFi 与 MQTT 配置</h2>
      <label>WiFi SSID</label>
      <div style="display:flex;gap:6px;"><input id="c-ssid"><button class="btn btn-sec" style="margin-top:0" onclick="scanWifi()">扫描</button></div>
      <select id="wifi-list" style="display:none;margin-top:6px;" onchange="document.getElementById('c-ssid').value=this.value"></select>
      <label>WiFi 密码</label><input id="c-pass" type="password">
      <label>站点名称 (Station)</label><input id="c-name">
      <label>MQTT Broker</label><input id="c-broker">
      <label>MQTT Port</label><input id="c-port" type="number">
      <label>MQTT 用户名</label><input id="c-muser">
      <label>MQTT 密码</label><input id="c-mpass" type="password">
      <div class="actions">
        <button class="btn" onclick="saveSys('save')">保存并重启</button>
        <button class="btn btn-err" onclick="if(confirm('确定恢复出厂设置并重启？'))saveSys('reset')">恢复出厂</button>
      </div>
    </div>
  </div>
</div>

<script>
const ST_NAMES = ['空管 EMPTY','有液 LIQUID','等待 WAIT','故障 FAULT'];
function showTab(idx){
  document.querySelectorAll('.tab').forEach((t,i)=>t.classList.toggle('active',i===idx));
  document.querySelectorAll('.panel').forEach((p,i)=>p.classList.toggle('active',i===idx));
}
async function poll(){
  try{
    const r = await fetch('/api/data'); const d = await r.json();
    document.getElementById('b-station').textContent = '站点: '+d.station_name+' ('+d.sta_ip+')';
    const bw = document.getElementById('b-wifi');
    bw.textContent = d.wifi_connected ? 'WiFi: 已连接' : 'WiFi: 断开';
    bw.className = 'badge '+(d.wifi_connected?'ok':'err');
    const bm = document.getElementById('b-mqtt');
    bm.textContent = d.mqtt_connected ? 'MQTT: 在线' : 'MQTT: 离线';
    bm.className = 'badge '+(d.mqtt_connected?'ok':'err');
    const bv = document.getElementById('b-v5');
    bv.textContent = '5V: '+d.bus_v5.toFixed(2)+'V';
    bv.className = 'badge '+(d.bus_v5_ok?'ok':'err');

    let rh='';
    for(let i=0;i<3;i++){
      const rel = d.relays[i], ch = d.channels[i];
      const pTxt = rel.pump_dir===1?'正转运行 FWD':(rel.pump_dir===2?'反转排空 REV':'停止 OFF');
      rh += `<div class="card"><h2>通道 ${i+1} <span>Stage ${rel.stage}/10</span></h2>
        <div class="row"><span>液位状态</span><b>${ST_NAMES[ch.state]||'--'} (${ch.heating?'加热中':'冷却/待机'})</b></div>
        <div class="row"><span>实时温度 / 冷却比</span><b>${ch.t_now.toFixed(2)}℃ / ${(ch.cool_ratio*100).toFixed(1)}%</b></div>
        <div class="row"><span>泵状态 (DRV8871)</span><b>${pTxt} (累计 ${rel.on_count} 次)</b></div>
        <div class="row"><span>手动测试</span><b>${rel.manual_test?('剩余 '+rel.test_remain_sec+'s'):'未开启'}</b></div>
        <div class="actions">
          ${rel.manual_test
            ? `<button class="btn btn-err" onclick="pumpTest(${i},0)">停止测试</button>`
            : `<button class="btn btn-warn" onclick="pumpTest(${i},1)">正转测试 15s</button><button class="btn btn-sec" onclick="pumpTest(${i},2)">反转测试 15s</button>`}
        </div></div>`;
    }
    document.getElementById('relay-cards').innerHTML = rh;

    if(!window._thermalInit){
      let th='';
      for(let i=0;i<3;i++){
        const ch = d.channels[i];
        th += `<div class="card"><h2>热式探头 CH${i+1}</h2>
          <label>封装类型</label>
          <select id="pt-${i}"><option value="0" ${ch.probe_type===0?'selected':''}>0.5mm 不锈钢管</option><option value="1" ${ch.probe_type===1?'selected':''}>2.0mm 陶瓷管</option></select>
          <label>有液阈值 (ratio_liquid)</label><input id="rl-${i}" type="number" step="0.01" value="${ch.ratio_liquid}">
          <label>空管阈值 (ratio_empty)</label><input id="re-${i}" type="number" step="0.01" value="${ch.ratio_empty}">
          <div class="actions">
            <button class="btn" onclick="saveThermal(${i})">应用</button>
            <button class="btn btn-sec" onclick="calCh(${i},'start')">校准</button>
          </div></div>`;
      }
      document.getElementById('thermal-cards').innerHTML = th;
      window._thermalInit = true;
    }
  }catch(e){}
}
async function pumpTest(ch,dir){ await fetch('/api/pump_test',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({ch,dir})}); poll(); }
async function calAll(action){ await fetch('/api/calibrate',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({action,ch:-1})}); }
async function calCh(ch,action){ await fetch('/api/calibrate',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({action,ch})}); }
async function saveThermal(ch){
  const probe_type = parseInt(document.getElementById('pt-'+ch).value);
  const ratio_liquid = parseFloat(document.getElementById('rl-'+ch).value);
  const ratio_empty = parseFloat(document.getElementById('re-'+ch).value);
  await fetch('/api/thermal',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({ch,probe_type,ratio_liquid,ratio_empty})});
  alert('CH'+(ch+1)+' 探头参数已保存');
}
async function loadConfigs(){
  const pr = await (await fetch('/api/paramconfig')).json();
  let ph='';
  pr.channels.forEach((c,i)=>{
    ph += `<label>CH${i+1} 预期总时长 (分钟) / 单次泵时长 (秒)</label>
      <div style="display:flex;gap:6px;"><input id="dur-${i}" type="number" step="0.5" value="${c.dur_min}"><input id="pmp-${i}" type="number" value="${c.pump_sec}"></div>`;
  });
  document.getElementById('param-inputs').innerHTML = ph;

  const sc = await (await fetch('/api/sysconfig')).json();
  document.getElementById('c-ssid').value = sc.sta_ssid||'';
  document.getElementById('c-pass').value = sc.sta_pass||'';
  document.getElementById('c-name').value = sc.station_name||'';
  document.getElementById('c-broker').value = sc.mqtt_broker||'';
  document.getElementById('c-port').value = sc.mqtt_port||1883;
  document.getElementById('c-muser').value = sc.mqtt_user||'';
  document.getElementById('c-mpass').value = sc.mqtt_pass||'';
}
async function saveParams(){
  const channels=[];
  for(let i=0;i<3;i++) channels.push({dur_min:parseFloat(document.getElementById('dur-'+i).value), pump_sec:parseInt(document.getElementById('pmp-'+i).value)});
  await fetch('/api/paramconfig',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({channels})});
  alert('采样参数已保存');
}
async function scanWifi(){
  const list = await (await fetch('/api/scan')).json();
  const sel = document.getElementById('wifi-list');
  sel.innerHTML = '<option value="">-- 选择扫描到的 WiFi --</option>' + list.map(w=>`<option value="${w.ssid}">${w.ssid} (${w.rssi}dBm)</option>`).join('');
  sel.style.display='block';
}
async function saveSys(action){
  const body = {action, sta_ssid:document.getElementById('c-ssid').value, sta_pass:document.getElementById('c-pass').value,
    station_name:document.getElementById('c-name').value, mqtt_broker:document.getElementById('c-broker').value,
    mqtt_port:parseInt(document.getElementById('c-port').value), mqtt_user:document.getElementById('c-muser').value,
    mqtt_pass:document.getElementById('c-mpass').value};
  await fetch('/api/sysconfig',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});
  alert('配置已提交，设备正在重启...');
}
loadConfigs(); poll(); setInterval(poll, 1500);
</script>
</body>
</html>
)rawliteral";
