'use strict';
const $ = s => document.querySelector(s);
const app = $('#app'), modal = $('#modal');
const esc = v => String(v ?? '').replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const icons = {
  overview:'M3 3h7v8H3zM14 3h7v5h-7zM3 15h7v6H3zM14 12h7v9h-7z',
  entries:'M4 7h16l-4-4M20 17H4l4 4', budgets:'M12 3a9 9 0 1 0 9 9h-9zM16 2v6h6a8 8 0 0 0-6-6Z',
  schedule:'M4 10a8 8 0 0 1 14-3l2 3m0-6v6h-6M20 14a8 8 0 0 1-14 3l-2-3m0 6v-6h6',
  reports:'M4 3v18h17M9 16v-5m5 5V5m5 11V8', plus:'M5 12h14M12 5v14', close:'M6 6l12 12M6 18L18 6',
  prev:'M15 6l-6 6 6 6', next:'M9 6l6 6-6 6', logout:'M10 4H4v16h6m-1-8h12m-5-5 5 5-5 5',
  down:'M18 6 6 18M6 7v11h11', up:'M6 18 18 6M7 6h11v11',
  export:'M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5', calendar:'M4 5h16v16H4zM8 3v4m8-4v4M4 10h16',
  edit:'M4 20l4-1L21 6l-3-3L5 16l-1 4Zm11-14 3 3', trash:'M3 6h18M9 6V3h6v3M6 6l1 15h10l1-15m-7 5v6m3-6v6',
  Food:'M5 3v5q0 4 3 4t3-4V3M8 3v18M19 21V3q-5 3-4 10h4', Housing:'M2 11l10-8 10 8M5 9v12h14V9m-9 12v-7h4v7',
  Shopping:'M5 8h14l2 13H3zM9 9V6a3 3 0 0 1 6 0v3', Transit:'M5 17h14V6q0-3-7-3T5 6zM5 11h14m-11 3h1m6 0h1M8 17l-3 4m11-4 3 4',
  Learning:'M3 5q5-2 9 1 4-3 9-1v15q-5-2-9 1-4-3-9-1zM12 6v15',
  Leisure:'M12 3l3 6 6 1-4 5 1 6-6-3-6 3 1-6-4-5 6-1z', other:'M3 6h18v13H3zM3 10h18m-6 5h2',
  lock:'M5 10h14v11H5zM8 10V7a4 4 0 0 1 8 0v3M12 14v3', arrow:'M4 12h16m-6-6 6 6-6 6',
  check:'M4 12l5 5L20 6', alert:'M12 4 2 21h20ZM12 10v4m0 3v.3', eye:'M2 12Q12-3 22 12 12 27 2 12ZM15 12a3 3 0 1 1-6 0 3 3 0 1 1 6 0'
};
const icon = key => `<svg aria-hidden="true" class="icon" viewBox="0 0 24 24"><path d="${Object.hasOwn(icons,key)?icons[key]:icons.other}"/></svg>`;
const brand = `<div class="brand"><img src="/mark.svg" width="38" height="38" alt="">MPDS<span>Project</span></div>`;
const pages = {overview:'Overview',entries:'Transactions',budgets:'Budgets',schedule:'Recurring',reports:'Reports'};
const colors = ['#276957','#eba367','#9fba68','#7ca9bf','#b5a1ce','#e8ce81','#c5817c','#94cfc0'];
const amount = n => '¥' + (n/100).toLocaleString('en-US',{minimumFractionDigits:2,maximumFractionDigits:2});
const iso = d => [d.getFullYear(),String(d.getMonth()+1).padStart(2,'0'),String(d.getDate()).padStart(2,'0')].join('-');
const displayMonth = m => new Date(m+'-01T12:00').toLocaleDateString('en-US',{month:'long',year:'numeric'});
const displayDate = d => new Date(d+'T12:00').toLocaleDateString('en-US',{month:'short',day:'numeric',year:'numeric'});
const monthFilter = m => ({from:m+'-01',to:iso(new Date(+m.slice(0,4),+m.slice(5),0)),type:'',category:'',sort:'date-desc'});
let token = sessionStorage.getItem('session') || '', month = sessionStorage.getItem('month') || iso(new Date()).slice(0,7);
let page = 'overview', data, rows=[], filters = monthFilter(month), offset=0, busy=false, timer;
const btn = (op,label,ico='',cls='',attr='') => `<button type="button" class="${cls}" data-action="${op}" ${attr}>${ico?icon(ico):''}${label}</button>`;
const ib = (op,label,ico,attr='') => btn(op,'',ico,'iconbtn',`aria-label="${esc(label)}" title="${esc(label)}" ${attr}`);
function toast(msg,warn=false) {
  clearTimeout(timer);
  $('#toast').textContent = msg;
  $('#toast').className = warn?'show warn':'show';
  timer=setTimeout(()=>$('#toast').className='',warn?7500:3200);
}
async function api(op,fields={}) {
  const response = await fetch('/api',{method:'POST',headers:{'X-MPDS':'1','X-Session':token},
    body:new URLSearchParams({op,...fields})});
  if(response.status===401){reset();throw Error('Session expired. Sign in again.');}
  if(response.ok && op==='export') return response.blob();
  const result = await response.json();
  if(!response.ok) throw Error(result.error||'Request failed.');
  return result;
}
function auth(register=false) {
  app.innerHTML=`<main class="auth"><section class="art">${brand}
    <h1>Your month,<br><em>in balance.</em></h1>
    <div class="artfoot">${icon('lock')} Local data &nbsp; / &nbsp; Personal finance</div></section>
    <section class="signin"><form id="auth" data-op="${register?'register':'login'}">
    <div class="mobilebrand">${brand}</div><div class="eyebrow">PERSONAL WORKSPACE</div>
    <h2>${register?'Create an account':'Welcome back'}</h2>
    <p>${register?'Create a separate ledger on this computer.':'Sign in to your personal ledger.'}</p>
    <label>Username<input name="name" placeholder="Your username" required minlength="3" maxlength="24" autocomplete="username" pattern="[A-Za-z0-9_\\-]{3,24}"></label>
    <label>Password<div class="pass"><input type="password" name="password" placeholder="${register?'At least 8 bytes':'Your password'}" required maxlength="128" autocomplete="${register?'new':'current'}-password">${ib('reveal','Show or hide password','eye')}</div></label>
    <div role="alert" class="error"></div>
    <button class="primary wide">${register?'Create account':'Sign in'}${icon('arrow')}</button>
    <div class="switch">${register?'Already registered?':'New here?'} ${btn(register?'login':'register',register?'Sign in':'Create account','','link')}</div>
    <div class="demo"><div><b>Explore the sample ledger</b><small>demo &nbsp;/&nbsp; demo2026</small></div>${btn('demo','Try demo','arrow','soft')}</div>
    </form></section></main>`;
}
function reset() {
  token='';sessionStorage.clear();modal.close();data=null;rows=[];page='overview';offset=0;
  month=iso(new Date()).slice(0,7);filters=monthFilter(month);auth();
}
function summary() {
  const net=data.income-data.expense;
  return `<section class="summary"><div class="balance"><span>Net balance</span><strong>${net<0?'−':''}${amount(Math.abs(net))}</strong>
    <small>${data.rate==='N/A'?'No income recorded':`${data.rate} savings rate`}</small></div>
    ${['income','expense'].map((k,i)=>`<button data-action="type" data-type="${k}" class="metric">
    <span><i class="bubble ${i?'orange':''}">${icon(i?'up':'down')}</i>${i?'Expenses':'Income'}</span><strong>${amount(data[k])}</strong>
    <small>${i?'Money out':'Money in'} ${icon('arrow')}</small></button>`).join('')}</section>`;
}
function empty(title,op,label) {
  return `<div class="empty"><p>${title}</p>${op?btn(op,label,'plus','soft'):''}</div>`;
}
function activity(list,compact=false) {
  return list.length?`<div class="activity ${compact?'compact':''}">${list.map(e=>`
    <button class="row" data-action="edit" data-id="${e.id}" aria-label="Edit ${esc(e.note||e.category)}">
    <i class="bubble ${e.type==='income'?'':'gray'}">${icon(e.category)}</i>
    <span class="rowtext"><b>${esc(e.note||e.category)}</b><small>${esc(e.category)}${e.auto?' · Recurring':''}</small></span>
    <span class="when">${displayDate(e.date)}</span>
    <b class="value ${e.type}">${e.type==='income'?'+':'−'}${amount(e.amount)}</b>${icon('next')}</button>`).join('')}</div>`:
    empty('No transactions to show.','add','Add transaction');
}
function split() {
  const groups = data.groups.filter(g=>g.spent);
  if(!groups.length) return empty('No spending this month.','add','Add expense');
  let start=0;
  const segments=groups.map((g,i)=>{
    const arc=g.spent/data.expense*100;
    const segment=`<circle cx="60" cy="60" r="49" pathLength="100" fill="none" stroke="${colors[i%8]}" stroke-width="15"
      stroke-dasharray="${Math.max(.05,arc-(groups.length===1?0:.85))} 100" stroke-dashoffset="${-start}" transform="rotate(-90 60 60)"/>`;
    start+=arc; return segment;
  }).join('');
  return `<div class="split"><div class="ring"><svg viewBox="0 0 120 120" role="img" aria-label="Expense categories">${segments}</svg>
    <span><strong>${groups.length}</strong><small>Categories</small></span></div><div class="legend">
    ${groups.map((g,i)=>`<button data-action="category" data-cat="${esc(g.category)}"><i style="background:${colors[i%8]}"></i><span>${esc(g.category)}</span><b>${(g.spent/data.expense*100).toFixed(1)}%</b></button>`).join('')}</div></div>`;
}
function panel(title,content,action='',extra='') {
  return `<section class="panel ${extra}"><div class="panelhead"><h2>${title}</h2>${action}</div>${content}</section>`;
}
function progress(groups,compact=false) {
  const list=groups.filter(g=>g.cap).sort((a,b)=>b.spent/b.cap-a.spent/a.cap);
  if(!list.length) return empty('No category limits yet.','budget','Set budget');
  return (compact?list.slice(0,4):list).map(g=>{
    const ratio=g.spent/g.cap*100,remaining=g.cap-g.spent;
    return `<button data-action="budget" data-cat="${esc(g.category)}" class="progress ${g.level}">
      <span><b>${esc(g.category)}</b><span>${amount(g.spent)} <small>/ ${amount(g.cap)}</small></span></span>
      <span class="rail"><i style="width:${Math.min(100,ratio)}%"></i></span>
      <span><small>${remaining<0?`${amount(-remaining)} over`:remaining===0?'Limit reached':`${amount(remaining)} left`}</small>
      <strong>${g.level==='watch'||g.level==='limit'?icon('alert'):''}${Math.floor(ratio)}%</strong></span></button>`;
  }).join('');
}
function timeline(){
  const values=data.daily, max=Math.max(100,...values);
  return `<div class="timeline">${values.map((v,i)=>`<div title="Day ${i+1} · ${amount(v)}" class="${v?'':'zero'}">
    <i style="height:${v?Math.max(3,v/max*100):1}%"></i><small>${i%5===0||i===values.length-1?i+1:''}</small></div>`).join('')}</div>`;
}
let dailyMode=false;
function cashFlow(){
  const h=data.history;
  const high=Math.max(1,...h.flatMap(t=>[t.income,t.expense]));
  const step=10**Math.floor(Math.log10(high));
  const max=Math.ceil(high/step*2)*step/2;
  const bars=h.map(t=>{
    const label=new Date(t.month+'-01T12:00').toLocaleDateString('en-US',{month:'short'});
    const details=`${displayMonth(t.month)} · Income ${amount(t.income)} · Expenses ${amount(t.expense)}`;
    return `<button data-action="history" data-month="${t.month}" aria-label="${details}" title="${details}">
      <i style="height:${t.income/max*100}%"></i><i style="height:${t.expense/max*100}%"></i><small>${label}</small></button>`;
  }).join('');
  const tick=n=>n>=100000000?(n/100000000).toFixed(1)+'m':n>=100000?(n/100000).toFixed(1)+'k':Math.round(n/100);
  return `<div class="chartkey"><span>Income</span><span>Expenses</span></div>
    <div class="flow"><div class="scale"><small>${tick(max)}</small><small>${tick(max/2)}</small><small>0</small></div>${bars}</div>`;
}
function overview(){
  const switcher=`<div class="modes">${btn('monthly','6 months','',dailyMode?'':'active')}${btn('daily','Daily','',dailyMode?'active':'')}</div>`;
  return summary()+`<div class="grid">`+
    panel(dailyMode?'Daily expenses':'Cash flow',dailyMode?timeline():cashFlow(),switcher)+
    panel('Spending mix',split())+
    panel('Recent activity',activity(data.recent,true),btn('entries','View all','arrow','link'))+
    panel('Budget watch',progress(data.groups,true),btn('budgets','Manage','arrow','link'))+`</div>`;
}
function opts(list,selected) {
  return list.map(([v,label])=>`<option value="${esc(v)}" ${v===selected?'selected':''}>${esc(label)}</option>`).join('');
}
function entries(){
  const f=filters;
  const form=`<form id="filter"><label class="search">Search<input name="keyword" placeholder="Note or category" value="${esc(f.keyword)}" maxlength="240"></label><label>From<input type="date" name="from" value="${esc(f.from)}"></label>
    <label>To<input type="date" name="to" value="${esc(f.to)}"></label>
    <label>Category<select name="category">${opts([['','All categories'],...[...new Set([...data.categories,f.category].filter(Boolean))].map(c=>[c,c])],f.category)}</select></label>
    <label>Type<select name="type">${opts([['','All types'],['income','Income'],['expense','Expense']],f.type)}</select></label>
    <label>Sort<select name="sort">${opts([['date-desc','Newest'],['date-asc','Oldest'],['amount-desc','Highest'],['amount-asc','Lowest']],f.sort)}</select></label>
    <button class="primary">Apply</button>${btn('clear','Reset','','link')}</form>`;
  const footer=`<footer><small>${rows.length?offset+1:0}–${Math.min(offset+10,rows.length)} of ${rows.length}</small>
    <div>${ib('back','Previous results','prev',offset?'':'disabled')}${ib('forward','Next results','next',offset+10<rows.length?'':'disabled')}</div></footer>`;
  const total=rows.reduce((s,e)=>s+(e.type==='income'?e.amount:-e.amount),0);
  const info=`<div class="results"><span>Filtered net &nbsp;<b>${total<0?'−':''}${amount(Math.abs(total))}</b></span><span hidden class="dirty">Apply changes to refresh the export.</span>${btn('trash','Recently deleted','trash','link')}</div>`;
  return form+info+panel(`${rows.length} transactions`,activity(rows.slice(offset,offset+10))+footer,btn('export','Export CSV','export','soft'));
}
function budgets(){
  const missing=data.groups.filter(g=>!g.cap);
  const limits=data.groups.filter(g=>g.cap);
  const limit=limits.reduce((s,g)=>s+g.cap,0),spent=limits.reduce((s,g)=>s+g.spent,0);
  const title=`<div class="budget-summary"><div><small>Total limits</small><b>${amount(limit)}</b></div><div><small>Budgeted spending</small><b>${amount(spent)}</b></div><div><small>Unbudgeted</small><b>${amount(data.expense-spent)}</b></div>${btn('copy','Copy last month','calendar','soft')}</div>`;
  return title+panel('Monthly limits',`<div class="limits">${progress(data.groups)}</div>`,btn('budget','Set budget','plus','soft'))+
    (missing.length?panel('Without a budget',missing.map(g=>`<button class="rule" data-action="budget" data-cat="${esc(g.category)}"><b>${esc(g.category)}</b>${amount(g.spent)}${icon('plus')}</button>`).join('')):'');
}
function schedule(){
  return panel('Monthly rules',`<p class="hint">On sign-in, each active rule posts once for the current month, including future dates. Short months use the last available day.</p>`+
    (data.rules.length?data.rules.map(r=>`<div class="rule">
    <i class="bubble">${icon('schedule')}</i><span class="rowtext"><b>${esc(r.note||r.category)}</b><small>Day ${r.day} · ${esc(r.category)} · ${r.active?'Active':'Paused'}</small></span>
    <b class="${r.type}">${r.type==='income'?'+':'−'}${amount(r.amount)}</b>
    ${btn('toggle',r.active?'Pause':'Resume','','soft',`data-id="${r.id}"`)}</div>`).join(''):empty('No recurring rules.')),
    btn('rule','New rule','plus','soft'));
}
function reports(){
  return summary()+`<div class="grid">${panel('Top five expenses',activity(data.top,true))}${panel('Spending mix',split())}</div>`+
    panel('Console report',`<pre>${esc(data.ascii)}</pre>`,btn('print','Print / PDF','export','soft'));
}
function render(){
  const nav=Object.entries(pages).map(([key,label])=>btn(key,label,key,key===page?'selected':'',key===page?'aria-current="page"':'')).join('');
  app.innerHTML=`<div class="shell"><aside>${brand}<nav>${nav}</nav>
    <div class="profile"><i>${esc(data.user[0].toUpperCase())}</i><span><b>${esc(data.user)}</b><small>Local account</small></span>${ib('logout','Sign out','logout')}</div></aside>
    <main class="work"><header><div><div class="eyebrow">PERSONAL FINANCE &nbsp; / &nbsp; CNY</div><h1>${pages[page]}</h1></div>
    <div class="tools">${page==='schedule'?'':`<div class="month">${ib('prev','Previous month','prev')}
    <label>${icon('calendar')}${displayMonth(month)}<input aria-label="Month" type="month" min="1900-01" max="9999-12" value="${month}"></label>${ib('next','Next month','next')}</div>`}
    ${btn('add','Add transaction','plus','primary')}</div></header>
    ${{overview,entries,budgets,schedule,reports}[page]()}</main></div>`;
}
async function loadPage(next=page,m=month,f=filters,start=0){
  const fresh=await api('view',{month:m});
  const list=next==='entries'?(await api('query',f)).rows:[];
  data=fresh;rows=list;page=next;month=m;filters=f;
  offset=Math.min(start,Math.max(0,Math.floor((rows.length-1)/10)*10));
  sessionStorage.setItem('month',month);
  render();
}
function openForm(op,e={}) {
  const budget=op==='budget',rule=op==='rule',edit=op==='edit';
  const title=budget?(e.cap?'Edit budget':'Set budget'):rule?'New recurring rule':edit?'Edit transaction':'Add transaction';
  const today=data.today.startsWith(month)?data.today:month+'-01';
  const names=[...new Set([...data.categories,'Food','Housing','Shopping','Transit','Learning','Leisure','Salary','Health'])];
  modal.innerHTML=`<form id="editor" data-op="${op}"><div class="panelhead"><h2 id="modal-title">${title}</h2>${ib('close','Close','close')}</div>
    ${edit?`<input type="hidden" name="id" value="${e.id}">`:''}
    ${budget?`<p class="hint">${displayMonth(month)} · Monthly spending limit</p><input type="hidden" name="month" value="${month}">`:
    `<div class="segmented">${['expense','income'].map(t=>`<label><input type="radio" name="type" value="${t}" ${(e.type||'expense')===t?'checked':''}><span>${t==='expense'?'Expense':'Income'}</span></label>`).join('')}</div>`}
    <label>${budget?'Budget':'Amount'} (CNY)<input autofocus name="amount" class="sum" inputmode="decimal" placeholder="0.00" required maxlength="11" value="${e.amount||e.cap?((e.amount||e.cap)/100).toFixed(2):''}"></label>
    <div class="${budget?'':'pair'}"><label>Category<input name="category" list="categories" maxlength="48" placeholder="Pick or type" required value="${esc(e.category)}" ${e.cap?'readonly':''}></label>
    <datalist id="categories">${names.map(n=>`<option value="${esc(n)}"></option>`).join('')}</datalist>
    ${budget?'':rule?`<label>Day of month<input type="number" name="day" min="1" max="31" value="1" required></label>`:
    `<label>Date<input type="date" name="date" value="${e.date||today}" min="1900-01-01" max="9999-12-31" required></label>`}</div>
    ${budget?'':`<label>Note<input name="note" maxlength="240" placeholder="Optional" value="${esc(e.note)}"></label>`}
    <div id="preview" aria-live="polite"></div><div class="error" role="alert"></div><footer>${edit||e.cap?btn('confirmDelete','Delete','trash','danger'):'<span></span>'}
    <div>${btn('close','Cancel','','soft')}<button class="primary">Save</button></div></footer></form>`;
  modal.showModal();preview();
}
function feedback(result,msg){
  if(result.alerts.length)toast('Budget warning · '+result.alerts.join(' · '),true);
  else toast(msg||result.message);
}
async function signIn(op,fields) {
  const result=await api(op,fields);
  token=result.token;sessionStorage.setItem('session',token);
  const m=fields.name==='demo'?'2026-12':iso(new Date()).slice(0,7);
  await loadPage('overview',m,monthFilter(m));
  if(result.alerts.length || result.message.slice(-1)!=='0')feedback(result);
}
async function act(button) {
  const op=button.dataset.action,cat=button.dataset.cat;
  if(Object.hasOwn(pages,op)) return loadPage(op,month,monthFilter(month));
  if(op==='login'||op==='register')return auth(op==='register');
  if(op==='reveal'){const field=$('[name=password]');field.type=field.type==='password'?'text':'password';return;}
  if(op==='demo')return signIn('login',{name:'demo',password:'demo2026'});
  if(op==='logout'){await api('logout');reset();return;}
  if(op==='close')return modal.close();
  if(op==='prev'||op==='next'){
    const d=new Date(month+'-01T12:00');d.setMonth(d.getMonth()+(op==='prev'?-1:1));
    if(d.getFullYear()>9999||d.getFullYear()<1900)throw Error('Month outside the supported range.');
    const m=iso(d).slice(0,7);return loadPage(page,m,monthFilter(m));
  }
  if(op==='history')return loadPage(page,button.dataset.month,monthFilter(button.dataset.month));
  if(op==='monthly'||op==='daily'){dailyMode=op==='daily';render();return;}
  if(op==='trash')return showTrash();
  if(op==='restore'||op==='copy'){
    const r=await api(op,{id:button.dataset.id||'',month});
    modal.close();await loadPage(page,month,filters,offset);
    if(op==='copy')toast(r.message);else feedback(r);
    return;
  }
  if(op==='add'||op==='rule')return openForm(op);
  if(op==='edit')return openForm(op,[...rows,...data.recent,...data.top].find(e=>e.id===+button.dataset.id));
  if(op==='budget')return openForm(op,data.groups.find(g=>g.category===cat));
  if(op==='confirmDelete'){
    const form=$('#editor'),fields=Object.fromEntries(new FormData(form));
    const budget=form.dataset.op==='budget';
    form.dataset.op=budget?'removeBudget':'delete';
    form.innerHTML=`<h2 id="modal-title">${budget?'Remove this budget?':'Delete this transaction?'}</h2>
      <p>${budget?'Recorded spending will be kept.':'You can restore this entry from Recently deleted.'}</p>
      ${Object.entries(fields).map(([k,v])=>`<input type="hidden" name="${k}" value="${esc(v)}">`).join('')}
      <footer>${btn('close','Cancel','','soft')}<button class="danger solid">Confirm deletion</button></footer>`;return;
  }
  if(op==='toggle'){await api(op,{id:button.dataset.id});await loadPage();toast('Rule updated.');return;}
  if(op==='type'||op==='category')return loadPage('entries',month,{...monthFilter(month),type:button.dataset.type||'expense',category:cat||''});
  if(op==='clear')return loadPage(page,month,monthFilter(month));
  if(op==='back'||op==='forward'){offset+=op==='back'?-10:10;render();return;}
  if(op==='print')return window.print();
  if(op==='export'){
    const url=URL.createObjectURL(await api('export',filters));
    const a=document.createElement('a');a.href=url;a.download=`MPDS-${filters.from||'all'}-${filters.to||'all'}.csv`;a.click();
    setTimeout(()=>URL.revokeObjectURL(url),5000);
    toast(`Exported ${rows.length} transactions.`);return;
  }
}
async function submit(form) {
  const fields=Object.fromEntries(new FormData(form));
  if(form.getAttribute('id')==='auth')return signIn(form.dataset.op,fields);
  if(form.getAttribute('id')==='filter')return loadPage('entries',month,fields);
  if(form.getAttribute('id')!=='editor')return;
  const op=form.dataset.op;
  const result=await api(op,fields);modal.close();
  await loadPage(page,month,filters,offset);
  feedback(result,op==='rule'?'Rule saved. Sign in again to post it.':op==='delete'?'Transaction deleted.':op==='add'?'Transaction added.':'Changes saved.');
}
async function run(fn){
  if(busy)return;
  busy=true;
  document.body.setAttribute('aria-busy','true');
  const error=$(modal.open?'#modal .error':'#app .error');
  if(error)error.textContent='';
  try{await fn();}
  catch(e){
    if(error?.isConnected && (modal.open||!token))error.textContent=e.message;
    else toast(e.message,true);
  }finally{busy=false;document.body.removeAttribute('aria-busy');}
}
document.addEventListener('submit',e=>{e.preventDefault();run(()=>submit(e.target));});
document.addEventListener('click',e=>{const b=e.target.closest('[data-action]');if(b)run(()=>act(b));});
document.addEventListener('change',e=>{
  if(e.target.type==='month' && e.target.validity.valid && e.target.value){
    const m=e.target.value;run(()=>loadPage(page,m,monthFilter(m)));
  }
});
async function showTrash(){
  const removed=(await api('trash')).rows;
  modal.innerHTML=`<div class="panelhead"><h2 id="modal-title">Recently deleted</h2>${ib('close','Close','close')}</div>
  <p class="hint">Deleted entries are excluded from reports until restored.</p>
  ${removed.length?removed.map(e=>`<div class="rule"><span class="rowtext"><b>${esc(e.note||e.category)}</b><small>${displayDate(e.date)} · ${amount(e.amount)}</small></span>${btn('restore','Restore','','soft',`data-id="${e.id}"`)}</div>`).join(''):empty('Trash is empty.')}`;
  modal.showModal();
}
function preview(){
  const form=$('#editor');
  if(!form||!['add','edit'].includes(form.dataset.op))return;
  const v=Object.fromEntries(new FormData(form)),out=$('#preview');
  out.textContent='';
  if(v.type!=='expense'||!v.date.startsWith(month))return;
  const group=data.groups.find(g=>g.category===v.category.trim()&&g.cap);
  if(!group||!/^\d{1,8}(\.\d{1,2})?$/.test(v.amount))return;
  const old=[...rows,...data.recent,...data.top].find(e=>e.id===+v.id&&e.type==='expense'&&e.category===group.category&&e.date.startsWith(month));
  const left=group.cap-group.spent+(old?.amount||0)-Math.round(Number(v.amount)*100);
  out.className=left<0?'over':'';
  out.textContent=left<0?`After saving · ${amount(-left)} over budget`:`After saving · ${amount(left)} left in ${group.category}`;
}
document.addEventListener('input',e=>{
  if(e.target.closest('#editor'))preview();
  if(e.target.closest('#filter')){
    const values=Object.fromEntries(new FormData($('#filter')));
    const changed=Object.entries(values).some(([k,v])=>v!==(filters[k]||''));
    $('[data-action=export]').disabled=changed;
    $('.dirty').hidden=!changed;
  }
});
if(token)run(()=>loadPage());else auth();
